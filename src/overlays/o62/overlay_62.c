// RunLink resolves these imports on load. Keep the original header prototypes.
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define frontDrawObj rl_frontDrawObj
#define viGetCurrentSize rl_viGetCurrentSize
#define rcpClearScreen rl_rcpClearScreen
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define pauseClearScreen rl_pauseClearScreen
#define camSetNo rl_camSetNo
#define camOverrideProjScales rl_camOverrideProjScales
#define camSetFOV rl_camSetFOV
#define camSetView rl_camSetView
#define camSetScissor rl_camSetScissor
#define camStandardPersp rl_camStandardPersp
#define objAnimDframe rl_objAnimDframe
#define Sinf rl_Sinf
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define sprintf rl_sprintf
#define amTunePlay rl_amTunePlay
#define amTuneSetFade rl_amTuneSetFade
#define amSndPlay rl_amSndPlay
#define mainTitlePageInit rl_mainTitlePageInit
#define mainRefreshMultiPlayer rl_mainRefreshMultiPlayer
#define mainChangeCameras rl_mainChangeCameras
#define mainChangeLevel rl_mainChangeLevel
#define mainSetAnimGroup rl_mainSetAnimGroup
#define mainSetMode rl_mainSetMode
#define front_text rl_front_text
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontendptrs rl_frontendptrs
#define currentobjects rl_currentobjects
#define frontJoyPressed rl_frontJoyPressed
#define frontJoyHeld rl_frontJoyHeld
#define frontJoyDx rl_frontJoyDx
#define frontJoyDy rl_frontJoyDy
#define okayed rl_okayed
#define numberOfPlayers rl_numberOfPlayers
#define numberOfAI rl_numberOfAI
#define globalflags rl_globalflags
#define gameoverFade rl_gameoverFade
#define currentGameTime rl_currentGameTime
#define radarMode rl_radarMode
#define multiPlayer rl_multiPlayer
#define multiFinished rl_multiFinished
#define multiLevelChoice rl_multiLevelChoice
#define multiGameType rl_multiGameType
#define multiGameTime rl_multiGameTime
#define multiGameLife rl_multiGameLife
#define multiGameTarget rl_multiGameTarget
#define multiObjectList rl_multiObjectList
#define gameType rl_gameType
#define deathMatchLevel rl_deathMatchLevel
#define deathMatchType rl_deathMatchType
#define deathMatchTime rl_deathMatchTime
#define deathMatchKills rl_deathMatchKills
#define deathMatchLife rl_deathMatchLife
#define deathMatchObjectList rl_deathMatchObjectList
#define raceGameLevel rl_raceGameLevel
#define raceGameType rl_raceGameType
#define raceGameLaps rl_raceGameLaps
#define raceGameTime rl_raceGameTime
#define raceGamePickups rl_raceGamePickups
#define raceGameStartBoost rl_raceGameStartBoost
#define raceGameSingleScreen rl_raceGameSingleScreen
#define clayPigeonLevel rl_clayPigeonLevel
#define clayPigeonAmmoChoice rl_clayPigeonAmmoChoice
#define clayPigeonAmmo rl_clayPigeonAmmo
#define clayPigeonCursor rl_clayPigeonCursor

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "font.h"
#include "gameVi.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "textures.h"
#include "overlays/overlay62.h"

#define SOUND_MOVE 363
#define SOUND_CHANGE 364
#define SOUND_SELECT 365

#define FRONT_ITEM_MODE_MODEL 129

#ifdef VERSION_pal
#define MODE_TEXT(id) ((id) + 1)
#define MODE_FPS 50
#else
#define MODE_TEXT(id) (id)
#define MODE_FPS 60
#endif

#define TEXT_MINUTES MODE_TEXT(330)
#define TEXT_MINUTE MODE_TEXT(331)
#define TEXT_LIVES MODE_TEXT(332)
#define TEXT_LIFE MODE_TEXT(333)
#define TEXT_KILLS MODE_TEXT(334)
#define TEXT_KILL MODE_TEXT(335)
#define TEXT_LAPS MODE_TEXT(341)
#define TEXT_PICKUPS MODE_TEXT(343)
#define TEXT_START_BOOST MODE_TEXT(344)
#define TEXT_UNLIMITED MODE_TEXT(352)
#define TEXT_AMMO MODE_TEXT(353)

// Noise scaled by PRIMITIVE over ENVIRONMENT, alpha from ENVIRONMENT
#define G_CC_NOISE_PRIM_ENV NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT

#define MODE_OPTION_COUNT 8
#define MODE_OPTION_START 7
#define PAGE_EXIT_DELAY 30 // Updates before B may leave the page.

#define DEATH_MATCH_LEVEL_COUNT 8
#define RACE_LEVEL_COUNT 4
#define CLAY_PIGEON_LEVEL_COUNT 3

typedef enum GameTypeChoice {
    GAME_DEATH_MATCH,
    GAME_RACE,
    GAME_CLAY_PIGEON
} GameTypeChoice;

typedef enum DeathMatchType {
    DEATH_MATCH_TIME,
    DEATH_MATCH_KILLS,
    DEATH_MATCH_LIVES
} DeathMatchType;

// Option 0 always changes the game type. The use of the others depends on it.
typedef enum ModeState {
    MODE_GAME_TYPE,
    MODE_OPTION_1,
    MODE_OPTION_2,
    MODE_OPTION_3,
    MODE_OPTION_4,
    MODE_OPTION_5,
    MODE_OPTION_6,
    MODE_START,
    MODE_MENU
} ModeState;

/* Size: 0x20 bytes. A front end item placed on screen, see menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Object fields used by the animated menu model, see SetupObject in objects.c. */
typedef struct ModeObject {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 animFrame; // 0 to 1
    /* 0x2C */ u8 pad2C[0x6C - 0x2C];
    /* 0x6C */ ModelInstance_JFG **models;
} ModeObject;

/* Size: 4 bytes */
typedef struct DeathMatchLevel {
    /* 0x00 */ u16 unlockFlag; // Tested against globalflags.unk68, 0 when always available
    /* 0x02 */ s16 level;
} DeathMatchLevel;

/* Size: 6 bytes */
typedef struct RaceLevel {
    /* 0x00 */ u16 unlockFlag; // Tested against globalflags.unk6A
    /* 0x02 */ s16 level;
    /* 0x04 */ u8 singleScreen;
} RaceLevel;

/* Size: 8 bytes */
typedef struct ClayPigeonLevel {
    /* 0x00 */ u16 unlockFlag; // Tested against globalflags.unk6B
    /* 0x02 */ s16 level;
    /* 0x04 */ s32 time;
} ClayPigeonLevel;

extern char **front_text;
extern s32 frontendptrs[180];
extern FrontEndObject currentobjects[54];
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern s32 frontJoyPressed[4];
extern s32 frontJoyHeld[4];
extern s8 frontJoyDx[4];
extern s8 frontJoyDy[4];
extern s8 okayed;
extern s32 currentGameTime;
extern u8 radarMode;
extern u8 numberOfAI;
extern u8 multiFinished;
extern s16 multiLevelChoice;
extern s32 multiGameTime;
extern s16 multiGameTarget;
extern u8 multiObjectList;
extern u8 gameType;
extern s8 deathMatchLevel;
extern s8 deathMatchType;
extern s8 deathMatchTime;
extern s8 deathMatchKills;
extern s8 deathMatchLife;
extern s8 deathMatchObjectList;
extern s8 raceGameLevel;
extern s8 raceGameType;
extern s8 raceGameLaps;
extern s8 raceGameTime;
extern s8 raceGamePickups;
extern s8 raceGameStartBoost;
extern s8 raceGameSingleScreen;
extern s8 clayPigeonLevel;
extern s8 clayPigeonAmmoChoice;
extern s8 clayPigeonAmmo;
extern s8 clayPigeonCursor;

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void frontDrawObj(s32 index);
void rcpClearScreen(Gfx **dList, Mtx **mtx, s32 drawBackground);
void pauseClearScreen(void);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camStandardPersp(Gfx **dList, Mtx **mtx);
s32 objAnimDframe(ModeObject *obj, f32 speed, f32 updateRate);
void amTuneSetFade(f32 fade, u8 volume);
void mainTitlePageInit(void);
void mainRefreshMultiPlayer(void);
void mainChangeCameras(s32 count);
void mainSetAnimGroup(s32 group);
void mainSetMode(s32 mode);

void frontDeathMatchOptions(s32 updateRate);
void frontRaceOptions(s32 updateRate);
void frontClayPigeonOptions(s32 updateRate);

Gfx gModePanelDL[] = {
    gsDPSetCombineMode(G_CC_NOISE_PRIM_ENV, G_CC_NOISE_PRIM_ENV),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2),
};
s16 gModeFrontItems[] = { 67, 68, -1 };
s16 gModeObjects[] = { 31, 39, 40, 45, -1 };
s16 gModeItems[] = { 101, 124, FRONT_ITEM_MODE_MODEL, -1 };
s8 gModePanelHeights[] = { 16, 16, 16, 16, 16, 16, 16, 7, 7 };
s32 gModeState = MODE_MENU;
s8 gModeTextures[MODE_OPTION_COUNT] = { 6, 0, 1, 7, 2, 8, 4, 10 };
s8 gModeTextureFrames[MODE_OPTION_COUNT] = { 0, 0, 0, 0, 0, 0, 0, 0 };
// Unused in this overlay.
s8 D_overlay_62_0000280C[] = { 0, 1, 3, 2, 0, 1 };
s8 gModeLimbs[MODE_OPTION_COUNT] = { 2, 7, 3, 8, 4, 9, 5, 10 };
s8 gRaceLevelFrames[RACE_LEVEL_COUNT] = { 5, 4, 4, 5 };
s8 gDeathMatchTypeFrames[] = { 1, 3, 2 };
s8 gRaceTypeFrames[] = { 4, 6 };
DeathMatchLevel gDeathMatchLevels[DEATH_MATCH_LEVEL_COUNT] = {
    { 0, 110 }, { 0, 145 }, { 0, 200 }, { 0, 356 }, { 1 << 0, 221 }, { 1 << 1, 144 }, { 1 << 2, 355 }, { 1 << 3, 270 },
};
s16 gDeathMatchTypeTitles[] = { MODE_TEXT(329), MODE_TEXT(334), MODE_TEXT(332) };
s32 gDeathMatchGameTypes[] = { 0x10, 0x20, 0x30 };
RaceLevel gRaceLevels[RACE_LEVEL_COUNT] = {
    { 1 << 0, 268, FALSE },
    { 1 << 1, 258, TRUE },
    { 1 << 2, 397, TRUE },
    { 1 << 4, 202, FALSE },
};
s16 gRaceTypeTitles[] = { MODE_TEXT(341), MODE_TEXT(329) };
ClayPigeonLevel gClayPigeonLevels[CLAY_PIGEON_LEVEL_COUNT] = {
    { 1 << 0, 251, 90 * MODE_FPS },
    { 1 << 1, 364, 105 * MODE_FPS },
    { 1 << 2, 408, 60 * MODE_FPS },
};
s16 gClayPigeonAmmoCounts[] = { -1, 40, 60, 80, 100 };
// Unused in this overlay.
s16 D_overlay_62_0000289C[] = { -1, 1, 3, 5, 10 };
u8 D_overlay_62_000028A8[] = { 9, 12, 14 };
// front_text index for each option of a game type, -1 where there is none.
s16 gModeTitles[3][MODE_OPTION_COUNT] = {
    { MODE_TEXT(320), MODE_TEXT(329), MODE_TEXT(521), MODE_TEXT(336), MODE_TEXT(324), -1, MODE_TEXT(325), MODE_TEXT(378) },
    { MODE_TEXT(320), MODE_TEXT(342), MODE_TEXT(324), MODE_TEXT(344), MODE_TEXT(522), -1, 0, MODE_TEXT(378) },
    { MODE_TEXT(320), -1, MODE_TEXT(324), -1, MODE_TEXT(351), -1, MODE_TEXT(357), MODE_TEXT(378) },
};
s16 gModeHighlightAngle = 0;
s32 D_overlay_62_000028E0 = 0; // Unused in this overlay

s32 D_overlay_62_000029A0; // Unused in this overlay
s16 gModePanelWidth;
f32 gModePanelHeight;
s32 gModeOption;
s32 D_overlay_62_000029B0; // Set to -1 and otherwise unused in this overlay
s32 gModeTextY;
#ifdef VERSION_jpn
#define MAX_START_BOOST 9
#define MODE_LABEL_Y (gModeTextY - 2)
#define MODE_COUNT_FORMAT "%s:%d"
#else
#define MAX_START_BOOST 10
#define MODE_LABEL_Y gModeTextY
#define MODE_COUNT_FORMAT "%s: %2d"
#endif
s32 gModeTimer;
s32 D_overlay_62_000029BC; // Unused in this overlay
u32 gModeCentreX;
u32 gModeCentreY;
s32 gModeAccept;
s32 gModeBack;
s32 gModePrevious;
s32 gModeHeldUp;
s32 gModeHeldDown;
s32 gModeUp;
s32 gModeDown;
s32 gModeLeft;
s32 gModeRight;
s32 gModeLeaving;
char *gGameTypeNames[3];
char *gDeathMatchTypeNames[3];
char *gDeathMatchLevelNames[DEATH_MATCH_LEVEL_COUNT];
char *gObjectListNames[3];
char *gRadarNames[2];
char *gRaceLevelNames[RACE_LEVEL_COUNT];
char *gRaceTypeNames[2];
#if defined(VERSION_pal) || defined(VERSION_jpn)
char *gClayPigeonLevelNames[CLAY_PIGEON_LEVEL_COUNT];
#else
char *gClayPigeonLevelNames[2]; // The third level reads the first cursor name, which follows this array.
#endif
char *gClayPigeonCursorNames[3];

void frontInitMultiModeSelect(void) {
    loadFrontEndList(gModeItems);
    setupFrontEndList(gModeObjects);
    loadFrontEndList(gModeFrontItems);
    gGameTypeNames[0] = front_text[MODE_TEXT(360)];
    gGameTypeNames[1] = front_text[MODE_TEXT(361)];
    gGameTypeNames[2] = front_text[MODE_TEXT(362)];
    gDeathMatchTypeNames[0] = front_text[MODE_TEXT(321)];
    gDeathMatchTypeNames[1] = front_text[MODE_TEXT(322)];
    gDeathMatchTypeNames[2] = front_text[MODE_TEXT(323)];
    gDeathMatchLevelNames[0] = front_text[MODE_TEXT(363)];
    gDeathMatchLevelNames[1] = front_text[MODE_TEXT(364)];
    gDeathMatchLevelNames[2] = front_text[MODE_TEXT(365)];
    gDeathMatchLevelNames[3] = front_text[MODE_TEXT(447)];
    gDeathMatchLevelNames[4] = front_text[MODE_TEXT(366)];
    gDeathMatchLevelNames[5] = front_text[MODE_TEXT(367)];
    gDeathMatchLevelNames[6] = front_text[MODE_TEXT(446)];
    gDeathMatchLevelNames[7] = front_text[MODE_TEXT(445)];
    gObjectListNames[0] = front_text[MODE_TEXT(326)];
    gObjectListNames[1] = front_text[MODE_TEXT(327)];
    gObjectListNames[2] = front_text[MODE_TEXT(328)];
    gRadarNames[0] = front_text[MODE_TEXT(337)];
    gRadarNames[1] = front_text[MODE_TEXT(338)];
    gRaceLevelNames[0] = front_text[MODE_TEXT(339)];
    gRaceLevelNames[1] = front_text[MODE_TEXT(340)];
    gRaceLevelNames[2] = front_text[MODE_TEXT(523)];
    gRaceLevelNames[3] = front_text[MODE_TEXT(524)];
    gRaceTypeNames[0] = front_text[MODE_TEXT(341)];
    gRaceTypeNames[1] = front_text[MODE_TEXT(321)];
    gClayPigeonLevelNames[0] = front_text[160];
    gClayPigeonLevelNames[1] = front_text[MODE_TEXT(363)];
#if defined(VERSION_pal) || defined(VERSION_jpn)
    gClayPigeonLevelNames[2] = front_text[MODE_TEXT(365)];
#endif
    gClayPigeonCursorNames[0] = front_text[MODE_TEXT(337)];
    gClayPigeonCursorNames[1] = front_text[MODE_TEXT(358)];
    gClayPigeonCursorNames[2] = front_text[MODE_TEXT(359)];
    gModeOption = 0;
    D_overlay_62_000029B0 = -1;
    gModePanelWidth = 54;
    gModePanelHeight = 7.0f;
    gModeLeaving = FALSE;
    amTunePlay(16);
    gModeTimer = 0;
}

void frontMultiModeSelect(s32 updateRate) {
    s32 count;
    s32 colour;
    s32 i;
    s32 k;
    s32 j;
    s32 limb;
    ModelVertex *vertex;
    s16 *offsets;
    f32 target;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    TextureHeader *texture;
    ModelTextureState *state;
    s32 textureIndex;
    s32 unused1;
    ModelBatch *batch;
    s32 unused2;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    ModeObject *obj;

    if (gModeTimer < PAGE_EXIT_DELAY) {
        gModeTimer += updateRate;
    }
    target = gModePanelHeights[gModeState];
    for (i = 0; i < updateRate; i++) {
        gModePanelHeight += (target - gModePanelHeight) * 0.25f;
    }
    viGetCurrentSize((s32 *) &gModeCentreX, (s32 *) &gModeCentreY);
    gModeCentreX >>= 1;
    gModeCentreY >>= 1;
    rcpClearScreen(&frontgfx, &frontmtx, 0);
    texDPInit(&frontgfx);
    gDPSetFogColor(frontgfx++, 255, 255, 255, 255);
    gSPFogPosition(frontgfx++, 1018, 1023);
    gDPPipeSync(frontgfx++);
    pauseClearScreen();
    camSetNo(0);
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, 1);
    camSetView(&frontgfx, NULL);
    x1 = gModeCentreX - gModePanelWidth;
    y1 = gModeCentreY - (s32) gModePanelHeight;
    x2 = gModeCentreX + gModePanelWidth;
    y2 = gModeCentreY + (s32) gModePanelHeight;

    obj = (ModeObject *) frontendptrs[FRONT_ITEM_MODE_MODEL];
    modInst = obj->models[0];
    model = modInst->objModel;
    modInst->unkA = updateRate;
    objAnimDframe(obj, 0.01f, updateRate);

    gModeAccept = gModeBack = gModeHeldUp = gModeHeldDown = gModeUp = gModeDown = gModeLeft = gModeRight = 0;
    if (!okayed && obj->animFrame >= 1.0f) {
        for (i = 0; i < numberOfPlayers; i++) {
            gModeAccept |= frontJoyPressed[i] & (A_BUTTON | START_BUTTON);
            gModeBack |= frontJoyPressed[i] & B_BUTTON;
            gModeHeldUp += frontJoyHeld[i] & U_CBUTTONS;
            gModeHeldDown += frontJoyHeld[i] & D_CBUTTONS;
            gModeUp += frontJoyDy[i] > 0;
            gModeDown += frontJoyDy[i] < 0;
            gModeRight += frontJoyDx[i] > 0;
            gModeLeft += frontJoyDx[i] < 0;
        }
    }

    // Texture frames are held at 0 until the model's opening animation reaches each pair.
    if (obj->animFrame < 0.756f) {
        gModeTextureFrames[6] = 0;
        gModeTextureFrames[7] = 0;
        if (obj->animFrame < 0.672f) {
            gModeTextureFrames[4] = 0;
            gModeTextureFrames[5] = 0;
            if (obj->animFrame < 0.589f) {
                gModeTextureFrames[2] = 0;
                gModeTextureFrames[3] = 0;
                if (obj->animFrame < 0.507f) {
                    gModeTextureFrames[0] = 0;
                    gModeTextureFrames[1] = 0;
                }
            }
        }
    }

    for (i = 0; i < MODE_OPTION_COUNT; i++) {
        state = modInst->unk74;
        offsets = modInst->unk78[modInst->unkB];
        for (k = 0; k < model->unk2C; k++) {
            textureIndex = state->unk4 & 0xFF;
            texture = model->textures[textureIndex].texture;
            if (textureIndex == gModeTextures[i]) {
                state->unk0 = gModeTextureFrames[i] << 8;
            }
            *offsets++ = (state->unk0 >> 8) * texture->textureSize;
            if (state->unk2 >= 0) {
                *offsets++ = (state->unk2 >> 8) * texture->textureSize;
            }
            state++;
        }
    }
    batch = model->batches;
    for (j = 0; j < model->numberOfBatches; j++, batch++) {
        limb = batch->matrixIndex[0];
        if (limb == gModeLimbs[gModeOption]) {
            colour = (Sinf(gModeHighlightAngle) * 55.0f) + 200.0f;
            gModeHighlightAngle += updateRate << 10;
        } else {
            colour = 96;
        }
        if (limb != 6 && limb != 1) {
            count = batch[1].verticesOffset - batch->verticesOffset;
            vertex = &modInst->unk18[modInst->unkB][batch->verticesOffset];
            while (count--) {
                vertex->r = colour;
                vertex->g = colour;
                vertex->b = colour;
                vertex++;
            }
        }
    }
    camStandardPersp(&frontgfx, &frontmtx);
    currentobjects[39].trans.y_position = gModePanelHeight;
    currentobjects[40].trans.y_position = -gModePanelHeight;
    frontDrawObj(45);
    frontDrawObj(31);
    frontDrawObj(39);
    frontDrawObj(40);
    texDPTextureX(&frontgfx, NULL, 0, 0);
    gDPSetEnvColor(frontgfx++, 0, 0, 0, 160);
    gDPSetPrimColor(frontgfx++, 0, 0, 40, 40, 40, 0);
    gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gModePanelDL), numberOfGfxCommands(gModePanelDL));
    gDPFillRectangle(frontgfx++, x1, y1, x2, y2);
    gDPSetScissor(frontgfx++, G_SC_NON_INTERLACE, x1, y1, x2, y2);
    gModeTextY = gModeCentreY - (s32) gModePanelHeight + 3;
    fontUseFont(FONT_LARGE);
    fontColour(0, 255, 255, 255, 255);
    gDPPipeSync(frontgfx++);
    fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, front_text[gModeTitles[gameType][gModeOption]], ALIGN_TOP_CENTER);
    gModeTextY += 15;

    switch (gModeState) {
        case MODE_MENU:
            if (gModeAccept) {
                gModeState = gModeOption;
                amSndPlay(SOUND_SELECT, NULL);
                if (gModeOption != MODE_OPTION_START) {
                    gModeAccept = FALSE;
                }
            } else if (gModeBack && !gModeLeaving && gModeTimer >= PAGE_EXIT_DELAY) {
                amSndPlay(SOUND_SELECT, NULL);
                mainTitlePageInit();
                gModeLeaving = TRUE;
            } else {
                gModePrevious = gModeOption;
                if (gModeDown) {
                    if (gModeOption == 6) {
                        gModeOption = 1;
                    } else {
                        gModeOption += 2;
                    }
                }
                if (gModeUp) {
                    if (gModeOption == 1) {
                        gModeOption = 6;
                    } else {
                        gModeOption -= 2;
                    }
                }
                if (gModeLeft) {
                    gModeOption--;
                }
                if (gModeRight) {
                    gModeOption++;
                }
                if (gModeOption < 0) {
                    gModeOption = MODE_OPTION_COUNT - 1;
                }
                if (gModeOption >= MODE_OPTION_COUNT) {
                    gModeOption = 0;
                }
                while (gModeTitles[gameType][gModeOption] == -1) {
                    if (gModeUp) {
                        if (gModeOption == 1) {
                            gModeOption = 6;
                        } else {
                            gModeOption -= 2;
                        }
                    } else if (gModeDown) {
                        if (gModeOption == 6) {
                            gModeOption = 1;
                        } else {
                            gModeOption += 2;
                        }
                    } else if (gModeLeft) {
                        gModeOption--;
                    } else if (gModeRight) {
                        gModeOption++;
                    }
                }
                if (gModePrevious != gModeOption) {
                    amSndPlay(SOUND_MOVE, NULL);
                }
            }
            break;
        default:
            if (gModeState == MODE_GAME_TYPE) {
                if (gModeLeft) {
                    if (gameType == GAME_DEATH_MATCH) {
                        if (globalflags.unk6B) {
                            gameType = GAME_CLAY_PIGEON;
                            amSndPlay(SOUND_CHANGE, NULL);
                        } else if (globalflags.unk6A) {
                            gameType = GAME_RACE;
                            amSndPlay(SOUND_CHANGE, NULL);
                        }
                    } else if (gameType == GAME_RACE) {
                        gameType = GAME_DEATH_MATCH;
                        amSndPlay(SOUND_CHANGE, NULL);
                    } else if (globalflags.unk6A) {
                        gameType = GAME_RACE;
                        amSndPlay(SOUND_CHANGE, NULL);
                    } else {
                        gameType = GAME_DEATH_MATCH;
                        amSndPlay(SOUND_CHANGE, NULL);
                    }
                }
                if (gModeRight) {
                    if (gameType == GAME_DEATH_MATCH) {
                        if (globalflags.unk6A) {
                            gameType = GAME_RACE;
                            amSndPlay(SOUND_CHANGE, NULL);
                        } else if (globalflags.unk6B) {
                            gameType = GAME_CLAY_PIGEON;
                            amSndPlay(SOUND_CHANGE, NULL);
                        }
                    } else if (gameType == GAME_CLAY_PIGEON) {
                        gameType = GAME_DEATH_MATCH;
                        amSndPlay(SOUND_CHANGE, NULL);
                    } else if (globalflags.unk6B) {
                        gameType = GAME_CLAY_PIGEON;
                        amSndPlay(SOUND_CHANGE, NULL);
                    } else {
                        gameType = GAME_DEATH_MATCH;
                        amSndPlay(SOUND_CHANGE, NULL);
                    }
                }
                fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gGameTypeNames[gameType], ALIGN_TOP_CENTER);
                if (gModeBack) {
                    gModeState = MODE_MENU;
                }
            }
            break;
    }

    if (obj->animFrame >= 0.507f) {
        gModeTextureFrames[0] = gameType;
    }
    switch (gameType) {
        case GAME_DEATH_MATCH:
            frontDeathMatchOptions(updateRate);
            break;
        case GAME_RACE:
            frontRaceOptions(updateRate);
            break;
        case GAME_CLAY_PIGEON:
            frontClayPigeonOptions(updateRate);
            break;
    }
    camSetScissor(&frontgfx);
}

// Options for a death match.
void frontDeathMatchOptions(s32 updateRate) {
    s32 i;
    s32 previous;
    char text[256];

    while (gDeathMatchLevels[deathMatchLevel].unlockFlag != 0 &&
           !(gDeathMatchLevels[deathMatchLevel].unlockFlag & globalflags.unk68)) {
        deathMatchLevel++;
        if (deathMatchLevel >= DEATH_MATCH_LEVEL_COUNT) {
            deathMatchLevel = 0;
        }
    }
    multiLevelChoice = gDeathMatchLevels[deathMatchLevel].level;

    switch (gModeState) {
        case MODE_OPTION_2:
#ifdef VERSION_jpn
            if (gModeLeft) {
                amSndPlay(SOUND_CHANGE, NULL);
                if (deathMatchType > 0) {
                    deathMatchType--;
                } else {
                    deathMatchType = 2;
                }
            }
            if (gModeRight) {
                amSndPlay(SOUND_CHANGE, NULL);
                if (deathMatchType < 2) {
                    deathMatchType++;
                } else {
                    deathMatchType = 0;
                }
            }
#else
            if (gModeLeft && deathMatchType > 0) {
                amSndPlay(SOUND_CHANGE, NULL);
                deathMatchType--;
            }
            if (gModeRight && deathMatchType < 2) {
                amSndPlay(SOUND_CHANGE, NULL);
                deathMatchType++;
            }
#endif
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gDeathMatchTypeNames[deathMatchType], ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_4:
            previous = deathMatchLevel;
            if (gModeLeft) {
                do {
                    deathMatchLevel--;
                    if (deathMatchLevel < 0) {
                        deathMatchLevel = DEATH_MATCH_LEVEL_COUNT - 1;
                    }
                } while (gDeathMatchLevels[deathMatchLevel].unlockFlag != 0 &&
                         !(gDeathMatchLevels[deathMatchLevel].unlockFlag & globalflags.unk68));
            } else if (gModeRight) {
                do {
                    deathMatchLevel++;
                    if (deathMatchLevel >= DEATH_MATCH_LEVEL_COUNT) {
                        deathMatchLevel = 0;
                    }
                } while (gDeathMatchLevels[deathMatchLevel].unlockFlag != 0 &&
                         !(gDeathMatchLevels[deathMatchLevel].unlockFlag & globalflags.unk68));
            }
            if (previous != deathMatchLevel) {
                amSndPlay(SOUND_CHANGE, NULL);
            }
            multiLevelChoice = gDeathMatchLevels[deathMatchLevel].level;
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gDeathMatchLevelNames[deathMatchLevel],
                        ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_6:
#ifdef VERSION_jpn
            if (gModeLeft) {
                amSndPlay(SOUND_CHANGE, NULL);
                if (deathMatchObjectList > 0) {
                    deathMatchObjectList--;
                } else {
                    deathMatchObjectList = 2;
                }
            }
            if (gModeRight) {
                amSndPlay(SOUND_CHANGE, NULL);
                if (deathMatchObjectList < 2) {
                    deathMatchObjectList++;
                } else {
                    deathMatchObjectList = 0;
                }
            }
#else
            if (gModeLeft && deathMatchObjectList > 0) {
                amSndPlay(SOUND_CHANGE, NULL);
                deathMatchObjectList--;
            }
            if (gModeRight && deathMatchObjectList < 2) {
                amSndPlay(SOUND_CHANGE, NULL);
                deathMatchObjectList++;
            }
#endif
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gObjectListNames[deathMatchObjectList],
                        ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_1:
            switch (deathMatchType) {
                case DEATH_MATCH_TIME:
#ifdef VERSION_jpn
                    if (gModeLeft) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchTime--;
                        if (deathMatchTime < 1) {
                            deathMatchTime = 30;
                        }
                    }
                    if (gModeRight) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchTime++;
                        if (deathMatchTime > 30) {
                            deathMatchTime = 1;
                        }
                    }
                    sprintf(text, "%d%s", deathMatchTime, front_text[TEXT_MINUTES]);
#else
                    if (gModeLeft && deathMatchTime > 1) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchTime--;
                    }
                    if (gModeRight && deathMatchTime < 29) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchTime++;
                    }
                    if (deathMatchTime == 1) {
                        sprintf(text, "%2d %s", deathMatchTime, front_text[TEXT_MINUTE]);
                    } else {
                        sprintf(text, "%2d %s", deathMatchTime, front_text[TEXT_MINUTES]);
                    }
#endif
                    break;
                case DEATH_MATCH_KILLS:
                    if (gModeLeft && deathMatchKills > 1) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchKills--;
                    }
                    if (gModeRight && deathMatchKills < 20) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchKills++;
                    }
#ifdef VERSION_jpn
                    sprintf(text, "%d", deathMatchKills);
#else
                    if (deathMatchKills == 1) {
                        sprintf(text, "%2d %s", deathMatchKills, front_text[TEXT_KILL]);
                    } else {
                        sprintf(text, "%2d %s", deathMatchKills, front_text[TEXT_KILLS]);
                    }
#endif
                    break;
                case DEATH_MATCH_LIVES:
                    if (gModeLeft && deathMatchLife > 1) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchLife--;
                    }
                    if (gModeRight && deathMatchLife < 9) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        deathMatchLife++;
                    }
#ifdef VERSION_jpn
                    sprintf(text, "%d", deathMatchLife);
#else
                    if (deathMatchLife == 1) {
                        sprintf(text, "%2d %s", deathMatchLife, front_text[TEXT_LIFE]);
                    } else {
                        sprintf(text, "%2d %s", deathMatchLife, front_text[TEXT_LIVES]);
                    }
#endif
                    break;
            }
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, text, ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_3:
#ifdef VERSION_jpn
            if (gModeLeft || gModeRight) {
                amSndPlay(SOUND_CHANGE, NULL);
                if (radarMode == 0) {
                    radarMode = 1;
                } else {
                    radarMode = 0;
                }
            }
#else
            if (gModeLeft && radarMode > 0) {
                amSndPlay(SOUND_CHANGE, NULL);
                radarMode--;
            }
            if (gModeRight && radarMode < 1) {
                amSndPlay(SOUND_CHANGE, NULL);
                radarMode++;
            }
#endif
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gRadarNames[radarMode], ALIGN_TOP_CENTER);
            break;
        case MODE_START:
            if (gModeAccept) {
                okayed = TRUE;
                amTuneSetFade(0.5f, 0);
                for (i = 0; i < 4; i++) {
                    gameoverFade[i] = 0;
                }
                currentGameTime = 0;
                multiFinished = FALSE;
                mainRefreshMultiPlayer();
                mainChangeCameras(numberOfPlayers);
                mainChangeLevel(multiLevelChoice, 0, 0, 16, 1, 0);
                mainSetMode(0);
            }
            break;
    }

    multiGameType = gDeathMatchGameTypes[deathMatchType];
    multiGameTime = deathMatchTime * 60 * MODE_FPS;
    multiGameLife[0] = deathMatchLife;
    multiGameTarget = deathMatchKills;
    multiObjectList = deathMatchObjectList;
    gModeTitles[GAME_DEATH_MATCH][1] = gDeathMatchTypeTitles[deathMatchType];
    gModeTextureFrames[2] = deathMatchType + 1;
    gModeTextureFrames[4] = 1;
    gModeTextureFrames[6] = deathMatchObjectList + 1;
    gModeTextureFrames[1] = gDeathMatchTypeFrames[deathMatchType];
    gModeTextureFrames[5] = 0;
    gModeTextureFrames[3] = 1;
    if (gModeBack || gModeAccept) {
        amSndPlay(SOUND_SELECT, NULL);
        gModeState = MODE_MENU;
    }
}

// Options for a race.
void frontRaceOptions(s32 updateRate) {
    s32 i;
    s32 previous;
    char text[256];

    while (!(gRaceLevels[raceGameLevel].unlockFlag & globalflags.unk6A)) {
        raceGameLevel++;
        if (raceGameLevel >= RACE_LEVEL_COUNT) {
            raceGameLevel = 0;
        }
    }
    multiLevelChoice = gRaceLevels[raceGameLevel].level;
    raceGameSingleScreen = gRaceLevels[raceGameLevel].singleScreen;

    switch (gModeState) {
        case MODE_OPTION_2:
            previous = raceGameLevel;
            if (gModeLeft) {
                do {
                    raceGameLevel--;
                    if (raceGameLevel < 0) {
                        raceGameLevel = RACE_LEVEL_COUNT - 1;
                    }
                } while (!(gRaceLevels[raceGameLevel].unlockFlag & globalflags.unk6A));
            } else if (gModeRight) {
                do {
                    raceGameLevel++;
                    if (raceGameLevel >= RACE_LEVEL_COUNT) {
                        raceGameLevel = 0;
                    }
                } while (!(gRaceLevels[raceGameLevel].unlockFlag & globalflags.unk6A));
            }
            if (previous != raceGameLevel) {
                amSndPlay(SOUND_CHANGE, NULL);
            }
            multiLevelChoice = gRaceLevels[raceGameLevel].level;
            raceGameSingleScreen = gRaceLevels[raceGameLevel].singleScreen;
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gRaceLevelNames[raceGameLevel], ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_4:
            if (gModeLeft) {
                raceGameType--;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (gModeRight) {
                raceGameType++;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (raceGameType < 0) {
                raceGameType = 1;
            }
            if (raceGameType > 1) {
                raceGameType = 0;
            }
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gRaceTypeNames[raceGameType], ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_6:
            switch (raceGameType) {
                case 0:
                    if (gModeLeft) {
                        raceGameLaps--;
                        amSndPlay(SOUND_CHANGE, NULL);
                    }
                    if (gModeRight) {
                        raceGameLaps++;
                        amSndPlay(SOUND_CHANGE, NULL);
                    }
                    if (raceGameLaps < 1) {
                        raceGameLaps = 50;
                    }
                    if (raceGameLaps > 50) {
                        raceGameLaps = 1;
                    }
                    sprintf(text, MODE_COUNT_FORMAT, front_text[TEXT_LAPS], raceGameLaps);
                    break;
                case 1:
                    if (gModeLeft) {
                        raceGameTime--;
                        amSndPlay(SOUND_CHANGE, NULL);
                    }
                    if (gModeRight) {
                        raceGameTime++;
                        amSndPlay(SOUND_CHANGE, NULL);
                    }
                    if (raceGameTime < 1) {
                        raceGameTime = 60;
                    }
                    if (raceGameTime > 60) {
                        raceGameTime = 1;
                    }
#ifdef VERSION_jpn
                    sprintf(text, "%d%s", raceGameTime, front_text[TEXT_MINUTES]);
#else
                    if (raceGameTime == 1) {
                        sprintf(text, "%2d %s", raceGameTime, front_text[TEXT_MINUTE]);
                    } else {
                        sprintf(text, "%2d %s", raceGameTime, front_text[TEXT_MINUTES]);
                    }
#endif
                    break;
            }
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, text, ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_1:
            if (gModeLeft) {
                raceGamePickups--;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (gModeRight) {
                raceGamePickups++;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (raceGamePickups < 0) {
                raceGamePickups = 7;
            }
            if (raceGamePickups > 7) {
                raceGamePickups = 0;
            }
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, front_text[TEXT_PICKUPS + raceGamePickups],
                        ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_3:
            if (gModeLeft) {
                raceGameStartBoost--;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (gModeRight) {
                raceGameStartBoost++;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (raceGameStartBoost < 0) {
                raceGameStartBoost = MAX_START_BOOST;
            }
            if (raceGameStartBoost > MAX_START_BOOST) {
                raceGameStartBoost = 0;
            }
            sprintf(text, MODE_COUNT_FORMAT, front_text[TEXT_START_BOOST], raceGameStartBoost);
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, text, ALIGN_TOP_CENTER);
            break;
        case MODE_START:
            if (gModeAccept) {
                mainRefreshMultiPlayer();
                okayed = TRUE;
                amTuneSetFade(0.5f, 0);
                for (i = 0; i < 4; i++) {
                    gameoverFade[i] = 0;
                    multiPlayer[i].playerCharacter = 3;
                }
                currentGameTime = 0;
                multiGameType = 4;
                multiFinished = FALSE;
                if (raceGameSingleScreen) {
                    mainChangeCameras(1);
                } else {
                    mainChangeCameras(numberOfPlayers);
                }
                numberOfAI = 0;
                mainChangeLevel(multiLevelChoice, 0, 0, 16, 1, 0);
                mainSetAnimGroup(0);
                mainSetMode(0);
            }
            break;
    }

    gModeTitles[GAME_RACE][6] = gRaceTypeTitles[raceGameType];
    gModeTextureFrames[2] = gRaceLevelFrames[raceGameLevel];
    gModeTextureFrames[4] = raceGameType + 2;
    gModeTextureFrames[6] = gRaceTypeFrames[raceGameType];
    gModeTextureFrames[1] = 5;
    gModeTextureFrames[3] = 2;
    gModeTextureFrames[5] = 0;
    if (gModeBack || gModeAccept) {
        amSndPlay(SOUND_SELECT, NULL);
        gModeState = MODE_MENU;
    }
}

// Options for clay pigeon shooting.
void frontClayPigeonOptions(s32 updateRate) {
    s32 i;
    s32 previous;
    char text[256];

    while (!(gClayPigeonLevels[clayPigeonLevel].unlockFlag & globalflags.unk6B)) {
        clayPigeonLevel++;
        if (clayPigeonLevel >= CLAY_PIGEON_LEVEL_COUNT) {
            clayPigeonLevel = 0;
        }
    }
    multiLevelChoice = gClayPigeonLevels[clayPigeonLevel].level;
    multiGameTime = gClayPigeonLevels[clayPigeonLevel].time;

    switch (gModeState) {
        case MODE_OPTION_2:
            previous = clayPigeonLevel;
            if (gModeLeft) {
                do {
                    clayPigeonLevel--;
                    if (clayPigeonLevel < 0) {
                        clayPigeonLevel = CLAY_PIGEON_LEVEL_COUNT - 1;
                    }
                } while (!(gClayPigeonLevels[clayPigeonLevel].unlockFlag & globalflags.unk6B));
            } else if (gModeRight) {
                do {
                    clayPigeonLevel++;
                    if (clayPigeonLevel >= CLAY_PIGEON_LEVEL_COUNT) {
                        clayPigeonLevel = 0;
                    }
                } while (!(gClayPigeonLevels[clayPigeonLevel].unlockFlag & globalflags.unk6B));
            }
            if (previous != clayPigeonLevel) {
                amSndPlay(SOUND_CHANGE, NULL);
            }
            multiLevelChoice = gClayPigeonLevels[clayPigeonLevel].level;
            multiGameTime = gClayPigeonLevels[clayPigeonLevel].time;
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gClayPigeonLevelNames[clayPigeonLevel],
                        ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_4:
            if (gModeLeft) {
                clayPigeonAmmoChoice--;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (gModeRight) {
                clayPigeonAmmoChoice++;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (clayPigeonAmmoChoice < 0) {
                clayPigeonAmmoChoice = 4;
            }
            if (clayPigeonAmmoChoice > 4) {
                clayPigeonAmmoChoice = 0;
            }
            clayPigeonAmmo = gClayPigeonAmmoCounts[clayPigeonAmmoChoice];
            if (clayPigeonAmmoChoice == 0) {
#ifdef VERSION_jpn
                sprintf(text, "%s", front_text[TEXT_UNLIMITED]);
            } else {
                sprintf(text, "%d", clayPigeonAmmo);
#else
                sprintf(text, "%s %s", front_text[TEXT_UNLIMITED], front_text[TEXT_AMMO]);
            } else {
                sprintf(text, "%3d %s", clayPigeonAmmo, front_text[TEXT_AMMO]);
#endif
            }
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, text, ALIGN_TOP_CENTER);
            break;
        case MODE_OPTION_6:
            if (gModeLeft) {
                clayPigeonCursor--;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (gModeRight) {
                clayPigeonCursor++;
                amSndPlay(SOUND_CHANGE, NULL);
            }
            if (clayPigeonCursor < 0) {
                clayPigeonCursor = 2;
            }
            if (clayPigeonCursor > 2) {
                clayPigeonCursor = 0;
            }
            fontPrintXY(&frontgfx, gModeCentreX, MODE_LABEL_Y, gClayPigeonCursorNames[clayPigeonCursor],
                        ALIGN_TOP_CENTER);
            break;
        case MODE_START:
            if (gModeAccept) {
                okayed = TRUE;
                amTuneSetFade(0.5f, 0);
                for (i = 0; i < 4; i++) {
                    gameoverFade[i] = 0;
                }
                currentGameTime = 0;
                multiGameType = 6;
                multiFinished = FALSE;
                mainRefreshMultiPlayer();
                mainChangeCameras(1);
                mainChangeLevel(multiLevelChoice, 0, 0, 16, 1, 0);
                mainSetAnimGroup(0);
                mainSetMode(0);
            }
            break;
    }

    gModeTextureFrames[2] = 6;
    gModeTextureFrames[4] = 4;
    gModeTextureFrames[6] = 7;
    gModeTextureFrames[1] = 0;
    gModeTextureFrames[3] = 0;
    gModeTextureFrames[5] = 0;
    if (gModeBack || gModeAccept) {
        amSndPlay(SOUND_SELECT, NULL);
        gModeState = MODE_MENU;
    }
}

void frontCleanupMultiModeSelect(void) {
    freeFrontEndList(gModeItems);
    freeFrontEndList(gModeFrontItems);
}
