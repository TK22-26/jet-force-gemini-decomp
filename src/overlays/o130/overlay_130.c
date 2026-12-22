// RunLink resolves these imports on load. Keep the original header prototypes.
#define Arctanf rl_Arctanf
#define sqrtf rl_sqrtf
#define objTvTimes rl_objTvTimes
#define hitInitObjectHit rl_hitInitObjectHit
#define trackLightAdd rl_trackLightAdd
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objMoveXYZ rl_objMoveXYZ
#define trackNearestIntersection rl_trackNearestIntersection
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
#include "overlays/projectile.h"
#include "runLink.h"
#include "track.h"

#define TWINKLE_LIGHT_RADIUS 500.0f
#define TWINKLE_LIGHT_INNER_RADIUS 300.0f
#define TWINKLE_STEEP_ANGLE 0x2000

#define SOUND_TWINKLE_SPLASH 13
#define SOUND_TWINKLE_EXPLODE 150
#define EXPLOSION_TWINKLE 2
#define OBJECT_SPLASH 192

#define SURFACE_FLAG_2000 0x2000
#define SURFACE_FLAG_8000 0x8000

typedef enum TwinkleState {
    TWINKLE_FLYING,
    TWINKLE_HIT,
    TWINKLE_HIT_STEEP // The surface normal is less than 45 degrees from horizontal.
} TwinkleState;

typedef struct TwinkleEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 health;
    /* 0x0B */ u8 lifetime;
    /* 0x0C */ s16 velocityX;
    /* 0x0E */ s16 velocityY;
    /* 0x10 */ s16 velocityZ;
    /* 0x14 */ s32 unk14;
} TwinkleEntry;

typedef struct TwinkleData {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ s32 surfaceFlags;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s16 lifetime;
    /* 0x16 */ u8 state;
} TwinkleData;

// Stored inside the object at 0x88.
typedef struct TwinkleObjectData {
    /* 0x00 */ s32 health;
    /* 0x04 */ s32 light; // TrackLight pointer. The original code stores it as an integer.
} TwinkleObjectData;

// Spawn entry for the splash object.
typedef struct SplashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ f32 unkC;
} SplashEntry;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec3f normal;
    /* 0x1C */ u8 pad1C[8];
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

#define TWINKLE_OBJECT_DATA(obj) ((TwinkleObjectData *) &(obj)->unk88)

s32 __MODULE00130 = 130;

extern s32 rl___MODULE00130; // The same word, reached through the import table.

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void *trackLightAdd(f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, s32 red, s32 green, s32 blue);
void trackLightMove(void *light, f32 x, f32 y, f32 z);
void trackLightDelete(void *light);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void squadsAddInterestingEvent(s32 arg0, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);

void TwinkleInit(Object *obj, TwinkleEntry *entry) {
    TwinkleData *data;

    data = (TwinkleData *) obj->racer;
    obj->segment.unk1C = entry->velocityX;
    obj->segment.unk20 = entry->velocityY;
    obj->segment.unk24 = entry->velocityZ;
    PROJECTILE_ANGLES(obj->segment.trans.rotation.y_rotation, obj->segment.trans.rotation.x_rotation,
                      obj->segment.unk1C, obj->segment.unk20, obj->segment.unk24, -0x8000);
    obj->segment.trans.rotation.z_rotation = 0;
    data->state = TWINKLE_FLYING;
    data->surfaceFlags = 0;
    data->position.x = obj->segment.trans.x_position;
    data->position.y = obj->segment.trans.y_position;
    data->position.z = obj->segment.trans.z_position;
    data->lifetime = objTvTimes(entry->lifetime * 6);
    data->unk10 = entry->unk14;
    hitInitObjectHit(obj, (entry->health + 1) << 8, 1, 4, 0, 0, 0, 2.0f, 2.0f, -1.0f, 1.0f, 17);
    TWINKLE_OBJECT_DATA(obj)->health = obj->unk4C->unk6;
    TWINKLE_OBJECT_DATA(obj)->light = (s32) trackLightAdd(
        obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
        TWINKLE_LIGHT_RADIUS, TWINKLE_LIGHT_INNER_RADIUS, 0, 224, 255);
}

void TwinkleControl(Object *obj, s32 updateRate) {
    TwinkleData *data;
    TrackIntersection hit;
    s16 angle;
    Object *splashObj;
    SplashEntry splash;

    data = (TwinkleData *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00130, 2, 2);
    data->lifetime -= updateRate;
    if (data->lifetime > 0 && obj->unk4C->unk6 > 0 && data->state == TWINKLE_FLYING &&
        obj->unk4C->unk6 == TWINKLE_OBJECT_DATA(obj)->health) {
        if (data->state == TWINKLE_FLYING) {
            objMoveXYZ(obj, obj->segment.unk1C, obj->segment.unk20, obj->segment.unk24);
            data->state = trackNearestIntersection(obj, (Vec3f *) obj->unk4C->pad18, &obj->segment.trans.position,
                                                   &hit, 0, 0);
            if (data->state != TWINKLE_FLYING) {
                data->position.x = hit.position.x;
                data->position.y = hit.position.y;
                data->position.z = hit.position.z;
                data->surfaceFlags = hit.surfaceFlags;
                objMoveXYZ(obj, data->position.x - obj->segment.trans.x_position,
                           data->position.y - obj->segment.trans.y_position,
                           data->position.z - obj->segment.trans.z_position);
                if (data->state == TWINKLE_HIT) {
                    angle = Arctanf(hit.normal.y, sqrtf((hit.normal.z * hit.normal.z) + (hit.normal.x * hit.normal.x)));
                    if (angle < TWINKLE_STEEP_ANGLE) {
                        data->state = TWINKLE_HIT_STEEP;
                    }
                }
            }
            if (TWINKLE_OBJECT_DATA(obj)->light != 0) {
                trackLightMove((void *) TWINKLE_OBJECT_DATA(obj)->light, obj->segment.trans.x_position,
                               obj->segment.trans.y_position, obj->segment.trans.z_position);
            }
        }
    } else {
        if ((data->surfaceFlags & SURFACE_FLAG_2000) && !(data->surfaceFlags & SURFACE_FLAG_8000)) {
            amSndPlayXYZ(SOUND_TWINKLE_SPLASH, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            splash.common.objectID = OBJECT_SPLASH;
            splash.common.size = sizeof(SplashEntry);
            splash.common.x = data->position.x;
            splash.common.y = data->position.y;
            splash.common.z = data->position.z;
            splash.unkA = 256;
            splash.unkC = 20.0f;
            splashObj = objSetupObject(&splash.common, OBJECT_SPAWN_UNK01);
            if (splashObj != NULL) {
                splashObj->segment.unk3C = 0;
            }
        } else {
            amSndPlayXYZ(SOUND_TWINKLE_EXPLODE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            explosionStart(EXPLOSION_TWINKLE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                           obj->segment.trans.z_position, 100, NULL);
            squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                      obj->segment.trans.z_position, 5, 1, 150);
        }
        if (TWINKLE_OBJECT_DATA(obj)->light != 0) {
            trackLightDelete((void *) TWINKLE_OBJECT_DATA(obj)->light);
        }
        objFreeObject(obj);
        data = NULL;
    }
    if (data != NULL) {
        obj->unk84 = 3;
        partUpdateTriggers(obj, updateRate);
    }
}
