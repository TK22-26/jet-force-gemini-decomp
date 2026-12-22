// RunLink resolves these imports on load. Keep the original header prototypes.
#define squadsPrepareToProcessSquaddie rl_squadsPrepareToProcessSquaddie
#define mathRnd rl_mathRnd
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define IsPointInRegionIdx rl_IsPointInRegionIdx
#define DoesLineCrossRegionIdx rl_DoesLineCrossRegionIdx
#define squadsGetLoudestEvent rl_squadsGetLoudestEvent
#define TryToSetAnim rl_TryToSetAnim
#define TryToUpdateAnim rl_TryToUpdateAnim
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define objGetObjList rl_objGetObjList
#define GetRangeSquared2D rl_GetRangeSquared2D
#define squadsGetClosestFood rl_squadsGetClosestFood
#define objRegisterDependancy rl_objRegisterDependancy
#define objRemoveDependancy rl_objRemoveDependancy
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "math/math.h"
#include "objects.h"

#define BEHAVIOR_5 5

typedef enum FlopsyState {
    FLOPSY_NONE,
    FLOPSY_WANDER,
    FLOPSY_RETURN,  // Heads back into its region, then resumes gFlopsyNextState.
    FLOPSY_SPIN,
    FLOPSY_DIZZY,
    FLOPSY_SPOT_PLAYER,
    FLOPSY_CHASE_PLAYER,
    FLOPSY_CHASE_FOOD,
    FLOPSY_EAT,
    FLOPSY_CREEP,
    FLOPSY_LISTEN,
    FLOPSY_HEARD,
    FLOPSY_MISSION, // The squad code is running a mission.
    FLOPSY_MISSION_7,
    FLOPSY_MISSION_11,
    FLOPSY_MISSION_12,
    FLOPSY_MISSION_15,
    FLOPSY_MISSION_25,
    FLOPSY_STATE_COUNT
} FlopsyState;

typedef struct FlopsySquad {
    /* 0x00 */ u8 pad0[0x7A];
    /* 0x7A */ s8 region;
} FlopsySquad;

typedef struct FlopsyDog {
    /* 0x00 */ u32 pad0_30 : 2;
    /*      */ u32 unk0_29 : 1; // Cleared when the dog spots a player.
    /*      */ u32 pad0_18 : 11;
    /*      */ u32 creeping : 1;
    /*      */ u32 pad0_0 : 17;
    /* 0x04 */ u32 pad4_15 : 17;
    /*      */ u32 unk4_14 : 1; // Set along with the turn offset.
    /*      */ u32 pad4_0 : 14;
    /* 0x08 */ u8 pad8[0x8];
    /* 0x10 */ s16 turn;
    /* 0x12 */ u8 pad12[0x8];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 pad1B[0x5];
    /* 0x20 */ f32 speed;
    /* 0x24 */ Object *owner;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0xC];
    /* 0x50 */ u8 timer;
    /* 0x51 */ u8 spinRight;
    /* 0x52 */ u8 wanderDistance;
    /* 0x53 */ s8 wanderTurn;
    /* 0x54 */ u8 pad54[0x10];
    /* 0x64 */ Object *targetObj;
} FlopsyDog;

// Bit n is set if the state can be entered from state n.
s32 gFlopsyStateMasks[FLOPSY_STATE_COUNT] = {
    0x1001,  0x1FFF,  0x1BE3,  0x1003, 0x1009, 0x1003,  0x1021,  0x107B,  0x1081,
    0x11FB,  0x1003,  0x1401,  0x1401, 0x11BFF, 0x33FFF, 0x37FFF, 0x1BE7, 0x13FFF,
};

// State checked before the squad code starts each mission.
u8 gFlopsyMissionStates[32] = {
    0, 0, 0, 0, 0, 0, 0, FLOPSY_MISSION_7,
    0, 0, 0, FLOPSY_MISSION_11, FLOPSY_MISSION_12, 0, 0, FLOPSY_MISSION_15,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, FLOPSY_MISSION_25,
};

s32 gFlopsyState;
s32 gFlopsyNextState;

typedef struct {
    s16 x, z;
    u8 vertex, prev, next, region, atVertex;
} SquadRegionHit;

s32 squadsPrepareToProcessSquaddie(Object *obj);
s32 IsPointInRegionIdx(f32 x, f32 z, s32 region);
s32 DoesLineCrossRegionIdx(f32 x1, f32 z1, f32 x2, f32 z2, s32 region, SquadRegionHit *hit, s32 vertex, u8 source);
void *squadsGetLoudestEvent(Object *obj, f32 *volume);
s32 TryToSetAnim(s32 slot, s32 anim, s32 arg2, s32 arg3);
s32 TryToUpdateAnim(s32 slot, f32 speed);
Object *squadsGetClosestPlayer(void);
f32 GetRangeSquared2D(f32 x1, f32 z1, f32 x2, f32 z2);
Object *squadsGetClosestFood(s16 x, s16 z, s32 radius, s32 region);
void objRegisterDependancy(Object *obj, Object *target);
void objRemoveDependancy(Object *obj);
void objFreeObject(Object *obj);

// This exported function is also called through the import table.
extern s32 rl_NewFlopsyFunction(Object *obj, s32 state);

s32 NewFlopsyFunction(Object *obj, s32 state) {
    FlopsyDog *dog;
    Object *owner;
    FlopsySquad *squad;
    s32 mask;
    s32 anim;
    s32 tries;
    s32 inRegion;
    s16 angle;
    f32 x;
    f32 z;
    f32 volume;
    f32 distance;

    dog = (FlopsyDog *) obj->racer;
    owner = dog->owner;
    squad = (FlopsySquad *) owner->racer;
    mask = gFlopsyStateMasks[state];
    anim = 0;
    squadsPrepareToProcessSquaddie(obj);
    if ((1 << gFlopsyState) & mask) {
        gFlopsyState = state;
        dog->creeping = FALSE;
        switch (gFlopsyState) {
            case FLOPSY_WANDER:
                dog->timer = mathRnd(10, 50);
                dog->wanderDistance = mathRnd(100, 200);
                dog->wanderTurn = mathRnd(-50, 50);
                anim = 11;
                break;
            case FLOPSY_RETURN:
                anim = 11;
                tries = 9;
                do {
                    angle = mathRnd(-0x8000, 0x7FFF);
                    distance = mathRnd(100, 250);
                    x = obj->segment.trans.x_position - (Sinf(angle) * distance);
                    z = obj->segment.trans.z_position - (Cosf(angle) * distance);
                    if (IsPointInRegionIdx(obj->segment.trans.x_position, obj->segment.trans.z_position,
                                           squad->region)) {
                        inRegion = !DoesLineCrossRegionIdx(obj->segment.trans.x_position,
                                                           obj->segment.trans.z_position, x, z, squad->region, NULL, -1,
                                                           0xFF);
                    } else {
                        inRegion = IsPointInRegionIdx(x, z, squad->region);
                    }
                    if (inRegion) {
                        dog->target.x = x;
                        dog->target.z = z;
                        break;
                    }
                    inRegion = tries--;
                } while (inRegion);
                break;
            case FLOPSY_SPIN:
                dog->timer = mathRnd(200, 250);
                dog->spinRight = mathRnd(0, 1);
                anim = 14;
                break;
            case FLOPSY_DIZZY:
                dog->timer = mathRnd(50, 70);
                anim = 54;
                break;
            case FLOPSY_SPOT_PLAYER:
                dog->timer = mathRnd(2, 5);
                anim = 38;
                break;
            case FLOPSY_CHASE_PLAYER:
            case FLOPSY_CHASE_FOOD:
                anim = 13;
                break;
            case FLOPSY_EAT:
                dog->timer = mathRnd(3, 5);
                anim = 54;
                break;
            case FLOPSY_CREEP:
                dog->creeping = TRUE;
                anim = 14;
                break;
            case FLOPSY_LISTEN:
                squadsGetLoudestEvent(obj, &volume);
                if (volume <= 0.0f) {
                    dog->timer = mathRnd(20, 40);
                    anim = 42;
                } else {
                    return rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
                }
                break;
            case FLOPSY_HEARD:
                dog->timer = 40;
                anim = 41;
                break;
            case FLOPSY_MISSION_25:
                TryToSetAnim(11, 21, 0, 0);
                dog->timer = mathRnd(150, 250);
                return TRUE;
        }
        if (anim) {
            TryToSetAnim(3, anim, 0, 0);
        }
        return TRUE;
    }
    return FALSE;
}

void FlopsyDogMover(Object *obj) {
    FlopsyDog *dog;
    Object *owner;
    FlopsySquad *squad;
    Object *player;
    f32 x;
    f32 z;
#ifdef VERSION_jpn
    s32 i;
    Object *food;
    s32 outside;
    s16 angle;
#else
    Object **objects;
    Object *food;
    s32 outside;
    s32 roll;
#endif
    f32 distance;
    s32 centre;
    f32 closestRange;
    s32 first;
    s32 last;
    s32 stopped;
#ifdef VERSION_jpn
    Object **objects;
    s32 roll;
#else
    s32 i;
    s16 angle;
#endif
    f32 volume;

    dog = (FlopsyDog *) obj->racer;
    owner = dog->owner;
    squad = (FlopsySquad *) owner->racer;
    player = squadsGetClosestPlayer();
    stopped = FALSE;
    objects = objGetObjList(&first, &last);
    squadsPrepareToProcessSquaddie(obj);
    player = squadsGetClosestPlayer();
    x = player->segment.trans.x_position;
    z = player->segment.trans.z_position;
    closestRange = 5e9f;
    for (i = first; i < last; i++) {
        food = objects[i];
        if (food->behaviorId == BEHAVIOR_5) {
            distance = GetRangeSquared2D(food->segment.trans.x_position, food->segment.trans.z_position, x, z);
            if (distance < closestRange) {
                closestRange = distance;
            }
        }
    }
    if (dog->mission) {
        gFlopsyState = FLOPSY_MISSION;
        goto update;
    }
    outside = FALSE;
    if (!IsPointInRegionIdx(obj->segment.trans.x_position, obj->segment.trans.z_position, squad->region)) {
        outside = TRUE;
    }
    if (!outside) {
        // Look for the edge of the region in an arc ahead.
        centre = 3;
        i = centre * 2;
        do {
            angle = obj->segment.trans.rotation.x + ((i - centre) << 12);
            distance = (3.0f - ((i - centre) > 0 ? (i - centre) : -(i - centre))) * obj->unk4C->unk24;
            x = obj->segment.trans.x_position - (Sinf(angle) * distance);
            z = obj->segment.trans.z_position - (Cosf(angle) * distance);
            if (!IsPointInRegionIdx(x, z, squad->region)) {
                outside = TRUE;
                break;
            }
        } while (i--);
    }
    if (outside) {
        last = gFlopsyState;
        if (rl_NewFlopsyFunction(obj, FLOPSY_RETURN)) {
            gFlopsyNextState = last;
            goto update;
        }
    }
#ifndef VERSION_jpn
    food = squadsGetClosestFood(obj->segment.trans.x_position, obj->segment.trans.z_position, 2000, squad->region);
    if (food != NULL && rl_NewFlopsyFunction(obj, FLOPSY_CHASE_FOOD)) {
        dog->targetObj = food;
        objRegisterDependancy(obj, food);
        goto update;
    }
#endif
    if (closestRange < 5000.0f && rl_NewFlopsyFunction(obj, FLOPSY_CREEP)) {
        goto update;
    }
update:
    switch (gFlopsyState) {
        case FLOPSY_NONE:
            rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
            break;
        case FLOPSY_WANDER:
            angle = obj->segment.trans.rotation.x + (dog->wanderTurn << 5) - 0x8000;
            dog->target.x = (Sinf(angle) * dog->wanderDistance) + obj->segment.trans.x_position;
            dog->target.z = (Cosf(angle) * dog->wanderDistance) + obj->segment.trans.z_position;
            TryToUpdateAnim(3, dog->speed);
            if (--dog->timer == 0) {
                roll = mathRnd(0, 100);
                if (roll > 96) {
                    rl_NewFlopsyFunction(obj, FLOPSY_SPIN);
                } else if (roll > 92) {
                    rl_NewFlopsyFunction(obj, FLOPSY_LISTEN);
                } else {
                    rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
                }
            }
            break;
        case FLOPSY_RETURN:
            TryToUpdateAnim(3, dog->speed);
            if (GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position, dog->target.x,
                                  dog->target.z) < 600.0f) {
                gFlopsyState = FLOPSY_NONE;
                rl_NewFlopsyFunction(obj, gFlopsyNextState);
                gFlopsyNextState = FLOPSY_WANDER;
            }
            break;
        case FLOPSY_SPIN:
            stopped = TRUE;
            TryToUpdateAnim(3, 1.5f);
            if (--dog->timer == 0) {
                rl_NewFlopsyFunction(obj, FLOPSY_DIZZY);
            }
            break;
        case FLOPSY_DIZZY:
            stopped = TRUE;
            TryToUpdateAnim(3, 1.0f);
            if (--dog->timer == 0) {
                rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
            }
            break;
        case FLOPSY_SPOT_PLAYER:
            stopped = TRUE;
            if (TryToUpdateAnim(3, 1.0f)) {
                if (--dog->timer == 0) {
                    rl_NewFlopsyFunction(obj, FLOPSY_CHASE_PLAYER);
                }
            }
            break;
        case FLOPSY_CHASE_PLAYER:
            dog->target.x = player->segment.trans.x_position;
            dog->target.z = player->segment.trans.z_position;
            TryToUpdateAnim(3, dog->speed);
            if (GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position, dog->target.x,
                                  dog->target.z) < 2000.0f) {
                rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
            }
            break;
        case FLOPSY_MISSION:
            if (!dog->mission) {
                rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
            }
            break;
        case FLOPSY_CHASE_FOOD:
            dog->target.x = dog->targetObj->segment.trans.x_position;
            dog->target.z = dog->targetObj->segment.trans.z_position;
            TryToUpdateAnim(3, dog->speed);
            if (GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position, dog->target.x,
                                  dog->target.z) < 2000.0f) {
                rl_NewFlopsyFunction(obj, FLOPSY_EAT);
            }
            break;
        case FLOPSY_EAT:
            stopped = TRUE;
            if (TryToUpdateAnim(3, 1.0f)) {
                if (--dog->timer == 0) {
                    rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
#ifndef VERSION_jpn
                    objFreeObject(dog->targetObj);
#endif
                }
            }
            break;
        case FLOPSY_CREEP:
            dog->target.x = player->segment.trans.x_position;
            dog->target.z = player->segment.trans.z_position;
            TryToUpdateAnim(3, dog->speed * 0.1f);
            if (closestRange > 50000.0f) {
                rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
            }
            break;
        case FLOPSY_LISTEN:
            stopped = TRUE;
            TryToUpdateAnim(3, dog->speed);
            squadsGetLoudestEvent(obj, &volume);
#ifdef VERSION_jpn
            if (volume > 0) {
#else
            if (volume > 0.0f) {
#endif
                rl_NewFlopsyFunction(obj, FLOPSY_HEARD);
            }
            break;
        case FLOPSY_HEARD:
            TryToUpdateAnim(3, 1.0f);
            if (--dog->timer == 0) {
                rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
            }
            break;
    }
    if (stopped) {
        dog->target.x = obj->segment.trans.x_position;
        dog->target.z = obj->segment.trans.z_position;
        obj->segment.unk1C = 0.0f;
        obj->segment.unk24 = 0.0f;
    }
}

s16 FlopsyDogFacer(Object *obj, f32 x, f32 z) {
    FlopsyDog *dog;
    s32 turn;

    dog = (FlopsyDog *) obj->racer;
    switch (gFlopsyState) {
        case FLOPSY_SPIN:
            turn = dog->spinRight ? 0x7724 : -0x7724;
            dog->turn = turn;
            dog->unk4_14 = TRUE;
            return obj->segment.trans.rotation.x + turn;
        case FLOPSY_SPOT_PLAYER:
            return Arctanf(obj->segment.trans.x_position - dog->targetObj->segment.trans.x_position,
                           obj->segment.trans.z_position - dog->targetObj->segment.trans.z_position);
        case FLOPSY_EAT:
        case FLOPSY_LISTEN:
        case FLOPSY_HEARD:
        case FLOPSY_MISSION_25:
            return obj->segment.trans.rotation.x;
        default:
            return Arctanf(x - obj->segment.trans.x_position, z - obj->segment.trans.z_position) - 0x8000;
    }
}

void FlopsyDogSpotPlayer(Object *obj) {
    FlopsyDog *dog;

    dog = (FlopsyDog *) obj->racer;
    dog->unk0_29 = FALSE;
    rl_NewFlopsyFunction(obj, FLOPSY_SPOT_PLAYER);
}

void FlopsyDogFoodGone(Object *obj) {
    FlopsyDog *dog;

    dog = (FlopsyDog *) obj->racer;
    squadsPrepareToProcessSquaddie(obj);
    if (gFlopsyState == FLOPSY_CHASE_FOOD || gFlopsyState == FLOPSY_EAT) {
        objRemoveDependancy(obj);
        dog->targetObj = squadsGetClosestPlayer();
        rl_NewFlopsyFunction(obj, FLOPSY_WANDER);
    }
}

s32 FlopsyDogCheckPriority(s32 mission) {
    s32 state;
    s32 mask;

    state = gFlopsyMissionStates[mission];
    mask = gFlopsyStateMasks[state];
    if (state == 0) {
        return FALSE;
    }
    return (1 << gFlopsyState) & mask;
}
