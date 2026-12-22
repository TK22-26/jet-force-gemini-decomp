// RunLink resolves these imports on load. Keep the original header prototypes.
#define DoesSquaddieWantToFire rl_DoesSquaddieWantToFire
#define mathRnd rl_mathRnd
#define TryToSetMission rl_TryToSetMission
#define TryToSetAnim rl_TryToSetAnim
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define GetBaddyData rl_GetBaddyData
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define GetRange rl_GetRange
#define squadsFireWeapon rl_squadsFireWeapon
#define squadsGetFormationPosition rl_squadsGetFormationPosition
#define ClearMissionFields rl_ClearMissionFields

#include "common.h"
#include "math/math.h"
#include "objects.h"

#define MISSION_CORKSCREW 18

// Placement data of the object that owns the squaddie.
typedef struct CorkScrewSetup {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ u8 attackChance;
} CorkScrewSetup;

typedef struct Squaddie {
    /* 0x00 */ u32 pad0_7 : 25;
    /*      */ u32 barrel : 1;
    /*      */ u32 rolling : 1;
    /*      */ u32 pad0_0 : 5;
    /* 0x04 */ u8 pad4[0x11];
    /* 0x15 */ u8 index;
    /* 0x16 */ u8 pad16[0x4];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionState;
    /* 0x1C */ u8 pad1C[0x8];
    /* 0x24 */ Object *owner;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0xC];
    /* 0x50 */ u8 shots;
    /* 0x51 */ u8 shotTimer;
    /* 0x52 */ u8 rollTimer;
    /* 0x53 */ s8 rollSpeed;
    /* 0x54 */ u8 pad54[0x10];
    /* 0x64 */ Object *enemy;
} Squaddie;

typedef struct BaddyData {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ u32 pad24_7 : 25;
    /*      */ u32 twinBarrels : 1;
    /*      */ u32 pad24_0 : 6;
} BaddyData;

s32 DoesSquaddieWantToFire(f32 arg0, f32 arg1, s16 maxAngle);
s32 TryToSetMission(s32 priority, s32 mission, u8 arg2, u8 arg3, u8 arg4);
s32 TryToSetAnim(s32 slot, s32 anim, s32 arg2, s32 arg3);
Object *squadsGetClosestPlayer(void);
BaddyData *GetBaddyData(Object *obj);
void squadsFireWeapon(s32 arg0, s32 arg1, s16 arg2);
void squadsGetFormationPosition(Object *arg0, s32 index, f32 *x, f32 *y, f32 *z);
void ClearMissionFields(s32 priority, s32 arg1);

void BTSBGalaxianCorkScrew(Object *obj) {
    Squaddie *squad;
    Object *owner;
    CorkScrewSetup *setup;
    s32 roll;

    squad = (Squaddie *) obj->racer;
    owner = squad->owner;
    setup = (CorkScrewSetup *) owner->racer;
    if (DoesSquaddieWantToFire(0.0f, 0.0f, 0x7FFF)) {
        roll = mathRnd(0, 50);
        if (mathRnd(0, 50) + roll < setup->attackChance && squad->mission != MISSION_CORKSCREW) {
            if (TryToSetMission(5, MISSION_CORKSCREW, 0, 0, 0)) {
                TryToSetAnim(6, 18, 5, 0);
            }
        }
    }
}

void CorkScrewAttackMover(Object *obj, f32 *x, f32 *y, f32 *z) {
    Squaddie *squad;
    Object *player;
    BaddyData *baddy;
    Object *owner;
    s16 angle;
    s16 radius;

    squad = (Squaddie *) obj->racer;
    player = squadsGetClosestPlayer();
    baddy = GetBaddyData(obj);
    owner = squad->owner;
    squad->enemy = player;
    if (squad->rollTimer) {
        squad->rollTimer--;
        obj->segment.trans.rotation.z += squad->rollSpeed << 11;
    } else {
        squad->rolling = FALSE;
    }
    switch (squad->missionState) {
        case 1:
            angle = mathRnd(-0x2000, 0x2000) + player->segment.trans.rotation.x;
            radius = mathRnd(550, 650);
            squad->target.x = player->segment.trans.x_position - (Sinf(angle) * radius);
            squad->target.y = player->segment.trans.y_position + mathRnd(60, 200);
            squad->target.z = player->segment.trans.z_position - (Cosf(angle) * radius);
            squad->missionState = 2;
            squad->rollTimer = 32;
            squad->rollSpeed = mathRnd(-2, 3);
            if (squad->rollSpeed == 0) {
                squad->rollSpeed = -3;
            }
            squad->rolling = TRUE;
            break;
        case 2:
            *x = squad->target.x;
            *y = squad->target.y;
            *z = squad->target.z;
            if (GetRange(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                         *x, *y, *z) < 200.0f) {
                squad->missionState = 3;
            }
            break;
        case 3:
            *x = player->segment.trans.x_position;
            *y = player->segment.trans.y_position + 80.0f;
            *z = player->segment.trans.z_position;
            if (GetRange(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                         *x, *y, *z) < 600.0f) {
                squad->missionState = 4;
                squad->shots = 6;
                squad->shotTimer = 1;
            }
            break;
        case 4:
            *x = player->segment.trans.x_position;
            *y = player->segment.trans.y_position + 80.0f;
            *z = player->segment.trans.z_position;
            squad->shotTimer--;
            if (squad->shotTimer == 0) {
                squadsFireWeapon(squad->barrel, 0, 0);
                if (baddy->twinBarrels) {
                    squad->barrel ^= 1;
                }
                squad->shotTimer = 2;
                squad->shots--;
                if (squad->shots == 0) {
                    angle = mathRnd(-0x2000, 0x2000) + player->segment.trans.rotation.x;
                    radius = 800;
                    squad->target.x = player->segment.trans.x_position - (Sinf(angle) * radius);
                    squad->target.y = player->segment.trans.y_position + mathRnd(600, 650);
                    squad->target.z = player->segment.trans.z_position - (Cosf(angle) * radius);
                    squad->missionState = 6;
                }
            }
            break;
        case 6:
            *x = squad->target.x;
            *y = squad->target.y;
            *z = squad->target.z;
            if (GetRange(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                         *x, *y, *z) < 200.0f) {
                squad->missionState = 7;
            }
            break;
        case 7:
            squadsGetFormationPosition(owner, squad->index, x, y, z);
            if (GetRange(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                         *x, *y, *z) < 200.0f) {
                ClearMissionFields(1, 200);
            }
            break;
    }
}

s32 CorkScrewAttackFacer(Object *obj, UNUSED s16 *heading, UNUSED f32 x, UNUSED f32 z) {
    Squaddie *squad;

    squad = (Squaddie *) obj->racer;
    if (squad->missionState < 5) {
        return 2;
    }
    return 0;
}
