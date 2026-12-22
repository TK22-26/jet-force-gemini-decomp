// RunLink resolves these imports on load. Keep the original header prototypes.
#define addObjectLight rl_addObjectLight
#define killLight rl_killLight
#define changeLightColour rl_changeLightColour
#define changeLightIntensity rl_changeLightIntensity
#define levelGetLevel rl_levelGetLevel
#define objGetObjList rl_objGetObjList
#define lightSetObjectLight rl_lightSetObjectLight

#include "common.h"
#include "level.h"
#include "lights.h"
#include "objects.h"
#include "overlays/overlay23.h"
#include "overlays/overlay39.h"

#define DAY_KEY_COUNT 12 // One key every two hours.
#define DAY_NOON 6

// Linear blend between two keys. The fraction has 14 bits.
#define DAY_BLEND(field) (key->field + (((nextKey->field - key->field) * fraction) >> 14))

/* Size: 0x14 bytes */
typedef struct DayKey {
    /* 0x00 */ u8 trackRed;
    /* 0x01 */ u8 trackGreen;
    /* 0x02 */ u8 trackBlue;
    /* 0x03 */ u8 fogRed;
    /* 0x04 */ u8 fogGreen;
    /* 0x05 */ u8 fogBlue;
    /* 0x06 */ u16 fogNear;
    /* 0x08 */ u16 fogFar;
    /* 0x0A */ u8 lightRed;
    /* 0x0B */ u8 lightGreen;
    /* 0x0C */ u8 lightBlue;
    /* 0x0D */ u8 lightIntensity;
    /* 0x0E */ s16 lightPitch;
    /* 0x10 */ s16 lightYaw;
    /* 0x12 */ u8 objectLight;
    /* 0x13 */ u8 unk13;
} DayKey;

typedef struct DayLight {
    /* 0x00 */ u8 pad0[0x2];
    /* 0x02 */ u8 dirty; // 1 = position, 2 = colour, 4 = direction
    /* 0x03 */ u8 pad3[0x55];
    /* 0x58 */ s16 yaw;
    /* 0x5A */ s16 pitch;
} DayLight;

typedef struct DayLevel {
    /* 0x00 */ u8 pad0[0xDB];
    /* 0xDB */ u8 lightMax;
    /* 0xDC */ u8 lightMin;
    /* 0xDD */ u8 padDD;
    /* 0xDE */ u8 unkDE;
    /* 0xDF */ u8 lightOverride;
} DayLevel;

typedef struct DayObjectHeader {
    /* 0x00 */ u8 pad0[0x1E];
    /* 0x1E */ s8 lightingMode;
} DayObjectHeader;

typedef struct DayObjectLighting {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s32 lights[1]; // ObjectLightEntry in lights.c.
} DayObjectLighting;

// View of Object with the fields used here.
typedef struct DayObject {
    /* 0x00 */ u8 pad0[0x40];
    /* 0x40 */ DayObjectHeader *header;
    /* 0x44 */ u8 pad44[0x10];
    /* 0x54 */ DayObjectLighting *lighting;
    /* 0x58 */ u8 pad58[0x49];
    /* 0xA1 */ u8 unkA1;
} DayObject;

DayKey gDayKeys[DAY_KEY_COUNT] = {
    { 64, 64, 64, 0, 0, 0, 980, 1010, 255, 255, 255, 255, -0x200E, -0x71D0, 32, 0 },
    { 64, 64, 64, 0, 0, 0, 980, 1010, 255, 255, 255, 255, -0x200E, -0x71D0, 32, 0 },
    { 64, 64, 64, 0, 0, 0, 980, 1010, 255, 255, 255, 255, -0x200E, -0x71D0, 32, 0 },
    { 255, 255, 224, 255, 255, 224, 970, 1020, 255, 255, 224, 128, -0x1564, -0x3FFC, 85, 0 },
    { 255, 255, 255, 255, 255, 255, 983, 1020, 255, 255, 255, 224, -0x1C80, -0x2AA8, 100, 0 },
    { 255, 255, 255, 255, 255, 255, 985, 1020, 255, 255, 255, 240, -0x2AB8, -0x1554, 120, 0 },
    { 255, 255, 255, 255, 255, 255, 988, 1023, 255, 255, 255, 255, -0x31D4, 0, 128, 0 },
    { 255, 255, 255, 255, 255, 255, 985, 1020, 255, 255, 255, 255, -0x2AB8, 0x1554, 120, 0 },
    { 255, 224, 192, 255, 224, 192, 985, 1020, 255, 240, 192, 240, -0x1C80, 0x2AA8, 100, 0 },
    { 255, 192, 128, 200, 128, 8, 980, 1020, 255, 192, 128, 224, -0x1564, 0x3FFC, 85, 0 },
    { 128, 128, 128, 128, 128, 128, 980, 1020, 255, 255, 240, 128, -0x11D6, -0x5560, 48, 0 },
    { 64, 64, 64, 0, 0, 0, 980, 1010, 255, 255, 255, 255, -0x200E, -0x71D0, 32, 0 },
};
DayLight *gDayLight = NULL;
s32 gDayStopAtNoon = FALSE;

s32 gDayKey;
s32 gDayTime;    // Time since the current key.
s32 gDayKeyTime; // Time between two keys.
s32 gDayTrackRed;
s32 gDayTrackGreen;
s32 gDayTrackBlue;
s32 gDayFogRed;
s32 gDayFogGreen;
s32 gDayFogBlue;
s32 gDayFogNear;
s32 gDayFogFar;
s32 gDayObjectLight;
s32 gDayUnk30;

void lightSetObjectLight(s32 *light, s32 min, s32 max, s16 pitch, s16 yaw, s32 shift);

// This exported function is also called through the import table.
extern void rl_dayUpdate(s32 updateRate);

void dayInit(f32 hour, s32 hourTime) {
    ObjectHeader48 light;
    DayLevel *level;

    gDayKeyTime = hourTime * 2;
    gDayKey = (s32) hour >> 1;
    gDayTime = (hour - (gDayKey << 1)) * hourTime;
    light.unk0 = 0;
    light.unk1 = 3;
    light.unk2 = 0x41;
    light.unk4 = 0;
    light.unk3 = -1;
    light.unk6 = 0;
    light.unk8 = 0;
    light.unkA = 0;
    light.unk13 = 255;
    light.unkC = 100;
    light.unkE = 100;
    light.unk14 = -1;
    light.unk16 = 0;
    light.unk17 = 0;
    gDayLight = (DayLight *) addObjectLight(NULL, &light);
    level = (DayLevel *) levelGetLevel();
    gDayObjectLight = level->lightMin;
    gDayUnk30 = level->unkDE;
    gDayStopAtNoon = FALSE;
    rl_dayUpdate(0);
}

void _AutoExit00023(void) {
    if (gDayLight != NULL) {
        killLight(gDayLight);
        gDayLight = NULL;
    }
}

void dayUpdate(s32 updateRate) {
    s32 first;
    s32 last;
    s32 fraction;
    s32 light;
    s32 oldKey;
    DayKey *key;
    DayKey *nextKey;
    DayLevel *level;
    DayObject **objList;
    DayObject *obj;

    if (gDayStopAtNoon && gDayKey == DAY_NOON && gDayTime == 0) {
        return;
    }
    if (gDayStopAtNoon) {
        oldKey = gDayKey;
    }
    gDayTime += updateRate;
    while (gDayTime >= gDayKeyTime) {
        gDayKey++;
        if (gDayKey >= DAY_KEY_COUNT) {
            gDayKey = 0;
        }
        gDayTime -= gDayKeyTime;
    }
    if (gDayStopAtNoon && oldKey < DAY_NOON && gDayKey >= DAY_NOON) {
        gDayKey = DAY_NOON;
        gDayTime = 0;
    }
    key = &gDayKeys[gDayKey];
    nextKey = gDayKeys;
    if (gDayKey < DAY_KEY_COUNT - 1) {
        nextKey += gDayKey + 1;
    }
    fraction = (gDayTime << 14) / gDayKeyTime;
    gDayTrackRed = DAY_BLEND(trackRed);
    gDayTrackGreen = DAY_BLEND(trackGreen);
    gDayTrackBlue = DAY_BLEND(trackBlue);
    gDayFogRed = DAY_BLEND(fogRed);
    gDayFogGreen = DAY_BLEND(fogGreen);
    gDayFogBlue = DAY_BLEND(fogBlue);
    gDayFogNear = DAY_BLEND(fogNear);
    gDayFogFar = DAY_BLEND(fogFar);
    if (gDayLight != NULL) {
        gDayLight->pitch = DAY_BLEND(lightPitch);
        gDayLight->yaw = DAY_BLEND(lightYaw);
        gDayLight->dirty |= 4;
        changeLightColour((UnkLight *) gDayLight, DAY_BLEND(lightRed), DAY_BLEND(lightGreen), DAY_BLEND(lightBlue));
        changeLightIntensity((UnkLight *) gDayLight, DAY_BLEND(lightIntensity));
    }
    level = (DayLevel *) levelGetLevel();
    light = DAY_BLEND(objectLight);
    gDayUnk30 = DAY_BLEND(unk13);
    level->unkDE = gDayUnk30;
    level->lightOverride = TRUE;
    if (light != gDayObjectLight) {
        gDayObjectLight = light;
        level->lightMin = light;
        level->lightMax = light + 1;
        objList = (DayObject **) objGetObjList(&first, &last);
        while (first < last) {
            obj = objList[first++];
            if (obj->lighting != NULL && obj->header->lightingMode == 0 && obj->unkA1 == 0) {
                lightSetObjectLight(obj->lighting->lights, light, light + 1, 0, 0, 0);
            }
        }
    }
}

void dayStopAtNoon(void) {
    gDayStopAtNoon = TRUE;
}

void dayGetFog(s16 *near, s16 *far, u8 *r, u8 *g, u8 *b) {
    *near = gDayFogNear;
    *far = gDayFogFar;
    *r = gDayFogRed;
    *g = gDayFogGreen;
    *b = gDayFogBlue;
}

void dayGetTrackFade(s32 *red, s32 *green, s32 *blue) {
    *red = gDayTrackRed;
    *green = gDayTrackGreen;
    *blue = gDayTrackBlue;
}
