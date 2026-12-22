#include "audiomgr.h"
#include "common.h"
#include "memory.h"
#include "PR/n_libaudio.h"
#include "PR/os_reg.h"
#include "PR/rcp.h"
#include "PR/sched.h"

const char D_800AAA80[] = "audio: ai out of samples\n";
const char D_800AAA9C[] = "OH DEAR - No audio DMA buffers left\n";
const char D_800AAAC4[] = "Dma not done\n";

#define OUTPUT_RATE 22020
#define NUM_FIELDS 2
#define SAMPLES_PER_BLOCK 184 /* n_audio fixed block length */
#define EXTRA_SAMPLES 312
#define FRAME_LAG 1
#define AUDIO_THREAD_ID -4
#define AUDIO_CLIENT_ID 1
#define AUDIO_BUFFER_LENGTH 0x1000
#define QUIT_MSG 10

#define NUM_ACMD_LISTS 2
#define NUM_OUTPUT_BUFFERS 3
#define MAX_MESGS 8
#define NUM_DMA_BUFFERS 76
#define DMA_BUFFER_LENGTH 0x280

#define SMALL_ACMD_COUNT 1780
#define LARGE_ACMD_COUNT 10680
#define LARGE_FRAME_MAX 6

typedef struct {
    ALLink node;
    u32 startAddr;
    u32 lastFrame;
    char *ptr;
} AMDMABuffer;

typedef struct {
    u8 initialized;
    AMDMABuffer *firstUsed;
    AMDMABuffer *firstFree;
} AMDMAState;

typedef struct {
    /* 0x000 */ OSThread thread;
    /* 0x1B0 */ u8 pad1B0[0x80]; /* same spacing as OSSched */
    /* 0x230 */ N_ALGlobals g;
    /* 0x280 */ Acmd *ACMDList[NUM_ACMD_LISTS];
    /* 0x288 */ Acmd *smallACMDList[NUM_ACMD_LISTS];
    /* 0x290 */ Acmd *largeACMDList[NUM_ACMD_LISTS];
    /* 0x298 */ OSScTask task;
    /* 0x308 */ s16 audioSamples[NUM_OUTPUT_BUFFERS];
    /* 0x310 */ s32 *audioBuffer[NUM_OUTPUT_BUFFERS];
    /* 0x31C */ s32 *smallAudioBuffer[NUM_OUTPUT_BUFFERS];
    /* 0x328 */ s32 *largeAudioBuffer[NUM_OUTPUT_BUFFERS];
    /* 0x334 */ OSMesgQueue audioFrameMsgQ;
    /* 0x34C */ OSMesgQueue audioReplyMsgQ;
    /* 0x364 */ OSMesg audioFrameMsgBuf[MAX_MESGS];
    /* 0x384 */ OSMesg audioReplyMsgBuf[MAX_MESGS];
} AMAudioMgr;

extern s32 viFramesPerSecond;

AMDMABuffer *D_800A06C0_A12C0 = NULL; /* large mode DMA buffers */
s32 D_800A06C4_A12C4 = 0;             /* current command list */
s32 D_800A06C8_A12C8 = 1;             /* output buffer being generated */
s32 D_800A06CC_A12CC = 0;             /* output buffer to play next */
u32 D_800A06D0_A12D0 = 0;             /* audio frame count */
u32 D_800A06D4_A12D4 = 0;             /* DMAs started this frame */
s32 D_800A06D8_A12D8 = 1;             /* last frame was full length */
s32 D_800A06DC_A12DC = 0;             /* requested schedule mode */
s32 D_800A06E0_A12E0 = 0;             /* active schedule mode */
s32 D_800A06E4_A12E4 = -1;            /* frames until the large buffers are freed */
s32 D_800A06E8_A12E8 = FALSE;         /* a large frame has run */
s32 nextFrameCount = 2;
#ifndef VERSION_pal
s32 D_800A06F0_A12F0 = 0;             /* longest command list */
#endif

extern OSSched *D_800E97A0_B1750;
extern ALHeap *D_800E97A4_B1754;
extern OSScClient D_800E97A8_B1758;
extern u64 D_800F17B8_B9768[]; /* end of the audio stack */
extern AMAudioMgr D_800F17C0_B9770;
extern AMDMAState D_800F1B68_B9B18;
extern AMDMABuffer D_800F1B78_B9B28[NUM_DMA_BUFFERS];
extern s32 D_800F2168_BA118; /* frame size */
extern s32 D_800F216C_BA11C; /* minimum frame size */
extern s32 D_800F2170_BA120; /* output buffer length */
extern OSIoMesg D_800F2178_BA128[NUM_DMA_BUFFERS];
extern OSMesgQueue D_800F2898_BA848;
extern OSMesg D_800F28B0_BA860[NUM_DMA_BUFFERS];
extern s32 D_800F29E0_BA990; /* frames per large audio frame */

/* RSP boot and n_aspMain microcode */
extern u64 D_8009F250_9FE50[];
extern u64 D_8009F3D0_9FFD0[];
extern u64 D_8009DA10_9E610[];
extern u64 D_800AFC10_B0810[];

void __amMain(void *arg);
void __amHandleFrameMsg(void);
void __amHandleDoneMsg(void);
s32 amDmaFetchAudioData(s32 addr, s32 len, void *state);
ALDMAproc __amDmaNew(void *state);
void __clearAudioDMA(void);

// This file is heavily bassed on a libultra example file, and should
// very nearly match audiomgr.c in DKR.

void amCreateAudioMgr(ALSynConfig *c, OSPri pri, OSSched *audSched) {
    s32 i;
    f32 fsize;
    char *buffer;

    D_800E97A0_B1750 = audSched;
    D_800E97A4_B1754 = c->heap;
    c->outputRate = osAiSetFrequency(OUTPUT_RATE);
    c->dmaproc = __amDmaNew;

    for (i = 0; i < c->maxFXbusses; i++) {
        if (c->fxType[i] == AL_FX_CUSTOM) {
            /* Section count, delay line length and per-section parameters
               input, output, fbcoef, ffcoef, gain, chorus rate, chorus depth, low pass */
            s32 params[] = {
                8,      0x1A38,
                0x0000, 0x00C0, 0x2666, -0x2666, 0x0000, 0x0000, 0x0000, 0x0000,
                0x00C0, 0x0188, 0x2666, -0x2666, 0x2B84, 0x0000, 0x0000, 0x0000,
                0x0370, 0x0B00, 0x4000, -0x4000, 0x11EB, 0x0000, 0x0000, 0x0000,
                0x0420, 0x0840, 0x2000, -0x2000, 0x0000, 0x0000, 0x0000, 0x0000,
                0x0DC0, 0x1810, 0x4000, -0x4000, 0x11EB, 0x0000, 0x0000, 0x0000,
                0x0E70, 0x14A0, 0x2000, -0x2000, 0x0000, 0x0000, 0x0000, 0x0000,
                0x14A0, 0x1738, 0x2000, -0x2000, 0x0000, 0x0000, 0x0000, 0x0000,
                0x0000, 0x1970, 0x32C8, -0x32C8, 0x0000, 0x017C, 0x000A, 0x0000,
            };
            c->params[i] = params;
        }
    }

    n_alInit(&D_800F17C0_B9770.g, c);

    fsize = (f32) c->outputRate * NUM_FIELDS / (f32) viFramesPerSecond;
    D_800F2168_BA118 = (s32) fsize;
    if (D_800F2168_BA118 < fsize) {
        D_800F2168_BA118++;
    }
    D_800F2168_BA118 = (D_800F2168_BA118 / SAMPLES_PER_BLOCK) * SAMPLES_PER_BLOCK + SAMPLES_PER_BLOCK;
    D_800F216C_BA11C = D_800F2168_BA118 - SAMPLES_PER_BLOCK;
    D_800F2170_BA120 = AUDIO_BUFFER_LENGTH;

    buffer = alHeapAlloc(c->heap, 1, SMALL_ACMD_COUNT * NUM_ACMD_LISTS * sizeof(Acmd));
    D_800F17C0_B9770.ACMDList[0] = (Acmd *) buffer;
    D_800F17C0_B9770.ACMDList[1] = (Acmd *) buffer + SMALL_ACMD_COUNT;
    D_800F17C0_B9770.smallACMDList[0] = D_800F17C0_B9770.ACMDList[0];
    D_800F17C0_B9770.smallACMDList[1] = D_800F17C0_B9770.ACMDList[1];

    buffer = alHeapAlloc(c->heap, 1, D_800F2170_BA120 * sizeof(s32) * NUM_OUTPUT_BUFFERS);
    for (i = 0; i < NUM_OUTPUT_BUFFERS; i++) {
        D_800F17C0_B9770.audioBuffer[i] = (s32 *) buffer;
        D_800F17C0_B9770.smallAudioBuffer[i] = (s32 *) buffer;
        D_800F17C0_B9770.audioSamples[i] = 0;
        buffer += D_800F2170_BA120 * sizeof(s32);
    }

    buffer = alHeapAlloc(c->heap, 1, NUM_DMA_BUFFERS * DMA_BUFFER_LENGTH);
    D_800F1B78_B9B28[0].node.prev = NULL;
    D_800F1B78_B9B28[0].node.next = NULL;
    for (i = 0; i < NUM_DMA_BUFFERS - 1; i++) {
        alLink((ALLink *) &D_800F1B78_B9B28[i + 1], (ALLink *) &D_800F1B78_B9B28[i]);
        D_800F1B78_B9B28[i].ptr = buffer;
        buffer += DMA_BUFFER_LENGTH;
    }
    D_800F1B78_B9B28[i].ptr = buffer;

    osCreateMesgQueue(&D_800F17C0_B9770.audioReplyMsgQ, D_800F17C0_B9770.audioReplyMsgBuf, MAX_MESGS);
    osCreateMesgQueue(&D_800F17C0_B9770.audioFrameMsgQ, D_800F17C0_B9770.audioFrameMsgBuf, MAX_MESGS);
    osCreateMesgQueue(&D_800F2898_BA848, D_800F28B0_BA860, NUM_DMA_BUFFERS);
    osCreateThread(&D_800F17C0_B9770.thread, AUDIO_THREAD_ID, __amMain, NULL, D_800F17B8_B9768, pri);
}

void __amMain(void *arg) {
    OSScMsg *msg = NULL;
    OSMesg replyMsg = NULL;
    s32 done = FALSE;

    osScAddClient(D_800E97A0_B1750, &D_800E97A8_B1758, &D_800F17C0_B9770.audioFrameMsgQ, AUDIO_CLIENT_ID);

    while (!done) {
        osRecvMesg(&D_800F17C0_B9770.audioFrameMsgQ, (OSMesg *) &msg, OS_MESG_BLOCK);
        switch (msg->type) {
            case OS_SC_RETRACE_MSG:
                __amHandleFrameMsg();
                osRecvMesg(&D_800F17C0_B9770.audioReplyMsgQ, &replyMsg, OS_MESG_BLOCK);
                __amHandleDoneMsg();
                break;
            case OS_SC_PRE_NMI_MSG:
                break;
            case QUIT_MSG:
                done = TRUE;
                break;
        }
    }

    n_alClose(&D_800F17C0_B9770.g);
}

void amGo(void) {
    osStartThread(&D_800F17C0_B9770.thread);
}

void amStop(void) {
    osStopThread(&D_800F17C0_B9770.thread);
}

s32 amAudioMgrGetNextFrameCount(void) {
    return nextFrameCount;
}

void __amHandleFrameMsg(void) {
    s16 *outBuffer;
    Acmd *cmdEnd;
    s32 cmdLen;
    s32 samplesLeft;
    s32 i;
    char *buffer;
    OSScTask *t;
    s32 largeMode;

    __clearAudioDMA();

    samplesLeft = IO_READ(AI_LEN_REG) >> 2;
    osAiSetNextBuffer(D_800F17C0_B9770.audioBuffer[D_800A06CC_A12CC],
                      D_800F17C0_B9770.audioSamples[D_800A06CC_A12CC] << 2);

    if (D_800A06DC_A12DC == 1) {
        D_800F29E0_BA990 += 2;
        if (D_800F29E0_BA990 >= LARGE_FRAME_MAX) {
            D_800F29E0_BA990 = LARGE_FRAME_MAX;
            D_800A06E8_A12E8 = TRUE;
        } else {
            D_800A06E8_A12E8 = FALSE;
        }
    }

    if (D_800A06E4_A12E4 > 0) {
        D_800A06E4_A12E4--;
        if (D_800A06E4_A12E4 <= 0) {
            mmFree(D_800F17C0_B9770.largeACMDList[0]);
            mmFree(D_800F17C0_B9770.largeAudioBuffer[0]);
            for (i = 0; i < NUM_DMA_BUFFERS; i++) {
                if (D_800F1B68_B9B18.firstUsed == &D_800A06C0_A12C0[i]) {
                    D_800F1B68_B9B18.firstUsed = (AMDMABuffer *) D_800A06C0_A12C0[i].node.next;
                }
                if (D_800F1B68_B9B18.firstFree == &D_800A06C0_A12C0[i]) {
                    D_800F1B68_B9B18.firstFree = (AMDMABuffer *) D_800A06C0_A12C0[i].node.next;
                }
                alUnlink((ALLink *) &D_800A06C0_A12C0[i]);
            }
            mmFree(D_800A06C0_A12C0);
            D_800A06C0_A12C0 = NULL;
        }
    }

    if (D_800A06DC_A12DC != D_800A06E0_A12E0) {
        largeMode = D_800A06DC_A12DC == 1;
        D_800A06E8_A12E8 = FALSE;
        if (largeMode && D_800A06C0_A12C0 == NULL) {
            D_800F17C0_B9770.largeACMDList[0] =
                (Acmd *) mmAlloc(LARGE_ACMD_COUNT * NUM_ACMD_LISTS * sizeof(Acmd), COLOUR_TAG_WHITE);
            D_800F17C0_B9770.largeACMDList[1] = D_800F17C0_B9770.largeACMDList[0] + LARGE_ACMD_COUNT;
            buffer = (char *) mmAlloc(D_800F2170_BA120 * sizeof(s32) * LARGE_FRAME_MAX * NUM_OUTPUT_BUFFERS,
                                      COLOUR_TAG_WHITE);
            for (i = 0; i < NUM_OUTPUT_BUFFERS; i++) {
                D_800F17C0_B9770.largeAudioBuffer[i] = (s32 *) buffer;
                D_800F17C0_B9770.audioBuffer[i] = (s32 *) buffer;
                buffer += D_800F2170_BA120 * sizeof(s32) * LARGE_FRAME_MAX;
            }
            D_800F17C0_B9770.ACMDList[0] = D_800F17C0_B9770.largeACMDList[0];
            D_800F17C0_B9770.ACMDList[1] = D_800F17C0_B9770.largeACMDList[1];

            D_800A06C0_A12C0 =
                (AMDMABuffer *) mmAlloc(NUM_DMA_BUFFERS * (sizeof(AMDMABuffer) + DMA_BUFFER_LENGTH), COLOUR_TAG_WHITE);
            if (D_800F1B68_B9B18.firstFree != NULL) {
                alLink((ALLink *) D_800A06C0_A12C0, (ALLink *) D_800F1B68_B9B18.firstFree);
            } else {
                D_800F1B68_B9B18.firstFree = D_800A06C0_A12C0;
                D_800A06C0_A12C0->node.next = NULL;
                D_800A06C0_A12C0->node.prev = NULL;
            }
            buffer = (char *) &D_800A06C0_A12C0[NUM_DMA_BUFFERS];
            for (i = 0; i < NUM_DMA_BUFFERS - 1; i++) {
                alLink((ALLink *) &D_800A06C0_A12C0[i + 1], (ALLink *) &D_800A06C0_A12C0[i]);
                D_800A06C0_A12C0[i].ptr = buffer;
                buffer += DMA_BUFFER_LENGTH;
            }
            D_800A06C0_A12C0[i].ptr = buffer;
            D_800F29E0_BA990 = 1;
        } else {
            for (i = 0; i < NUM_OUTPUT_BUFFERS; i++) {
                D_800F17C0_B9770.audioBuffer[i] = D_800F17C0_B9770.smallAudioBuffer[i];
            }
            D_800F17C0_B9770.ACMDList[0] = D_800F17C0_B9770.smallACMDList[0];
            D_800F17C0_B9770.ACMDList[1] = D_800F17C0_B9770.smallACMDList[1];
            D_800A06E4_A12E4 = 12;
        }
        D_800A06E0_A12E0 = D_800A06DC_A12DC;
    }

    if (D_800A06DC_A12DC == 0) {
        nextFrameCount = 2;
    } else {
        nextFrameCount = D_800F29E0_BA990 * 2;
    }

    outBuffer = (s16 *) osVirtualToPhysical(D_800F17C0_B9770.audioBuffer[D_800A06C8_A12C8]);

    if ((samplesLeft > EXTRA_SAMPLES) & D_800A06D8_A12D8) {
        D_800F17C0_B9770.audioSamples[D_800A06C8_A12C8] = D_800F216C_BA11C;
        D_800A06D8_A12D8 = 0;
    } else {
        D_800F17C0_B9770.audioSamples[D_800A06C8_A12C8] = D_800F2168_BA118;
        D_800A06D8_A12D8 = 1;
    }
    if (D_800A06DC_A12DC == 1) {
        D_800F17C0_B9770.audioSamples[D_800A06C8_A12C8] *= D_800F29E0_BA990;
    }

    cmdEnd = n_alAudioFrame(D_800F17C0_B9770.ACMDList[D_800A06C4_A12C4], &cmdLen, outBuffer,
                            D_800F17C0_B9770.audioSamples[D_800A06C8_A12C8]);
#ifndef VERSION_pal
    if (D_800A06F0_A12F0 < cmdLen) {
        D_800A06F0_A12F0 = cmdLen;
    }
#endif

    t = &D_800F17C0_B9770.task;
    t->unk6C = 1;
    t->flags = OS_SC_NEEDS_RSP;
    t->next = NULL;
    t->msgQ = &D_800F17C0_B9770.audioReplyMsgQ;
    t->msg = NULL;
    t->unk58 = -1;
    t->unk60 = 0xFF;
    t->unk5C = 0;
    t->unk64 = 0;
    t->list.t.type = M_AUDTASK;
    t->list.t.flags = OS_TASK_DP_WAIT;
    t->list.t.ucode_boot = D_8009F250_9FE50;
    t->list.t.ucode_boot_size = (s32) D_8009F3D0_9FFD0 - (s32) D_8009F250_9FE50;
    t->list.t.ucode = D_8009DA10_9E610;
    t->list.t.ucode_data = D_800AFC10_B0810;
    t->list.t.ucode_size = SP_UCODE_SIZE;
    t->list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    t->list.t.data_ptr = (u64 *) D_800F17C0_B9770.ACMDList[D_800A06C4_A12C4];
    t->list.t.data_size = (cmdEnd - D_800F17C0_B9770.ACMDList[D_800A06C4_A12C4]) * sizeof(Acmd);
    t->list.t.yield_data_ptr = NULL;
    t->list.t.yield_data_size = 0;

    osSendMesg(osScGetCmdQ(D_800E97A0_B1750), (OSMesg) &D_800F17C0_B9770.task, OS_MESG_NOBLOCK);

    D_800A06C4_A12C4 ^= 1;
    D_800A06CC_A12CC = D_800A06C8_A12C8;
    D_800A06C8_A12C8++;
    D_800A06C8_A12C8 %= NUM_OUTPUT_BUFFERS;
    D_800A06D0_A12D0++;
}

void __amHandleDoneMsg(void) {
    s32 samplesLeft;
    static s32 firstTime = 1;

    samplesLeft = osAiGetLength() >> 2;
    if (samplesLeft == 0 && !firstTime) {
        firstTime = 0;
    }
}

//__amDma
s32 amDmaFetchAudioData(s32 addr, s32 len, void *state) {
    AMDMABuffer *dmaPtr;
    AMDMABuffer *lastDmaPtr;
    void *foundBuffer;
    s32 delta;
    s32 addrEnd;
    s32 buffEnd;
    AMDMABuffer *nextDmaPtr;

    lastDmaPtr = NULL;
    delta = addr & 1;
    dmaPtr = D_800F1B68_B9B18.firstUsed;

    while (dmaPtr != NULL) {
        addrEnd = addr + len;
        buffEnd = dmaPtr->startAddr + DMA_BUFFER_LENGTH;
        if (dmaPtr->startAddr > (u32) addr) {
            break;
        } else if (addrEnd <= buffEnd) {
            dmaPtr->lastFrame = D_800A06D0_A12D0;
            foundBuffer = dmaPtr->ptr + addr - dmaPtr->startAddr;
            return (s32) osVirtualToPhysical(foundBuffer);
        }
        lastDmaPtr = dmaPtr;
        dmaPtr = (AMDMABuffer *) dmaPtr->node.next;
    }

    dmaPtr = D_800F1B68_B9B18.firstFree;
    if (dmaPtr == NULL && lastDmaPtr == NULL) {
        lastDmaPtr = D_800F1B68_B9B18.firstUsed;
    }
    if (dmaPtr == NULL) {
        return (s32) osVirtualToPhysical(lastDmaPtr->ptr) + delta;
    }

    D_800F1B68_B9B18.firstFree = (AMDMABuffer *) dmaPtr->node.next;
    alUnlink((ALLink *) dmaPtr);

    if (lastDmaPtr != NULL) {
        alLink((ALLink *) dmaPtr, (ALLink *) lastDmaPtr);
    } else if (D_800F1B68_B9B18.firstUsed != NULL) {
        nextDmaPtr = D_800F1B68_B9B18.firstUsed;
        D_800F1B68_B9B18.firstUsed = dmaPtr;
        dmaPtr->node.next = (ALLink *) nextDmaPtr;
        dmaPtr->node.prev = NULL;
        nextDmaPtr->node.prev = (ALLink *) dmaPtr;
    } else {
        D_800F1B68_B9B18.firstUsed = dmaPtr;
        dmaPtr->node.next = NULL;
        dmaPtr->node.prev = NULL;
    }

    foundBuffer = dmaPtr->ptr;
    addr -= delta;
    dmaPtr->startAddr = addr;
    dmaPtr->lastFrame = D_800A06D0_A12D0;
    osPiStartDma(&D_800F2178_BA128[D_800A06D4_A12D4++], OS_MESG_PRI_HIGH, OS_READ, (u32) addr, foundBuffer,
                 DMA_BUFFER_LENGTH, &D_800F2898_BA848);
    return (s32) osVirtualToPhysical(foundBuffer) + delta;
}

ALDMAproc __amDmaNew(void *state) {
    if (!D_800F1B68_B9B18.initialized) {
        D_800F1B68_B9B18.firstUsed = NULL;
        D_800F1B68_B9B18.firstFree = &D_800F1B78_B9B28[0];
        D_800F1B68_B9B18.initialized = TRUE;
    }
    *(AMDMAState **) state = &D_800F1B68_B9B18;
    return amDmaFetchAudioData;
}

void __clearAudioDMA(void) {
    u32 i;
    OSIoMesg *iomsg = NULL;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *nextPtr;

    for (i = 0; i < D_800A06D4_A12D4; i++) {
        osRecvMesg(&D_800F2898_BA848, (OSMesg *) &iomsg, OS_MESG_NOBLOCK);
    }

    dmaPtr = D_800F1B68_B9B18.firstUsed;
    while (dmaPtr != NULL) {
        nextPtr = (AMDMABuffer *) dmaPtr->node.next;
        if (dmaPtr->lastFrame + FRAME_LAG < D_800A06D0_A12D0) {
            if (D_800F1B68_B9B18.firstUsed == dmaPtr) {
                D_800F1B68_B9B18.firstUsed = (AMDMABuffer *) dmaPtr->node.next;
            }
            alUnlink((ALLink *) dmaPtr);
            if (D_800F1B68_B9B18.firstFree != NULL) {
                alLink((ALLink *) dmaPtr, (ALLink *) D_800F1B68_B9B18.firstFree);
            } else {
                D_800F1B68_B9B18.firstFree = dmaPtr;
                dmaPtr->node.next = NULL;
                dmaPtr->node.prev = NULL;
            }
        }
        dmaPtr = nextPtr;
    }

    D_800A06D4_A12D4 = 0;
}

void amAudioMgrSetScheduleMode(s32 arg0) {
    arg0 = (D_800A06DC_A12DC = arg0);
    if (arg0 == 1) {
        D_800A06E4_A12E4 = 0;
    }
}

s32 amAudioMgrHaveRunALargeFrame(void) {
    return D_800A06E8_A12E8;
}

s32 amAudioMgrHaveFreedLargeBuffers(void) {
    return D_800A06C0_A12C0 == NULL;
}
