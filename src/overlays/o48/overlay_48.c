// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define blurOn rl_blurOn
#define blurTaskActive rl_blurTaskActive
#define viGetTrippleBuffer rl_viGetTrippleBuffer
#define viGetCurrentSize rl_viGetCurrentSize
#define extraScreen rl_extraScreen
#define currentScreen rl_currentScreen
#define otherZbuf rl_otherZbuf
#define segSetBase rl_segSetBase
#define camSetNo rl_camSetNo
#define camSetView rl_camSetView

#include "common.h"
#include "camera.h"
#include "gameVi.h"
#include "main.h"
#include "memory.h"
#include "overlays/overlay48.h"
#include "rcpFast3d.h"

#define BLUR_GFX_SIZE 0x2000
#define BLUR_STRIP_HEIGHT 4 // Lines copied by each texture load.
#define BLUR_TASK_TYPE 5

extern s32 blurOn;
extern s32 *extraScreen;

extern void rl_rcpInitSp(Gfx **dList);
extern void rl_rcpInitDpNoSize(Gfx **dList);
extern s32 rl_rcpFast3d(Gfx *dList, Gfx *dListEnd, s32 taskType, void *framebuffer);

// This exported function is also called through the import table.
extern void rl_blurFree(void);

Gfx *gBlurDLists[2] = { NULL, NULL };
s32 gBlurWhichDList = 0;
u8 gBlurAlpha = 100;

Gfx *gBlurDListStart;
Gfx *gBlurDListEnd;
s32 *gBlurScreen;

void blurInit(void) {
    rl_blurFree();
    gBlurDLists[0] = (Gfx *) mmAlloc(BLUR_GFX_SIZE, COLOUR_TAG_WHITE);
    gBlurDLists[1] = (Gfx *) mmAlloc(BLUR_GFX_SIZE, COLOUR_TAG_WHITE);
    gBlurWhichDList = 0;
    blurOn = TRUE;
}

void blurFree(void) {
    if (gBlurDLists[0] != NULL) {
        mmFree(gBlurDLists[0]);
    }
    if (gBlurDLists[1] != NULL) {
        mmFree(gBlurDLists[1]);
    }
    gBlurDLists[0] = NULL;
    gBlurDLists[1] = NULL;
    gBlurDListStart = NULL;
    gBlurDListEnd = NULL;
    blurOn = FALSE;
    blurTaskActive = FALSE;
}

void _AutoExit00048(void) {
    rl_blurFree();
}

void blurUpdate(s32 updateRate) {
    u32 y;
    s32 rows;
    u32 width;
    u32 height;
    u16 *screen;
    Gfx *dList;

    gBlurDListStart = NULL;
    if (viGetTrippleBuffer()) {
        dList = gBlurDLists[gBlurWhichDList];
        viGetCurrentSize((s32 *) &width, (s32 *) &height);
        gBlurDListStart = dList;
        gBlurScreen = extraScreen;
        segSetBase(&dList, 0, 0);
        segSetBase(&dList, 1, (s32) extraScreen);
        segSetBase(&dList, 2, (s32) otherZbuf);
        rl_rcpInitSp(&dList);
        rl_rcpInitDpNoSize(&dList);
        gSPClearGeometryMode(dList++, G_ZBUFFER | G_FOG);
        gDPSetColorImage(dList++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, OS_K0_TO_PHYSICAL(extraScreen));
        gDPSetScissor(dList++, G_SC_NON_INTERLACE, 0, 0, width, height);
        gDkrDisableBillboard(dList++);
        gDPPipeSync(dList++);
        gSPClearGeometryMode(dList++, G_CULL_FRONT);
        gDPSetBlendColor(dList++, 0, 0, 0, 100);
        gDPSetPrimColor(dList++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor(dList++, 255, 255, 255, gBlurAlpha);
#if !defined(VERSION_jpn) && !defined(VERSION_pal)
        camSetNo(0);
        camSetView(&dList, NULL);
#endif
        gDPPipeSync(dList++);
        gSPClearGeometryMode(dList++, G_ZBUFFER | G_FOG);
        gSPSetGeometryMode(dList++, G_SHADE | G_SHADING_SMOOTH);
        gDPSetCombineLERP(dList++, 0, 0, 0, TEXEL0, 0, 0, 0, PRIMITIVE, 0, 0, 0, TEXEL0, 0, 0, 0, ENVIRONMENT);
        gDPSetOtherMode(dList++, JFG_OMH_COPY_POINT_NOPERSP | G_CYC_1CYCLE,
                        DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2);
        y = 0;
        screen = (u16 *) currentScreen;
        for (; y < height; y += rows) {
            rows = height - y;
            if (rows > BLUR_STRIP_HEIGHT) {
                rows = BLUR_STRIP_HEIGHT;
            }
            gDPLoadTextureBlock(dList++, screen, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, rows, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(dList++, 0, y << 2, width << 2, (y + rows) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10,
                                1 << 10);
            screen += width * rows;
        }
        gDPFullSync(dList++);
        gSPEndDisplayList(dList++);
        gBlurDListEnd = dList;
    }
}

void blurTask(void) {
    if (gBlurDListStart != NULL) {
        rl_rcpFast3d(gBlurDListStart, gBlurDListEnd, BLUR_TASK_TYPE, gBlurScreen);
        blurTaskActive = TRUE;
        gBlurWhichDList ^= 1;
    }
}
