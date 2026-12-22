// RunLink resolves these imports on load. Keep the original header prototypes.
#define weaponPowerUpObjects rl_weaponPowerUpObjects
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define hitPlayer rl_hitPlayer
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlGetWeaponDef rl_controlGetWeaponDef
#define objFreeObject rl_objFreeObject
#define amSndPlay rl_amSndPlay
#define instQueueMsg rl_instQueueMsg

#include "common.h"
#include "audio.h"
#include "charControl.h"
#include "runLink.h"

#define WEAPON_COUNT 15

#define OBJECT_WEAPON_PICKUP 0x88 // Generic pickup. The entry selects the weapon by model.

#define SOUND_WEAPON_PICKUP 0x8A

#define MSG_WEAPON 0x39
#define MSG_AMMO_SMALL 0x48

typedef struct WeaponPickupEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x8];
    /* 0x0A */ s8 model;
    /* 0x0B */ s8 respawnTime; // Seconds.
} WeaponPickupEntry;

// Stored in the object itself from 0x88.
typedef struct WeaponPickup {
    /* 0x00 */ s16 weapon;
    /* 0x02 */ s16 respawnTime; // Zero removes the pickup once collected.
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 opacity; // Zero while waiting to respawn.
} WeaponPickup;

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
    /* 0x54 */ u8 unk54[16];
    /* 0x64 */ u8 pad64[0xB];
    /* 0x6F */ u8 weaponCount;
} WeaponInventory;

typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[0x3];
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 pad4[0x20];
    /* 0x24 */ s16 maxAmmo;
    /* 0x26 */ s16 capacityStep;
    /* 0x28 */ s16 startAmmo;
    /* 0x2A */ s16 smallAmmo;
} WeaponDef;

typedef struct WeaponPickupHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 modelCount;
} WeaponPickupHeader;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_PICKUP(obj) ((WeaponPickup *) &(obj)->unk88)

s32 __MODULE00132 = 132;

extern s32 rl___MODULE00132;
extern s16 weaponPowerUpObjects[WEAPON_COUNT];

s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void objFreeObject(Object *obj);
void instQueueMsg(PickupPlayer *player, s32 message);

void weaponPickupInit(Object *obj, WeaponPickupEntry *entry) {
    WeaponPickup *pickup;
    s32 weapon;

    pickup = OBJ_PICKUP(obj);
    weapon =((WeaponPickupHeader *) obj->segment.header)->modelCount - 1;
    if (entry->model < weapon) {
        weapon = entry->model;
    }
    if (weapon < 0) {
        weapon = 0;
    }
    OBJ_MODEL_INDEX(obj) = weapon;
    if (entry->objectId != OBJECT_WEAPON_PICKUP) {
        for (weapon = 0; weapon < WEAPON_COUNT && entry->objectId != weaponPowerUpObjects[weapon]; weapon++) {
        }
    }
    pickup->weapon = weapon;
    if (entry->objectId == OBJECT_WEAPON_PICKUP) {
        if (pickup->weapon >= 8) {
            obj->segment.trans.scale = 1.5f;
        } else {
            obj->segment.trans.scale = 0.2f;
        }
    }
    pickup->respawnTime = entry->respawnTime * 60;
    pickup->timer = 0;
    pickup->opacity = 255;
}

void weaponPickupControl(Object *obj, s32 updateRate) {
    s32 count;
    s32 message;
    Object *players[8];
    PickupPlayer *player;
    WeaponInventory *inventory;
    WeaponDef *def;
    WeaponPickup *pickup;

    pickup = OBJ_PICKUP(obj);
    runlinkSetDestructTimer(rl___MODULE00132, 2, 2);
    obj->segment.trans.rotation.y_rotation += updateRate << 7;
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
        if (count != 0) {
            player = (PickupPlayer *) players[0]->racer;
            inventory = (WeaponInventory *) mainGetGameCharacter(player->playerIndex, player->character);
            def = controlGetWeaponDef(pickup->weapon);
            if (!(inventory->weapons & (1 << pickup->weapon))) {
                inventory->weapons |= 1 << pickup->weapon;
                inventory->weaponCount++;
                inventory->maxAmmo[pickup->weapon] = def->maxAmmo;
                inventory->ammo[pickup->weapon] = def->startAmmo;
                inventory->unk54[pickup->weapon] = def->unk3;
                message = pickup->weapon + MSG_WEAPON;
            } else {
                inventory->ammo[pickup->weapon] += def->smallAmmo;
                if (inventory->maxAmmo[pickup->weapon] < inventory->ammo[pickup->weapon]) {
                    inventory->ammo[pickup->weapon] = inventory->maxAmmo[pickup->weapon];
                }
                message = pickup->weapon + MSG_AMMO_SMALL;
            }
            if (pickup->respawnTime != 0) {
                pickup->timer = pickup->respawnTime;
                pickup->opacity = 0;
            } else {
                objFreeObject(obj);
            }
            amSndPlay(SOUND_WEAPON_PICKUP, NULL);
            instQueueMsg(player, message);
        }
    }
}
