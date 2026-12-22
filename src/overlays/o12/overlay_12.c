// RunLink resolves these imports on load.
#define loadFrontEndList rl_loadFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define amSndPlay rl_amSndPlay
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define runlinkFreeCode rl_runlinkFreeCode
#define runlinkSuspendCode rl_runlinkSuspendCode
#define runlinkResumeAll rl_runlinkResumeAll
#define rainSetDraw rl_rainSetDraw
#define joyResetMap rl_joyResetMap
#define mainPauseDisable rl_mainPauseDisable
#define mainChangeCameras rl_mainChangeCameras
#define mainTitlePageInit rl_mainTitlePageInit
#define mainChangeLevel rl_mainChangeLevel
#define mainSetPauseMode rl_mainSetPauseMode
#define amTuneSetFadeScaled rl_amTuneSetFadeScaled
#define trackGetTrack rl_trackGetTrack
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define mmFlushFreeStack rl_mmFlushFreeStack
#define texGetTextureNum rl_texGetTextureNum
#define texFreeTexture rl_texFreeTexture
#define texLoadTextureAddr rl_texLoadTextureAddr
#define texDPTextureX rl_texDPTextureX
#define texDPInit rl_texDPInit
#define texFrame rl_texFrame
#define modSuspendModelTextures rl_modSuspendModelTextures
#define modResumeModelTextures rl_modResumeModelTextures
#define objSetObjRegionOverflow rl_objSetObjRegionOverflow
#define camSetNo rl_camSetNo
#define camGetFOV rl_camGetFOV
#define camSetFOV rl_camSetFOV
#define camSetView rl_camSetView
#define camResetView rl_camResetView
#define camStandardPersp rl_camStandardPersp
#define camGetMode rl_camGetMode
#define camPushModelMtx rl_camPushModelMtx
#define instSpriteToScreenCoord rl_instSpriteToScreenCoord
#define viGetVideoMode rl_viGetVideoMode
#define levelGetType rl_levelGetType
#define frontGet2PlayerSplit rl_frontGet2PlayerSplit
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontvtx rl_frontvtx
#define frontendptrs rl_frontendptrs

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "f3ddkr.h"
#include "gameVi.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "runLink.h"
#include "src/memory.h"
#include "textures.h"

#define FRAME_VERTEX_COUNT 20
#define FRAME_DEPTH 230.0f
#define FRAME_EASE 0.152f
#define FRAME_CLOSED_WIDTH 10

// MenuFrame flags.
#define FRAME_OPENING 1
#define FRAME_UNPAUSE_ON_CLOSE 2
#define FRAME_ACTIVE 4

// Indices of the frame textures in frontendptrs.
#define FRAME_TEXTURE_FILL 52
#define FRAME_TEXTURE_EDGE 53
#define FRAME_TEXTURE_SIDE 54
#define FRAME_TEXTURE_CAP 55
#define FRAME_TEXTURE_END 56

#define NO_LEVEL -1

typedef struct MenuFrame {
    /* 0x00 */ s32 flags;
    /* 0x04 */ s32 width;
    /* 0x08 */ s32 height;
    /* 0x0C */ s32 targetWidth;
    /* 0x10 */ s32 targetHeight;
    /* 0x14 */ s16 angle;
    /* 0x18 */ f32 x;
    /* 0x1C */ u8 pad1C[0xC];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ u8 alpha;
    /* 0x2B */ u8 unk2B;
    /* 0x2C */ u8 trackDrawingOn;
    /* 0x2D */ s8 fadeRate;
    /* 0x2E */ u8 soundPlayed;
} MenuFrame;

// Address and asset number of a texture dropped while the track is hidden.
typedef struct SavedTexture {
    /* 0x00 */ s32 textureNum;
    /* 0x04 */ TextureHeader *texture;
} SavedTexture;

typedef struct FrameTrack {
    /* 0x00 */ TextureInfo *textures;
    /* 0x04 */ u8 pad4[0x14];
    /* 0x18 */ s16 numTextures;
} FrameTrack;

extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern TextureHeader *frontendptrs[];

void loadFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void rainSetDraw(s32 draw);
void mainPauseDisable(s32 arg0);
void mainChangeCameras(s32 arg0);
void mainTitlePageInit(void);
void mainSetPauseMode(s32 mode);
void amTuneSetFadeScaled(f32 fade, u8 volume);
FrameTrack *trackGetTrack(void);
void mmFlushFreeStack(void);
void modSuspendModelTextures(s16 *keepIds);
void modResumeModelTextures(void);
s32 texGetTextureNum(TextureHeader *tex);
void texLoadTextureAddr(s32 textureId, TextureHeader *addr);
TextureHeader *texFrame(TextureHeader *texHead, s32 offset);
void objSetObjRegionOverflow(s8 arg0);
f32 camGetFOV(void);
void camStandardPersp(Gfx **arg0, Mtx **arg1);
void instSpriteToScreenCoord(s32 *x, s32 *y);
s32 frontGet2PlayerSplit(void);

void frontMenuFrameSuspendTrack(void);
void frontMenuFrameResumeTrack(void);
void frontMenuFrameBuildVertices(void);
void frontMenuFrameDrawBarSide(s32 x, s32 y, s16 angle, s16 front);
void frontMenuFrameSuspendModules(void);

Vec3s gFrameVertices[FRAME_VERTEX_COUNT] = {
    { { -44, 0, 4 } },  { { -44, 8, 4 } },   { { -40, 0, 4 } },  { { -40, 12, 4 } },  { { -32, 0, 4 } },
    { { -32, 12, 4 } }, { { 0, 0, 4 } },     { { 0, 12, 4 } },   { { 8, 0, 4 } },     { { 8, 12, 4 } },
    { { 32, 0, 4 } },   { { 32, 12, 4 } },   { { 40, 0, 4 } },   { { 40, 12, 4 } },   { { 44, 0, 4 } },
    { { 44, 8, 4 } },   { { -44, 0, -4 } },  { { -44, 8, -4 } }, { { -40, 12, -4 } }, { { 44, 0, -4 } },
};
Triangle gFrameEdgeTriangles[10] = {
    { { { 0, 0, 1, 17 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { 0, 0, 17, 16 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { 0, 1, 3, 18 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { 0, 1, 18, 17 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { 0, 0, 3, 1 } }, { 0, 0x120 }, { 0, 0x1A0 }, { 0, 0x1A0 } },
    { { { 0, 0, 2, 3 } }, { 0, 0x120 }, { 0, 0x120 }, { 0, 0x1A0 } },
    { { { 0, 14, 15, 13 } }, { 0, 0x120 }, { 0, 0x1A0 }, { 0, 0x1A0 } },
    { { { 0, 14, 13, 12 } }, { 0, 0x120 }, { 0, 0x1A0 }, { 0, 0x120 } },
    { { { 0, 0, 16, 19 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { 0, 0, 19, 14 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
};
Triangle gFrameFrontCapTriangles[2] = {
    { { { 0, 2, 7, 3 } }, { 0, 0x120 }, { 0x7E0, 0x340 }, { 0, 0x340 } },
    { { { 0, 2, 6, 7 } }, { 0, 0x120 }, { 0x7E0, 0x120 }, { 0x7E0, 0x340 } },
};
Triangle gFrameFrontSideTriangles[4] = {
    { { { 0, 6, 9, 7 } }, { 0, 0x120 }, { 0x1E0, 0x340 }, { 0, 0x340 } },
    { { { 0, 6, 8, 9 } }, { 0, 0x120 }, { 0x1E0, 0x120 }, { 0x1E0, 0x340 } },
    { { { 0, 10, 13, 11 } }, { 0x1E0, 0x120 }, { 0, 0x340 }, { 0x1E0, 0x340 } },
    { { { 0, 10, 12, 13 } }, { 0x1E0, 0x120 }, { 0, 0x120 }, { 0, 0x340 } },
};
Triangle gFrameFrontEndTriangles[2] = {
    { { { 0, 11, 9, 8 } }, { 0x3E0, 0x340 }, { 0, 0x340 }, { 0, 0x120 } },
    { { { 0, 8, 10, 11 } }, { 0, 0x120 }, { 0x3E0, 0x120 }, { 0x3E0, 0x340 } },
};
Triangle gFrameBackSideTriangles[4] = {
    { { { 0, 2, 5, 3 } }, { 0, 0x120 }, { 0x1E0, 0x340 }, { 0, 0x340 } },
    { { { 0, 2, 4, 5 } }, { 0, 0x120 }, { 0x1E0, 0x120 }, { 0x1E0, 0x340 } },
    { { { 0, 10, 13, 11 } }, { 0x1E0, 0x120 }, { 0, 0x340 }, { 0x1E0, 0x340 } },
    { { { 0, 10, 12, 13 } }, { 0x1E0, 0x120 }, { 0, 0x120 }, { 0, 0x340 } },
};
Triangle gFrameBackEndTriangles[2] = {
    { { { 0, 4, 11, 5 } }, { 0, 0x120 }, { 0x3E0, 0x340 }, { 0, 0x340 } },
    { { { 0, 4, 10, 11 } }, { 0, 0x120 }, { 0x3E0, 0x120 }, { 0x3E0, 0x340 } },
};
Gfx gFrameFillSetup[] = {
    gsDPPipeSync(),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetTextureLUT(G_TT_NONE),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsDPSetTexturePersp(G_TP_NONE),
    gsDPSetTextureFilter(G_TF_POINT),
    gsSPClearGeometryMode(G_FOG | G_ZBUFFER),
    gsDPPipeSync(),
    gsSPEndDisplayList(),
};
Gfx gFrameFillMode[] = {
    gsDPSetCombineMode(G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_CLD_SURF | G_RM_CLD_SURF2),
};
Gfx gFrameNoiseMode[] = {
    gsDPSetCombineLERP(NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT, NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0,
                       0, ENVIRONMENT),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_CLD_SURF | G_RM_CLD_SURF2),
};
s16 gFrameTextureList[] = { 53, 54, 55, 56, 52, -1 };
// Modules suspended while the track is hidden.
u8 gSuspendModules[] = { 1, 2, 3, 7, 8, 13, 14, 15, 16, 17, 10, 4, 28, 255 };
u8 gFrameLoaded = FALSE;
// Model textures kept while the track is hidden.
s16 gKeepTextureList[] = { 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 768, 381, 196, 291, 309, -1 };

MenuFrame gMenuFrame;
Vertex *gFrameVertexBuffer;
s32 gNextLevel;
s32 gNextLevelArg1;
s32 gNextLevelArg2;
s32 gNextLevelArg3;
s32 pausetunevol;
s32 gFrameEnabled;
s32 gSavedTextureCount;
SavedTexture *gSavedTextures;

void frontInitMenuFrame(void) {
    if (gFrameLoaded) {
        freeFrontEndList(gFrameTextureList);
    }
    gFrameLoaded = TRUE;
    gMenuFrame.width = FRAME_CLOSED_WIDTH;
    gMenuFrame.height = 0;
    gMenuFrame.unk28 = 0;
    gMenuFrame.unk2B = 0;
    gMenuFrame.alpha = 0;
    gMenuFrame.x = FRAME_DEPTH;
    gMenuFrame.trackDrawingOn = TRUE;
    gMenuFrame.fadeRate = 4;
    loadFrontEndList(gFrameTextureList);
    gFrameEnabled = TRUE;
    gNextLevel = NO_LEVEL;
}

void frontFreeMenuFrame(void) {
    if (gFrameLoaded) {
        if (!gMenuFrame.trackDrawingOn) {
            frontMenuFrameResumeTrack();
        }
        freeFrontEndList(gFrameTextureList);
    }
    gFrameLoaded = FALSE;
}

void frontSetMenuFrame(s32 width, s32 height) {
    gMenuFrame.targetWidth = width;
    gMenuFrame.targetHeight = height;
    gMenuFrame.flags |= FRAME_ACTIVE | FRAME_OPENING;
    gMenuFrame.soundPlayed = FALSE;
}

void frontClearMenuFrame(s32 flags) {
    MenuFrame *frame = &gMenuFrame;

    amSndPlay(370, NULL);
    frame->flags &= ~FRAME_OPENING;
    frame->flags |= flags;
}

void frontSetMenuFrameFade(s32 rate) {
    gMenuFrame.fadeRate = rate;
}

void frontMenuFrameSetEnable(s32 enabled) {
    gFrameEnabled = enabled;
}

void frontMenuFrameTick(s32 updateRate) {
    s32 i;
    s32 fade;
    s32 temp;
    s32 pad[2];
    MenuFrame *frame = &gMenuFrame;
    s32 heightStep;
    s32 flags;

    if (!gFrameEnabled) {
        return;
    }
    if (!(gMenuFrame.flags & FRAME_ACTIVE)) {
        return;
    }
    fade = frame->fadeRate * updateRate;
    if (frame->flags & FRAME_OPENING) {
        frame->unk28 += updateRate * 8;
        if (frame->unk28 > 160) {
            frame->unk28 = 160;
        }
        if (frame->x < 8.0f) {
            temp = frame->angle;
            if (temp > 0) {
                temp -= 0x8000;
            }
            temp += updateRate * 800;
            if (temp > 0) {
                temp = 0;
            }
            frame->angle = temp;
            if (temp == 0) {
                if (!frame->soundPlayed) {
                    amSndPlay(369, NULL);
                    frame->soundPlayed = TRUE;
                }
                heightStep = 3;
            } else {
                heightStep = 0;
            }
            if (frame->height == frame->targetHeight) {
                frame->width += updateRate * 8;
                if (frame->width > frame->targetWidth) {
                    frame->width = frame->targetWidth;
                    temp = (frame->unk2B + updateRate) * 2;
                    if (temp > 255) {
                        frame->unk2B = 255;
                    } else {
                        frame->unk2B = temp;
                    }
                }
            }
        } else {
            frame->angle += updateRate * 800;
            heightStep = 0;
        }
        for (i = 0; i < updateRate; i++) {
            frame->x -= frame->x * FRAME_EASE;
        }
        if (frame->height > 0) {
            if (fade > 0) {
                if (frame->alpha < 255 - fade) {
                    frame->alpha += fade;
                } else {
                    frame->alpha = 255;
                }
            } else {
                if (frame->alpha > -fade) {
                    frame->alpha += fade;
                } else {
                    frame->alpha = 0;
                }
            }
        }
        if (frame->width == frame->targetWidth && frame->trackDrawingOn) {
            frontMenuFrameSuspendTrack();
        }
    } else {
        if (!frame->trackDrawingOn) {
            frontMenuFrameResumeTrack();
            if (runlinkIsModuleLoaded(19)) {
                runlinkFreeCode(19);
            }
            if (gNextLevel == 1) {
                if (runlinkIsModuleLoaded(5)) {
                    rainSetDraw(1);
                }
                joyResetMap();
                mainPauseDisable(30);
                mainChangeCameras(1);
                if (gNextLevelArg3 == 3) {
                    mainTitlePageInit();
                } else {
                    mainChangeLevel(gNextLevel, gNextLevelArg1, 0, gNextLevelArg3, 1, 0);
                }
            } else if (gNextLevel != NO_LEVEL) {
                if (runlinkIsModuleLoaded(5)) {
                    rainSetDraw(1);
                }
                mainChangeCameras(1);
                if (gNextLevelArg3 == 3) {
                    mainTitlePageInit();
                } else {
                    mainChangeLevel(gNextLevel, gNextLevelArg1, gNextLevelArg2, gNextLevelArg3, 1, 0);
                }
            }
        }
        frame->targetWidth = FRAME_CLOSED_WIDTH;
        if (frame->unk28 > updateRate * 8) {
            frame->unk28 -= updateRate * 8;
        } else {
            frame->unk28 = 0;
        }
        temp = updateRate * 16;
        if (frame->unk2B > temp) {
            frame->unk2B -= temp;
            heightStep = 0;
        } else {
            frame->unk2B = 0;
            frame->width -= updateRate * 8;
            if (frame->width < frame->targetWidth) {
                frame->width = frame->targetWidth;
            }
            temp = frame->targetWidth - frame->width;
            if (temp >= -4) {
                heightStep = -3;
                frame->targetHeight = 0;
            } else {
                heightStep = 0;
            }
            if (frame->height == 0) {
                frame->angle += updateRate * 800;
                for (i = 0; i < updateRate; i++) {
                    frame->x += (FRAME_DEPTH - frame->x) * FRAME_EASE;
                }
            }
            if (frame->alpha > updateRate * 4) {
                frame->alpha -= updateRate * 4;
            } else {
                frame->alpha = 0;
            }
            if (FRAME_DEPTH - frame->x < 3.0f) {
                if (frame->flags & FRAME_UNPAUSE_ON_CLOSE) {
                    mainSetPauseMode(0);
                    amTuneSetFadeScaled(0.5f, 127);
                    frame->flags &= ~FRAME_UNPAUSE_ON_CLOSE;
                }
                frame->flags &= ~FRAME_ACTIVE;
                if (runlinkIsModuleLoaded(5)) {
                    rainSetDraw(1);
                }
            }
        }
    }
    heightStep *= updateRate;
    frame->height += heightStep * updateRate;
    if ((heightStep > 0 && frame->height > frame->targetHeight) ||
        (heightStep < 0 && frame->height < frame->targetHeight)) {
        frame->height = frame->targetHeight;
    }
}

// Drop the track textures while the menu covers the whole screen.
void frontMenuFrameSuspendTrack(void) {
    s32 i;
    FrameTrack *track;
    SavedTexture *saved;

    track = trackGetTrack();
    gSavedTextureCount = track->numTextures;
    gSavedTextures = (SavedTexture *) mmAlloc(gSavedTextureCount * sizeof(SavedTexture), COLOUR_TAG_WHITE);
    saved = gSavedTextures;
    for (i = 0; i < track->numTextures; i++) {
        saved->texture = track->textures[i].texture;
        saved->textureNum = texGetTextureNum(track->textures[i].texture);
        texFreeTexture(track->textures[i].texture);
        saved++;
    }
    modSuspendModelTextures(gKeepTextureList);
    gMenuFrame.trackDrawingOn = FALSE;
    frontMenuFrameSuspendModules();
    objSetObjRegionOverflow(1);
}

// Restore the track textures at their original addresses.
void frontMenuFrameResumeTrack(void) {
    s32 i;

    mmFlushFreeStack();
    runlinkResumeAll();
    for (i = 0; i < gSavedTextureCount; i++) {
        texLoadTextureAddr(gSavedTextures[i].textureNum, gSavedTextures[i].texture);
    }
    mmFree(gSavedTextures);
    modResumeModelTextures();
    gMenuFrame.trackDrawingOn = TRUE;
    objSetObjRegionOverflow(0);
}

void frontMenuFrameDraw(void) {
    TextureHeader *texture;
    Gfx *cmd;
    s32 x1;
    s32 x2;
    s32 y1;
    s32 y2;
    s32 opacity;
    f32 scale;
    MenuFrame *frame = &gMenuFrame;
    f32 fov;

    if (gFrameEnabled && (frame->flags & FRAME_ACTIVE)) {
        camSetNo(0);
        fov = camGetFOV();
        camSetFOV(45.0f, 1);
        camSetView(&frontgfx, NULL);
        camResetView(&frontgfx);
        camStandardPersp(&frontgfx, &frontmtx);
        gFrameVertexBuffer = frontvtx;
        frontMenuFrameBuildVertices();
        frontMenuFrameDrawBarSide(frame->x, frame->height >> 1, frame->angle, 1);
        frontMenuFrameDrawBarSide(frame->x, frame->height >> 1, frame->angle + 0x8000, 1);
        frontMenuFrameDrawBarSide(frame->x, -(frame->height >> 1), frame->angle, 0);
        frontMenuFrameDrawBarSide(frame->x, -(frame->height >> 1), frame->angle + 0x8000, 0);
        x2 = frame->width >> 1;
        x1 = -x2;
        y1 = frame->height >> 1;
        y2 = -y1;
        instSpriteToScreenCoord(&x1, &y1);
        instSpriteToScreenCoord(&x2, &y2);
        y1--;
        y2++;
        if (x1 < 0) {
            x1 = 0;
        }
        if (x2 >= SCREEN_WIDTH) {
            x2 = SCREEN_WIDTH - 1;
        }
        if (y1 < 0) {
            y1 = 0;
        }
        if (y1 >= SCREEN_HEIGHT) {
            y1 = SCREEN_HEIGHT - 1;
        }
        if (frame->height > 0) {
            if (frame->alpha > 0) {
                texDPTextureX(&frontgfx, NULL, 0, 0);
                gDPSetEnvColor(frontgfx++, 0, 40, 50, frame->alpha);
                gDPSetPrimColor(frontgfx++, 0, 0, 0, 5, 20, 0);
                gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gFrameNoiseMode), numberOfGfxCommands(gFrameNoiseMode));
                gDPFillRectangle(frontgfx++, x1, y1, x2, y2);
            }
            if (frame->width <= 150) {
                x1 <<= 2;
                y1 <<= 2;
                x2 <<= 2;
                y2 <<= 2;
                opacity = 255 - frame->width * 255 / 150;
                gDPPipeSync(frontgfx++);
                gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, opacity);
                gSPDisplayList(frontgfx++, gFrameFillSetup);
                gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gFrameFillMode), numberOfGfxCommands(gFrameFillMode));
                texture = frontendptrs[FRAME_TEXTURE_FILL];
                // The first command holds the image address, which depends on the frame.
                cmd = texture->cmd;
                frontgfx->words.w0 = cmd->words.w0;
                frontgfx->words.w1 = (u32) OS_K0_TO_PHYSICAL(texFrame(texture, 0));
                frontgfx++;
                cmd++;
                gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(cmd), (u32) (texture->numberOfCommands - 1));
                scale = 16.0f / frame->width;
                scale *= 1024.0f;
                gSPTextureRectangleFlip(frontgfx++, x1, y1, x2, y2, G_TX_RENDERTILE, 0, 0, -1024, (s32) scale);
            }
        }
        texDPInit(&frontgfx);
        camSetFOV(fov, 1);
    }
}

// Copy the frame vertices, stretched to the current width.
void frontMenuFrameBuildVertices(void) {
    MenuFrame *frame = &gMenuFrame;
    s32 i;
    s32 offset;
    s32 stretch;
    u8 type;
    s16 *vertex;

    stretch = frame->width;
    stretch -= 88;
    if (stretch < 0) {
        stretch = 0;
        offset = 0;
    } else {
        offset = frame->width;
        offset = (offset >> 1) - 44;
    }
    vertex = &gFrameVertices[0].x;
    gFrameVertexBuffer = frontvtx;
    for (i = 0; i < FRAME_VERTEX_COUNT; i++) {
        if (i == 10) {
            offset -= stretch;
        } else if (i == 16) {
            offset += stretch;
        } else if (i == 19) {
            offset -= stretch;
        }
        frontvtx->x = *vertex++ - offset;
        frontvtx->y = *vertex++;
        frontvtx->z = *vertex++;
        frontvtx->r = 255;
        frontvtx->g = 255;
        frontvtx->b = 255;
        frontvtx->a = 255;
        frontvtx++;
    }
    if (viGetVideoMode() & 1) {
        type = levelGetType();
        if (type != 1 && type != 2) {
            frontvtx = gFrameVertexBuffer;
            for (i = 0; i < FRAME_VERTEX_COUNT; i++) {
                frontvtx->x += frontvtx->x / 3;
                frontvtx++;
            }
        }
    } else if (camGetMode() == 1 && frontGet2PlayerSplit()) {
        frontvtx = gFrameVertexBuffer;
        for (i = 0; i < FRAME_VERTEX_COUNT; i++) {
            frontvtx->x += frontvtx->x / 3;
            frontvtx++;
        }
    }
}

// Draw one bar of the frame.
void frontMenuFrameDrawBarSide(s32 x, s32 y, s16 angle, s16 front) {
    ObjectTransform trans;
    s32 flags;
    u8 type;

    flags = 0;
    if (viGetVideoMode() & 1) {
        type = levelGetType();
        if (type == 1 || type == 2) {
            y -= y >> 2;
        }
    } else if (camGetMode() == 1 && frontGet2PlayerSplit()) {
        y += y / 3;
    }
    trans.scale = 1.0f;
    trans.x_position = x;
    trans.y_position = y;
    trans.z_position = 0;
    trans.rotation.z = 0;
    trans.rotation.y = 0;
    trans.rotation.x = angle;
    if (gMenuFrame.trackDrawingOn) {
        flags = 1;
    }
    if (front) {
        camPushModelMtx(&frontgfx, &frontmtx, &trans, 1.0f, 0.0f);
    } else {
        camPushModelMtx(&frontgfx, &frontmtx, &trans, -1.0f, 0.0f);
        gSPClearGeometryMode(frontgfx++, G_CULL_BACK);
        gSPSetGeometryMode(frontgfx++, G_CULL_FRONT);
    }
    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gFrameVertexBuffer), FRAME_VERTEX_COUNT, 0);
    texDPTextureX(&frontgfx, frontendptrs[FRAME_TEXTURE_EDGE], flags, 0);
    if (angle == 0) {
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameEdgeTriangles), 10, TRIN_ENABLE_TEXTURE);
    } else {
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameEdgeTriangles), 8, TRIN_ENABLE_TEXTURE);
    }
    if (front) {
        texDPTextureX(&frontgfx, frontendptrs[FRAME_TEXTURE_CAP], flags, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameFrontCapTriangles), 2, TRIN_ENABLE_TEXTURE);
        texDPTextureX(&frontgfx, frontendptrs[FRAME_TEXTURE_SIDE], flags, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameFrontSideTriangles), 4, TRIN_ENABLE_TEXTURE);
        texDPTextureX(&frontgfx, frontendptrs[FRAME_TEXTURE_END], flags, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameFrontEndTriangles), 2, TRIN_ENABLE_TEXTURE);
    } else {
        texDPTextureX(&frontgfx, frontendptrs[FRAME_TEXTURE_SIDE], flags, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameBackSideTriangles), 4, TRIN_ENABLE_TEXTURE);
        texDPTextureX(&frontgfx, frontendptrs[FRAME_TEXTURE_END], flags, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gFrameBackEndTriangles), 2, TRIN_ENABLE_TEXTURE);
    }
    if (!front) {
        gSPClearGeometryMode(frontgfx++, G_CULL_FRONT);
        gSPSetGeometryMode(frontgfx++, G_CULL_BACK);
    }
}

s32 frontGetMenuFrameAlpha(void) {
    return gMenuFrame.alpha;
}

// Returns int: the comparison result is not converted to s32 (long).
int frontGetMenuFullyOpen(void) {
    return gMenuFrame.targetWidth == gMenuFrame.width && gMenuFrame.targetHeight == gMenuFrame.height;
}

s32 frontMenuFrameTrackDrawingOn(void) {
    return gMenuFrame.trackDrawingOn;
}

// Suspend the modules that are idle while the track is hidden.
void frontMenuFrameSuspendModules(void) {
    u8 *module;

    for (module = gSuspendModules; *module != 255; module++) {
        if (runlinkIsModuleLoaded(*module)) {
            runlinkSuspendCode(*module);
        }
    }
}

void menuFrameChangeLevel(s32 levelId, s32 arg1, s32 arg2, s32 arg3) {
    gNextLevel = levelId;
    gNextLevelArg1 = arg1;
    gNextLevelArg2 = arg2;
    gNextLevelArg3 = arg3;
}
