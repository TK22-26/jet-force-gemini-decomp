// RunLink resolves these imports on load. Keep the original header prototypes.
#define DoesSquaddieWantToFire rl_DoesSquaddieWantToFire
#define TryToSetMission rl_TryToSetMission
#define squadsFireWeapon rl_squadsFireWeapon
#define ClearMissionFields rl_ClearMissionFields
#define TryToSetAnim rl_TryToSetAnim
#define TryToUpdateAnim rl_TryToUpdateAnim
#define mathRnd rl_mathRnd
#define Cosf rl_Cosf
#define Sinf rl_Sinf

#include "common.h"
#include "math/math.h"

#define MISSION_FLOATER_FIRE 5

#define FLOATER_HAS_TARGET 1
#define FLOATER_DESCENDING 2

// Placement data of the object that owns the floater. Lengths are in units of 16.
typedef struct FloaterSetup {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ u8 fireChance;
    /* 0x0D */ u8 padD[0x3];
    /* 0x10 */ s8 offsetX;
    /* 0x11 */ s8 offsetY;
    /* 0x12 */ s8 offsetZ;
    /* 0x13 */ u8 radius;
    /* 0x14 */ u8 height;
} FloaterSetup;

typedef struct FloaterData {
    /* 0x00 */ s16 flags;
} FloaterData;

typedef struct Squaddie {
    /* 0x00 */ u8 pad0[0x1A];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionState;
    /* 0x1C */ u8 pad1C[0x8];
    /* 0x24 */ Object *owner;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0x64];
    /* 0xA8 */ FloaterData floater;
} Squaddie;

s32 DoesSquaddieWantToFire(f32 arg0, f32 arg1, s16 maxAngle);
s32 TryToSetMission(s32 priority, s32 mission, u8 arg2, u8 arg3, u8 arg4);
void squadsFireWeapon(s32 arg0, s32 arg1, s16 arg2);
void ClearMissionFields(s32 priority, s32 arg1);
s32 TryToSetAnim(s32 slot, s32 anim, s32 arg2, s32 arg3);
s32 TryToUpdateAnim(s32 slot, f32 speed);

void BTSBFloater(Object *obj) {
    Squaddie *squad;
    Object *owner;
    FloaterSetup *setup;
    s32 roll;

    squad = (Squaddie *) obj->racer;
    owner = squad->owner;
    setup = (FloaterSetup *) owner->racer;
    if (squad->mission != MISSION_FLOATER_FIRE && DoesSquaddieWantToFire(0.0f, 0.0f, 0x7FFF)) {
        if (TryToSetMission(4, MISSION_FLOATER_FIRE, 0, 0, 0)) {
            roll = mathRnd(0, 50);
            if (setup->fireChance >= mathRnd(0, 50) + roll) {
                squadsFireWeapon(0, 0, 0);
                squadsFireWeapon(1, 0, 0);
            }
            ClearMissionFields(1, 0);
        }
    }
}

void FloaterMover(Object *obj) {
    Squaddie *squad;
    Object *owner;
    FloaterSetup *setup;
    FloaterData *floater;
    f32 top;
    f32 bottom;
    s16 angle;
    f32 radius;

    squad = (Squaddie *) obj->racer;
    owner = squad->owner;
    setup = (FloaterSetup *) owner->racer;
    floater = &squad->floater;
    top = owner->segment.trans.y_position + (setup->offsetY << 4) + (setup->height << 4);
    bottom = owner->segment.trans.y_position + (setup->offsetY << 4) - (setup->height << 4);
    if (!(floater->flags & FLOATER_HAS_TARGET)) {
        angle = mathRnd(0, 0xFFFF);
        radius = mathRnd(-(setup->radius << 4), setup->radius << 4);
        squad->target.x = (Cosf(angle) * radius) + (owner->segment.trans.x_position + (setup->offsetX << 4));
        squad->target.z = (Sinf(angle) * radius) + (owner->segment.trans.z_position + (setup->offsetZ << 4));
        TryToSetAnim(0, 17, 0, 0);
        floater->flags = FLOATER_HAS_TARGET;
    }
    if (obj->segment.trans.y_position >= top) {
        if (!(floater->flags & FLOATER_DESCENDING)) {
            floater->flags |= FLOATER_DESCENDING;
            TryToSetAnim(0, 16, 0, 0);
        }
    } else if (obj->segment.trans.y_position <= bottom) {
        if (floater->flags & FLOATER_DESCENDING) {
            floater->flags &= ~FLOATER_DESCENDING;
            TryToSetAnim(0, 17, 0, 0);
            angle = mathRnd(0, 0xFFFF);
            radius = mathRnd(-(setup->radius << 4), setup->radius << 4);
            squad->target.x = (Cosf(angle) * radius) + (owner->segment.trans.x_position + (setup->offsetX << 4));
            squad->target.z = (Sinf(angle) * radius) + (owner->segment.trans.z_position + (setup->offsetZ << 4));
        }
    }
    if (floater->flags & FLOATER_DESCENDING) {
        squad->target.y = bottom - 10.0f;
        obj->unk84 = 0;
    } else {
        squad->target.y = top + 10.0f;
        obj->unk84 = 8;
    }
    TryToUpdateAnim(0, 1.0f);
}
