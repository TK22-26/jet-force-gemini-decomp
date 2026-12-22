// RunLink resolves these imports on load. Keep the original header prototypes.
#define screenLoad rl_screenLoad
#define screenDraw rl_screenDraw
#define texLoadTexture rl_texLoadTexture
#define texFreeTexture rl_texFreeTexture
#define texDPInit rl_texDPInit
#define fmvStart rl_fmvStart
#define fmvStop rl_fmvStop
#define fmvUpdate rl_fmvUpdate
#define fmvDraw rl_fmvDraw
#define amTunePlay rl_amTunePlay
#define amTuneSetVolume rl_amTuneSetVolume
#define mainTitlePageInit rl_mainTitlePageInit
#define fontUseFont rl_fontUseFont
#define fontBackground rl_fontBackground
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define mmFree rl_mmFree
#define frontRecallScreenMode rl_frontRecallScreenMode
#define frontSetScreenMode rl_frontSetScreenMode
#define frontgfx rl_frontgfx

#include "common.h"
#include "audio.h"
#include "font.h"
#include "memory.h"
#include "menu.h"
#include "textures.h"
#include "overlays/overlay57.h"

// Texture tinted by PRIMITIVE, fully opaque
#define G_CC_RARE_LOGO TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, 1

#define FMV_FRAME(frame) ((frame) << 8)
#define FMV_LAST_FRAME FMV_FRAME(37)

typedef enum RarepageState {
    RAREPAGE_DONE,
    RAREPAGE_LOGO_IN,
    RAREPAGE_TEXT_IN,
    RAREPAGE_FIRST_LOGO,
    RAREPAGE_SECOND_LOGO,
    RAREPAGE_SECOND_SCREEN,
    RAREPAGE_MOVIE,
    RAREPAGE_WAIT
} RarepageState;

/* Fields of the movie player used by its callers. */
typedef struct FmvPlayer {
    /* 0x00 */ s8 movie;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ u8 flags;
    /* 0x03 */ u8 brightness;
    /* 0x04 */ s32 frame; // 24.8 fixed point
} FmvPlayer;

extern Gfx *frontgfx;

void *screenLoad(s32 screenIndex);
void screenDraw(Gfx **dList, u8 *screenAddress, s32 arg2);
FmvPlayer *fmvStart(s32 movie, s32 x, s32 y, s32 arg3, s32 arg4);
void fmvStop(FmvPlayer *player);
void fmvUpdate(FmvPlayer *player, s32 updateRate);
void fmvDraw(FmvPlayer *player, Gfx **dList, f32 scale);
void amTuneSetVolume(u8 volume);
void mainTitlePageInit(void);

#if defined(VERSION_jpn)
#define RARE_LOGO_TEXTURE 656
#elif defined(VERSION_pal)
#define RARE_LOGO_TEXTURE 655
#else
#define RARE_LOGO_TEXTURE 654
#endif

#ifdef VERSION_pal
#define RAREPAGE_SECOND 50
#else
#define RAREPAGE_SECOND 60
#endif

u8 *gRareScreen = NULL;
u8 *gRareSecondScreen = NULL;
TextureHeader *gRareFirstLogo = NULL;
TextureHeader *gRareSecondLogoLeft = NULL;
TextureHeader *gRareSecondLogoRight = NULL;
FmvPlayer *gRareMovie = NULL;
s32 gRareState = RAREPAGE_DONE;
s32 gRareScreenFade = 0;
s32 gRareTextFade = 0;
s32 gRareFirstLogoFade = 0;
s32 gRareSecondLogoFade = 0;
s32 gRareSecondScreenFade = 0;
s32 gRareMovieFade = 0;
s32 gRareTimer = 0;
Gfx gRareLogoModes[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineMode(G_CC_RARE_LOGO, G_CC_RARE_LOGO),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_OPA_SURF | G_RM_OPA_SURF2),
    gsSPEndDisplayList(),
};

#ifdef VERSION_jpn
// Japanese font glyphs for "TM and < 1999 Rare" (the < glyph is the copyright symbol).
static u16 sRareNotice[] = {
    0x802D, 0x8026, 0x800F, 0x8095, 0x80A2, 0x8098, 0x800F, 0x83B6, 0x800F,
    0x8011, 0x8019, 0x8019, 0x8019, 0x800F, 0x802B, 0x8095, 0x80A6, 0x8099, 0
};
#define RARE_NOTICE ((char *) sRareNotice)
#else
#define RARE_NOTICE "TM and < 1999 rare"
#endif

void frontInitRarepage(void) {
    gRareScreen = screenLoad(0);
    gRareSecondScreen = screenLoad(1);
    gRareFirstLogo = texLoadTexture(RARE_LOGO_TEXTURE);
    gRareSecondLogoLeft = texLoadTexture(RARE_LOGO_TEXTURE + 1);
    gRareSecondLogoRight = texLoadTexture(RARE_LOGO_TEXTURE + 2);
    gRareMovie = fmvStart(0, 124, 65, 0, 0);
    gRareState = RAREPAGE_LOGO_IN;
    gRareScreenFade = 0;
    gRareTextFade = 0;
    gRareFirstLogoFade = 0;
    gRareSecondLogoFade = 0;
    gRareSecondScreenFade = 0;
    gRareMovieFade = 0;
}

void frontRarepage(s32 updateRate) {
    switch (gRareState) {
        case RAREPAGE_LOGO_IN:
            gRareScreenFade += updateRate * 4;
            if (gRareScreenFade >= 255) {
                amTunePlay(85);
                amTuneSetVolume(127);
                gRareScreenFade = 255;
                gRareState = RAREPAGE_TEXT_IN;
            }
            break;
        case RAREPAGE_TEXT_IN:
            gRareTextFade += updateRate * 4;
            if (gRareTextFade >= 255) {
                gRareTextFade = 255;
                gRareTimer = RAREPAGE_SECOND;
                gRareState = RAREPAGE_FIRST_LOGO;
            }
            break;
        case RAREPAGE_FIRST_LOGO:
            if (gRareTimer <= 0) {
                gRareFirstLogoFade -= updateRate * 8;
                if (gRareFirstLogoFade <= 0) {
                    gRareFirstLogoFade = 0;
                    gRareTimer = RAREPAGE_SECOND;
                    gRareState = RAREPAGE_SECOND_LOGO;
                }
            } else if (gRareFirstLogoFade < 255) {
                gRareFirstLogoFade += updateRate * 8;
                if (gRareFirstLogoFade > 255) {
                    gRareFirstLogoFade = 255;
                }
            } else {
                gRareTimer -= updateRate;
            }
            break;
        case RAREPAGE_SECOND_LOGO:
            if (gRareTimer <= 0) {
                gRareScreenFade -= updateRate * 8;
                gRareTextFade -= updateRate * 8;
                gRareSecondLogoFade -= updateRate * 8;
                if (gRareSecondLogoFade <= 0) {
                    gRareScreenFade = 0;
                    gRareTextFade = 0;
                    gRareSecondLogoFade = 0;
                    gRareTimer = 2 * RAREPAGE_SECOND;
                    gRareState = RAREPAGE_SECOND_SCREEN;
                }
            } else if (gRareSecondLogoFade < 255) {
                gRareSecondLogoFade += updateRate * 8;
                if (gRareSecondLogoFade > 255) {
                    gRareSecondLogoFade = 255;
                }
            } else {
                gRareTimer -= updateRate;
            }
            break;
        case RAREPAGE_SECOND_SCREEN:
            if (gRareTimer <= 0) {
                gRareSecondScreenFade -= updateRate * 8;
                if (gRareSecondScreenFade <= 0) {
                    gRareSecondScreenFade = 0;
                    gRareState = RAREPAGE_MOVIE;
                }
            } else if (gRareSecondScreenFade < 255) {
                gRareSecondScreenFade += updateRate * 8;
                if (gRareSecondScreenFade > 255) {
                    gRareSecondScreenFade = 255;
                }
            } else {
                gRareTimer -= updateRate;
            }
            break;
        case RAREPAGE_MOVIE:
            fmvUpdate(gRareMovie, updateRate);
            if (gRareMovie->frame < FMV_FRAME(2)) {
                gRareMovieFade = gRareMovie->frame >> 1;
            } else if (gRareMovie->frame > FMV_LAST_FRAME - FMV_FRAME(2)) {
                gRareMovieFade = (FMV_LAST_FRAME - gRareMovie->frame) >> 1;
            } else {
                gRareMovieFade = 255;
            }
            if (gRareMovie->frame >= FMV_LAST_FRAME) {
                gRareMovieFade = 0;
                gRareState = RAREPAGE_WAIT;
                gRareTimer = 3 * RAREPAGE_SECOND;
            }
            break;
        case RAREPAGE_WAIT:
            gRareTimer -= updateRate;
            if (gRareTimer <= 0) {
                gRareState = RAREPAGE_DONE;
                mainTitlePageInit();
            }
            break;
    }

    if (gRareScreenFade != 0) {
        gDPSetPrimColor(frontgfx++, 0, 0, gRareScreenFade, gRareScreenFade, gRareScreenFade, 255);
        screenDraw(&frontgfx, gRareScreen, 0);
    }
    if (gRareFirstLogoFade != 0) {
        gDPSetPrimColor(frontgfx++, 0, 0, gRareFirstLogoFade, gRareFirstLogoFade, gRareFirstLogoFade, 255);
        gSPDisplayList(frontgfx++, gRareLogoModes);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gRareFirstLogo->cmd), gRareFirstLogo->numberOfCommands);
        gSPTextureRectangle(frontgfx++, 88 << 2, 164 << 2, 232 << 2, 220 << 2, 0, 0, 56 << 5, 1 << 10, -1 << 10);
        texDPInit(&frontgfx);
    }
    if (gRareSecondLogoFade != 0) {
        gDPSetPrimColor(frontgfx++, 0, 0, gRareSecondLogoFade, gRareSecondLogoFade, gRareSecondLogoFade, 255);
        gSPDisplayList(frontgfx++, gRareLogoModes);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gRareSecondLogoLeft->cmd),
                           gRareSecondLogoLeft->numberOfCommands);
        gSPTextureRectangle(frontgfx++, 64 << 2, 160 << 2, 160 << 2, 224 << 2, 0, 0, 64 << 5, 1 << 10, -1 << 10);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gRareSecondLogoRight->cmd),
                           gRareSecondLogoRight->numberOfCommands);
        gSPTextureRectangle(frontgfx++, 160 << 2, 160 << 2, 256 << 2, 224 << 2, 0, 0, 64 << 5, 1 << 10, -1 << 10);
        texDPInit(&frontgfx);
    }
    if (gRareTextFade != 0) {
        fontUseFont(FONT_LARGE);
        fontBackground(0, 0, 0, 0);
        fontColour(255, 255, 255, 255, gRareTextFade);
        fontPrintXY(&frontgfx, 160, 136, "presented in", ALIGN_MIDDLE_CENTER);
    }
    if (gRareSecondScreenFade != 0) {
        gDPSetPrimColor(frontgfx++, 0, 0, gRareSecondScreenFade, gRareSecondScreenFade, gRareSecondScreenFade, 255);
        screenDraw(&frontgfx, gRareSecondScreen, 0);
    }
    if (gRareMovieFade != 0) {
        gRareMovie->brightness = gRareMovieFade;
        fmvDraw(gRareMovie, &frontgfx, 1.0f);
        fontUseFont(FONT_LARGE);
        fontBackground(0, 0, 0, 0);
        fontColour(255, 255, 255, 255, gRareMovieFade);
        fontPrintXY(&frontgfx, 160, 192, RARE_NOTICE, ALIGN_MIDDLE_CENTER);
    }
}

void frontCleanupRarepage(void) {
    fmvStop(gRareMovie);
    texFreeTexture(gRareSecondLogoRight);
    texFreeTexture(gRareSecondLogoLeft);
    texFreeTexture(gRareFirstLogo);
    mmFree(gRareSecondScreen);
    mmFree(gRareScreen);
    frontSetScreenMode(frontRecallScreenMode());
}
