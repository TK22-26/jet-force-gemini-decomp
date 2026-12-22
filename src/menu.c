#include "menu.h"
#include "audio.h"
#include "common.h"
#include "font.h"
#include "gameVi.h"
#include "gsSnd.h"
#include "overlays/overlay12.h"
#include "overlays/overlay14.h"
#include "overlays/overlay31.h"
#include "overlays/overlay37.h"
#include "overlays/overlay40.h"
#include "overlays/overlay42.h"
#include "overlays/overlay57.h"
#include "overlays/overlay58.h"
#include "overlays/overlay60.h"
#include "overlays/overlay61.h"
#include "overlays/overlay62.h"
#include "overlays/overlay63.h"
#include "overlays/overlay9.h"
#include "PR/n_libaudio.h"
#include "runLink.h"
#include "camera.h"
#include "diRcpTrace.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "memory.h"
#include "models.h"
#include "objects.h"
#include "pi.h"
#include "textures.h"

/* Size: 0x20 bytes. A front end item placed on screen. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Model instance fields used when drawing a front end model. */
typedef struct FrontModelHeader {
    /* 0x00 */ u8 pad0[0x4E];
    /* 0x4E */ s8 unk4E;
    /* 0x4F */ u8 pad4F[0x74 - 0x4F];
    /* 0x74 */ Gfx *unk74;
} FrontModelHeader;

typedef struct FrontModel {
    /* 0x00 */ FrontModelHeader *header;
    /* 0x04 */ void *unk4;
    /* 0x08 */ u8 pad8[3];
    /* 0x0B */ s8 unkB;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ void *unk10[1];
} FrontModel;

/* Spawn record for a front end object. */
typedef struct FrontObjectEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s8 unkA;
    /* 0x0B */ s8 unkB;
    /* 0x0C */ s8 unkC;
} FrontObjectEntry;

/* Spawn record for a pickup in a multiplayer level. Size: 0x0C bytes on disk */
typedef struct MultiPickupEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 pad3[7];
    /* 0x0A */ s8 unkA;
    /* 0x0B */ s8 unkB;
} MultiPickupEntry;

extern u8 D_800A5194_A5D94;
extern s16 D_800A508C_A5C8C[];
extern u32 *D_800A51AC_A5DAC;
extern u8 frR;
extern u8 D_800A51B8_A5DB8;
extern u8 frB;
extern s32 D_800A51C4_A5DC4;
extern char **front_text;
extern s32 objtrans;
extern s16 *D_800A51D0_A5DD0;
extern s16 D_800A51D4_A5DD4;
extern s16 D_800A51D8_A5DD8;
extern FrontEndObject D_800A51DC_A5DDC[];
extern Gfx D_800A58A0_A64A0[];
extern Gfx D_A58E8[]; // Physical address of a display list
extern Gfx D_800A58F8_A64F8[];
extern u16 D_800A5918_A6518[];
extern s32 currentGameTime;
extern u8 okayed;
extern u8 disable;
extern u8 multiObjectList;
extern s32 *otherScreen;

/************ .bss ************/

MultiPlayer multiPlayer[4];
u8 multiCharacterType[4];
MultiCharacter multiCharacter[4];
s8 playStatus[4];
s8 playChoice[4];
u16 gameoverFade[4];
MultiPlayer *orderedPlayers[4];
MsgQueue msgQueues[4];
u8 hideinstruments;
s8 charselquitmode;
GlobalFlags globalflags;
Gfx *frontgfx;
Mtx *frontmtx;
Vertex *frontvtx;
Triangle *frontpol;
Game *D_800FF3A8_B1DA8[3];
s32 frontJoyHeld[4];
s32 frontJoyPressed[4];
s8 frontJoyDx[4];
s8 frontJoyDy[4];
s8 frontJoyDxRepeat[4];
s8 D_800FF3E4_B1DE4[4]; // Repeat timers for frontJoyDy
s32 D_800FF3E8_B1DE8[4]; // Buttons held on the previous update
s32 frontendptrs[180];
u8 D_800FF6C8_B20C8[180]; // Whether each front end item is loaded
FrontEndObject currentobjects[54];
u64 D_800FFE40_B2840[OS_YIELD_DATA_SIZE / sizeof(u64)]; // RSP task yield buffer used by rcpFast3d.c

/******************************/

void initFront(void);
void frontInitMode(void);
void frontSetMode(s32 mode);
s32 frontUpdate(Gfx **gfx, Mtx **mtx, Vertex **vtx, Triangle **pol, s32 updateRate);
void frontInstruments(s32 updateRate);
void frontPlayerScreenLimits(s32 player, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
void frontResetJoyInput(void);
void frontReadJoyInput(s32 updateRate);
void freeFrontEndItem(s32 item);
void loadFrontEndItem(s32 item);
void setupFrontEndObject(s32 item);
s32 frontGet2PlayerSplit(void);

void frontInitMenuFrame(void);
void frontInitRarepage(void);
void frontInitStartScreen(void);
void frontInitOptionsPage(s32);
void frontInitMap(s32);
void frontInitCharSelect(void);
void frontInitMultiSelect(void);
void frontInitMultiModeSelect(void);
void frontInitMultiStats(void);
void frontCreditsInit(void);
void frontKeyboardInit(void);
void sprintInitInstruments(void);
void frontInitInstruments(void);
void frontInitMultiInstruments(void);
void frontRarepage(s32 updateRate);
void frontStartScreen(s32 updateRate);
void frontOptionsPage(s32 updateRate);
void frontMap(s32 updateRate);
void frontCharSelect(s32 updateRate);
void frontMultiSelect(s32 updateRate);
void frontMultiModeSelect(s32 updateRate);
void frontMultiStats(s32 updateRate);
void frontCredits(s32 updateRate);
void frontKeyboard(s32 updateRate);
void frontMenuFrameDraw(void);
void frontMenuFrameTick(s32 updateRate);
void frontDeathMatchScores(s32 numPlayers, Object **players, s32 updateRate);
void duckshootDrawTargets(Gfx **gfx, Mtx **mtx, Vertex **vtx, s32 numPlayers);
void sprintDrawInstruments(Gfx **gfx, Mtx **mtx, Vertex **vtx, s32 numPlayers);
void frontSingleInstruments(Object *player, s32 updateRate);

s32 mainGetCurrentLevel(void);
Object **objGetPlayerlist(s32 *count);
void objDoFrees(void);
void objFreeObject(Object *obj);
void objPrintObject(Gfx **gfx, Mtx **mtx, Vertex **vtx, Object *obj);
TextureHeader *texFrame(TextureHeader *texHead, s32 offset);
void camDo2DSprite(Gfx **gfx, Mtx **mtx, Vertex **vtx, ObjectSegment1 *segment, Sprite *sprite, s32 flags, u8 opacity);
void fxScreenEffect(Gfx **gfx, s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 effect);
void fxQueueScreenEffect(s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 effect);

void setLanguage(s32 language) {
    s32 i;
    s32 size;

    if (D_800A51AC_A5DAC == NULL) {
        D_800A51AC_A5DAC = piRomLoad(7);
    }
#ifdef VERSION_jpn
    i = 1;
#else
    switch (language) {
        default:
            i = 1;
            break;
        case 4:
            i = 5;
            break;
        case 3:
            i = 4;
            break;
        case 2:
            i = 3;
            break;
        case 1:
            i = 2;
            break;
    }
#endif
    size = D_800A51AC_A5DAC[i + 1];
    i = D_800A51AC_A5DAC[i];
    size -= i;
    if (front_text != NULL) {
        piRomLoadSection(6, front_text, i, size);
        for (i = 0; i < (s32) D_800A51AC_A5DAC[0]; i++) {
            if ((s32) front_text[i] == -1) {
                front_text[i] = NULL;
            } else {
                front_text[i] = (char *) ((s32) front_text[i] + (s32) front_text);
            }
        }
    }
}

void initFront(void) {
    s32 i;

    D_800FF3A8_B1DA8[0] = (Game *) mmAlloc(sizeof(Game) * 3, COLOUR_TAG_WHITE);
    // Starts at 0 in the original, so entry 0 is rebuilt from the word before the array (frontpol).
    for (i = 0; i < 3; i++) {
        D_800FF3A8_B1DA8[i] = D_800FF3A8_B1DA8[i - 1] + 1;
    }
    front_text = (char **) mmAlloc(0x3000, COLOUR_TAG_WHITE);
#ifdef VERSION_jpn
    frontSetLanguage(0);
#else
    setLanguage(0);
#endif
    i = 0;
    while (i < 180) {
        frontendptrs[i++] = 0;
    }
    D_800A51A0_A5DA0 = 0;
    D_800A51D0_A5DD0 = (s16 *) piRomLoad(0x1A);
    D_800A51D4_A5DD4 = 0;
    while (D_800A51D0_A5DD0[D_800A51D4_A5DD4] != -1) {
        D_800A51D4_A5DD4++;
    }
    D_800A51D8_A5DD8 = 0;
    for (i = 0; i < D_800A51D4_A5DD4; i++) {
        D_800FF6C8_B20C8[i] = FALSE;
    }
    // Kept on one line: the assembler schedules these stores by source line.
    for (i = 0; i < 4; i++) { playChoice[i] = 2; }
}

void frontFreeMode(void) {
    if (runlinkIsModuleLoaded(12) != 0) {
        frontFreeMenuFrame();
    }
    if (D_800A51A0_A5DA0 != 0) {
        switch (frontEndMode) {
            case 0:
                fontWindowFlushStrings(1);
                break;
            case 2:
                frontCleanupRarepage();
                break;
            case 3:
                frontCleanupStartScreen();
                break;
            case 4:
                frontCleanupOptionsPage();
                break;
            case 5:
                frontCleanupCharSelect();
                break;
            case 6:
                frontCleanupMultiSelect();
                break;
            case 8:
                frontCleanupMultiModeSelect();
                break;
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
                frontCleanupMultiStats();
                break;
            case 24:
                frontKeyboardCleanup();
                break;
            case 16:
                if (
#ifdef VERSION_kiosk
                    multiGameType == 4 || racingInGame
#else
                    (multiPlayerGame && multiGameType == 4) || racingInGame
#endif
                ) {
                    sprintFreeInstruments();
                } else if (numberOfPlayers == 1) {
                    frontCleanupInstruments();
                } else {
                    frontCleanupMultiInstruments();
                }
                break;
            case 17:
                frontCleanupMap();
                runlinkFreeCode(9);
                break;
        }
        D_800A51A0_A5DA0 = 0;
    }
}

void frontInitMode(void) {
    frontInitMenuFrame();
    if (D_800A51A0_A5DA0 == 0) {
        switch (frontEndMode) {
            case 0:
                break;
            case 2:
                frontInitRarepage();
                break;
            case 3:
                frontInitStartScreen();
                break;
            case 4:
                frontInitOptionsPage(0);
                break;
            case 17:
                frontInitMap(0);
                break;
            case 5:
                frontInitCharSelect();
                break;
            case 6:
                frontInitMultiSelect();
                break;
            case 8:
                frontInitMultiModeSelect();
                break;
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
                frontInitMultiStats();
                break;
            case 23:
                frontCreditsInit();
                break;
            case 24:
                frontKeyboardInit();
                break;
            case 16:
                if ((multiPlayerGame && multiGameType == 4) || racingInGame) {
                    sprintInitInstruments();
                } else {
                    runlinkDownloadCode(6);
                    if (numberOfPlayers == 1) {
                        frontInitInstruments();
                    } else {
                        frontInitMultiInstruments();
                    }
                }
                break;
        }
        D_800A51A0_A5DA0 = 1;
    }
}

void frontSetMode(s32 mode) {
    frontFreeMode();
    frontEndMode = mode;
    frontInitMode();
    frontResetJoyInput();
    okayed = 0;
    disable = 1;
    if (mode == 0) {
        multiPlayerGame = 0;
        numberOfPlayers = 1;
        numberOfCameras = 1;
    }
}

s32 frontGetMode(void) {
    return frontEndMode;
}

s32 frontUpdate(Gfx **gfx, Mtx **mtx, Vertex **vtx, Triangle **pol, s32 updateRate) {
    frontReadJoyInput(updateRate);
    frontgfx = *gfx;
    frontmtx = *mtx;
    frontvtx = *vtx;
    frontpol = *pol;
    diRcpTrace(frontgfx, "front/front.c", 598);
    if (frontMenuFrameTrackDrawingOn()) {
        switch (frontEndMode) {
            case 0:
                break;
            case 2:
                frontRarepage(updateRate);
                break;
            case 3:
                frontStartScreen(updateRate);
                break;
            case 4:
                frontOptionsPage(updateRate);
                break;
            case 17:
                frontMap(updateRate);
                break;
            case 5:
                frontCharSelect(updateRate);
                break;
            case 6:
                frontMultiSelect(updateRate);
                break;
            case 8:
                frontMultiModeSelect(updateRate);
                break;
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
                frontMultiStats(updateRate);
                break;
            case 23:
                frontCredits(updateRate);
                break;
            case 24:
                frontKeyboard(updateRate);
                break;
            case 16:
                frontInstruments(updateRate);
                break;
        }
    }
    frontMenuFrameDraw();
    frontMenuFrameTick(updateRate);
    diRcpTrace(frontgfx, "front/front.c", 634);
    *gfx = frontgfx;
    *mtx = frontmtx;
    *vtx = frontvtx;
    *pol = frontpol;
    disable = 0;
    return 0;
}

void frontDemoMessage(Gfx **gfx, s32 updateRate) {
    s32 x;
    s32 y;

    D_800A5194_A5D94 += updateRate;
    if (D_800A5194_A5D94 & 0x10) {
        x = 160;
        y = 208;
        viConvertXY(&x, &y);
        setLanguage(frontGetLanguage());
        fontUseFont(FONT_LARGE);
        fontBackground(0, 0, 0, 0);
        fontColour(0, 0, 0, 255, 255);
        fontPrintXY(gfx, x + 1, y + 1, front_text[49], 12);
        fontColour(255, 255, 255, 0, 255);
        fontPrintXY(gfx, x, y, front_text[49], 12);
    }
}

void frontInstruments(s32 updateRate) {
    s32 numPlayers;
    Object **players;

    players = objGetPlayerlist(&numPlayers);
    if (multiPlayerGame) {
        switch (multiGameType & 0xF) {
            case 0:
                frontDeathMatchScores(numPlayers, players, updateRate);
                break;
            case 6:
                duckshootDrawTargets(&frontgfx, &frontmtx, &frontvtx, numberOfPlayers);
                break;
            case 4:
                sprintDrawInstruments(&frontgfx, &frontmtx, &frontvtx, numberOfPlayers);
                break;
        }
    } else if (racingInGame) {
        sprintDrawInstruments(&frontgfx, &frontmtx, &frontvtx, numberOfPlayers);
    } else if (numPlayers > 0) {
        frontSingleInstruments(players[0], updateRate);
    }
}

s32 frontUpdateTimer(s32 unused, s32 limit, s32 updateRate) {
    s32 finished;

    finished = FALSE;
    if (!mainGetPauseMode()) {
        currentGameTime += updateRate;
    }
    if (currentGameTime >= limit) {
        currentGameTime = limit;
        finished = TRUE;
    }
    return finished;
}

void frontPrintNum(s32 num, s32 x, s32 y, s32 font, s32 digits, u32 colour, u32 padColour) {
    s32 texS;
    s32 left;
    s32 count;
    s32 right;
    s32 bottom;
    s32 top;
    s32 texT;
    s32 height;
    s32 width;
    Gfx *cmd;
    TextureHeader *tex;
    u32 screenWidth;
    u32 screenHeight;

    viGetCurrentSize((s32 *) &screenWidth, (s32 *) &screenHeight);
    x += screenWidth >> 1;
    y = (screenHeight >> 1) - y;
    tex = (TextureHeader *) frontendptrs[font];
    if (tex != NULL) {
        switch (font) {
            case 9:
                width = 8;
                height = 8;
                break;
            case 8:
                width = 11;
                height = 12;
                break;
        }
        gSPDisplayList(frontgfx++, D_800A58A0_A64A0);
        gDkrDmaDisplayList(frontgfx++, D_A58E8, 2);
        left = x << 2;
        texT = (tex->height - 1) << 5;
        top = y << 2;
        right = (width << 2) + (x << 2);
        bottom = (tex->height << 2) + (y << 2);
        cmd = tex->cmd;
        frontgfx->words.w0 = cmd->words.w0;
        frontgfx->words.w1 = (u32) OS_PHYSICAL_TO_K0(texFrame(tex, 0));
        frontgfx++;
        cmd++;
        fast3d_cmd(frontgfx++, _SHIFTL(G_DMADL, 24, 8) | _SHIFTL((tex->numberOfCommands - 1), 16, 8) | _SHIFTL((tex->numberOfCommands - 1) << 3, 0, 16), (u32) OS_PHYSICAL_TO_K0(cmd));
        gDPSetPrimColorRGBA(frontgfx++, colour);
        count = 0;
        while (num != 0) {
            texS = ((num - 1) % 10) * (width << 5);
            right -= height << 2;
            left -= height << 2;
            gSPTextureRectangle(frontgfx++, left, top, right, bottom, 0, texS, texT, 1 << 10,
                                -1 << 10);
            num /= 10;
            count++;
        }
        gDPSetPrimColorRGBA(frontgfx++, padColour);
        for (count = digits - count; count != 0; count--) {
            texS = 9 * (width << 5);
            right -= height << 2;
            left -= height << 2;
            gSPTextureRectangle(frontgfx++, left, top, right, bottom, 0, texS, texT, 1 << 10, -1 << 10);
            num /= 10;
        }
    }
}

void frontDrawRectangles(Gfx **gfx, s32 count, FrontRectangle *rect, s32 mode) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    u32 colour;
    u32 width;
    u32 height;
    u32 newColour;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    gSPDisplayList((*gfx)++, D_800A58F8_A64F8);
    if (mode) {
        gDPSetOtherMode((*gfx)++, DKR_OMH_1CYC_BILERP, DKR_OML_COMMON | G_RM_CLD_SURF | G_RM_CLD_SURF2);
    } else {
        gDPSetOtherMode((*gfx)++, DKR_OMH_1CYC_BILERP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2);
    }
    colour = rect->colour;
    gDPSetPrimColorRGBA((*gfx)++, colour);
    while (count--) {
        x2 = rect->x2;
        y2 = rect->y2;
        if (x2 >= 0 && y2 >= 0) {
            x1 = rect->x1;
            y1 = rect->y1;
            if (x1 < (s32) width && y1 < (s32) height) {
                if (x1 < 0) {
                    x1 = 0;
                }
                if (y1 < 0) {
                    y1 = 0;
                }
                if (x2 > (s32) width) {
                    x2 = width;
                }
                if (y2 > (s32) height) {
                    y2 = height;
                }
                newColour = rect->colour;
                if (colour != newColour) {
                    gDPPipeSync((*gfx)++);
                    colour = newColour;
                    gDPSetPrimColorRGBA((*gfx)++, newColour);
                }
                gDPFillRectangle((*gfx)++, x1, y1, x2, y2);
            }
        }
        rect++;
    }
    texDPInit(gfx);
    gDPSetPrimColorRGBA((*gfx)++, -1);
}

void frontDrawRectangle(Gfx **gfx, s32 x1, s32 y1, s32 x2, s32 y2, u32 colour) {
    FrontRectangle rect;

    rect.x1 = x1;
    rect.y1 = y1;
    rect.x2 = x2;
    rect.y2 = y2;
    rect.colour = colour;
    frontDrawRectangles(gfx, 1, &rect, TRUE);
}

void frontFlashScreen(Gfx **gfx, s32 player, s32 effect) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 width;
    s32 height;

    frontPlayerScreenLimits(player, &x1, &y1, &x2, &y2);
    viGetCurrentSize(&width, &height);
    if (gfx != NULL) {
        fxScreenEffect(gfx, otherScreen, width, height, x1, y1, x2, y2, effect);
    } else {
        fxQueueScreenEffect(otherScreen, width, height, x1, y1, x2, y2, effect);
    }
}

void frontPlayerScreenLimits(s32 player, s32 *x1, s32 *y1, s32 *x2, s32 *y2) {
    s32 videoMode;
    s32 index;
    s16 *limits;

    videoMode = viGetVideoMode();
    index = (((numberOfCameras - 1) << 2) + player) << 2;
    if ((videoMode & 1) || (numberOfCameras == 2 && frontGet2PlayerSplit())) {
        index += 64;
    }
    limits = &D_800A508C_A5C8C[index];
    *x1 = limits[0];
    *y1 = limits[1];
    viConvertXY(x1, y1);
    *x2 = limits[2];
    *y2 = limits[3];
    viConvertXY(x2, y2);
}

void frontResetJoyInput(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        D_800FF3E8_B1DE8[i] = -1;
        frontJoyDxRepeat[i] = 20;
        D_800FF3E4_B1DE4[i] = 15;
    }
}

void frontReadJoyInput(s32 updateRate) {
    s32 i;

    for (i = 0; i < 4; i++) {
        frontJoyHeld[i] = joyGetButtons(i);
        frontJoyPressed[i] = frontJoyHeld[i] & ~D_800FF3E8_B1DE8[i];
        D_800FF3E8_B1DE8[i] = frontJoyHeld[i];

        frontJoyDx[i] = joyGetStickX(i);
        if (frontJoyDx[i] < -35) {
            if (frontJoyDxRepeat[i] < 0) {
                frontJoyDxRepeat[i] += updateRate;
                if (frontJoyDxRepeat[i] >= 0) {
                    frontJoyDxRepeat[i] = -15;
                } else {
                    frontJoyDx[i] = 0;
                }
            } else {
                frontJoyDxRepeat[i] = -20;
            }
        } else if (frontJoyDx[i] > 35) {
            if (frontJoyDxRepeat[i] > 0) {
                frontJoyDxRepeat[i] -= updateRate;
                if (frontJoyDxRepeat[i] <= 0) {
                    frontJoyDxRepeat[i] = 15;
                } else {
                    frontJoyDx[i] = 0;
                }
            } else {
                frontJoyDxRepeat[i] = 20;
            }
        } else {
            frontJoyDx[i] = 0;
            frontJoyDxRepeat[i] = 0;
        }

        frontJoyDy[i] = joyGetStickY(i);
        if (frontJoyDy[i] < -35) {
            if (D_800FF3E4_B1DE4[i] < 0) {
                D_800FF3E4_B1DE4[i] += updateRate;
                if (D_800FF3E4_B1DE4[i] >= 0) {
                    D_800FF3E4_B1DE4[i] = -15;
                } else {
                    frontJoyDy[i] = 0;
                }
            } else {
                D_800FF3E4_B1DE4[i] = -20;
            }
        } else if (frontJoyDy[i] > 35) {
            if (D_800FF3E4_B1DE4[i] > 0) {
                D_800FF3E4_B1DE4[i] -= updateRate;
                if (D_800FF3E4_B1DE4[i] <= 0) {
                    D_800FF3E4_B1DE4[i] = 15;
                } else {
                    frontJoyDy[i] = 0;
                }
            } else {
                D_800FF3E4_B1DE4[i] = 20;
            }
        } else {
            frontJoyDy[i] = 0;
            D_800FF3E4_B1DE4[i] = 0;
        }
    }
}

void freeFrontEndList(s16 *list) {
    s32 i;
    i = 0;
    while (list[i] != -1) {
        freeFrontEndItem(list[i++]);
    }
}

void freeFrontEndItem(s32 item) {
    if (D_800FF6C8_B20C8[item]) {
        if (frontendptrs[item] != 0) {
            if ((D_800A51D0_A5DD0[item] & 0xC000) == 0xC000 && frontendptrs[item] != 0) {
                texFreeTexture((TextureHeader *) frontendptrs[item]);
            } else if (D_800A51D0_A5DD0[item] & 0x8000) {
                texFreeSprite((TextureSprite *) frontendptrs[item]);
            } else if (D_800A51D0_A5DD0[item] & 0x4000) {
                objFreeObject((Object *) frontendptrs[item]);
            } else {
                modFreeModel((ModelInstance_JFG *) frontendptrs[item]);
            }
        }
        frontendptrs[item] = 0;
        D_800FF6C8_B20C8[item] = FALSE;
        D_800A51D8_A5DD8--;
        objDoFrees();
    }
}

void loadFrontEndList(s16 *list) {
    s32 i;
    i = 0;
    while (list[i] != -1) {
        loadFrontEndItem(list[i++]);
    }
}

const char D_800AD390_ADF90[] = "loadFrontEndItem() - Item no %d out of range 0-%d\n";

void loadFrontEndItem(s32 item) {
    FrontObjectEntry entry;
    Object *obj;
    TextureSprite *sprite;

    if (!D_800FF6C8_B20C8[item]) {
        if ((D_800A51D0_A5DD0[item] & 0xC000) == 0xC000) {
            frontendptrs[item] = (s32) texLoadTexture(D_800A51D0_A5DD0[item] & 0x3FFF);
        } else if (D_800A51D0_A5DD0[item] & 0x8000) {
            frontendptrs[item] = (s32) texLoadSprite(D_800A51D0_A5DD0[item] & 0x3FFF, 0);
        } else if (D_800A51D0_A5DD0[item] & 0x4000) {
            entry.objectID = D_800A51D0_A5DD0[item] & 0x3FFF;
            entry.size = 10;
            entry.x = 0;
            entry.y = 0;
            entry.z = 0;
            entry.unkC = 0;
            entry.unkB = 64;
            entry.unkA = 0;
            obj = objSetupObject((LevelObjectEntryCommon *) &entry, 0);
            if (((s8 *) obj->segment.header)[0x1F] > 0) {
                sprite = obj->sprites[0];
                ((u8 *) sprite)[0xA] = 2;
            }
            frontendptrs[item] = (s32) obj;
        } else {
            frontendptrs[item] = (s32) modLoadModel(D_800A51D0_A5DD0[item] & 0x3FFF, 0);
        }
        D_800FF6C8_B20C8[item] = TRUE;
        D_800A51D8_A5DD8++;
    }
}

void setupFrontEndList(s16 *list) {
    s32 i;
    i = 0;
    while (list[i] != -1) {
        setupFrontEndObject(list[i++]);
    }
}

void setupFrontEndObject(s32 item) {
    currentobjects[item].trans.rotation.y_rotation = D_800A51DC_A5DDC[item].trans.rotation.y_rotation;
    currentobjects[item].trans.rotation.x_rotation = D_800A51DC_A5DDC[item].trans.rotation.x_rotation;
    currentobjects[item].trans.rotation.z_rotation = D_800A51DC_A5DDC[item].trans.rotation.z_rotation;
    currentobjects[item].trans.flags = D_800A51DC_A5DDC[item].trans.flags;
    currentobjects[item].trans.x_position = D_800A51DC_A5DDC[item].trans.x_position;
    currentobjects[item].trans.y_position = D_800A51DC_A5DDC[item].trans.y_position;
    currentobjects[item].trans.z_position = D_800A51DC_A5DDC[item].trans.z_position;
    currentobjects[item].trans.scale = D_800A51DC_A5DDC[item].trans.scale;
    currentobjects[item].frame = D_800A51DC_A5DDC[item].frame;
    currentobjects[item].unk1C = D_800A51DC_A5DDC[item].unk1C;
    currentobjects[item].unk1D = D_800A51DC_A5DDC[item].unk1D;
    currentobjects[item].unk1E = D_800A51DC_A5DDC[item].unk1E;
    currentobjects[item].unk1F = D_800A51DC_A5DDC[item].unk1F;
}

void frontDrawObj(s32 index) {
    FrontEndObject *item;
    s32 flags;
    FrontModel *model;
    Object *obj;
    ObjectSegment1 segment;
    void *sprite;

    item = &currentobjects[index];
    if (frontendptrs[item->trans.flags] == 0 || (D_800A51D0_A5DD0[item->trans.flags] & 0xC000) == 0xC000) {
        return;
    }
    segment.trans.rotation.y_rotation = item->trans.rotation.y_rotation;
    segment.trans.rotation.x_rotation = item->trans.rotation.x_rotation;
    segment.trans.rotation.z_rotation = item->trans.rotation.z_rotation;
    segment.trans.x_position = item->trans.x_position;
    segment.trans.y_position = item->trans.y_position;
    segment.trans.z_position = item->trans.z_position;
    segment.trans.scale = item->trans.scale;
    if (D_800A51D0_A5DD0[item->trans.flags] & 0x4000) {
        obj = (Object *) frontendptrs[item->trans.flags];
        obj->segment.trans.rotation.y_rotation = item->trans.rotation.y_rotation;
        obj->segment.trans.rotation.x_rotation = item->trans.rotation.x_rotation;
        obj->segment.trans.rotation.z_rotation = item->trans.rotation.z_rotation;
        obj->segment.trans.x_position = item->trans.x_position;
        obj->segment.trans.y_position = item->trans.y_position;
        obj->segment.trans.z_position = item->trans.z_position;
        obj->segment.trans.scale = item->trans.scale;
        obj->segment.opacity = objtrans;
        objPrintObject(&frontgfx, &frontmtx, &frontvtx, obj);
    } else if (D_800A51D0_A5DD0[item->trans.flags] & 0x8000) {
        segment.unk28 = item->frame;
        sprite = (void *) frontendptrs[item->trans.flags];
        gDPPipeSync(frontgfx++);
        gDPSetPrimColor(frontgfx++, 0, 0, frR, D_800A51B8_A5DB8, frB, objtrans);
        gDPSetEnvColor(frontgfx++, 255, 255, 255, 0);
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &segment, sprite, D_800A51C4_A5DC4, objtrans);
        gDPPipeSync(frontgfx++);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    } else {
        gDPPipeSync(frontgfx++);
        if (objtrans < 255) {
            gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, objtrans);
        } else {
            gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
        }
        gDPSetEnvColor(frontgfx++, 255, 255, 255, 0);
        segment.unk28 = item->frame * 0.0625f;
        model = (FrontModel *) frontendptrs[item->trans.flags];
        if (model->header->unk4E == 0) {
            camPushModelMtx(&frontgfx, &frontmtx, &segment.trans, 1.0f, 0.0f);
            fast3d_cmd(frontgfx++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_PHYSICAL_TO_K0(model->unk10[model->unkB]), 0, 24),
                       (u32) OS_PHYSICAL_TO_K0(model->unk4));
            gSPDisplayList(frontgfx++, OS_PHYSICAL_TO_K0(model->header->unk74));
            fast3d_cmd(frontgfx++, _SHIFTL(G_DMAOFFSETS, 24, 8), 0);
            camPopModelMtx(&frontgfx);
        }
        if (objtrans < 255) {
            gDPPipeSync(frontgfx++);
            gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
        }
    }
}

void frontSetupMultiPickup(MultiPickupEntry *entry) {
    s32 level;
    s32 i;
    u8 buffer[40];
    MultiPickup *list;
    s32 size;
    Object *obj;
    u8 *src;
    u8 *dst;
    s32 count;
    s32 pad[3]; // Unused, needed for the original stack frame
    MultiObjectTable *table;

    table = NULL;
    if ((multiGameType & 0xF) == 0) {
        table = getDeathMatchObjectTable();
    }
    if (table != NULL) {
        i = 0;
        level = mainGetCurrentLevel();
        while (table[i].level >= 0 && table[i].level != level) {
            i++;
        }
        if (table[i].level == level) {
            list = table[i].lists[multiObjectList];
            switch (list[entry->unkA].objectID) {
                case 207:
                case 231:
                case 232:
                    size = 16;
                    buffer[11] = list[entry->unkA].unk2;
                    buffer[10] = list[entry->unkA].unk4;
                    break;
                case 169:
                case 233:
                    size = 12;
                    buffer[10] = list[entry->unkA].unk2;
                    buffer[11] = list[entry->unkA].unk4;
                    break;
                case 250:
                case 251:
                case 252:
                case 253:
                case 254:
                case 255:
                case 256:
                case 257:
                case 258:
                case 259:
                case 260:
                case 261:
                case 291:
                case 292:
                case 293:
                    size = 12;
                    buffer[10] = 0;
                    buffer[11] = list[entry->unkA].unk2;
                    break;
                case 298:
                    size = 12;
                    buffer[10] = list[entry->unkA].unk2;
                    buffer[11] = list[entry->unkA].unk4;
                    break;
                case 828:
                    size = 12;
                    buffer[10] = list[entry->unkA].unk2;
                    buffer[11] = list[entry->unkA].unk4;
                    break;
                default:
                    return;
            }
            src = (u8 *) entry;
            dst = buffer;
            count = 10;
            while (count--) {
                *dst++ = *src++;
            }
            ((MultiPickupEntry *) buffer)->objectID = list[entry->unkA].objectID;
            buffer[2] = size;
            obj = objSetupObject((LevelObjectEntryCommon *) buffer, 1);
            if (obj != NULL) {
                obj->segment.unk3C = 0;
            }
        }
    }
}

s32 frontGameSelected(void) {
    return 0;
}

s32 frontGetWorldLevel(void) {
    return 0;
}

char *frontGetWorldName(s32 world) {
    return front_text[D_800A5918_A6518[world]];
}

s32 frontGetLanguage(void) {
#ifdef VERSION_jpn
    return 0;
#else
    return globalflags.language;
#endif
}

void frontSetLanguage(s32 language) {
#ifdef VERSION_jpn
    globalflags.language = 0;
    setLanguage(0);
#else
    globalflags.language = language;
    setLanguage(language);
#endif
}

s32 frontGetScreenMode(void) {
    s32 mode;

    mode = 0;
    if (globalflags.widescreen) {
        mode = 1;
    }
    if (globalflags.screenModeHi) {
        mode |= 2;
    }
    return mode;
}

void frontSetScreenMode(s32 mode) {
    if ((mode & 3) != D_800A51A8_A5DA8) {
        D_800A51A8_A5DA8 = mode & 3;
        if (D_800A51A8_A5DA8 & 1) {
            globalflags.widescreen = 1;
        } else {
            globalflags.widescreen = 0;
        }
        if (D_800A51A8_A5DA8 & 2) {
            globalflags.screenModeHi = 1;
        } else {
            globalflags.screenModeHi = 0;
        }
    }
}

void frontStoreScreenMode(void) {
    D_800A51A4_A5DA4 = D_800A51A8_A5DA8;
}

u8 frontRecallScreenMode(void) {
    return D_800A51A4_A5DA4;
}

s32 frontGetLevelScreenMode(s32 level) {
    switch (D_800A51A8_A5DA8) {
        case 3:
            return 3;
        case 2:
            return levelGetScreenMode(level) | 2;
        case 1:
            return 1;
        default:
            return levelGetScreenMode(level);
    }
}

s8 frontGetWideAdjust(void) {
    return globalflags.widescreenVOffset;
}

void frontSetWideAdjust(s32 offset) {
    viSetWideAdjust(offset);
    globalflags.widescreenVOffset = viGetWideAdjust();
}

u8 frontGetStereoMode(void) {
    return globalflags.speakerSetting;
}

void frontSetStereoMode(s32 mode) {
    if (mode < 0) {
        mode = 0;
    }
    if (mode >= 4) {
        mode = 3;
    }
    globalflags.speakerSetting = mode;
    alSurround_OutputType(D_800A5938_A6538[mode]);
}

u16 frontGetSfxVolume(void) {
    return globalflags.SFXVolume;
}

void frontSetSfxVolume(s32 volume) {
    if (volume < 0) {
        volume = 0;
    }
    if (volume > 0x100) {
        volume = 0x100;
    }
    globalflags.SFXVolume = volume;
    gsSndpSetGlobalVolume(volume);
}

u16 frontGetBgmVolume(void) {
    return globalflags.musicVolume;
}

void frontSetBgmVolume(s32 volume) {
    if (volume < 0) {
        volume = 0;
    }
    if (volume > 0x100) {
        volume = 0x100;
    }
    globalflags.musicVolume = volume;
    amTuneSetGlobalVolume(volume);
}

s32 frontGet2PlayerSplit(void) {
    s32 split;
    split = globalflags.twoPlayerSplit;
    return split;
}

void frontSet2PlayerSplit(s32 split) {
    globalflags.twoPlayerSplit = split & 1;
}

u8 frontGetTargetControl(s32 mode) {
    return globalflags.selectedControlModes[mode & 3];
}

void frontSetTargetControl(s32 mode, s32 value) {
    globalflags.selectedControlModes[mode & 3] = value & 1;
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
void frontCharSelectSetQuitMode(s32 mode) {
    charselquitmode = mode;
}
#endif

#ifdef VERSION_jpn
// Render the three parts of a time with fixed digit spacing.
void frontPrintFixedWidthTime(s32 x, s32 y, char *minutes, char *seconds, char *fraction, char separator) {
    char buf[20];
    char digit[2];
    s32 offset;

    offset = 0;
    if (minutes[1]) {
        offset = 10;
    }
    sprintf(buf, "%s", minutes);
    digit[1] = 0;
    digit[0] = buf[0];
    fontPrintXY(&frontgfx, x, y, digit, 1);
    digit[0] = buf[1];
    fontPrintXY(&frontgfx, x + offset, y, digit, 1);
    fontPrintXY(&frontgfx, x + offset + 7, y, ":", 1);
    sprintf(buf, "%s", seconds);
    digit[1] = 0;
    digit[0] = buf[0];
    fontPrintXY(&frontgfx, x + offset + 14, y, digit, 1);
    digit[0] = buf[1];
    fontPrintXY(&frontgfx, x + offset + 24, y, digit, 1);
    digit[1] = 0;
    digit[0] = separator;
    fontPrintXY(&frontgfx, (separator == '.' ? 4 : 0) + x + offset + 31, y, digit, 1);
    sprintf(buf, "%s", fraction);
    digit[1] = 0;
    digit[0] = buf[0];
    fontPrintXY(&frontgfx, x + offset + 38, y, digit, 1);
    digit[0] = buf[1];
    fontPrintXY(&frontgfx, x + offset + 48, y, digit, 1);
}
#endif
