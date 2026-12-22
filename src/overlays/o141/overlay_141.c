// RunLink resolves these imports on load. Keep the original header prototypes.
#define DoesSquaddieWantToFire rl_DoesSquaddieWantToFire
#define TryToSetMission rl_TryToSetMission
#define UpdateOrSetAnim rl_UpdateOrSetAnim
#define TryToSetAnim rl_TryToSetAnim
#define TryToUpdateAnim rl_TryToUpdateAnim
#define mathRnd rl_mathRnd
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define iDeltaTime rl_iDeltaTime

#include "common.h"
#include "math/math.h"

#define MISSION_FIRE 5
#define MISSION_NO_FIRE 20

#define DRAGONFLY_DESCENDING 1

// Placement data of the object that owns the dragonfly. Lengths are in units of 16.
typedef struct DragonflySetup {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s8 offsetX;
    /* 0x11 */ s8 offsetY;
    /* 0x12 */ s8 offsetZ;
    /* 0x13 */ u8 radius;
    /* 0x14 */ u8 height;
} DragonflySetup;

// DragonflyMover and DragonflyTilt use the first halfword differently.
typedef struct DragonflyData {
    union {
        /* 0x00 */ s16 flags;
        /* 0x00 */ s16 tilt;
    };
    /* 0x02 */ s16 angle;
} DragonflyData;

typedef struct Squaddie {
    /* 0x00 */ u32 pad0_27 : 5;
    /*      */ u32 wingsBeating : 1;
    /*      */ u32 pad0_0 : 26;
    /* 0x04 */ u8 pad4[0x16];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionState;
    /* 0x1C */ u8 pad1C[0x8];
    /* 0x24 */ Object *owner;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0x64];
    /* 0xA8 */ DragonflyData dragonfly;
} Squaddie;

extern s32 iDeltaTime;

s32 DoesSquaddieWantToFire(f32 arg0, f32 arg1, s16 maxAngle);
s32 TryToSetMission(s32 priority, s32 mission, u8 arg2, u8 arg3, u8 arg4);
s32 UpdateOrSetAnim(s32 anim, f32 speed, s32 arg2);
s32 TryToSetAnim(s32 slot, s32 anim, s32 arg2, s32 arg3);
s32 TryToUpdateAnim(s32 slot, f32 speed);

void BTSBDragonfly(Object *obj) {
    Squaddie *squad;

    squad = (Squaddie *) obj->racer;
    if (squad->mission != MISSION_NO_FIRE && DoesSquaddieWantToFire(0.0f, 0.0f, 0x7FFF)) {
        if (squad->mission != MISSION_FIRE && TryToSetMission(4, MISSION_FIRE, 0, 0, 0)) {
            UpdateOrSetAnim(6, 1.0f, 5);
        }
    }
}

void DragonflyMover(Object *obj) {
    Squaddie *squad;
    Object *owner;
    DragonflySetup *setup;
    DragonflyData *dragonfly;
    f32 top;
    f32 bottom;
    s16 angle;
    f32 radius;

    squad = (Squaddie *) obj->racer;
    owner = squad->owner;
    setup = (DragonflySetup *) owner->racer;
    dragonfly = &squad->dragonfly;
    top = owner->segment.trans.y_position + (setup->offsetY << 4) + (setup->height << 4);
    bottom = owner->segment.trans.y_position + (setup->offsetY << 4) - (setup->height << 4);
    if (obj->segment.trans.y_position >= top) {
        if (!(dragonfly->flags & DRAGONFLY_DESCENDING)) {
            dragonfly->flags |= DRAGONFLY_DESCENDING;
            TryToSetAnim(0, 16, 0, 0);
        }
    } else if (obj->segment.trans.y_position <= bottom) {
        if (dragonfly->flags & DRAGONFLY_DESCENDING) {
            dragonfly->flags &= ~DRAGONFLY_DESCENDING;
            TryToSetAnim(0, 17, 0, 0);
            angle = mathRnd(0, 0xFFFF);
            radius = mathRnd(-(setup->radius << 4), setup->radius << 4);
            squad->target.x = (Cosf(angle) * radius) + (owner->segment.trans.x_position + (setup->offsetX << 4));
            squad->target.z = (Sinf(angle) * radius) + (owner->segment.trans.z_position + (setup->offsetZ << 4));
        }
    }
    if (dragonfly->flags & DRAGONFLY_DESCENDING) {
        squad->target.y = bottom - 10.0f;
        obj->unk84 = 0;
    } else {
        squad->target.y = top + 10.0f;
        obj->unk84 = 8;
    }
    TryToUpdateAnim(0, 1.0f);
}

void DragonflyTilt(Object *obj, s16 **tiltList) {
    s16 *tilt;
    Squaddie *squad;
    DragonflyData *dragonfly;

    squad = (Squaddie *) obj->racer;
    tilt = *tiltList;
    dragonfly = &squad->dragonfly;
    if (!squad->wingsBeating) {
        *tilt++ = 40;
        *tilt++ = mathRnd(-700, 700);
        *tilt++ = 46;
        *tilt++ = mathRnd(-700, 700);
    } else {
        *tilt++ = 40;
        *tilt++ = dragonfly->tilt;
        *tilt++ = 46;
        *tilt++ = -dragonfly->tilt;
        dragonfly->angle += iDeltaTime * 17677;
        dragonfly->tilt = Sinf(dragonfly->angle) * 3100.0f;
    }
    *tiltList = tilt;
}
