// RunLink resolves these imports on load. Keep the original names below.
#define DoesSquaddieWantToFire rl_DoesSquaddieWantToFire
#define TryToSetMission rl_TryToSetMission
#define squadsFireWeapon rl_squadsFireWeapon
#define ClearMissionFields rl_ClearMissionFields
#define iDeltaTime rl_iDeltaTime

#include "common.h"

#define MISSION_TURRET_FIRE 22

typedef struct TurretData {
    /* 0x00 */ s16 angle;
    /* 0x02 */ s16 speed;
} TurretData;

typedef struct Squaddie {
    /* 0x00 */ u32 pad0_7 : 25;
    /*      */ u32 barrel : 1;
    /*      */ u32 pad0_0 : 6;
    /* 0x04 */ u8 pad4[0x16];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionState;
    /* 0x1C */ u8 pad1C[0x1C];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0xC];
    /* 0x50 */ u8 shots;
    /* 0x51 */ u8 shotTimer;
    /* 0x52 */ u8 pad52[0x56];
    /* 0xA8 */ TurretData turret;
} Squaddie;

extern s32 iDeltaTime;

s32 DoesSquaddieWantToFire(f32 arg0, f32 arg1, s16 maxAngle);
s32 TryToSetMission(s32 priority, s32 mission, u8 arg2, u8 arg3, u8 arg4);
void squadsFireWeapon(s32 arg0, s32 arg1, s16 arg2);
void ClearMissionFields(s32 priority, s32 arg1);

void BTSBGunTurret(Object *obj) {
    Squaddie *squad;

    squad = (Squaddie *) obj->racer;
    if (DoesSquaddieWantToFire(0.0f, 0.0f, 0x2000) && squad->mission != MISSION_TURRET_FIRE) {
        TryToSetMission(4, MISSION_TURRET_FIRE, 0, 0, 0);
    }
}

void TurretFireMover(Object *obj, f32 *x, f32 *y, f32 *z) {
    Squaddie *squad;
    TurretData *turret;

    squad = (Squaddie *) obj->racer;
    *x = squad->target.x;
    *y = squad->target.y;
    *z = squad->target.z;
    turret = &squad->turret;
    switch (squad->missionState) {
        case 1:
            turret->speed += iDeltaTime * 123;
            if (turret->speed > 9752) {
                turret->speed = 9753;
                squad->shots = 24;
                squad->shotTimer = 2;
                squad->missionState = 4;
            }
            break;
        case 4:
            squad->shotTimer--;
            if (squad->shotTimer == 0) {
                squadsFireWeapon(0, 0, 0);
                squad->barrel ^= 1;
                squad->shotTimer = 2;
                squad->shots--;
                if (squad->shots == 0) {
                    squad->missionState = 5;
                }
            }
            break;
        case 5:
            turret->speed -= iDeltaTime * 123;
            if (turret->speed <= 0) {
                ClearMissionFields(1, 0);
                turret->speed = 0;
            }
            break;
    }
    turret->angle += turret->speed;
}
