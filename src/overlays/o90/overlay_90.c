// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define trackGetBlock rl_trackGetBlock
#define changeLightColour rl_changeLightColour
#define changeLightIntensity rl_changeLightIntensity
#define sparkSetGravity rl_sparkSetGravity
#define mathRnd rl_mathRnd
#define sparkAdd rl_sparkAdd
#define objFreeObject rl_objFreeObject
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "lights.h"
#include "math/math.h"
#include "objects.h"

#define FIREWORK_HIDDEN 0x400 // Object flag set while the shell is not visible.

#ifdef VERSION_pal
#define FIREWORK_FADE_TIME 100
#else
#define FIREWORK_FADE_TIME 120
#endif

#ifdef VERSION_pal
#define TICKS_PER_SECOND 50
#else
#define TICKS_PER_SECOND 60
#endif

typedef enum FireworkState {
    FIREWORK_RISING,
    FIREWORK_BURST,
    FIREWORK_SECOND_BURST,
    FIREWORK_FADING // Counts up to FIREWORK_FADE_TIME + FIREWORK_FADING.
} FireworkState;

typedef struct FireworkEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 speed;
    /* 0x10 */ u8 red;
    /* 0x11 */ u8 green;
    /* 0x12 */ u8 blue;
    /* 0x13 */ u8 size;
    /* 0x14 */ s16 delay;      // Hundredths of a second.
    /* 0x16 */ s16 repeatTime; // Hundredths of a second.
} FireworkEntry;

typedef struct Firework {
    /* 0x00 */ u8 state;
    /* 0x01 */ u8 red;
    /* 0x02 */ u8 green;
    /* 0x03 */ u8 blue;
    /* 0x04 */ u8 pad4;
    /* 0x05 */ u8 sparkCount;
    /* 0x06 */ u8 minDuration;
    /* 0x07 */ u8 maxDuration;
    /* 0x08 */ s16 minSpeed;
    /* 0x0A */ s16 maxSpeed;
    /* 0x0C */ f32 scale;
    /* 0x10 */ Vec3f position;
    /* 0x1C */ s16 speed;
    /* 0x1E */ s16 repeatTime; // Zero removes the firework once it has faded.
} Firework;

typedef struct FireworkHeader {
    /* 0x00 */ f32 scale;
} FireworkHeader;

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

#define OBJ_BLOCK(obj) (*(s16 *) &(obj)->segment.pad2C[2])
#define OBJ_LIGHTS(obj) ((UnkLight **) (obj)->unk74)
#define OBJ_DELAY(obj) ((obj)->unk88)
#define OBJ_NEXT_DELAY(obj) (*(s32 *) (obj)->pad8C)

s32 trackGetBlock(f32 x, f32 y, f32 z);
void sparkSetGravity(f32 gravity);
void *sparkAdd(SparkParams *params);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);

// Burst settings for each firework size.
s32 gFireworkSparkCounts[4] = { 16, 24, 32, 48 };
s32 gFireworkMinDurations[4] = { 8, 9, 10, 10 };
s32 gFireworkMaxDurations[4] = { 10, 11, 12, 12 };
s32 gFireworkMinSpeeds[4] = { 450, 500, 550, 600 };
s32 gFireworkMaxSpeeds[4] = { 475, 550, 625, 700 };
f32 gFireworkScales[4] = { 8.0f, 9.5f, 11.0f, 12.5f };

void fireworkResetForLaunch(Object *obj, Firework *firework) {
    obj->segment.unk24 = -firework->speed * 0.01f;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    obj->segment.trans.x_position = firework->position.x;
    obj->segment.trans.y_position = firework->position.y;
    obj->segment.trans.z_position = firework->position.z;
    OBJ_BLOCK(obj) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                   obj->segment.trans.z_position);
    firework->state = FIREWORK_RISING;
    OBJ_DELAY(obj) = OBJ_NEXT_DELAY(obj);
}

void fireworkInit(Object *obj, FireworkEntry *entry) {
    UnkLight **lights;
    Firework *firework;

    firework = (Firework *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.unk24 = -entry->speed * 0.01f;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    firework->state = FIREWORK_RISING;
    firework->red = entry->red;
    firework->green = entry->green;
    firework->blue = entry->blue;
    firework->sparkCount = gFireworkSparkCounts[entry->size & 3];
    firework->minDuration = gFireworkMinDurations[entry->size & 3];
    firework->maxDuration = gFireworkMaxDurations[entry->size & 3];
    firework->minSpeed = gFireworkMinSpeeds[entry->size & 3];
    firework->maxSpeed = gFireworkMaxSpeeds[entry->size & 3];
    firework->scale = gFireworkScales[entry->size & 3];
    firework->position.x = obj->segment.trans.x_position;
    firework->position.y = obj->segment.trans.y_position;
    firework->position.z = obj->segment.trans.z_position;
    firework->speed = entry->speed;
    firework->repeatTime = entry->repeatTime * TICKS_PER_SECOND / 100;
    lights = OBJ_LIGHTS(obj);
    if (lights != NULL && lights[0] != NULL) {
        changeLightColour(lights[0],firework->red, firework->green, firework->blue);
    }
    OBJ_DELAY(obj) = entry->delay * TICKS_PER_SECOND / 100;
    OBJ_NEXT_DELAY(obj) = firework->repeatTime;
}

void fireworkControl(Object *obj, s32 updateRate) {
    s32 i;
    SparkParams spark;
    Firework *firework;
    UnkLight *light;
    f32 brightness;

    firework = (Firework *) obj->racer;
    if (obj->unk74 != NULL) {
        light = OBJ_LIGHTS(obj)[0];
    } else {
        light = NULL;
    }
    obj->segment.trans.scale = ((FireworkHeader *) obj->segment.header)->scale;
    obj->unk84 = 0;
    OBJ_NEXT_DELAY(obj) -= updateRate;
    if (OBJ_DELAY(obj) > 0) {
        obj->segment.trans.flags |= FIREWORK_HIDDEN;
        OBJ_DELAY(obj) -= updateRate;
        if (OBJ_DELAY(obj) <= 0) {
            OBJ_NEXT_DELAY(obj) = firework->repeatTime + OBJ_DELAY(obj);
        }
    } else if (firework->state == FIREWORK_RISING) {
        obj->segment.trans.flags &= ~FIREWORK_HIDDEN;
        i = updateRate;
        while (i--) {
            obj->segment.trans.x_position += obj->segment.unk1C;
            obj->segment.trans.y_position += obj->segment.unk20;
            obj->segment.trans.z_position += obj->segment.unk24;
            obj->segment.unk1C *= 0.99f;
            obj->segment.unk20 -= 0.2f;
            obj->segment.unk24 *= 0.99f;
        }
        OBJ_BLOCK(obj) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                       obj->segment.trans.z_position);
        if (obj->segment.unk20 < 0.0f) {
            firework->state = FIREWORK_BURST;
        }
        if (light != NULL) {
            changeLightIntensity(light, 64);
        }
        obj->unk84 = 1;
    } else if (firework->state < FIREWORK_FADING) {
        obj->segment.trans.scale *= firework->scale;
        i = firework->sparkCount;
        i >>= 1;
        spark.position.x = obj->segment.trans.x_position;
        spark.position.y = obj->segment.trans.y_position;
        spark.position.z = obj->segment.trans.z_position;
        spark.length = 10.0f;
        spark.textureId = 20;
        spark.opacity = 255;
        spark.startColour = 0xFFFFFFFF;
        spark.endColour = (firework->red << 24) | (firework->green << 16) | (firework->blue << 8) | 0xFF;
        sparkSetGravity(0.075f);
        while (i--) {
            spark.rotationY = mathRnd(-0x8000, 0x7FFF);
            spark.rotationX = mathRnd(-0x4000, 0x4000);
            spark.speed = mathRnd(firework->minSpeed, firework->maxSpeed) * 0.01f;
            spark.duration = mathRnd(firework->minDuration, firework->maxDuration);
            sparkAdd(&spark);
        }
        firework->state++;
        if (light != NULL) {
            changeLightIntensity(light, 255);
        }
    } else {
        obj->segment.trans.flags |= FIREWORK_HIDDEN;
        firework->state += updateRate;
        if (firework->state >= FIREWORK_FADE_TIME + FIREWORK_FADING) {
            if (firework->repeatTime == 0) {
                objFreeObject(obj);
                return;
            }
            fireworkResetForLaunch(obj, firework);
        } else if (light != NULL) {
            brightness = 1.0f - (firework->state - 2) / (f32) FIREWORK_FADE_TIME;
            changeLightIntensity(light, (s32) (255.0f * brightness));
        }
    }
    partUpdateTriggers(obj, updateRate);
}
