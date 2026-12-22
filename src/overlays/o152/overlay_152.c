// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathRnd rl_mathRnd
#define mathDiffAngle rl_mathDiffAngle
#define Arctanf rl_Arctanf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define camGetProjZ rl_camGetProjZ
#define camDoSpriteDirect rl_camDoSpriteDirect
#define objGetPlayerNo rl_objGetPlayerNo
#define iDeltaTime rl_iDeltaTime

#include "camera.h"
#include "common.h"
#include "math/math.h"
#include "structs.h"

#define TENTACLE_COUNT 5
#define TENTACLE_JOINTS 8
#define WAVE_TIME_END 0xFFFF
#define SQUARE(x) ((x) * (x))

typedef enum WaterBossState {
    WATERBOSS_WAVE = 1, // Wave the tentacles about.
    WATERBOSS_BLEND,    // Move between waving and pushing.
    WATERBOSS_PUSH      // Reach towards the player.
} WaterBossState;

typedef struct TentacleJoint {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 scale;
} TentacleJoint;

typedef struct Tentacle {
    /* 0x00 */ TentacleJoint joints[TENTACLE_JOINTS];
    /* 0x80 */ s32 unk80;
    /* 0x84 */ s16 phase;
    /* 0x86 */ s16 phaseSpeed;
    /* 0x88 */ s16 yaw;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ s16 unk8C;
} Tentacle;

typedef struct JointDepth {
    /* 0x00 */ f32 depth;
    /* 0x04 */ u8 tentacle;
    /* 0x05 */ u8 joint;
} JointDepth;

typedef struct WaterBoss {
    /* 0x000 */ Tentacle tentacles[TENTACLE_COUNT];
    /* 0x2D0 */ JointDepth order[TENTACLE_COUNT * TENTACLE_JOINTS];
    /* 0x410 */ s32 waveTime;
    /* 0x414 */ u16 waveSpeed;
    /* 0x416 */ s16 pulse;
    /* 0x418 */ s16 yaw;
    /* 0x41A */ s16 startYaw;
    /* 0x41C */ s16 targetYaw;
    /* 0x41E */ s16 unk41E;
    /* 0x420 */ s16 state;
    /* 0x422 */ s16 blend;
    /* 0x424 */ s16 blendSpeed;
} WaterBoss;

// The parts of the object data that this overlay reads.
typedef struct WaterBossData {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ Object *owner;
    /* 0x28 */ u8 pad28[0xA4 - 0x28];
    /* 0xA4 */ u16 hitMask; // One bit for each tentacle
    /* 0xA8 */ WaterBoss *boss;
} WaterBossData;

typedef struct WaterBossOwnerData {
    /* 0x00 */ u8 pad0[2];
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 pad3[0x1B - 3];
    /* 0x1B */ s8 facing;
} WaterBossOwnerData;

typedef struct JointHitSphere {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ Vec3f position;
    /* 0x18 */ Vec3f previous;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ u8 pad2C[8];
} JointHitSphere;

WaterBoss gWaterBoss;
f32 gWaterBossScale;
f32 gWaterBossDistance;
Object *gWaterBossPlayer;

extern s32 iDeltaTime;
extern Object *objGetPlayerNo(s32 playerNo);
extern f32 rl_sqrtf(f32 value);
extern f32 camGetProjZ(f32 x, f32 y, f32 z);
extern void camDoSpriteDirect(Gfx **dList, Mtx **mtx, Vertex **vtx, Sprite *sprite, s16 x, s16 y, s16 z, s16 angle,
                              f32 scale, f32 frame, s32 flags, u8 opacity);
// These exported functions are called through the import table.
extern f32 rl_SmoothValue(s16 from, s16 to, u16 time);
extern void rl_GetWaveAboutPosition(Object *obj, Tentacle *tentacle, s32 joint, f32 *x, f32 *y, f32 *z);
extern void rl_GetPushPosition(Object *obj, Tentacle *tentacle, s32 joint, f32 *x, f32 *y, f32 *z);

void GetWaveAboutPosition(Object *obj, Tentacle *tentacle, s32 joint, f32 *x, f32 *y, f32 *z) {
    f32 distance;
    s16 pitch;
    s32 time;

    time = gWaterBoss.waveTime - (joint * 1800);
    if (time < 0) {
        time = 0;
    }
    if (time > WAVE_TIME_END) {
        time = WAVE_TIME_END;
    }
    tentacle->yaw = rl_SmoothValue(gWaterBoss.startYaw, gWaterBoss.targetYaw, time);
    tentacle->yaw += (tentacle - gWaterBoss.tentacles) * 0x3333;
    pitch = (Sinf(tentacle->phase + (joint * -4423)) * 2000.0f) + 5900.0f;
    distance = (joint * 90) * gWaterBossScale;
    *x = (Cosf(pitch) * Sinf(tentacle->yaw) * distance) + obj->segment.trans.x_position;
    *y = (Sinf(pitch) * distance) + obj->segment.trans.y_position;
    *z = (Cosf(pitch) * Cosf(tentacle->yaw) * distance) + obj->segment.trans.z_position;
}

void GetPushPosition(Object *obj, Tentacle *tentacle, s32 joint, f32 *x, f32 *y, f32 *z) {
    WaterBossData *data;
    WaterBossOwnerData *ownerData;
    s16 facing;
    f32 maxDistance;
    s16 yaw;
    s16 pitch;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    UNUSED s32 pad;

    data = (WaterBossData *) obj->racer;
    ownerData = (WaterBossOwnerData *) data->owner->racer;
    facing = ownerData->facing << 8;
    dx = (Sinf(facing + 0x4000) * 0) +
         (gWaterBossPlayer->segment.trans.x_position - obj->segment.trans.x_position);
    dy = gWaterBossPlayer->segment.trans.y_position - obj->segment.trans.y_position;
    dz = (Cosf(facing + 0x4000) * 0) +
         (gWaterBossPlayer->segment.trans.z_position - obj->segment.trans.z_position);
    yaw = Arctanf(dx, dz);
    distance = (dx * dx) + (dz * dz);
    pitch = Arctanf(dy, rl_sqrtf(distance));
    distance = rl_sqrtf((dy * dy) + distance);
    maxDistance = 720.0f * gWaterBossScale;
    if (distance > maxDistance) {
        distance = maxDistance;
    }
    dx = Cosf(pitch) * Sinf(yaw) * distance;
    dy = Sinf(pitch) * distance;
    dz = Cosf(pitch) * Cosf(yaw) * distance;
    distance = (tentacle - gWaterBoss.tentacles) - 2;
    dx += Sinf(facing) * distance * 56.0f;
    dz += Cosf(facing) * distance * 56.0f;
    distance = (f32) joint / TENTACLE_JOINTS;
    *x = obj->segment.trans.x_position + (dx * distance);
    *y = obj->segment.trans.y_position + (dy * distance);
    *z = obj->segment.trans.z_position + (dz * distance);
}

void BTSBWaterBoss(Object *obj) {
    s32 joint;
    s16 yaw;
    f32 blend;
    s32 time;
    WaterBoss *boss;
    s32 i;
    TentacleJoint *point;
    Tentacle *tentacle;
    f32 waveX;
    f32 waveY;
    f32 waveZ;
    f32 pushX;
    f32 pushY;
    f32 pushZ;
    JointHitSphere *sphere;
    WaterBossData *data;

    data = (WaterBossData *) obj->racer;
    boss = data->boss;
    sphere = (JointHitSphere *) obj->unk4C->unk40;
    if (boss == NULL) {
        data->boss = &gWaterBoss;
        gWaterBossScale = ((WaterBossOwnerData *) data->owner->racer)->size / 142.0f;
        gWaterBossPlayer = objGetPlayerNo(0);
        yaw = Arctanf(gWaterBossPlayer->segment.trans.x_position - obj->segment.trans.x_position,
                      gWaterBossPlayer->segment.trans.z_position - obj->segment.trans.z_position);
        gWaterBoss.pulse = 0;
        gWaterBoss.waveTime = 0;
        gWaterBoss.waveSpeed = 375;
        gWaterBoss.yaw = (u16) yaw;
        gWaterBoss.startYaw = (u16) yaw;
        gWaterBoss.targetYaw = (u16) yaw;
        gWaterBoss.state = WATERBOSS_WAVE;
        gWaterBoss.blend = 0;
        gWaterBoss.blendSpeed = 0;
        tentacle = gWaterBoss.tentacles;
        i = TENTACLE_COUNT;
        while (i--) {
            tentacle->unk80 = 0;
            tentacle->phase = mathRnd(0, 0xFFFF);
            tentacle->phaseSpeed = mathRnd(275, 500);
            tentacle->yaw = yaw;
            tentacle->unk8A = yaw;
            tentacle->unk8C = yaw;
            tentacle++;
        }
    }
    gWaterBossDistance = rl_sqrtf(SQUARE(gWaterBossPlayer->segment.trans.x_position - obj->segment.trans.x_position) +
                                  SQUARE(gWaterBossPlayer->segment.trans.z_position - obj->segment.trans.z_position));
    switch (gWaterBoss.state) {
        case WATERBOSS_WAVE:
            if (gWaterBossDistance < 1500.0f * gWaterBossScale) {
                gWaterBoss.state = WATERBOSS_BLEND;
                gWaterBoss.blend = 0;
                gWaterBoss.blendSpeed = 2;
            }
            break;
        case WATERBOSS_PUSH:
            if (gWaterBossDistance > 2000.0f * gWaterBossScale) {
                gWaterBoss.state = WATERBOSS_BLEND;
                gWaterBoss.blend = 128;
                gWaterBoss.blendSpeed = -1;
            }
            break;
    }
    gWaterBoss.pulse -= iDeltaTime * 522;
    if (gWaterBoss.waveTime < WAVE_TIME_END) {
        time = gWaterBoss.waveTime;
    } else {
        time = WAVE_TIME_END;
    }
    gWaterBoss.yaw = rl_SmoothValue(gWaterBoss.startYaw, gWaterBoss.targetYaw, time);
    gWaterBoss.waveTime += gWaterBoss.waveSpeed * iDeltaTime;
    if ((gWaterBoss.waveSpeed * iDeltaTime) + gWaterBoss.waveTime > 100000) {
        gWaterBoss.startYaw = gWaterBoss.yaw;
        gWaterBoss.targetYaw = mathRnd(0, 0xFFFF);
        gWaterBoss.waveTime = 0;
    }
    gWaterBoss.blend += gWaterBoss.blendSpeed * iDeltaTime;
    if (gWaterBoss.blend >= 128) {
        gWaterBoss.state = WATERBOSS_PUSH;
    } else if (gWaterBoss.blend <= 0) {
        gWaterBoss.state = WATERBOSS_WAVE;
    }
    tentacle = gWaterBoss.tentacles;
    i = TENTACLE_COUNT;
    while (i--) {
        tentacle->phase += tentacle->phaseSpeed * iDeltaTime;
        point = tentacle->joints;
        joint = TENTACLE_JOINTS;
        switch (gWaterBoss.state) {
            case WATERBOSS_WAVE:
                while (joint--) {
                    rl_GetWaveAboutPosition(obj, tentacle, TENTACLE_JOINTS - joint, &waveX, &waveY, &waveZ);
                    point->x = waveX;
                    point->y = waveY;
                    point->z = waveZ;
                    point++;
                }
                break;
            case WATERBOSS_BLEND:
                while (joint--) {
                    blend = (Cosf((gWaterBoss.blend << 8) + 0x8000) + 1.0f) * 0.5f;

                    rl_GetWaveAboutPosition(obj, tentacle, TENTACLE_JOINTS - joint, &waveX, &waveY, &waveZ);
                    rl_GetPushPosition(obj, tentacle, TENTACLE_JOINTS - joint, &pushX, &pushY, &pushZ);
                    point->x = ((pushX - waveX) * blend) + waveX;
                    point->y = ((pushY - waveY) * blend) + waveY;
                    point->z = ((pushZ - waveZ) * blend) + waveZ;
                    point++;
                }
                break;
            case WATERBOSS_PUSH:
                while (joint--) {
                    rl_GetPushPosition(obj, tentacle, TENTACLE_JOINTS - joint, &waveX, &waveY, &waveZ);
                    point->x = waveX;
                    point->y = waveY;
                    point->z = waveZ;
                    point++;
                }
                break;
        }
        joint = TENTACLE_JOINTS;
        while (joint--) {
            point = &tentacle->joints[joint];
            point->scale = ((Sinf(gWaterBoss.pulse - (joint * 8741) + 8) / 2.33f) + 3.19f) * gWaterBossScale;
            sphere->previous.x = sphere->position.x;
            sphere->previous.y = sphere->position.y;
            sphere->previous.z = sphere->position.z;
            sphere->position.x = point->x;
            sphere->position.y = point->y;
            sphere->position.z = point->z;
            sphere->radius = point->scale * 25.0f;
            sphere->unk28 = point->scale * 25.0f;
            sphere++;
        }
        tentacle++;
    }
}

void WaterBossDrawSprites(Object *obj, Gfx **dList, Mtx **mtx, Vertex **vtx, Sprite *sprite, s32 flags, u8 opacity,
                          s32 drawHit) {
    s32 i;
    s32 j;
    s32 count;
    s32 swapped;
    s32 tempIndex;
    f32 tempDepth;
    WaterBossData *data;
    JointDepth *entry;
    TentacleJoint *point;
    WaterBoss *boss;

    data = (WaterBossData *) obj->racer;
    boss = data->boss;
    if (boss != NULL) {
        count = 0;
        entry = gWaterBoss.order;
        for (i = 0; i < TENTACLE_COUNT; i++) {
            point = gWaterBoss.tentacles[i].joints;
            for (j = 0; j < TENTACLE_JOINTS; j++) {
                if ((data->hitMask & (1 << i)) ? drawHit : !drawHit) {
                    entry->depth = -camGetProjZ(point->x, point->y, point->z);
                    entry->tentacle = i;
                    entry->joint = j;
                    entry++;
                    count++;
                }
                point++;
            }
        }
        if (count != 0) {
            do {
                swapped = FALSE;
                entry = gWaterBoss.order;
                j = count - 1;
                while (j-- > 0) {
                    if (entry[0].depth < entry[1].depth) {
                        tempDepth = entry[0].depth;
                        entry[0].depth = entry[1].depth;
                        entry[1].depth = tempDepth;
                        tempIndex = entry[0].tentacle;
                        entry[0].tentacle = entry[1].tentacle;
                        entry[1].tentacle = tempIndex;
                        tempIndex = entry[0].joint;
                        entry[0].joint = entry[1].joint;
                        entry[1].joint = tempIndex;
                        swapped = TRUE;
                    }
                    entry++;
                }
            } while (swapped);
            entry = gWaterBoss.order;
            j = count;
            while (j--) {
                point = &gWaterBoss.tentacles[entry->tentacle].joints[entry->joint];
                camDoSpriteDirect(dList, mtx, vtx, sprite, point->x, point->y, point->z, 0, point->scale, 0.0f, flags,
                                  opacity);
                entry++;
            }
        }
    }
}

f32 SmoothValue(s16 from, s16 to, u16 time) {
    s16 difference;

    difference = mathDiffAngle(from, to);
    return ((Sinf((time >> 1) + 0xC000) + 1.0f) * 0.5f * difference) + from;
}
