/* Overlay 69: the multiplayer shooting gallery. */
#define objSetupObject rl_objSetupObject
#define multiGameTime rl_multiGameTime
#define currentGameTime rl_currentGameTime
#define camGetPtr rl_camGetPtr
#define animseqCamera rl_animseqCamera
#define multiFinished rl_multiFinished
#define multiPlayer rl_multiPlayer
#define orderedPlayers rl_orderedPlayers
#define texLoadTexture rl_texLoadTexture
#define pointListRPY rl_pointListRPY
#define trackGetBlock rl_trackGetBlock
#define joyGetAbsX rl_joyGetAbsX
#define joyGetAbsY rl_joyGetAbsY
#define joyGetButtons rl_joyGetButtons
#define joyGetPressed rl_joyGetPressed
#define gameoverFade rl_gameoverFade
#define amTuneSetFade rl_amTuneSetFade
#define mainFrontInit rl_mainFrontInit
#define texFreeTexture rl_texFreeTexture
#define viGetCurrentSize rl_viGetCurrentSize
#define clayPigeonCursor rl_clayPigeonCursor
#define Powerf rl_Powerf
#define camProjectPoint rl_camProjectPoint
#define camReversePoint rl_camReversePoint
#define trackNearestIntersection rl_trackNearestIntersection
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define amSndPlay rl_amSndPlay
#define objGetObjList rl_objGetObjList
#define hitVectorCheck rl_hitVectorCheck
#define fxDrawLineInWindow rl_fxDrawLineInWindow
#define texDPTextureX rl_texDPTextureX
#define camStandardOrtho rl_camStandardOrtho
#define fontUseFont rl_fontUseFont
#define fontBackground rl_fontBackground
#define otherScreen rl_otherScreen
#define fxScreenEffect rl_fxScreenEffect
#define front_text rl_front_text
#define rcpTileWriteX rl_rcpTileWriteX
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define frontDrawRectangle rl_frontDrawRectangle
#define sprintf rl_sprintf

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "f3ddkr.h"
#include "font.h"
#include "gameVi.h"
#include "joy.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"
#include "textures.h"
#include "track.h"

#define OBJECT_DUCKSHOOT_PLAYER 0x23E
#define OBJECT_BULLET 0x50
#define SOUND_SHOT 0xDA

#ifdef VERSION_pal
#define TEXT_DRAW 0x208
#define TEXT_WINNER 0x209
#else
#define TEXT_DRAW 0x207
#define TEXT_WINNER 0x208
#endif

#define STICK_DEAD_ZONE 5
#define STICK_RANGE 60

#define NEAR_SIZE 16.0f
#define FAR_DISTANCE -2048.0f

#define OBJ_BLOCK(obj) (*(s16 *) &(obj)->segment.pad2C[2])

enum MultiFinishedState {
    DUCKSHOOT_PLAYING,
    DUCKSHOOT_FADE_IN,
    DUCKSHOOT_WAIT,
    DUCKSHOOT_FADE_OUT,
    DUCKSHOOT_DONE
};

/* Object::racer of a shooting gallery player. */
typedef struct DuckshootPlayer {
    /* 0x00 */ u8 player;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ u16 shots;
    /* 0x04 */ u16 bears;
    /* 0x06 */ u16 ants;
    /* 0x08 */ u8 pad8[4];
    /* 0x0C */ s16 ammo; // Negative when unlimited
    /* 0x0E */ u8 padE[2];
    /* 0x10 */ f32 cursorX;
    /* 0x14 */ f32 cursorY;
    /* 0x18 */ f32 velocityX;
    /* 0x1C */ f32 velocityY;
} DuckshootPlayer;

/* Same layout as PlayerEntry in charControl.c. Size: 0x12 bytes. */
typedef struct DuckshootPlayerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationZ;
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ u8 playerIndex;
    /* 0x11 */ u8 character;
} DuckshootPlayerEntry;

/* Same layout as BulletEntry in charControl.c. Size: 0x24 bytes. */
typedef struct BulletEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 weapon;
    /* 0x13 */ s8 unk13;
    /* 0x14 */ f32 speed;
    /* 0x18 */ Object *owner;
    /* 0x1C */ s32 (*unk1C)[3];
    /* 0x20 */ s16 (*unk20)[3];
} BulletEntry;

/* Same layout as HitState in hit.c. Size: 0x44 bytes. */
typedef struct AimHitState {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ Vec3f pos;
    /* 0x18 */ Vec3f prevPos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 height;
    /* 0x2C */ u8 pad2C[0x30 - 0x2C];
    /* 0x30 */ u8 shape;
    /* 0x31 */ u8 pad31[0x44 - 0x31];
} AimHitState;

/* Entry returned by hitVectorCheck. Size: 0x1C bytes. */
typedef struct AimHitResult {
    /* 0x00 */ Object *obj;
    /* 0x04 */ AimHitState *hit;
    /* 0x08 */ ObjectHitSphere *sphere;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ Vec3f pos;
} AimHitResult;

/* Result of trackNearestIntersection. Size: 0x2C bytes. */
typedef struct TrackIntersection {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ u8 pad10[0x20 - 0x10];
    /* 0x20 */ f32 distance;
    /* 0x24 */ u8 pad24[0x2C - 0x24];
} TrackIntersection;

/* Same layout as DrawTexture in rcpFast3d.c. Size: 0xC bytes. */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

typedef union DuckshootColour {
    struct {
        u8 red;
        u8 green;
        u8 blue;
        u8 alpha;
    };
    u32 rgba;
} DuckshootColour;

/* MultiPlayer as this overlay uses it. Size: 0xA0 bytes. unk90 is s32 in structs.h, but the ranking here compares it
   unsigned, and casts to u32 do not match. With a u32 field in structs.h, menu.h can replace this struct. */
typedef struct DuckshootResult {
    /* 0x00 */ s16 unk0[4];
    /* 0x08 */ s16 unk8[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ u8 pad14;
    /* 0x15 */ u8 pad15[0x8C - 0x15];
    /* 0x8C */ u8 unk8C;
    /* 0x8D */ u8 pad8D[3];
    /* 0x90 */ u32 unk90;
    /* 0x94 */ u8 pad94[0xA0 - 0x94];
} DuckshootResult;

extern DuckshootResult multiPlayer[4];
extern DuckshootResult *orderedPlayers[4];
extern u16 gameoverFade[4];

typedef struct DuckshootTextPos {
    s16 x;
    s16 y;
} DuckshootTextPos;

typedef struct DuckshootLine {
    s8 x1;
    s8 y1;
    s8 x2;
    s8 y2;
    s8 type;
} DuckshootLine;

typedef struct DuckshootVertex {
    s8 x;
    s8 y;
} DuckshootVertex;

extern s32 multiGameTime;
extern s32 currentGameTime;
extern u8 multiFinished;
extern s8 clayPigeonCursor;
extern s32 *otherScreen;
extern char **front_text;

struct AnimObject *animseqCamera(s32 arg0, Camera *camera);
s32 trackGetBlock(f32 x, f32 y, f32 z);
void amTuneSetFade(f32 fade, u8 volume);
void camReversePoint(f32 x, f32 y, f32 *outX, f32 *outY, f32 *z, u8 transform);
s32 hitVectorCheck(Object *obj, AimHitState *hit, s32 count, Object **objects, AimHitResult **results, Object *owner);
void fxDrawLineInWindow(s16 x1, s16 y1, s16 x2, s16 y2, u8 type, s32 window);
void fxScreenEffect(Gfx **dList, s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 colour);
void rcpTileWriteX(Gfx **dList, DrawTexture *element, f32 xPos, f32 yPos, f32 xScale, f32 yScale, u32 colour,
                   s32 flags);
void frontDrawRectangle(Gfx **gfx, s32 x1, s32 y1, s32 x2, s32 y2, u32 colour);
int sprintf(char *s, const char *format, ...);

void duckshootAimAndFire(Object *obj, DuckshootPlayer *data, s32 stickX, s32 stickY, s32 buttons,
                                      s32 pressed, s32 updateRate);
s32 duckshootCountAimHits(Object *obj, Vec3f *from, Vec3f *to, f32 *distance, s32 updateRate);
void duckshootDrawCursor(Gfx **gfx, Vertex **vtx, s32 player, s32 x, s32 y);

/* Handed to the bullet. charControl.c passes another pair of tables for the sidekick's bullets. */
s32 gDuckshootBulletUnk1C[16][3] = {
    { 52, 12, 320 }, { 5, 12, 12 }, { 5, 12, 384 }, { 5, 12, 384 }, { 5, 12, 12 }, { 5, 12, 12 },
    { 5, 12, 12 },   { 5, 12, 12 }, { 5, 12, 12 },
};
s16 gDuckshootBulletUnk20[16][3] = {
    { 19, 15, 159 }, { 20, 16, 159 }, { 21, 17, 17 },  { 22, 18, 18 },  { 19, 15, 159 },
    { 20, 16, 159 }, { 21, 17, 159 }, { 71, 71, 158 }, { 71, 71, 158 },
};

/* Positions of the players relative to the camera. */
Vec3f gDuckshootOffsets1[1] = { { { { 0.0f, -8.0f, 0.0f } } } };
Vec3f gDuckshootOffsets2[2] = { { { { -8.0f, -8.0f, 0.0f } } }, { { { 8.0f, -8.0f, 0.0f } } } };
Vec3f gDuckshootOffsets3[3] = {
    { { { -8.0f, -8.0f, 0.0f } } },
    { { { 0.0f, -8.0f, 0.0f } } },
    { { { 8.0f, -8.0f, 0.0f } } },
};
Vec3f gDuckshootOffsets4[4] = {
    { { { -9.0f, -8.0f, 0.0f } } },
    { { { -3.0f, -8.0f, 0.0f } } },
    { { { 3.0f, -8.0f, 0.0f } } },
    { { { 9.0f, -8.0f, 0.0f } } },
};
Vec3f *gDuckshootOffsets[4] = { gDuckshootOffsets1, gDuckshootOffsets2, gDuckshootOffsets3, gDuckshootOffsets4 };

DuckshootColour gDuckshootTextColours[4] = {
    { { 0xC0, 0xC0, 0xFF, 0xFF } },
    { { 0xC0, 0xFF, 0xC0, 0xFF } },
    { { 0xFF, 0xC0, 0xC0, 0xFF } },
    { { 0xFF, 0xFF, 0xC0, 0xFF } },
};

/* Positions of the shots, ants and bears of each player. */
#ifdef VERSION_jpn
#define DUCK_SHOTS_Y 176
#define DUCK_ANTS_Y 188
#define DUCK_BEARS_Y 200
#else
#define DUCK_SHOTS_Y 196
#define DUCK_ANTS_Y 206
#define DUCK_BEARS_Y 216
#endif
DuckshootTextPos gDuckshootTextPos1[1][3] = {
    { { 172, DUCK_SHOTS_Y }, { 172, DUCK_ANTS_Y }, { 172, DUCK_BEARS_Y } },
};
DuckshootTextPos gDuckshootTextPos2[2][3] = {
    { { 140, DUCK_SHOTS_Y }, { 140, DUCK_ANTS_Y }, { 140, DUCK_BEARS_Y } },
    { { 204, DUCK_SHOTS_Y }, { 204, DUCK_ANTS_Y }, { 204, DUCK_BEARS_Y } },
};
DuckshootTextPos gDuckshootTextPos3[3][3] = {
    { { 108, DUCK_SHOTS_Y }, { 108, DUCK_ANTS_Y }, { 108, DUCK_BEARS_Y } },
    { { 172, DUCK_SHOTS_Y }, { 172, DUCK_ANTS_Y }, { 172, DUCK_BEARS_Y } },
    { { 236, DUCK_SHOTS_Y }, { 236, DUCK_ANTS_Y }, { 236, DUCK_BEARS_Y } },
};
DuckshootTextPos gDuckshootTextPos4[4][3] = {
    { { 76, DUCK_SHOTS_Y }, { 76, DUCK_ANTS_Y }, { 76, DUCK_BEARS_Y } },
    { { 140, DUCK_SHOTS_Y }, { 140, DUCK_ANTS_Y }, { 140, DUCK_BEARS_Y } },
    { { 204, DUCK_SHOTS_Y }, { 204, DUCK_ANTS_Y }, { 204, DUCK_BEARS_Y } },
    { { 268, 196 }, { 268, 206 }, { 268, 216 } },
};
DuckshootTextPos (*gDuckshootTextPos[4])[3] = {
    gDuckshootTextPos1,
    gDuckshootTextPos2,
    gDuckshootTextPos3,
    gDuckshootTextPos4,
};

s32 gDuckshootUnused = 0; // Not referenced in this overlay
DrawTexture gDuckshootWinnerTexture[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
#if defined(VERSION_pal) || defined(VERSION_jpn)
s16 gDuckshootWinnerTextureIDs[4] = { 0x26B, 0x26C, 0x26D, 0x26E };
#else
s16 gDuckshootWinnerTextureIDs[4] = { 0x26A, 0x26B, 0x26C, 0x26D };
#endif

/* Cursor speed for each step of the stick past the dead zone. */
f32 gDuckshootStickCurve[STICK_RANGE + 1] = {
    0.0f, 0.05f, 0.105f, 0.165f, 0.23f, 0.3f, 0.375f, 0.455f, 0.54f, 0.63f,
    0.725f, 0.825f, 0.93f, 1.04f, 1.155f, 1.275f, 1.4f, 1.53f, 1.665f, 1.805f,
    1.95f, 2.1f, 2.255f, 2.415f, 2.48f, 2.65f, 2.825f, 3.005f, 3.19f, 3.38f,
    3.575f, 3.775f, 3.975f, 4.175f, 4.375f, 4.575f, 4.775f, 4.975f, 5.175f, 5.375f,
    5.575f, 5.775f, 5.975f, 6.175f, 6.375f, 6.575f, 6.775f, 6.975f, 7.175f, 7.375f,
    7.575f, 7.775f, 7.975f, 8.175f, 8.375f, 8.575f, 8.775f, 8.975f, 9.175f, 9.375f,
    9.575f,
};

#ifdef VERSION_jpn
u32 gDuckshootCursorColours[4] = { 0x2020FFA0, 0x20FF20A0, 0xFF2020A0, 0xFFFF00A0 };
#else
u32 gDuckshootCursorColours[4] = { 0x0000FFA0, 0x00FF00A0, 0xFF0000A0, 0xFFFF00A0 };
#endif

/* The outline of the cursor. */
DuckshootLine gDuckshootCursorLines[14] = {
    { -25, 8, -20, 8, 0 },  { -19, -7, -19, 7, 0 }, { -25, -8, -20, -8, 0 }, { -19, 8, -14, 13, 2 },
    { -19, -8, -14, -13, 2 }, { 20, 8, 25, 8, 0 },  { 19, -7, 19, 7, 0 },    { 20, -8, 25, -8, 0 },
    { 19, 8, 14, 13, 2 },   { 19, -8, 14, -13, 2 }, { -4, 4, -8, 8, 2 },     { 4, 4, 8, 8, 2 },
    { 4, -4, 8, -8, 2 },    { -4, -4, -8, -8, 2 },
};

/* The four coloured arrows of the cursor. */
DuckshootVertex gDuckshootCursorVertices[12] = {
    { 0, 4 },  { 4, 16 },   { -4, 16 }, { 4, 0 },  { 16, -4 }, { 16, 4 },
    { 0, -4 }, { -4, -16 }, { 4, -16 }, { -4, 0 }, { -16, 4 }, { -16, -4 },
};
Triangle gDuckshootCursorTriangles[4] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { BACKFACE_DRAW, 3, 4, 5 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { BACKFACE_DRAW, 6, 7, 8 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { { BACKFACE_DRAW, 9, 10, 11 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
};

Object *gDuckshootPlayers[4];
s32 gDuckshootWinner; // Player number, or -1 for a draw
s32 gDuckshootFade;

void duckshootInit(s32 numPlayers) {
    s32 i;
    DuckshootPlayerEntry entry;

    i = 0;
    while (i < numPlayers) {
        entry.common.objectID = OBJECT_DUCKSHOOT_PLAYER;
        entry.common.size = sizeof(DuckshootPlayerEntry);
        entry.common.x = 0;
        entry.common.y = 0;
        entry.common.z = 0;
        entry.rotationZ = 0;
        entry.rotationY = 0;
        entry.rotationX = 0;
        entry.playerIndex = i;
        entry.character = 0;
        gDuckshootPlayers[i] = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
        i++;
    }
    currentGameTime = multiGameTime;
}

void duckshootUpdate(s32 numPlayers, s32 updateRate) {
    s32 i;
    s32 rank;
    s32 sorted;
    Vec3s rotation;
    Vec3f *offset;
    DuckshootResult *player;
    DuckshootResult *next;
    DuckshootResult *prev;
    DuckshootPlayer *data;
    Object *obj;
    Object **players;
    Camera *camera;
    u16 pressed;
    u16 buttons;
    s8 stickY;
    s8 stickX;

    camera = camGetPtr();
    animseqCamera(0, camera);
    if (multiFinished == DUCKSHOOT_PLAYING) {
        if (currentGameTime != 0) {
            currentGameTime -= updateRate;
            if (currentGameTime <= 0) {
                currentGameTime = 0;
                for (i = 0; i < numPlayers; i++) {
                    data = (DuckshootPlayer *) gDuckshootPlayers[i]->racer;
                    multiPlayer[i].unk8C = data->player;
                    multiPlayer[i].unk0[0] = data->ants;
                    multiPlayer[i].unk8[0] = data->bears;
                    multiPlayer[i].unk10 = data->ants - data->bears;
                    player = &multiPlayer[i];
                    if (data->shots != 0) {
                        player->unk90 = (data->ants * 100) / data->shots;
                    } else {
                        player->unk90 = 0;
                    }
                    orderedPlayers[i] = player;
                }
                do {
                    sorted = TRUE;
                    for (i = 0; i < numPlayers - 1; i++) {
                        player = orderedPlayers[i];
                        next = orderedPlayers[i + 1];
                        if (player->unk10 < next->unk10 ||
                            (player->unk10 == next->unk10 && player->unk90 < next->unk90)) {
                            orderedPlayers[i] = next;
                            orderedPlayers[i + 1] = player;
                            sorted = FALSE;
                        }
                    }
                } while (!sorted);
                prev = NULL;
                i = 0;
                while (i < numPlayers) {
                    player = orderedPlayers[i++];
                    if (prev == NULL) {
                        rank = i;
                    } else if (player->unk10 != prev->unk10 ||
                               (player->unk10 == prev->unk10 && player->unk90 != prev->unk90)) {
                        rank = i;
                    }
                    player->pad14 = rank;
                    prev = player;
                }
                if (orderedPlayers[0]->pad14 != orderedPlayers[1]->pad14) {
                    gDuckshootWinner = orderedPlayers[0]->unk8C;
                } else {
                    gDuckshootWinner = -1;
                }
                multiFinished = DUCKSHOOT_FADE_IN;
                gDuckshootFade = 0;
                if (gDuckshootWinner >= 0 && gDuckshootWinner < 4) {
                    gDuckshootWinnerTexture[0].texture = texLoadTexture(gDuckshootWinnerTextureIDs[gDuckshootWinner]);
                }
            } else {
                offset = gDuckshootOffsets[numPlayers - 1];
                rotation.x = -0x8000 - camera->trans.rotation.x;
                rotation.y = -camera->trans.rotation.y;
                i = 0;
                players = gDuckshootPlayers;
                rotation.z = -camera->trans.rotation.z;
                while (i < numPlayers) {
                    obj = *players++;
                    pointListRPY(1, &rotation, offset->f, obj->segment.trans.position.f);
                    obj->segment.trans.x_position += camera->trans.x_position;
                    obj->segment.trans.y_position += camera->trans.y_position;
                    obj->segment.trans.z_position += camera->trans.z_position;
                    OBJ_BLOCK(obj) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                                   obj->segment.trans.z_position);
                    stickX = joyGetAbsX(i);
                    stickY = joyGetAbsY(i);
                    buttons = joyGetButtons(i);
                    pressed = joyGetPressed(i);
                    duckshootAimAndFire(obj, (DuckshootPlayer *) obj->racer, stickX, stickY, buttons,
                                                     pressed, updateRate);
                    i++;
                    offset++;
                }
            }
        }
    } else {
        switch (multiFinished) {
            case DUCKSHOOT_FADE_IN:
                gDuckshootFade += updateRate;
                if (gDuckshootFade > 254) {
                    gDuckshootFade = 254;
                }
                gameoverFade[0] += updateRate;
                if (gameoverFade[0] > 255) {
                    gameoverFade[0] = 255;
                    multiFinished = DUCKSHOOT_WAIT;
                }
                break;
            case DUCKSHOOT_WAIT:
                for (i = 0; i < numPlayers; i++) {
                    if (joyGetPressed(i) & (A_BUTTON | START_BUTTON)) {
                        amTuneSetFade(1.0f, 0);
                        multiFinished = DUCKSHOOT_FADE_OUT;
                        break;
                    }
                }
                break;
            case DUCKSHOOT_FADE_OUT:
                gDuckshootFade -= updateRate * 8;
                if (gDuckshootFade <= 0) {
                    gDuckshootFade = 0;
                    mainFrontInit(22, 0, 0);
                    texFreeTexture(gDuckshootWinnerTexture[0].texture);
                    gDuckshootWinnerTexture[0].texture = NULL;
                    multiFinished = DUCKSHOOT_DONE;
                }
                break;
        }
    }
}

/* Moves the cursor of one player and fires at the point below it. */
void duckshootAimAndFire(Object *obj, DuckshootPlayer *data, s32 stickX, s32 stickY, s32 buttons,
                                      s32 pressed, s32 updateRate) {
    s32 centreX;
    s32 centreY;
    s32 i;
    s32 hitTrack;
    s32 hitObj;
    u32 width;
    u32 height;
    Vec3s rotation;
    f32 x;
    f32 y;
    f32 blend;
    f32 screenX0;
    f32 screenY0;
    f32 screenX1;
    f32 screenY1;
    f32 scaleX;
    f32 scaleY;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    Vec3f far[2];
    Vec3f near[2];
    Vec3f from;
    Vec3f to;
    Vec3f target;
    TrackIntersection hit;
    BulletEntry bullet;
    Object *spawned;
    Camera *camera;

    camera = camGetPtr();
    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    centreX = width >> 1;
    centreY = height >> 1;
    if (!clayPigeonCursor) {
        if (stickX > 68) {
            stickX = 68;
        }
        if (stickX < -68) {
            stickX = -68;
        }
        if (stickY > 52) {
            stickY = 52;
        }
        if (stickY < -52) {
            stickY = -52;
        }
        x = (stickX * 2) + centreX;
        y = (stickY * 2) + centreY;
#ifdef VERSION_pal
        blend = 1.0f - Powerf(0.6518f, updateRate);
#else
        blend = 1.0f - Powerf(0.7f, updateRate);
#endif
    } else {
        if (stickX >= -STICK_DEAD_ZONE && stickX <= STICK_DEAD_ZONE) {
            stickX = 0;
        } else if (stickX > 0) {
            stickX -= STICK_DEAD_ZONE;
            if (stickX > STICK_RANGE) {
                stickX = STICK_RANGE;
            }
        } else {
            stickX += STICK_DEAD_ZONE;
            if (stickX < -STICK_RANGE) {
                stickX = -STICK_RANGE;
            }
        }
        if (stickY >= -STICK_DEAD_ZONE && stickY <= STICK_DEAD_ZONE) {
            stickY = 0;
        } else if (stickY > 0) {
            stickY -= STICK_DEAD_ZONE;
            if (stickY > STICK_RANGE) {
                stickY = STICK_RANGE;
            }
        } else {
            stickY += STICK_DEAD_ZONE;
            if (stickY < -STICK_RANGE) {
                stickY = -STICK_RANGE;
            }
        }
#ifdef VERSION_pal
        blend = 1.0f - Powerf(0.6148f, updateRate);
#else
        blend = 1.0f - Powerf(0.6667f, updateRate);
#endif
        if (stickX < 0) {
            x = -gDuckshootStickCurve[-stickX];
        } else {
            x = gDuckshootStickCurve[stickX];
        }
#ifdef VERSION_pal
        x *= 1.2f;
#endif
        data->velocityX += (x - data->velocityX) * blend;
        if (stickX == 0 && data->velocityX > -0.1f && data->velocityX < 0.1f) {
            data->velocityX = 0.0f;
        }
        if (stickY < 0) {
            y = -gDuckshootStickCurve[-stickY];
        } else {
            y = gDuckshootStickCurve[stickY];
        }
#ifdef VERSION_pal
        y *= 1.2f;
#endif
        data->velocityY += (y - data->velocityY) * blend;
        if (stickY == 0 && data->velocityY > -0.1f && data->velocityY < 0.1f) {
            data->velocityY = 0.0f;
        }
        x = data->cursorX;
        y = data->cursorY;
        i = updateRate;
        while (i--) {
            x += data->velocityX;
            if (clayPigeonCursor == 1) {
                y -= data->velocityY;
            } else {
                y += data->velocityY;
            }
        }
        blend = 1.0f;
        if (x < 24.0f) {
            x = 24.0f;
            data->velocityX = 0.0f;
        }
        if (x > 296.0f) {
            x = 296.0f;
            data->velocityX = 0.0f;
        }
        if (y < 16.0f) {
            y = 16.0f;
            data->velocityY = 0.0f;
        }
        if (y > 224.0f) {
            y = 224.0f;
            data->velocityY = 0.0f;
        }
    }
    data->cursorX += (x - data->cursorX) * blend;
    data->cursorY += (y - data->cursorY) * blend;
    near[0].x = -NEAR_SIZE;
    near[0].y = NEAR_SIZE;
    near[0].z = -NEAR_SIZE;
    near[1].x = NEAR_SIZE;
    near[1].y = -NEAR_SIZE;
    near[1].z = -NEAR_SIZE;
    far[0].z = FAR_DISTANCE;
    far[1].z = FAR_DISTANCE;
    if (!camProjectPoint(near[0].x, near[0].y, near[0].z, &screenX0, &screenY0, FALSE)) {
        return;
    }
    if (!camProjectPoint(near[1].x, near[1].y, near[1].z, &screenX1, &screenY1, FALSE)) {
        return;
    }
    camReversePoint(screenX0, screenY0, &far[0].x, &far[0].y, &far[0].z, FALSE);
    camReversePoint(screenX1, screenY1, &far[1].x, &far[1].y, &far[1].z, FALSE);
    scaleX = (near[1].x - near[0].x) / (screenX1 - screenX0);
    scaleY = (near[0].y - near[1].y) / (screenY0 - screenY1);
    from.x = near[0].x + ((data->cursorX - screenX0) * scaleX);
    from.y = near[0].y + ((data->cursorY - screenY0) * scaleY);
    from.z = near[0].z;
    scaleX = (far[1].x - far[0].x) / (screenX1 - screenX0);
    scaleY = (far[0].y - far[1].y) / (screenY0 - screenY1);
    to.x = far[0].x + ((data->cursorX - screenX0) * scaleX);
    to.y = far[0].y + ((data->cursorY - screenY0) * scaleY);
    to.z = far[0].z;
    rotation.x = -0x8000 - camera->trans.rotation.x;
    rotation.y = -camera->trans.rotation.y;
    rotation.z = -camera->trans.rotation.z;
    pointListRPY(1, &rotation, from.f, from.f);
    from.x += camera->trans.x_position;
    from.y += camera->trans.y_position;
    from.z += camera->trans.z_position;
    pointListRPY(1, &rotation, to.f, to.f);
    to.x += camera->trans.x_position;
    to.y += camera->trans.y_position;
    to.z += camera->trans.z_position;
    hitTrack = trackNearestIntersection(0, &from, &to, &hit, 0, 0);
    hitObj = duckshootCountAimHits(obj, &from, &to, &distance, updateRate);
    target.x = to.x;
    target.y = to.y;
    target.z = to.z;
    if (hitTrack | hitObj) {
        dx = from.x - to.x;
        dy = from.y - to.y;
        dz = from.z - to.z;
        distance = 1.0f - (hit.distance / sqrtf((dx * dx) + (dy * dy) + (dz * dz)));
        target.x += dx * distance;
        target.y += dy * distance;
        target.z += dz * distance;
    }
    if ((pressed & Z_TRIG) && data->ammo != 0) {
        dx = obj->segment.trans.x_position - target.x;
        dy = target.y - obj->segment.trans.y_position;
        dz = obj->segment.trans.z_position - target.z;
        bullet.common.objectID = OBJECT_BULLET;
        bullet.common.x = obj->segment.trans.x_position;
        bullet.common.y = obj->segment.trans.y_position;
        bullet.common.z = obj->segment.trans.z_position;
        bullet.yaw = Arctanf(dx, dz);
        bullet.pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
        bullet.unkA = 1;
        bullet.unkB = 10;
        bullet.unk10 = 0;
        bullet.unk11 = 0;
        bullet.speed = 100.0f;
        bullet.owner = obj;
        bullet.unk1C = gDuckshootBulletUnk1C;
        bullet.unk20 = gDuckshootBulletUnk20;
        bullet.unk13 = data->player;
        spawned = objSetupObject(&bullet.common, OBJECT_SPAWN_UNK01);
        if (spawned != NULL) {
            spawned->segment.unk3C = 0;
        }
        data->shots++;
        if (data->ammo > 0) {
            data->ammo--;
        }
        amSndPlay(SOUND_SHOT, NULL);
    }
}

/* Counts the objects hit between two points. */
s32 duckshootCountAimHits(Object *obj, Vec3f *from, Vec3f *to, f32 *distance, s32 updateRate) {
    Object **objList;
    s32 first;
    s32 last;
    s32 i;
    s32 count;
    Object *other;
    f32 dx;
    AimHitState hit;
    s32 pad;
    AimHitResult *results;
    AimHitState *otherHit;
    s32 pad2;
    Object *list[256];

    hit.prevPos.x = from->x;
    hit.prevPos.y = from->y;
    hit.prevPos.z = from->z;
    hit.pos.x = to->x;
    hit.pos.y = to->y;
    hit.pos.z = to->z;
    hit.radius = 1.0f;
    hit.height = 1.0f;
    count = 0;
    objList = objGetObjList(&first, &last);
    i = last - first;
    objList = &objList[first];
    while (i--) {
        other = *objList++;
        otherHit = (AimHitState *) other->unk4C;
        if (otherHit != NULL && (other->segment.header->unk14 & 0x40) &&
            (otherHit->shape == 1 || otherHit->shape == 2)) {
            list[count++] = other;
        }
    }
    if (count > 0) {
        count = hitVectorCheck(NULL, &hit, count, list, &results, obj);
    }
    if (count > 0) {
        dx = hit.prevPos.x - results->pos.x;
        *distance = sqrtf((dx * dx) + (dx * dx) + (dx * dx));
    }
    return count;
}

/* Draws the cursor of one player. */
void duckshootDrawCursor(Gfx **gfx, Vertex **vtx, s32 player, s32 x, s32 y) {
    s32 i;
    DuckshootLine *line;
    DuckshootVertex *point;
    Vertex *vertex;

    if (player >= 0 && player < 4) {
        line = gDuckshootCursorLines;
        i = ARRAY_COUNT(gDuckshootCursorLines);
        while (i--) {
            fxDrawLineInWindow(line->x1 + x, line->y1 + y, line->x2 + x, line->y2 + y, line->type, 0);
            line++;
        }
        vertex = *vtx;
        point = gDuckshootCursorVertices;
        x -= 160;
        y = 120 - y;
        i = ARRAY_COUNT(gDuckshootCursorVertices);
        while (i--) {
            vertex->x = point->x + x;
            vertex->y = point->y + y;
            vertex->z = 1;
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = 255;
            vertex++;
            point++;
        }
        texDPTextureX(gfx, NULL, 5, 0);
        gDPSetPrimColorRGBA((*gfx)++, gDuckshootCursorColours[player]);
        gSPVertexJFG((*gfx)++, OS_K0_TO_PHYSICAL(*vtx), ARRAY_COUNT(gDuckshootCursorVertices), 0);
        gSPPolygon((*gfx)++, OS_K0_TO_PHYSICAL(gDuckshootCursorTriangles), ARRAY_COUNT(gDuckshootCursorTriangles),
                   TRIN_DISABLE_TEXTURE);
        gDPPipeSync((*gfx)++);
        gDPSetPrimColor((*gfx)++, 0, 0, 255, 255, 255, 255);
        *vtx = vertex;
    }
}

void duckshootDrawTargets(Gfx **gfx, Mtx **mtx, Vertex **vtx, s32 numPlayers) {
    s32 i;
    DuckshootPlayer *data;
    DuckshootTextPos *pos;
#ifdef VERSION_jpn
    Object *obj;
    char *text;
    s32 y;
    char buffer[28];
    s32 width;
    s32 height;
    s32 colour;
    u8 red;
    u8 green;
    u8 blue;
    char label[20];
#else
    char buffer[40];
    s32 width;
    s32 height;
    s32 colour;
    Object *obj;
    char *text;
    s32 y;
#endif

    camStandardOrtho(gfx, mtx);
    for (i = 0; i < numPlayers; i++) {
        obj = gDuckshootPlayers[i];
        data = (DuckshootPlayer *) obj->racer;
        duckshootDrawCursor(gfx, vtx, i, data->cursorX, data->cursorY);
    }
#ifdef VERSION_jpn
    i = 0;
#endif
    if (multiFinished != DUCKSHOOT_PLAYING) {
        fontUseFont(FONT_SMALL);
        fontBackground(0, 0, 0, 0);
        viGetCurrentSize(&width, &height);
        colour = 255 - gameoverFade[0];
        colour <<= 8;
        colour = (colour << 8) | colour;
        colour |= 0xFF000000;
        fxScreenEffect(gfx, otherScreen, width, height, 0, 0, width, height, colour);
        if (gDuckshootWinner >= 0 && gDuckshootWinner < 4) {
            y = 64;
            text = front_text[TEXT_WINNER];
            rcpTileWriteX(gfx, gDuckshootWinnerTexture, 161.0f, 81.0f, 1.5f, 1.5f, gDuckshootFade, 1);
            rcpTileWriteX(gfx, gDuckshootWinnerTexture, 160.0f, 80.0f, 1.5f, 1.5f,
                          (gDuckshootTextColours[gDuckshootWinner].rgba & ~0xFF) | gDuckshootFade, 1);
        } else {
            y = 72;
            text = front_text[TEXT_DRAW];
        }
        fontColour(0, 0, 0, 255, gDuckshootFade);
#ifdef VERSION_jpn
        fontPrintXY(gfx, 161, y - 2, text, 12);
#else
        fontPrintXY(gfx, 161, y + 1, text, 12);
#endif
        fontColour(255, 255, 0, 255, gDuckshootFade);
#ifdef VERSION_jpn
        fontPrintXY(gfx, 159, y - 4, text, 12);
#else
        fontPrintXY(gfx, 159, y - 1, text, 12);
#endif
    }
    fontUseFont(FONT_LARGE);
    fontBackground(0, 0, 0, 0);
#ifdef VERSION_jpn
    frontDrawRectangle(gfx, 0, 175, 320, 240, 0x80);
    pos = gDuckshootTextPos[numPlayers - 1][0];
    fontColour(240, 240, 240, 255, 240);
    // Shots
    label[0] = 0x81, label[1] = 0x38;
    label[2] = 0x81, label[3] = 0x3C;
    label[4] = 0x80, label[5] = 0x3E;
    label[6] = 0x00;
    fontPrintXY(gfx, 72, 176, label, 1);
    // Ants
    label[0] = 0x80, label[1] = 0x50;
    label[2] = 0x80, label[3] = 0x77;
    label[4] = 0x80, label[5] = 0x3E;
    label[6] = 0x00;
    fontPrintXY(gfx, 72, 188, label, 1);
    // Bears
    label[0] = 0x80, label[1] = 0x57;
    label[2] = 0x80, label[3] = 0x6E;
    label[4] = 0x80, label[5] = 0x3E;
    label[6] = 0x00;
    fontPrintXY(gfx, 72, 200, label, 1);
    // Ammo
    label[0] = 0x81, label[1] = 0x69;
    label[2] = 0x80, label[3] = 0xE1;
    label[4] = 0x80, label[5] = 0x3E;
    label[6] = 0x00;
    fontPrintXY(gfx, 72, 212, label, 1);
    while (i < numPlayers) {
        obj = gDuckshootPlayers[i];
        data = (DuckshootPlayer *) obj->racer;

        switch (i) {
            case 0:
                red = 32, green = 32, blue = 255;
                break;
            case 1:
                red = 32, green = 255, blue = 32;
                break;
            case 2:
                red = 255, green = 32, blue = 32;
                break;
            case 3:
                red = 255, green = 255, blue = 0;
                break;
        }
        pos[0].x = 94 + i * 56;
        pos[1].x = 94 + i * 56;
        pos[2].x = 94 + i * 56;
        fontColour(0, 0, 0, 255, 240);
        sprintf(buffer, "%d\n", data->shots);
        fontPrintXY(gfx, pos[0].x + 1, 177, buffer, 4);
        sprintf(buffer, "%d\n", data->ants);
        fontPrintXY(gfx, pos[1].x + 1, 189, buffer, 4);
        sprintf(buffer, "%d\n", data->bears);
        fontPrintXY(gfx, pos[2].x + 1, 201, buffer, 4);
        if (data->ammo >= 0) {
            sprintf(buffer, "%d\n", data->ammo);
            fontPrintXY(gfx, pos[2].x + 1, 213, buffer, 4);
        }
        fontColour(red, green, blue, 255, 240);
        sprintf(buffer, "%d\n", data->shots);
        fontPrintXY(gfx, pos[0].x, 176, buffer, 4);
        sprintf(buffer, "%d\n", data->ants);
        fontPrintXY(gfx, pos[1].x, 188, buffer, 4);
        sprintf(buffer, "%d\n", data->bears);
        fontPrintXY(gfx, pos[2].x, 200, buffer, 4);
        if (data->ammo >= 0) {
            sprintf(buffer, "%d\n", data->ammo);
            fontPrintXY(gfx, pos[2].x, 212, buffer, 4);
        }
        pos += 3;
        i++;
    }
#else
    frontDrawRectangle(gfx, 0, 192, 320, 240, 0x80);
    pos = gDuckshootTextPos[numPlayers - 1][0];
    i = 0;
    while (i < numPlayers) {
        obj = gDuckshootPlayers[i];
        data = (DuckshootPlayer *) obj->racer;
        fontColour(gDuckshootTextColours[i].red, gDuckshootTextColours[i].green, gDuckshootTextColours[i].blue, 255,
                   240);
        fontPrintXY(gfx, pos[0].x, pos[0].y, "Shots : ", 1);
        sprintf(buffer, "%d\n", data->shots);
        fontPrintXY(gfx, pos[0].x, pos[0].y, buffer, 0);
        fontPrintXY(gfx, pos[1].x, pos[1].y, "Ants : ", 1);
        sprintf(buffer, "%d\n", data->ants);
        fontPrintXY(gfx, pos[1].x, pos[1].y, buffer, 0);
        fontPrintXY(gfx, pos[2].x, pos[2].y, "Bears : ", 1);
        sprintf(buffer, "%d\n", data->bears);
        fontPrintXY(gfx, pos[2].x, pos[2].y, buffer, 0);
        if (data->ammo >= 0) {
            fontPrintXY(gfx, pos[2].x, pos[2].y + 10, "Ammo : ", 1);
            sprintf(buffer, "%d\n", data->ammo);
            fontPrintXY(gfx, pos[2].x, pos[2].y + 10, buffer, 0);
        }
        pos += 3;
        i++;
    }
#endif
}
