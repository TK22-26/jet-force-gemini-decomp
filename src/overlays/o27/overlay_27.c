// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree

#include "common.h"
#include "memory.h"

#define LIGHT_RAMP_STEPS 64
#define LIGHT_RAMP_SIZE (LIGHT_RAMP_STEPS * 3)

// Level header fields used by this unit.
typedef struct UnderWaterLevelHeader {
    /* 0x00 */ u8 pad0[0xF7];
    /* 0xF7 */ u8 lightMode; // 1 scales the original colour, other values keep the brighter one
    /* 0xF8 */ u8 red1;
    /* 0xF9 */ u8 green1;
    /* 0xFA */ u8 blue1;
    /* 0xFB */ u8 red2;
    /* 0xFC */ u8 green2;
    /* 0xFD */ u8 blue2;
    /* 0xFE */ u8 red3;
    /* 0xFF */ u8 green3;
    /* 0x100 */ u8 blue3;
} UnderWaterLevelHeader;

typedef struct SegmentLighting {
    /* 0x00 */ u8 *colours; // Three bytes per vertex
    /* 0x04 */ s16 *masks;  // One bit per vertex
} SegmentLighting;

/* Size: 0x48 bytes */
typedef struct LightSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ u8 pad4[0x20];
    /* 0x24 */ s16 numberOfVertices;
    /* 0x26 */ u8 pad26[0xC];
    /* 0x32 */ u8 unk32;
    /* 0x33 */ u8 pad33[0x1];
    /* 0x34 */ SegmentLighting *lighting;
    /* 0x38 */ u8 pad38[0x10];
} LightSegment;

typedef struct LightTrack {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ LightSegment *segments;
    /* 0x08 */ u8 pad8[0x12];
    /* 0x1A */ s16 numberOfSegments;
} LightTrack;

static u8 *gLightRamp = NULL;
static s32 gLightMode = 1;
static s32 gLightPhase = 0;

void underWaterLightsBuildRamp(u8 *ramp, s32 red, s32 green, s32 blue, s32 endRed, s32 endGreen, s32 endBlue) {
    s32 i;

    endRed -= red;
    endGreen -= green;
    endBlue -= blue;
    red <<= 6;
    green <<= 6;
    blue <<= 6;
    i = LIGHT_RAMP_STEPS;
    while (i--) {
        ramp[0] = red >> 6;
        ramp[1] = green >> 6;
        ramp[2] = blue >> 6;
        red += endRed;
        green += endGreen;
        blue += endBlue;
        ramp += 3;
    }
}

void underWaterLightsInit(UnderWaterLevelHeader *level) {
    gLightRamp = (u8 *) mmAlloc(LIGHT_RAMP_SIZE * 4, COLOUR_TAG_WHITE);
    if (gLightRamp != NULL) {
        underWaterLightsBuildRamp(gLightRamp, level->red3, level->green3, level->blue3, level->red2,
                                         level->green2, level->blue2);
        underWaterLightsBuildRamp(gLightRamp + LIGHT_RAMP_SIZE, level->red2, level->green2, level->blue2,
                                         level->red1, level->green1, level->blue1);
        underWaterLightsBuildRamp(gLightRamp + LIGHT_RAMP_SIZE * 2, level->red1, level->green1, level->blue1,
                                         level->red2, level->green2, level->blue2);
        underWaterLightsBuildRamp(gLightRamp + LIGHT_RAMP_SIZE * 3, level->red2, level->green2, level->blue2,
                                         level->red3, level->green3, level->blue3);
        gLightPhase = 0;
        gLightMode = level->lightMode;
    }
}

void _AutoExit00027(void) {
    if (gLightRamp != NULL) {
        mmFree(gLightRamp);
        gLightRamp = NULL;
    }
}

void underWaterLightsUpdate(u8 *visible, LightTrack *track, s32 updateRate) {
    LightSegment *segment;
    s32 numSegments;
    s32 count;
    s32 index;
    s32 phase;
    SegmentLighting *lighting;
    s16 *mask;
    u8 *colour;
    u8 *ramps;
    u8 *ramp;
    Vertex *vertex;
    s32 red;
    s32 green;
    s32 blue;
    s32 red2;
    s32 green2;
    s32 blue2;

    ramps = gLightRamp;
    if (ramps != NULL) {
        gLightPhase = (gLightPhase + updateRate) & 0xFF;
        phase = gLightPhase;
        segment = track->segments;
        numSegments = track->numberOfSegments;
        while (numSegments--) {
            if (*visible++ & 0xFF) {
                lighting = segment->lighting;
                if (lighting != NULL) {
                    mask = lighting->masks;
                    count = (segment->numberOfVertices + 15) >> 4;
                    while (count--) {
                        *mask++ = 0;
                    }
                    colour = lighting->colours;
                    vertex = segment->vertices;
                    count = segment->numberOfVertices;
                    if (gLightMode == 1) {
                        while (count--) {
                            index = (vertex->z + vertex->x + vertex->y + phase) & 0xFF;
                            ramp = ramps + index + index + index;
                            vertex->r = (colour[0] * ramp[0]) >> 8;
                            vertex->g = (colour[1] * ramp[1]) >> 8;
                            vertex->b = (colour[2] * ramp[2]) >> 8;
                            colour += 3;
                            vertex++;
                        }
                    } else {
                        while (count--) {
                            index = (vertex->z + vertex->x + vertex->y + phase) & 0xFF;
                            ramp = ramps + index + index + index;
                            red = colour[0];
                            green = colour[1];
                            blue = colour[2];
                            red2 = ramp[0];
                            green2 = ramp[1];
                            blue2 = ramp[2];
                            colour += 3;
                            vertex->r = red2 < red ? red : red2;
                            vertex->g = green2 < green ? green : green2;
                            vertex->b = blue2 < blue ? blue : blue2;
                            vertex++;
                        }
                    }
                }
                segment->unk32 = 0;
            }
            segment++;
        }
    }
}
