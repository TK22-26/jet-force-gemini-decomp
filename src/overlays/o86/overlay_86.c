// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathRnd rl_mathRnd
#define objTvTimes rl_objTvTimes
#define hitInitObjectHit rl_hitInitObjectHit
#define trackLightAdd rl_trackLightAdd
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objMoveXYZ rl_objMoveXYZ
#define trackNearestIntersection rl_trackNearestIntersection
#define Arctanf rl_Arctanf
#define trackLightMove rl_trackLightMove
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objSetupObject rl_objSetupObject
#define explosionStart rl_explosionStart
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define trackLightDelete rl_trackLightDelete
#define objFreeObject rl_objFreeObject
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#define SOUND_SPLASH 13
#define SOUND_EXPLOSION 150
#define SPLASH_OBJECT_ID 192

typedef enum CyborgMissileState {
    MISSILE_FLYING,
    MISSILE_HIT_WALL,
    MISSILE_HIT_FLOOR
} CyborgMissileState;

typedef struct CyborgMissileEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 life;
    /* 0x0C */ s16 velX;
    /* 0x0E */ s16 velY;
    /* 0x10 */ s16 velZ;
    /* 0x14 */ s32 unk14;
} CyborgMissileEntry;

typedef struct CyborgMissile {
    /* 0x00 */ Vec3f hitPos;
    /* 0x0C */ s32 surface;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s16 life;
    /* 0x16 */ u8 state;
} CyborgMissile;

// View of ObjectHit with the previous position at 0x18.
typedef struct MissileHit {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 damage;
    /* 0x08 */ u8 pad8[0x10];
    /* 0x18 */ Vec3f prevPos;
} MissileHit;

// Result written by trackNearestIntersection.
typedef struct MissileIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ Vec3f normal;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 surface;
} MissileIntersect;

typedef struct SplashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ f32 unkC;
} SplashEntry;

#define OBJ_HIT(obj) ((MissileHit *) (obj)->unk4C)
#define OBJ_LIGHT(obj) (*(void **) (obj)->pad8C)

s32 __MODULE00086 = 86;
extern s32 rl___MODULE00086;

extern f32 rl_sqrtf(f32 value);

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void *trackLightAdd(f32 x, f32 y, f32 z, f32 arg3, f32 arg4, s32 red, s32 green, s32 blue);
void trackLightMove(void *trackLight, f32 x, f32 y, f32 z);
void trackLightDelete(void *trackLight);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void squadsAddInterestingEvent(s32 arg0, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);

void CyborgMissileInit(Object *obj, CyborgMissileEntry *entry) {
    CyborgMissile *missile;

    missile = (CyborgMissile *) obj->racer;
#ifdef VERSION_pal
    obj->segment.unk1C = entry->velX * 1.2f;
    obj->segment.unk20 = entry->velY * 1.2f;
    obj->segment.unk24 = entry->velZ * 1.2f;
#else
    obj->segment.unk1C = entry->velX;
    obj->segment.unk20 = entry->velY;
    obj->segment.unk24 = entry->velZ;
#endif
    obj->segment.trans.rotation.y_rotation = mathRnd(-0x8000, 0x7FFF);
    obj->segment.trans.rotation.x_rotation = mathRnd(-0x8000, 0x7FFF);
    obj->segment.trans.rotation.z_rotation = 0;
    missile->state = MISSILE_FLYING;
    missile->surface = 0;
    missile->hitPos.x = obj->segment.trans.x_position;
    missile->hitPos.y = obj->segment.trans.y_position;
    missile->hitPos.z = obj->segment.trans.z_position;
    missile->life = objTvTimes(entry->life * 6);
    missile->unk10 = entry->unk14;
    hitInitObjectHit(obj, (entry->damage + 1) << 8, 1, 4, 0, 0, 0, 2.0f, 2.0f, -1.0f, 1.0f, 17);
    obj->unk88 = OBJ_HIT(obj)->damage;
    OBJ_LIGHT(obj) = trackLightAdd(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                   obj->segment.trans.z_position, 500.0f, 300.0f, 255, 224, 0);
}

void CyborgMissileControl(Object *obj, s32 updateRate) {
    CyborgMissile *missile;
    f32 dist;
    MissileIntersect result;
    void *light;
    s16 angle;
    SplashEntry splash;
    Object *splashObj;

    missile = (CyborgMissile *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00086, 2, 2);
    missile->life -= updateRate;
    if (missile->life > 0 && OBJ_HIT(obj)->damage > 0 && missile->state == MISSILE_FLYING &&
        OBJ_HIT(obj)->damage == obj->unk88) {
        if (missile->state == MISSILE_FLYING) {
            objMoveXYZ(obj, obj->segment.unk1C, obj->segment.unk20, obj->segment.unk24);
            missile->state = trackNearestIntersection(obj, &OBJ_HIT(obj)->prevPos, &obj->segment.trans.position,
                                                      &result, 0, 0);
            if (missile->state != MISSILE_FLYING) {
                missile->hitPos.x = result.pos.x;
                missile->hitPos.y = result.pos.y;
                missile->hitPos.z = result.pos.z;
                missile->surface = result.surface;
                objMoveXYZ(obj, missile->hitPos.x - obj->segment.trans.x_position,
                           missile->hitPos.y - obj->segment.trans.y_position,
                           missile->hitPos.z - obj->segment.trans.z_position);
                if (missile->state == MISSILE_HIT_WALL) {
                    dist = rl_sqrtf(result.normal.z * result.normal.z + result.normal.x * result.normal.x);
                    angle = Arctanf(result.normal.y, dist);
                    if (angle < 0x2000) {
                        missile->state = MISSILE_HIT_FLOOR;
                    }
                }
            }
            if (OBJ_LIGHT(obj) != NULL) {
                light = OBJ_LIGHT(obj);
                trackLightMove(light, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position);
            }
        }
    } else {
        if ((missile->surface & 0x2000) && !(missile->surface & 0x8000)) {
            amSndPlayXYZ(SOUND_SPLASH, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            splash.common.objectID = SPLASH_OBJECT_ID;
            splash.common.size = sizeof(SplashEntry);
            splash.common.x = missile->hitPos.x;
            splash.common.y = missile->hitPos.y;
            splash.common.z = missile->hitPos.z;
            splash.unkA = 256;
            splash.unkC = 20.0f;
            splashObj = objSetupObject(&splash.common, OBJECT_SPAWN_UNK01);
            if (splashObj != NULL) {
                splashObj->segment.unk3C = 0;
            }
        } else {
            amSndPlayXYZ(SOUND_EXPLOSION, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            explosionStart(2, obj->segment.trans.x_position, obj->segment.trans.y_position,
                           obj->segment.trans.z_position, 100, NULL);
            squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                      obj->segment.trans.z_position, 5, 1, 150);
        }
        if (OBJ_LIGHT(obj) != NULL) {
            light = OBJ_LIGHT(obj);
            trackLightDelete(light);
        }
        objFreeObject(obj);
        missile = NULL;
    }
    if (missile != NULL) {
        obj->unk84 = 3;
        partUpdateTriggers(obj, updateRate);
    }
}
