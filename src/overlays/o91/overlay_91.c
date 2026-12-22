// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define mathRnd rl_mathRnd
#define trackPolyHeight rl_trackPolyHeight
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define mainGetNumberOfPlayers rl_mainGetNumberOfPlayers
#define objFreeObject rl_objFreeObject
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define dAngle rl_dAngle
#define mathOneFloatPY rl_mathOneFloatPY
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define objMoveXYZ rl_objMoveXYZ
#define objAnimDframe rl_objAnimDframe

#include "common.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#ifdef VERSION_pal
#define FISH_TICKS_PER_SECOND 50
#else
#define FISH_TICKS_PER_SECOND 60
#endif

// Object behaviours the fish react to.
#define BEHAVIOR_PLAYER 1
#define BEHAVIOR_FISH_FOOD 77
#define BEHAVIOR_155 155
#define BEHAVIOR_166 166

#define TRACK_WATER 0x2000

// The home position has been left on the far side of the player on these axes.
#define FISH_FLEE_X 1
#define FISH_FLEE_Y 2
#define FISH_FLEE_Z 4

typedef struct FishEntry {
    /* 0x00 */ u16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 flags;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 padA;
    /* 0x0B */ u8 rangeX;
    /* 0x0C */ u8 rangeY;
    /* 0x0D */ u8 rangeZ;
    /* 0x0E */ u8 scale;
    /* 0x0F */ u8 padF;
    /* 0x10 */ u8 swayX;
    /* 0x11 */ u8 swayY;
    /* 0x12 */ u8 swayZ;
    /* 0x13 */ u8 health;
    /* 0x14 */ u8 biteSize;
    /* 0x15 */ u8 biteDelay; // Seconds.
} FishEntry;

typedef struct Fish {
    /* 0x00 */ s16 fleeFlags;
    /* 0x02 */ s16 health;
    /* 0x04 */ f32 radius;
    /* 0x08 */ Object *player;
    /* 0x0C */ Object *food;
    /* 0x10 */ Object *target; // Behaviour 155 or 166.
    /* 0x14 */ Vec3f home;
    /* 0x20 */ Vec3f range;
    /* 0x2C */ f32 speed;
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 swayAngle[3];
    /* 0x38 */ s16 swaySpeed[3];
    /* 0x3E */ u8 unk3E; // Bit 0 of the entry flags. Disables the search for targets.
    /* 0x3F */ u8 active;
    /* 0x40 */ f32 waterY;
    /* 0x44 */ s16 biteSize;
    /* 0x46 */ s16 biteDelay;
    /* 0x48 */ s16 timer; // Time to the next bite, or the roll angle of a dead fish.
    /* 0x4A */ s16 targetTimer;
} Fish;

// Per-object data of the fish food in overlay 92.
typedef struct FishFood {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ s16 life;
    /* 0x0E */ u8 unkE; // Set while bit 0 of Object + 0x7C is set
    /* 0x0F */ u8 unkF;
} FishFood;

typedef struct FishModelInstance {
    /* 0x00 */ u8 pad0[0x8C];
    /* 0x8C */ s16 bounds[6];
} FishModelInstance;

#define OBJ_UNK8C(obj) (*(s32 *) (obj)->pad8C)

s32 __MODULE00091 = 91;
extern s32 rl___MODULE00091;

void objFreeObject(Object *obj);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);

void fishChooseReactionTarget(Object *obj, Fish *fish) {
    s32 i;
    s32 count;
    f32 dist;
    f32 playerDist;
    f32 foodDist;
    f32 targetDist;
    f32 dx;
    f32 dy;
    f32 dz;
    Object **objects;
    Object *other;
    FishFood *food;

    if (fish->unk3E == 0) {
        playerDist = foodDist = targetDist = 1000000.0f;
        objects = objGetObjList(&i, &count);
        while (i < count) {
            other = objects[i++];
            if ((other->behaviorId == BEHAVIOR_PLAYER && fish->player == NULL) ||
                (other->behaviorId == BEHAVIOR_FISH_FOOD && fish->food == NULL) ||
                ((other->behaviorId == BEHAVIOR_155 || other->behaviorId == BEHAVIOR_166) && fish->target == NULL)) {
                dx = other->segment.trans.x_position - obj->segment.trans.x_position;
                dy = other->segment.trans.y_position - obj->segment.trans.y_position;
                dz = other->segment.trans.z_position - obj->segment.trans.z_position;
                if (other->behaviorId == BEHAVIOR_PLAYER) {
                    dist = (dx * dx) + (dy * dy) + (dz * dz);
                    if (dist < 14400.0f && dist < playerDist) {
                        fish->player = other;
                        playerDist = dist;
                    }
                }
                if (other->behaviorId == BEHAVIOR_FISH_FOOD) {
                    food = (FishFood *) other->racer;
                    if (other->unk88 > 0 && food->unkE != 0) {
                        dist = (dx * dx) + (dy * dy) + (dz * dz);
                        if (dist < 40000.0f && dist < foodDist) {
                            fish->food = other;
                            foodDist = dist;
                        }
                    }
                }
                if (other->behaviorId == BEHAVIOR_155 || other->behaviorId == BEHAVIOR_166) {
                    dist = (dx * dx) + (dy * dy) + (dz * dz);
                    if (dist < 40000.0f && dist < targetDist) {
                        fish->target = other;
                        fish->targetTimer = 10 * FISH_TICKS_PER_SECOND;
                        targetDist = dist;
                    }
                }
            }
        }
        other = fish->player;
        if (other != NULL) {
            fish->food = NULL;
            fish->target = NULL;
            fish->fleeFlags = 0;
            if (other->segment.trans.x_position < fish->home.x) {
                fish->fleeFlags |= FISH_FLEE_X;
            }
            if (other->segment.trans.y_position < fish->home.y) {
                fish->fleeFlags |= FISH_FLEE_Y;
            }
            if (other->segment.trans.z_position < fish->home.z) {
                fish->fleeFlags |= FISH_FLEE_Z;
            }
        }
        other = fish->food;
        if (other != NULL) {
            fish->target = NULL;
        }
    }
}

void fishInit(Object *obj, FishEntry *entry, s32 arg2) {
    Fish *fish;
    FishModelInstance *model;
    s16 i;
    s16 bound;
    s16 maxBound;
    s16 *bounds;

    fish = (Fish *) obj->racer;
    obj->segment.trans.scale = entry->scale * 0.01f;
    fish->fleeFlags = mathRnd(0, 7);
    fish->health = entry->health << 8;
    model = (FishModelInstance *) *obj->sprites;
    maxBound = 0;
    bounds = model->bounds;
    i = 5;
    do {
        bound = *bounds++;
        if (bound < 0) {
            bound = -bound;
        }
        if (bound > maxBound) {
            maxBound = bound;
        }
    } while (i--);
    fish->radius = obj->segment.trans.scale * maxBound;
    fish->player = NULL;
    fish->food = NULL;
    fish->target = NULL;
    fish->home.x = entry->x;
    fish->home.y = entry->y;
    fish->home.z = entry->z;
    fish->range.x = entry->rangeX;
    fish->range.y = entry->rangeY;
    fish->range.z = entry->rangeZ;
    fish->speed = 0.0f;
    fish->unk30 = 0;
    fish->swayAngle[0] = mathRnd(0, 0x10000);
    fish->swaySpeed[0] = entry->swayX << 4;
    fish->swayAngle[1] = mathRnd(0, 0x10000);
    fish->swaySpeed[1] = entry->swayY << 4;
    fish->swayAngle[2] = mathRnd(0, 0x10000);
    fish->swaySpeed[2] = entry->swayZ << 4;
    fish->unk3E = entry->flags & 1;
    if ((trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &fish->waterY, TRACK_WATER) &
         TRACK_WATER) &&
        obj->segment.trans.y_position < fish->waterY) {
        fish->active = TRUE;
    } else {
        fish->waterY = obj->segment.trans.y_position;
        fish->active = TRUE;
    }
    fish->biteSize = entry->biteSize << 8;
    fish->biteDelay = entry->biteDelay * FISH_TICKS_PER_SECOND;
    fish->timer = 0;
    fish->targetTimer = 0;
}

void fishControl(Object *obj, s32 updateRate) {
    Fish *fish;
    s32 i;
    s16 yaw;
    s16 yawDiff;
    s16 pitch;
    s16 pitchDiff;
    s16 maxTurn;
    s16 turn;
    f32 x;
    f32 y;
    f32 z;
    f32 speed;
    f32 damping;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 decay;
    f32 rate;
    s32 shift;
    Object *other;
    Object *player;

    runlinkSetDestructTimer(rl___MODULE00091, 2, 2);
    if (mainGetNumberOfPlayers() >= 2) {
        objFreeObject(obj);
        return;
    }
    fish = (Fish *) obj->racer;
    rate = updateRate;
    if (!fish->active) {
        return;
    }
    if (fish->health == 0 && fish->unk3E == 0) {
        damping = Powerf(0.95f, updateRate);
        obj->segment.unk1C *= damping;
        obj->segment.unk24 *= damping;
        damping = 1 - damping;
        fish->timer += updateRate << 8;
        obj->segment.trans.rotation.z_rotation =
            dAngle((s32) (Sinf(fish->timer) * 2048.0f) + 0x4000, obj->segment.trans.rotation.z_rotation, damping);
        obj->segment.trans.rotation.x_rotation = dAngle(0, obj->segment.trans.rotation.x_rotation, damping);
        fish->speed *= Powerf(0.99f, updateRate);
        if (fish->active) {
            speed = (fish->waterY - obj->segment.trans.y_position) * (1.0f / 48.0f);
            if (speed > 1.0f) {
                speed = 1.0f;
            }
            obj->segment.unk20 += (speed - obj->segment.unk20) * (1 - Powerf(0.9f, updateRate));
        }
    } else {
        player = fish->player;
        if (player != NULL) {
            dx = player->segment.trans.x_position - obj->segment.trans.x_position;
            dy = player->segment.trans.y_position - obj->segment.trans.y_position;
            dz = player->segment.trans.z_position - obj->segment.trans.z_position;
            if ((dx * dx) + (dy * dy) + (dz * dz) > 32400.0f) {
                fish->player = NULL;
            }
            x = fish->home.x - fish->range.x;
            y = fish->home.y - fish->range.y;
            z = fish->home.z - fish->range.z;
            if (fish->fleeFlags & FISH_FLEE_X) {
                x += fish->range.x * 2.0f;
            }
            if (fish->fleeFlags & FISH_FLEE_Y) {
                y += fish->range.y * 2.0f;
            }
            if (fish->fleeFlags & FISH_FLEE_Z) {
                z += fish->range.z * 2.0f;
            }
            if (fish->player != NULL) {
                dx = x - obj->segment.trans.x_position;
                dy = y - obj->segment.trans.y_position;
                dz = z - obj->segment.trans.z_position;
                if ((dx * dx) + (dy * dy) + (dz * dz) < 400.0f) {
                    fish->fleeFlags = mathRnd(0, 7);
                }
            }
            speed = 3.5f - (obj->segment.trans.scale * 0.35f);
        } else if ((other = fish->food) != NULL) {
            fishChooseReactionTarget(obj, fish);
            if (fish->timer > 0) {
                fish->timer -= updateRate;
            } else {
                dx = other->segment.trans.x_position - obj->segment.trans.x_position;
                dy = other->segment.trans.y_position - obj->segment.trans.y_position;
                dz = other->segment.trans.z_position - obj->segment.trans.z_position;
                if ((dx * dx) + (dy * dy) + (dz * dz) < 400.0f) {
                    other->unk88 -= fish->biteSize;
                    fish->timer = fish->biteDelay;
                    if (other->unk88 <= 0) {
                        fish->food = NULL;
                    } else if (OBJ_UNK8C(other) == 0) {
                        other->segment.unk24 = -1.5f;
                        mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &other->segment.unk1C);
                    }
                }
            }
            x = other->segment.trans.x_position;
            y = other->segment.trans.y_position;
            z = other->segment.trans.z_position;
            speed = 1.75f - (obj->segment.trans.scale * 0.3f);
        } else if ((other = fish->target) != NULL) {
            fishChooseReactionTarget(obj, fish);
            fish->targetTimer -= updateRate;
            if (fish->targetTimer < 0) {
                fish->target = NULL;
            }
            x = other->segment.trans.x_position;
            y = other->segment.trans.y_position;
            z = other->segment.trans.z_position;
            speed = 1.0f - (obj->segment.trans.scale * 0.15f);
        } else {
            fishChooseReactionTarget(obj, fish);
            x = (Sinf(fish->swayAngle[0]) * fish->range.x) + fish->home.x;
            y = (Sinf(fish->swayAngle[1]) * fish->range.y) + fish->home.y;
            z = (Sinf(fish->swayAngle[2]) * fish->range.z) + fish->home.z;
            speed = 1.25f - (obj->segment.trans.scale * 0.2f);
        }
        dx = obj->segment.trans.x_position - x;
        dy = y - obj->segment.trans.y_position;
        dz = obj->segment.trans.z_position - z;
        dist = sqrtf((dx * dx) + (dz * dz));
        yaw = Arctanf(dx, dz);
        yawDiff = yaw - obj->segment.trans.rotation.y_rotation;
        pitch = Arctanf(dy, dist);
        pitchDiff = pitch - obj->segment.trans.rotation.x_rotation;
        if (fish->player != NULL) {
            maxTurn = updateRate * 1456;
            decay = 0.875f;
            shift = 2;
        } else {
            maxTurn = updateRate * 364;
            decay = 0.95f;
            shift = 4;
        }
        turn = (yawDiff * updateRate) >> shift;
        if (turn == 0) {
            turn = yawDiff;
        }
        if (turn < -maxTurn) {
            obj->segment.trans.rotation.y_rotation -= maxTurn;
        } else if (turn > maxTurn) {
            obj->segment.trans.rotation.y_rotation += maxTurn;
        } else {
            obj->segment.trans.rotation.y_rotation += turn;
        }
        turn = (pitchDiff * updateRate) >> shift;
        if (turn == 0) {
            turn = pitchDiff;
        }
        if (turn < -maxTurn) {
            obj->segment.trans.rotation.x_rotation -= maxTurn;
        } else if (turn > maxTurn) {
            obj->segment.trans.rotation.x_rotation += maxTurn;
        } else {
            obj->segment.trans.rotation.x_rotation += turn;
        }
        yawDiff = yaw - obj->segment.trans.rotation.y_rotation;
        if (yawDiff < 0) {
            yawDiff = -yawDiff;
        }
        pitchDiff = pitch - obj->segment.trans.rotation.x_rotation;
        if (pitchDiff < 0) {
            pitchDiff = -pitchDiff;
        }
        if (yawDiff > 0x400 || pitchDiff > 0x400) {
            speed = 0.75f;
        }
        fish->speed += (speed - fish->speed) * (1 - Powerf(decay, updateRate));
        for (i = 0; i < 3; i++) {
            fish->swayAngle[i] += fish->swaySpeed[i] * updateRate;
        }
        obj->segment.unk24 = -fish->speed;
        mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    }
    objMoveXYZ(obj, obj->segment.unk1C * rate, obj->segment.unk20 * rate, obj->segment.unk24 * rate);
    objAnimDframe(obj, fish->speed * 0.03125f, rate);
}
