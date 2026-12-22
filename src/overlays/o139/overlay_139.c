// RunLink resolves these imports on load. Keep the original header prototypes.
#define SquadsModuleFlags rl_SquadsModuleFlags
#define objGetObjList rl_objGetObjList
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define GetRangeSquared2D rl_GetRangeSquared2D
#define IsPointInRegionIdx rl_IsPointInRegionIdx

#include "common.h"
#include "objects.h"
#include "runLink.h"

#define MAX_FOOD 32

typedef struct FoodSquaddie {
    /* 0x00 */ u8 pad0[0x2];
    /* 0x02 */ u8 flags;
    /* 0x03 */ u8 pad3[0xA3];
    /* 0xA6 */ s16 health;
} FoodSquaddie;

typedef struct FoodState {
    /* 0x00 */ u8 pad0[0x17];
    /* 0x17 */ u8 state;
} FoodState;

s32 __MODULE00139 = 139;

Object *gFoodList[MAX_FOOD];
s32 gFoodCount;

extern s32 rl___MODULE00139; // The same word, reached through the import table.
extern s32 SquadsModuleFlags;

f32 GetRangeSquared2D(f32 x1, f32 z1, f32 x2, f32 z2);
s32 IsPointInRegionIdx(f32 x, f32 z, s32 region);

// This exported function is also called through the import table.
extern void rl_squadsMakeFoodList(void);

void _AutoInit00139(void) {
    rl_squadsMakeFoodList();
    SquadsModuleFlags |= 4;
}

void squadsMakeFoodList(void) {
    s32 first;
    s32 last;
    s32 i;
    s32 edible;
    Object **objList;
    Object **food;
    Object *obj;
    FoodSquaddie *squaddie;
    FoodState *state;

    objList = objGetObjList(&first, &last);
    runlinkSetDestructTimer(rl___MODULE00139, 2, 2);
    food = gFoodList;
    gFoodCount = 0;
    for (i = first; i < last; i++) {
        obj = objList[i];
        if (obj->unkA0 == 0) {
            edible = FALSE;
            switch (obj->behaviorId) {
                case 24:
                    squaddie = (FoodSquaddie *) obj->racer;
                    if ((squaddie->flags & 1) || squaddie->health <= 0) {
                        edible = TRUE;
                    }
                    break;
                case 64:
                    state = (FoodState *) obj->racer;
                    if (state->state == 0 || state->state == 2) {
                        edible = TRUE;
                    }
                    break;
                case 77:
                    edible = TRUE;
                    break;
            }
            if (edible) {
                *food++ = obj;
                gFoodCount++;
                if (gFoodCount >= MAX_FOOD) {
                    break;
                }
            }
        }
    }
}

Object *squadsGetClosestFood(s16 x, s16 z, s32 radius, s32 region) {
    s32 i;
    s32 range;
    s32 closestRange;
    Object *obj;
    Object *closest;

    radius *= radius;
    closestRange = 0x7FFFFFFF;
    closest = NULL;
    for (i = 0; i < gFoodCount; i++) {
        obj = gFoodList[i];
        range = GetRangeSquared2D(x, z, obj->segment.trans.x_position, obj->segment.trans.z_position);
        if (range < radius) {
            if (region != 0 &&
                !IsPointInRegionIdx(obj->segment.trans.x_position, obj->segment.trans.z_position, region)) {
                range = 0x7FFFFFFF;
            }
            if (range < closestRange) {
                closestRange = range;
                closest = obj;
            }
        }
    }
    return closest;
}

s32 squadsIsFoodAvailable(s32 region) {
    s32 i;

    for (i = 0; i < gFoodCount; i++) {
        if (IsPointInRegionIdx(gFoodList[i]->segment.trans.x_position, gFoodList[i]->segment.trans.z_position,
                               region)) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 squadsIsObjectEdible(Object *obj) {
    s32 i;
    Object **food;

    i = gFoodCount;
    food = gFoodList;
    while (i--) {
        if (obj == *food++) {
            return TRUE;
        }
    }
    return FALSE;
}
