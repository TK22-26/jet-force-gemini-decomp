// RunLink resolves these imports on load. Keep the original header prototypes.
#define modelSetModelFlags rl_modelSetModelFlags
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define objSetupObject rl_objSetupObject
#define objFreeObject rl_objFreeObject
#define objGetObjList rl_objGetObjList
#define viGetVideoMode rl_viGetVideoMode
#define menuCamGetObjPtr rl_menuCamGetObjPtr
#define multiCharArmSetStatus rl_multiCharArmSetStatus
#define frontCharBadge rl_frontCharBadge
#define mainGetGameFlag rl_mainGetGameFlag
#define mainTitlePageInit rl_mainTitlePageInit
#define mainGetGame rl_mainGetGame
#define mainSetMode rl_mainSetMode
#define mainValidateRestart rl_mainValidateRestart
#define mainChangeLevel rl_mainChangeLevel
#define mainInitMultiPlayerPoints rl_mainInitMultiPlayerPoints
#define mainSetDefaultCharacter rl_mainSetDefaultCharacter
#define animseqStopPath rl_animseqStopPath
#define joyGetPressed rl_joyGetPressed
#define joyResetMap rl_joyResetMap
#define joyCreateMap rl_joyCreateMap
#define amTunePlay rl_amTunePlay
#define amTuneSetFade rl_amTuneSetFade
#define amSndPlay rl_amSndPlay
#define setupClearScreen rl_setupClearScreen
#define levelGetRegionNo rl_levelGetRegionNo
#define trackGetTrack rl_trackGetTrack
#define camSetNo rl_camSetNo
#define camGetPtr rl_camGetPtr
#define screenLoad rl_screenLoad
#define mmFree rl_mmFree
#define currentobjects rl_currentobjects
#define frontendptrs rl_frontendptrs
#define frontJoyPressed rl_frontJoyPressed
#define frontJoyDx rl_frontJoyDx
#define charselquitmode rl_charselquitmode
#define okayed rl_okayed
#define disable rl_disable
#define numberOfCameras rl_numberOfCameras
#define numberOfPlayers rl_numberOfPlayers
#define playStatus rl_playStatus
#define playChoice rl_playChoice
#define multiCharacter rl_multiCharacter
#define multiCharacterType rl_multiCharacterType
#define globalflags rl_globalflags

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "fx.h"
#include "gameVi.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "memory.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "overlays/overlay58.h"

#define OBJECT_FLAG_HIDDEN 0x400

#define FRONT_ITEM_CHARACTER_SELECT 11

#define SELECT_QUIT_DELAY 30 // Updates before B may leave either screen.
#ifdef VERSION_pal
#define SELECT_START_DELAY 400
#else
#define SELECT_START_DELAY 480
#endif
#define SELECT_FADE_TIME 80

#define TELEPORTER_TEXTURE 49
#define SOUND_TELEPORTER 208
#define TELEPORTER_LAST_FRAME 311

#define MULTI_ARM_BEHAVIOR 92
#define MULTI_CHARACTER_RANDOM 1
#define MULTI_CHARACTER_COUNT 19

// CharSelect flags
#define CHAR_SELECT_MOVING 0x2
#define CHAR_SELECT_CHOSEN 0x4

typedef enum PlayStatus {
    PLAY_STATUS_OUT,
    PLAY_STATUS_CHOOSING,
    PLAY_STATUS_READY
} PlayStatus;

/* Size: 0x20 bytes. A front end item placed on screen, see menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Data of the menu camera object, which also tracks the selected character. */
typedef struct CharSelect {
    /* 0x00 */ s32 flags;
    /* 0x04 */ Object *characters[3];
    /* 0x10 */ u8 pad10[0x51 - 0x10];
    /* 0x51 */ s8 selected;
} CharSelect;

/* Data of one of the character objects. */
typedef struct SelectCharacter {
    /* 0x00 */ Object *focus;
} SelectCharacter;

typedef struct TeleporterData {
    /* 0x000 */ u8 pad0[0xFCA];
    /* 0xFCA */ s16 frame;
} TeleporterData;

/* Data of the arms that carry the characters on the multiplayer screen. */
typedef struct MultiCharArm {
    /* 0x00 */ u8 pad0[0x12];
    /* 0x12 */ u8 playerIndex;
} MultiCharArm;

/* Size: 0x48 bytes */
typedef struct TrackSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ Triangle *triangles;
    /* 0x08 */ u8 pad8[0xC - 0x8];
    /* 0x0C */ struct TrackBatch *batches;
    /* 0x10 */ u8 pad10[0x28 - 0x10];
    /* 0x28 */ s16 numberOfBatches;
    /* 0x2A */ u8 pad2A[0x48 - 0x2A];
} TrackSegment;

/* Size: 0x10 bytes */
typedef struct TrackBatch {
    /* 0x00 */ u8 textureIndex;
    /* 0x01 */ u8 pad1[0x8 - 0x1];
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[0x10 - 0xA];
} TrackBatch;

typedef struct Track {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ TrackSegment *segments;
    /* 0x08 */ u8 pad8[0x1A - 0x8];
    /* 0x1A */ s16 numberOfSegments;
} Track;

/* Size: 8 bytes */
typedef struct MultiCharacterChoice {
    /* 0x00 */ s8 character;
    /* 0x01 */ s8 type;
    /* 0x02 */ s8 unk2;
    /* 0x03 */ s8 unk3;
    /* 0x04 */ u32 unlockFlag; // Tested against globalflags.unk64
} MultiCharacterChoice;

/* Size: 0x18 bytes */
typedef struct SelectObjectEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10[4];
} SelectObjectEntry;

/* Size: 0x28 bytes */
typedef struct TeleporterEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA[9];
    /* 0x1C */ u8 unk1C[8];
    /* 0x24 */ s16 width;
    /* 0x26 */ s16 height;
} TeleporterEntry;

typedef struct RGBA8 {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 a;
} RGBA8;

extern FrontEndObject currentobjects[54];
extern s32 frontendptrs[180];
extern s32 frontJoyPressed[4];
extern s8 frontJoyDx[4];
extern s8 okayed;
extern u8 disable;

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void objFreeObject(Object *obj);
Object *menuCamGetObjPtr(void);
void multiCharArmSetStatus(Object *obj, s32 status, s32 choice, s32 direction, s32 arg4);
void frontCharBadge(s32 arg0, s32 arg1, s32 updateRate);
s32 mainGetGameFlag(s32 flag);
void mainTitlePageInit(void);
void mainSetMode(s32 mode);
void mainValidateRestart(s32 *level, s32 *arg1, s32 *arg2);
void mainInitMultiPlayerPoints(void);
void animseqStopPath(u8 pathId);
void amTuneSetFade(f32 fade, u8 volume);
Track *trackGetTrack(void);
void *screenLoad(s32 screenIndex);

void frontStepMultiCharacter(s32 left, s32 right, s8 *choice, s32 playerIndex);

// Indexed by playChoice. The first two are no choice and a random one.
MultiCharacterChoice gMultiCharacters[MULTI_CHARACTER_COUNT] = {
    { -1, -1, 0, 0, 0 },
    { -1, -1, 0, 6, 0 },
    { 0, 0, 0, 8, 1 << 0 },
    { 1, 0, 0, 10, 1 << 1 },
    { 2, 0, 0, 12, 1 << 2 },
    { 4, 0, 4, 0, 1 << 4 },
    { 5, 0, 4, 2, 1 << 5 },
    { 6, 0, 4, 4, 1 << 6 },
    { 0, 1, 4, 6, 1 << 8 },
    { 1, 1, 4, 8, 1 << 9 },
    { 1, 3, 4, 10, 1 << 10 },
    { 0, 3, 4, 12, 1 << 11 },
    { 0, 2, 8, 0, 1 << 12 },
    { 1, 2, 8, 2, 1 << 13 },
    { 1, 4, 8, 4, 1 << 14 },
    { 1, 5, 8, 6, 1 << 15 },
    { 1, 6, 8, 8, 1 << 16 },
    { 1, 7, 8, 10, 1 << 17 },
    { 1, 8, 8, 12, 1 << 18 },
};
// Unused in this overlay.
s16 D_overlay_58_000010E8[] = { 0, 1, 2, -1 };
s16 D_overlay_58_000010F0[] = { 3, 4, 5, -1 };
UnkScreenStruct gSelectFade = { 0, 0, 0, 0, 72, 0xFFFF };
s16 gSelectItems[] = { 30, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, -1 };
s16 gSelectObjects[] = { FRONT_ITEM_CHARACTER_SELECT, -1 };
SelectObjectEntry gSelectGlowEntry = { { 219, 24, 0, 0, 0, 0 }, 0, 0, 200, { 0, 0, 0, 0 } };
s8 gSelectCharacters[] = { 1, 0, 2 }; // Save file character for each position.
TeleporterEntry gTeleporterEntry = {
    { 321, 40, 0, 0, 0, 0 },
    { -280, -546, 831, 360, 762, 1805, 2777, 1514, 40 },
    { 80, 120, 38, 39, 17, 15, 0, 60 },
    100,
    100,
};
// Unused in this overlay.
RGBA8 D_overlay_58_00001164[] = {
    { 0, 0, 64, 255 },    { 64, 0, 0, 255 },    { 64, 64, 0, 255 },    { 0, 64, 0, 255 },
    { 64, 64, 240, 255 }, { 240, 64, 64, 255 }, { 240, 240, 64, 255 }, { 64, 240, 64, 255 },
    { 192, 192, 255, 255 }, { 255, 192, 192, 255 }, { 255, 255, 192, 255 }, { 192, 255, 192, 255 },
};
char *D_overlay_58_00001194[] = {
    "PLAYER 1", "PLAYER 2", "PLAYER 3", "PLAYER 4", "VELA", "JUNO", "LUPUS", "LOAD", "LOADED",
};
void *gMultiSelectScreen = NULL;

Object *gSelectCamera;
CharSelect *gCharSelect;
Triangle *gTeleporterTriangle;
s16 gSelectFadeTimer;
s16 gSelectStartTimer;
u8 gTeleporterSoundReady;
u8 gSelectFading;
s32 gSelectFlags;
Object *gTeleporter;
s32 D_overlay_58_0000123C; // Unused in this overlay
Object *gSelectGlows[2];
s32 gTeleporterTimer;
s32 gSelectTimer;
Object *gMultiArms[4];

void frontInitCharSelect(void) {
    Object *obj;
    s32 item;
    modelSetModelFlags(0);
    loadFrontEndList(gSelectItems);
    modelSetModelFlags(8);
    setupFrontEndList(gSelectObjects);
    gTeleporterTriangle = NULL;
    gTeleporterSoundReady = TRUE;
    gSelectCamera = NULL;
    gCharSelect = NULL;
    gTeleporterTimer = 40;
    gSelectStartTimer = SELECT_START_DELAY;
    gSelectFading = FALSE;
    gSelectFlags = 0;
    gSelectGlows[0] = objSetupObject(&gSelectGlowEntry.common, OBJECT_SPAWN_UNK01);
    gSelectGlows[1] = objSetupObject(&gSelectGlowEntry.common, OBJECT_SPAWN_UNK01);
    gSelectGlows[0]->segment.trans.flags |= OBJECT_FLAG_HIDDEN;
    gSelectGlows[1]->segment.trans.flags |= OBJECT_FLAG_HIDDEN;
    item = FRONT_ITEM_CHARACTER_SELECT;
    obj = (Object *) frontendptrs[currentobjects[item].trans.flags];
    obj->segment.unk28 = 1.0f;
    if (viGetVideoMode() & 1) {
        currentobjects[item].trans.y_position += 20.0f;
    }
    gSelectTimer = 0;
}

void frontCharSelect(s32 updateRate) {
    Track *track;
    TrackSegment *segments;
    TrackBatch *batches;
    s32 i;
    s32 j;
    s32 index;
    Game *game;
    MultiCharacter *character;
    s32 level;
    s32 restart;
    s32 animGroup;

    if (gSelectCamera == NULL) {
        gSelectCamera = menuCamGetObjPtr();
    }
    if (gSelectCamera != NULL) {
        gCharSelect = (CharSelect *) gSelectCamera->racer;
        if (gCharSelect != NULL) {
            if (gSelectTimer < SELECT_QUIT_DELAY) {
                gSelectTimer += updateRate;
            }
            if (!mainGetGameFlag(1) || mainGetGameFlag(91)) {
                animseqStopPath(0);
            }
            if (!mainGetGameFlag(0) || mainGetGameFlag(90)) {
                animseqStopPath(1);
            }
            if (!mainGetGameFlag(2) || mainGetGameFlag(92)) {
                animseqStopPath(2);
            }
            frontCharBadge(0, 0, updateRate);
            if (!(gSelectFlags & CHAR_SELECT_MOVING) && (joyGetPressed(0) & B_BUTTON) && charselquitmode &&
                gSelectTimer >= SELECT_QUIT_DELAY) {
                amTuneSetFade(0.75f, 0);
                mainTitlePageInit();
            }
            if (gCharSelect->flags & CHAR_SELECT_CHOSEN) {
                if ((joyGetPressed(0) & A_BUTTON) && gSelectStartTimer != SELECT_START_DELAY) {
                    gSelectStartTimer = 0;
                } else {
                    gSelectStartTimer -= updateRate;
                }
                if (gSelectStartTimer <= 0) {
                    if (!gSelectFading) {
                        setupClearScreen(&gSelectFade);
                        gSelectFading = TRUE;
                        gSelectFadeTimer = SELECT_FADE_TIME;
                        amTuneSetFade(1.2f, 0);
                    } else {
                        gSelectFadeTimer -= updateRate;
                        if (gSelectFadeTimer <= 0) {
                            game = mainGetGame();
                            index = gSelectCharacters[gCharSelect->selected];
                            character = &game->characters[index];
                            mainSetMode(0);
                            if (levelGetRegionNo(character->unk74.upper11) != 0) {
                                character->unk4.lower5 = 0;
                            }
                            level = character->unk74.upper11;
                            restart = character->unk74.lower5;
                            animGroup = character->unk4.lower5;
                            mainValidateRestart(&level, &restart, &animGroup);
                            character->unk74.upper11 = level;
                            character->unk74.lower5 = restart;
                            character->unk4.lower5 = animGroup;
                            mainChangeLevel(character->unk74.upper11, index, character->unk74.lower5, 16, 1, 0);
                        }
                    }
                }
            }
            // The teleporter hums each time its texture wraps.
            if (gTeleporterTriangle == NULL) {
                track = trackGetTrack();
                segments = track->segments;
                for (i = 0; i < track->numberOfSegments; i++) {
                    batches = segments[i].batches;
                    for (j = 0; j < segments[i].numberOfBatches; j++) {
                        if (batches[j].textureIndex == TELEPORTER_TEXTURE) {
                            gTeleporterTriangle = &segments[i].triangles[batches[j].facesOffset];
                        }
                    }
                }
            } else {
                if ((gTeleporterTriangle->uv0.u >> 5) % 32 >= 2) {
                    gTeleporterSoundReady = TRUE;
                } else if (gTeleporterSoundReady) {
                    if (gCharSelect != NULL &&
                        (!(gCharSelect->flags & CHAR_SELECT_MOVING) || gCharSelect->selected == 0)) {
                        amSndPlay(SOUND_TELEPORTER, NULL);
                    }
                    gTeleporterSoundReady = FALSE;
                }
            }
            gSelectFlags = gCharSelect->flags;
        }
    }
}

void frontTeleporterTick(s32 updateRate) {
    Object *focus;
    SelectCharacter *character;
    TeleporterData *teleporter;
    Camera *camera;

    if (gCharSelect->flags & CHAR_SELECT_MOVING) {
        focus = gCharSelect->characters[gCharSelect->selected];
        character = (SelectCharacter *) focus->racer;
        focus = character->focus;
        if (gTeleporter == NULL) {
            if (gCharSelect->selected == 2) {
                gTeleporterEntry.width = 165;
                gTeleporterEntry.height = 80;
            } else {
                gTeleporterEntry.width = 100;
                gTeleporterEntry.height = 100;
            }
            gTeleporterEntry.common.x = focus->segment.trans.x_position;
            gTeleporterEntry.common.y = focus->segment.trans.y_position;
            gTeleporterEntry.common.z = focus->segment.trans.z_position;
            gTeleporter = objSetupObject(&gTeleporterEntry.common, OBJECT_SPAWN_UNK01);
        } else {
            teleporter = (TeleporterData *) gTeleporter->racer;
            if (teleporter->frame >= TELEPORTER_LAST_FRAME && gTeleporterTimer > 0) {
                gSelectGlows[0]->segment.trans.flags &= ~OBJECT_FLAG_HIDDEN;
                gSelectGlows[1]->segment.trans.flags &= ~OBJECT_FLAG_HIDDEN;
                camSetNo(0);
                camera = camGetPtr();
                gSelectGlows[0]->segment.trans.x_position = focus->segment.trans.x_position;
                gSelectGlows[0]->segment.trans.y_position = focus->segment.trans.y_position + 35.0f;
                gSelectGlows[0]->segment.trans.z_position = focus->segment.trans.z_position;
                gSelectGlows[0]->segment.trans.rotation.y_rotation = 0xC000 - camera->trans.rotation.y_rotation;
                gSelectGlows[1]->segment.trans.x_position = focus->segment.trans.x_position;
                gSelectGlows[1]->segment.trans.y_position = focus->segment.trans.y_position + 35.0f;
                gSelectGlows[1]->segment.trans.z_position = focus->segment.trans.z_position;
                gSelectGlows[1]->segment.trans.rotation.y_rotation = 0x4000 - camera->trans.rotation.y_rotation;
                gTeleporterTimer -= updateRate;
            } else {
                gSelectGlows[0]->segment.trans.flags |= OBJECT_FLAG_HIDDEN;
                gSelectGlows[1]->segment.trans.flags |= OBJECT_FLAG_HIDDEN;
            }
        }
    }
}

void frontCleanupCharSelect(void) {
    freeFrontEndList(gSelectItems);
    if (gTeleporter != NULL) {
        objFreeObject(gTeleporter);
        gTeleporter = NULL;
    }
    gSelectCamera = NULL;
    objFreeObject(gSelectGlows[0]);
    objFreeObject(gSelectGlows[1]);
}

void frontInitMultiSelect(void) {
    s32 i;

    joyResetMap();
    numberOfCameras = 1;
    gMultiSelectScreen = screenLoad(0);
    amTunePlay(14);
    for (i = 0; i < 4; i++) {
        if (playStatus[i] != PLAY_STATUS_OUT) {
            if (playChoice[i] == 0) {
                playStatus[i] = PLAY_STATUS_READY;
            } else {
                playStatus[i] = PLAY_STATUS_CHOOSING;
            }
        }
        gMultiArms[i] = NULL;
    }
    mainInitMultiPlayerPoints();
    gSelectTimer = 0;
}

void frontMultiSelect(s32 updateRate) {
    s32 player;
    s32 i;
    s32 count;
    s32 left;
    s32 right;
    s32 start;
    s32 back;
    s32 first;
    s32 last;
    Object **objects;
    Object *arm;
    s32 random;
    s32 direction;
    s32 stickX;
    MultiCharArm *data;

    if (gSelectTimer < SELECT_QUIT_DELAY) {
        gSelectTimer += updateRate;
    }
    count = 0;
    if (gMultiArms[0] == NULL) {
        objects = objGetObjList(&first, &last);
        for (i = first; i < last; i++) {
            arm = objects[i];
            if (arm->behaviorId == MULTI_ARM_BEHAVIOR) {
                gMultiArms[count++] = arm;
            }
        }
    }
    if (!okayed && !disable) {
        for (player = 0; player < 4; player++) {
            start = frontJoyPressed[player] & (A_BUTTON | START_BUTTON);
            back = frontJoyPressed[player] & B_BUTTON;
            stickX = frontJoyDx[player];
            random = FALSE;
            count = 0;
            left = stickX < 0 || (frontJoyPressed[player] & L_TRIG);
            right = stickX > 0 || (frontJoyPressed[player] & R_TRIG);
            switch (playStatus[player]) {
                case PLAY_STATUS_OUT:
                    if (start) {
                        playStatus[player] = PLAY_STATUS_CHOOSING;
                        numberOfPlayers++;
                    }
                    break;
                case PLAY_STATUS_CHOOSING:
                    if (start) {
                        playStatus[player] = PLAY_STATUS_READY;
                    } else if (back && gSelectTimer >= SELECT_QUIT_DELAY) {
                        playStatus[player] = PLAY_STATUS_OUT;
                        numberOfPlayers--;
                        if (numberOfPlayers <= 0) {
                            okayed = TRUE;
                            amTuneSetFade(0.5f, 0);
                            mainTitlePageInit();
                        }
                    } else {
                        frontStepMultiCharacter(left, right, &playChoice[player], 0);
                    }
                    break;
                case PLAY_STATUS_READY:
                    if (start && numberOfPlayers >= 2) {
                        for (i = 0; i < 4; i++) {
                            if (playStatus[i] == PLAY_STATUS_CHOOSING) {
                                start = FALSE;
                            }
                        }
                        if (start) {
                            okayed = TRUE;
                            amTuneSetFade(0.5f, 0);
                            for (i = 0; i < 4; i++) {
                                if (playStatus[i] != PLAY_STATUS_OUT) {
                                    if (playChoice[i] != MULTI_CHARACTER_RANDOM && playChoice[i] != 0) {
                                        mainSetDefaultCharacter(&multiCharacter[count], 0);
                                        multiCharacterType[count] = gMultiCharacters[playChoice[i]].character;
                                        multiCharacter[count].unk4.lower5 = gMultiCharacters[playChoice[i]].type;
                                    }
                                    count++;
                                }
                            }
                            joyCreateMap(playStatus);
                            mainChangeLevel(0, 0, 0, 8, 1, 0);
                        }
                    } else if (back) {
                        if (playChoice[player] == 0) {
                            playChoice[player] = MULTI_CHARACTER_RANDOM;
                            random = TRUE;
                        }
                        playStatus[player] = PLAY_STATUS_CHOOSING;
                    }
                    break;
            }
            for (count = 0; count < 4; count++) {
                data = (MultiCharArm *) gMultiArms[count]->racer;
                arm = NULL;
                if (data != NULL && data->playerIndex == player) {
                    arm = gMultiArms[count];
                    count = 4;
                }
                if (arm != NULL) {
                    stickX = frontJoyDx[player];
                    if (stickX < 0 || (frontJoyPressed[player] & L_TRIG)) {
                        direction = 1;
                    } else if (stickX > 0 || (frontJoyPressed[player] & R_TRIG) || random) {
                        direction = 2;
                    } else {
                        direction = 0;
                    }
                    if (playStatus[player] == PLAY_STATUS_READY) {
                        direction = 0;
                    }
                    if (playChoice[player] == 0) {
                        back = multiCharacterType[player]; // The same local as the B button.
                        multiCharArmSetStatus(arm, playStatus[player], back, direction, 1);
                    } else {
                        multiCharArmSetStatus(arm, playStatus[player], playChoice[player], direction, 0);
                    }
                }
            }
        }
    }
}

// Step to the next or previous unlocked character.
void frontStepMultiCharacter(s32 left, s32 right, s8 *choice, s32 playerIndex) {
    s32 index;
    s32 found;

    index = *choice;
    found = FALSE;
    if (right) {
        do {
            index++;
            if (index >= MULTI_CHARACTER_COUNT) {
                index = 1;
            } else if (gMultiCharacters[index].unlockFlag & globalflags.unk64) {
                found = TRUE;
            }
        } while (!found);
    } else if (left) {
        do {
            index--;
            if (index < 2) {
                index = MULTI_CHARACTER_COUNT;
            } else if (gMultiCharacters[index].unlockFlag & globalflags.unk64) {
                found = TRUE;
            }
        } while (!found);
    }
    *choice = index;
}

void frontCleanupMultiSelect(void) {
    mmFree(gMultiSelectScreen);
}
