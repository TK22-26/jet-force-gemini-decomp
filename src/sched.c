#include "sched.h"
#include "audiomgr.h"
#include "common.h"
#include "PRinternal/viint.h"
#include "diprint.h"
#include "diRcp.h"
#include "diRcpTrace.h"
#include "joy.h"
#include "main.h"
#include "types.h"

/*
 * private typedefs and defines
 */
#define UNK_MSG 99
#define VIDEO_MSG 666
#define RSP_DONE_MSG 667
#define RDP_DONE_MSG 668
#define PRE_NMI_MSG 669

/*
 * OSScTask state
 */
#define OS_SC_DP 0x0001      /* set if still needs dp        */
#define OS_SC_SP 0x0002      /* set if still needs sp        */
#define OS_SC_YIELD 0x0010   /* set if yield requested       */
#define OS_SC_YIELDED 0x0020 /* set if yield completed       */

/*
 * OSScTask->flags type identifier
 */
#define OS_SC_XBUS (OS_SC_SP | OS_SC_DP)
#define OS_SC_DRAM (OS_SC_SP | OS_SC_DP | OS_SC_DRAM_DLIST)
#define OS_SC_DP_XBUS (OS_SC_SP)
#define OS_SC_DP_DRAM (OS_SC_SP | OS_SC_DRAM_DLIST)
#define OS_SC_SP_XBUS (OS_SC_DP)
#define OS_SC_SP_DRAM (OS_SC_DP | OS_SC_DRAM_DLIST)

static void __scMain(void *arg);
void __scHandleRetrace(OSSched *s);
static void __scHandleRSP(OSSched *s);
static void __scHandleRDP(OSSched *s);

static void __scAppendList(OSSched *s, OSScTask *t);
OSScTask *__scTaskReady(OSScTask *t);
static s32 __scTaskComplete(OSSched *s, OSScTask *t);
static void __scExec(OSSched *sc, OSScTask *sp, OSScTask *dp);
void __scYield(OSSched *s);

s32 __scSchedule(OSSched *sc, OSScTask **sp, OSScTask **dp, s32 availRCP);
void scYieldForAudioOrSchedule(OSSched *sc);

extern OSViMode osViModePalLpn1;  // PAL
extern OSViMode osViModeMpalLpn1; // MPAL
extern OSViMode osViModeNtscLpn1; // NTSC

/************ .data ************/

s32 D_800A38B0_A44B0[] = { OSMESG_SWAP_BUFFER, OSMESG_SWAP_BUFFER };
s32 D_800A38B8_A44B8[] = { OSMESG_SWAP_BUFFER, MESG_SKIP_BUFFER_SWAP };
s32 gCurRSPTaskCounter = 0;
s32 gCurRDPTaskCounter = 0;
s8 gNextFrameCount = 0;
s32 D_800A38CC_A44CC = 0;
u64 gRetraceCounter64 = 0;

/*******************************/

/************ .bss ************/

s32 gCurRSPTaskIsSet;
s32 gCurRDPTaskIsSet;
OSTime D_800FE958_B9198; // gYieldTime
UNUSED u8 D_800FE960_B91A0[0x40];

/*****************************/

void osCreateScheduler(OSSched *sc, void *stack, OSPri priority, u8 mode, u8 numFields) {
    sc->curRSPTask = 0;
    sc->curRDPTask = 0;
    sc->clientList = 0;
    sc->audioListHead = 0;
    sc->gfxListHead = 0;
    sc->audioListTail = 0;
    sc->gfxListTail = 0;
    sc->frameCount = 0;
    sc->unkTask = 0;
    sc->retraceMsg.type = OS_SC_RETRACE_MSG; /* sent to apps */
    sc->prenmiMsg.type = OS_SC_PRE_NMI_MSG;

    /*
     * Set up video manager, listen for Video, RSP, and RDP interrupts
     */
    osCreateViManager(OS_PRIORITY_VIMGR);
    switch (mode) {
        case OS_VI_PAL_LPN1:
            osViSetMode(&osViModePalLpn1);
            break;
        case OS_VI_MPAL_LPN1:
            osViSetMode(&osViModeMpalLpn1);
            break;
        default:
            osViSetMode(&osViModeNtscLpn1);
            break;
    }
    osViBlack(TRUE);
    osCreateMesgQueue(&sc->interruptQ, sc->intBuf, OS_SC_MAX_MESGS);
    osCreateMesgQueue(&sc->cmdQ, sc->cmdMsgBuf, OS_SC_MAX_MESGS);
    osSetEventMesg(OS_EVENT_SP, &sc->interruptQ, (OSMesg) RSP_DONE_MSG);
    osSetEventMesg(OS_EVENT_DP, &sc->interruptQ, (OSMesg) RDP_DONE_MSG);
    osSetEventMesg(OS_EVENT_PRENMI, &sc->interruptQ, (OSMesg) PRE_NMI_MSG);

    osViSetEvent(&sc->interruptQ, (OSMesg) VIDEO_MSG, numFields);

    osCreateThread(&sc->thread, 5, __scMain, (void *) sc, stack, priority);
    osStartThread(&sc->thread);
}

void osScAddClient(OSSched *sc, OSScClient *c, OSMesgQueue *msgQ, u8 id) {
    OSIntMask mask;

    mask = osSetIntMask(OS_IM_NONE);

    c->msgQ = msgQ;
    c->next = sc->clientList;
    c->id = id;
    sc->clientList = c;

    osSetIntMask(mask);
}

void osScRemoveClient(OSSched *sc, OSScClient *c) {
    OSScClient *client = sc->clientList;
    OSScClient *prev = 0;
    OSIntMask mask;

    mask = osSetIntMask(OS_IM_NONE);

    while (client != 0) {
        if (client == c) {
            if (prev) {
                prev->next = c->next;
            } else {
                sc->clientList = c->next;
            }
            break;
        }
        prev = client;
        client = client->next;
    }

    osSetIntMask(mask);
}

OSMesgQueue *osScGetCmdQ(OSSched *sc) {
    return &sc->cmdQ;
}

OSMesgQueue *osScGetInterruptQ(OSSched *sc) {
    return &sc->interruptQ;
}

UNUSED void osScGetAudioSPStats(f32 *arg0, f32 *arg1, f32 *arg2) {
    *arg0 = 0.0f;
    *arg1 = 0.0f;
    *arg2 = 0.0f;
}

static void __scMain(void *arg) {
    OSMesg msg = NULL;
    OSSched *sc = (OSSched *) arg;
    OSScClient *client;
    s32 state = 0;
    OSScTask *sp = 0;
    OSScTask *dp = 0;

    while (1) {

        osRecvMesg(&sc->interruptQ, (OSMesg *) &msg, OS_MESG_BLOCK);

        switch ((int) msg) {
            case (VIDEO_MSG):
                __scHandleRetrace(sc);
#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
                D_800A38CC_A44CC += 1;
#endif
                break;

            case (RSP_DONE_MSG):
                __scHandleRSP(sc);
                break;

            case (RDP_DONE_MSG):
                __scHandleRDP(sc);
                break;

            case (UNK_MSG):
                scYieldForAudioOrSchedule(sc);
                break;

            case (PRE_NMI_MSG):
                /*
                 * notify audio and graphics threads to fade out
                 */
                for (client = sc->clientList; client != 0; client = client->next) {
                    osSendMesg(client->msgQ, (OSMesg) &sc->prenmiMsg, OS_MESG_NOBLOCK);
                };
                break;

            default:
                __scAppendList(sc, (OSScTask *) msg);
                state = ((sc->curRSPTask == 0) << 1) | (sc->curRDPTask == 0);
                if (__scSchedule(sc, &sp, &dp, state) != state) {
                    __scExec(sc, sp, dp);
                }
                break;
        }
    }
}

void scYieldForAudioOrSchedule(OSSched *sc) {
    s32 state;
    OSScTask *sp = 0;
    OSScTask *dp = 0;

    if (sc->audioListHead) {
        sc->doAudio = 1;
    }
    if (sc->doAudio && sc->curRSPTask) {
        __scYield(sc);
    } else {
        state = ((sc->curRSPTask == 0) << 1) | (sc->curRDPTask == 0);
        if (__scSchedule(sc, &sp, &dp, state) != state) {
            __scExec(sc, sp, dp);
        }
    }
}

char *osScGetTaskType(s32 taskID) {
    switch (taskID) {
        case 1:
            return "(Audio task)";
        case 2:
            return "(Game task)";
        case 3:
            return "(DI task)\n";
        case 4:
            return "(DI benchmark test)\n";
        case 5:
            return "(Clone task)\n";
        case 6:
            return "(Refract task)\n";
        case 7:
            return "(Blur task)\n";
        default:
            return "(Unknown task type %d)\n";
    }
}

void osScPrintTaskInfo(OSScTask *task) {
    stubbed_printf("\nRCP TASK INFO\n");
    stubbed_printf("-------------\n");
    stubbed_printf("\ttype\t\t= %u\n", task->list.t.type);
    stubbed_printf("\tflags\t\t= %u\n", task->list.t.flags);
    stubbed_printf("\tucode_boot\t\t= %p\n", task->list.t.ucode_boot);
    stubbed_printf("\tucode_boot_size\t\t= %u\n", task->list.t.ucode_boot_size);
    stubbed_printf("\tucode\t\t= %p\n", task->list.t.ucode);
    stubbed_printf("\tucode_size\t\t= %u\n", task->list.t.ucode_size);
    stubbed_printf("\tucode_data\t\t= %p\n", task->list.t.ucode_data);
    stubbed_printf("\tucode_data_size\t\t= %u\n", task->list.t.ucode_data_size);
    stubbed_printf("\toutput_buff\t\t= %p\n", task->list.t.output_buff);
    stubbed_printf("\toutput_buff_size\t\t= %u\n", task->list.t.output_buff_size);
    stubbed_printf("\tdata_ptr\t\t= %p\n", task->list.t.data_ptr);
    stubbed_printf("\tdata_size\t\t= %u\n", task->list.t.data_size);
    stubbed_printf("\tframebuffer\t\t= %p\n", task->framebuffer);
}

/*
 * Binary searches a display list for the command that hangs the RCP. Each pass temporarily ends the
 * list early and reruns the task. Follows branches into child display lists.
 */
Gfx *scFindHangingGfxCommand(OSSched *sc, s32 numCmds, Gfx *gfx, OSMesgQueue *queue, Gfx *dlStart) {
    s32 gotRdpDone;
    s32 numRetraces;
    s64 savedCmds[2];
    s32 done;
    Gfx *branch;
    Gfx *start;
    OSMesg msg;
    Gfx *printStart;
    Gfx *next;
    UNUSED s32 pad[3];

    done = FALSE;
    msg = NULL;

    do {
        __osSpSetStatus(SP_SET_HALT | SP_CLR_INTR_BREAK | SP_CLR_SIG0 | SP_CLR_SIG1 | SP_CLR_SIG2 | SP_CLR_SIG3 |
                        SP_CLR_SIG4 | SP_CLR_SIG5 | SP_CLR_SIG6 | SP_CLR_SIG7);
        gotRdpDone = FALSE;
        numRetraces = 0;
        osDpSetStatus(DPC_SET_XBUS_DMEM_DMA | DPC_CLR_FREEZE | DPC_CLR_FLUSH | DPC_CLR_TMEM_CTR | DPC_CLR_PIPE_CTR |
                      DPC_CLR_CMD_CTR);

        savedCmds[1] = *(s64 *) &gfx[0];
        next = &gfx[1];
        savedCmds[0] = *(s64 *) next;
        gDPFullSync(&gfx[0]);
        gSPEndDisplayList(next);
        osWritebackDCacheAll();
        osSpTaskLoad(&sc->curRSPTask->list);
        osSpTaskStartGo(&sc->curRSPTask->list);

        do {
            osRecvMesg(queue, &msg, OS_MESG_BLOCK);
            switch ((s32) msg) {
                case VIDEO_MSG:
                    numRetraces++;
                    break;
                case RSP_DONE_MSG:
                    break;
                case RDP_DONE_MSG:
                    gotRdpDone = TRUE;
                    break;
            }
        } while (numRetraces < 10 && !gotRdpDone);

        *(s64 *) &gfx[0] = savedCmds[1];
        *(s64 *) next = savedCmds[0];

        if (numCmds < 2) {
            if (*(u8 *) gfx == G_DL) {
                stubbed_printf("Branch DisplayList Crash gfx ptr = %x\n", gfx);
                printStart = gfx - 40;
                if ((u32) printStart < K0BASE) {
                    printStart = (Gfx *) ((u32) printStart + K0BASE);
                }
                if ((s32) printStart < (s32) dlStart) {
                    printStart = dlStart;
                }
                diRcpPrintDL(printStart, gfx, 80);
                stubbed_printf("*** CHILD DISPLAY LIST\n");
                branch = (Gfx *) gfx->words.w1;
                if ((u32) branch < K0BASE) {
                    branch = (Gfx *) ((u32) branch + K0BASE);
                }
                start = branch;
                numCmds = 0;
                while (branch->dma.cmd != G_ENDDL) {
                    branch++;
                    numCmds++;
                }
                if (numCmds & 1) {
                    numCmds = (numCmds / 2) + 1;
                } else {
                    numCmds = numCmds / 2;
                }
                gfx = start;
                gfx += numCmds;
                if ((u32) gfx < K0BASE) {
                    gfx = (Gfx *) ((u32) gfx + K0BASE);
                }
                diRcpPrintDL(start, gfx, 160);
                return scFindHangingGfxCommand(sc, numCmds, gfx, queue, start);
            } else {
                done = TRUE;
            }
        }

        if (!done) {
            if (numCmds & 1) {
                numCmds = (numCmds / 2) + 1;
            } else {
                numCmds = numCmds / 2;
            }
            if (gotRdpDone) {
                gfx += numCmds;
            } else {
                gfx -= numCmds;
            }
        }
    } while (!done);

    return gfx;
}

Gfx *scLocateGfxCrash(OSSched *sc, char **retPrevFile, s32 *retPrevLine, Gfx **retPrevGfx, char **retNextFile,
                         s32 *retNextLine, Gfx **retNextGfx) {
    s32 numCmds;
    OSMesg msgBuf[8];
    OSMesgQueue queue;
    Gfx *start;
    OSTask *task;
    char *nextFile;
    char *prevFile;
    s32 nextLine;
    s32 prevLine;
    Gfx *nextGfx;
    Gfx *prevGfx;
    Gfx *gfx;

    task = &sc->curRSPTask->list;
    numCmds = task->t.data_size / 2;
    gfx = (Gfx *) task->t.data_ptr + numCmds;

    osCreateMesgQueue(&queue, msgBuf, ARRAY_COUNT(msgBuf));
    osSetEventMesg(OS_EVENT_SP, &queue, (OSMesg) RSP_DONE_MSG);
    osSetEventMesg(OS_EVENT_DP, &queue, (OSMesg) RDP_DONE_MSG);
    osViSetEvent(&queue, (OSMesg) VIDEO_MSG, 1);

    gfx = scFindHangingGfxCommand(sc, numCmds, gfx, &queue, (Gfx *) task->t.data_ptr);

    osSetEventMesg(OS_EVENT_SP, &sc->interruptQ, (OSMesg) RSP_DONE_MSG);
    osSetEventMesg(OS_EVENT_DP, &sc->interruptQ, (OSMesg) RDP_DONE_MSG);
    osViSetEvent(&sc->interruptQ, (OSMesg) VIDEO_MSG, 1);

    stubbed_printf("Crash gfx ptr = %x\n", gfx);
    *retNextFile = NULL;
    *retPrevFile = NULL;
    diRcpTraceGetInfo(gfx, &prevFile, &prevLine, &prevGfx, &nextFile, &nextLine, &nextGfx);
    if (nextFile != NULL || prevFile != NULL) {
        stubbed_printf("Surrounding traces:\n");
        if (prevFile != NULL) {
            stubbed_printf("Previous:\t%s:%5d gfx=%x\n", prevFile, prevLine, prevGfx);
            *retPrevFile = prevFile;
            *retPrevLine = prevLine;
            *retPrevGfx = prevGfx;
        }
        if (nextFile != NULL) {
            stubbed_printf("Next:\t\t%s:%5d gfx=%x\n", nextFile, nextLine, nextGfx);
            *retNextFile = nextFile;
            *retNextLine = nextLine;
            *retNextGfx = nextGfx;
        }
    } else {
        stubbed_printf("No traces available\n");
    }

    start = gfx - 40;
    if ((u32) start < K0BASE) {
        start = (Gfx *) ((u32) start + K0BASE);
    }
    if ((s32) start < (s32) task->t.data_ptr) {
        start = (Gfx *) task->t.data_ptr;
    }
    diRcpPrintDL(start, gfx, 80);
    return gfx;
}

void __scHandleRetrace(OSSched *sc) {
    OSScTask *rspTask = NULL;
    OSScClient *client;
    s32 state;
    OSScTask *sp = 0;
    OSScTask *dp = 0;
    u8 set_curRSPTask_NULL;
    u8 set_curRDPTask_NULL;
    Gfx *spGfx;
    Gfx *dpGfx;
    Gfx *spPrevGfx;
    Gfx *spNextGfx;
    Gfx *dpPrevGfx;
    Gfx *dpNextGfx;
    char *spPrevFile;
    char *spNextFile;
    char *dpPrevFile;
    char *dpNextFile;
    s32 spPrevLine;
    s32 spNextLine;
    s32 dpPrevLine;
    s32 dpNextLine;
    OSScTask *unkTask;
    OSMesg msgBuf[8];
    OSMesgQueue queue;
    OSScTask *curTask;
    Gfx *dlist;
    s32 yPos;
    char *version;
    u64 *const retraceCount = &gRetraceCounter64;

    // The initialization order determines which task flag IDO keeps on the stack.
#ifdef VERSION_jpn
    set_curRSPTask_NULL = set_curRDPTask_NULL = FALSE;
#else
    set_curRDPTask_NULL = set_curRSPTask_NULL = FALSE;
#endif

    if (sc->curRSPTask) {
        gCurRSPTaskCounter++;
    }

    if (sc->curRDPTask) {
        gCurRDPTaskCounter++;
    }

    spGfx = NULL;
    dpGfx = NULL;

#ifdef VERSION_jpn
    if (debugMenuEnable && (joyGetPressed(0) & L_TRIG)) {
        osViSwapBuffer(currentScreen);
    }
#endif

    if ((gCurRSPTaskCounter > 10) && (sc->curRSPTask)) {
        if (gCurRSPTaskIsSet) {
            stubbed_printf("scheduler: Looks like the SP has crashed %s", osScGetTaskType(sc->curRSPTask->unk6C));
            osScPrintTaskInfo(sc->curRSPTask);
            if (sc->curRSPTask->list.t.type == M_GFXTASK) {
                spGfx = scLocateGfxCrash(sc, &spPrevFile, &spPrevLine, &spPrevGfx, &spNextFile, &spNextLine,
                                            &spNextGfx);
            }
            gCurRSPTaskIsSet = FALSE;
        }
        gCurRSPTaskCounter = 0;
        set_curRSPTask_NULL = TRUE;
        __osSpSetStatus(SP_SET_HALT | SP_CLR_INTR_BREAK | SP_CLR_SIG0 | SP_CLR_SIG1 | SP_CLR_SIG2 | SP_CLR_SIG3 |
                        SP_CLR_SIG4 | SP_CLR_SIG5 | SP_CLR_SIG6 | SP_CLR_SIG7);
    } else if (sc->curRSPTask) {
        gCurRSPTaskIsSet = TRUE;
    }

    if ((gCurRDPTaskCounter > 10) && (sc->curRDPTask)) {
        if (sc->curRDPTask->unk68 == 0) {
            osSendMesg(sc->curRDPTask->msgQ, &D_800A38B8_A44B8, OS_MESG_BLOCK);
        }
        if (gCurRDPTaskIsSet) {
            stubbed_printf("scheduler: Looks like the DP has crashed %s", osScGetTaskType(sc->curRDPTask->unk6C));
            osScPrintTaskInfo(sc->curRDPTask);
            if (sc->curRDPTask->list.t.type == M_GFXTASK) {
                dpGfx = scLocateGfxCrash(sc, &dpPrevFile, &dpPrevLine, &dpPrevGfx, &dpNextFile, &dpNextLine,
                                            &dpNextGfx);
            }
            gCurRDPTaskIsSet = FALSE;
        }

        set_curRDPTask_NULL = TRUE;
        sc->frameCount = 0;
        gCurRDPTaskCounter = 0;

        __osSpSetStatus(SP_SET_HALT | SP_CLR_INTR_BREAK | SP_CLR_SIG0 | SP_CLR_SIG1 | SP_CLR_SIG2 | SP_CLR_SIG3 |
                        SP_CLR_SIG4 | SP_CLR_SIG5 | SP_CLR_SIG6 | SP_CLR_SIG7);

        osDpSetStatus(DPC_SET_XBUS_DMEM_DMA | DPC_CLR_FREEZE | DPC_CLR_FLUSH | DPC_CLR_TMEM_CTR | DPC_CLR_PIPE_CTR |
                      DPC_CLR_CMD_CTR);
    } else if (sc->curRDPTask) {
        gCurRDPTaskIsSet = TRUE;
    }

    if ((spGfx != NULL) || (dpGfx != NULL)) {
#ifdef VERSION_pal
        version = "0.9";
#elif defined(VERSION_jpn)
        version = "NCL 1.9";
#else
        version = "9.6";
#endif
        osCreateMesgQueue(&queue, msgBuf, ARRAY_COUNT(msgBuf));
        osSetEventMesg(OS_EVENT_SP, &queue, (OSMesg) RSP_DONE_MSG);
        osSetEventMesg(OS_EVENT_DP, &queue, (OSMesg) RDP_DONE_MSG);
        osViSetEvent(&queue, (OSMesg) VIDEO_MSG, 1);
        if (sc->curRSPTask != NULL) {
            curTask = sc->curRSPTask;
        } else {
            curTask = sc->curRDPTask;
        }
        dlist = (Gfx *) curTask->list.t.data_ptr;
        segSetBase(&dlist, 0, 0);
#ifdef VERSION_jpn
        segSetBase(&dlist, 1, (s32) currentScreen);
#else
        segSetBase(&dlist, 1, (s32) otherScreen);
#endif
        segSetBase(&dlist, 2, (s32) otherZbuf);
        segSetBase(&dlist, 4, (s32) currentScreen - 0x500);
        if (spGfx != NULL) {
            diPrintfSetXY(30, 30);
            diPrintf("SP CRASHED, gfx=%x\n", spGfx);
        }
        if (dpGfx != NULL) {
            diPrintfSetXY(30, 70);
            diPrintf("DP CRASHED, gfx=%x\n", dpGfx);
        }
        yPos = 110;
        if (gGfxOverflowed) {
            diPrintfSetXY(30, yPos);
            diPrintf("** GFX overflow **\n");
            yPos += 10;
        }
        if (gMtxOverflowed) {
            diPrintfSetXY(30, yPos);
            diPrintf("** MTX overflow **\n");
            yPos += 10;
        }
        if (gVtxOverflowed) {
            diPrintfSetXY(30, yPos);
            diPrintf("** VTX overflow **\n");
            yPos += 10;
        }
        if (gPolOverflowed) {
            diPrintfSetXY(30, yPos);
            diPrintf("** POL overflow **\n");
            yPos += 10;
        }
        spGfx = NULL;
        dpGfx = NULL;
        diPrintfSetXY(30, yPos + 10);
        diPrintf("Version %s\n", version);
        diPrintfAll(&dlist);
        __osSpSetStatus(SP_SET_HALT | SP_CLR_INTR_BREAK | SP_CLR_SIG0 | SP_CLR_SIG1 | SP_CLR_SIG2 | SP_CLR_SIG3 |
                        SP_CLR_SIG4 | SP_CLR_SIG5 | SP_CLR_SIG6 | SP_CLR_SIG7);
        osDpSetStatus(DPC_SET_XBUS_DMEM_DMA | DPC_CLR_FREEZE | DPC_CLR_FLUSH | DPC_CLR_TMEM_CTR | DPC_CLR_PIPE_CTR |
                      DPC_CLR_CMD_CTR);
        gDPFullSync(dlist++);
        gSPEndDisplayList(dlist++);
        osWritebackDCacheAll();
#ifdef VERSION_jpn
        osViSwapBuffer(currentScreen);
#endif
        osSpTaskLoad(&curTask->list);
        osSpTaskStartGo(&curTask->list);
        while (1) {}
    }

    if (set_curRSPTask_NULL) {
        sc->curRSPTask = NULL;
    }
    if (set_curRDPTask_NULL) {
        sc->curRDPTask = NULL;
    }

    while (osRecvMesg(&sc->cmdQ, (OSMesg *) &rspTask, OS_MESG_NOBLOCK) != -1) {
        __scAppendList(sc, rspTask);
    }

    state = ((sc->curRSPTask == NULL) << 1) | (sc->curRDPTask == NULL);
    if (__scSchedule(sc, &sp, &dp, state) != state) {
        __scExec(sc, sp, dp);
    }

    (*retraceCount)++;

    sc->frameCount += 1;

    if ((sc->unkTask) && (sc->frameCount >= 2)) {
        unkTask = sc->unkTask;
        if (unkTask->msgQ) {
            if ((unkTask->unk68) || (unkTask->msg)) {
                osSendMesg(unkTask->msgQ, unkTask->msg, OS_MESG_BLOCK);
            } else {
                osSendMesg(unkTask->msgQ, &D_800A38B0_A44B0, OS_MESG_BLOCK);
            }
        }
        sc->frameCount = 0;
        sc->unkTask = 0;
    }

    for (client = sc->clientList; client != 0; client = client->next) {
        if (client->id == OS_SC_ID_AUDIO) {
            gNextFrameCount--;
            if (gNextFrameCount <= 0) {
                osSendMesg(client->msgQ, sc, OS_MESG_NOBLOCK);
                if (sc->audioListHead) {
                    scYieldForAudioOrSchedule(sc);
                }
                gNextFrameCount = amAudioMgrGetNextFrameCount();
            }
        } else if (client->id == OS_SC_ID_VIDEO) {
            osSendMesg(client->msgQ, sc, OS_MESG_NOBLOCK);
        }
    }
}

void __scHandleRSP(OSSched *sc) {
    OSScTask *t, *sp = 0, *dp = 0;
    s32 state;

    t = sc->curRSPTask;
    sc->curRSPTask = NULL;

    if ((t->state & OS_SC_YIELD)) {
        if (osSpTaskYielded(&t->list)) {
            t->state |= OS_SC_YIELDED;
            if ((t->flags & OS_SC_TYPE_MASK) == OS_SC_XBUS) {
                /* push the task back on the list */
                t->next = sc->gfxListHead;
                sc->gfxListHead = t;
                if (sc->gfxListTail == 0)
                    sc->gfxListTail = t;
            }
        } else {
            t->state &= ~OS_SC_NEEDS_RSP;
            // The Rare variant in libultra/src/sc/sched.c has the same two empty blocks.
            do { } while (0);
        }
        if ((t->flags & OS_SC_TYPE_MASK) != OS_SC_XBUS) {}
    } else {
        t->state &= ~OS_SC_NEEDS_RSP;
        __scTaskComplete(sc, t);
    }

    state = ((sc->curRSPTask == 0) << 1) | (sc->curRDPTask == 0);
    if ((__scSchedule(sc, &sp, &dp, state)) != state) {
        __scExec(sc, sp, dp);
    }
}

void __scHandleRDP(OSSched *sc) {
    OSScTask *t, *sp = 0, *dp = 0;
    s32 state;

    t = sc->curRDPTask;
    sc->curRDPTask = 0;

    t->state &= ~OS_SC_NEEDS_RDP;

    __scTaskComplete(sc, t);

    state = ((sc->curRSPTask == 0) << 1) | (sc->curRDPTask == 0);
    if ((__scSchedule(sc, &sp, &dp, state)) != state) {
        __scExec(sc, sp, dp);
    }
}

OSScTask *__scTaskReady(OSScTask *t) {
    if (t) {
        /*
         * If there is a pending swap bail out til later (next
         * retrace).
         */
        if (osViGetCurrentFramebuffer() != osViGetNextFramebuffer()) {
            return 0;
        }

        return t;
    }

    return 0;
}

/*
 * __scTaskComplete checks to see if the task is complete (all RCP
 * operations have been performed) and sends the done message to the
 * client if it is.
 */
s32 __scTaskComplete(OSSched *sc, OSScTask *t) {
    if ((t->state & OS_SC_RCP_MASK) == 0) {
        if (t->msgQ) {
            if (t->flags & OS_SC_LAST_TASK) {
                if (sc->frameCount <= 1) {
                    sc->unkTask = t;
                    return 1;
                }
                if (t->unk68 || t->msg) {
                    osSendMesg(t->msgQ, t->msg, OS_MESG_BLOCK);
                } else {
                    osSendMesg(t->msgQ, &D_800A38B0_A44B0, OS_MESG_BLOCK);
                }
                sc->frameCount = 0;
                return 1;
            }
            if (t->unk68 || t->msg) {
                osSendMesg(t->msgQ, t->msg, OS_MESG_BLOCK);
                return 1;
            }
            osSendMesg(t->msgQ, &D_800A38B0_A44B0, OS_MESG_BLOCK);
        }
        return 1;
    }
    return 0;
}

void __scAppendList(OSSched *sc, OSScTask *t) {
    long type = t->list.t.type;

    if (type == M_AUDTASK) {
        if (sc->audioListTail) {
            sc->audioListTail->next = t;
        } else {
            sc->audioListHead = t;
        }

        sc->audioListTail = t;
    } else {
        if (sc->gfxListTail) {
            sc->gfxListTail->next = t;
        } else {
            sc->gfxListHead = t;
        }

        sc->gfxListTail = t;
    }

    t->next = NULL;
    t->state = t->flags & OS_SC_RCP_MASK;
}

void __scExec(OSSched *sc, OSScTask *sp, OSScTask *dp) {
    if (sp) {
        if (sp->list.t.type == M_AUDTASK) {
            osWritebackDCacheAll(); /* flush the cache */
            // gRSPAudTaskFlushTime = osGetCount();
        }

        sp->state &= ~(OS_SC_YIELD | OS_SC_YIELDED);
        osSpTaskLoad(&sp->list);
        osSpTaskStartGo(&sp->list);
        gCurRSPTaskCounter = 0;
        gCurRDPTaskCounter = 0;
        sc->curRSPTask = sp;

        if (sp == dp) {
            sc->curRDPTask = dp;
        }
    }

    if (dp && (dp != sp)) {
        osDpSetNextBuffer(dp->list.t.output_buff, *dp->list.t.output_buff_size);
        sc->curRDPTask = dp;
    }
}

void __scYield(OSSched *sc) {
    if (sc->curRSPTask->list.t.type == M_GFXTASK) {
        sc->curRSPTask->state |= OS_SC_YIELD;
        D_800FE958_B9198 = osGetTime();
        osSpTaskYield();
    }
}


#define assert(EX) ((void) 0)
/*
 * Schedules the tasks to be run on the RCP
 */
s32 __scSchedule(OSSched *sc, OSScTask **sp, OSScTask **dp, s32 availRCP) {
    s32 avail = availRCP;
    OSScTask *gfx = sc->gfxListHead;
    OSScTask *audio = sc->audioListHead;

#ifdef SC_LOGGING
    osLogEvent(l, 517, 3, *sp, *dp, availRCP);
#endif

    if (sc->doAudio && (avail & OS_SC_SP)) {

        if (gfx && (gfx->flags & OS_SC_PARALLEL_TASK)) {
            *sp = gfx;
            avail &= ~OS_SC_SP;
        } else {
            *sp = audio;
            avail &= ~OS_SC_SP;
            sc->doAudio = 0;
            sc->audioListHead = sc->audioListHead->next;
            if (sc->audioListHead == NULL) {
                sc->audioListTail = NULL;
            }
        }
    } else {
#ifdef SC_LOGGING
        osLogEvent(l, 520, 1, gfx);
#endif
        if (__scTaskReady(gfx)) {

#ifdef SC_LOGGING
            osLogEvent(l, 522, 3, gfx, gfx->state, gfx->flags);
#endif
            switch (gfx->flags & OS_SC_TYPE_MASK) {
                case (OS_SC_XBUS):
                    if (gfx->state & OS_SC_YIELDED) {
#ifdef SC_LOGGING
                        osLogEvent(l, 518, 0);
#endif
                        /* can hit this if RDP finishes at yield req */
                        /* assert(gfx->state & OS_SC_DP); */

                        if (avail & OS_SC_SP) { /* if SP is available */
#ifdef SC_LOGGING
                            osLogEvent(l, 519, 0);
#endif
                            *sp = gfx;
                            avail &= ~OS_SC_SP;

                            if (gfx->state & OS_SC_DP) { /* if it needs DP */
                                *dp = gfx;
                                avail &= ~OS_SC_DP;

                                if ((avail & OS_SC_DP) == 0) {
                                    assert(sc->curRDPTask == gfx);
                                }
                            }

                            sc->gfxListHead = sc->gfxListHead->next;
                            if (sc->gfxListHead == NULL) {
                                sc->gfxListTail = NULL;
                            }
                        }
                    } else {
                        if (avail == (OS_SC_SP | OS_SC_DP)) {
                            *sp = *dp = gfx;
                            avail &= ~(OS_SC_SP | OS_SC_DP);
                            sc->gfxListHead = sc->gfxListHead->next;
                            if (sc->gfxListHead == NULL) {
                                sc->gfxListTail = NULL;
                            }
                        }
                    }

                    break;

                case (OS_SC_DRAM):
                case (OS_SC_DP_DRAM):
                case (OS_SC_DP_XBUS):
                    if (gfx->state & OS_SC_SP) { /* if needs SP */
                        if (avail & OS_SC_SP) {  /* if SP is available */
                            *sp = gfx;
                            avail &= ~OS_SC_SP;
                        }
                    }
                    // This is else if in libreultra, and it's the only difference
                    if (gfx->state & OS_SC_DP) { /* if needs DP */
                        if (avail & OS_SC_DP) {  /* if DP available */
                            *dp = gfx;
                            avail &= ~OS_SC_DP;
                            sc->gfxListHead = sc->gfxListHead->next;
                            if (sc->gfxListHead == NULL) {
                                sc->gfxListTail = NULL;
                            }
                        }
                    }
                    break;

                case (OS_SC_SP_DRAM):
                case (OS_SC_SP_XBUS):
                default:
                    break;
            }
        }
    }

    if (avail != availRCP) {
        avail = __scSchedule(sc, sp, dp, avail);
    }

    return avail;
}
