// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define mathRnd rl_mathRnd
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objMoveXYZ rl_objMoveXYZ
#define partUpdateTriggers rl_partUpdateTriggers
#define trackNearestIntersection rl_trackNearestIntersection
#define levelGetLevel rl_levelGetLevel
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "audio.h"
#include "level.h"
#include "math/math.h"
#include "runLink.h"
#include "track.h"

typedef enum HitFragmentState {
    HITFRAGMENT_FLYING,
    HITFRAGMENT_HIT_GROUND,
    HITFRAGMENT_HIT_SPECIAL, // Surface has flag 0x2000 without 0x8000.
    HITFRAGMENT_DESTROYED,
    HITFRAGMENT_EXPIRED
} HitFragmentState;

typedef struct HitFragmentEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ Vec2s rotation;
    /* 0x0E */ s16 lifetime;
    /* 0x10 */ f32 scale;
    /* 0x14 */ f32 speed;
    /* 0x18 */ f32 gravity;
    /* 0x1C */ s8 unk1C;
    /* 0x20 */ s32 unk20;
} HitFragmentEntry;

typedef struct HitFragment {
    /* 0x00 */ f32 gravity;
    /* 0x04 */ s16 lifetime;
    /* 0x06 */ u8 spin;
    /* 0x07 */ u8 opacity;
    /* 0x08 */ s8 unk8;
    /* 0x0C */ s32 unkC;
} HitFragment;

typedef struct HitFragmentHeader {
    /* 0x00 */ f32 scale;
} HitFragmentHeader;

typedef struct HitFragmentLevel {
    /* 0x00 */ u8 pad0[0xE2];
    /* 0xE2 */ u8 unkE2;
} HitFragmentLevel;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ u8 pad10[0x14];
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

s32 __MODULE00097 = 97;

extern s32 rl___MODULE00097;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void partUpdateTriggers(Object *obj, s32 updateRate);
void objFreeObject(Object *obj);

void hitfragmentInit(Object *obj, HitFragmentEntry *entry) {
    HitFragment *fragment;

    fragment = (HitFragment *) obj->racer;
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->segment.unk24 = -entry->speed;
    mathOneFloatPY((Vec3s *) &entry->rotation, (Vec3f *) &obj->segment.unk1C);
    obj->segment.trans.scale = ((HitFragmentHeader *) obj->segment.header)->scale * entry->scale;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    fragment->gravity = -entry->gravity;
#else
    fragment->gravity = entry->gravity;
#endif
    fragment->lifetime = entry->lifetime;
    fragment->spin = mathRnd(8, 16);
    fragment->opacity = 255;
    fragment->unk8 = entry->unk1C;
    fragment->unkC = entry->unk20;
    if (obj->unk4C != NULL) {
        hitInitObjectHit(obj, 0x100, 1, 4, 0, 0, 0, 200.0f, 200.0f, -1.0f, 1.0f, 17);
    }
}

void hitfragmentControl(Object *obj, s32 updateRate) {
    TrackIntersection hit;
    HitFragment *fragment;
    Vec3f oldPosition;
    f32 rate;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 dx;
    f32 dy;
    f32 dz;
#endif
    s32 spin;
    u32 state;
    s32 sound;

    runlinkSetDestructTimer(rl___MODULE00097, 2, 2);
    fragment = (HitFragment *) obj->racer;
    fragment->lifetime -= updateRate;
    spin = fragment->spin * updateRate;
    obj->segment.trans.rotation.y_rotation += spin << 6;
    obj->segment.trans.rotation.x_rotation += spin << 7;
    obj->segment.trans.rotation.z_rotation += spin << 5;
    if (obj->unk4C != NULL && obj->unk4C->unk6 <= 0) {
        state = HITFRAGMENT_DESTROYED;
    } else if (fragment->lifetime <= 0) {
        state = HITFRAGMENT_EXPIRED;
    } else {
        state = HITFRAGMENT_FLYING;
    }
    if (state == HITFRAGMENT_FLYING) {
        rate = updateRate;
        if (fragment->lifetime < 16) {
            fragment->opacity = fragment->lifetime << 4;
        }
        oldPosition.x = obj->segment.trans.x_position;
        oldPosition.y = obj->segment.trans.y_position;
        oldPosition.z = obj->segment.trans.z_position;
#if defined(VERSION_pal) || defined(VERSION_jpn)
#ifdef VERSION_pal
        dy = obj->segment.unk20 * rate + 0.5f * fragment->gravity * rate * rate * 1.44f;
        obj->segment.unk20 += fragment->gravity * rate * 1.2f;
#else
        dy = obj->segment.unk20 * rate + 0.5f * fragment->gravity * rate * rate;
        obj->segment.unk20 += fragment->gravity * rate;
#endif
        dx = obj->segment.unk1C * rate;
        dz = obj->segment.unk24 * rate;
        objMoveXYZ(obj, dx, dy, dz);
#else
        objMoveXYZ(obj, obj->segment.unk1C * rate, obj->segment.unk20 * rate, obj->segment.unk24 * rate);
        obj->segment.unk20 -= rate * fragment->gravity;
#endif
        obj->unk84 = 1;
        partUpdateTriggers(obj, updateRate);
        if (trackNearestIntersection(obj, &oldPosition, &obj->segment.trans.position, &hit, 0, 0)) {
            objMoveXYZ(obj, hit.position.x - obj->segment.trans.x_position,
                       hit.position.y - obj->segment.trans.y_position, hit.position.z - obj->segment.trans.z_position);
            obj->segment.trans.rotation.z_rotation = obj->segment.trans.rotation.x_rotation =
                obj->segment.trans.rotation.y_rotation = 0;
            state = HITFRAGMENT_HIT_GROUND;
            if ((hit.surfaceFlags & 0x2000) && !(hit.surfaceFlags & 0x8000)) {
                state = HITFRAGMENT_HIT_SPECIAL;
            }
        }
    }
    if (state != HITFRAGMENT_FLYING) {
        switch (state) {
            default:
                obj->unk84 = 2;
                sound = -1;
                break;
            case HITFRAGMENT_HIT_GROUND:
                obj->unk84 = 2;
                if (((HitFragmentLevel *) levelGetLevel())->unkE2 == 0) {
                    sound = 0x16;
                } else {
                    sound = 0xF;
                }
                break;
            case HITFRAGMENT_HIT_SPECIAL:
                obj->unk84 = 12;
                sound = 0x9E;
                break;
            case HITFRAGMENT_DESTROYED:
                obj->unk84 = 2;
                sound = 0xF;
                break;
        }
        if (sound >= 0) {
            amSndPlayXYZ(sound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
        }
        partUpdateTriggers(obj, updateRate);
        objFreeObject(obj);
    }
}
