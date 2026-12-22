// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetGameFlag rl_mainGetGameFlag
#define hitInitObjectHit rl_hitInitObjectHit
#define mathRnd rl_mathRnd
#define fxAllocateCone rl_fxAllocateCone
#define objFreeObject rl_objFreeObject
#define dayfactor rl_dayfactor
#define chargeEffectCreate rl_chargeEffectCreate
#define objSetupObject rl_objSetupObject
#define hitPlayer rl_hitPlayer
#define trackGetHeights rl_trackGetHeights
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mathDiffAngle rl_mathDiffAngle
#define objMoveXYZ rl_objMoveXYZ
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define camDistance rl_camDistance
#define camStartShake rl_camStartShake
#define amSndPlayXYZ rl_amSndPlayXYZ
#define pointListRPY rl_pointListRPY
#define objGetObjList rl_objGetObjList
#define amSndPlay rl_amSndPlay
#define sqrtf rl_sqrtf
#define chargeEffectSetPower rl_chargeEffectSetPower
#define chargeEffectUpdate rl_chargeEffectUpdate
#define amTuneStop rl_amTuneStop
#define amTunePlay rl_amTunePlay
#define dayStopAtNoon rl_dayStopAtNoon
#define mainGetNextCharacter rl_mainGetNextCharacter
#define frontGetMode rl_frontGetMode
#define mainChangeLevel rl_mainChangeLevel
#define amTuneSetFade rl_amTuneSetFade
#define objAnimSetFrame rl_objAnimSetFrame
#define mathSin rl_mathSin
#define fxMakeConeTextureCoords rl_fxMakeConeTextureCoords
#define fxMakeConeLength rl_fxMakeConeLength
#define amSndSetPitchXYZ rl_amSndSetPitchXYZ
#define amSndStopXYZ rl_amSndStopXYZ
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define mathMtxXFMF rl_mathMtxXFMF
#define camPushFloatModelMtx rl_camPushFloatModelMtx
#define fxDrawCone rl_fxDrawCone
#define camRestoreModelMtx rl_camRestoreModelMtx
#define chargeEffectDraw rl_chargeEffectDraw
#define fxFreeCone rl_fxFreeCone
#define chargeEffectFree rl_chargeEffectFree
#define texAnimateSprite rl_texAnimateSprite
#define partUpdateTriggers rl_partUpdateTriggers
#define mathOneFloatPY rl_mathOneFloatPY

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "objects.h"

#define OBJECT_TANK_ENERGY 0x1DB
#define OBJECT_TANK_LANDING 0x13B
#define OBJECT_HOOVERGEM 0x311
#define BEHAVIOR_HOOVERGEM 0x86

#define SOUND_GEM_COLLECT 0x16E
#define SOUND_TANK_TURN 0x1D3
#define SOUND_TANK_LAND 0x1D4
#define SOUND_TANK_THRUST 0x1D5
#define SOUND_TANK_ENERGY 0x1D6

#ifdef VERSION_pal
#define TANK_FPS 50
#else
#define TANK_FPS 60
#endif
#define TANK_ENERGY_MAX (100 * TANK_FPS)

typedef enum HoovertankState {
    TANK_START,
    TANK_HOOVER,
    TANK_LIFT,
    TANK_UNK3,
    TANK_FINISHED,
    TANK_REMOVED
} HoovertankState;

/* Controls the tank gives itself. */
#define TANK_FORWARD 1
#define TANK_UP 2
#define TANK_HOLD 4

/* Cone of light or flame. Allocated by fxAllocateCone. */
typedef struct Cone {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ s16 length;
} Cone;

typedef struct ChargeEffect ChargeEffect;

/* Particle state at Object + 0x7C. */
typedef struct HoovergemParticle {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 pad1[0x1F];
    /* 0x20 */ Object *owner;
} HoovergemParticle;

/* State at Object + 0x68. */
typedef struct Hoovertank {
    /* 0x00 */ u8 state;
    /* 0x01 */ u8 controls;
    /* 0x02 */ s16 energy;
    /* 0x04 */ Vec3f nozzle;
    /* 0x10 */ Vec3f direction;
    /* 0x1C */ ChargeEffect *effect;
    /* 0x20 */ f32 power;
    /* 0x24 */ Object *energyObj;
    /* 0x28 */ s16 shownEnergy;
    /* 0x2A */ s16 endTimer;
    /* 0x2C */ f32 speed;
    /* 0x30 */ f32 lift;
    /* 0x34 */ u8 landed;
    /* 0x35 */ s8 turnSpeed;
    /* 0x36 */ u8 controlTimer;
    /* 0x37 */ u8 tooHigh;
    /* 0x38 */ s16 thrust;
    /* 0x3A */ u8 flicker[2];
    /* 0x3C */ Cone *cones[2];
    /* 0x44 */ SoundMask *energySound;
    /* 0x48 */ SoundMask *turnSound;
    /* 0x4C */ SoundMask *thrustSound;
} Hoovertank;

typedef struct HoovertankEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 scale; // 20 = 1.0f
} HoovertankEntry;

typedef struct HoovergemEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 life; // Tenths of a second
} HoovergemEntry;

typedef struct LandingEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ f32 unk10;
} LandingEntry;

/* Size: 0x14 bytes */
typedef struct TrackHeight {
    /* 0x00 */ f32 y;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ s32 batchFlags;
} TrackHeight;

/* Size: 0x28 bytes */
typedef struct TrackIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ Vec3f edgeNormal;
    /* 0x1C */ f32 distanceSquared;
    /* 0x20 */ s32 batchFlags;
    /* 0x24 */ u8 surfaceType;
    /* 0x25 */ u8 hitFlags; // 1 = nearest, 2 = floor, 4 = wall, 8 = ceiling, 0x80 = gave up
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

#define OBJ_TANK(obj) ((Hoovertank *) (obj)->racer)
#define OBJ_PARTICLE(obj) ((HoovergemParticle *) (obj)->unk7C)
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_GEM_ALPHA(obj) (*(s32 *) &(obj)->pad8C[0])

extern s32 dayfactor;

s32 mainGetGameFlag(s32 flag);
s32 mainGetNextCharacter(void);
void mainChangeLevel(s32 levelId, s32 character, s32 arg2, s32 mode, s32 arg4, s32 arg5);
s32 frontGetMode(void);
void amTuneSetFade(f32 fade, u8 volume);
void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY, Object **players);
s32 trackGetHeights(f32 x, f32 z, s32 ignoreFlags, TrackHeight ***heights);
s32 trackMakePolylist(s32 count, Vec3f *start, Vec3f *end, f32 *radius, u32 flags, s32 arg5, s32 arg6);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 objAnimSetFrame(Object *obj, f32 frame);
void objFreeObject(Object *obj);
f32 camDistance(f32 x, f32 y, f32 z);
void camStartShake(s32 camNo, f32 attack, f32 sustain, f32 decay, s32 magnitude);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix matrix);
void camRestoreModelMtx(Gfx **dList);
s32 mathSin(s16 angle);
Cone *fxAllocateCone(s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length, s32 numSides, s32 textureId,
                     s32 outerTextureId);
void fxFreeCone(Cone *cone);
void fxMakeConeTextureCoords(Cone *cone, s16 angle);
void fxMakeConeLength(Cone *cone, s16 length, s32 intensity);
void fxDrawCone(Gfx **dList, Cone *cone, s32 flags, u8 alpha);
ChargeEffect *chargeEffectCreate(s32 maxCount, s32 minSize, s32 maxSize, f32 angle, f32 radius);
void chargeEffectFree(ChargeEffect *effect);
void chargeEffectSetPower(ChargeEffect *effect, f32 power);
void chargeEffectUpdate(ChargeEffect *effect, s32 updateRate);
void chargeEffectDraw(Gfx **dList, Mtx **mtx, ChargeEffect *effect, Vec3s *rotation, Vec3f *position, Matrix parentMtx);
s32 texAnimateSprite(struct TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void partUpdateTriggers(Object *obj, s32 updateRate);
void dayStopAtNoon(void);

void hoovertankInit(Object *obj, HoovertankEntry *entry) {
    Hoovertank *tank;
    f32 x;
    f32 y;

    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = 0.0f;
    tank = OBJ_TANK(obj);
    obj->segment.trans.scale = entry->scale * 0.05f;
    if (mainGetGameFlag(0x59)) {
        tank->state = TANK_REMOVED;
    } else {
        tank->state = TANK_START;
    }
    tank->controls = 0;
    tank->energy = 0;
    tank->effect = NULL;
    tank->power = 0.0f;
    tank->energyObj = NULL;
    tank->shownEnergy = 0;
    tank->endTimer = 0;
    tank->turnSpeed = 0;
    tank->speed = 0.0f;
    tank->lift = 0.0f;
    tank->landed = TRUE;
    tank->controlTimer = 0;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    tank->thrust = 0;
    tank->flicker[0] = mathRnd(-0x80, 0x7F);
    x = 0.0f;
    y = 0.0f;
    tank->cones[0] = fxAllocateCone(x, y, obj->segment.trans.scale * -68.0f, 0, -0x4000, 18.0f, 75.0f, 0, 0x11, 0x12);
    tank->flicker[1] = mathRnd(-0x80, 0x7F);
    x = 0.0f;
    y = 0.0f;
    tank->cones[1] = fxAllocateCone(x, y, obj->segment.trans.scale * 70.0f, 0, -0x4000, 24.0f, 100.0f, 0, 0x11, 0x12);
    tank->energySound = NULL;
    tank->turnSound = NULL;
    tank->thrustSound = NULL;
}

void hoovertankControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 first;
    s32 last;
    f32 updateRateF;
    f32 temp;
    Vec3f start;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 force;
    f32 dot;
    f32 power;
    f32 radius;
    s32 angle;
    TrackIntersect intersect;
    HoovergemParticle *particle;
    Object *other;
    Object *energyObj;
    Object *players[8];
    Object **objList;
    s32 tilt;
    TrackHeight **heights;
    LevelObjectEntryCommon energyEntry;
    LandingEntry landingEntry;
    Hoovertank *tank;
    s32 length;
    Cone *cone;

    tank = OBJ_TANK(obj);
    if (tank->state == TANK_REMOVED) {
        objFreeObject(obj);
        dayfactor = 0;
        return;
    }
    if (tank->energy < TANK_ENERGY_MAX) {
        if (updateRate < tank->energy) {
            tank->energy -= updateRate;
        } else {
            tank->energy = 0;
        }
    }
    if (tank->effect == NULL) {
        tank->effect = chargeEffectCreate(128, 2, 4, 45.0f, 320.0f);
    }
    if (tank->energyObj == NULL) {
        energyEntry.objectID = OBJECT_TANK_ENERGY;
        energyEntry.size = sizeof(LevelObjectEntryCommon);
        energyEntry.flags = 0;
        energyEntry.x = 0;
        energyEntry.y = 0;
        energyEntry.z = 0;
        tank->energyObj = objSetupObject(&energyEntry, 1);
        if (tank->energyObj != NULL) {
            tank->energyObj->segment.unk3C = 0;
        }
    }
    start.x = obj->segment.trans.x_position;
    start.y = obj->segment.trans.y_position;
    start.z = obj->segment.trans.z_position;
    if (hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position, 450.0f, 1,
                  players) &&
        tank->state < TANK_UNK3) {
        tank->controls = TANK_UP;
        if (tank->state != TANK_LIFT) {
            tank->state = TANK_LIFT;
            tank->tooHigh = FALSE;
        }
    } else {
        tank->controls = 0;
    }
    switch (tank->state) {
        case TANK_START:
            tank->state = TANK_HOOVER;
            break;
        case TANK_HOOVER:
            if (tank->turnSpeed < 32) {
                tank->turnSpeed++;
            }
            obj->segment.trans.rotation.y_rotation += tank->turnSpeed * updateRate;
            break;
        case TANK_LIFT:
            if (tank->turnSpeed > 0) {
                tank->turnSpeed--;
            }
            if (tank->landed) {
                tank->state = TANK_HOOVER;
            } else if (trackGetHeights(obj->segment.trans.x_position, obj->segment.trans.z_position, 0x800, &heights)) {
                temp = obj->segment.trans.y_position - heights[0]->y;
                if (tank->tooHigh) {
                    if (temp < 480.0f) {
                        tank->tooHigh = FALSE;
                    }
                } else if (temp > 480.0f) {
                    tank->tooHigh = TRUE;
                }
            }
            if (tank->tooHigh) {
                tank->controls = 0;
            }
            obj->segment.trans.rotation.y_rotation += tank->turnSpeed * updateRate;
            break;
        case TANK_UNK3:
        case TANK_FINISHED:
            if (tank->turnSpeed > 0) {
                tank->turnSpeed--;
            }
            obj->segment.trans.rotation.y_rotation += tank->turnSpeed * updateRate;
            break;
    }
    updateRateF = updateRate;
    if (tank->controls & TANK_FORWARD) {
        if (tank->speed < 24.0f) {
            tank->speed += 0.1f * updateRateF;
            if (tank->speed > 24.0f) {
                tank->speed = 24.0f;
            }
        }
    } else {
        tank->speed *= Powerf(0.975f, updateRate);
        if (tank->speed > -0.1f && tank->speed < 0.1f) {
            tank->speed = 0.0f;
        }
    }
    obj->segment.unk1C = -(Sinf(obj->segment.trans.rotation.y_rotation) * tank->speed);
    obj->segment.unk24 = -(Cosf(obj->segment.trans.rotation.y_rotation) * tank->speed);
    if (tank->controls & TANK_UP) {
        if (tank->lift < 0.5f) {
            tank->lift += 0.01f * updateRateF;
            if (tank->lift > 0.5f) {
                tank->lift = 0.5f;
            }
        }
        tank->landed = FALSE;
    } else {
        tank->lift *= Powerf(0.825f, updateRate);
        if (tank->lift > -0.01f && tank->lift < 0.01f) {
            tank->lift = 0.0f;
            if (tank->controls & TANK_HOLD) {
                obj->segment.unk20 *= Powerf(0.95f, updateRate);
                if (obj->segment.unk20 > -0.1f && obj->segment.unk20 < 0.1f) {
                    obj->segment.unk20 = 0.0f;
                }
            } else if (!tank->landed) {
                if (obj->segment.unk20 > 0.0f) {
                    obj->segment.unk20 *= Powerf(0.95f, updateRate);
                }
                obj->segment.unk20 -= 0.35f;
                if (obj->segment.unk20 < -10.0f) {
                    obj->segment.unk20 = -10.0f;
                }
            }
        }
    }
    if (tank->controlTimer) {
        tank->controlTimer -= updateRate;
        if (tank->controlTimer <= 0) {
            tank->controlTimer = 0;
            tank->controls &= ~(TANK_FORWARD | TANK_UP);
        }
    }
    if (tank->lift != 0) {
        if (obj->segment.unk20 < 0.0f) {
            obj->segment.unk20 *= Powerf(0.95f, updateRate);
        }
        obj->segment.unk20 += tank->lift;
        if (obj->segment.unk20 > 10.0f) {
            obj->segment.unk20 = 10.0f;
        }
    }
    angle = tank->speed * 170.66667f;
    tilt = tank->lift * 6400.0f;
    if (angle < tilt) {
        angle = -tilt;
    }
    first = updateRate;
    while (first--) {
        obj->segment.trans.rotation.x_rotation += mathDiffAngle(obj->segment.trans.rotation.x_rotation, -angle) >> 4;
    }
    if (!tank->landed) {
        objMoveXYZ(obj, obj->segment.unk1C * updateRateF, obj->segment.unk20 * updateRateF,
                   obj->segment.unk24 * updateRateF);
        radius = 3.0f;
        trackMakePolylist(1, &start, &obj->segment.trans.position, &radius, 0, 0, 0);
        if (trackGetIntersect(obj, &start, &obj->segment.trans.position, radius, 0x20, &intersect) &&
            (intersect.hitFlags & 2)) {
            distance = camDistance(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                   obj->segment.trans.z_position);
            if (distance < 2500.0f) {
                temp = -(obj->segment.unk20 * 2.4f);
                if (distance > 500.0f) {
                    temp *= (2500.0f - distance) / 2000.0f;
                }
                camStartShake(0, 0.0f, 0.0f, 2.0f, temp);
            }
            amSndPlayXYZ(SOUND_TANK_LAND, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            landingEntry.common.objectID = OBJECT_TANK_LANDING;
            landingEntry.common.x = obj->segment.trans.x_position;
            landingEntry.common.y = obj->segment.trans.y_position + 4.0f;
            landingEntry.common.z = obj->segment.trans.z_position;
            landingEntry.unkA = 0;
            landingEntry.unkC = -0x4000;
            landingEntry.unkE = 45;
            landingEntry.unk10 = 1.0f;
            other = objSetupObject(&landingEntry.common, 1);
            if (other != NULL) {
                other->segment.unk3C = 0;
            }
            tank->landed = TRUE;
            obj->segment.unk20 = 0.0f;
        }
    }
    tank->nozzle.x = 0.0f;
    tank->nozzle.y = obj->segment.trans.scale * 20.0f;
    tank->nozzle.z = obj->segment.trans.scale * -88.0f;
    pointListRPY(1, &obj->segment.trans.rotation, (f32 *) &tank->nozzle, (f32 *) &tank->nozzle);
    tank->nozzle.x += obj->segment.trans.x_position;
    tank->nozzle.y += obj->segment.trans.y_position;
    tank->nozzle.z += obj->segment.trans.z_position;
    tank->direction.x = 0.0f;
    tank->direction.y = 0.0f;
    tank->direction.z = -1.0f;
    pointListRPY(1, &obj->segment.trans.rotation, (f32 *) &tank->direction, (f32 *) &tank->direction);
    objList = objGetObjList(&first, &last);
    power = 0;
    if (tank->state == TANK_HOOVER) {
        while (first < last) {
            other = objList[first++];
            if (other->behaviorId == BEHAVIOR_HOOVERGEM) {
                dx = other->segment.trans.x_position - tank->nozzle.x;
                dy = other->segment.trans.y_position - tank->nozzle.y;
                dz = other->segment.trans.z_position - tank->nozzle.z;
                distance = dx * dx + dy * dy + dz * dz;
                if (distance < 64.0f) {
                    objFreeObject(other);
                    amSndPlay(SOUND_GEM_COLLECT, NULL);
                    tank->energy += TANK_ENERGY_MAX / 10;
                    if (tank->energy > TANK_ENERGY_MAX) {
                        tank->energy = TANK_ENERGY_MAX;
                    }
                } else if (distance < 102400.0f) {
                    distance = sqrtf(distance);
                    force = distance * -0.025f + 10;
                    if (distance > 0.0f) {
                        dx /= distance;
                        dy /= distance;
                        dz /= distance;
                    }
                    dot = tank->direction.x * dx + tank->direction.y * dy + tank->direction.z * dz;
                    particle = OBJ_PARTICLE(other);
                    if (particle != NULL) {
                        if (distance < 48.0f) {
                            power = 1.0f;
                            temp = 1.0f - Powerf(0.6667f, updateRate);
                            particle->flags &= ~2;
                            dx = -dx * force;
                            dy = -dy * force;
                            dz = -dz * force;
                            other->segment.unk1C += (dx - other->segment.unk1C) * temp;
                            other->segment.unk20 += (dy - other->segment.unk20) * temp;
                            other->segment.unk24 += (dz - other->segment.unk24) * temp;
                            particle->owner = obj;
                        } else if (dot > 0.7071f) {
                            power = 1.0f;
                            force *= dot;
                            temp = 1.0f - Powerf(0.875f, updateRate);
                            particle->flags &= ~2;
                            dx = -dx * force;
                            dy = -dy * force;
                            dz = -dz * force;
                            other->segment.unk1C += (dx - other->segment.unk1C) * temp;
                            other->segment.unk20 += (dy - other->segment.unk20) * temp;
                            other->segment.unk24 += (dz - other->segment.unk24) * temp;
                            particle->owner = obj;
                        }
                    }
                }
            }
        }
    }
    if (tank->effect != NULL) {
        tank->power += (power - tank->power) * (1.0f - Powerf(0.9f, updateRate));
        chargeEffectSetPower(tank->effect, tank->power);
        chargeEffectUpdate(tank->effect, updateRate);
    }
    if (tank->endTimer == 0) {
        if (tank->shownEnergy < tank->energy) {
            tank->shownEnergy += updateRate * 4;
            if (tank->shownEnergy > tank->energy) {
                tank->shownEnergy = tank->energy;
            }
        } else {
            tank->shownEnergy -= updateRate * 4;
            if (tank->shownEnergy < tank->energy) {
                tank->shownEnergy = tank->energy;
            }
        }
        dayfactor = tank->shownEnergy * 0x1800 / TANK_ENERGY_MAX + 0x100;
        if (tank->shownEnergy == TANK_ENERGY_MAX) {
            tank->endTimer = TANK_FPS;
            amTuneStop();
            amTunePlay(43);
        }
    } else if (tank->state != TANK_FINISHED) {
        if (updateRate < tank->endTimer) {
            tank->endTimer -= updateRate;
            dayStopAtNoon();
        } else {
            tank->endTimer = 1;
            tank->shownEnergy -= updateRate * (TANK_FPS / 5);
            if (tank->shownEnergy < 0) {
                tank->state = TANK_FINISHED;
                tank->shownEnergy = 0;
                mainChangeLevel(357, mainGetNextCharacter(), 0, frontGetMode(), 0, 0);
                amTuneSetFade(0.5, 0);
            }
            dayfactor = tank->shownEnergy * 0x1300 / TANK_ENERGY_MAX + 0x600;
        }
    }
    energyObj = tank->energyObj;
    if (energyObj != NULL) {
        energyObj->segment.trans.rotation.y_rotation = obj->segment.trans.rotation.y_rotation;
        energyObj->segment.trans.rotation.x_rotation = obj->segment.trans.rotation.x_rotation;
        energyObj->segment.trans.rotation.z_rotation = obj->segment.trans.rotation.z_rotation;
        energyObj->segment.trans.x_position = 0.0f;
        energyObj->segment.trans.y_position = obj->segment.trans.scale * 130.0f;
        energyObj->segment.trans.z_position = 0.0f;
        pointListRPY(1, &obj->segment.trans.rotation, (f32 *) &energyObj->segment.trans.position,
                     (f32 *) &energyObj->segment.trans.position);
        energyObj->segment.trans.x_position += obj->segment.trans.x_position;
        energyObj->segment.trans.y_position += obj->segment.trans.y_position;
        energyObj->segment.trans.z_position += obj->segment.trans.z_position;
        energyObj->segment.trans.scale = tank->shownEnergy / (f32) TANK_ENERGY_MAX * obj->segment.trans.scale + 0.001f;
        objAnimSetFrame(energyObj, 1.0f);
    }
    if (tank->tooHigh) {
        last = 128;
    } else if (tank->controls == 0) {
        last = 0;
    } else {
        last = 255;
    }
    i = updateRate;
    while (i--) {
        first = (last - tank->thrust) >> 4;
        if (first == 0) {
            if (last < tank->thrust) {
                first = -1;
            } else if (last > tank->thrust) {
                first = 1;
            }
        }
        tank->thrust += first;
    }
    if (tank->thrust) {
        cone = tank->cones[0];
        if (cone != NULL) {
            tank->flicker[0] += updateRate * 16;
            length = ((mathSin(tank->flicker[0] << 8) + 0x18000) * ((cone->length * tank->thrust) >> 8)) >> 16;
            fxMakeConeTextureCoords(cone, tank->flicker[0] << 8);
            fxMakeConeLength(cone, length, tank->thrust);
        }
        cone = tank->cones[1];
        if (cone != NULL) {
            tank->flicker[1] += updateRate * 16;
            length = ((mathSin(tank->flicker[1] << 8) + 0x18000) * ((cone->length * tank->thrust) >> 8)) >> 16;
            fxMakeConeTextureCoords(cone, tank->flicker[1] << 8);
            fxMakeConeLength(cone, length, tank->thrust);
        }
    }
    if (tank->shownEnergy) {
        if (tank->energySound == NULL) {
            amSndPlayXYZ(SOUND_TANK_ENERGY, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 1, &tank->energySound);
        }
        amSndSetPitchXYZ(tank->energySound, tank->shownEnergy * 75 / TANK_ENERGY_MAX + 75);
    } else if (tank->energySound != NULL) {
        amSndStopXYZ(tank->energySound);
    }
    if (tank->landed && tank->turnSpeed) {
        if (tank->turnSound == NULL) {
            amSndPlayXYZ(SOUND_TANK_TURN, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 1, &tank->turnSound);
        }
        amSndSetPitchXYZ(tank->turnSound, tank->turnSpeed + 70);
    } else if (tank->turnSound != NULL) {
        amSndStopXYZ(tank->turnSound);
    }
    if (tank->thrust) {
        if (tank->thrustSound == NULL) {
            amSndPlayXYZ(SOUND_TANK_THRUST, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 1, &tank->thrustSound);
        }
        amSndSetPitchXYZ(tank->thrustSound, tank->thrust * 50 / 255 + 75);
    } else if (tank->thrustSound != NULL) {
        amSndStopXYZ(tank->thrustSound);
    }
}

/**
 * Draw the thrusters and the charge effect from the furthest to the nearest.
 */
void hoovertankDrawEffects(Gfx **dList, Mtx **mtx, Object *obj) {
    s32 i;
    s32 j;
    s32 count;
    s32 effect;
    s32 effects[3];
    f32 x;
    f32 y;
    f32 z;
    f32 distance;
    Matrix matrix;
    Vec3s rotation;
    f32 distances[3];
    ObjectTransform transform;
    Hoovertank *tank;

    tank = OBJ_TANK(obj);
    transform.rotation.y_rotation = obj->segment.trans.rotation.y_rotation;
    transform.rotation.x_rotation = obj->segment.trans.rotation.x_rotation;
    transform.rotation.z_rotation = obj->segment.trans.rotation.z_rotation;
    transform.scale = 1.0f;
    transform.x_position = obj->segment.trans.x_position;
    transform.y_position = obj->segment.trans.y_position;
    transform.z_position = obj->segment.trans.z_position;
    matrix_SCL_RPY_XYZ(&transform, matrix);
    count = 0;
    if (tank->cones[0] != NULL) {
        mathMtxXFMF(matrix, 0.0f, 0.0f, obj->segment.trans.scale * -68.0f, &x, &y, &z);
        distances[count] = camDistance(x, y, z);
        effects[count] = 0;
        count++;
    }
    if (tank->cones[1] != NULL) {
        mathMtxXFMF(matrix, 0.0f, 0.0f, obj->segment.trans.scale * 70.0f, &x, &y, &z);
        distances[count] = camDistance(x, y, z);
        effects[count] = 1;
        count++;
    }
    if (tank->effect != NULL) {
        distances[count] = camDistance(tank->nozzle.x, tank->nozzle.y, tank->nozzle.z);
        effects[count] = 2;
        count++;
    }
    for (i = count - 1; i > 0; i--) {
        for (j = 0; j < i; j++) {
            if (distances[j] < distances[j + 1]) {
                distance = distances[j];
                distances[j] = distances[j + 1];
                distances[j + 1] = distance;
                effect = effects[j];
                effects[j] = effects[j + 1];
                effects[j + 1] = effect;
            }
        }
    }
    i = 0;
    while (i < count) {
        switch (effects[i++]) {
            case 0:
                camPushFloatModelMtx(dList, mtx, matrix);
                fxDrawCone(dList, tank->cones[0], 6, tank->thrust);
                camRestoreModelMtx(dList);
                break;
            case 1:
                camPushFloatModelMtx(dList, mtx, matrix);
                fxDrawCone(dList, tank->cones[1], 6, tank->thrust);
                camRestoreModelMtx(dList);
                break;
            case 2:
                rotation.y_rotation = 0;
                rotation.x_rotation = 0x4000;
                rotation.z_rotation = 0;
                chargeEffectDraw(dList, mtx, tank->effect, &rotation, &tank->nozzle, matrix);
                break;
        }
    }
}

void hoovertankFree(Object *obj) {
    Hoovertank *tank;

    tank = OBJ_TANK(obj);
    if (tank->cones[0] != NULL) {
        fxFreeCone(tank->cones[0]);
    }
    if (tank->cones[1] != NULL) {
        fxFreeCone(tank->cones[1]);
    }
    if (tank->effect != NULL) {
        chargeEffectFree(tank->effect);
    }
    if (tank->energyObj != NULL) {
        objFreeObject(tank->energyObj);
    }
    if (tank->energySound != NULL) {
        amSndStopXYZ(tank->energySound);
    }
    if (tank->turnSound != NULL) {
        amSndStopXYZ(tank->turnSound);
    }
    if (tank->thrustSound != NULL) {
        amSndStopXYZ(tank->thrustSound);
    }
}

void hoovergemInit(Object *obj, HoovergemEntry *entry) {
    obj->unk88 = entry->life * (TANK_FPS / 10);
    OBJ_GEM_ALPHA(obj) = 0xFF;
}

void hoovergemControl(Object *obj, s32 updateRate) {
    s32 flags;

    obj->unk4C->unk6 = 0x1000;
    if (updateRate >= obj->unk88) {
        objFreeObject(obj);
        return;
    }
    obj->unk88 -= updateRate;
    if (obj->unk88 < 64) {
        OBJ_GEM_ALPHA(obj) = obj->unk88 * 4;
    }
    flags = 9;
    texAnimateSprite(obj->sprites[OBJ_MODEL_INDEX(obj)], &flags, 0xC, &obj->segment.unk28, updateRate);
    if (mathRnd(0, 100) > 90) {
        obj->unk84 |= 1;
    } else {
        obj->unk84 &= ~1;
    }
    partUpdateTriggers(obj, updateRate);
}

void hoovergemCreate(f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed, f32 life) {
    Vec3s rotation;
    HoovergemEntry entry;
    Object *obj;

    entry.common.objectID = OBJECT_HOOVERGEM;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.life = (s32) (life * 10.0f);
    obj = objSetupObject(&entry.common, 1);
    if (obj != NULL) {
        obj->segment.unk3C = 0;
        rotation.y_rotation = yaw;
        rotation.x_rotation = pitch;
        rotation.z_rotation = 0;
        obj->segment.unk24 = -speed;
        mathOneFloatPY(&rotation, (Vec3f *) &obj->segment.unk1C);
        if (OBJ_PARTICLE(obj) != NULL) {
            OBJ_PARTICLE(obj)->flags &= ~2;
        }
    }
}
