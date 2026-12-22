// RunLink resolves these imports on load. Keep the original header prototypes.
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define currentobjects rl_currentobjects
#define frontendptrs rl_frontendptrs
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontJoyDx rl_frontJoyDx
#define frontJoyDy rl_frontJoyDy
#define front_text rl_front_text
#define objtrans rl_objtrans
#define numberOfJoypads rl_numberOfJoypads
#define connected rl_connected
#define cooperativeGame rl_cooperativeGame
#define mainLoadAllGames rl_mainLoadAllGames
#define mainTitlePageInit rl_mainTitlePageInit
#define mainGetGameFlagGamePtr rl_mainGetGameFlagGamePtr
#define mainGetGame rl_mainGetGame
#define mainSetDefaultGame rl_mainSetDefaultGame
#define mainSaveGame rl_mainSaveGame
#define mainDeleteGame rl_mainDeleteGame
#define mainChangeLevel rl_mainChangeLevel
#define frontCharSelectSetQuitMode rl_frontCharSelectSetQuitMode
#define frontDrawObj rl_frontDrawObj
#define amTunePlay rl_amTunePlay
#define amSndPlay rl_amSndPlay
#define pauseClearScreen rl_pauseClearScreen
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define texDPInit rl_texDPInit
#define camSetNo rl_camSetNo
#define camSetView rl_camSetView
#define camSetFOV rl_camSetFOV
#define camStandardPersp rl_camStandardPersp
#define camOverrideProjScales rl_camOverrideProjScales
#define modGenAnimMatrices rl_modGenAnimMatrices
#define joyGetPressed rl_joyGetPressed
#define sprintf rl_sprintf
#define Sinf rl_Sinf
#define matrixID rl_matrixID
#define matrixPitch rl_matrixPitch
#define mathMtxXFMF rl_mathMtxXFMF
#ifdef VERSION_jpn
#define frontGetHourTime rl_frontGetHourTime
#define frontPrintFixedWidthTime rl_frontPrintFixedWidthTime
#endif

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "f3ddkr.h"
#include "font.h"
#include "joy.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "models.h"
#include "textures.h"
#include "overlays/overlay42.h"

#define SOUND_MOVE 363
#define SOUND_SELECT 364
#define SOUND_INVALID 366

#define FRONT_ITEM_FRAME 31
#define FRONT_ITEM_KEYBOARD 51
#define FRONT_ITEM_KEY 52

#define FRONT_MODEL_KEYBOARD 149
#define FRONT_MODEL_KEY 150
#define FRONT_MODEL_FRAME 151

#define TEXT_NO 35
#define TEXT_YES 43
#ifdef VERSION_pal
#define TEXT_GAME 449
#define TEXT_EMPTY 450
#define TEXT_ERASE 451
#define TEXT_COPY 452
#define TEXT_COPY_TO 453
#define TEXT_ENTER_NAME 454
#define TEXT_SELECT_GAME 455
#define TEXT_SELECT_OPTION 456
#define TEXT_TIME 457
#define TEXT_PLAY 514
#define TEXT_PLAY_COOPERATIVE 515
#else
#define TEXT_GAME 448
#define TEXT_EMPTY 449
#define TEXT_ERASE 450
#define TEXT_COPY 451
#define TEXT_COPY_TO 452
#define TEXT_ENTER_NAME 453
#define TEXT_SELECT_GAME 454
#define TEXT_SELECT_OPTION 455
#define TEXT_TIME 456
#define TEXT_PLAY 513
#define TEXT_PLAY_COOPERATIVE 514
#endif

// Text layout
#ifdef VERSION_jpn
#define NUMBERED_FORMAT "%s%d"
#define MENU_TITLE_Y 108
#define MENU_NAME_Y 123
#define ERASE_NAME_Y 108
#define ERASE_OPTION_Y 123
#define ERASE_YES_X 121
#define ERASE_NO_X 178
#define COPY_TITLE_Y 102
#define COPY_NAME_Y 117
#define COPY_TARGET_Y 132
#define HEADING_X 154
#define HEADING_Y 46
#else
#define NUMBERED_FORMAT "%s %d"
#define MENU_TITLE_Y 104
#define MENU_NAME_Y 119
#define ERASE_NAME_Y 119
#define ERASE_OPTION_Y 134
#define ERASE_YES_X 125
#define ERASE_NO_X 195
#define COPY_TITLE_Y 104
#define COPY_NAME_Y 119
#define COPY_TARGET_Y 134
#define HEADING_X 160
#define HEADING_Y 48
#endif

#define GAME_FLAG_COOPERATIVE 3

#define GAME_COUNT 6
#define KEY_COUNT 41
#define KEY_ROW 10
#define KEY_LAST 40 // The wide key below the four rows
#ifdef VERSION_jpn
#define NAME_LENGTH 8
#else
#define NAME_LENGTH 16
#endif
#define DROP_COUNT 14
#define DROP_END 0x1C000
#define EXIT_DELAY 30 // Updates before B may leave the screen

#define TILT_KEYS 0x1800
#define TILT_MENU 0x8000
#define TILT_MENU_READY 0x7A00

// Values of KeyboardKey.character with their own action
#define KEY_BACKSPACE 1
#define KEY_ENTER 2

// Icons that replace the model of a key
#define KEY_ICON_PLAY 0x29
#define KEY_ICON_COPY 0x2A
#define KEY_ICON_ERASE 0x2B
#define KEY_ICON_GAME 0x2C
#define KEY_ICON_COOPERATIVE 0x32

typedef enum KeyboardState {
    KEYBOARD_SELECT_GAME,
    KEYBOARD_ENTER_NAME,
    KEYBOARD_OPEN,
    KEYBOARD_GAME_CHOSEN,
    KEYBOARD_GAME_MENU,
    KEYBOARD_COPY,
    KEYBOARD_COPY_DONE,
    KEYBOARD_GAME_MENU_DONE,
    KEYBOARD_ERASE,
    KEYBOARD_LEAVING
} KeyboardState;

typedef enum GameMenuOption {
    GAME_MENU_PLAY,
    GAME_MENU_COPY,
    GAME_MENU_ERASE,
    GAME_MENU_COOPERATIVE
} GameMenuOption;

/* Size: 0x20 bytes. A front end item placed on screen, see menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Size: 8 bytes */
typedef struct KeyboardKey {
    /* 0x00 */ s8 model;
    /* 0x01 */ s8 joint; // Matrix of the keyboard model that places the key
    /* 0x02 */ u8 character;
    /* 0x04 */ f32 depth;
} KeyboardKey;

/* Size: 2 bytes */
typedef struct KeyboardIcon {
    /* 0x00 */ s8 model;
    /* 0x01 */ s8 enabled;
} KeyboardIcon;

#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define GAME_NAME(game) ((char *) (game)->pad51C)

extern FrontEndObject currentobjects[54];
extern s32 frontendptrs[180];
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern s8 frontJoyDx[4];
extern s8 frontJoyDy[4];
extern char **front_text;
extern s32 objtrans;
extern s32 numberOfJoypads;
extern u8 connected[];
extern u8 cooperativeGame;

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void frontDrawObj(s32 index);
void mainLoadAllGames(Game *games);
void mainTitlePageInit(void);
s32 mainGetGameFlagGamePtr(Game *game, s32 flag);
void mainSetDefaultGame(Game *game);
void mainSaveGame(s32 saveFileNum);
void mainDeleteGame(s32 saveFileNum);
void pauseClearScreen(void);
void camStandardPersp(Gfx **dList, Mtx **mtx);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void matrixPitch(s16 angle, Matrix mtx);
#ifdef VERSION_jpn
void frontGetHourTime(s32 time, char *hourText, char *minuteText, char *secondText, char *hundredthText);
void frontPrintFixedWidthTime(s32 x, s32 y, char *minutes, char *seconds, char *fraction, char separator);
#endif

void frontKeyboardSelectGameStub(s32 updateRate);

s16 gKeyboardModels[] = { FRONT_MODEL_KEYBOARD, FRONT_MODEL_KEY, FRONT_MODEL_FRAME, -1 };
s16 gKeyboardItems[] = { FRONT_ITEM_KEYBOARD, FRONT_ITEM_KEY, FRONT_ITEM_FRAME, -1 };
s32 gKeyboardLoaded = FALSE;
s32 gKeyboardPlayer = 0;
s32 gKeyboardKey = 0;
KeyboardKey gKeyboardKeys[KEY_COUNT] = {
    { 26, 12, '1', 0.0f }, { 27, 11, '2', 0.0f }, { 28, 10, '3', 0.0f }, { 29, 9, '4', 0.0f },
    { 30, 8, '5', 0.0f },  { 31, 7, '6', 0.0f },  { 32, 6, '7', 0.0f },  { 33, 5, '8', 0.0f },
    { 34, 4, '9', 0.0f },  { 35, 3, '0', 0.0f },  { 0, 22, 'A', 0.0f },  { 1, 21, 'B', 0.0f },
    { 2, 20, 'C', 0.0f },  { 3, 19, 'D', 0.0f },  { 4, 18, 'E', 0.0f },  { 5, 17, 'F', 0.0f },
    { 6, 16, 'G', 0.0f },  { 7, 15, 'H', 0.0f },  { 8, 14, 'I', 0.0f },  { 9, 13, 'J', 0.0f },
    { 10, 32, 'K', 0.0f }, { 11, 31, 'L', 0.0f }, { 12, 30, 'M', 0.0f }, { 13, 29, 'N', 0.0f },
    { 14, 28, 'O', 0.0f }, { 15, 27, 'P', 0.0f }, { 16, 26, 'Q', 0.0f }, { 17, 25, 'R', 0.0f },
    { 18, 24, 'S', 0.0f }, { 19, 23, 'T', 0.0f }, { 20, 42, 'U', 0.0f }, { 21, 41, 'V', 0.0f },
    { 22, 40, 'W', 0.0f }, { 23, 39, 'X', 0.0f }, { 24, 38, 'Y', 0.0f }, { 25, 37, 'Z', 0.0f },
    { 38, 36, '-', 0.0f }, { 39, 35, ' ', 0.0f }, { 40, 34, '.', 0.0f }, { 37, 33, KEY_BACKSPACE, 0.0f },
    { 36, 43, KEY_ENTER, 0.0f },
};
// Unused in this overlay. Same values as the fog range set for the keys.
s32 D_overlay_42_00002E04[2] = { 800, 1000 };
s16 gKeyboardPulse = 0;
s8 gKeyboardPulseSpeed = 8;
// Unused in this overlay.
s32 D_overlay_42_00002E14[3] = { 0, 0, 0 };
s32 D_overlay_42_00002E20[4] = { 2, 4, 1, 8 };
s32 D_overlay_42_00002E30[4] = { 1, 4, 2, 8 };
s32 D_overlay_42_00002E40[4] = { 0x100, 0x400, 0x200, 0x800 };

s32 gKeyboardTimer;
s16 gKeyboardTiltList[16];
s16 *gKeyboardTiltCmd;
char gKeyboardName[24];
char *gKeyboardCursor;
s16 gKeyboardTilt;
s8 gKeyboardGame;
s8 gKeyboardOption;
s8 gKeyboardCopyFrom;
s32 gKeyboardDrops[DROP_COUNT];
s8 gKeyboardState;
s8 gKeyboardCopying;
s8 gKeyboardEraseConfirm;
s8 gKeyboardPrompt;
f32 gKeyboardSlide;
Game gKeyboardGames[GAME_COUNT];
s16 gKeyboardOpacity;
KeyboardIcon gKeyboardIcons[GAME_COUNT];

void frontKeyboardInit(void) {
    s32 i;

    if (!gKeyboardLoaded) {
        gKeyboardLoaded = TRUE;
        loadFrontEndList(gKeyboardModels);
        setupFrontEndList(gKeyboardItems);
        currentobjects[FRONT_ITEM_FRAME].trans.flags = FRONT_MODEL_FRAME;
        currentobjects[FRONT_ITEM_KEYBOARD].trans.rotation.y_rotation = -0x8000;
        gKeyboardTilt = 0x7FF0;
        currentobjects[FRONT_ITEM_KEY].trans.rotation.y_rotation = -0x8000;
        for (i = 0; i < KEY_COUNT; i++) {
            gKeyboardKeys[i].depth = 0.0f;
        }
        gKeyboardCursor = gKeyboardName;
        *gKeyboardCursor = '\0';
        gKeyboardState = KEYBOARD_SELECT_GAME;
        gKeyboardSlide = -20.0f;
        gKeyboardGame = 0;
        gKeyboardOption = 0;
        gKeyboardCopyFrom = 0;
        gKeyboardOpacity = 0;
        mainLoadAllGames(gKeyboardGames);
        for (i = 0; i < GAME_COUNT; i++) {
            gKeyboardIcons[i].model = -1;
            gKeyboardIcons[i].enabled = FALSE;
        }
        amTunePlay(2);
        gKeyboardTimer = 0;
    }
}

void frontKeyboardCleanup(void) {
    freeFrontEndList(gKeyboardModels);
    gKeyboardLoaded = FALSE;
}

void frontKeyboard(s32 updateRate) {
    s32 left;
    s32 right;
    s32 up;
    s32 down;
    s32 i;
    s32 j;
    s32 length;
    s32 freeGames;
    s32 row;
    s32 hours;
    s32 minutes;
    s32 drop;
    Object *obj;
    ModelInstance_JFG *modInst;
    f32 *joint;
    s32 size;
    MatrixStorage mtx;
    f32 x;
    f32 y;
    f32 z;
    f32 seconds;
    f32 depth;
    f32 scale;
    u8 *src;
    s32 moved;
    char text[44];
    u8 *dst;
    u8 *dst2;
    FrontEndObject *item;
    KeyboardKey *key;
    KeyboardIcon *icon;
    Game *game;
#ifdef VERSION_jpn
    char hourText[4];
    char minuteText[4];
    char secondText[4];
    char hundredthText[4];
    char label[24];
#endif

    moved = FALSE;
    if (!gKeyboardLoaded) {
        return;
    }
    if (gKeyboardTimer < EXIT_DELAY) {
        gKeyboardTimer += updateRate;
    }
    pauseClearScreen();
    fontUseFont(FONT_LARGE);
    fontColour(0, 0, 255, 255, gKeyboardOpacity);
    texDPInit(&frontgfx);
    gDkrDisableBillboard(frontgfx++);
    gSPClearGeometryMode(frontgfx++, G_ZBUFFER | G_CULL_FRONT);
    gDPSetFogColor(frontgfx++, 255, 255, 255, 255);
    gSPFogPosition(frontgfx++, 1018, 1023);
    gDPPipeSync(frontgfx++);
    camSetNo(0);
    camSetView(&frontgfx, NULL);
    camSetFOV(52.0f, 1);
    gKeyboardTiltCmd = gKeyboardTiltList;
    *gKeyboardTiltCmd = 0x2006;
    gKeyboardTiltCmd++;
    *gKeyboardTiltCmd = gKeyboardTilt;
    gKeyboardTiltCmd++;
    *gKeyboardTiltCmd = 0x1000;
    gKeyboardTiltCmd++;

    left = right = up = down = FALSE;
    if (frontJoyDx[gKeyboardPlayer] < -32) {
        left = TRUE;
    } else if (frontJoyDx[gKeyboardPlayer] > 32) {
        right = TRUE;
    }
    if (frontJoyDy[gKeyboardPlayer] < -32) {
        down = TRUE;
    } else if (frontJoyDy[gKeyboardPlayer] > 32) {
        up = TRUE;
    }

    camStandardPersp(&frontgfx, &frontmtx);
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, 1);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_FRAME);
    obj = (Object *) frontendptrs[FRONT_MODEL_KEYBOARD];
    modInst = OBJ_MODELS(obj)[0];
    modInst->unkA = updateRate;
    modGenAnimMatrices(modInst, modInst->objModel, obj, 1.0f, 0.0f);
    modInst->unkA = 0;
    frontDrawObj(FRONT_ITEM_KEYBOARD);

    gKeyboardPulse += gKeyboardPulseSpeed * updateRate;
    if (gKeyboardPulse > 255) {
        gKeyboardPulse = 510 - gKeyboardPulse;
        gKeyboardPulseSpeed = -gKeyboardPulseSpeed;
    } else if (gKeyboardPulse < 0) {
        gKeyboardPulse = -gKeyboardPulse;
        gKeyboardPulseSpeed = -gKeyboardPulseSpeed;
    }
    freeGames = 0;
    for (i = 0; i < GAME_COUNT; i++) {
        if (gKeyboardGames[i].saveFileNum == -1) {
            freeGames++;
        }
    }

    switch (gKeyboardState) {
        case KEYBOARD_SELECT_GAME:
            for (i = 0; i < updateRate; i++) {
                gKeyboardTilt += (TILT_MENU - gKeyboardTilt) >> 4;
            }
            if (gKeyboardTilt > TILT_MENU_READY) {
                gKeyboardOpacity += updateRate * 4;
                if (gKeyboardOpacity > 255) {
                    gKeyboardOpacity = 255;
                }
                icon = gKeyboardIcons;
                for (i = 0; i < GAME_COUNT; i++) {
                    icon->model = i + KEY_ICON_GAME;
                    icon->enabled = TRUE;
                    icon++;
                }
                if (right) {
                    gKeyboardOption++;
                    if (gKeyboardOption >= GAME_COUNT) {
                        gKeyboardOption = 0;
                    }
                    moved = TRUE;
                }
                if (left) {
                    gKeyboardOption--;
                    if (gKeyboardOption < 0) {
                        gKeyboardOption = GAME_COUNT - 1;
                    }
                    moved = TRUE;
                }
                if (joyGetPressed(gKeyboardPlayer) & A_BUTTON) {
                    gKeyboardState = KEYBOARD_GAME_CHOSEN;
                    amSndPlay(SOUND_SELECT, NULL);
                    drop = 0;
                    for (i = 0; i < DROP_COUNT; i++) {
                        gKeyboardDrops[i] = drop;
                        drop -= 0x1000;
                    }
                }
                for (i = 0; i < updateRate; i++) {
                    gKeyboardSlide += (22.0f - gKeyboardSlide) * 0.25f;
                }
                gDPPipeSync(frontgfx++);
                gKeyboardGame = gKeyboardOption;
#ifdef VERSION_jpn
                if (gKeyboardGames[gKeyboardGame].saveFileNum == -1) {
                    sprintf(text, NUMBERED_FORMAT, front_text[TEXT_GAME], gKeyboardGame + 1);
                    fontPrintXY(&frontgfx, 160, 108, text, 4);
                    fontPrintXY(&frontgfx, 160, 123, front_text[TEXT_EMPTY], 4);
                } else {
                    sprintf(text, NUMBERED_FORMAT, front_text[TEXT_GAME], gKeyboardGame + 1);
                    fontPrintXY(&frontgfx, 160, 102, text, 4);
                    sprintf(text, NUMBERED_FORMAT, front_text[TEXT_GAME], gKeyboardGame + 1);
                    fontPrintXY(&frontgfx, 160, 117, GAME_NAME(&gKeyboardGames[gKeyboardGame]), 4);
                    // Left from the other versions. frontGetHourTime supplies the printed text.
                    seconds = gKeyboardGames[gKeyboardGame].unk518 / 60.0f;
                    hours = (s32) seconds / 3600;
                    seconds -= hours * 3600.0f;
                    minutes = (s32) seconds / 60;
                    if (hours >= 1000) {
                        hours = 999;
                        minutes = 59;
                    }
                    frontGetHourTime(gKeyboardGames[gKeyboardGame].unk518, hourText, minuteText, secondText,
                                     hundredthText);
                    fontPrintXY(&frontgfx, 125, 132, front_text[TEXT_TIME], 4);
                    if (hourText[1]) {
                        frontPrintFixedWidthTime(170, 132, hourText, minuteText, secondText, ':');
                    } else {
                        frontPrintFixedWidthTime(180, 132, hourText, minuteText, secondText, ':');
                    }
                }
#else
                sprintf(text, NUMBERED_FORMAT, front_text[TEXT_GAME], gKeyboardGame + 1);
                fontPrintXY(&frontgfx, 160, 104, text, 4);
                if (gKeyboardGames[gKeyboardGame].saveFileNum == -1) {
                    fontPrintXY(&frontgfx, 160, 119, front_text[TEXT_EMPTY], 4);
                } else {
                    fontPrintXY(&frontgfx, 160, 119, GAME_NAME(&gKeyboardGames[gKeyboardGame]), 4);
#ifdef VERSION_pal
                    seconds = gKeyboardGames[gKeyboardGame].unk518 / 50.0f;
#else
                    seconds = gKeyboardGames[gKeyboardGame].unk518 / 60.0f;
#endif
                    hours = (s32) seconds / 3600;
                    seconds -= hours * 3600.0f;
                    minutes = (s32) seconds / 60;
                    if (hours >= 1000) {
                        hours = 999;
                        minutes = 59;
                    }
                    sprintf(text, "%s %02d:%02d", front_text[TEXT_TIME], hours, minutes);
                    fontPrintXY(&frontgfx, 160, 134, text, 4);
                }
#endif
                if ((joyGetPressed(gKeyboardPlayer) & B_BUTTON) && gKeyboardTimer >= EXIT_DELAY) {
                    amSndPlay(SOUND_SELECT, NULL);
                    mainTitlePageInit();
                    gKeyboardState = KEYBOARD_LEAVING;
                }
            }
            frontKeyboardSelectGameStub(updateRate);
            break;
        case KEYBOARD_GAME_CHOSEN:
            for (i = 0; i < updateRate; i++) {
                gKeyboardSlide += (-20.0f - gKeyboardSlide) * 0.25f;
            }
            if (gKeyboardSlide < -19.95f) {
                if (gKeyboardGames[gKeyboardGame].saveFileNum == -1) {
                    gKeyboardState = KEYBOARD_OPEN;
                    gKeyboardCopying = FALSE;
                } else {
                    gKeyboardState = KEYBOARD_GAME_MENU;
                    gKeyboardOption = GAME_MENU_PLAY;
                }
            }
            break;
        case KEYBOARD_GAME_MENU:
            for (i = 0; i < updateRate; i++) {
                gKeyboardTilt += (TILT_MENU - gKeyboardTilt) >> 4;
            }
            if (gKeyboardTilt > TILT_MENU_READY) {
                for (i = 0; i < updateRate; i++) {
                    gKeyboardSlide += (22.0f - gKeyboardSlide) * 0.25f;
                }
                gKeyboardOpacity += updateRate * 4;
                if (gKeyboardOpacity > 255) {
                    gKeyboardOpacity = 255;
                }
                gKeyboardIcons[0].model = KEY_ICON_PLAY;
                gKeyboardIcons[1].model = KEY_ICON_COPY;
                gKeyboardIcons[2].model = KEY_ICON_ERASE;
                gKeyboardIcons[3].model = -1;
                gKeyboardIcons[4].model = -1;
                gKeyboardIcons[5].model = -1;
                gKeyboardIcons[0].enabled = TRUE;
                gKeyboardIcons[2].enabled = TRUE;
                if (mainGetGameFlagGamePtr(&gKeyboardGames[gKeyboardGame], GAME_FLAG_COOPERATIVE) && numberOfJoypads >= 2) {
                    gKeyboardIcons[3].model = KEY_ICON_COOPERATIVE;
                    gKeyboardIcons[3].enabled = TRUE;
                }
                if (freeGames == 0) {
                    gKeyboardIcons[1].enabled = FALSE;
                } else {
                    gKeyboardIcons[1].enabled = TRUE;
                }
                if (mainGetGameFlagGamePtr(&gKeyboardGames[gKeyboardGame], GAME_FLAG_COOPERATIVE) && connected[1]) {
                    if (right) {
                        switch (gKeyboardOption) {
                            case GAME_MENU_PLAY:
                                gKeyboardOption = GAME_MENU_COOPERATIVE;
                                break;
                            case GAME_MENU_COOPERATIVE:
                                gKeyboardOption = GAME_MENU_COPY;
                                break;
                            default:
                                gKeyboardOption++;
                                if (gKeyboardOption >= 3) {
                                    gKeyboardOption = GAME_MENU_PLAY;
                                }
                                break;
                        }
                        if (gKeyboardOption == GAME_MENU_COPY && freeGames == 0) {
                            gKeyboardOption = GAME_MENU_ERASE;
                        }
                        moved = TRUE;
                    }
                    if (left) {
                        switch (gKeyboardOption) {
                            case GAME_MENU_COOPERATIVE:
                                gKeyboardOption = GAME_MENU_PLAY;
                                break;
                            case GAME_MENU_COPY:
                                gKeyboardOption = GAME_MENU_COOPERATIVE;
                                break;
                            case GAME_MENU_ERASE:
                                if (freeGames == 0) {
                                    gKeyboardOption = GAME_MENU_COOPERATIVE;
                                } else {
                                    gKeyboardOption = GAME_MENU_COPY;
                                }
                                break;
                            case GAME_MENU_PLAY:
                                gKeyboardOption = GAME_MENU_ERASE;
                                break;
                        }
                        moved = TRUE;
                    }
                } else {
                    if (gKeyboardOption == GAME_MENU_COOPERATIVE) {
                        gKeyboardOption = GAME_MENU_PLAY;
                    }
                    if (right) {
                        gKeyboardOption++;
                        if (gKeyboardOption >= 3) {
                            gKeyboardOption = GAME_MENU_PLAY;
                        }
                        if (gKeyboardOption == GAME_MENU_COPY && freeGames == 0) {
                            gKeyboardOption = GAME_MENU_ERASE;
                        }
                        moved = TRUE;
                    }
                    if (left) {
                        gKeyboardOption--;
                        if (gKeyboardOption < 0) {
                            gKeyboardOption = GAME_MENU_ERASE;
                        }
                        if (gKeyboardOption == GAME_MENU_COPY && freeGames == 0) {
                            gKeyboardOption = GAME_MENU_PLAY;
                        }
                        moved = TRUE;
                    }
                }
                switch (gKeyboardOption) {
                    case GAME_MENU_PLAY:
                        sprintf(text, NUMBERED_FORMAT, front_text[TEXT_PLAY], gKeyboardGame + 1);
                        break;
                    case GAME_MENU_COPY:
                        sprintf(text, NUMBERED_FORMAT, front_text[TEXT_COPY], gKeyboardGame + 1);
                        break;
                    case GAME_MENU_ERASE:
                        sprintf(text, NUMBERED_FORMAT, front_text[TEXT_ERASE], gKeyboardGame + 1);
                        break;
                    case GAME_MENU_COOPERATIVE:
                        sprintf(text, NUMBERED_FORMAT, front_text[TEXT_PLAY_COOPERATIVE], gKeyboardGame + 1);
                        break;
                }
                fontPrintXY(&frontgfx, 160, MENU_TITLE_Y, text, 4);
                fontPrintXY(&frontgfx, 160, MENU_NAME_Y, GAME_NAME(&gKeyboardGames[gKeyboardGame]), 4);
                if (joyGetPressed(gKeyboardPlayer) & A_BUTTON) {
                    amSndPlay(SOUND_SELECT, NULL);
                    switch (gKeyboardOption) {
                        case GAME_MENU_PLAY:
                        case GAME_MENU_COOPERATIVE:
                            amSndPlay(SOUND_SELECT, NULL);
                            dst = (u8 *) mainGetGame();
                            src = (u8 *) &gKeyboardGames[gKeyboardGame];
                            for (size = sizeof(Game); size != 0; size--) {
                                *dst++ = *src++;
                            }
                            if (gKeyboardOption == GAME_MENU_PLAY) {
                                cooperativeGame = FALSE;
                            } else {
                                cooperativeGame = TRUE;
                            }
                            mainChangeLevel(127, 0, 0, 5, 1, 0);
                            frontCharSelectSetQuitMode(1);
                            gKeyboardState = KEYBOARD_LEAVING;
                            break;
                        case GAME_MENU_COPY:
                            gKeyboardCopyFrom = gKeyboardGame;
                            gKeyboardOption = 0;
                            while (gKeyboardGames[gKeyboardOption].saveFileNum != -1) {
                                gKeyboardOption++;
                                if (gKeyboardOption >= GAME_COUNT) {
                                    gKeyboardOption = 0;
                                }
                            }
                            gKeyboardState = KEYBOARD_COPY;
                            break;
                        case GAME_MENU_ERASE:
                            gKeyboardEraseConfirm = FALSE;
                            gKeyboardState = KEYBOARD_ERASE;
                            break;
                    }
                }
                if (joyGetPressed(gKeyboardPlayer) & B_BUTTON) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gKeyboardState = KEYBOARD_GAME_MENU_DONE;
                }
                if (gKeyboardTilt > TILT_MENU_READY) {
                    for (i = 0; i < updateRate; i++) {
                        gKeyboardSlide += (22.0f - gKeyboardSlide) * 0.25f;
                    }
                }
            }
            break;
        case KEYBOARD_ERASE:
            gKeyboardOpacity += updateRate * 4;
            if (gKeyboardOpacity > 255) {
                gKeyboardOpacity = 255;
            }
#ifndef VERSION_jpn
            sprintf(text, NUMBERED_FORMAT, front_text[TEXT_ERASE], gKeyboardGame + 1);
            fontPrintXY(&frontgfx, 160, 104, text, 4);
#endif
            fontPrintXY(&frontgfx, 160, ERASE_NAME_Y, GAME_NAME(&gKeyboardGames[gKeyboardGame]), 4);
            if (gKeyboardEraseConfirm) {
                fontColour(0, 0, 255, 255, (gKeyboardPulse * gKeyboardOpacity) >> 8);
            } else {
                fontColour(0, 0, 255, 255, gKeyboardOpacity);
            }
            fontPrintXY(&frontgfx, ERASE_YES_X, ERASE_OPTION_Y, front_text[TEXT_YES], 4);
            if (!gKeyboardEraseConfirm) {
                fontColour(0, 0, 255, 255, (gKeyboardPulse * gKeyboardOpacity) >> 8);
            } else {
                fontColour(0, 0, 255, 255, gKeyboardOpacity);
            }
            fontPrintXY(&frontgfx, ERASE_NO_X, ERASE_OPTION_Y, front_text[TEXT_NO], 4);
            if (left || right) {
                gKeyboardEraseConfirm ^= 1;
            }
            if (joyGetPressed(gKeyboardPlayer) & A_BUTTON) {
                amSndPlay(SOUND_SELECT, NULL);
                if (gKeyboardEraseConfirm) {
                    mainDeleteGame(gKeyboardGame);
                    gKeyboardGames[gKeyboardGame].saveFileNum = -1;
                }
                gKeyboardState = KEYBOARD_GAME_MENU_DONE;
            }
            if (joyGetPressed(gKeyboardPlayer) & B_BUTTON) {
                amSndPlay(SOUND_SELECT, NULL);
                gKeyboardState = KEYBOARD_GAME_MENU_DONE;
            }
            break;
        case KEYBOARD_GAME_MENU_DONE:
            for (i = 0; i < updateRate; i++) {
                gKeyboardSlide += (-20.0f - gKeyboardSlide) * 0.25f;
            }
            if (gKeyboardSlide < -19.95f) {
                gKeyboardOption = gKeyboardGame;
                gKeyboardState = KEYBOARD_SELECT_GAME;
            }
            break;
        case KEYBOARD_COPY:
            gKeyboardOpacity += updateRate * 4;
            if (gKeyboardOpacity > 255) {
                gKeyboardOpacity = 255;
            }
            if (gKeyboardIcons[0].model != KEY_ICON_GAME) {
                for (i = 0; i < updateRate; i++) {
                    gKeyboardSlide += (-20.0f - gKeyboardSlide) * 0.25f;
                }
                if (gKeyboardSlide < -19.95f) {
                    for (i = 0, icon = gKeyboardIcons; i < GAME_COUNT; i++, icon++) {
                        icon->model = i + KEY_ICON_GAME;
                        if (gKeyboardGames[i].saveFileNum == -1) {
                            icon->enabled = TRUE;
                        } else {
                            icon->enabled = FALSE;
                        }
                    }
                }
            } else {
                for (i = 0; i < updateRate; i++) {
                    gKeyboardSlide += (22.0f - gKeyboardSlide) * 0.25f;
                }
                sprintf(text, NUMBERED_FORMAT, front_text[TEXT_COPY], gKeyboardCopyFrom + 1);
                fontPrintXY(&frontgfx, 160, COPY_TITLE_Y, text, 4);
                fontPrintXY(&frontgfx, 160, COPY_NAME_Y, GAME_NAME(&gKeyboardGames[gKeyboardGame]), 4);
                sprintf(text, NUMBERED_FORMAT, front_text[TEXT_COPY_TO], gKeyboardOption + 1);
                fontPrintXY(&frontgfx, 160, COPY_TARGET_Y, text, 4);
                if (right) {
                    gKeyboardOption++;
                    if (gKeyboardOption >= GAME_COUNT) {
                        gKeyboardOption = 0;
                    }
                    while (gKeyboardGames[gKeyboardOption].saveFileNum != -1) {
                        gKeyboardOption++;
                        if (gKeyboardOption >= GAME_COUNT) {
                            gKeyboardOption = 0;
                        }
                    }
                    moved = TRUE;
                }
                if (left) {
                    gKeyboardOption--;
                    if (gKeyboardOption < 0) {
                        gKeyboardOption = GAME_COUNT - 1;
                    }
                    while (gKeyboardGames[gKeyboardOption].saveFileNum != -1) {
                        gKeyboardOption--;
                        if (gKeyboardOption < 0) {
                            gKeyboardOption = GAME_COUNT - 1;
                        }
                    }
                    moved = TRUE;
                }
                if (joyGetPressed(gKeyboardPlayer) & A_BUTTON) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gKeyboardState = KEYBOARD_OPEN;
                    gKeyboardCopying = TRUE;
                } else if (joyGetPressed(gKeyboardPlayer) & B_BUTTON) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gKeyboardState = KEYBOARD_COPY_DONE;
                }
            }
            break;
        case KEYBOARD_COPY_DONE:
            for (i = 0; i < updateRate; i++) {
                gKeyboardSlide += (-20.0f - gKeyboardSlide) * 0.25f;
            }
            if (gKeyboardSlide < -19.95f) {
                if (freeGames > 0) {
                    gKeyboardState = KEYBOARD_GAME_MENU;
                } else {
                    gKeyboardState = KEYBOARD_SELECT_GAME;
                }
                gKeyboardOption = 0;
            }
            break;
        case KEYBOARD_OPEN:
            gKeyboardOpacity = 0;
            gKeyboardPrompt = TRUE;
            icon = gKeyboardIcons;
            for (i = 0; i < GAME_COUNT; i++) {
                icon->model = -1;
                icon++;
            }
            for (i = 0; i < updateRate; i++) {
                gKeyboardTilt += (TILT_KEYS - gKeyboardTilt) >> 4;
            }
            for (i = 0; i < DROP_COUNT; i++) {
                gKeyboardDrops[i] += updateRate << 11;
                if (gKeyboardDrops[i] > DROP_END) {
                    gKeyboardDrops[i] = DROP_END;
                }
            }
            if (gKeyboardDrops[DROP_COUNT - 1] == DROP_END) {
                gKeyboardCursor = gKeyboardName;
                *gKeyboardCursor = '\0';
                gKeyboardState = KEYBOARD_ENTER_NAME;
            }
            break;
        case KEYBOARD_ENTER_NAME:
            if (left) {
                gKeyboardKey--;
                if (gKeyboardKey < 0) {
                    gKeyboardKey += KEY_COUNT;
                }
                moved = TRUE;
            }
            if (right) {
                gKeyboardKey++;
                if (gKeyboardKey >= KEY_COUNT) {
                    gKeyboardKey -= KEY_COUNT;
                }
                moved = TRUE;
            }
            if (up) {
                switch (gKeyboardKey) {
                    case 4:
                    case 5:
                        gKeyboardKey = KEY_LAST;
                        break;
                    case KEY_LAST:
                        gKeyboardKey = 35;
                        break;
                    default:
                        gKeyboardKey -= KEY_ROW;
                        if (gKeyboardKey < 0) {
                            gKeyboardKey += KEY_LAST;
                        }
                        break;
                }
                moved = TRUE;
            }
            if (down) {
                switch (gKeyboardKey) {
                    case 34:
                    case 35:
                        gKeyboardKey = KEY_LAST;
                        break;
                    case KEY_LAST:
                        gKeyboardKey = 4;
                        break;
                    default:
                        gKeyboardKey += KEY_ROW;
                        if (gKeyboardKey > KEY_LAST) {
                            gKeyboardKey -= KEY_LAST;
                        }
                        break;
                }
                moved = TRUE;
            }
            length = gKeyboardCursor - gKeyboardName;
#ifdef VERSION_jpn
            if (joyGetPressed(gKeyboardPlayer) & B_BUTTON) {
                if (length > 0) {
                    gKeyboardCursor--;
                    *gKeyboardCursor = '\0';
                    amSndPlay(SOUND_SELECT, NULL);
                } else {
                    gKeyboardOption = gKeyboardGame;
                    gKeyboardState = KEYBOARD_SELECT_GAME;
                }
            } else if (joyGetPressed(gKeyboardPlayer) & A_BUTTON) {
                gKeyboardPrompt = FALSE;
#else
            if (joyGetPressed(gKeyboardPlayer) & A_BUTTON) {
                gKeyboardPrompt = FALSE;
#endif
                key = &gKeyboardKeys[gKeyboardKey];
                key->depth = 0.0f;
                switch (key->character) {
                    case KEY_BACKSPACE:
                        if (length > 0) {
                            gKeyboardCursor--;
                            *gKeyboardCursor = '\0';
                            amSndPlay(SOUND_SELECT, NULL);
                        } else {
                            amSndPlay(SOUND_INVALID, NULL);
                        }
                        break;
                    case KEY_ENTER:
                        if (!gKeyboardCopying) {
                            game = mainGetGame();
                            mainSetDefaultGame(game);
                            sprintf(GAME_NAME(game), "%s", gKeyboardName);
                            mainSaveGame(gKeyboardGame);
                            amSndPlay(SOUND_SELECT, NULL);
                            mainChangeLevel(322, 0, 0, 0, 1, 0);
                            gKeyboardState = KEYBOARD_LEAVING;
                        } else {
                            game = mainGetGame();
                            dst = (u8 *) &gKeyboardGames[gKeyboardOption];
                            src = (u8 *) &gKeyboardGames[gKeyboardCopyFrom];
                            dst2 = (u8 *) game;
                            for (size = sizeof(Game); size != 0; size--) {
                                *dst++ = *src;
                                *dst2++ = *src++;
                            }
                            sprintf(GAME_NAME(&gKeyboardGames[gKeyboardOption]), "%s", gKeyboardName);
                            sprintf(GAME_NAME(game), "%s", gKeyboardName);
                            gKeyboardGames[gKeyboardOption].saveFileNum = gKeyboardOption;
                            game->saveFileNum = gKeyboardOption;
                            mainSaveGame(gKeyboardOption);
                            gKeyboardOption = gKeyboardCopyFrom;
                            gKeyboardState = KEYBOARD_SELECT_GAME;
                        }
                        break;
                    default:
                        if (length < NAME_LENGTH) {
                            *gKeyboardCursor = key->character;
                            gKeyboardCursor++;
                            *gKeyboardCursor = '\0';
                            amSndPlay(SOUND_SELECT, NULL);
                        } else {
                            amSndPlay(SOUND_INVALID, NULL);
                        }
                        break;
                }
            }
            for (i = 0; i < updateRate; i++) {
                gKeyboardTilt += (TILT_KEYS - gKeyboardTilt) >> 4;
            }
#ifndef VERSION_jpn
            if ((joyGetPressed(gKeyboardPlayer) & B_BUTTON) && gKeyboardState == KEYBOARD_ENTER_NAME) {
                gKeyboardOption = gKeyboardGame;
                gKeyboardState = KEYBOARD_SELECT_GAME;
            }
#endif
            break;
    }

    if (gKeyboardTilt < TILT_MENU_READY) {
        item = &currentobjects[FRONT_ITEM_KEY];
        item->trans.rotation.x_rotation = gKeyboardTilt;
        obj = (Object *) frontendptrs[FRONT_MODEL_KEY];
        gDPSetFogColor(frontgfx++, 0, 40, 40, 164);
        gSPFogPosition(frontgfx++, 800, 1000);
        key = gKeyboardKeys;
        row = 0;
        for (i = 0; i < KEY_COUNT; i++, key++) {
            OBJ_MODEL_INDEX(obj) = key->model;
            if (i == gKeyboardKey && gKeyboardState == KEYBOARD_ENTER_NAME) {
                depth = 8.0f;
                gSPFogPosition(frontgfx++, 0, 5120);
            } else {
                depth = 0.0f;
            }
            if (gKeyboardState == KEYBOARD_OPEN) {
                if (i == 10 || i == 20 || i == 30) {
                    row++;
                }
                if (i == KEY_LAST) {
                    j = gKeyboardDrops[7];
                } else {
                    j = gKeyboardDrops[(i % KEY_ROW) + row];
                }
                if (j < 0) {
                    key->depth = 8.0f;
                } else {
                    key->depth = (Sinf(j) * 8.0f) + 8.0f;
                }
            } else {
                for (j = 0; j < updateRate; j++) {
                    key->depth += (depth - key->depth) * 0.25f;
                }
            }
            matrixID(&mtx);
            matrixPitch(-gKeyboardTilt, mtx.values);
            mathMtxXFMF(mtx.values, 0, 0, key->depth, &x, &y, &z);
            joint = modInst->unk10[modInst->unkB] + (key->joint * 16);
            item->trans.x_position = joint[12] + x;
            item->trans.y_position = joint[13] + y;
            item->trans.z_position = joint[14] + z;
            frontDrawObj(FRONT_ITEM_KEY);
            if (i == gKeyboardKey && gKeyboardState == KEYBOARD_ENTER_NAME) {
                gSPFogPosition(frontgfx++, 800, 1000);
            }
        }
    }

    matrixID(&mtx);
    matrixPitch(-gKeyboardTilt, mtx.values);
    mathMtxXFMF(mtx.values, 0, gKeyboardSlide, 0, &x, &y, &z);
    joint = modInst->unk10[modInst->unkB] + (2 * 16);
    item = &currentobjects[FRONT_ITEM_KEY];
    item->trans.x_position = joint[12] + x;
    item->trans.y_position = joint[13] + y + 9.0f;
    item->trans.z_position = joint[14] + z;
    item->trans.rotation.x_rotation = TILT_MENU - gKeyboardTilt;
    scale = item->trans.scale;
    item->trans.scale = 0.38f;
    obj = (Object *) frontendptrs[FRONT_MODEL_KEY];
    gDPSetFogColor(frontgfx++, 0, 40, 40, 164);
    icon = gKeyboardIcons;
    if (icon->model == KEY_ICON_GAME) {
        item->trans.rotation.y_rotation = 0;
    }
    for (i = 0; i < GAME_COUNT; i++, icon++) {
        if (icon->model != -1) {
            OBJ_MODEL_INDEX(obj) = icon->model;
            if (icon->enabled) {
                objtrans = 255;
            } else {
                objtrans = 64;
            }
            if (i == gKeyboardOption) {
                gSPFogPosition(frontgfx++, 0, 5120);
            } else {
                gSPFogPosition(frontgfx++, 800, 1000);
            }
            frontDrawObj(FRONT_ITEM_KEY);
        }
    }
    objtrans = 255;
    item->trans.scale = scale;
    item->trans.rotation.y_rotation = -0x8000;
    fontColour(0, 0, 255, 255, 255);
    switch (gKeyboardState) {
        case KEYBOARD_ENTER_NAME:
        case KEYBOARD_OPEN:
            if (gKeyboardPrompt) {
                fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, front_text[TEXT_ENTER_NAME], 4);
            } else {
                fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, gKeyboardName, 4);
            }
            break;
        case KEYBOARD_SELECT_GAME:
            fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, front_text[TEXT_SELECT_GAME], 4);
            break;
        case KEYBOARD_GAME_MENU:
            fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, front_text[TEXT_SELECT_OPTION], 4);
            break;
        case KEYBOARD_ERASE:
#ifdef VERSION_jpn
            label[0] = 0x80, label[1] = 0x6B;
            label[2] = 0x80, label[3] = 0x45;
            label[4] = 0x80, label[5] = 0x51;
            label[6] = 0x80, label[7] = 0x78;
            label[8] = 0x80, label[9] = 0xD2;
            label[10] = 0x81, label[11] = 0x02;
            label[12] = 0x81, label[13] = 0x03;
            label[14] = 0x00;
            fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, label, 4);
#else
            fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, front_text[TEXT_ERASE], 4);
#endif
            break;
        case KEYBOARD_COPY:
#ifdef VERSION_jpn
            label[0] = 0x80, label[1] = 0x6B;
            label[2] = 0x80, label[3] = 0x45;
            label[4] = 0x80, label[5] = 0x51;
            label[6] = 0x80, label[7] = 0x78;
            label[8] = 0x80, label[9] = 0xD2;
            label[10] = 0x80, label[11] = 0x59;
            label[12] = 0x80, label[13] = 0x91;
            label[14] = 0x80, label[15] = 0x3B;
            label[16] = 0x00;
            fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, label, 4);
#else
            fontPrintXY(&frontgfx, HEADING_X, HEADING_Y, front_text[TEXT_COPY], 4);
#endif
            break;
    }
    if (moved) {
        amSndPlay(SOUND_MOVE, NULL);
    }
    camSetFOV(52.0f, 1);
}

s16 *frontKeyboardGetTiltList(void) {
    return gKeyboardTiltList;
}

void frontKeyboardSelectGameStub(s32 updateRate) {
}
