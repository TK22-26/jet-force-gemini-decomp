// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetPauseMode rl_mainGetPauseMode
#define objGetPlayerNo rl_objGetPlayerNo
#define mainGetNextCharacter rl_mainGetNextCharacter
#define levelGetNumber rl_levelGetNumber
#define levelGetWorld rl_levelGetWorld
#define cooperativeGame rl_cooperativeGame
#define mainSetPauseMode rl_mainSetPauseMode
#define amTuneGetVolume rl_amTuneGetVolume
#define pausetunevol rl_pausetunevol
#define amTuneSetFade rl_amTuneSetFade
#define frontSetMenuFrame rl_frontSetMenuFrame
#define amSndPlay rl_amSndPlay
#define runlinkFreeCode rl_runlinkFreeCode
#define frontCleanupMap rl_frontCleanupMap
#define frontMenuFrameSetEnable rl_frontMenuFrameSetEnable
#define menuScreenCleanup rl_menuScreenCleanup
#define tribalScreenCleanup rl_tribalScreenCleanup
#define weaponScreenCleanup rl_weaponScreenCleanup
#define frontCleanupOptionsPage rl_frontCleanupOptionsPage
#define healthScreenCleanup rl_healthScreenCleanup
#define shipScreenCleanup rl_shipScreenCleanup
#define inventoryScreenCleanup rl_inventoryScreenCleanup
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontvtx rl_frontvtx
#define fontWindowDisable rl_fontWindowDisable
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define rainSetDraw rl_rainSetDraw
#define tribalScreenInit rl_tribalScreenInit
#define frontInitMap rl_frontInitMap
#define weaponScreenInit rl_weaponScreenInit
#define menuScreenInit rl_menuScreenInit
#define frontInitOptionsPage rl_frontInitOptionsPage
#define healthScreenInit rl_healthScreenInit
#define shipScreenInit rl_shipScreenInit
#define inventoryScreenInit rl_inventoryScreenInit
#define mmFlushFreeStack rl_mmFlushFreeStack
#define mmSetDelay rl_mmSetDelay
#define frontClearMenuFrame rl_frontClearMenuFrame
#define menuFrameChangeLevel rl_menuFrameChangeLevel
#define frontGetMenuFrameAlpha rl_frontGetMenuFrameAlpha
#define frontGetMenuFullyOpen rl_frontGetMenuFullyOpen
#define frontMenuFrameTrackDrawingOn rl_frontMenuFrameTrackDrawingOn
#define pauseClearScreen rl_pauseClearScreen
#define menuScreen rl_menuScreen
#define frontMap rl_frontMap
#define tribalScreen rl_tribalScreen
#define weaponScreen rl_weaponScreen
#define frontOptionsPage rl_frontOptionsPage
#define healthScreen rl_healthScreen
#define shipScreen rl_shipScreen
#define inventoryScreen rl_inventoryScreen
#define frontSetMenuFrameFade rl_frontSetMenuFrameFade
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define numberOfPlayers rl_numberOfPlayers
#define frontJoyPressed rl_frontJoyPressed
#define frontJoyDx rl_frontJoyDx
#define frontJoyDy rl_frontJoyDy
#define camGetMode rl_camGetMode
#define camGetNo rl_camGetNo
#define camGetFOV rl_camGetFOV
#define camSetMode rl_camSetMode
#define camSetNo rl_camSetNo
#define camSetScissor rl_camSetScissor
#define viGetCurrentSize rl_viGetCurrentSize
#define rcpClearScreen rl_rcpClearScreen
#define texDPInit rl_texDPInit
#define camOverrideProjScales rl_camOverrideProjScales
#define camSetFOV rl_camSetFOV
#define camResetView rl_camResetView
#define camStandardPersp rl_camStandardPersp
#define frontDrawObj rl_frontDrawObj
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontBackground rl_fontBackground
#define fontPrintXY rl_fontPrintXY
#define front_text rl_front_text
#define racingInGame rl_racingInGame
#define raceGameSingleScreen rl_raceGameSingleScreen
#define multiFinished rl_multiFinished
#define racingReturnLevel rl_racingReturnLevel
#define racingReturnSetup rl_racingReturnSetup
#define racingCharacter rl_racingCharacter

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "f3ddkr.h"
#include "font.h"
#include "gameVi.h"
#include "level.h"
#include "main.h"
#include "memory.h"
#include "menu.h"
#include "runLink.h"
#include "textures.h"

#define MODULE_RAIN 5
#define MODULE_MAP 9
#define MODULE_PAUSE_MENUS 18
#define MODULE_OPTIONS 37
#define MODULE_CLEAR_SCREEN 38
#define MODULE_HEALTH_SCREEN 41

#define SOUND_PAUSE 0x21
#define SOUND_MENU_MOVE 0x16B
#define SOUND_MENU_SELECT 0x16D

#define FRONT_ITEM_QUIT 0x1F

#define TEXT_QUIT 40
#ifdef VERSION_pal
#define TEXT_QUIT_CONFIRM 317
#define TEXT_YES 318
#define TEXT_NO 319
#define TEXT_PAUSED 512
#define TEXT_CONTINUE 513
#else
#define TEXT_QUIT_CONFIRM 316
#define TEXT_YES 317
#define TEXT_NO 318
#define TEXT_PAUSED 511
#define TEXT_CONTINUE 512
#endif

typedef enum PauseScreen {
    PAUSESCREEN_NONE,
    PAUSESCREEN_MENU,
    PAUSESCREEN_MAP,
    PAUSESCREEN_TRIBALS,
    PAUSESCREEN_WEAPONS,
    PAUSESCREEN_HEALTH,
    PAUSESCREEN_OPTIONS,
    PAUSESCREEN_INVENTORY,
    PAUSESCREEN_8,
    PAUSESCREEN_SHIP,
    PAUSESCREEN_EXIT,
    PAUSESCREEN_CHANGE_LEVEL,
    PAUSESCREEN_MULTIPLAYER
} PauseScreen;

typedef struct PauseWorld {
    /* 0x00 */ char *name;
    /* 0x04 */ s16 world;
    /* 0x06 */ s16 level;
} PauseWorld;

typedef struct PausePlayer {
    /* 0x00 */ s8 playerIndex;
    /* 0x01 */ s8 character;
} PausePlayer;

extern u8 cooperativeGame;
extern s32 pausetunevol;
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern s32 frontJoyPressed[4];
extern s8 frontJoyDx[4];
extern s8 frontJoyDy[4];
extern char **front_text;
extern s8 raceGameSingleScreen;
extern u8 multiFinished;
extern s16 racingReturnLevel;
extern u8 racingReturnSetup;
extern u8 racingCharacter;

// These exported names are also reached through the import table.
extern s32 rl_pausePlayer;
extern void rl_pauseSetScreen(s32 screen);
extern void rl_pauseSetNewLevel(s32 level, s32 character, s32 setup, s32 flags);

Object *objGetPlayerNo(s32 playerNo);
s32 mainGetNextCharacter(void);
void mainSetPauseMode(s32 mode);
u8 amTuneGetVolume(void);
void amTuneSetFade(f32 fade, u8 volume);
void mmFlushFreeStack(void);
void rainSetDraw(s32 draw);
void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void frontDrawObj(s32 index);
f32 camGetFOV(void);
s32 camSetMode(s32 mode);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camStandardPersp(Gfx **dList, Mtx **mtx);
void rcpClearScreen(Gfx **dList, Mtx **mtx, s32 drawBackground);
void frontSetMenuFrame(s32 width, s32 height);
void frontClearMenuFrame(s32 arg0);
void frontSetMenuFrameFade(s32 speed);
void frontMenuFrameSetEnable(s32 enable);
s32 frontGetMenuFrameAlpha(void);
s32 frontGetMenuFullyOpen(void);
s32 frontMenuFrameTrackDrawingOn(void);
void menuFrameChangeLevel(s32 level, s32 character, s32 setup, s32 flags);
void pauseClearScreen(void);
void frontInitMap(s32 arg0);
void frontMap(s32 updateRate);
void frontCleanupMap(void);
void frontInitOptionsPage(s32 arg0);
void frontOptionsPage(s32 updateRate);
void frontCleanupOptionsPage(void);
void menuScreenInit(void);
void menuScreen(s32 updateRate);
void menuScreenCleanup(void);
void tribalScreenInit(void);
void tribalScreen(s32 updateRate);
void tribalScreenCleanup(void);
void weaponScreenInit(void);
void weaponScreen(s32 updateRate);
void weaponScreenCleanup(void);
void healthScreenInit(void);
void healthScreen(s32 updateRate);
void healthScreenCleanup(void);
void shipScreenInit(void);
void shipScreen(s32 updateRate);
void shipScreenCleanup(void);
void inventoryScreenInit(void);
void inventoryScreen(s32 updateRate);
void inventoryScreenCleanup(void);

void multiPauseScreenInit(void);
void multiPauseScreenCleanup(void);
void multiPauseScreen(s32 updateRate);

PauseWorld gPauseWorlds[] = {
    { "Goldwood Forest", 12, 0x5C },
    { "SS Anubis", 10, 0x23 },
    { "Swamp", 7, 0x9E },
    { "Sekhmet Battleship", 8, 0x43 },
    { "Spawn Ship", 11, 0x3D },
    { "Canyon", 2, 0x51 },
    { "Ichor", 5, 0x2B },
    { "Alien Cave", 6, 0xD8 },
    { "Goldwood Caves", 13, 0x10 },
    { "Dune", 9, 0x35 },
    { "Canyon Mine", 17, 0xB3 },
    { "Asteroid", 3, 0xE1 },
    { "Mizar", 4, 0x9B },
    { "Sub-Worlds", 18, 0xE5 },
    { "General", 0, -1 },
    { "FrontEnd", 1, -1 },
    { "Multi", 14, -1 },
    { "Old", 15, -1 },
    { "Baddy Test", 16, -1 },
    { NULL, 0, 0 },
};
s32 D_overlay_19_00001180 = 0;
s32 gPauseTargetMode = 1;
s32 gPauseWorld = 0;
Gfx gPausePanel[] = {
    gsDPPipeSync(),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetTextureLUT(G_TT_NONE),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_XLU_SURF | G_RM_XLU_SURF2),
    gsDPSetPrimColor(0, 0, 0, 0, 0, 160),
    gsDPFillRectangle(40, 48, 280, 192),
    gsDPPipeSync(),
    gsSPEndDisplayList(),
};
Gfx gPauseNoisePanel[] = {
    gsDPPipeSync(),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetTextureLUT(G_TT_NONE),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(NOISE, 0, ENVIRONMENT, PRIMITIVE, 0, 0, 0, PRIMITIVE, NOISE, 0, ENVIRONMENT, PRIMITIVE, 0, 0, 0,
                       PRIMITIVE),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_XLU_SURF | G_RM_XLU_SURF2),
    gsDPSetPrimColor(0, 0, 0, 64, 0, 128),
    gsDPSetEnvColor(8, 32, 8, 128),
    gsDPFillRectangle(40, 48, 280, 192),
    gsDPPipeSync(),
    gsSPEndDisplayList(),
};
s16 gQuitLoadList[] = { 0x65, -1 };
s16 gQuitSetupList[] = { FRONT_ITEM_QUIT, -1 };

s32 gPauseLevel;
s32 gPauseStartLevel;
s32 gPauseCharacter;
s32 gPauseStartCharacter;
s32 gPauseCooperative;
s32 gPauseState;
s32 gNewLevel;
s32 gNewLevelCharacter;
s32 gNewLevelSetup;
s32 gNewLevelFlags;
s32 pausePlayer;
s32 D_overlay_19_000013DC;
s32 D_overlay_19_000013E0;
s32 D_overlay_19_000013E4;
s32 D_overlay_19_000013E8;
s32 D_overlay_19_000013EC;
s32 D_overlay_19_000013F0;
s32 gPauseScreen;
s32 gNextPauseScreen;
s8 gPauseScreenFreed;
s32 gQuitPulse;
s32 gQuitPulseSpeed;
s32 gQuitOption;
s32 gQuitDone;
s32 gQuitConfirm;

void pauseInit(s32 playerIndex) {
    s32 i;
    s32 world;
    Object *obj;

    if (mainGetPauseMode() == 0) {
        obj = objGetPlayerNo(0);
        if (obj != NULL) {
            gPauseCharacter = ((PausePlayer *) obj->racer)->character;
        } else {
            gPauseCharacter = mainGetNextCharacter();
        }
        gPauseStartCharacter = gPauseCharacter;
        gPauseStartLevel = gPauseLevel = levelGetNumber();
        world = levelGetWorld(gPauseLevel);
        i = gPauseWorld = 0;
        while (gPauseWorlds[i].name != NULL && world != gPauseWorlds[i].world) {
            i++;
        }
        if (gPauseWorlds[i].name != NULL) {
            gPauseWorld = i;
        }
        gPauseCooperative = cooperativeGame;
        D_overlay_19_000013DC = 0;
        D_overlay_19_000013E0 = 0;
        D_overlay_19_000013E4 = 0;
        D_overlay_19_000013E8 = 0;
        mainSetPauseMode(1);
        pausetunevol = amTuneGetVolume();
        amTuneSetFade(0.5f, 0);
        frontSetMenuFrame(320, 240);
        amSndPlay(SOUND_PAUSE, NULL);
        D_overlay_19_000013F0 = 0;
        D_overlay_19_000013EC = 1;
        rl_pausePlayer = playerIndex;
        gPauseScreen = PAUSESCREEN_EXIT;
        gNextPauseScreen = PAUSESCREEN_NONE;
        gPauseState = 2;
        rl_pauseSetScreen(PAUSESCREEN_MENU);
        gPauseScreenFreed = FALSE;
    }
}

void pauseSetScreen(s32 screen) {
    gNextPauseScreen = screen;
    gPauseState = 1;
}

s32 pauseGetScreen(void) {
    return gPauseScreen;
}

void pauseFreeClearScreenModule(void) {
    runlinkFreeCode(MODULE_CLEAR_SCREEN);
}

s32 pauseGetPauseCharacter(void) {
    return gPauseCharacter;
}

void pauseCleanupScreen(s32 screen) {
    switch (gPauseScreen) {
        case PAUSESCREEN_MAP:
            frontCleanupMap();
            runlinkFreeCode(MODULE_MAP);
            frontMenuFrameSetEnable(TRUE);
            break;
        case PAUSESCREEN_MENU:
            menuScreenCleanup();
            break;
        case PAUSESCREEN_MULTIPLAYER:
            multiPauseScreenCleanup();
            break;
        case PAUSESCREEN_TRIBALS:
            tribalScreenCleanup();
            runlinkFreeCode(MODULE_MAP);
            frontMenuFrameSetEnable(TRUE);
            break;
        case PAUSESCREEN_WEAPONS:
            weaponScreenCleanup();
            frontMenuFrameSetEnable(TRUE);
            break;
        case PAUSESCREEN_OPTIONS:
            frontCleanupOptionsPage();
            runlinkFreeCode(MODULE_OPTIONS);
            break;
        case PAUSESCREEN_HEALTH:
            healthScreenCleanup();
            runlinkFreeCode(MODULE_HEALTH_SCREEN);
            frontMenuFrameSetEnable(TRUE);
            break;
        case PAUSESCREEN_SHIP:
            shipScreenCleanup();
            break;
        case PAUSESCREEN_INVENTORY:
            inventoryScreenCleanup();
            frontMenuFrameSetEnable(TRUE);
            break;
    }
}

void pauseSetNewLevel(s32 level, s32 character, s32 setup, s32 flags) {
    gNewLevel = level;
    gNewLevelCharacter = character;
    gNewLevelSetup = setup;
    gNewLevelFlags = flags;
    gNextPauseScreen = PAUSESCREEN_CHANGE_LEVEL;
    gPauseState = 1;
}

void pauseUpdate(Gfx **dList, Mtx **mtx, Vertex **vtx, s32 updateRate) {
    s32 changing;

    frontgfx = *dList;
    frontmtx = *mtx;
    frontvtx = *vtx;
    fontWindowDisable(1);
    if (runlinkIsModuleLoaded(MODULE_RAIN)) {
        rainSetDraw(FALSE);
    }
    if (gNextPauseScreen && gPauseScreenFreed) {
        switch (gNextPauseScreen) {
            case PAUSESCREEN_TRIBALS:
                tribalScreenInit();
                break;
            case PAUSESCREEN_MAP:
                frontInitMap(1);
                break;
            case PAUSESCREEN_WEAPONS:
                weaponScreenInit();
                break;
            case PAUSESCREEN_MENU:
                menuScreenInit();
                break;
            case PAUSESCREEN_MULTIPLAYER:
                multiPauseScreenInit();
                break;
            case PAUSESCREEN_OPTIONS:
                frontInitOptionsPage(1);
                break;
            case PAUSESCREEN_HEALTH:
                healthScreenInit();
                break;
            case PAUSESCREEN_SHIP:
                shipScreenInit();
                break;
            case PAUSESCREEN_INVENTORY:
                inventoryScreenInit();
                break;
            case PAUSESCREEN_EXIT:
                mmFlushFreeStack();
                mmSetDelay(0);
                pauseFreeClearScreenModule();
                mmSetDelay(2);
                frontClearMenuFrame(2);
                if (runlinkIsModuleLoaded(MODULE_PAUSE_MENUS)) {
                    runlinkFreeCode(MODULE_PAUSE_MENUS);
                }
                break;
            case PAUSESCREEN_CHANGE_LEVEL:
                mmFlushFreeStack();
                mmSetDelay(0);
                pauseFreeClearScreenModule();
                mmSetDelay(2);
                frontClearMenuFrame(2);
                if (runlinkIsModuleLoaded(MODULE_PAUSE_MENUS)) {
                    runlinkFreeCode(MODULE_PAUSE_MENUS);
                }
                menuFrameChangeLevel(gNewLevel, gNewLevelCharacter, gNewLevelSetup, gNewLevelFlags);
                break;
            case PAUSESCREEN_8:
                break;
        }
        gPauseScreen = gNextPauseScreen;
        gNextPauseScreen = PAUSESCREEN_NONE;
        gPauseState = 2;
        gPauseScreenFreed = FALSE;
    }
    changing = gNextPauseScreen != PAUSESCREEN_NONE && frontGetMenuFrameAlpha() == 255 && frontGetMenuFullyOpen() &&
               gPauseState == 1 && !frontMenuFrameTrackDrawingOn();
    if (!changing) {
        switch (gPauseScreen) {
            case PAUSESCREEN_MENU:
                pauseClearScreen();
                menuScreen(updateRate);
                break;
            case PAUSESCREEN_MULTIPLAYER:
                pauseClearScreen();
                multiPauseScreen(updateRate);
                break;
            case PAUSESCREEN_MAP:
                frontMap(updateRate);
                break;
            case PAUSESCREEN_TRIBALS:
                pauseClearScreen();
                tribalScreen(updateRate);
                break;
            case PAUSESCREEN_WEAPONS:
                pauseClearScreen();
                weaponScreen(updateRate);
                break;
            case PAUSESCREEN_OPTIONS:
                frontOptionsPage(updateRate);
                break;
            case PAUSESCREEN_HEALTH:
                pauseClearScreen();
                healthScreen(updateRate);
                break;
            case PAUSESCREEN_SHIP:
                pauseClearScreen();
                shipScreen(updateRate);
                break;
            case PAUSESCREEN_INVENTORY:
                pauseClearScreen();
                inventoryScreen(updateRate);
                break;
            case PAUSESCREEN_8:
                pauseClearScreen();
                menuScreen(updateRate);
                break;
            case PAUSESCREEN_EXIT:
            case PAUSESCREEN_CHANGE_LEVEL:
                break;
        }
    }
    if (gNextPauseScreen != PAUSESCREEN_NONE) {
        if (gPauseState == 1) {
            if (changing) {
                mmFlushFreeStack();
                mmSetDelay(0);
                pauseCleanupScreen(gPauseScreen);
                mmSetDelay(2);
                gPauseScreenFreed = TRUE;
            } else {
                frontSetMenuFrameFade(4);
            }
        }
    } else {
        frontSetMenuFrameFade(-4);
    }
    *dList = frontgfx;
    *mtx = frontmtx;
    *vtx = frontvtx;
}

s32 targetMode(void) {
    return gPauseTargetMode;
}

void multiPlayerPauseInit(void) {
    if (mainGetPauseMode() == 0) {
        mainSetPauseMode(1);
        pausetunevol = amTuneGetVolume();
        amTuneSetFade(0.5f, 0);
        frontSetMenuFrame(320, 240);
        amSndPlay(SOUND_PAUSE, NULL);
        D_overlay_19_000013F0 = 0;
        D_overlay_19_000013EC = 1;
        gPauseScreen = PAUSESCREEN_EXIT;
        gNextPauseScreen = PAUSESCREEN_NONE;
        gPauseState = 2;
        rl_pauseSetScreen(PAUSESCREEN_MULTIPLAYER);
        gPauseScreenFreed = FALSE;
    }
}

void multiPauseScreenInit(void) {
    loadFrontEndList(gQuitLoadList);
    setupFrontEndList(gQuitSetupList);
    gQuitPulse = 0;
    gQuitDone = FALSE;
    gQuitPulseSpeed = 10;
    gQuitOption = 0;
    gQuitConfirm = FALSE;
}

void multiPauseScreenCleanup(void) {
    freeFrontEndList(gQuitLoadList);
}

void multiPauseScreen(s32 updateRate) {
    s32 i;
    s32 up;
    s32 down;
    s32 left;
    s32 right;
    s32 accept;
    s32 back;
    s32 camMode;
    s32 camNo;
    f32 fov;
    u32 width;
    u32 height;

    i = numberOfPlayers;
    up = down = left = right = accept = back = 0;
    while (i--) {
        accept |= frontJoyPressed[i] & (A_BUTTON | START_BUTTON);
        back |= frontJoyPressed[i] & B_BUTTON;
        up += frontJoyDy[i] > 0;
        down += frontJoyDy[i] < 0;
        left += frontJoyDx[i] < 0;
        right += frontJoyDx[i] > 0;
    }
    gQuitPulse += updateRate * gQuitPulseSpeed;
    if (gQuitPulse > 255) {
        gQuitPulse = 510 - gQuitPulse;
        gQuitPulseSpeed = -gQuitPulseSpeed;
    } else if (gQuitPulse < 0) {
        gQuitPulse = -gQuitPulse;
        gQuitPulseSpeed = -gQuitPulseSpeed;
    }
    camMode = camGetMode();
    camNo = camGetNo();
    fov = camGetFOV();
    camSetMode(0);
    camSetNo(0);
    camSetScissor(&frontgfx);
    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    width >>= 1;
    height >>= 1;
    rcpClearScreen(&frontgfx, &frontmtx, 0);
    texDPInit(&frontgfx);
    gDPSetFogColor(frontgfx++, 255, 255, 255, 255);
    gSPFogPosition(frontgfx++, 1018, 1023);
    gDPPipeSync(frontgfx++);
    pauseClearScreen();
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, 1);
    camResetView(&frontgfx);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_QUIT);
    fontUseFont(2);
    fontColour(255, 255, 255, 255, 255);
    fontBackground(0, 0, 0, 0);
    if (!gQuitConfirm) {
        fontPrintXY(&frontgfx, width, 50, front_text[TEXT_PAUSED], 4);
        if (gQuitOption == 0) {
            fontColour(0, gQuitPulse, 255, 255, 255);
        } else {
            fontColour(0, 255, 255, 255, 255);
        }
        fontPrintXY(&frontgfx, width, 100, front_text[TEXT_CONTINUE], 4);
        if (gQuitOption == 1) {
            fontColour(0, gQuitPulse, 255, 255, 255);
        } else {
            fontColour(0, 255, 255, 255, 255);
        }
        fontPrintXY(&frontgfx, width, 140, front_text[TEXT_QUIT], 4);
    } else {
        fontPrintXY(&frontgfx, width, 50, front_text[TEXT_QUIT], 4);
        fontColour(0, 255, 255, 255, 255);
        fontPrintXY(&frontgfx, width, 100, front_text[TEXT_QUIT_CONFIRM], 4);
        if (gQuitOption == 0) {
            fontColour(0, gQuitPulse, 255, 255, 255);
        } else {
            fontColour(0, 255, 255, 255, 255);
        }
        fontPrintXY(&frontgfx, width - 25, 140, front_text[TEXT_YES], 4);
        if (gQuitOption == 1) {
            fontColour(0, gQuitPulse, 255, 255, 255);
        } else {
            fontColour(0, 255, 255, 255, 255);
        }
        fontPrintXY(&frontgfx, width + 25, 140, front_text[TEXT_NO], 4);
    }
    if (!gQuitDone) {
        if (gQuitConfirm) {
            if (back || (accept && gQuitOption == 1)) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                gQuitOption = 1;
                gQuitConfirm = FALSE;
            } else if (accept) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                gQuitDone = TRUE;
                if (racingInGame) {
                    multiFinished = 10;
                    if (raceGameSingleScreen) {
                        rl_pauseSetNewLevel(racingReturnLevel, racingCharacter, racingReturnSetup, 16);
                    } else {
                        rl_pauseSetNewLevel(0x11D, 3, 0, 16);
                    }
                } else {
                    multiFinished = 10;
                    rl_pauseSetNewLevel(0, 0, 0, 8);
                }
            } else if (right || left) {
                amSndPlay(SOUND_MENU_MOVE, NULL);
                gQuitOption = (gQuitOption + 1) & 1;
            }
        } else {
            if (back || (accept && gQuitOption == 0)) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                gQuitDone = TRUE;
                rl_pauseSetScreen(PAUSESCREEN_EXIT);
            } else if (accept) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                gQuitConfirm = TRUE;
                gQuitOption = 1;
            } else if (up || down) {
                amSndPlay(SOUND_MENU_MOVE, NULL);
                gQuitOption = (gQuitOption + 1) & 1;
            }
        }
    }
    camSetMode(camMode);
    camSetNo(camNo);
    camSetScissor(&frontgfx);
    camSetFOV(fov, 1);
}
