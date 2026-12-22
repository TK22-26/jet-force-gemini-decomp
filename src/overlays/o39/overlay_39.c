// RunLink resolves these imports on load. Keep the original header prototypes.
#define addObjectLight rl_addObjectLight
#define killLight rl_killLight
#define changeLightColour rl_changeLightColour
#define changeLightIntensity rl_changeLightIntensity

#include "common.h"
#include "lights.h"
#include "overlays/overlay39.h"

#define MANTIS_KEY_COUNT 11

// Linear blend between two keys. Callers truncate it to an integer.
#define MANTIS_BLEND(field) (key->field + ((nextKey->field - key->field) * fraction))

/* Size: 0x34 bytes */
typedef struct MantisKey {
    /* 0x00 */ f32 trackRed;
    /* 0x04 */ f32 trackGreen;
    /* 0x08 */ f32 trackBlue;
    /* 0x0C */ f32 fogRed;
    /* 0x10 */ f32 fogGreen;
    /* 0x14 */ f32 fogBlue;
    /* 0x18 */ f32 fogNear;
    /* 0x1C */ f32 fogFar;
    /* 0x20 */ f32 lightRed;
    /* 0x24 */ f32 lightGreen;
    /* 0x28 */ f32 lightBlue;
    /* 0x2C */ f32 lightIntensity;
    /* 0x30 */ f32 duration; // In seconds. Zero marks the last key.
} MantisKey;

// Two pairs of flashes, three seconds apart.
MantisKey gMantisKeys[MANTIS_KEY_COUNT] = {
    { 192.0f, 64.0f, 64.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 2.0f },
    { 192.0f, 64.0f, 64.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 0.1f },
    { 255.0f, 255.0f, 255.0f, 35.0f, 17.0f, 83.0f, 1018.0f, 1023.0f, 128.0f, 240.0f, 255.0f, 255.0f, 0.1f },
    { 192.0f, 64.0f, 64.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 0.1f },
    { 255.0f, 255.0f, 255.0f, 35.0f, 17.0f, 83.0f, 1018.0f, 1023.0f, 128.0f, 240.0f, 255.0f, 255.0f, 0.1f },
    { 192.0f, 64.0f, 64.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 3.0f },
    { 192.0f, 64.0f, 64.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 0.1f },
    { 255.0f, 255.0f, 255.0f, 35.0f, 17.0f, 83.0f, 1018.0f, 1023.0f, 128.0f, 240.0f, 255.0f, 255.0f, 0.1f },
    { 192.0f, 64.0f, 64.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 0.1f },
    { 255.0f, 255.0f, 255.0f, 35.0f, 17.0f, 83.0f, 1018.0f, 1023.0f, 128.0f, 240.0f, 255.0f, 255.0f, 0.1f },
    { 192.0f, 128.0f, 128.0f, 35.0f, 17.0f, 83.0f, 985.0f, 1009.0f, 128.0f, 240.0f, 255.0f, 0.0f, 0.0f },
};
UnkLight *gMantisLight = NULL;

f32 gMantisTime; // Time since the current key.
s32 gMantisKey;
s32 gMantisTrackRed;
s32 gMantisTrackGreen;
s32 gMantisTrackBlue;
s32 gMantisFogRed;
s32 gMantisFogGreen;
s32 gMantisFogBlue;
s32 gMantisFogNear;
s32 gMantisFogFar;

// This exported function is also called through the import table.
extern void rl_mantisLightingUpdate(s32 updateRate);

void mantisLightingInit(void) {
    ObjectHeader48 light;

    light.unk0 = 0;
    light.unk1 = 3;
    light.unk2 = 0x41;
    light.unk4 = 0;
    light.unk3 = -1;
    light.unk6 = 0;
    light.unk8 = 0;
    light.unkA = 0;
    light.unk13 = 0;
    light.unkC = 100;
    light.unkE = 100;
    light.unk14 = -1;
    light.unk16 = 0;
    light.unk17 = 198;
    gMantisLight = (UnkLight *) addObjectLight(NULL, &light);
    gMantisKey = 0;
    gMantisTime = 0.0f;
    rl_mantisLightingUpdate(0);
}

void mantisLightingFree(void) {
    if (gMantisLight != NULL) {
        killLight(gMantisLight);
        gMantisLight = NULL;
    }
}

void mantisLightingUpdate(s32 updateRate) {
    MantisKey *key;
    MantisKey *nextKey;
    f32 fraction;
    s32 intensity;
    s32 red;
    s32 green;
    s32 blue;

#ifdef VERSION_pal
    gMantisTime += updateRate / 50.0f;
#else
    gMantisTime += updateRate / 60.0f;
#endif
    key = &gMantisKeys[gMantisKey];
    while (gMantisTime >= key->duration) {
        gMantisTime -= key->duration;
        gMantisKey++;
        key++;
        if (key->duration == 0.0f) {
            gMantisKey = 0;
            key = gMantisKeys;
        }
    }
    nextKey = key + 1;
    if (nextKey->duration == 0.0f) {
        nextKey = gMantisKeys;
    }
    fraction = gMantisTime / key->duration;
    gMantisTrackRed = MANTIS_BLEND(trackRed);
    gMantisTrackGreen = MANTIS_BLEND(trackGreen);
    gMantisTrackBlue = MANTIS_BLEND(trackBlue);
    gMantisFogRed = MANTIS_BLEND(fogRed);
    gMantisFogGreen = MANTIS_BLEND(fogGreen);
    gMantisFogBlue = MANTIS_BLEND(fogBlue);
    gMantisFogNear = MANTIS_BLEND(fogNear);
    gMantisFogFar = MANTIS_BLEND(fogFar);
    if (gMantisLight != NULL) {
        red = MANTIS_BLEND(lightRed);
        green = MANTIS_BLEND(lightGreen);
        blue = MANTIS_BLEND(lightBlue);
        intensity = MANTIS_BLEND(lightIntensity);
        changeLightColour(gMantisLight, red, green, blue);
        changeLightIntensity(gMantisLight, intensity);
    }
}

void mantisLightingGetFog(s16 *near, s16 *far, u8 *r, u8 *g, u8 *b) {
    *near = gMantisFogNear;
    *far = gMantisFogFar;
    *r = gMantisFogRed;
    *g = gMantisFogGreen;
    *b = gMantisFogBlue;
}

void mantisLightingGetTrackFade(s32 *red, s32 *green, s32 *blue) {
    *red = gMantisTrackRed;
    *green = gMantisTrackGreen;
    *blue = gMantisTrackBlue;
}
