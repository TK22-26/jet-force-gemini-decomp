// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathSin rl_mathSin
#define fxMakeConeTextureCoords rl_fxMakeConeTextureCoords
#define fxMakeConeLength rl_fxMakeConeLength
#define controlDkeys rl_controlDkeys
#define controlKeys rl_controlKeys
#define controlXjoy rl_controlXjoy
#define controlYjoy rl_controlYjoy
#define controlReadJoypad rl_controlReadJoypad
#define dAngle rl_dAngle
#define cameraTopDown rl_cameraTopDown
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Powerf rl_Powerf
#define objSetupObject rl_objSetupObject
#define objMoveXYZ rl_objMoveXYZ
#define amSndPlay rl_amSndPlay
#define levelGetLevel rl_levelGetLevel
#define camSetNo rl_camSetNo

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "level.h"
#include "math/math.h"
#include "objects.h"

#define SHIP_CONE_COUNT 2

// Start of the cone in fx.c, up to its length.
typedef struct ShipCone {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ s16 length;
} ShipCone;

/* Size: 0x0C bytes */
typedef struct ShipWeapon {
    /* 0x00 */ u8 reloadTime;
    /* 0x01 */ u8 damage;
    /* 0x02 */ u8 autoFire;
    /* 0x04 */ s16 life;
    /* 0x06 */ s16 objectID;
    /* 0x08 */ f32 speed;
} ShipWeapon;

/* Size: 0x20 bytes */
typedef struct ShipScore {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} ShipScore;

/* Size: 0x10 bytes */
typedef struct ShipUnk94C {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} ShipUnk94C;

/* Size: 0x24 bytes */
typedef struct ShipShotEntry {
    /* 0x00 */ s16 objectID; // Same start as LevelObjectEntryCommon.
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 life;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ s8 unk10;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ u8 unk12; // Not set here.
    /* 0x13 */ s8 unk13;
    /* 0x14 */ f32 speed;
    /* 0x18 */ Object *owner;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} ShipShotEntry;

// View of the player data with the fields used by the ship.
typedef struct ShipPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ u8 pad1[0x149];
    /* 0x14A */ s8 throttle;
    /* 0x14B */ u8 pad14B[0xF5];
    /* 0x240 */ s16 tiltList[5];
    /* 0x24A */ u8 pad24A[0xFA];
    /* 0x344 */ s8 reloadTimer;
    /* 0x345 */ u8 weapon;
    /* 0x346 */ s16 turnSpeed;
    /* 0x348 */ s16 tilt;
    /* 0x34A */ s16 bank;
    /* 0x34C */ f32 speed;
    /* 0x350 */ f32 handling;
    /* 0x354 */ u8 pad354[0x244];
    /* 0x598 */ ShipCone *cones[SHIP_CONE_COUNT];
    /* 0x5A0 */ u8 pad5A0[0x8];
    /* 0x5A8 */ s8 coneAngles[SHIP_CONE_COUNT];
    /* 0x5AA */ u8 pad5AA[0x2];
    /* 0x5AC */ u8 coneIntensities[SHIP_CONE_COUNT];
} ShipPlayer;

// View of LevelHeader with the vertical speed used here.
typedef struct ShipLevel {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 unk28;
} ShipLevel;

ShipWeapon gShipWeapons[1] = {
    { 10, 3, TRUE, 10, 80, 12.0f },
};

// The code in this overlay does not use the next two tables.
ShipScore gShipScores[13] = {
    { 500, -250, -250, "Player hit (soft)" },
    { 1000, -500, -500, "Player hit (normal)" },
    { 2000, -1000, -1000, "Player hit (hard)" },
    { 400, 0, -32718, "Player Fired" },
    { 800, 0, -32668, "Player Threw Grenade" },
    { 0, 250, -32718, "Enemy hit (soft)" },
    { 0, 500, -32668, "Enemy hit (normal)" },
    { 0, 1000, -32568, "Enemy hit (hard)" },
    { 0, 1500, -32368, "Killed Enemy" },
    { -4000, 0, 2000, "Player Saved a Bear" },
    { 2000, -1000, -1000, "Player hit a Bear" },
    { 4000, -2000, -2000, "Player Killed a Bear" },
    { 1000, 0, -500, "Enemy killed a Bear" },
};

ShipUnk94C gShipUnk94C[19] = {
    { 0.004f, 0.8f, 0, 0 },
    { 0.007f, 0.85f, 0, 0 },
    { 0.01f, 0.85f, 0, 0 },
    { 0.004f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },
    { 0.004f, 0.5f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.84f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 },
};

s32 mathSin(s16 angle);
void fxMakeConeTextureCoords(ShipCone *cone, s16 angle);
void fxMakeConeLength(ShipCone *cone, s16 length, s32 intensity);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void cameraTopDown(Object *obj, ShipPlayer *player, f32 updateRate);

void shipUpdateCones(ShipPlayer *player, s32 updateRate) {
    s32 i;
    s32 intensity;
    s32 length;
    ShipCone *cone;

    for (i = 0; i < SHIP_CONE_COUNT; i++) {
        cone = player->cones[i];
        if (cone != NULL) {
            intensity = player->coneIntensities[i];
            if (player->throttle != 0) {
                intensity += updateRate * 16;
                if (intensity > 255) {
                    intensity = 255;
                }
            } else {
                intensity -= updateRate * 8;
                if (intensity < 128) {
                    intensity = 128;
                }
            }
            player->coneIntensities[i] = intensity;
            player->coneAngles[i] += updateRate * 16;
            length = cone->length;
            length += (cone->length * mathSin(player->coneAngles[i] << 8)) >> 20;
            length = (length * intensity) >> 8;
            fxMakeConeTextureCoords(cone, player->coneAngles[i] << 8);
            fxMakeConeLength(cone, length, player->coneIntensities[i]);
        }
    }
}

void shipUpdateWeapon(Object *obj, ShipPlayer *player, s32 updateRate) {
    ShipShotEntry shot;
    ShipWeapon *weapon;

    weapon = &gShipWeapons[player->weapon];
    if (player->reloadTimer > 0) {
        player->reloadTimer -= updateRate;
    }
    if ((controlDkeys & Z_TRIG) || ((controlKeys & Z_TRIG) && player->reloadTimer <= 0 && weapon->autoFire)) {
        shot.objectID = weapon->objectID;
        shot.size = sizeof(ShipShotEntry);
        shot.unk3 = 0;
        shot.x = obj->segment.trans.x_position + (Sinf(obj->segment.trans.rotation.x + 0x8000) * -32.0f);
        shot.y = obj->segment.trans.y_position;
        shot.z =obj->segment.trans.z_position + (Cosf(obj->segment.trans.rotation.x + 0x8000) * -32.0f);
        shot.damage = weapon->damage;
        shot.life = weapon->life;
        shot.yaw = obj->segment.trans.rotation.x + 0x8000;
        shot.pitch = 0;
        shot.unk10 = 0;
        shot.unk11 = 0;
        shot.speed = player->speed + weapon->speed;
        shot.owner = obj;
        shot.unk1C = 0;
        shot.unk20 = 0;
        shot.unk13 = -1;
        objSetupObject((LevelObjectEntryCommon *) &shot, OBJECT_SPAWN_UNK01);
        amSndPlay(3, NULL);
        player->reloadTimer = weapon->reloadTime;
    }
}

void shipControl(Object *obj, s32 updateRate) {
    ShipPlayer *player;
    f32 targetHandling;
    f32 targetSpeed;
    f32 rate;
    s16 i;
    s16 target;
    s32 pad1;
    s32 pad2;
    ShipLevel *level;

    player = (ShipPlayer *) obj->racer;
    rate = updateRate;
    controlReadJoypad(player->playerIndex);
    targetHandling = (controlKeys & R_TRIG) ? 1.5f : 1.0f;
    for (i = updateRate; i > 0; i--) {
        player->handling += (targetHandling - player->handling) * 0.1f;
    }
    target = (-controlXjoy << 16) / 6300;
    i = updateRate;
    while (i > 0) {
        player->turnSpeed += (target - player->turnSpeed) >> 4;
        i--;
    }
    if (((target - player->turnSpeed) >> 4) == 0) {
        player->turnSpeed = target;
    }
    obj->segment.trans.rotation.x += (s32) (player->turnSpeed * rate * player->handling);
    target = (-controlXjoy * 5120) / 70;
    i = updateRate;
    while (i > 0) {
        player->bank += (target - player->bank) >> 4;
        i--;
    }
    if (((target - player->bank) >> 4) == 0) {
        player->bank = target;
    }
    obj->segment.trans.rotation.z = player->bank * player->handling;
    targetSpeed = 14.0f;
    if (controlYjoy < -63) {
        player->throttle = -127;
    } else if (controlYjoy >= 64) {
        player->throttle = 127;
    } else {
        player->throttle = controlYjoy * 2;
    }
    if (controlYjoy > 0) {
        targetSpeed += (controlYjoy * 7.0f) / 70.0f;
    } else if (controlYjoy < 0) {
        targetSpeed += (controlYjoy * 7.0f) / 70.0f;
    }
    for (i = updateRate; i > 0; i--) {
        player->speed += (targetSpeed - player->speed) * 0.1f;
    }
    obj->segment.unk1C = Sinf(obj->segment.trans.rotation.x + 0x8000) * -player->speed;
    level = (ShipLevel *) levelGetLevel();
    obj->segment.unk20 = level->unk28;
    obj->segment.unk24 = Cosf(obj->segment.trans.rotation.x + 0x8000) * -player->speed;
    obj->segment.trans.y_position = 0.0f;
    objMoveXYZ(obj, obj->segment.unk1C * rate, obj->segment.unk20 * rate, obj->segment.unk24 * rate);
    shipUpdateWeapon(obj, player, updateRate);
    player->tilt = dAngle(player->tilt, (player->throttle << 7) - 0x4000, 1.0f - Powerf(0.9f, updateRate));
    player->tiltList[0] = 6;
    player->tiltList[1] = player->tilt;
    player->tiltList[2] = 12;
    player->tiltList[3] = player->tilt;
    player->tiltList[4] = 0x1000;
    shipUpdateCones(player, updateRate);
    camSetNo(player->playerIndex);
    cameraTopDown(obj, player, rate);
}
