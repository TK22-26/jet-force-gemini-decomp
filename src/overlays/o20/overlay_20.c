// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitInitObjectHit rl_hitInitObjectHit
#define amSndPlayXYZ rl_amSndPlayXYZ
#define mathRnd rl_mathRnd
#define partUpdateTriggers rl_partUpdateTriggers
#define hitPlayer rl_hitPlayer
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "objects.h"

#define FIREFLY_OBJECT_ID 434
#define FIREFLY_SOUND 445

#ifdef VERSION_pal
#define FIREFLY_INITIAL_TIMER 600
#define FIREFLY_TIMER_LIMIT 150
#else
#define FIREFLY_INITIAL_TIMER 720
#define FIREFLY_TIMER_LIMIT 180
#endif

typedef struct TreeEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 modelIndex;
    /* 0x0B */ u8 scale; // 64 is full size
    /* 0x0C */ u8 angle;
    /* 0x0D */ u8 solid;
} TreeEntry;

typedef struct FireflyEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 pad2[0x9];
    /* 0x0B */ u8 scale; // 64 is full size
} FireflyEntry;

// Object header fields used by this unit.
typedef struct TreeObjectHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x1B];
    /* 0x1F */ s8 numModels;
    /* 0x20 */ u8 pad20[0x2];
    /* 0x22 */ s8 numTriggers;
    /* 0x23 */ u8 pad23[0x31];
    /* 0x54 */ f32 shadowScale;
} TreeObjectHeader;

typedef struct TreeShadow {
    /* 0x00 */ f32 scale;
} TreeShadow;

// State kept in the object itself at 0x88.
typedef struct TreeShake {
    /* 0x00 */ s32 unk0; // Copied from the hit at 0x3C
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 angle;
} TreeShake;

// View of ObjectHit with the collision flags at 0x0A.
typedef struct TreeHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
    /* 0x0C */ u8 padC[0x30];
    /* 0x3C */ s32 unk3C;
} TreeHit;

// View of Object with the fields used by this unit.
typedef struct TreeObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x22];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[0x5];
    /* 0x40 */ TreeObjectHeader *header;
    /* 0x44 */ u8 pad44[0x6];
    /* 0x4A */ s16 objectID;
    /* 0x4C */ TreeHit *hit;
    /* 0x50 */ TreeShadow *shadow;
    /* 0x54 */ u8 pad54[0x14];
    /* 0x68 */ SoundMask **soundMask;
    /* 0x6C */ u8 pad6C[0x18];
    /* 0x84 */ s32 triggers;
    union {
        /* 0x88 */ TreeShake shake;
        struct {
            /* 0x88 */ s32 timer;
            /* 0x8C */ s32 unk8C;
        };
    };
} TreeObject;

void hitInitObjectHit(TreeObject *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ,
                      f32 radius, f32 height, f32 arg9, f32 argA, u16 flags);
void partUpdateTriggers(TreeObject *obj, s32 updateRate);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
void objFreeObject(TreeObject *obj);

void treeInit(TreeObject *obj, TreeEntry *entry) {
    f32 scale;

    obj->trans.flags |= 2;
    scale = entry->scale & 0xFF;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale /= 64;
    obj->trans.scale = obj->header->scale * scale;
    if (obj->shadow != NULL) {
        obj->shadow->scale = obj->header->shadowScale * scale;
    }
    obj->modelIndex = entry->modelIndex;
    obj->trans.rotation.y_rotation = (entry->angle & 0xFF) << 10;
    if (entry->solid) {
        hitInitObjectHit(obj, -1, 2, 1, 0, 0, 0, 20, 10, -1, 1, 17);
    }
    if (obj->modelIndex >= obj->header->numModels) {
        obj->modelIndex = 0;
    }
    obj->timer = 0;
    obj->unk8C = 0;
}

void treeControl(TreeObject *obj, s32 updateRate) {
    TreeShake *shake;

    if (obj->hit != NULL) {
        shake = &obj->shake;
        if (shake->timer > 0) {
            shake->timer -= updateRate;
        }
        if ((obj->hit->flags & 2) && shake->timer <= 0) {
            amSndPlayXYZ(0, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            shake->unk0 = obj->hit->unk3C;
            shake->angle = 0x71C;
            shake->timer = 10;
            obj->triggers = 1 << (obj->header->numTriggers < 2 ? 0 : mathRnd(0, obj->header->numTriggers - 1));
            partUpdateTriggers(obj, 2);
        } else if (shake->timer <= 0) {
            shake->unk0 = 0;
        }
        obj->trans.rotation.z_rotation = shake->angle;
        shake->angle = (shake->angle * -200) >> 8;
    }
}

void fireflyInit(TreeObject *obj, FireflyEntry *entry) {
    SoundMask **soundMask;

    soundMask = obj->soundMask;
    obj->trans.scale = obj->header->scale * entry->scale * 0.015625f;
    if (obj->trans.scale < 0.01f) {
        obj->trans.scale = 0.01f;
    }
    obj->timer = 0;
    obj->unk8C = 0;
    if (obj->objectID == FIREFLY_OBJECT_ID) {
        obj->timer = FIREFLY_INITIAL_TIMER;
        obj->trans.flags |= 0x400;
    }
    if (entry->objectID == FIREFLY_OBJECT_ID) {
        amSndPlayXYZ(FIREFLY_SOUND, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 1, soundMask);
    } else {
        *soundMask = NULL;
    }
}

void fireflyControl(TreeObject *obj, s32 updateRate) {
    Object *players[8];

    if (obj->timer > FIREFLY_TIMER_LIMIT && obj->unk8C == 0) {
        obj->timer = FIREFLY_TIMER_LIMIT;
    }
    if ((obj->timer == 0 || obj->timer > FIREFLY_TIMER_LIMIT) &&
        hitPlayer(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 600.0f, 0, players)) {
        obj->triggers = 1;
    } else {
        obj->triggers = 0;
    }
    partUpdateTriggers(obj, updateRate);
    if (obj->timer != 0) {
        obj->timer -= updateRate;
        if (obj->timer <= 0) {
            objFreeObject(obj);
        }
    }
}
