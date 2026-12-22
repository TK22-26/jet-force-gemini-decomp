// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetGameFlag rl_mainGetGameFlag
#define mainSetGameFlag rl_mainSetGameFlag
#define hitInitObjectHit rl_hitInitObjectHit
#define partUpdateTriggers rl_partUpdateTriggers
#define mathRnd rl_mathRnd
#define sparkAdd rl_sparkAdd
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objGetPlayerNo rl_objGetPlayerNo
#define instQueueMsg rl_instQueueMsg

#include "common.h"
#include "audio.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"

#define FLAG_COUNT 96
#define SPARK_COUNT 12
#define SOUND_TARGET_DESTROYED 0x1F0

// The object header stores this signed byte as padding.
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
// Bit mask of particle triggers. The original store uses an unsigned type.
#define OBJ_TRIGGERS(obj) (*(u32 *) &(obj)->unk84)

typedef struct FlagTargetEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 flag;
    /* 0x0B */ u8 health;
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
} FlagTargetEntry;

// Parameters read by sparkAdd.
typedef struct SparkParams {
    /* 0x00 */ s16 rotationY;
    /* 0x02 */ s16 rotationX;
    /* 0x04 */ f32 speed;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ f32 length;
    /* 0x18 */ s16 textureId;
    /* 0x1A */ u8 duration;
    /* 0x1B */ u8 opacity;
    /* 0x1C */ u32 startColour;
    /* 0x20 */ u32 endColour;
} SparkParams;

s32 mainGetGameFlag(s32 flag);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void partUpdateTriggers(Object *obj, s32 updateRate);
void *sparkAdd(SparkParams *params);
Object *objGetPlayerNo(s32 playerNo);
void instQueueMsg(Object_Racer *player, s32 message);

// Message shown when each flag is set, or -1 for none.
s16 gFlagMessages[FLAG_COUNT] = {
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
#ifdef VERSION_pal
    0x132, 0x132, 0x132, 0x132, 0x132, 0x132, 0x132, 0x132,
#else
    0x131, 0x131, 0x131, 0x131, 0x131, 0x131, 0x131, 0x131,
#endif
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
};

void flagtargetInit(Object *obj, FlagTargetEntry *entry) {
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->unk88 = entry->flag;
    if (mainGetGameFlag(obj->unk88)) {
        OBJ_MODEL_INDEX(obj) = 1;
    } else {
        OBJ_MODEL_INDEX(obj) = 0;
    }
    hitInitObjectHit(obj, entry->health << 8, 0, 8, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
}

void flagtargetControl(Object *obj, s32 updateRate) {
    ObjectHit *hit;
    SparkParams spark;
    s32 i;
    Object *player;

    if (OBJ_MODEL_INDEX(obj) == 0) {
        hit = obj->unk4C;
        if (hit != NULL && obj->unk5C != NULL) {
            hit->unk6 -= obj->unk5C->unk130;
            if (hit->unk6 <= 0) {
                OBJ_MODEL_INDEX(obj) = 1;
                OBJ_TRIGGERS(obj) = 1;
                partUpdateTriggers(obj, 2);
                spark.position.x = obj->segment.trans.x_position;
                spark.position.y = obj->segment.trans.y_position;
                spark.position.z = obj->segment.trans.z_position;
                spark.textureId = 20;
                spark.duration = 10;
                spark.opacity = 255;
                spark.startColour = 0xFFFF80FF;
                spark.endColour = 0xFF0000FF;
                i = SPARK_COUNT;
                while (i--) {
                    spark.rotationY = mathRnd(-0x8000, 0x7FFF);
                    spark.rotationX = mathRnd(-0x3000, 0x3C00);
                    spark.speed = mathRnd(70, 90) * 0.1f;
                    spark.length = mathRnd(25, 50) * 0.1f;
                    sparkAdd(&spark);
                }
                hit->unk6 = 0;
                amSndPlayXYZ(SOUND_TARGET_DESTROYED, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
                mainSetGameFlag(obj->unk88, 1);
                if (gFlagMessages[obj->unk88] != -1) {
                    player = objGetPlayerNo(0);
                    if (player != NULL) {
                        instQueueMsg(player->racer, gFlagMessages[obj->unk88]);
                    }
                }
            }
        }
    }
}
