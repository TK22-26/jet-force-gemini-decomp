// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define hitInitObjectHit rl_hitInitObjectHit
#define objTvTimes rl_objTvTimes
#define explosionStart rl_explosionStart
#define amSndPlayXYZ rl_amSndPlayXYZ
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define objFreeObject rl_objFreeObject
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define SquaddieLightAndAnimate rl_SquaddieLightAndAnimate
#define texAnimateSprite rl_texAnimateSprite
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "textures.h"
#include "track.h"

#define SOUND_GRENADE_EXPLODE 0x22

#define COLLISION_GROUNDED 1
#define COLLISION_RESTING 2

#define BEHAVIOR_PLAYER 1
#define BEHAVIOR_SQUADDIE 0x18

typedef struct GrenadeEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime; // Tenths of a second.
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
    /* 0x18 */ u8 attached;
    /* 0x19 */ u8 point;
} GrenadeEntry;

typedef struct Grenade {
    /* 0x00 */ Object *owner;
    /* 0x04 */ s32 animFlags; // Updated by texAnimateSprite.
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 spin;
    /* 0x0C */ u8 damage;
    /* 0x0D */ u8 attached; // Follows a point on the owner's model until released.
    /* 0x0E */ u8 point;
} Grenade;

// Collision results at Object + 0x7C.
typedef struct GrenadeCollision {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ u16 hitCount;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 surfaceY;
    /* 0x14 */ f32 speed;
} GrenadeCollision;

typedef struct GrenadeModelInstance {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s8 needsUpdate;
    /* 0x0B */ u8 padB[0x5D];
    /* 0x68 */ Vec3f *points;
} GrenadeModelInstance;

typedef struct GrenadeSprite {
    /* 0x00 */ u8 numberOfFrames;
} GrenadeSprite;

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ f32 unk4[7];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

#define OBJ_COLLISION(obj) ((GrenadeCollision *) (obj)->unk7C)
#define OBJ_SPRITE(obj) ((GrenadeSprite *) (obj)->sprites[0])
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_MODEL(obj) (((GrenadeModelInstance **) (obj)->sprites)[OBJ_MODEL_INDEX(obj)])

s32 __MODULE00102 = 102;

extern s32 rl___MODULE00102; // The same word, reached through the import table.

s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void squadsAddInterestingEvent(s32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6);
void objFreeObject(Object *obj);
void SquaddieLightAndAnimate(Object *obj);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void partUpdateTriggers(Object *obj, s32 updateRate);

extern void rl_grenadeDestroy(Object *obj); // grenadeControl calls this through the import table.

void grenadeInit(Object *obj, GrenadeEntry *entry) {
    Grenade *grenade;
    TrackIntersect result;
    Vec3f start;
    Vec3f end;
    f32 radius;

    grenade = (Grenade *) obj->racer;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    if (entry->attached) {
        obj->segment.unk24 = 0.0f;
        obj->segment.trans.rotation.y_rotation = 0;
        obj->segment.trans.rotation.x_rotation = 0;
        obj->segment.trans.rotation.z_rotation = 0;
    } else {
        obj->segment.unk24 = -1.0f;
        obj->segment.trans.rotation.y_rotation = entry->rotationY;
        obj->segment.trans.rotation.x_rotation = entry->rotationX;
        obj->segment.trans.rotation.z_rotation = mathRnd(0, 0xFFFF);
        obj->segment.unk28 = mathRnd(0, OBJ_SPRITE(obj)->numberOfFrames - 1);
        mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
        radius = 32.0f;
        start.x = obj->segment.trans.x_position - obj->segment.unk1C * radius;
        start.y = obj->segment.trans.y_position - obj->segment.unk20 * radius;
        start.z = obj->segment.trans.z_position - obj->segment.unk24 * radius;
        end.x = obj->segment.trans.x_position + obj->segment.unk1C * radius;
        end.y = obj->segment.trans.y_position + obj->segment.unk20 * radius;
        end.z = obj->segment.trans.z_position + obj->segment.unk24 * radius;
        radius = 16.0f;
        trackMakePolylist(1, &start, &end, &radius, 0, 0, 0);
        if (trackGetIntersect(NULL, &start, &end, radius, 1, &result)) {
            obj->segment.trans.x_position = end.x;
            obj->segment.trans.y_position = end.y;
            obj->segment.trans.z_position = end.z;
        }
#ifdef VERSION_pal
        entry->speed *= 1.2f;
#endif
        obj->segment.unk1C *= entry->speed;
        obj->segment.unk20 *= entry->speed;
        obj->segment.unk24 *= entry->speed;
    }
    hitInitObjectHit(obj, (entry->damage + 1) << 8, 1, 2, 0, 0, 0, 16.0f, 16.0f, 1.0f, 0.75f, 17);
    grenade->timer = objTvTimes(entry->lifetime * 6);
    grenade->damage = entry->damage;
    grenade->owner = entry->owner;
    grenade->animFlags = 13;
    grenade->attached = entry->attached;
    grenade->point = entry->point;
    OBJ_COLLISION(obj)->flags &= ~COLLISION_RESTING;
}

void grenadeDestroy(Object *obj) {
    s32 type;
    Object *owner;
    GrenadeCollision *collision;

    collision = OBJ_COLLISION(obj);
    type = 0;
    if (collision != NULL && (collision->flags & COLLISION_GROUNDED) &&
        10.0f < collision->surfaceY - obj->segment.trans.y_position) {
        type = 4;
    }
    owner = ((Grenade *) obj->racer)->owner;
    if (owner != NULL && owner->behaviorId != BEHAVIOR_PLAYER) {
        owner = NULL;
    }
    explosionStart(type, obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position, 8,
                   owner);
    amSndPlayXYZ(SOUND_GRENADE_EXPLODE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                 obj->segment.trans.z_position, 4, NULL);
    squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                              obj->segment.trans.z_position, 5, 1, 34);
    objFreeObject(obj);
}

void grenadeControl(Object *obj, s32 updateRate) {
    Grenade *grenade;
    f32 speed;
    GrenadeCollision *collision;
    GrenadeModelInstance *model;

    grenade = (Grenade *) obj->racer;
    collision = OBJ_COLLISION(obj);
    runlinkSetDestructTimer(rl___MODULE00102, 2, 2);
    grenade->timer -= updateRate;
    if (grenade->timer <= 0) {
        rl_grenadeDestroy(obj);
        return;
    }
    if (grenade->attached) {
        model = OBJ_MODEL(grenade->owner);
        obj->unk84 = 0;
        if (model != NULL) {
            if (model->needsUpdate && grenade->owner->behaviorId == BEHAVIOR_SQUADDIE) {
                SquaddieLightAndAnimate(grenade->owner);
            }
            obj->segment.trans.x_position = model->points[grenade->point].x;
            obj->segment.trans.y_position = model->points[grenade->point].y;
            obj->segment.trans.z_position = model->points[grenade->point].z;
        }
    } else {
        if (collision->flags & COLLISION_RESTING) {
            squadsAddInterestingEvent((s32) obj, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                      obj->segment.trans.z_position, 1, 2, 0);
        } else {
            speed = collision->speed * 0.25f;
            if (1.0f < speed) {
                speed = 1.0f;
            }
            grenade->spin += 256.0f * speed * updateRate;
            texAnimateSprite(obj->sprites[0], &grenade->animFlags, 10.0f * speed, &obj->segment.unk28, updateRate);
        }
        obj->segment.trans.rotation.z_rotation = grenade->spin;
        if (grenade->animFlags & 2) {
            obj->segment.trans.rotation.z_rotation += 0x8000;
        }
        if (!(collision->flags & COLLISION_GROUNDED) && 2.0f < collision->speed) {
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
