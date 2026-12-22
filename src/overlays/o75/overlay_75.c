// RunLink resolves these imports on load. Keep the original header prototypes.
#ifdef VERSION_pal
#define ARCADE_CAMERA_DECAY 0.9701f
#define ARCADE_CAMERA_TURN(diff) ((s32) ((diff) * 0.0745f))
#define ARCADE_CAMERA_STEP 614
#else
#define ARCADE_CAMERA_DECAY 0.975f
#define ARCADE_CAMERA_TURN(diff) ((diff) >> 4)
#define ARCADE_CAMERA_STEP 512
#endif

#define camGetPtr rl_camGetPtr
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define Powerf rl_Powerf
#define mathDiffAngle rl_mathDiffAngle
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mainPlayerHas rl_mainPlayerHas
#define objGetPlayerNo rl_objGetPlayerNo
#define joyGetPressed rl_joyGetPressed
#define mainPauseDisable rl_mainPauseDisable
#define mainGetGameCharacter rl_mainGetGameCharacter
#define amDittyPlay rl_amDittyPlay
#define amSndPlay rl_amSndPlay
#define frontGetMode rl_frontGetMode
#define mainChangeLevel rl_mainChangeLevel
#define frontDrawRectangles rl_frontDrawRectangles
#define fontBackground rl_fontBackground
#define camStandardOrtho rl_camStandardOrtho
#define sprSetTextureFilter rl_sprSetTextureFilter
#define camDo2DSprite rl_camDo2DSprite
#define camSetView rl_camSetView
#define sprintf rl_sprintf
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define texDPInit rl_texDPInit
#define globalflags rl_globalflags
#define racingReturnSetup rl_racingReturnSetup
#define arcadeScreen rl_arcadeScreen

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "font.h"
#include "joy.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "objects.h"
#include "textures.h"

#define ARCADE_LEVEL_1 258
#define ARCADE_LEVEL_2 397
#define ARCADE_ITEM 27 // Needed before ARCADE_LEVEL_2 can be played.

#define ARCADE_TIME_COUNT 5
#define ARCADE_RECTANGLE_COUNT 20
#define ARCADE_TEXT_LENGTH 64

#define SOUND_ARCADE_NO_TOKEN 366
#define SOUND_ARCADE_START 369
#define DITTY_ARCADE_TOKEN 13

typedef struct ArcadeEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 radius;
    /* 0x0B */ s8 minY;
    /* 0x0C */ s8 maxY;
    /* 0x0D */ u8 cameraDistance; // Quarter units.
    /* 0x0E */ s8 cameraHeight;   // Quarter units.
    /* 0x0F */ s8 cameraAngle;
    /* 0x10 */ s8 targetX; // Quarter units.
    /* 0x11 */ s8 targetY; // Quarter units.
    /* 0x12 */ s8 targetZ; // Quarter units.
    /* 0x13 */ u8 pad13;
    /* 0x14 */ s16 level;
    /* 0x16 */ u8 yaw;
    /* 0x17 */ u8 returnSetup;
} ArcadeEntry;

typedef struct Arcade {
    /* 0x00 */ f32 radiusSquared;
    /* 0x04 */ f32 minY;
    /* 0x08 */ f32 maxY;
    /* 0x0C */ f32 cameraDistance;
    /* 0x10 */ f32 cameraHeight;
    /* 0x14 */ s32 cameraAngle;
    /* 0x18 */ Vec3f target;
    /* 0x24 */ s16 level; // Zero for a machine that is out of order.
    /* 0x26 */ s16 timer;
    /* 0x28 */ u8 credits;
    /* 0x29 */ u8 returnSetup;
    /* 0x2A */ u8 fade;
    /* 0x2B */ u8 started;
    /* 0x2C */ Object *player;
} Arcade;

// Player fields read by the arcade machine.
typedef struct ArcadePlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x196];
    /* 0x198 */ u8 arcadeState; // 1 while playing, 2 when leaving.
    /* 0x199 */ u8 pad199[0x3CF];
    /* 0x568 */ u8 unk568;
    /* 0x569 */ u8 pad569[0x5F];
    /* 0x5C8 */ s16 unk5C8;
} ArcadePlayer;

typedef struct ArcadeObjectHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ Sprite **sprites;
} ArcadeObjectHeader;

typedef struct ArcadeTime {
    u32 time : 14; // Hundredths of a second.
    u32 initial0 : 6;
    u32 initial1 : 6;
    u32 initial2 : 6;
} ArcadeTime;

#define OBJ_HEADER(obj) ((ArcadeObjectHeader *) (obj)->segment.header)

FrontRectangle gArcadeRectangles[ARCADE_RECTANGLE_COUNT] = {
    { 152, 128, 160, 130, COLOUR_RGBA32(255, 0, 0, 255) },
    { 160, 128, 168, 130, COLOUR_RGBA32(255, 0, 0, 255) },
    { 152, 130, 160, 132, COLOUR_RGBA32(255, 128, 0, 255) },
    { 160, 130, 168, 132, COLOUR_RGBA32(255, 128, 0, 255) },
    { 154, 132, 157, 134, COLOUR_RGBA32(255, 255, 0, 255) },
    { 163, 132, 166, 134, COLOUR_RGBA32(255, 255, 0, 255) },
    { 154, 134, 157, 136, COLOUR_RGBA32(128, 255, 0, 255) },
    { 163, 134, 166, 136, COLOUR_RGBA32(128, 255, 0, 255) },
    { 154, 136, 157, 138, COLOUR_RGBA32(0, 255, 0, 255) },
    { 163, 136, 166, 138, COLOUR_RGBA32(0, 255, 0, 255) },
    { 154, 138, 157, 140, COLOUR_RGBA32(0, 128, 255, 255) },
    { 163, 138, 166, 140, COLOUR_RGBA32(0, 128, 255, 255) },
    { 154, 140, 157, 142, COLOUR_RGBA32(0, 0, 255, 255) },
    { 163, 140, 166, 142, COLOUR_RGBA32(0, 0, 255, 255) },
    { 154, 142, 157, 144, COLOUR_RGBA32(128, 0, 255, 255) },
    { 163, 142, 166, 144, COLOUR_RGBA32(128, 0, 255, 255) },
    { 152, 144, 160, 146, COLOUR_RGBA32(255, 0, 255, 255) },
    { 160, 144, 168, 146, COLOUR_RGBA32(255, 0, 255, 255) },
    { 152, 146, 160, 148, COLOUR_RGBA32(255, 0, 128, 255) },
    { 160, 146, 168, 148, COLOUR_RGBA32(255, 0, 128, 255) },
};

Gfx gArcadeNoiseDrawMode[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(NOISE, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, NOISE, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2),
    gsDPPipeSync(),
    gsSPEndDisplayList(),
};

#ifdef VERSION_jpn
// Japanese font glyphs shown in place of "OUT OF ORDER".
u16 gArcadeOutOfOrder[] = {
    0x807F, 0x803B, 0x8070, 0x8060, 0x804A, 0x8092, 0x80E6, 0x811B, 0x811C, 0x80F3, 0x80C6, 0x8034, 0,
};
#endif

char gArcadeInitials[64] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-!? ***********************";

f32 gArcadeCameraTargetX;
f32 gArcadeCameraTargetY;
f32 gArcadeCameraTargetZ;
f32 gArcadeCameraOriginX;
f32 gArcadeCameraOriginY;
f32 gArcadeCameraOriginZ;
f32 gArcadeCameraDistance;
f32 gArcadeCameraHeight;
s16 gArcadeCameraAngle;
f32 gArcadeCameraGoalDistance;
f32 gArcadeCameraGoalHeight;
s16 gArcadeCameraGoalAngle;

extern u8 racingReturnSetup;
extern Object *arcadeScreen;

s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
Object *objGetPlayerNo(s32 playerNo);
void mainPauseDisable(s32 arg0);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void amDittyPlay(u8 seqID);
void camDo2DSprite(Gfx **dlist, Mtx **mtx, Vertex **vtx, ObjectSegment *segment, Sprite *sprite, s32 flags, u8 arg6);
extern void rl_arcadecameraInit(Object *obj); // Reached through the import table.

ArcadeTime *arcadeGetBestTimes(s32 level);
void arcadeDrawTime(Gfx **dList, s32 x, s32 y, s32 time);
void arcadeDrawFastestTimes(Gfx **dList, ArcadeTime *times, s32 alpha);

void arcadecameraInit(Object *obj) {
    f32 dx;
    f32 dy;
    f32 dz;
    Arcade *arcade;
    Camera *camera;

    arcade = (Arcade *) obj->racer;
    camera = camGetPtr();
    gArcadeCameraOriginX = obj->segment.trans.x_position;
    gArcadeCameraOriginY = obj->segment.trans.y_position;
    gArcadeCameraOriginZ = obj->segment.trans.z_position;
    gArcadeCameraTargetX = arcade->target.x;
    gArcadeCameraTargetY = arcade->target.y;
    gArcadeCameraTargetZ = arcade->target.z;
    dx = camera->trans.x_position - gArcadeCameraOriginX;
    dy = camera->trans.y_position - gArcadeCameraOriginY;
    dz = camera->trans.z_position - gArcadeCameraOriginZ;
    gArcadeCameraDistance = sqrtf(dx * dx + dz * dz);
    gArcadeCameraHeight = dy;
    gArcadeCameraAngle = 0x8000 - Arctanf(dx, dz);
    gArcadeCameraGoalDistance = arcade->cameraDistance;
    gArcadeCameraGoalHeight = arcade->cameraHeight;
    gArcadeCameraGoalAngle = arcade->cameraAngle;
}

void arcadecameraUpdate(Camera *camera, s32 updateRate) {
    s32 i;
    s32 diff;
    f32 blend;
    f32 dx;
    f32 dy;
    f32 dz;
    s16 yaw;
    s16 pitch;

    blend = 1.0f - Powerf(ARCADE_CAMERA_DECAY, updateRate);
    gArcadeCameraDistance += (gArcadeCameraGoalDistance - gArcadeCameraDistance) * blend;
    gArcadeCameraHeight += (gArcadeCameraGoalHeight - gArcadeCameraHeight) * blend;
    i = updateRate;
    while (i--) {
        diff = ARCADE_CAMERA_TURN(mathDiffAngle(gArcadeCameraAngle, gArcadeCameraGoalAngle));
        if (diff < -ARCADE_CAMERA_STEP) {
            gArcadeCameraAngle -= ARCADE_CAMERA_STEP;
        } else if (diff > ARCADE_CAMERA_STEP) {
            gArcadeCameraAngle += ARCADE_CAMERA_STEP;
        } else {
            gArcadeCameraAngle += diff;
        }
    }
    camera->trans.x_position = Sinf(gArcadeCameraAngle) * gArcadeCameraDistance + gArcadeCameraOriginX;
    camera->trans.y_position = gArcadeCameraOriginY + gArcadeCameraHeight;
    camera->trans.z_position = gArcadeCameraOriginZ - Cosf(gArcadeCameraAngle) * gArcadeCameraDistance;
    dx = camera->trans.x_position - gArcadeCameraTargetX;
    dy = camera->trans.y_position - gArcadeCameraTargetY;
    dz = camera->trans.z_position - gArcadeCameraTargetZ;
    yaw = 0x8000 - Arctanf(dx, dz);
    pitch = Arctanf(dy, sqrtf(dx * dx + dz * dz));
    i = updateRate;
    while (i--) {
        camera->trans.rotation.y_rotation += ARCADE_CAMERA_TURN(mathDiffAngle(camera->trans.rotation.y_rotation, yaw));
        camera->trans.rotation.x_rotation += ARCADE_CAMERA_TURN(mathDiffAngle(camera->trans.rotation.x_rotation, pitch));
    }
}

void arcadeInit(Object *obj, ArcadeEntry *entry) {
    Arcade *arcade;

    arcade = (Arcade *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->yaw << 8;
    arcade->radiusSquared = entry->radius * entry->radius;
    arcade->minY = obj->segment.trans.y_position + entry->minY;
    arcade->maxY = obj->segment.trans.y_position + entry->maxY;
    arcade->cameraDistance = entry->cameraDistance << 2;
    arcade->cameraHeight = entry->cameraHeight << 2;
    arcade->cameraAngle = entry->cameraAngle << 8;
    arcade->target.x = obj->segment.trans.x_position + (entry->targetX << 2);
    arcade->target.y = obj->segment.trans.y_position + (entry->targetY << 2);
    arcade->target.z = obj->segment.trans.z_position + (entry->targetZ << 2);
    arcade->level = entry->level;
    arcade->credits = 0;
    arcade->returnSetup = entry->returnSetup;
    arcade->fade = 0;
    arcade->started = FALSE;
    arcade->player = NULL;
    if (arcade->level == ARCADE_LEVEL_2 && !mainPlayerHas(0, 0, ARCADE_ITEM)) {
        arcade->level = 0;
    }
}

void arcadeControl(Object *obj, s32 updateRate) {
    s16 diff;
    s32 buttons;
    f32 dx;
    f32 dz;
    f32 y;
    ArcadePlayer *playerData;
    Object *player;
    MultiCharacter *character;
    Arcade *arcade;

    arcade = (Arcade *) obj->racer;
    player = objGetPlayerNo(0);
    if (player == NULL) {
        return;
    }
    playerData = (ArcadePlayer *) player->racer;
    buttons = joyGetPressed(0);
    if (arcade->started) {
        buttons = 0;
    }
    arcade->timer += updateRate;
    if (arcade->player == NULL) {
        if ((buttons & A_BUTTON) && playerData->unk568 == 0 && player->unk4C->unk6 >= 256) {
            diff = obj->segment.trans.rotation.y_rotation - player->segment.trans.rotation.y_rotation;
            if (diff > -0x2000 && diff < 0x2000) {
                dx = player->segment.trans.x_position - obj->segment.trans.x_position;
                dz = player->segment.trans.z_position - obj->segment.trans.z_position;
                if (dx * dx + dz * dz < arcade->radiusSquared) {
                    y = player->segment.trans.y_position;
                    if (y >= arcade->minY && y <= arcade->maxY) {
                        playerData->arcadeState = 1;
                        arcade->player = player;
                        arcade->timer = 0;
                        rl_arcadecameraInit(obj);
                        mainPauseDisable(10);
                    }
                }
            }
        }
        if (arcade->fade > updateRate << 2) {
            arcade->fade -= updateRate << 2;
        } else {
            arcade->fade = 0;
        }
    } else {
        playerData = (ArcadePlayer *) arcade->player->racer;
        if (arcade->fade > 128) {
            if (arcade->level == 0) {
                if (buttons & (A_BUTTON | B_BUTTON)) {
                    playerData->arcadeState = 2;
                    arcade->player = NULL;
                }
            } else if (buttons & B_BUTTON) {
                playerData->arcadeState = 2;
                arcade->player = NULL;
            } else if (arcade->credits == 0 && (buttons & A_BUTTON)) {
                character = mainGetGameCharacter(playerData->playerIndex, playerData->character);
                if (character->unk12 > 0) {
                    amDittyPlay(DITTY_ARCADE_TOKEN);
                    character->unk12--;
                    arcade->credits = 1;
                } else {
                    amSndPlay(SOUND_ARCADE_NO_TOKEN, NULL);
                }
            } else if (arcade->credits != 0 && (buttons & (A_BUTTON | START_BUTTON))) {
                amSndPlay(SOUND_ARCADE_START, NULL);
                arcade->started = TRUE;
                racingReturnSetup = arcade->returnSetup;
                mainChangeLevel(arcade->level, 3, 0, frontGetMode(), 1, 0);
            }
        }
        arcade->fade += updateRate;
        if (arcade->fade > 192) {
            arcade->fade = 192;
        }
    }
    player = arcade->player;
    if (player != NULL) {
        playerData = (ArcadePlayer *) player->racer;
        if (playerData->unk5C8 < 10) {
            playerData->unk5C8 = 10;
        }
    }
    if (arcade->fade <= 64) {
        if (arcadeScreen == obj) {
            arcadeScreen = NULL;
        }
    } else {
        arcadeScreen = obj;
    }
}

void arcadeDrawCyclingRectangles(Gfx **dList, s32 alpha) {
    s32 i;
    u32 colour0;
    u32 colour1;

    // The original loops were on single lines. The compiler schedules them differently otherwise.
    // clang-format off
    for (i = 0; i < ARCADE_RECTANGLE_COUNT; i++) { gArcadeRectangles[i].colour = (gArcadeRectangles[i].colour & ~0xFF) | (alpha & 0xFF); }
    // clang-format on
    colour0 = gArcadeRectangles[0].colour;
    colour1 = gArcadeRectangles[1].colour;
    // clang-format off
    for (i = 2; i < ARCADE_RECTANGLE_COUNT; i++) { gArcadeRectangles[i - 2].colour = gArcadeRectangles[i].colour; }
    // clang-format on
    gArcadeRectangles[ARCADE_RECTANGLE_COUNT - 2].colour = colour0;
    gArcadeRectangles[ARCADE_RECTANGLE_COUNT - 1].colour = colour1;
    frontDrawRectangles(dList, ARCADE_RECTANGLE_COUNT, gArcadeRectangles, FALSE);
}

void arcadeDrawScreen(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj) {
    s32 alpha;
    s32 size;
    char prompt[ARCADE_TEXT_LENGTH];
    char credits[ARCADE_TEXT_LENGTH];
    char title[ARCADE_TEXT_LENGTH];
    FrontRectangle rect;
    ObjectSegment1 segment;
    Sprite *sprite;
    ArcadeTime *times;
    Arcade *arcade;

    mainPauseDisable(10);
    arcade = (Arcade *) obj->racer;
    if (arcade->fade > 64) {
        fontBackground(0, 0, 0, 0);
        size = (arcade->fade - 64) << 2;
        if (size > 256) {
            size = 256;
        }
        rect.x1 = 160 - ((size * 120) >> 8);
        rect.y1 = 120 - ((size * 90) >> 8);
        rect.x2 = 160 + ((size * 120) >> 8);
        rect.y2 = 120 + ((size * 90) >> 8);
        rect.colour = COLOUR_RGBA32(0, 0, 0, 224);
        frontDrawRectangles(dList, 1, &rect, FALSE);
        alpha = (arcade->fade - 128) << 2;
        if (alpha > 0) {
            if (alpha > 255) {
                alpha = 255;
            }
            times = arcadeGetBestTimes(arcade->level);
            if (arcade->level != 0 && arcade->credits == 0 && (arcade->timer & 0x200)) {
                arcadeDrawFastestTimes(dList, times, alpha);
            } else if (OBJ_HEADER(obj) != NULL && OBJ_HEADER(obj)->sprites != NULL) {
                sprite = OBJ_HEADER(obj)->sprites[0];
                if (sprite != NULL) {
                    segment.trans.rotation.y_rotation = 0;
                    segment.trans.rotation.x_rotation = 0;
                    segment.trans.rotation.z_rotation = 0;
                    segment.trans.scale = 1.0f;
                    segment.trans.z_position = 1.0f;
                    segment.trans.x_position = 0.0f;
                    segment.trans.y_position = 0.0f;
                    segment.unk28 = 0.0;
                    camStandardOrtho(dList, mtx);
                    sprSetTextureFilter(0);
                    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, (alpha * 224) >> 8);
                    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
                    camDo2DSprite(dList, mtx, vtx, (ObjectSegment *) &segment, sprite, 4, alpha);
                    sprSetTextureFilter(1);
                    camSetView(dList, mtx);
                    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
                }
                if (arcade->level == ARCADE_LEVEL_2) {
                    arcadeDrawCyclingRectangles(dList, alpha);
                }
            }
            if (arcade->credits != 0) {
                sprintf(prompt, "Push START button");
            } else {
#ifdef VERSION_jpn
                sprintf(prompt, "Insert coin");
#else
                sprintf(prompt, "Insert a token to play");
#endif
            }
            sprintf(credits, "Credits %d", arcade->credits);
#ifdef VERSION_jpn
            sprintf(title, "A JFG SYSTEMS GAME");
#else
            sprintf(title, "A JETFORCE SYSTEMS ARCADE GAME");
#endif
#ifndef VERSION_jpn
            fontUseFont(2);
#endif
            fontColour(32, 255, 32, 255, alpha);
#ifdef VERSION_jpn
            fontPrintXY(dList, 190, 40, "Best Time: ", 1);
#else
            fontPrintXY(dList, 160, 40, "Best Time: ", 1);
#endif
            fontColour(255, 255, 255, 255, alpha);
#ifdef VERSION_jpn
            arcadeDrawTime(dList, 200, 40, times->time);
#else
            arcadeDrawTime(dList, 160, 40, times->time);
#endif
            if (arcade->level != 0 && ((arcade->timer & 0x20) || arcade->credits != 0)) {
                fontColour(255, 255, 64, 255, alpha);
                fontPrintXY(dList, 160, 158, prompt, 4);
            }
            fontColour(255, 255, 255, 255, alpha);
            fontPrintXY(dList, 160, 178, credits, 4);
            fontColour(255, 128, 32, 255, alpha);
            fontPrintXY(dList, 160, 194, title, 4);
        }
        if (arcade->level == 0) {
            gDPSetPrimColor((*dList)++, 0, 0, 128, 128, 128, 160);
            gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
            gSPDisplayList((*dList)++, gArcadeNoiseDrawMode);
            gDPFillRectangle((*dList)++, rect.x1, rect.y1, rect.x2, rect.y2);
            texDPInit(dList);
            alpha = (arcade->fade - 128) << 2;
            if (alpha > 0) {
                if (alpha > 255) {
                    alpha = 255;
                }
#ifndef VERSION_jpn
                fontUseFont(2);
#endif
                fontColour(0, 0, 0, 255, alpha);
#ifdef VERSION_jpn
                fontPrintXY(dList, 163, 159, (char *) gArcadeOutOfOrder, 12);
#else
                fontPrintXY(dList, 161, 159, "OUT OF ORDER", 12);
#endif
                fontColour(255, 224, 16, 255, alpha);
#ifdef VERSION_jpn
                fontPrintXY(dList, 162, 158, (char *) gArcadeOutOfOrder, 12);
#else
                fontPrintXY(dList, 160, 158, "OUT OF ORDER", 12);
#endif
            }
            gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        }
    }
}

ArcadeTime *arcadeGetBestTimes(s32 level) {
    if (level == ARCADE_LEVEL_1) {
        return (ArcadeTime *) &globalflags.pad0[0x14];
    }
    if (level == ARCADE_LEVEL_2) {
        return (ArcadeTime *) &globalflags.pad0[0x28];
    }
    return (ArcadeTime *) &globalflags.pad0[0x50];
}

void arcadeDrawTime(Gfx **dList, s32 x, s32 y, s32 time) {
    s32 tenMinutes;
    s32 minutes;
    s32 tenSeconds;
    s32 seconds;
    s32 tenths;
    s32 unit;
    char text[4];

    unit = 60000;
    tenMinutes = time / unit;
    time -= tenMinutes * unit;
    unit = 6000;
    minutes = time / unit;
    time -= minutes * unit;
    unit = 1000;
    tenSeconds = time / unit;
    time -= tenSeconds * unit;
    unit = 100;
    seconds = time / unit;
    time -= seconds * unit;
    unit = 10;
    tenths = time / unit;
    time -= tenths * unit;
#ifndef VERSION_jpn
    fontUseFont(2);
#endif
    text[0] = tenMinutes + '0';
    fontPrintXY(dList, x + 4, y, text, 4);
    text[0] = minutes + '0';
    fontPrintXY(dList, x + 12, y, text, 4);
    fontPrintXY(dList, x + 18, y, ":", 4);
    text[0] = tenSeconds + '0';
    fontPrintXY(dList, x + 24, y, text, 4);
    text[0] = seconds + '0';
    fontPrintXY(dList, x + 32, y, text, 4);
    fontPrintXY(dList, x + 38, y, ".", 4);
    text[0] = tenths + '0';
    fontPrintXY(dList, x + 44, y, text, 4);
    text[0] = time + '0';
    fontPrintXY(dList, x + 52, y, text, 4);
}

void arcadeDrawFastestTimes(Gfx **dList, ArcadeTime *times, s32 alpha) {
    s32 i;
    s32 y;
    char text[4];

#ifndef VERSION_jpn
    fontUseFont(2);
#endif
    fontBackground(0, 0, 0, 0);
    fontColour(255, 224, 32, 255, alpha);
    fontPrintXY(dList, 160, 68, "FASTEST TIMES", 4);
    text[1] = '\0';
    y = 84;
    i = ARCADE_TIME_COUNT;
    while (i--) {
        fontColour(255, 255, 255, 255, alpha);
        arcadeDrawTime(dList, 116, y, times->time);
        fontColour(32, 128, 255, 255, alpha);
        text[0] = gArcadeInitials[times->initial0];
        fontPrintXY(dList, 184, y, text, 4);
        text[0] = gArcadeInitials[times->initial1];
        fontPrintXY(dList, 192, y, text, 4);
        text[0] = gArcadeInitials[times->initial2];
        fontPrintXY(dList, 200, y, text, 4);
        times++;
        y += 12;
    }
}
