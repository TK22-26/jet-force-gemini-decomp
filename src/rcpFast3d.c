#include "rcpFast3d.h"
#include "common.h"
#include "PR/ucode.h"
#include "camera.h"
#include "gameVi.h"
#include "textures.h"
#include "overlays/overlay4.h"

/* Task type passed to rcpFast3d. Selects the task buffer and completion queue. */
#define RCP_TASK_GAME 0
#define RCP_TASK_CLONE 3
#define RCP_TASK_REFRACT 4
#define RCP_TASK_BLUR 5

/* rcpTileWriteX flags. The low byte selects the render mode pair. */
#define TILE_FLIP_X 0x1000
#define TILE_FLIP_Y 0x2000

/* Size: 0x0C */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

typedef void (*BackgroundDrawFunc)(Gfx **dList, Mtx **mtx);

extern u64 D_8009F250_9FE50[]; // rspboot text start
extern u64 D_8009F3D0_9FFD0[]; // F3DDKR DRAM text start, same address as rspbootTextEnd
extern u64 D_800B0350_B0F50[]; // F3DDKR data
extern u64 D_800FFE40_B2840[]; // Task yield buffer

extern s32 D_800A35BC_A41BC;                // Border fill colour, two RGBA5551 pixels
extern s32 D_800A35C0_A41C0;                // Mosaic horizontal shift per row
extern TextureHeader *D_800A35C4_A41C4;     // Mosaic texture 1
extern TextureHeader *D_800A35C8_A41C8;     // Mosaic texture 2
extern s32 D_800A35CC_A41CC;                // Chequer background enabled
extern BackgroundDrawFunc D_800A35D0_A41D0; // Custom background callback
extern s32 D_800A35D4_A41D4;
extern s32 D_800A35D8_A41D8;
extern s32 D_800A35DC_A41DC;
extern s32 D_800A35E0_A41E0;
extern OSScMsg D_800A35EC_A41EC;
extern OSScMsg D_800A3610_A4210;
extern OSScMsg D_800A3634_A4234;
extern Gfx D_800A3658_A4258[];
extern Gfx D_800A3698_A4298[];
extern Gfx D_800A3718_A4318[];
extern Gfx D_800A3760_A4360[];
extern Gfx D_800A37A8_A43A8[];
extern Gfx D_800A37F0_A43F0[];
extern Gfx D_800A3828_A4428[]; // Render mode pairs, opaque colour
extern Gfx D_800A3868_A4468[]; // Render mode pairs, translucent colour

extern u64 D_800FE080_B88C0[]; // RSP matrix stack
extern OSMesgQueue D_800FE480_B8CC0;
extern OSMesg D_800FE498_B8CD8[];
extern OSMesgQueue D_800FE4A0_B8CE0;
extern OSMesg D_800FE4D0_B8D10[];
extern OSMesg D_800FE4F0_B8D30[];
extern u8 D_800FE510_B8D50;
extern u8 D_800FE511_B8D51;
extern u8 D_800FE512_B8D52;
extern u8 D_800FE513_B8D53;
extern u8 D_800FE514_B8D54;
extern u8 D_800FE515_B8D55;
extern u8 D_800FE516_B8D56;
extern u8 D_800FE517_B8D57;
extern u32 D_800FE518_B8D58;
extern u32 D_800FE51C_B8D5C;
extern OSScTask D_800FE520_B8D60[2];
extern OSScTask D_800FE600_B8E40[2];
extern OSScTask D_800FE6E0_B8F20[2];
extern OSScTask D_800FE7C0_B9000[2];
extern OSMesgQueue *D_800FE8A0_B90E0;
extern OSMesgQueue cloneDoneMsgQueue;
extern OSMesg D_800FE8C0_B9100[];
extern OSMesg D_800FE8F8_B9138[];
extern OSMesg D_800FE930_B9170[];

s32 camIsUserView(s32 camNo);
s32 camGetVisibleUserView(s32 camNo, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
TextureHeader *texFrame(TextureHeader *texHead, s32 offset);

void rcpMosaicClear(Gfx **dList);
void rcpCheckClear(Gfx **dList);

/**
 * Fills in a graphics task and sends it to the scheduler.
 */
s32 rcpFast3d(Gfx *dlBegin, Gfx *dlEnd, s32 taskType, void *framebuffer) {
    OSScTask *task;
    s32 flags;

    D_800A35E4_A41E4 = TRUE;
    flags = OS_SC_NEEDS_RSP | OS_SC_NEEDS_RDP;
    switch (taskType) {
        case RCP_TASK_GAME:
            task = &D_800FE520_B8D60[D_800A35D4_A41D4];
            D_800A35D4_A41D4 ^= 1;
            flags = OS_SC_NEEDS_RSP | OS_SC_NEEDS_RDP | OS_SC_LAST_TASK;
            task->msgQ = &D_800FE4B8_B8CF8;
            task->unk58 = 0xFF0000FF;
            task->unk5C = 0xFF0000FF;
            task->unk6C = 2;
            break;
        case RCP_TASK_CLONE:
            task = &D_800FE600_B8E40[D_800A35D8_A41D8];
            D_800A35D8_A41D8 ^= 1;
            task->msgQ = &cloneDoneMsgQueue;
            task->msg = (OSMesg) &D_800A35EC_A41EC;
            task->unk58 = 0xFF00FFFF;
            task->unk5C = 0xFF00FFFF;
            task->unk6C = 5;
            break;
        case RCP_TASK_REFRACT:
            task = &D_800FE6E0_B8F20[D_800A35DC_A41DC];
            D_800A35DC_A41DC ^= 1;
            task->msgQ = &refractDoneMsgQueue;
            task->msg = (OSMesg) &D_800A3610_A4210;
            task->unk58 = 0xFFFF00FF;
            task->unk5C = 0xFFFF00FF;
            task->unk6C = 6;
            break;
        case RCP_TASK_BLUR:
            task = &D_800FE7C0_B9000[D_800A35E0_A41E0];
            D_800A35E0_A41E0 ^= 1;
            task->msgQ = &D_800FE918_B9158;
            task->msg = (OSMesg) &D_800A3634_A4234;
            task->unk58 = 0x00FF00FF;
            task->unk5C = 0x00FF00FF;
            task->unk6C = 7;
            break;
    }

    task->unk68 = 0;
    task->list.t.dram_stack = D_800FE080_B88C0;
    task->list.t.dram_stack_size = SP_DRAM_STACK_SIZE8;
    task->list.t.yield_data_ptr = D_800FFE40_B2840;
    task->list.t.yield_data_size = 0xA00;
    task->flags = flags;
    task->list.t.data_ptr = (u64 *) dlBegin;
    task->list.t.data_size = dlEnd - dlBegin; // Counts commands, not bytes
    task->list.t.type = M_GFXTASK;
    task->list.t.flags = OS_TASK_DP_WAIT;
    task->list.t.ucode_boot = D_8009F250_9FE50;
    task->list.t.ucode_boot_size = (s32) rspbootTextEnd - (s32) D_8009F250_9FE50;
    task->list.t.ucode = D_8009F3D0_9FFD0;
    task->list.t.ucode_data = D_800B0350_B0F50;
    task->list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    task->list.t.output_buff = NULL;
    task->list.t.output_buff_size = 0;
    task->next = NULL;
    task->framebuffer = framebuffer;
    task->unk60 = 0xFF;
    task->unk64 = 0xFF;

    osWritebackDCacheAll();
    osSendMesg(D_800FE8A0_B90E0, (OSMesg) task, OS_MESG_BLOCK);
    return 0;
}

s32 rcpWaitDP(void) {
    s32 *unkMsg = NULL;
    s32 *refractDoneMsg = NULL;
    s32 *blurDoneMsg = NULL;

    if (D_800A35E4_A41E4 == FALSE) {
        return 0;
    }
    osRecvMesg(&D_800FE4B8_B8CF8, (OSMesg) &unkMsg, OS_MESG_BLOCK);
    if (blurTaskActive) {
        osRecvMesg(&D_800FE918_B9158, (OSMesg) &blurDoneMsg, OS_MESG_BLOCK);
        blurTaskActive = FALSE;
    }
    if (refractTaskActive) {
        osRecvMesg(&refractDoneMsgQueue, (OSMesg) &refractDoneMsg, OS_MESG_BLOCK);
        refractTaskActive = FALSE;
    }
    if (cloneTaskActive) {
        cloneTasksQueueAndWait();
        cloneTaskActive = FALSE;
    }
    D_800A35E4_A41E4 = FALSE;
    return unkMsg[1];
}

/**
 * Sets the primitive colour for the cyclemode fillrect background.
 */
void rcpSetScreenColour(u8 red, u8 green, u8 blue) {
    sBackgroundPrimColourR = red;
    sBackgroundPrimColourG = green;
    sBackgroundPrimColourB = blue;
}

/**
 * Sets the fill colour drawn behind the user view.
 */
void rcpSetBorderColour(s32 red, s32 green, s32 blue) {
    D_800A35BC_A41BC = GPACK_RGBA5551(red, green, blue, 1);
    D_800A35BC_A41BC |= D_800A35BC_A41BC << 16;
}

/**
 * Clears part of the depth buffer. The horizontal range is widened to four pixel boundaries.
 */
void rcpClearZBuffer(Gfx **dList, u32 width, u32 height, s32 x1, s32 y1, s32 x2, s32 y2) {
    Gfx *gfx;

    if (otherZbuf != NULL && x1 < x2 && y1 < y2) {
        gfx = *dList;
        x1 &= ~3;
        x2 = (x2 + 3) & ~3;
        gDPPipeSync(gfx++);
        gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, width - 1, height - 1);
        gDPSetOtherMode(gfx++, G_DKR_BLENDMASK | G_CYC_FILL, 0);
        gDPSetColorImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, 0x02000000);
        gDPSetFillColor(gfx++, (GPACK_ZDZ(G_MAXFBZ, 0) << 16) | GPACK_ZDZ(G_MAXFBZ, 0));
        gDPFillRectangle(gfx++, x1, y1, x2, y2);
        gDPPipeSync(gfx++);
        gDPSetColorImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, 0x01000000);
        *dList = gfx;
    }
}

/**
 * Clears the depth buffer and draws the current background.
 */
void rcpClearScreen(Gfx **dList, Mtx **mtx, s32 drawBackground) {
    s32 width;
    s32 height;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;

    viGetCurrentSize(&width, &height);
    rcpClearZBuffer(dList, width, height, 0, 0, width, height);
    if (drawBackground) {
        if (camIsUserView(0)) {
            if (D_800A35CC_A41CC) {
                rcpCheckClear(dList);
            } else if (D_800A35C4_A41C4) {
                rcpMosaicClear(dList);
            } else if (D_800A35D0_A41D0) {
                D_800A35D0_A41D0(dList, mtx);
            } else {
                gDPSetFillColor((*dList)++, D_800A35BC_A41BC);
                gDPFillRectangle((*dList)++, 0, 0, width - 1, height - 1);
            }
            if (camGetVisibleUserView(0, &x1, &y1, &x2, &y2)) {
                gDPSetCycleType((*dList)++, G_CYC_1CYCLE);
                gDPSetPrimColor((*dList)++, 0, 0, sBackgroundPrimColourR, sBackgroundPrimColourG,
                                sBackgroundPrimColourB, 255);
                gDPSetCombineMode((*dList)++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
                gDPSetRenderMode((*dList)++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
                gDPFillRectangle((*dList)++, x1, y1, x2, y2);
            }
        } else {
            if (D_800A35CC_A41CC) {
                rcpCheckClear(dList);
            } else if (D_800A35C4_A41C4) {
                rcpMosaicClear(dList);
            } else if (D_800A35D0_A41D0) {
                D_800A35D0_A41D0(dList, mtx);
            } else {
                gDPSetFillColor((*dList)++, (GPACK_RGBA5551(sBackgroundPrimColourR, sBackgroundPrimColourG,
                                                            sBackgroundPrimColourB, 1)
                                             << 16) |
                                                GPACK_RGBA5551(sBackgroundPrimColourR, sBackgroundPrimColourG,
                                                               sBackgroundPrimColourB, 1));
                gDPFillRectangle((*dList)++, 0, 0, width - 1, height - 1);
            }
        }
    }
    gDPPipeSync((*dList)++);
    camSetScissor(dList);
}

/**
 * Points the RDP at the current colour and depth buffers and resets its render state.
 */
void rcpInitDp(Gfx **dList) {
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    gDPPipeSync((*dList)++);
    gDPSetColorImage((*dList)++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, 0x01000000);
    gDPSetDepthImage((*dList)++, 0x02000000);
    gSPDisplayList((*dList)++, D_800A3698_A4298);
}

/**
 * Resets the RDP render state without changing the colour and depth buffers.
 */
void rcpInitDpNoSize(Gfx **dList) {
    gSPDisplayList((*dList)++, D_800A3698_A4298);
}

/**
 * Resets the RSP geometry and clipping state.
 */
void rcpInitSp(Gfx **dList) {
    gSPDisplayList((*dList)++, D_800A3658_A4258);
}

/**
 * Creates the graphics task message queues.
 */
void rcpInit(OSSched *sc) {
    D_800FE8A0_B90E0 = osScGetInterruptQ(sc);
    osCreateMesgQueue(&D_800FE480_B8CC0, D_800FE498_B8CD8, 1);
    osCreateMesgQueue(&D_800FE4A0_B8CE0, D_800FE4D0_B8D10, 8);
    osCreateMesgQueue(&D_800FE4B8_B8CF8, D_800FE4F0_B8D30, 8);
    osCreateMesgQueue(&cloneDoneMsgQueue, D_800FE8C0_B9100, 8);
    osCreateMesgQueue(&refractDoneMsgQueue, D_800FE8F8_B9138, 8);
    osCreateMesgQueue(&D_800FE918_B9158, D_800FE930_B9170, 8);
}

/**
 * Tiles one texture, or alternating rows of two textures, across the screen.
 * x is compared as unsigned, so a row with a nonzero shift starts out of range and isn't drawn.
 */
void rcpMosaicClear(Gfx **dList) {
    s32 x;
    u32 y;
    s32 xShift;
    s32 texWidth;
    s32 texHeight;
    s32 rowHeight;
    u32 width;
    u32 height;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    gSPDisplayList((*dList)++, D_800A3718_A4318);
    if (D_800A35C8_A41C8 == NULL) {
        gDkrDmaDisplayList((*dList)++, OS_K0_TO_PHYSICAL(D_800A35C4_A41C4->cmd), D_800A35C4_A41C4->numberOfCommands);
        width <<= 2;
        height <<= 2;
        texWidth = D_800A35C4_A41C4->width << 2;
        texHeight = D_800A35C4_A41C4->height << 2;
        for (xShift = 0, y = 0; y < height; y += texHeight, xShift = (xShift + D_800A35C0_A41C0) & (texWidth - 1)) {
            for (x = -xShift; (u32) x < width; x += texWidth) {
                if (x < 0) {
                    gSPTextureRectangle((*dList)++, 0, y, x + texWidth, y + texHeight, 0, -(x << 3), 0, 1024, 1024);
                } else {
                    gSPTextureRectangle((*dList)++, x, y, x + texWidth, y + texHeight, 0, 0, 0, 1024, 1024);
                }
            }
        }
    } else {
        gDkrDmaDisplayList((*dList)++, OS_K0_TO_PHYSICAL(D_800A35C4_A41C4->cmd), D_800A35C4_A41C4->numberOfCommands);
        width <<= 2;
        height <<= 2;
        texWidth = D_800A35C4_A41C4->width << 2;
        texHeight = D_800A35C4_A41C4->height << 2;
        rowHeight = (D_800A35C8_A41C8->height << 2) + texHeight;
        for (y = 0, xShift = 0; y < height; y += rowHeight, xShift = (xShift + D_800A35C0_A41C0) & (texWidth - 1)) {
            for (x = -xShift; (u32) x < width; x += texWidth) {
                if (x < 0) {
                    gSPTextureRectangle((*dList)++, 0, y, x + texWidth, y + texHeight, 0, -(x << 3), 0, 1024, 1024);
                } else {
                    gSPTextureRectangle((*dList)++, x, y, x + texWidth, y + texHeight, 0, 0, 0, 1024, 1024);
                }
            }
        }
        gDkrDmaDisplayList((*dList)++, OS_K0_TO_PHYSICAL(D_800A35C8_A41C8->cmd), D_800A35C8_A41C8->numberOfCommands);
        width <<= 2;
        height <<= 2;
        y = texHeight;
        texHeight = D_800A35C8_A41C8->height << 2;
        for (xShift = 0; y < height; y += rowHeight, xShift = (xShift + D_800A35C0_A41C0) & (texWidth - 1)) {
            for (x = -xShift; (u32) x < width; x += texWidth) {
                if (x < 0) {
                    gSPTextureRectangle((*dList)++, 0, y, x + texWidth, y + texHeight, 0, -(x << 3), 0, 1024, 1024);
                } else {
                    gSPTextureRectangle((*dList)++, x, y, x + texWidth, y + texHeight, 0, 0, 0, 1024, 1024);
                }
            }
        }
    }
    gDPPipeSync((*dList)++);
}

/**
 * Fills the screen with a two colour chequer pattern.
 */
void rcpCheckClear(Gfx **dList) {
    u32 x;
    u32 y;
    u32 odd;
    u32 width;
    u32 height;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    gSPDisplayList((*dList)++, D_800A3760_A4360);
    gDPSetPrimColor((*dList)++, 0, 0, D_800FE510_B8D50, D_800FE511_B8D51, D_800FE512_B8D52, D_800FE513_B8D53);
    for (y = 0, odd = 0; y < height; y += D_800FE51C_B8D5C, odd ^= 1) {
        for (x = odd * D_800FE518_B8D58; x < width; x += D_800FE518_B8D58 * 2) {
            gDPFillRectangle((*dList)++, x, y, x + D_800FE518_B8D58, y + D_800FE51C_B8D5C);
        }
    }
    gDPSetPrimColor((*dList)++, 0, 0, D_800FE514_B8D54, D_800FE515_B8D55, D_800FE516_B8D56, D_800FE517_B8D57);
    for (y = 0, odd = 1; y < height; y += D_800FE51C_B8D5C, odd ^= 1) {
        for (x = odd * D_800FE518_B8D58; x < width; x += D_800FE518_B8D58 * 2) {
            gDPFillRectangle((*dList)++, x, y, x + D_800FE518_B8D58, y + D_800FE51C_B8D5C);
        }
    }
    gDPPipeSync((*dList)++);
}

/**
 * Draws a list of textures as unscaled texture rectangles. The list ends with a NULL texture.
 */
void rcpTileWrite(Gfx **dList, DrawTexture *element, s32 xPos, s32 yPos, u8 red, u8 green, u8 blue, u8 alpha) {
    s32 i;
    s32 ulx;
    s32 uly;
    s32 lrx;
    s32 lry;
    s32 s;
    s32 t;
    TextureHeader *tex;
    Gfx *gfx;

    gfx = *dList;
    gSPDisplayList(gfx++, D_800A37A8_A43A8);
    gDPSetPrimColor(gfx++, 0, 0, red, green, blue, alpha);
    xPos <<= 2;
    yPos <<= 2;
    for (i = 0; (tex = element[i].texture) != NULL; i++) {
        ulx = (element[i].xOffset << 2) + xPos;
        uly = (element[i].yOffset << 2) + yPos;
        lrx = (tex->width << 2) + ulx;
        lry = (tex->height << 2) + uly;
        if (lrx > 0 && lry > 0) {
            s = 0;
            t = 0;
            if (ulx < 0) {
                s = -(ulx << 3);
                ulx = 0;
            }
            if (uly < 0) {
                t = -(uly << 3);
                uly = 0;
            }
            gfx->words.w0 = tex->cmd->words.w0;
            gfx->words.w1 = OS_K0_TO_PHYSICAL(texFrame(tex, element[i].frameOffset));
            gfx++;
            gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(tex->cmd + 1), (u32) (tex->numberOfCommands - 1));
            gSPTextureRectangle(gfx++, ulx, uly, lrx, lry, 0, s, t, 1024, 1024);
        }
    }
    gDPPipeSync(gfx++);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    *dList = gfx;
}

/**
 * Draws a list of textures as texture rectangles with scaling and mirroring.
 */
void rcpTileWriteX(Gfx **dList, DrawTexture *element, f32 xPos, f32 yPos, f32 xScale, f32 yScale, u32 colour,
                   s32 flags) {
    s32 i;
    TextureHeader *tex;
    Gfx *gfx;
    Gfx *cmd;
    s32 x;
    s32 y;
    s32 width = 0;
    s32 height = 0;
    s32 flipX;
    s32 ulx;
    s32 uly;
    s32 lrx;
    s32 lry;
    s32 s;
    s32 t;
    s32 dsdx;
    s32 dtdy;
    s32 flipY;

    gfx = *dList;
    viGetCurrentSize(&width, &height);
    height <<= 2;
    width <<= 2;
    if ((colour & 0xFF) == 0xFF) {
        cmd = &D_800A3828_A4428[(flags & 0xFF) * 2];
    } else {
        cmd = &D_800A3868_A4468[(flags & 0xFF) * 2];
    }
    gSPDisplayList(gfx++, D_800A37F0_A43F0);
    gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(cmd), 2);
    gDPSetPrimColorRGBA(gfx++, colour);
    x = xPos * 4.0f;
    y = yPos * 4.0f;
    xScale *= 4.0f;
    yScale *= 4.0f;
    for (i = 0; (tex = element[i].texture) != NULL; i++) {
        flipX = flags & TILE_FLIP_X;
        flipY = flags & TILE_FLIP_Y;
        if (!flipX) {
            ulx = (s32) (element[i].xOffset * xScale) + x;
        } else {
            lrx = x - (s32) (element[i].xOffset * xScale);
            ulx = lrx - (s32) (tex->width * xScale);
        }
        if (!flipY) {
            uly = (s32) (element[i].yOffset * yScale) + y;
        } else {
            lry = y - (s32) (element[i].yOffset * yScale);
            uly = lry - (s32) (tex->height * yScale);
        }
        if (ulx < width && uly < height) {
            if (!flipX) {
                lrx = (s32) (tex->width * xScale) + ulx;
            }
            if (!flipY) {
                lry = (s32) (tex->height * yScale) + uly;
            }
            if (lrx > 0 && lry > 0 && ulx < lrx && uly < lry) {
                dsdx = ((tex->width - 1) << 12) / (lrx - ulx);
                if (flipX) {
                    s = (tex->width - 1) << 5;
                    dsdx = -dsdx;
                } else {
                    s = 0;
                }
                dtdy = ((tex->height - 1) << 12) / (lry - uly);
                if (flipY) {
                    t = (tex->height - 1) << 5;
                    dtdy = -dtdy;
                } else {
                    t = 0;
                }
                if (ulx < 0) {
                    s += (-ulx * dsdx) >> 7;
                    ulx = 0;
                }
                if (uly < 0) {
                    t += (-uly * dtdy) >> 7;
                    uly = 0;
                }
                cmd = tex->cmd;
                gfx->words.w0 = cmd->words.w0;
                gfx->words.w1 = OS_K0_TO_PHYSICAL(texFrame(tex, element[i].frameOffset));
                gfx++;
                cmd++;
                gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(cmd), (u32) (tex->numberOfCommands - 1));
                gSPTextureRectangle(gfx++, ulx, uly, lrx, lry, 0, s, t, dsdx, dtdy);
            }
        }
    }
    gDPPipeSync(gfx++);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    *dList = gfx;
}
