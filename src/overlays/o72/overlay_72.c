// RunLink resolves these imports on load. Keep the original header prototypes.
#define objAnimSetMove rl_objAnimSetMove
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define mainGetGameFlag rl_mainGetGameFlag
#define objFreeObject rl_objFreeObject
#define hitPlayer rl_hitPlayer
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlGetWeaponDef rl_controlGetWeaponDef
#define amSndPlay rl_amSndPlay
#define mainSetGameFlag rl_mainSetGameFlag
#define instQueueMsg rl_instQueueMsg
#define objGetPlayerNo rl_objGetPlayerNo

#include "common.h"
#include "audio.h"
#include "charControl.h"
#include "main.h"
#include "runLink.h"

#define SOUND_AMMO_PICKUP 0x1E9
#define SOUND_CAPACITY_PICKUP 0x1EA

#define GAMEFLAG_CAPACITY_PICKUP 0x80 // First of the flags that record collected capacity pickups.

#define MSG_AMMO_SMALL 0x48
#define MSG_AMMO_LARGE 0x57
#define MSG_AMMO_REFILL 0x66
#define MSG_AMMO_CAPACITY 0x75

// Object IDs that share this behaviour.
typedef enum AmmoPickupType {
    AMMOPICKUP_SMALL = 0xCF,
    AMMOPICKUP_CAPACITY = 0xE7,
    AMMOPICKUP_REFILL = 0xE8,
    AMMOPICKUP_LARGE = 0x17E
} AmmoPickupType;

typedef struct AmmoPickupEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x8];
    /* 0x0A */ s8 respawnTime;
    /* 0x0B */ u8 weapon;
    /* 0x0C */ u8 rotation;
    /* 0x0D */ u8 padD;
    /* 0x0E */ u16 flag;
} AmmoPickupEntry;

typedef struct AmmoPickup {
    /* 0x00 */ s16 type;
    /* 0x02 */ u8 respawnTime; // Seconds. Zero removes the pickup once collected.
    /* 0x03 */ u8 weapon;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 opacity; // Zero while waiting to respawn.
    /* 0x08 */ u16 flag;
} AmmoPickup;

typedef struct PickupPlayer {
    /* 0x00 */ s8 playerIndex;
    /* 0x01 */ s8 character;
} PickupPlayer;

// Weapon inventory view of MultiCharacter.
typedef struct WeaponInventory {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 weapons;
    /* 0x0C */ u8 padC[0x8];
    /* 0x14 */ u16 ammo[16];
    /* 0x34 */ u16 maxAmmo[16];
} WeaponInventory;

typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[0x26];
    /* 0x26 */ s16 capacityStep;
    /* 0x28 */ s16 startAmmo;
    /* 0x2A */ s16 smallAmmo;
    /* 0x2C */ s16 largeAmmo;
    /* 0x2E */ s16 capacityLimit;
} WeaponDef;

s32 __MODULE00072 = 72;

extern s32 rl___MODULE00072;

s32 objAnimSetMove(Object *obj, s32 anim, f32 frame);
s32 mainGetGameFlag(s32 flag);
void objFreeObject(Object *obj);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void instQueueMsg(PickupPlayer *player, s32 message);
Object *objGetPlayerNo(s32 playerNo);

void ammoPickupInit(Object *obj, AmmoPickupEntry *entry) {
    AmmoPickup *pickup;

    pickup = (AmmoPickup *) obj->racer;
    pickup->type = entry->objectId;
    pickup->respawnTime = entry->respawnTime;
    pickup->weapon = entry->weapon;
    pickup->flag = entry->flag;
    pickup->timer = 0;
    pickup->opacity = 255;
    obj->segment.trans.rotation.y_rotation = entry->rotation << 8;
    objAnimSetMove(obj, 0, 0.0f);
}

void ammoPickupControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 count;
    s32 message;
    s32 weapon;
    s32 canCollect;
    Object *players[8];
    AmmoPickup *pickup;
    PickupPlayer *player;
    WeaponInventory *inventory;
    WeaponDef *def;

    runlinkSetDestructTimer(rl___MODULE00072, 2, 2);
    pickup = (AmmoPickup *) obj->racer;
    if (pickup->type == AMMOPICKUP_CAPACITY && mainGetGameFlag(pickup->flag + GAMEFLAG_CAPACITY_PICKUP)) {
        objFreeObject(obj);
        return;
    }
    if (pickup->type == AMMOPICKUP_LARGE || pickup->type == AMMOPICKUP_CAPACITY) {
        obj->segment.trans.rotation.y_rotation += updateRate << 7;
    }
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      40.0f, 0, players);
    if (pickup->opacity == 0) {
        pickup->timer -= updateRate;
        if (pickup->timer <= 0) {
            pickup->timer = 0;
            if (count == 0) {
                pickup->opacity = updateRate;
            }
        }
    } else {
        pickup->opacity += updateRate * 4;
        if (pickup->opacity > 255) {
            pickup->opacity = 255;
        }
        i = 0;
        while (i < count) {
            player = (PickupPlayer *) players[i]->racer;
            inventory = (WeaponInventory *) mainGetGameCharacter(player->playerIndex, player->character);
            weapon = pickup->weapon;
            def = controlGetWeaponDef(weapon);
            if ((inventory->weapons & (1 << pickup->weapon)) &&
                (pickup->type != AMMOPICKUP_CAPACITY ||
                 inventory->maxAmmo[weapon] + def->capacityStep <= def->capacityLimit)) {
                canCollect = TRUE;
            } else {
                canCollect = FALSE;
            }
            if (canCollect) {
                message = weapon;
                i = count;
                switch (pickup->type) {
                    case AMMOPICKUP_SMALL:
                        message = weapon + MSG_AMMO_SMALL;
                        inventory->ammo[weapon] += def->smallAmmo;
                        if (inventory->maxAmmo[weapon] < inventory->ammo[weapon]) {
                            inventory->ammo[weapon] = inventory->maxAmmo[weapon];
                        }
                        amSndPlay(SOUND_AMMO_PICKUP, NULL);
                        break;
                    case AMMOPICKUP_LARGE:
                        message = weapon + MSG_AMMO_LARGE;
                        inventory->ammo[weapon] += def->largeAmmo;
                        if (inventory->maxAmmo[weapon] < inventory->ammo[weapon]) {
                            inventory->ammo[weapon] = inventory->maxAmmo[weapon];
                        }
                        amSndPlay(SOUND_AMMO_PICKUP, NULL);
                        break;
                    case AMMOPICKUP_CAPACITY:
                        message = weapon + MSG_AMMO_CAPACITY;
                        inventory->maxAmmo[weapon] += def->capacityStep;
                        mainSetGameFlag(pickup->flag + GAMEFLAG_CAPACITY_PICKUP, 1);
                        amSndPlay(SOUND_CAPACITY_PICKUP, NULL);
                        break;
                    case AMMOPICKUP_REFILL:
                        message = weapon + MSG_AMMO_REFILL;
                        inventory->ammo[weapon] = inventory->maxAmmo[weapon];
                        amSndPlay(SOUND_AMMO_PICKUP, NULL);
                        break;
                }
                instQueueMsg(player, message);
                if (pickup->respawnTime != 0) {
#ifdef VERSION_pal
                    pickup->timer = pickup->respawnTime * 50;
#else
                    pickup->timer = pickup->respawnTime * 60;
#endif
                    pickup->opacity = 0;
                } else {
                    objFreeObject(obj);
                }
            } else {
                i++;
            }
        }
    }
}

// Dims the pickup for a player who cannot collect it.
u8 ammoPickupGetFade(Object *obj, s32 playerIndex) {
    WeaponDef *def;
    WeaponInventory *inventory;
    PickupPlayer *player;
    Object *playerObj;
    AmmoPickup *pickup;

    pickup = (AmmoPickup *) obj->racer;
    playerObj = objGetPlayerNo(playerIndex);
    if (playerObj != NULL) {
        player = (PickupPlayer *) playerObj->racer;
        inventory = (WeaponInventory *) mainGetGameCharacter(playerIndex, player->character);
        def = controlGetWeaponDef(pickup->weapon);
        if (!(inventory->weapons & (1 << pickup->weapon)) ||
            (pickup->type == AMMOPICKUP_CAPACITY &&
             def->capacityLimit < inventory->maxAmmo[pickup->weapon] + def->capacityStep)) {
            return pickup->opacity >> 2;
        }
    }
    return pickup->opacity;
}
