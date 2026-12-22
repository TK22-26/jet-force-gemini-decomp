// RunLink resolves these imports on load. Keep the original header prototypes.
#define raceGamePickups rl_raceGamePickups
#define raceGameSingleScreen rl_raceGameSingleScreen
#define objFreeObject rl_objFreeObject
#define hitPlayer rl_hitPlayer
#define sprintPickedUpOil rl_sprintPickedUpOil
#define sprintPickedUpBomb rl_sprintPickedUpBomb
#define sprintPickedUpBoost rl_sprintPickedUpBoost
#define sprintHitOilSlick rl_sprintHitOilSlick
#define sprintHitBomb rl_sprintHitBomb
#define amSndPlay rl_amSndPlay
#define amSndPlayXYZ rl_amSndPlayXYZ
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "audio.h"

#define OBJECT_OBSTACLE_1FB 0x1FB
#define OBJECT_PICKUP_OIL 0x275
#define OBJECT_PICKUP_BOMB 0x276
#define OBJECT_OBSTACLE_OIL 0x278
#define OBJECT_OBSTACLE_BOMB 0x279

#define PICKUPS_BOOST 1
#define PICKUPS_OIL 2
#define PICKUPS_BOMB 4

#define SOUND_OBSTACLE_BOMB 34
#define SOUND_PICKUP 403
#define SOUND_OBSTACLE_OIL 541

#define MAX_PLAYERS 4
#ifdef VERSION_pal
#define PICKUP_RESPAWN_TIME 300
#define PICKUP_TICKS_PER_SECOND 50
#else
#define PICKUP_RESPAWN_TIME 360
#define PICKUP_TICKS_PER_SECOND 60
#endif

// Object fields used by the race objects. The shared Object has padding at 0x8C.
typedef struct RaceObject {
    /* 0x00 */ ObjectSegment segment;
    /* 0x44 */ u8 pad44[0x6];
    /* 0x4A */ s16 objectId;
    /* 0x4C */ u8 pad4C[0x1C];
    /* 0x68 */ struct RaceObstacle *obstacle;
    /* 0x6C */ u8 pad6C[0x18];
    /* 0x84 */ s32 triggers;
    /* 0x88 */ s32 timer;
    /* 0x8C */ s32 opacity;
} RaceObject;

typedef struct RaceObstacle {
    /* 0x00 */ s32 timer;
    /* 0x04 */ Object *owner; // Ignored until it has moved clear.
} RaceObstacle;

typedef struct RacePickupEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 seconds;
} RacePickupEntry;

typedef struct RaceObstacleEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 timer;
    /* 0x0C */ Object *owner;
} RaceObstacleEntry;

typedef struct RacePlayer {
    /* 0x00 */ s8 playerIndex;
} RacePlayer;

extern s8 raceGamePickups;
extern s8 raceGameSingleScreen;

void objFreeObject(RaceObject *obj);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
void sprintPickedUpOil(s32 playerIndex);
void sprintPickedUpBomb(s32 playerIndex);
void sprintPickedUpBoost(s32 playerIndex);
void sprintHitOilSlick(Object *player);
void sprintHitBomb(Object *player);
void partUpdateTriggers(RaceObject *obj, s32 updateRate);

void racepickupInit(RaceObject *obj, RacePickupEntry *entry) {
    if (entry->seconds == 0) {
        obj->timer = 0;
        obj->opacity = 511;
    } else {
        obj->timer = entry->seconds * PICKUP_TICKS_PER_SECOND;
        obj->opacity = 255;
    }
}

void racepickupControl(RaceObject *obj, s32 updateRate) {
    s32 count;
    Object *players[MAX_PLAYERS];
    RacePlayer *player;

    if (obj->opacity > 255) {
        if (obj->objectId == OBJECT_PICKUP_OIL) {
            if (!(raceGamePickups & PICKUPS_OIL)) {
                objFreeObject(obj);
                return;
            }
        } else if (obj->objectId == OBJECT_PICKUP_BOMB) {
            if (!(raceGamePickups & PICKUPS_BOMB)) {
                objFreeObject(obj);
                return;
            }
        } else {
            if (!(raceGamePickups & PICKUPS_BOOST)) {
                objFreeObject(obj);
                return;
            }
        }
        obj->opacity = 255;
    }
    if (obj->opacity != 0) {
        obj->opacity += updateRate << 3;
        if (obj->opacity > 255) {
            obj->opacity = 255;
        }
    }
    if (!raceGameSingleScreen) {
        obj->segment.trans.rotation.x += updateRate << 9;
    } else {
        obj->segment.trans.rotation.y += updateRate << 9;
    }
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      64.0f, 1, players);
    if (obj->opacity == 0) {
        obj->timer += updateRate;
        if (count == 0 && obj->timer >= PICKUP_RESPAWN_TIME) {
            obj->timer = 0;
            obj->opacity = 1;
        }
    } else if (count != 0) {
        player = (RacePlayer *) players[0]->racer;
        switch (obj->objectId) {
            case OBJECT_PICKUP_OIL:
                sprintPickedUpOil(player->playerIndex);
                break;
            case OBJECT_PICKUP_BOMB:
                sprintPickedUpBomb(player->playerIndex);
                break;
            default:
                sprintPickedUpBoost(player->playerIndex);
                break;
        }
        if (raceGameSingleScreen) {
            amSndPlay(SOUND_PICKUP, NULL);
        } else {
            amSndPlayXYZ(SOUND_PICKUP, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
        }
        if (obj->timer == 0) {
            obj->opacity = 0;
        } else {
            objFreeObject(obj);
        }
    } else if (obj->timer != 0) {
        obj->timer -= updateRate;
        if (obj->timer <= 0) {
            objFreeObject(obj);
        } else if (obj->timer < 64) {
            obj->opacity = obj->timer << 2;
        }
    }
}

void raceobstacleInit(RaceObject *obj, RaceObstacleEntry *entry) {
    RaceObstacle *obstacle;

    obstacle = obj->obstacle;
    obstacle->timer = entry->timer;
    obstacle->owner = entry->owner;
#ifdef VERSION_jpn
    obj->timer = 1;
#endif
    obj->opacity = 255;
    if (!raceGameSingleScreen) {
        obj->segment.trans.scale *= 0.67f;
    }
}

void raceobstacleControl(RaceObject *obj, s32 updateRate) {
    RaceObstacle *obstacle;
    s32 count;
    s32 i;
    Object *players[MAX_PLAYERS];
    s32 touchingOwner;

#ifdef VERSION_jpn
    obstacle = obj->obstacle;
    if (obj->timer) {
        count = 0;
        touchingOwner = TRUE;
        obj->timer = 0;
    } else {
        count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                          64.0f, 0, players);
        touchingOwner = FALSE;
    }
#else
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      64.0f, 0, players);
    obstacle = obj->obstacle;
    touchingOwner = FALSE;
#endif
    if (count != 0) {
        i = count;
        count = 0;
        while (i--) {
            if (obstacle->owner == players[i]) {
                touchingOwner = TRUE;
            } else {
                count++;
                switch (obj->objectId) {
                    case OBJECT_OBSTACLE_OIL:
                        sprintHitOilSlick(players[i]);
                        break;
                    default:
                        sprintHitBomb(players[i]);
                        break;
                }
            }
        }
    }
    if (!touchingOwner) {
        obstacle->owner = NULL;
    }
    if (count == 0) {
        obstacle->timer -= updateRate;
        if (obstacle->timer <= 0) {
            objFreeObject(obj);
        } else if (obstacle->timer < 64) {
            obj->opacity = obstacle->timer << 2;
        }
    } else {
        switch (obj->objectId) {
            case OBJECT_OBSTACLE_OIL:
                amSndPlayXYZ(SOUND_OBSTACLE_OIL, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
                break;
            case OBJECT_OBSTACLE_1FB:
                amSndPlay(SOUND_OBSTACLE_OIL, NULL);
                break;
            case OBJECT_OBSTACLE_BOMB:
                obj->triggers = 1;
                partUpdateTriggers(obj, 2);
                if (raceGameSingleScreen) {
                    amSndPlay(SOUND_OBSTACLE_BOMB, NULL);
                } else {
                    amSndPlayXYZ(SOUND_OBSTACLE_BOMB, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                }
                break;
        }
        objFreeObject(obj);
    }
}
