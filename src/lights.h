#ifndef _LIGHTS_H_
#define _LIGHTS_H_

#include <PR/ultratypes.h>
#include "structs.h"

/* Size: 0x74 bytes. Active light source. */
typedef struct LightSource {
    /* 0x00 */ u8 type;
    /* 0x01 */ u8 falloff;
    /* 0x02 */ u8 dirty; // 1 = position, 2 = colour, 4 = direction
    /* 0x03 */ u8 flags;
    /* 0x04 */ u16 unk4;
    /* 0x06 */ s16 joint;
    /* 0x08 */ Vec3f home;
    /* 0x14 */ Object *owner;
    /* 0x18 */ Vec3f pos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 height;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 radiusSquare;
    /* 0x34 */ f32 radiusInverse;
    /* 0x38 */ f32 minY;
    /* 0x3C */ f32 maxY;
    /* 0x40 */ u8 red;
    /* 0x41 */ u8 green;
    /* 0x42 */ u8 blue;
    /* 0x43 */ u8 intensity;
    /* 0x44 */ f32 intensityF;
    /* 0x48 */ unkResetColourCycle colourCycle;
    /* 0x58 */ s16 yaw;
    /* 0x5A */ s16 pitch;
    /* 0x5C */ s16 yawSpeed;
    /* 0x5E */ s16 pitchSpeed;
    /* 0x60 */ Vec3f direction;
    /* 0x6C */ void *trackLight;
    /* 0x70 */ ObjectLightUnk70 *table;
} LightSource;

extern s32 D_800A1000_A1C00; //gMaxLights
extern LightSource *D_800A100C_A1C0C;
extern s32 D_800A1004_A1C04;
extern LightSource **D_800A1008_A1C08; //gActiveLights

void setupLights(s32 count, s32 arg1, s32 arg2);
void lightUpdateLightSource(LightSource *light, s32 arg1);
ObjectLight *addObjectLight(Object *, ObjectHeader48 *);
void lightSetupLightSources(Object *obj);
f32 lightDistanceCalc(f32 arg0, f32 arg1, f32 arg2, s32 arg3);
void lightCreateLightTable(s32 arg0, s32 arg1, s32 arg2, s32* arg3);
void turnLightOff(UnkLight *light);
void turnLightOn(UnkLight *light);
void toggleLight(UnkLight *light);
void changeLightColour(UnkLight *light, u8 red, u8 green, u8 blue);
void changeLightColourCycle(LightSource *light, s32 cycle);
void changeLightIntensity(UnkLight *light, u8 intensity);
void lightUpdateLights(s32 arg0);
LightSource **lightGetLights(s32 *arg0);
f32 lightDirectionCalc(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6);
s32 lightKillGlowingLight(void *arg0); //TODO: arg0 typing is incorrect
void freeLights(void);
void killLight(void *light);

#endif
