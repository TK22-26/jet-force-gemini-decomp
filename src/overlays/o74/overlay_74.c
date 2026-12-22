// RunLink resolves these imports on load.
#define hitInitObjectHit rl_hitInitObjectHit
#define animseqStartPath rl_animseqStartPath
#define animseqHoldPath rl_animseqHoldPath

#include "common.h"
#include "objects.h"

#define HIT_HEALTH_FULL 0x100

typedef struct AnimSwitchEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 startsOn; // Lowest bit only
    /* 0x0B */ u8 pathId;
    /* 0x0C */ u8 timed;
    /* 0x0D */ u8 scale;
    /* 0x0E */ s16 rotationY;
    /* 0x10 */ s16 rotationX;
    /* 0x12 */ u16 duration;
} AnimSwitchEntry;

// Stored inside the object at 0x88.
typedef struct AnimSwitchData {
    /* 0x00 */ u8 on;
    /* 0x01 */ u8 pathId;
    /* 0x02 */ u8 timed; // 1 switches back off when the timer ends. Otherwise each hit toggles.
    /* 0x03 */ u8 pad3;
    /* 0x04 */ s16 duration;
    /* 0x06 */ s16 timer;
} AnimSwitchData;

typedef struct AnimSwitchHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 unk1F; // The second model is selected only when this is positive.
} AnimSwitchHeader;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define SWITCH_DATA(obj) ((AnimSwitchData *) &(obj)->unk88)
#define SWITCH_HEADER(obj) ((AnimSwitchHeader *) (obj)->segment.header)

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void animseqStartPath(u8 pathId);
void animseqHoldPath(u8 pathId);

void animswitchInit(Object *obj, AnimSwitchEntry *entry) {
    AnimSwitchData *data;

    data = SWITCH_DATA(obj);
    data->on = entry->startsOn & 1;
    data->pathId = entry->pathId;
    data->timed = entry->timed;
#ifdef VERSION_pal
    data->duration = entry->duration * 5;
#else
    data->duration = entry->duration * 6;
#endif
    data->timer = data->duration;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.scale = entry->scale * 0.05f;
    if (SWITCH_HEADER(obj)->unk1F > 0 && data->on) {
        OBJ_MODEL_INDEX(obj) = 1;
    }
    hitInitObjectHit(obj, HIT_HEALTH_FULL, 1, 1, 0, 0, 0, obj->segment.trans.scale * 8.0f,
                     obj->segment.trans.scale * 8.0f, -1.0f, 1.0f, 1);
}

void animswitchControl(Object *obj, s32 updateRate) {
    AnimSwitchData *data;
    u8 on;

    data = SWITCH_DATA(obj);
    if (data->timed == 1) {
        on = data->on;
        if (on) {
            data->timer -= updateRate;
            if (data->timer <= 0) {
                data->on = FALSE;
            }
            on = data->on;
        } else if (obj->unk4C->unk6 != HIT_HEALTH_FULL) {
            on = data->on = TRUE;
            data->timer = data->duration;
        }
    } else {
        if (obj->unk4C->unk6 != HIT_HEALTH_FULL) {
            data->on ^= 1;
        }
        on = data->on;
    }
    if (on) {
        if (SWITCH_HEADER(obj)->unk1F > 0) {
            OBJ_MODEL_INDEX(obj) = 1;
        }
        animseqStartPath(data->pathId);
    } else {
        OBJ_MODEL_INDEX(obj) = 0;
        animseqHoldPath(data->pathId);
    }
    obj->unk4C->unk6 = HIT_HEALTH_FULL;
}
