// RunLink resolves these imports on load.
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objAnimDframe rl_objAnimDframe
#define objCreateBonusItem rl_objCreateBonusItem
#define partUpdateTriggers rl_partUpdateTriggers
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "objects.h"
#include "runLink.h"

typedef struct GrubEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 scale;
    /* 0x0B */ u8 health;
    /* 0x0C */ u8 bonusItem;
    /* 0x0D */ u8 unkD;
} GrubEntry;

// Stored inside the object at 0x88.
typedef struct GrubData {
    /* 0x00 */ f32 unk0; // Set from the entry. Unused by grubControl.
    /* 0x04 */ s16 health;
    /* 0x06 */ s8 hurtTimer;
    /* 0x07 */ u8 bonusItem;
} GrubData;

#define GRUB_DATA(obj) ((GrubData *) &(obj)->unk88)

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void objCreateBonusItem(f32 x, f32 y, f32 z, u8 item);
void partUpdateTriggers(Object *obj, s32 updateRate);
void objFreeObject(Object *obj);

s32 __MODULE00103 = 103;
extern s32 rl___MODULE00103; // The same word, reached through the import table.

void grubInit(Object *obj, GrubEntry *entry) {
    GrubData *data;

    data = GRUB_DATA(obj);
    obj->segment.trans.scale = entry->scale * 0.01f;
    hitInitObjectHit(obj, entry->health << 8, 1, 1, 0, 0, 0, obj->segment.trans.scale * 20.0f,
                     obj->segment.trans.scale * 20.0f, -1.0f, 1.0f, 17);
    data->unk0 = entry->unkD * 0.001f;
    data->health = obj->unk4C->unk6;
    data->hurtTimer = 0;
    data->bonusItem = entry->bonusItem;
}

void grubControl(Object *obj, s32 updateRate) {
    GrubData *data;

    runlinkSetDestructTimer(rl___MODULE00103, 2, 2);
    data = GRUB_DATA(obj);
    if (obj->unk4C->unk6 > 0) {
        if (obj->unk4C->unk6 < data->health) {
            data->hurtTimer = 15;
        }
        data->health = obj->unk4C->unk6;
        if (data->hurtTimer > 0) {
            objAnimDframe(obj, 0.0667f, updateRate);
            data->hurtTimer -= updateRate;
        } else {
            objAnimDframe(obj, 0.01f, updateRate);
        }
    } else {
        objCreateBonusItem(obj->segment.trans.x_position, obj->segment.trans.y_position,
                           obj->segment.trans.z_position, data->bonusItem);
        obj->unk84 = 1;
        partUpdateTriggers(obj, 2);
        objFreeObject(obj);
    }
}
