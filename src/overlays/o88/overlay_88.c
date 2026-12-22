// RunLink resolves these imports on load. Keep the original header prototypes.
#define camGetPtr rl_camGetPtr
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetPitchXYZ rl_amSndSetPitchXYZ
#define alCents2Ratio rl_alCents2Ratio

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "objects.h"

// macros.h maps sqrtf to a builtin for the GCC syntax check.
#undef sqrtf
#define sqrtf rl_sqrtf

typedef struct DopplerPoint {
    /* 0x00 */ u16 soundId;
    /* 0x04 */ f32 distance; // Camera distance on the previous update
    /* 0x08 */ f32 pitch;    // Smoothed offset from normal pitch
    /* 0x0C */ SoundMask *soundMask;
} DopplerPoint;

typedef struct DopplerPointEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 soundId;
} DopplerPointEntry;

f32 sqrtf(f32 value);
f32 alCents2Ratio(s32 cents);
void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch);

void dopplerPointInit(Object *obj, DopplerPointEntry *entry) {
    DopplerPoint *point;

    point = (DopplerPoint *) obj->racer;
    point->soundId = entry->soundId;
    point->pitch = 1.0f;
    point->distance = 0.0f;
}

void dopplerPointControl(Object *obj, s32 updateRate) {
    DopplerPoint *point;
    Camera *camera;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distanceSquared;
    f32 distance;
    f32 speed;
    f32 ratio;
    f32 pitch;
    s32 cents;
    f32 target;

    point = (DopplerPoint *) obj->racer;
    camera = camGetPtr();
    dx = obj->segment.trans.x_position - camera->trans.x_position;
    dy = obj->segment.trans.y_position - camera->trans.y_position;
    dz = obj->segment.trans.z_position - camera->trans.z_position;
    distanceSquared = dx * dx + dy * dy + dz * dz;
    if (distanceSquared > 2250000.0f) {
        if (point->soundMask != NULL) {
            amSndStopXYZ(point->soundMask);
        }
    } else {
        if (point->soundMask == NULL) {
            amSndPlayXYZ(point->soundId, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 1, &point->soundMask);
        }
        distance = sqrtf(distanceSquared);
        speed = (point->distance - distance) / updateRate;
        speed *= 3.0f;
        if (speed > 15.0f) {
            speed = 15.0f;
        } else if (speed < -15.0f) {
            speed = -15.0f;
        }
        cents = (70.0f + speed) / (70.0f - speed) * 315.0f;
        ratio = alCents2Ratio(cents);
        target = ratio - 1.2f;
        point->pitch += (target - point->pitch) * 0.5f;
        if (point->pitch > 0.8f) {
            point->pitch = 0.8f;
        } else if (point->pitch < -0.8f) {
            point->pitch = -0.8f;
        }
        point->distance = distance;
        pitch = (point->pitch + 1.0f) * 100.0f;
        amSndSetPitchXYZ(point->soundMask, pitch);
    }
}
