// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objTvTimes rl_objTvTimes
#define hitPlayer rl_hitPlayer

#include "common.h"
#include "objects.h"
#include "runLink.h"

typedef struct RefuelEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 radius;
    /* 0x0B */ s8 minY;
    /* 0x0C */ s8 maxY;
    /* 0x0D */ u8 maxFuel; // Seconds.
    /* 0x0E */ s8 uses;
} RefuelEntry;

typedef struct Refuel {
    /* 0x00 */ f32 radius;
    /* 0x04 */ f32 minY;
    /* 0x08 */ f32 maxY;
    /* 0x0C */ Object *player; // Player in range on the last update. Skipped once when uses are limited.
    /* 0x10 */ s16 uses;       // Negative for unlimited.
    /* 0x12 */ s16 maxFuel;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ u8 unk1C;
} Refuel;

typedef struct RefuelPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x58A];
    /* 0x58C */ s16 fuel;
    /* 0x58E */ u8 pad58E[0x4];
    /* 0x592 */ s16 unk592;
} RefuelPlayer;

s32 __MODULE00100 = 100;

extern s32 rl___MODULE00100;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);

void refuelInit(Object *obj, RefuelEntry *entry) {
    Refuel *refuel;

    refuel = (Refuel *) obj->racer;
    refuel->radius = (u32) entry->radius;
    refuel->minY = obj->segment.trans.y_position + entry->minY;
    refuel->maxY = obj->segment.trans.y_position + entry->maxY;
    refuel->player = NULL;
    refuel->uses = entry->uses;
    if (refuel->uses == 0) {
        refuel->uses = -1;
    }
#ifdef VERSION_pal
    refuel->maxFuel = entry->maxFuel * 50;
#else
    refuel->maxFuel = entry->maxFuel * 60;
#endif
    refuel->unk14 = 0;
    refuel->unk18 = 0;
    refuel->unk1C = 0;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    obj->unk88 = 0;
}

void refuelControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 count;
    s32 fuel;
    f32 dx;
    f32 dz;
    f32 y;
    RefuelPlayer *player;
    Object *playerObj;
    Object *players[8];
    Object *lastPlayer;
    Refuel *refuel;

    refuel = (Refuel *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00100, 2, 2);
    lastPlayer = refuel->player;
    refuel->player = NULL;
    fuel = objTvTimes(updateRate * 6);
    if (refuel->uses != 0) {
        count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                          300.0f, 1, players);
        if (count != 0) {
            for (i = 0; i < count; i++) {
                if (refuel->uses < 0 || lastPlayer != players[i]) {
                    playerObj = players[i];
                    dx = playerObj->segment.trans.x_position - obj->segment.trans.x_position;
                    dz = playerObj->segment.trans.z_position - obj->segment.trans.z_position;
                    y = playerObj->segment.trans.y_position;
                    if (dx * dx + dz * dz < refuel->radius * refuel->radius && y < refuel->maxY && refuel->minY < y) {
                        player = (RefuelPlayer *) playerObj->racer;
                        if (player->fuel < refuel->maxFuel && (player->character & 4)) {
                            player->fuel += fuel;
#ifdef VERSION_pal
                            player->unk592 = 300;
#else
                            player->unk592 = 360;
#endif
                            if (refuel->maxFuel < player->fuel) {
                                player->fuel = refuel->maxFuel;
                            }
                        }
                        refuel->player = players[i];
                        if (refuel->uses > 0) {
                            refuel->uses--;
                        }
                    }
                }
            }
        }
    }
}
