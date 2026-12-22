// RunLink resolves these imports on load. Keep the original header prototypes.
#define viGetCurrentSize rl_viGetCurrentSize
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define osRecvMesg rl_osRecvMesg
#define objGetObjList rl_objGetObjList
#define segSetBase rl_segSetBase
#define texDPInit rl_texDPInit
#define camSetNo rl_camSetNo
#define camSetView rl_camSetView
#define sprSetTextureFilter rl_sprSetTextureFilter
#define otherZbuf rl_otherZbuf
#define refractDoneMsgQueue rl_refractDoneMsgQueue
#define refractTaskActive rl_refractTaskActive

#include "common.h"
#include "camera.h"
#include "gameVi.h"
#include "main.h"
#include "memory.h"
#include "objects.h"
#include "rcpFast3d.h"
#include "textures.h"

#define REFRACT_GFX_COUNT 384
#define REFRACT_MTX_COUNT 48
#define REFRACT_VTX_COUNT 96

extern s32 *rl_refractBuffers[2];
extern s32 *rl_refractCurrentBuffer;
extern s32 rl_refractDelay;
extern s32 rl_refractWhichBuffer;
extern s32 rl_refractThisObject;

extern void rl_rcpInitSp(Gfx **dList);
extern void rl_rcpInitDpNoSize(Gfx **dList);
extern s32 rl_rcpFast3d(Gfx *dList, Gfx *dListEnd, s32 taskType, s32 *buffer);
extern void rl_trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *arg3, u8 *red, u8 *green, u8 *blue, s8 *arg7);
extern void rl_objPrintObject(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj);
extern void rl_refractOutputAssembler(void);

// These two exported functions are also called through the import table.
extern void rl_refractFreeAll(void);
extern void rl_CreateRefractTask(void);

s32 gRefractBufferAlloc; // Unaligned address returned by mmAlloc.
Gfx gRefractDLists[2][REFRACT_GFX_COUNT];
Mtx gRefractMatrices[2][REFRACT_MTX_COUNT];
Vertex gRefractVertices[2][REFRACT_VTX_COUNT];
Gfx *gRefractDListEnds[2];
u8 gRefractLoaded;
s32 Skips[0x400]; // Unused here. The name and offset come from the symbol list.

void refractInit(void) {
    u32 width;
    u32 height;
    s32 buffer;
    OSMesg msg = NULL;

    if (!gRefractLoaded) {
        refractTaskActive = FALSE;
        rl_refractWhichBuffer = 0;
        rl_refractDelay = 2;
        gRefractBufferAlloc = 0;
        viGetCurrentSize((s32 *) &width, (s32 *) &height);
        gRefractBufferAlloc = (s32) mmAlloc((width * height * 4) + 0x40, COLOUR_TAG_WHITE);
        if (gRefractBufferAlloc != 0) {
            // Round up to the next 64 byte boundary.
            if (gRefractBufferAlloc & 0x3F) {
                buffer = (gRefractBufferAlloc & ~0x3F) + 0x40;
            } else {
                buffer = gRefractBufferAlloc;
            }
            rl_refractBuffers[0] = (s32 *) buffer;
            rl_refractBuffers[1] = (s32 *) (buffer + (width * height * 2));
            rl_refractCurrentBuffer = rl_refractBuffers[rl_refractWhichBuffer];
            while (osRecvMesg(&refractDoneMsgQueue, &msg, OS_MESG_NOBLOCK) == 0) {}
            gRefractLoaded = TRUE;
        } else {
            rl_refractFreeAll();
        }
    }
}

void refractFreeAll(void) {
    if (gRefractBufferAlloc != 0) {
        mmFree((void *) gRefractBufferAlloc);
        gRefractBufferAlloc = 0;
    }
}

void _AutoExit00002(void) {
    rl_refractFreeAll();
}

void CreateRefractTask(void) {
    Gfx *dList;
    Mtx *mtx;
    Vertex *vtx;
    u32 width;
    u32 height;
    s32 first;
    s32 last;
    s32 i;
    Object **objList;
    Object *obj;
    s16 fogNear;
    s16 fogFar;
    s16 fogUnk18;
    u8 red;
    u8 green;
    u8 blue;
    s8 fogUnk33;
    Object_Racer *racer;
    Object *target;

    objList = objGetObjList(&first, &last);
    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    dList = gRefractDLists[rl_refractWhichBuffer];
    mtx = gRefractMatrices[rl_refractWhichBuffer];
    vtx = gRefractVertices[rl_refractWhichBuffer];
    segSetBase(&dList, 0, 0);
    segSetBase(&dList, 1, (s32) rl_refractBuffers[rl_refractWhichBuffer]);
    segSetBase(&dList, 2, (s32) otherZbuf);
    rl_rcpInitSp(&dList);
    rl_rcpInitDpNoSize(&dList);
    gSPClearGeometryMode(dList++, G_ZBUFFER);
    gDPSetColorImage(dList++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                     OS_K0_TO_PHYSICAL(rl_refractBuffers[rl_refractWhichBuffer]));
    gDPSetScissor(dList++, G_SC_NON_INTERLACE, 0, 0, width, height);
    gDkrDisableBillboard(dList++);
    gDPSetFillColor(dList++, 0);
    gDPSetCycleType(dList++, G_CYC_FILL);
    gDPFillRectangle(dList++, 0, 0, width - 1, height - 1);
    gDPPipeSync(dList++);
    texDPInit(&dList);
    gDkrDisableBillboard(dList++);
    gSPClearGeometryMode(dList++, G_CULL_FRONT);
    gDPSetBlendColor(dList++, 0, 0, 0, 100);
    gDPSetPrimColor(dList++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(dList++, 255, 255, 255, 0);
    gDPPipeSync(dList++);
    camSetNo(0);
    camSetView(&dList, &mtx);
    gDPPipeSync(dList++);
    rl_trackGetFog(0, &fogNear, &fogFar, &fogUnk18, &red, &green, &blue, &fogUnk33);
    gDPSetFogColor(dList++, red, green, blue, 255);
    gSPFogPosition(dList++, fogNear, fogFar);
    sprSetTextureFilter(0);
    for (i = first; i < last; i++) {
        obj = objList[i];
        if (obj->behaviorId == 24) {
            racer = obj->racer;
            target = (Object *) racer->unk24;
            if (target != NULL) {
                racer = target->racer;
                if (racer->unk2C == 230) {
                    rl_refractThisObject = TRUE;
                    rl_objPrintObject(&dList, &mtx, &vtx, obj);
                    rl_refractThisObject = FALSE;
                }
            }
        }
    }
    gSPSelectMatrixDKR(dList++, G_MTX_DKR_INDEX_0);
    gDPFullSync(dList++);
    gSPEndDisplayList(dList++);
    gRefractDListEnds[rl_refractWhichBuffer] = dList;
    sprSetTextureFilter(1);
}

void refractTick(void) {
    rl_CreateRefractTask();
    rl_rcpFast3d(gRefractDLists[rl_refractWhichBuffer], gRefractDListEnds[rl_refractWhichBuffer], 4,
                 rl_refractBuffers[rl_refractWhichBuffer]);
    rl_refractWhichBuffer ^= 1;
    rl_refractCurrentBuffer = rl_refractBuffers[rl_refractWhichBuffer];
    refractTaskActive = TRUE;
}

void refractOutput(void) {
    rl_refractOutputAssembler();
}
