// RunLink resolves these imports on load. Keep the original header prototypes.
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objFreeObject rl_objFreeObject
#define mainGetGameFlag rl_mainGetGameFlag
#define objAnimDframe rl_objAnimDframe
#define texAnimateSprite rl_texAnimateSprite
#define hitPlayer rl_hitPlayer
#define mathRnd rl_mathRnd
#define partUpdateTriggers rl_partUpdateTriggers
#define mainGetGameCharacter rl_mainGetGameCharacter
#define instQueueMsg rl_instQueueMsg
#define amSndPlay rl_amSndPlay
#define mainSetGameFlag rl_mainSetGameFlag

#include "common.h"
#include "audio.h"
#include "main.h"
#include "math/math.h"
#include "runLink.h"
#include "textures.h"
#include "track.h"

#define OBJECT_HEALTH_CONTAINER 0xE9

#define SOUND_HEALTH_CONTAINER 0x1E7
#define SOUND_HEALTH_SMALL 0x228
#define SOUND_HEALTH_MEDIUM 0x229
#define SOUND_HEALTH_FULL 0x22A

#define GAMEFLAG_HEALTH_CONTAINER 0x2F // First of the flags that record collected containers.

#define MSG_HEALTH 0x84
#define MSG_HEALTH_CONTAINER 0x87
#ifdef VERSION_pal
#define MSG_HEALTH_CONTAINER_FULL 0x140
#define HEALTH_PICKUP_LIFETIME 400
#define HEALTH_TICKS_PER_SECOND 50
#else
#define MSG_HEALTH_CONTAINER_FULL 0x13F
#define HEALTH_TICKS_PER_SECOND 60
#ifdef VERSION_jpn
#define HEALTH_PICKUP_LIFETIME 720
#else
#define HEALTH_PICKUP_LIFETIME 480
#endif
#endif

#define HEALTH_UNIT 0x100
#define HEALTH_CONTAINER_MAX 12

typedef enum HealthPickupSize {
    HEALTHPICKUP_SMALL,
    HEALTHPICKUP_MEDIUM,
    HEALTHPICKUP_FULL
} HealthPickupSize;

typedef struct HealthPickupEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2;
    /* 0x03 */ u8 dropped; // 1 for a pickup that disappears after a while.
    /* 0x04 */ u8 pad4[0x6];
    /* 0x0A */ s8 size;
    /* 0x0B */ s8 respawnTime; // Seconds.
    /* 0x0C */ u8 flag;
} HealthPickupEntry;

typedef struct HealthPickup {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ u8 block;
    /* 0x0D */ u8 respawnTime; // Zero removes the pickup once collected.
    /* 0x0E */ s16 timer;
    /* 0x10 */ s16 lifetime; // Zero for a pickup that stays.
    /* 0x12 */ s16 objectId;
    /* 0x14 */ u8 flag;
} HealthPickup;

typedef struct PickupPlayer {
    /* 0x00 */ s8 playerIndex;
    /* 0x01 */ s8 character;
} PickupPlayer;

// Collision data at ObjectHeader + 0x50.
typedef struct ObjectCollision {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ f32 offsetY;
    /* 0x08 */ u8 pad8[0x4];
    /* 0x0C */ f32 radius;
} ObjectCollision;

typedef struct HealthPickupHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x4C];
    /* 0x50 */ ObjectCollision *collision;
} HealthPickupHeader;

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

#define OBJ_HEADER(obj) ((HealthPickupHeader *) (obj)->segment.header)
#define OBJ_BLOCK(obj) (*(s16 *) &(obj)->segment.pad2C[2])
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_OPACITY(obj) (*(s32 *) (obj)->pad8C) // Zero while waiting to respawn.

s32 __MODULE00104 = 104;

extern s32 rl___MODULE00104;

s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void objFreeObject(Object *obj);
s32 mainGetGameFlag(s32 flag);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
void partUpdateTriggers(Object *obj, s32 updateRate);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void instQueueMsg(PickupPlayer *player, s32 message);

void healthPickupInit(Object *obj, HealthPickupEntry *entry, s32 arg2) {
    HealthPickup *pickup;
    TrackIntersect result;
    Vec3f start;
    Vec3f end;
    f32 radius;
    f32 offsetY;

    pickup = (HealthPickup *) obj->racer;
    if (arg2 == 0 && entry->dropped != 1) {
        offsetY = OBJ_HEADER(obj)->collision->offsetY;
        radius = OBJ_HEADER(obj)->collision->radius;
        start.x = obj->segment.trans.x_position;
        start.y = obj->segment.trans.y_position + offsetY + radius;
        start.z = obj->segment.trans.z_position;
        end.x = obj->segment.trans.x_position;
        end.y = obj->segment.trans.y_position + offsetY - radius;
        end.z = obj->segment.trans.z_position;
        trackMakePolylist(1, &start, &end, &radius, 0x2000, 0, 0);
        if (trackGetIntersect(NULL, &start, &end, radius, 1, &result)) {
            obj->segment.trans.x_position = end.x;
            obj->segment.trans.y_position = end.y - offsetY;
            obj->segment.trans.z_position = end.z;
        }
    }
    pickup->position.x = obj->segment.trans.x_position;
    pickup->position.y = obj->segment.trans.y_position;
    pickup->position.z = obj->segment.trans.z_position;
    pickup->block = OBJ_BLOCK(obj);
    pickup->respawnTime = entry->respawnTime;
    pickup->timer = 0;
    pickup->lifetime = 0;
    pickup->objectId = entry->objectId;
    pickup->flag = entry->flag;
    if (entry->dropped == 1) {
        pickup->lifetime = HEALTH_PICKUP_LIFETIME;
    }
    obj->unk88 = entry->size;
    OBJ_OPACITY(obj) = 255;
    obj->segment.trans.scale = OBJ_HEADER(obj)->scale;
    if (obj->unk88 == HEALTHPICKUP_MEDIUM) {
        obj->segment.trans.scale *= 1.3f;
    }
    if (obj->unk88 == HEALTHPICKUP_FULL) {
        obj->segment.trans.scale *= 1.6f;
    }
}

void healthPickupControl(Object *obj, s32 updateRate) {
    s32 inRange;
    s32 count;
    s32 health;
    s32 flags;
    f32 dx;
    f32 dy;
    f32 dz;
    Object *players[8];
    PickupPlayer *player;
    MultiCharacter *character;
    ObjectHit *hit;
    HealthPickup *pickup;

    pickup = (HealthPickup *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00104, 2, 2);
    if (pickup->lifetime != 0) {
        pickup->lifetime -= updateRate;
        if (pickup->lifetime <= 0) {
            objFreeObject(obj);
            return;
        }
        if (pickup->lifetime < 128) {
            OBJ_OPACITY(obj) = pickup->lifetime * 2;
        }
    }
    if (OBJ_OPACITY(obj) == 0) {
        obj->segment.trans.x_position = pickup->position.x;
        obj->segment.trans.y_position = pickup->position.y;
        obj->segment.trans.z_position = pickup->position.z;
        OBJ_BLOCK(obj) = pickup->block;
        if (obj->unk7C != NULL) {
            *obj->unk7C |= 2;
        }
    }
    if (pickup->objectId == OBJECT_HEALTH_CONTAINER) {
        if (mainGetGameFlag(pickup->flag + GAMEFLAG_HEALTH_CONTAINER)) {
            objFreeObject(obj);
            return;
        }
        objAnimDframe(obj, 0.01f, updateRate);
    } else {
        flags = 9;
        texAnimateSprite(obj->sprites[OBJ_MODEL_INDEX(obj)], &flags, 12, &obj->segment.unk28, updateRate);
    }
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      250.0f, 0, players);
    inRange = FALSE;
    if (count != 0) {
        dx = obj->segment.trans.x_position - players[0]->segment.trans.x_position;
        dy = obj->segment.trans.y_position - players[0]->segment.trans.y_position;
        dz = obj->segment.trans.z_position - players[0]->segment.trans.z_position;
        if (dx * dx + dy * dy + dz * dz < 1024.0f) {
            inRange = TRUE;
        }
    }
    if (OBJ_OPACITY(obj) == 0) {
        pickup->timer -= updateRate;
        if (pickup->timer <= 0) {
            pickup->timer = 0;
            if (!inRange) {
                OBJ_OPACITY(obj) = updateRate;
            }
        }
    } else {
        OBJ_OPACITY(obj) += updateRate * 4;
        if (OBJ_OPACITY(obj) > 255) {
            OBJ_OPACITY(obj) = 255;
        }
        if (count != 0) {
            if (mathRnd(0, 1000) > 800) {
                obj->unk84 |= 1;
            } else {
                obj->unk84 &= ~1;
            }
            partUpdateTriggers(obj, updateRate);
            if (inRange) {
                hit = players[0]->unk4C;
                player = (PickupPlayer *) players[0]->racer;
                if (hit->unk6 >= HEALTH_UNIT) {
                    character = mainGetGameCharacter(player->playerIndex, player->character);
                    if (pickup->objectId == OBJECT_HEALTH_CONTAINER) {
                        if (character->unk2 < HEALTH_CONTAINER_MAX) {
                            character->unk2++;
                            hit->unk6 = (character->unk2 * 5 + 4) << 8;
                            instQueueMsg(player, MSG_HEALTH_CONTAINER);
                            amSndPlay(SOUND_HEALTH_CONTAINER, NULL);
                            health = character->unk2 * 5 + 4;
                            mainSetGameFlag(pickup->flag + GAMEFLAG_HEALTH_CONTAINER, 1);
                        } else {
                            instQueueMsg(player, MSG_HEALTH_CONTAINER_FULL);
                            return;
                        }
                    } else {
                        health = character->unk2 * 5 + 4;
                        switch (obj->unk88) {
                            case HEALTHPICKUP_MEDIUM:
                                hit->unk6 += 5 * HEALTH_UNIT;
                                amSndPlay(SOUND_HEALTH_MEDIUM, NULL);
                                break;
                            case HEALTHPICKUP_FULL:
                                hit->unk6 = health << 8;
                                amSndPlay(SOUND_HEALTH_FULL, NULL);
                                break;
                            default:
                                hit->unk6 += HEALTH_UNIT;
                                amSndPlay(SOUND_HEALTH_SMALL, NULL);
                                break;
                        }
                        instQueueMsg(player, obj->unk88 + MSG_HEALTH);
                    }
                    if (hit->unk6 > health << 8) {
                        hit->unk6 = health << 8;
                    }
                    if (pickup->respawnTime != 0) {
                        pickup->timer = pickup->respawnTime * HEALTH_TICKS_PER_SECOND;
                        OBJ_OPACITY(obj) = 0;
                    } else {
                        objFreeObject(obj);
                    }
                }
            }
        }
    }
}
