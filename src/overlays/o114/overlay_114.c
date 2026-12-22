// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitInitObjectHit rl_hitInitObjectHit
#define amSndPlay rl_amSndPlay

#include "common.h"
#include "audio.h"
#include "objects.h"

#define SOUND_TARGET_HIT 0x13

#define TARGET_HIDDEN 0x400     // Object flag set while the target is out of play.
#define TARGET_HIT_ENABLED 0x1  // Hit flag set while the target can be shot.
#define TARGET_LOWERED_ANGLE 0xC000
#define TARGET_RAISED 0x100

#ifdef VERSION_pal
#define TICKS_PER_SECOND 50
#else
#define TICKS_PER_SECOND 60
#endif

typedef struct MultiTargetEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 hiddenTime; // Hundredths of a second.
    /* 0x0C */ s16 shownTime;  // Hundredths of a second.
    /* 0x0E */ u8 rotationY;
    /* 0x0F */ u8 rotation; // Z for multitarget, X for multiptarget.
    /* 0x10 */ u8 health;
    /* 0x11 */ u8 score;
    /* 0x12 */ s16 scale;
} MultiTargetEntry;

typedef struct MultiTarget {
    /* 0x00 */ s16 hiddenTimer;
    /* 0x02 */ s16 shownTimer;
    /* 0x04 */ s16 raised; // 0 is lying flat. TARGET_RAISED is upright.
    /* 0x06 */ s16 health;
} MultiTarget;

typedef struct MultiTargetHeader {
    /* 0x00 */ f32 scale;
} MultiTargetHeader;

typedef struct MultiTargetHit {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 health;
    /* 0x08 */ u8 pad8[0x2];
    /* 0x0A */ u16 flags;
} MultiTargetHit;

#define OBJ_HIT(obj) ((MultiTargetHit *) (obj)->unk4C)

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);

void multitargetInit(Object *obj, MultiTargetEntry *entry) {
    MultiTarget *target;

    obj->segment.trans.rotation.y_rotation = entry->rotationY << 8;
    obj->segment.trans.rotation.z_rotation = entry->rotation << 8;
    target = (MultiTarget *) obj->racer;
    target->hiddenTimer = entry->hiddenTime * TICKS_PER_SECOND / 100;
    target->shownTimer = entry->shownTime * TICKS_PER_SECOND / 100;
    target->raised = 0;
    target->health = entry->health << 8;
    obj->unk88 = entry->score * 10;
    OBJ_HIT(obj)->health = target->health;
}

void multitargetControl(Object *obj, s32 updateRate) {
    MultiTarget *target;

    target = (MultiTarget *) obj->racer;
    if (target->hiddenTimer != 0) {
        OBJ_HIT(obj)->health = target->health;
    }
    if (OBJ_HIT(obj)->health <= 0) {
        obj->segment.trans.flags |= TARGET_HIDDEN;
        return;
    }
    if (updateRate < target->hiddenTimer) {
        target->hiddenTimer -= updateRate;
        obj->segment.trans.flags |= TARGET_HIDDEN;
    } else if (target->hiddenTimer > 0) {
        updateRate -= target->hiddenTimer;
        target->hiddenTimer = 0;
    }
    if (target->hiddenTimer == 0) {
        if (updateRate < target->shownTimer) {
            target->shownTimer -= updateRate;
            obj->segment.trans.flags &= ~TARGET_HIDDEN;
        } else {
            target->shownTimer = 0;
            obj->segment.trans.flags |= TARGET_HIDDEN;
        }
    }
}

void multiptargetInit(Object *obj, MultiTargetEntry *entry, s32 arg2) {
    MultiTarget *target;

    obj->segment.trans.rotation.y_rotation = entry->rotationY << 8;
    obj->segment.trans.rotation.x_rotation = entry->rotation << 8;
    obj->segment.trans.rotation.z_rotation = -0x4000;
    obj->segment.trans.scale = entry->scale * ((MultiTargetHeader *) obj->segment.header)->scale * 0.05f;
    target = (MultiTarget *) obj->racer;
    target->hiddenTimer = entry->hiddenTime * TICKS_PER_SECOND / 100;
    target->shownTimer = entry->shownTime * TICKS_PER_SECOND / 100;
    target->raised = 0;
    target->health = entry->health << 8;
    obj->unk88 = entry->score * 10;
    hitInitObjectHit(obj, target->health, 0, 8, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
    OBJ_HIT(obj)->flags &= ~TARGET_HIT_ENABLED;
}

void multiptargetControl(Object *obj, s32 updateRate) {
    MultiTarget *target;

    target = (MultiTarget *) obj->racer;
    if (target->hiddenTimer != 0) {
        OBJ_HIT(obj)->health = target->health;
    } else if (OBJ_HIT(obj)->health > 0) {
        OBJ_HIT(obj)->health -= obj->unk5C->unk130;
        if (OBJ_HIT(obj)->health <= 0) {
            amSndPlay(SOUND_TARGET_HIT, NULL);
        }
    }
    if (OBJ_HIT(obj)->health <= 0) {
        if (target->raised > 0) {
            target->raised -= updateRate << 5;
            if (target->raised < 0) {
                target->raised = 0;
            }
            obj->segment.trans.rotation.z_rotation = (target->raised << 6) + TARGET_LOWERED_ANGLE;
        } else {
            obj->segment.trans.flags |= TARGET_HIDDEN;
        }
        OBJ_HIT(obj)->flags &= ~TARGET_HIT_ENABLED;
    } else {
        if (updateRate < target->hiddenTimer) {
            target->hiddenTimer -= updateRate;
            obj->segment.trans.flags |= TARGET_HIDDEN;
        } else if (target->hiddenTimer > 0) {
            updateRate -= target->hiddenTimer;
            target->hiddenTimer = 0;
        }
        if (target->hiddenTimer == 0) {
            if (updateRate < target->shownTimer) {
                if (target->raised < TARGET_RAISED) {
                    target->raised += updateRate << 4;
                    if (target->raised > TARGET_RAISED) {
                        target->raised = TARGET_RAISED;
                    }
                    obj->segment.trans.rotation.z_rotation = (target->raised << 6) + TARGET_LOWERED_ANGLE;
                } else {
                    target->shownTimer -= updateRate;
                }
                obj->segment.trans.flags &= ~TARGET_HIDDEN;
                OBJ_HIT(obj)->flags |= TARGET_HIT_ENABLED;
            } else if (target->raised > 0) {
                target->raised -= updateRate << 4;
                if (target->raised < 0) {
                    target->raised = 0;
                }
                obj->segment.trans.rotation.z_rotation = (target->raised << 6) + TARGET_LOWERED_ANGLE;
            } else {
                target->shownTimer = 0;
                obj->segment.trans.flags |= TARGET_HIDDEN;
                OBJ_HIT(obj)->flags &= ~TARGET_HIT_ENABLED;
            }
        }
    }
}
