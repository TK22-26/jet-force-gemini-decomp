// RunLink resolves these imports on load. Keep the original header prototypes.
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define iDeltaTime rl_iDeltaTime
#define mathRnd rl_mathRnd
#define squadsFireWeapon rl_squadsFireWeapon
#define objTvTimes rl_objTvTimes
#define Sinf rl_Sinf
#define Cosf rl_Cosf

#include "common.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"

#define ANT_SHIP_NEAR_RANGE 600
#define ANT_SHIP_FIRE_RANGE 2400

typedef struct AntShipData {
    /* 0x00 */ u16 moveTimer;
    /* 0x02 */ u16 movesLeft;
    /* 0x04 */ u16 attacking;
    /* 0x06 */ s16 angle;
} AntShipData;

typedef struct Squaddie {
    /* 0x00 */ u32 pad0_7 : 25;
    /*      */ u32 barrel : 1;
    /*      */ u32 pad0_0 : 6;
    /* 0x04 */ u8 pad4[0x34];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0xC];
    /* 0x50 */ u8 shots;
    /* 0x51 */ u8 shotTimer;
    /* 0x52 */ u8 pad52[0x56];
    /* 0xA8 */ AntShipData antShip;
} Squaddie;

extern s32 iDeltaTime;
extern s32 rl___MODULE00138;

Object *squadsGetClosestPlayer(void);
void squadsFireWeapon(s32 arg0, s32 arg1, s16 arg2);

s32 __MODULE00138 = 138;

void AntShipMover(Object *obj) {
    Squaddie *squad;
    Object *player;
    AntShipData *ship;
    u32 range;

    squad = (Squaddie *) obj->racer;
    ship = &squad->antShip;
    player = squadsGetClosestPlayer();
    range = SQ(obj->segment.trans.x_position - player->segment.trans.x_position) +
            SQ(obj->segment.trans.z_position - player->segment.trans.z_position);
    runlinkSetDestructTimer(rl___MODULE00138, 2, 2);
    if (ship->attacking) {
        squad->target.x = player->segment.trans.x_position;
        squad->target.y = player->segment.trans.y_position + 400.0f;
        squad->target.z = player->segment.trans.z_position;
        if (range < ANT_SHIP_NEAR_RANGE * ANT_SHIP_NEAR_RANGE) {
            ship->attacking = FALSE;
            ship->movesLeft = mathRnd(7, 12);
            goto nextMove;
        } else if (range < ANT_SHIP_FIRE_RANGE * ANT_SHIP_FIRE_RANGE) {
            if (squad->shotTimer > iDeltaTime) {
                squad->shotTimer -= iDeltaTime;
            } else {
                squadsFireWeapon(squad->barrel, 0, 0);
                squad->barrel ^= 1;
                squad->shotTimer = objTvTimes(12);
            }
            squad->target.y = player->segment.trans.y_position + 200.0f;
        }
    } else {
        if (ship->moveTimer > iDeltaTime) {
            ship->moveTimer -= iDeltaTime;
        } else {
        nextMove:
            if (ship->movesLeft == 0) {
                ship->attacking = TRUE;
                squad->shotTimer = 0;
                return;
            }
            ship->movesLeft--;
            ship->angle = mathRnd(-7500, 7500) - 0x8000;
            ship->moveTimer = objTvTimes(mathRnd(25, 40));
        }
        squad->target.x = (Sinf(obj->segment.trans.rotation.x + ship->angle) * 1000.0f) + obj->segment.trans.x_position;
        squad->target.y = player->segment.trans.y_position + 400.0f;
        squad->target.z = (Cosf(obj->segment.trans.rotation.x + ship->angle) * 1000.0f) + obj->segment.trans.z_position;
        obj->segment.trans.rotation.y = 0;
    }
}
