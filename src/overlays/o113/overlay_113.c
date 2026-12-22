// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define mathOneFloatRPY rl_mathOneFloatRPY
#define mathDiffAngle rl_mathDiffAngle
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define sqrtf rl_sqrtf
#define pointListRPY rl_pointListRPY
#define objRegisterDependancy rl_objRegisterDependancy
#define objTvTimes rl_objTvTimes
#define hitInitObjectHit rl_hitInitObjectHit
#define trackLightAdd rl_trackLightAdd
#define trackLightMove rl_trackLightMove
#define trackLightDelete rl_trackLightDelete
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objMoveXYZ rl_objMoveXYZ
#define trackNearestIntersection rl_trackNearestIntersection
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objSetupObject rl_objSetupObject
#define levelGetLevel rl_levelGetLevel
#define explosionAddBlast rl_explosionAddBlast
#define explosionStart rl_explosionStart
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define objFreeObject rl_objFreeObject
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "audio.h"
#include "level.h"
#include "math/math.h"
#include "objects.h"
#include "overlays/projectile.h"
#include "runLink.h"
#include "track.h"

#define SOUND_SPLASH 13
#define SOUND_EXPLOSION 150
#define OBJECT_SPLASH 192
#define OBJECT_FIRE_EXPLOSION 0x13C

#define MISSILE_NO_SPHERE 0xFF
#define MISSILE_MAX_TURN 600
#define MISSILE_MAX_RADIUS 50

#define SURFACE_FLAG_2000 0x2000
#define SURFACE_FLAG_8000 0x8000

typedef enum MissileType {
    MISSILE_CLUSTER, // Rockets that spiral around a shared path.
    MISSILE_HOMING
} MissileType;

typedef struct MissileEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime; // Tenths of a second.
    /* 0x0C */ f32 speed;
    /* 0x10 */ Object *owner;
    /* 0x14 */ Object *target;
    /* 0x18 */ s16 angle;
    /* 0x1A */ s16 spin;
    /* 0x1C */ s16 radius;
    /* 0x1E */ s16 rotationY;
    /* 0x20 */ s16 rotationX;
    /* 0x22 */ s16 radiusSpeed;
    /* 0x24 */ u8 type;
    /* 0x25 */ u8 targetSphere;
    /* 0x26 */ s8 unk26;
} MissileEntry;

typedef struct Missile {
    /* 0x00 */ Vec3f hitPos;
    /* 0x0C */ s32 surfaceFlags;
    /* 0x10 */ Vec3f centre;
    /* 0x1C */ f32 speed;
    /* 0x20 */ Object *owner;
    /* 0x24 */ Object *target;
    /* 0x28 */ s16 lifetime;
    /* 0x2A */ s16 hitYaw;
    /* 0x2C */ s16 hitPitch;
    /* 0x2E */ s16 angle;
    /* 0x30 */ s16 spin;
    /* 0x32 */ s16 radius;
    /* 0x34 */ s16 radiusSpeed;
    /* 0x36 */ u8 hit; // Zero while in flight. Bit 1 is set when the intersection has no surface.
    /* 0x37 */ u8 type;
    /* 0x38 */ u8 targetSphere; // Collision sphere to follow, or MISSILE_NO_SPHERE.
    /* 0x39 */ s8 unk39;
} Missile;

// Stored inside the object at 0x88.
typedef struct MissileObjectData {
    /* 0x00 */ s32 health;
    /* 0x04 */ void *light;
} MissileObjectData;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec3f normal;
    /* 0x1C */ u8 pad1C[8];
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

typedef struct SplashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ f32 unkC;
} SplashEntry;

// Spawn entry read by fireExplosionInit in overlay 120.
typedef struct FireExplosionEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s8 type;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ s8 smallFragments;
    /* 0x13 */ s8 directed;
    /* 0x14 */ Object *owner;
} FireExplosionEntry;

typedef struct MissileLevel {
    /* 0x00 */ u8 pad0[0xE2];
    /* 0xE2 */ u8 unkE2;
} MissileLevel;

#define OBJ_HIT_POSITION(hit) ((Vec3f *) (hit)->pad18)
#define MISSILE_OBJECT_DATA(obj) ((MissileObjectData *) &(obj)->unk88)

s32 __MODULE00113 = 113;
u8 gMissileBlastPower[2] = { 5, 1 };

extern s32 rl___MODULE00113; // The same word, reached through the import table.

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void *trackLightAdd(f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, s32 red, s32 green, s32 blue);
void trackLightMove(void *light, f32 x, f32 y, f32 z);
void trackLightDelete(void *light);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void objRegisterDependancy(Object *obj, Object *target);
void explosionAddBlast(f32 x, f32 y, f32 z, f32 radius, f32 height, f32 arg5, s32 power, Object *owner);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 power, Object *owner);
void squadsAddInterestingEvent(s32 arg0, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);

void missileInit(Object *obj, MissileEntry *entry) {
    Missile *missile;
    s32 pad;
    Vec3f offset;

    missile = (Missile *) obj->racer;
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = -entry->speed;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.rotation.z_rotation = 0;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    missile->hit = FALSE;
    missile->surfaceFlags = 0;
    missile->speed = -entry->speed;
    missile->type = entry->type;
    missile->target = entry->target;
    missile->targetSphere = entry->targetSphere;
    missile->centre.x = obj->segment.trans.x_position;
    missile->centre.y = obj->segment.trans.y_position;
    missile->centre.z = obj->segment.trans.z_position;
    missile->unk39 = entry->unk26;
    if (missile->type != MISSILE_HOMING) {
        missile->radius = entry->radius;
        missile->radiusSpeed = entry->radiusSpeed;
        missile->angle = entry->angle;
        missile->spin = entry->spin;
        offset.x = Sinf(missile->angle) * missile->radius;
        offset.y = Cosf(missile->angle) * missile->radius;
        offset.z = 0.0f;
        pointListRPY(1, &obj->segment.trans.rotation, offset.f, offset.f);
        obj->segment.trans.x_position += offset.x;
        obj->segment.trans.y_position += offset.y;
        obj->segment.trans.z_position += offset.z;
    } else {
        missile->radius = 0;
        missile->radiusSpeed = 0;
        missile->angle = 0;
        missile->spin = 0;
        objRegisterDependancy(obj, missile->target);
    }
    missile->hitPos.x = obj->segment.trans.x_position;
    missile->hitPos.y = obj->segment.trans.y_position;
    missile->hitPos.z = obj->segment.trans.z_position;
    missile->lifetime = objTvTimes(entry->lifetime * 6);
    missile->owner = entry->owner;
    hitInitObjectHit(obj, (entry->damage + 1) << 8, 1, 4, 0, 0, 0, 2.0f, 2.0f, -1.0f, 1.0f, 17);
    MISSILE_OBJECT_DATA(obj)->health = obj->unk4C->unk6;
    if (missile->radius == 0.0f) {
        MISSILE_OBJECT_DATA(obj)->light =
            trackLightAdd(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                          500.0f, 300.0f, 255, 224, 0);
    } else {
        MISSILE_OBJECT_DATA(obj)->light = NULL;
    }
}

void missileControl(Object *obj, s32 updateRate) {
    TrackIntersection intersection;
    Missile *missile;
    Vec3f offset;
    s32 i;
    Object *newObj;
    s16 delta;
    s16 yaw;
    s16 pitch;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 dz;
    void *light;
    SplashEntry splash;
    Object *owner;
    FireExplosionEntry explosion;
    f32 rate;

    runlinkSetDestructTimer(rl___MODULE00113, 2, 2);
    missile = (Missile *) obj->racer;
    rate = updateRate;
    missile->lifetime -= updateRate;
    if (missile->lifetime > 0 && obj->unk4C->unk6 > 0 && missile->hit == FALSE &&
        obj->unk4C->unk6 == MISSILE_OBJECT_DATA(obj)->health) {
        if (missile->hit == FALSE) {
            if (missile->type == MISSILE_HOMING) {
                if (missile->target != NULL && missile->target->unk4C == NULL) {
                    missile->target = NULL;
                }
                if (missile->target != NULL) {
                    if (missile->targetSphere != MISSILE_NO_SPHERE &&
                        missile->targetSphere >= missile->target->unk4C->unk32) {
                        missile->targetSphere = MISSILE_NO_SPHERE;
                    }
                    for (i = 0; i < updateRate; i++) {
                        if (missile->targetSphere == MISSILE_NO_SPHERE) {
                            dx = OBJ_HIT_POSITION(missile->target->unk4C)->x;
                            dy = OBJ_HIT_POSITION(missile->target->unk4C)->y;
                            dz = OBJ_HIT_POSITION(missile->target->unk4C)->z;
                        } else {
                            dx = OBJ_HIT_POSITION(&missile->target->unk4C->unk40[missile->targetSphere])->x;
                            dy = OBJ_HIT_POSITION(&missile->target->unk4C->unk40[missile->targetSphere])->y;
                            dz = OBJ_HIT_POSITION(&missile->target->unk4C->unk40[missile->targetSphere])->z;
                        }
                        dx = obj->segment.trans.x_position - dx;
                        dy = obj->segment.trans.y_position - dy;
                        dz = obj->segment.trans.z_position - dz;
                        dist = sqrtf((dx * dx) + (dz * dz));
                        if (dz == 0.0f) {
                            yaw = 0;
                        } else {
                            yaw = Arctanf(dx, dz);
                        }
                        if (dist == 0.0f) {
                            pitch = 0;
                        } else {
                            pitch = -Arctanf(dy, dist);
                        }
                        delta = mathDiffAngle(obj->segment.trans.rotation.y_rotation, yaw) >> 3;
                        if (delta > MISSILE_MAX_TURN) {
                            delta = MISSILE_MAX_TURN;
                        }
                        if (delta < -MISSILE_MAX_TURN) {
                            delta = -MISSILE_MAX_TURN;
                        }
                        obj->segment.trans.rotation.y_rotation += delta;
                        delta = mathDiffAngle(obj->segment.trans.rotation.x_rotation, pitch) >> 3;
                        if (delta > MISSILE_MAX_TURN) {
                            delta = MISSILE_MAX_TURN;
                        }
                        if (delta < -MISSILE_MAX_TURN) {
                            delta = -MISSILE_MAX_TURN;
                        }
                        obj->segment.trans.rotation.x_rotation += delta;
                    }
                }
                obj->segment.unk1C = 0.0f;
                obj->segment.unk20 = 0.0f;
                obj->segment.unk24 = missile->speed;
                mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
                objMoveXYZ(obj, obj->segment.unk1C * updateRate, obj->segment.unk20 * updateRate,
                           obj->segment.unk24 * updateRate);
            } else {
                missile->centre.x += obj->segment.unk1C * rate;
                missile->centre.y += obj->segment.unk20 * rate;
                missile->centre.z += obj->segment.unk24 * rate;
                missile->radius += missile->radiusSpeed * updateRate;
                if (missile->radius == 0) {
                    obj->segment.trans.rotation.z_rotation += updateRate << 10;
                    offset.x = 0.0f;
                    offset.y = 0.0f;
                    offset.z = 0.0f;
                } else {
                    missile->angle += missile->spin * updateRate;
                    if (missile->radius > MISSILE_MAX_RADIUS) {
                        missile->radius = MISSILE_MAX_RADIUS;
                    }
                    offset.x = Sinf(missile->angle) * missile->radius;
                    offset.y = Cosf(missile->angle) * missile->radius;
                    offset.z = 0.0f;
                    mathOneFloatRPY(&obj->segment.trans.rotation, &offset);
                }
                offset.x += missile->centre.x;
                offset.y += missile->centre.y;
                offset.z += missile->centre.z;
                objMoveXYZ(obj, offset.x - obj->segment.trans.x_position, offset.y - obj->segment.trans.y_position,
                           offset.z - obj->segment.trans.z_position);
            }
            missile->hit = trackNearestIntersection(obj, OBJ_HIT_POSITION(obj->unk4C),
                                                    &obj->segment.trans.position, &intersection, 0, 0);
            if (missile->hit) {
                if (intersection.unk0 == 0) {
                    missile->hit |= 2;
                }
                missile->hitPos.x = intersection.position.x;
                missile->hitPos.y = intersection.position.y;
                missile->hitPos.z = intersection.position.z;
                missile->surfaceFlags = intersection.surfaceFlags;
                objMoveXYZ(obj, missile->hitPos.x - obj->segment.trans.x_position,
                           missile->hitPos.y - obj->segment.trans.y_position,
                           missile->hitPos.z - obj->segment.trans.z_position);
                dx = intersection.normal.x;
                dy = intersection.normal.y;
                dz = intersection.normal.z;
                PROJECTILE_ANGLES(missile->hitYaw, missile->hitPitch, dx, dy, dz, 0x8000);
            }
            if (MISSILE_OBJECT_DATA(obj)->light != NULL) {
                light = MISSILE_OBJECT_DATA(obj)->light;
                trackLightMove(light, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position);
            }
        }
    } else {
        if ((missile->surfaceFlags & SURFACE_FLAG_2000) && !(missile->surfaceFlags & SURFACE_FLAG_8000)) {
            amSndPlayXYZ(SOUND_SPLASH, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            splash.common.objectID = OBJECT_SPLASH;
            splash.common.size = sizeof(SplashEntry);
            splash.common.x = missile->hitPos.x;
            splash.common.y = missile->hitPos.y;
            splash.common.z = missile->hitPos.z;
            splash.unkA = 256;
            splash.unkC = 20.0f;
            newObj = objSetupObject(&splash.common, OBJECT_SPAWN_UNK01);
            if (newObj != NULL) {
                newObj->segment.unk3C = 0;
            }
        } else {
            amSndPlayXYZ(SOUND_EXPLOSION, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            owner = missile->owner;
            if (owner != NULL && owner->behaviorId != 1) {
                owner = NULL;
            }
            if (missile->type == MISSILE_HOMING) {
                explosion.common.objectID = OBJECT_FIRE_EXPLOSION;
                explosion.common.x = obj->segment.trans.x_position;
                explosion.common.y = obj->segment.trans.y_position;
                explosion.common.z = obj->segment.trans.z_position;
                explosion.rotationY = missile->hitYaw;
                explosion.rotationX = missile->hitPitch;
                explosion.type = missile->hit & 1;
                explosion.smallFragments = ((MissileLevel *) levelGetLevel())->unkE2;
                explosion.directed = missile->hit & 2;
                explosion.unk11 = 1;
                explosion.owner = owner;
                newObj = objSetupObject(&explosion.common, OBJECT_SPAWN_UNK01);
                if (newObj != NULL) {
                    newObj->segment.unk3C = 0;
                }
                explosionAddBlast(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, 120.0f, 120.0f, 0.34f,
                                  gMissileBlastPower[missile->type], owner);
            } else {
                explosionStart(2, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position, gMissileBlastPower[missile->type], owner);
            }
            squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                      obj->segment.trans.z_position, 5, 1, 150);
        }
        if (MISSILE_OBJECT_DATA(obj)->light != NULL) {
            light = MISSILE_OBJECT_DATA(obj)->light;
            trackLightDelete(light);
        }
        objFreeObject(obj);
        missile = NULL;
    }
    if (missile != NULL) {
        if (missile->radius == 0) {
            obj->unk84 = 1;
        } else {
            obj->unk84 = 3;
        }
        partUpdateTriggers(obj, updateRate);
    }
}
