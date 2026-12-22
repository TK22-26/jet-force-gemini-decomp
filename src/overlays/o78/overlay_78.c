// RunLink resolves these imports on load. Keep the original header prototypes.
#define partInitTriggerPos rl_partInitTriggerPos
#define partUpdateTriggers rl_partUpdateTriggers
#define mathRnd rl_mathRnd

#include "common.h"
#include "math/math.h"
#include "objects.h"

typedef struct BubblerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 particleType;
    /* 0x0B */ u8 triggerType;
    /* 0x0C */ u16 chance; // Out of 1024
} BubblerEntry;

void partInitTriggerPos(void *trigger, s32 triggerType, s32 particleType, s16 x, s16 y, s16 z);
void partUpdateTriggers(Object *obj, s32 updateRate);

void bubblerInit(Object *obj, BubblerEntry *entry) {
    partInitTriggerPos(obj->unk70, entry->triggerType, entry->particleType, 0, 0, 0);
    obj->unk88 = entry->chance;
}

void bubblerControl(Object *obj, s32 updateRate) {
    if (obj->unk88 >= mathRnd(0, 1024)) {
        obj->unk84 = 1;
    } else {
        obj->unk84 = 0;
    }
    partUpdateTriggers(obj, updateRate);
}
