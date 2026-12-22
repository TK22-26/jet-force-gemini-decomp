// RunLink resolves these imports on load. Keep the original header prototypes.
#define camGetNo rl_camGetNo
#define camSetNo rl_camSetNo
#define camGetPtr rl_camGetPtr
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlGetGunBarrelPos rl_controlGetGunBarrelPos
#define weaponTable rl_weaponTable
#define mathOneFloatPY rl_mathOneFloatPY
#define trackNearestIntersection rl_trackNearestIntersection
#define hitPlayerAimCheck rl_hitPlayerAimCheck
#define Sinf rl_Sinf
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define camSetView rl_camSetView
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define camGetProjZ rl_camGetProjZ
#define camProjectPoint rl_camProjectPoint
#define controlGetMaxCharge rl_controlGetMaxCharge
#define fxInttostr rl_fxInttostr
#define fxTinyPrint rl_fxTinyPrint
#define multiPlayerGame rl_multiPlayerGame
#define fxDrawLineInWindow rl_fxDrawLineInWindow
#define camPushModelMtx rl_camPushModelMtx
#define camPopModelMtx rl_camPopModelMtx

#include "common.h"
#include "camera.h"
#include "f3ddkr.h"
#include "math/math.h"
#include "menu.h"
#include "textures.h"
#include "track.h"

#define TARGET_MAX_RANGE 3000.0f
#ifdef VERSION_pal
#define TARGET_RANGE_UNIT 5
#else
#define TARGET_RANGE_UNIT 6
#endif
#define TARGET_BLINK_TIME 10

#define BEHAVIOR_116 116
#define SURFACE_FLAG_2000 0x2000

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define DISTANCE_SCALE 50000.0f
#define ANGLE_SCALE (36000.0f / 65536.0f) // Hundredths of a degree

#define CHARGE_START 32

// Added to the type of a line.
#define RETICLE_HIGHLIGHT 0x10
#define RETICLE_FLAG_20 0x20
#define RETICLE_MIRRORED 0x40

// Adds a display list command through a pointer owned by the caller. The stack layout rules out the _g of the usual macros.
#define frontCommand(gfx, word0, word1) \
    {                                   \
        gfx = frontgfx++;               \
        gfx->words.w0 = word0;          \
        gfx->words.w1 = word1;          \
    }

// How each line of a reticle is repeated.
typedef enum ReticleMirror {
    MIRROR_NONE,
    MIRROR_X,
    MIRROR_Y,
    MIRROR_QUARTERS,
    MIRROR_XY,
    MIRROR_SCREEN_X, // Only the height follows the target
    MIRROR_SCREEN_Y  // Only the width follows the target
} ReticleMirror;

// The model drawn at the target.
typedef enum ReticleMarker {
    MARKER_NONE,
    MARKER_1,
    MARKER_ROTATED
} ReticleMarker;

/* Size: 0xA bytes */
typedef struct ReticleLine {
    /* 0x00 */ s16 x1;
    /* 0x02 */ s16 y1;
    /* 0x04 */ s16 x2;
    /* 0x06 */ s16 y2;
    /* 0x08 */ u16 mirror : 5;
    /*      */ u16 highlight : 1;    // Uses another colour while on target
    /*      */ u16 onTargetOnly : 1;
    /*      */ u16 offTargetOnly : 1;
    /* 0x09 */ u8 type;
} ReticleLine;

/* One per weapon. Size: 0x10 bytes */
typedef struct Reticle {
    /* 0x00 */ ReticleLine *lines;
    /* 0x04 */ u16 lineCount;
    /* 0x06 */ u16 marker;
    /* 0x08 */ u32 colour;
    /* 0x0C */ u32 onTargetColour;
} Reticle;

// The target's view of ControlPlayer.
typedef struct TargetPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x1BC - 0x2];
    /* 0x1BC */ struct TargetObject *lock;
    /* 0x1C0 */ u8 pad1C0[0x1CA - 0x1C0];
    /* 0x1CA */ s16 aimPointYaw;
    /* 0x1CC */ s16 aimPointPitch;
    /* 0x1CE */ s16 unk1CE;
    /* 0x1D0 */ s16 unk1D0;
    /* 0x1D2 */ u8 pad1D2[0x1EC - 0x1D2];
    /* 0x1EC */ f32 zoom;
    /* 0x1F0 */ u8 pad1F0[0x53E - 0x1F0];
    /* 0x53E */ s16 charge;
    /* 0x540 */ u8 unk540_1 : 7;
    /*       */ u8 onTarget : 1;
    /* 0x541 */ u8 blinkTimer : 4;
    /*       */ u8 unk541_0 : 4;
} TargetPlayer;

typedef struct TargetObject {
    /* 0x00 */ u8 pad0[0x93];
    /* 0x93 */ u8 lockedBy[4]; // One per player
} TargetObject;

/* Entry of weaponTable. Size: 0x30 bytes. */
typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[0x7];
    /* 0x07 */ u8 range;
    /* 0x08 */ u8 pad8[0x10 - 0x8];
    /* 0x10 */ f32 rangeScale;
    /* 0x14 */ u8 pad14[0x30 - 0x14];
} WeaponDef;

/* Size: 0x2C bytes */
typedef struct TrackIntersection {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ u8 pad10[0x20 - 0x10];
    /* 0x20 */ f32 distance;
    /* 0x24 */ u8 pad24[0x2C - 0x24];
} TrackIntersection;

Vertex gMarkerVertices[12] = {
    { -5, 16, 0, 160, 160, 160, 255 },
    { 5, 16, 0, 160, 160, 160, 255 },
    { 0, 2, 0, 255, 255, 255, 255 },
    { 16, 5, 0, 160, 160, 160, 255 },
    { 16, -5, 0, 160, 160, 160, 255 },
    { 2, 0, 0, 255, 255, 255, 255 },
    { 5, -16, 0, 160, 160, 255, 255 },
    { -5, -16, 0, 160, 160, 255, 255 },
    { 0, -2, 0, 255, 255, 255, 255 },
    { -16, -5, 0, 160, 160, 255, 255 },
    { -16, 5, 0, 160, 160, 255, 255 },
    { -2, 0, 0, 255, 255, 255, 255 },
};

Triangle gMarkerTriangles[4] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0 }, { 0 }, { 0 } },
    { { { BACKFACE_DRAW, 3, 4, 5 } }, { 0 }, { 0 }, { 0 } },
    { { { BACKFACE_DRAW, 6, 7, 8 } }, { 0 }, { 0 }, { 0 } },
    { { { BACKFACE_DRAW, 9, 10, 11 } }, { 0 }, { 0 }, { 0 } },
};

ReticleLine gSpinLines[2] = {
    { -18, 0, -10, 0, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -9, -3, -9, 3, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
};

ReticleLine gDefaultLines[7] = {
    { -12, 0, -8, 0, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -13, -3, -13, 3, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
    { -12, 4, -10, 6, MIRROR_QUARTERS, 0, 0, 0, 0x22 },
    { -12, -4, -10, -6, MIRROR_QUARTERS, 0, 0, 0, 0x22 },
    { -1, -1, -3, -3, MIRROR_QUARTERS, 0, 0, 0, 0x02 },
    { -9, -9, -9, -8, MIRROR_X, 0, 1, 0, 0x27 },
    { -9, 9, -9, 10, MIRROR_X, 0, 1, 0, 0x26 },
};

ReticleLine gWeapon9Lines[8] = {
    { -12, 0, -8, 0, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -13, -3, -13, 3, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
    { -12, 4, -10, 6, MIRROR_QUARTERS, 0, 0, 0, 0x22 },
    { -12, -4, -10, -6, MIRROR_QUARTERS, 0, 0, 0, 0x22 },
    { -12, -12, -15, -15, MIRROR_QUARTERS, 0, 0, 1, 0x02 },
    { -16, -13, -12, -17, MIRROR_QUARTERS, 0, 0, 1, 0x02 },
    { -7, -7, -10, -10, MIRROR_QUARTERS, 0, 1, 0, 0x02 },
    { -11, -8, -7, -12, MIRROR_QUARTERS, 0, 1, 0, 0x02 },
};

ReticleLine gWeapon2Lines[5] = {
    { -22, 0, -18, 0, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -16, 0, -15, 0, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -13, 0, -9, 0, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -14, -14, -8, -14, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
    { -14, -13, -14, -8, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
};

ReticleLine gWeapon3Lines[11] = {
    { 24, 12, 28, 12, MIRROR_NONE, 0, 0, 0, 0x01 },
    { 24, 6, 29, 6, MIRROR_NONE, 0, 0, 0, 0x01 },
    { 24, 0, 31, 0, MIRROR_NONE, 0, 0, 0, 0x01 },
    { 24, -6, 34, -6, MIRROR_NONE, 0, 0, 0, 0x01 },
    { 24, -12, 39, -12, MIRROR_NONE, 0, 0, 0, 0x01 },
    { -20, -13, -20, 13, MIRROR_X, 0, 0, 0, 0x00 },
    { -19, -13, -16, -13, MIRROR_X, 0, 0, 0, 0x00 },
    { -19, 13, -16, 13, MIRROR_X, 0, 0, 0, 0x00 },
    { -21, 0, -26, 0, MIRROR_NONE, 0, 0, 0, 0x00 },
    { -6, -6, -10, -10, MIRROR_QUARTERS, 0, 0, 0, 0x02 },
    { -7, -5, -4, -8, MIRROR_QUARTERS, 0, 0, 0, 0x02 },
};

ReticleLine gWeapon6Lines[15] = {
    { 17, -12, 17, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { 22, -7, 22, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { -25, 0, -25, 1, MIRROR_X, 0, 0, 0, 0x25 },
    { -23, 6, -23, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { -18, 11, -18, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { -29, 6, -29, -6, MIRROR_X, 0, 0, 0, 0x00 },
    { -28, 7, -17, 16, MIRROR_X, 0, 0, 0, 0x02 },
    { -28, -7, -17, -18, MIRROR_X, 0, 0, 0, 0x02 },
    { -17, -18, -12, 0, MIRROR_X, 0, 0, 0, 0x02 },
    { -17, 18, -12, 0, MIRROR_X, 0, 0, 0, 0x02 },
    { -9, 8, -9, -8, MIRROR_X, 1, 0, 0, 0x20 },
    { -8, -8, -3, -8, MIRROR_X, 1, 0, 0, 0x20 },
    { -8, 8, -3, 8, MIRROR_X, 1, 0, 0, 0x20 },
    { -13, 0, -10, 0, MIRROR_X, 1, 0, 0, 0x20 },
    { 0, 13, 0, 9, MIRROR_Y, 1, 0, 0, 0x20 },
};

ReticleLine gWeapon5Lines[11] = {
    { -16, -9, -8, -17, MIRROR_QUARTERS, 1, 0, 0, 0x02 },
    { -17, 3, -17, 8, MIRROR_QUARTERS, 1, 0, 0, 0x00 },
    { -17, -3, -17, -8, MIRROR_QUARTERS, 1, 0, 0, 0x00 },
    { -10, -6, -5, -11, MIRROR_QUARTERS, 0, 0, 0, 0x22 },
    { -10, -3, -10, -5, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
    { -10, 3, -10, 5, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
    { -24, 0, -13, 0, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
    { -21, 3, -18, 3, MIRROR_Y, 1, 0, 0, 0x00 },
    { -19, 8, -18, 8, MIRROR_Y, 1, 0, 0, 0x00 },
    { 21, 3, 18, 3, MIRROR_NONE, 1, 0, 0, 0x00 },
    { 19, 8, 18, 8, MIRROR_NONE, 1, 0, 0, 0x00 },
};

ReticleLine gWeapon1Lines[14] = {
    { 16, 8, 7, 17, MIRROR_QUARTERS, 0, 0, 0, 0x02 },
    { 16, 3, 16, 7, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { 3, 16, 7, 16, MIRROR_QUARTERS, 0, 0, 0, 0x00 },
    { -3, 20, -3, 17, MIRROR_XY, 0, 0, 0, 0x00 },
    { 27, 14, 13, 27, MIRROR_XY, 1, 0, 0, 0x22 },
    { 27, 13, 27, 4, MIRROR_XY, 1, 0, 0, 0x20 },
    { 13, 27, 4, 27, MIRROR_XY, 1, 0, 0, 0x20 },
    { 28, 4, 31, 4, MIRROR_XY, 1, 0, 0, 0x20 },
    { -4, -28, -4, -31, MIRROR_NONE, 1, 0, 0, 0x20 },
    { 28, 8, 31, 8, MIRROR_NONE, 1, 0, 0, 0x20 },
    { -23, -23, -20, 5, MIRROR_NONE, 1, 0, 0, 0x22 },
    { -10, -6, -5, -11, MIRROR_QUARTERS, 1, 0, 0, 0x22 },
    { -10, -3, -10, -5, MIRROR_QUARTERS, 1, 0, 0, 0x20 },
    { -10, 3, -10, 5, MIRROR_QUARTERS, 1, 0, 0, 0x20 },
};

ReticleLine gWeapon4Lines[19] = {
    { 17, -12, 17, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { 22, -7, 22, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { -25, 0, -25, 1, MIRROR_X, 0, 0, 0, 0x25 },
    { -23, 6, -23, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { -18, 11, -18, 30, MIRROR_X, 0, 0, 0, 0x24 },
    { -29, 6, -29, -6, MIRROR_X, 0, 0, 0, 0x00 },
    { -28, 7, -17, 16, MIRROR_X, 0, 0, 0, 0x02 },
    { -28, -7, -17, -18, MIRROR_X, 0, 0, 0, 0x02 },
    { -17, -18, -12, 0, MIRROR_X, 0, 0, 0, 0x02 },
    { -17, 18, -12, 0, MIRROR_X, 0, 0, 0, 0x02 },
    { -34, 0, -30, 0, MIRROR_X, 0, 0, 0, 0x00 },
    { -9, -9, -5, -5, MIRROR_QUARTERS, 1, 0, 0, 0x22 },
    { -6, -5, -8, 0, MIRROR_X, 1, 0, 0, 0x22 },
    { -6, 5, -8, 0, MIRROR_X, 1, 0, 0, 0x22 },
    { -8, 3, -8, -3, MIRROR_X, 1, 0, 0, 0x20 },
    { 0, 23, 0, 12, MIRROR_Y, 0, 0, 1, 0x20 },
    { -3, 24, 3, 24, MIRROR_Y, 0, 0, 1, 0x20 },
    { 0, 15, 0, 4, MIRROR_Y, 0, 1, 0, 0x10 },
    { -3, 16, 3, 16, MIRROR_Y, 0, 1, 0, 0x10 },
};

ReticleLine gWeapon7Lines[8] = {
    { 24, -24, 24, 24, MIRROR_SCREEN_X, 0, 0, 0, 0x00 },
    { 25, 0, 104, 0, MIRROR_SCREEN_X, 0, 0, 0, 0x00 },
    { 56, -8, 56, 8, MIRROR_SCREEN_X, 0, 0, 0, 0x00 },
    { 80, -16, 80, 16, MIRROR_SCREEN_X, 0, 0, 0, 0x00 },
    { 88, -4, 88, 4, MIRROR_SCREEN_X, 0, 0, 0, 0x00 },
    { -8, 16, 8, 16, MIRROR_SCREEN_Y, 0, 0, 0, 0x00 },
    { 0, 17, 0, 80, MIRROR_SCREEN_Y, 0, 0, 0, 0x00 },
    { -22, 0, -6, 0, MIRROR_QUARTERS, 0, 0, 0, 0x20 },
};

Reticle gReticles[16] = {
    { gSpinLines, 2, MARKER_ROTATED, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon1Lines, 14, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon2Lines, 5, MARKER_1, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon3Lines, 11, MARKER_1, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon4Lines, 19, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon5Lines, 11, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon6Lines, 15, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon7Lines, 8, MARKER_ROTATED, 0xA0FF10C0, 0xFF2010C0 },
    { gDefaultLines, 7, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gWeapon9Lines, 8, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gDefaultLines, 7, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gDefaultLines, 7, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gDefaultLines, 7, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
#if defined(VERSION_pal) || defined(VERSION_jpn)
    { gDefaultLines, 7, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
    { gDefaultLines, 7, MARKER_NONE, 0xA0FF10C0, 0xFF2010C0 },
#else
    { gSpinLines, 2, MARKER_ROTATED, 0xA0FF10C0, 0xFF2010C0 },
    { gSpinLines, 2, MARKER_ROTATED, 0xA0FF10C0, 0xFF2010C0 },
#endif
    { gSpinLines, 2, MARKER_ROTATED, 0xA0FF10C0, 0xFF2010C0 },
};

extern WeaponDef weaponTable[];
extern Gfx *frontgfx;
extern Mtx *frontmtx;

MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void controlGetGunBarrelPos(Object *obj, TargetPlayer *player, f32 *x, f32 *y, f32 *z);
s32 controlGetMaxCharge(MultiCharacter *character, s32 weapon);
s32 hitPlayerAimCheck(Object *obj, f32 range, f32 *distance);
f32 camGetProjZ(f32 x, f32 y, f32 z);
void fxInttostr(u8 *text, s32 value, s32 decimals);
void fxTinyPrint(s16 x, s16 y, u8 *text);
void fxDrawLineInWindow(s16 x1, s16 y1, s16 x2, s16 y2, u8 type, s32 window);

// This exported function is also called through the import table.
extern void rl_frontDrawTarget(TargetPlayer *player, s16 x, s16 y, ObjectTransform *trans, f32 distance);

s32 frontInitTarget(void) {
    return TRUE;
}

void frontPlayerTarget(Object *obj, TargetPlayer *player, s32 updateRate) {
    TrackIntersection hit;
    Vec3s rotation;
    s16 cameraNo;
    s16 behaviorHit;
    f32 screenX;
    f32 screenY;
    f32 distance;
    f32 ratio;
    f32 range;
    Vec3f offset;
    Vec3f end;
    ObjectTransform trans;
    MultiCharacter *character;
    WeaponDef *weaponDef;
    Camera *camera;
    Gfx *gfx;
    Gfx *gfx2;
    u8 weapon;

    cameraNo = camGetNo();
    camSetNo(player->playerIndex);
    camera = camGetPtr();
    character = mainGetGameCharacter(player->playerIndex, player->character);
    weapon = character->unk70;
    trans.scale = 0.8f;
    trans.rotation.y_rotation = -0x8000 - camera->trans.rotation.y_rotation;
    trans.rotation.x_rotation = -camera->trans.rotation.x_rotation;
    trans.rotation.z_rotation = 0;
    controlGetGunBarrelPos(obj, player, &trans.x_position, &trans.y_position, &trans.z_position);
    weaponDef = &weaponTable[weapon];
    range = (weaponDef->range * TARGET_RANGE_UNIT) * weaponDef->rangeScale;
    if (range > TARGET_MAX_RANGE) {
        range = TARGET_MAX_RANGE;
    }
    offset.z = -range;
    rotation.y_rotation = player->aimPointYaw;
    rotation.x_rotation = player->aimPointPitch;
    mathOneFloatPY(&rotation, &offset);
    end.x = trans.x_position + offset.x;
    end.y = trans.y_position + offset.y;
    end.z = trans.z_position + offset.z;
    behaviorHit = FALSE;
    distance = range;
    if (trackNearestIntersection(0, &trans.position, &end, &hit, SURFACE_FLAG_2000, 0)) {
        if (hit.obj != NULL && hit.obj->behaviorId == BEHAVIOR_116) {
            behaviorHit = TRUE;
        }
        distance = hit.distance;
    }
    player->onTarget = hitPlayerAimCheck(obj, distance, &distance);
    if (behaviorHit) {
        player->onTarget = TRUE;
    }
    ratio = distance / range;
    if (player->onTarget) {
        player->blinkTimer = TARGET_BLINK_TIME;
        trans.scale += 0.1f * Sinf(player->blinkTimer << 11);
    } else if (character->unk70 != 9 && character->unk70 != 1) {
        if (player->blinkTimer == 0) {
            if (player->lock != NULL) {
                player->lock->lockedBy[player->playerIndex] = 0;
                player->lock = NULL;
            }
        } else {
            player->blinkTimer--;
        }
    }
    if (ratio > 0.0f) {
        camSetView(&frontgfx, &frontmtx);
        texDPInit(&frontgfx);
        texDPTextureX(&frontgfx, NULL, 5, 0);
        trans.x_position += offset.x * ratio;
        trans.y_position += offset.y * ratio;
        trans.z_position += offset.z * ratio;
        distance = -camGetProjZ(trans.x_position, trans.y_position, trans.z_position) / TARGET_MAX_RANGE;
        trans.scale *= 1.0f + (3.0f * distance);
        frontCommand(gfx, _SHIFTL(G_RDPPIPESYNC, 24, 8), 0);
        frontCommand(gfx2, _SHIFTL(G_SETENVCOLOR, 24, 8), 0xFFFFFF00);
        if (camProjectPoint(trans.x_position, trans.y_position, trans.z_position, &screenX, &screenY, TRUE)) {
            rl_frontDrawTarget(player, screenX, screenY, &trans, distance);
        }
    }
    if (cameraNo != player->playerIndex) {
        camSetNo(cameraNo);
        if (ratio > 0.0f) {
            camSetView(&frontgfx, &frontmtx);
        }
    }
}

void frontDrawTarget(TargetPlayer *player, s16 x, s16 y, ObjectTransform *trans, f32 distance) {
    MultiCharacter *character;
    Reticle *reticle;
    s32 maxCharge;
    s32 i;
    f32 charge;
    u8 text[12];
    s32 type;
    ReticleLine *line;
    s32 lineCount;
    s32 onTarget;
    u8 window;
    u16 textX;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    reticle = &gReticles[character->unk70];
    line = reticle->lines;
    maxCharge = controlGetMaxCharge(character, character->unk70);
    window = player->playerIndex;
    lineCount = reticle->lineCount;
    onTarget = player->onTarget;
    switch (reticle - gReticles) {
        case 5:
            fxInttostr(text, distance * DISTANCE_SCALE, 1);
            textX = x + 20;
            fxTinyPrint(textX, y - 16, text);
            fxInttostr(text, player->unk1D0 * ANGLE_SCALE, 1);
            fxTinyPrint(textX, y - 8, text);
            break;
        case 1:
            if (onTarget) {
                textX = x + 27;
                fxTinyPrint(textX, y - 15, (u8 *) "####");
                fxTinyPrint(textX, y - 8, (u8 *) "LOCK");
            } else {
                fxInttostr(text, distance * DISTANCE_SCALE, 1);
                textX = x + 27;
                fxTinyPrint(textX, y - 15, text);
                fxInttostr(text, player->unk1D0 * ANGLE_SCALE, 1);
                fxTinyPrint(textX, y - 8, text);
            }
            break;
        case 3:
            charge = (f32) (player->charge - CHARGE_START) / ((f32) maxCharge - 32.0f);
            i = (5.0f * charge);
            while (i-- > 0) {
                gWeapon3Lines[i].type |= RETICLE_FLAG_20;
            }
            break;
        case 6:
            charge = (f32) player->charge / (f32) maxCharge;
            i = (5.0f - (5.0f * charge));
            while (i-- > 0) {
                gWeapon6Lines[i].type &= ~RETICLE_FLAG_20;
            }
            break;
        case 4:
            charge = (f32) player->charge / (f32) maxCharge;
            i = (5.0f - (5.0f * charge));
            while (i-- > 0) {
                gWeapon4Lines[i].type &= ~RETICLE_FLAG_20;
            }
            break;
        case 11:
            charge = ((player->charge - CHARGE_START) >> 4) * 100.0f;
            fxInttostr(text, charge, 1);
            fxTinyPrint(x + 20, y - 16, text);
            break;
        case 7:
            charge = ((player->zoom - 1.0f) * 225.0f) + 100.0f;
            fxInttostr(text, charge, 1);
            fxTinyPrint(32, y - 8, text);
            break;
    }
    while (lineCount--) {
        if ((line->onTargetOnly && !onTarget) || (line->offTargetOnly && onTarget)) {
            line++;
            continue;
        }
        type = line->type;
        if (line->highlight && onTarget) {
            type += RETICLE_HIGHLIGHT;
        }
        if (line->mirror == MIRROR_SCREEN_X) {
            if (!multiPlayerGame) {
                fxDrawLineInWindow(line->x1, line->y1 + y, line->x2, line->y2 + y, type, window);
                fxDrawLineInWindow(SCREEN_WIDTH - line->x2, line->y1 + y, SCREEN_WIDTH - line->x1, line->y2 + y, type,
                                   window);
            }
        } else if (line->mirror == MIRROR_SCREEN_Y) {
            if (!multiPlayerGame) {
                fxDrawLineInWindow(line->x1 + x, line->y1, line->x2 + x, line->y2, type, window);
                fxDrawLineInWindow(line->x1 + x, SCREEN_HEIGHT - line->y2, line->x2 + x, SCREEN_HEIGHT - line->y1, type,
                                   window);
            }
        } else {
            fxDrawLineInWindow(x + line->x1, y + line->y1, x + line->x2, y + line->y2, type, window);
            switch (line->mirror) {
                case MIRROR_X:
                    fxDrawLineInWindow(x - line->x1, y + line->y1, x - line->x2, y + line->y2, type | RETICLE_MIRRORED,
                                       window);
                    break;
                case MIRROR_Y:
                    fxDrawLineInWindow(x + line->x1, y - line->y1, x + line->x2, y - line->y2, type, window);
                    break;
                case MIRROR_XY:
                    fxDrawLineInWindow(x - line->x1, y - line->y1, x - line->x2, y - line->y2, type | RETICLE_MIRRORED,
                                       window);
                    break;
                case MIRROR_QUARTERS:
                    fxDrawLineInWindow(x - line->x1, y - line->y1, x - line->x2, y - line->y2, type | RETICLE_MIRRORED,
                                       window);
                    fxDrawLineInWindow(x - line->y1, y + line->x1, x - line->y2, y + line->x2, type | RETICLE_MIRRORED,
                                       window);
                    fxDrawLineInWindow(x + line->y1, y - line->x1, x + line->y2, y - line->x2, type, window);
                    break;
            }
        }
        line++;
    }
    switch (reticle - gReticles) {
        case 3:
            i = (5.0f * charge);
            while (i-- > 0) {
                gWeapon3Lines[i].type &= ~RETICLE_FLAG_20;
            }
            break;
        case 6:
            i = (5.0f - (5.0f * charge));
            while (i-- > 0) {
                gWeapon6Lines[i].type |= RETICLE_FLAG_20;
            }
            break;
        case 4:
            i = (5.0f - (5.0f * charge));
            while (i-- > 0) {
                gWeapon4Lines[i].type |= RETICLE_FLAG_20;
            }
            break;
    }
    if (reticle->marker == MARKER_ROTATED) {
        trans->rotation.z_rotation += 0x2000;
    }
    if (reticle->marker != MARKER_NONE) {
        camPushModelMtx(&frontgfx, &frontmtx, trans, 1.0f, 0.0f);
        {
            Gfx *gfx;

            if (!onTarget) {
                frontCommand(gfx, _SHIFTL(G_SETPRIMCOLOR, 24, 8), reticle->colour);
            } else {
                frontCommand(gfx, _SHIFTL(G_SETPRIMCOLOR, 24, 8), reticle->onTargetColour);
            }
        }
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gMarkerVertices), 12, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gMarkerTriangles), 4, TRIN_DISABLE_TEXTURE);
        camPopModelMtx(&frontgfx);
    }
    if (reticle->marker == MARKER_ROTATED) {
        trans->rotation.z_rotation -= 0x2000;
    }
}
