// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathRnd rl_mathRnd
#define hitInitObjectHit rl_hitInitObjectHit
#define objTvTimes rl_objTvTimes
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objFreeObject rl_objFreeObject
#define Arctanf rl_Arctanf
#define SquaddieLightAndAnimate rl_SquaddieLightAndAnimate
#define bloodSpurtAdd rl_bloodSpurtAdd
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "math/math.h"
#include "objects.h"
#include "overlays/projectile.h"
#include "runLink.h"

#define COLLISION_GROUNDED 1
#define COLLISION_EXPIRED 2

typedef struct ZombieFlobEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime; // Tenths of a second.
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ u8 pad10[0x4];
    /* 0x14 */ Object *owner;
    /* 0x18 */ u8 point;
} ZombieFlobEntry;

typedef struct ZombieFlob {
    /* 0x00 */ Object *owner;
    /* 0x04 */ u8 pad4[0x4];
    /* 0x08 */ s16 timer;
    /* 0x0A */ u8 damage;
    /* 0x0B */ s8 spin;
    /* 0x0C */ u8 attached; // Follows a point on the owner's model until released.
    /* 0x0D */ u8 point;
} ZombieFlob;

// Collision results at Object + 0x7C.
typedef struct FlobCollision {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ u16 hitCount;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 surfaceY;
    /* 0x14 */ f32 unk14;
} FlobCollision;

typedef struct FlobModelInstance {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s8 needsUpdate;
    /* 0x0B */ u8 padB[0x5D];
    /* 0x68 */ Vec3f *points;
} FlobModelInstance;

typedef struct FlobShading {
    /* 0x00 */ f32 brightness;
} FlobShading;

#define OBJ_COLLISION(obj) ((FlobCollision *) (obj)->unk7C)
#define OBJ_SHADING(obj) (*(FlobShading **) &(obj)->pad4C[4])
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_MODEL(obj) (((FlobModelInstance **) (obj)->sprites)[OBJ_MODEL_INDEX(obj)])

s32 __MODULE00153 = 153;

extern s32 rl___MODULE00153;

f32 rl_sqrtf(f32 value);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void objFreeObject(Object *obj);
void SquaddieLightAndAnimate(Object *obj);
void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 arg7, f32 scale);
void partUpdateTriggers(Object *obj, s32 updateRate);

void zombieFlobInit(Object *obj, ZombieFlobEntry *entry) {
    ZombieFlob *flob;

    flob = (ZombieFlob *) obj->racer;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = 0.0f;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.rotation.z_rotation = mathRnd(0, 0xFFFF);
    obj->segment.unk28 = 0.0f;
    hitInitObjectHit(obj, entry->damage << 8, 1, 2, 0, 0, 0, 16.0f, 16.0f, 1.0f, 0.75f, 17);
    flob->timer = objTvTimes(entry->lifetime * 6);
    flob->damage = entry->damage;
    flob->owner = entry->owner;
    flob->spin = mathRnd(-128, 127);
    flob->point = entry->point;
    flob->attached = TRUE;
    OBJ_COLLISION(obj)->flags &= ~COLLISION_EXPIRED;
}

void zombieFlobControl(Object *obj, s32 updateRate) {
    ZombieFlob *flob;
    FlobCollision *collision;
    FlobModelInstance *model;

    flob = (ZombieFlob *) obj->racer;
    collision = OBJ_COLLISION(obj);
    runlinkSetDestructTimer(rl___MODULE00153, 2, 2);
    if (flob->timer > 0 && !(collision->flags & COLLISION_EXPIRED)) {
        flob->timer -= updateRate;
    } else {
        if (updateRate * 4 < obj->segment.opacity) {
            obj->segment.opacity -= updateRate * 4;
        } else {
            objFreeObject(obj);
        }
        return;
    }
    PROJECTILE_ANGLES(obj->segment.trans.rotation.y_rotation, obj->segment.trans.rotation.x_rotation,
                      obj->segment.unk1C, obj->segment.unk20, obj->segment.unk24, -0x8000);
    obj->segment.trans.rotation.z_rotation += flob->spin * 14;
    if (flob->attached) {
        model = OBJ_MODEL(flob->owner);
        obj->unk84 = 0;
        if (model != NULL) {
            if (model->needsUpdate) {
                SquaddieLightAndAnimate(flob->owner);
            }
            obj->segment.trans.x_position = model->points[flob->point].x;
            obj->segment.trans.y_position = model->points[flob->point].y;
            obj->segment.trans.z_position = model->points[flob->point].z;
        }
    } else {
        if (collision->hitCount != 0 && !(collision->flags & COLLISION_GROUNDED)) {
            bloodSpurtAdd(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                          -collision->normal.x, -collision->normal.y, -collision->normal.z,
                          OBJ_SHADING(obj)->brightness * 255.0f, 1, 1.0f);
        }
        if (!(collision->flags & COLLISION_GROUNDED) && 2.0f < collision->unk14) {
            obj->unk84 = 1;
            partUpdateTriggers(obj, updateRate);
        } else if ((collision->flags & COLLISION_GROUNDED) &&
                   10.0f < collision->surfaceY - obj->segment.trans.y_position) {
            obj->unk84 = 8;
            partUpdateTriggers(obj, updateRate);
        } else {
            obj->unk84 = 0;
        }
    }
}
