// RunLink resolves these imports on load. Keep the original header prototypes.
#define numanimlockons rl_numanimlockons
#define animlockon rl_animlockon
#define animpath rl_animpath
#define frontDrawRectangles rl_frontDrawRectangles
#define camProjectPoint rl_camProjectPoint
#define fadeR rl_fadeR
#define fadeG rl_fadeG
#define fadeB rl_fadeB
#define fadeA rl_fadeA
#define fadeFromA rl_fadeFromA
#define fadeToA rl_fadeToA
#define fadeTime rl_fadeTime
#define fadeCount rl_fadeCount
#define viGetCurrentSize rl_viGetCurrentSize
#define texDPInit rl_texDPInit
#define trackFadeCount rl_trackFadeCount
#define trackFadeEnd rl_trackFadeEnd
#define trackFadeStart rl_trackFadeStart
#define trackFadeTime rl_trackFadeTime
#define trackFade rl_trackFade
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define mantisLightingGetTrackFade rl_mantisLightingGetTrackFade
#define dayGetTrackFade rl_dayGetTrackFade
#define girlMagicTrackFade rl_girlMagicTrackFade
#define numexceptions rl_numexceptions
#define trackFadeExceptions rl_trackFadeExceptions

#include "common.h"
#include "camera.h"
#include "gameVi.h"
#include "menu.h"
#include "overlays/animseq.h"
#include "runLink.h"
#include "textures.h"

#define LOCKON_START_SIZE 30
#define LOCKON_FLASH_PRIORITY 6

// Overlays that can tint the track.
#define DAY_MODULE 23
#define GIRLMAGIC_MODULE 29
#define MANTISLIGHTING_MODULE 39

// The parts of Object used while it is locked on.
typedef struct LockOnObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x68 - 0x18];
    /* 0x68 */ u8 *flashColour;
    /* 0x6C */ u8 pad6C[0x93 - 0x6C];
    /* 0x93 */ u8 flashPriority;
} LockOnObject;

typedef struct LockOnPath {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ LockOnObject *obj;
} LockOnPath;

// Precalculated vertex colours for a segment.
typedef struct TrackSegmentColours {
    /* 0x00 */ u8 *colours;    // RGB for each vertex
    /* 0x04 */ u16 *dirtyBits; // One bit for each vertex
} TrackSegmentColours;

/* Size: 0x48 bytes */
typedef struct TrackSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ u8 pad4[0x24 - 0x4];
    /* 0x24 */ s16 numVertices;
    /* 0x26 */ u8 pad26[0x32 - 0x26];
    /* 0x32 */ s8 unk32;
    /* 0x33 */ u8 pad33;
    /* 0x34 */ TrackSegmentColours *unk34;
    /* 0x38 */ u8 pad38[0x48 - 0x38];
} TrackSegment;

typedef struct Track {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ TrackSegment *segments;
    /* 0x08 */ u8 pad8[0x1A - 0x8];
    /* 0x1A */ s16 numSegments;
} Track;

extern s32 numanimlockons;
extern AnimLockOn animlockon[ANIM_LOCKON_COUNT];
extern LockOnPath **animpath;
extern s16 fadeR;
extern s16 fadeG;
extern s16 fadeB;
extern s16 fadeA;
extern s16 fadeFromA;
extern s16 fadeToA;
extern s16 fadeCount;
extern s16 fadeTime;
extern s16 trackFadeCount;
extern s16 trackFadeTime;
extern s16 trackFadeStart;
extern s16 trackFadeEnd;
extern s16 trackFade;
extern s32 numexceptions;

void mantisLightingGetTrackFade(s32 *red, s32 *green, s32 *blue);
void dayGetTrackFade(s32 *red, s32 *green, s32 *blue);
void girlMagicTrackFade(s32 *red, s32 *green, s32 *blue);
void trackFadeExceptions(void);

Gfx gNoisyFadeDisplayList[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(NOISE, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, NOISE, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE),
    gsDPSetOtherMode(DKR_OMH_1CYC_BILERP, DKR_OML_COMMON | G_RM_CLD_SURF | G_RM_CLD_SURF2),
    gsSPEndDisplayList(),
};

void animseqLockOnInit(s32 pathId, s32 red, s32 green, s32 blue, UNUSED s32 enabled) {
    s32 i;
    AnimLockOn *lockOn;

    if (numanimlockons < ANIM_LOCKON_COUNT) {
        lockOn = animlockon;
        i = ANIM_LOCKON_COUNT;
        while (i--) {
            if (lockOn->timer == -1) {
                lockOn->timer = 0;
                lockOn->sizes[0] = LOCKON_START_SIZE;
                lockOn->sizes[1] = LOCKON_START_SIZE;
                lockOn->sizes[2] = LOCKON_START_SIZE;
                lockOn->red = red;
                lockOn->green = green;
                lockOn->blue = blue;
                lockOn->pathId = pathId;
                numanimlockons++;
                return;
            }
            lockOn++;
        }
    }
}

void animseqLockOnDelete(s32 pathId) {
    s32 i;
    AnimLockOn *lockOn;

    if (numanimlockons > 0) {
        lockOn = animlockon;
        i = ANIM_LOCKON_COUNT;
        while (i--) {
            if (lockOn->timer != -1 && pathId == lockOn->pathId) {
                lockOn->timer = -1;
                numanimlockons--;
            }
            lockOn++;
        }
    }
}

void animseqLockOnUpdate(s32 updateRate) {
    s32 i;
    s32 size;
    LockOnPath *path;
    LockOnObject *obj;
    AnimLockOn *lockOn;

    lockOn = animlockon;
    i = ANIM_LOCKON_COUNT;
    while (i--) {
        if (lockOn->timer != -1) {
            if (lockOn->timer < 8) {
                lockOn->timer++;
            }
            size = lockOn->sizes[0];
            lockOn->sizes[2] = lockOn->sizes[1];
            lockOn->sizes[1] = size;
            lockOn->sizes[0] = size - updateRate;
            if (lockOn->sizes[0] < 0) {
                lockOn->sizes[0] = 0;
            }
            path = animpath[lockOn->pathId];
            if (path != NULL) {
                obj = path->obj;
                if (obj != NULL) {
                    if (lockOn->timer & 1) {
                        obj->flashPriority = LOCKON_FLASH_PRIORITY;
                        obj->flashColour = &lockOn->red;
                    } else {
                        obj->flashPriority = 0;
                        obj->flashColour = NULL;
                    }
                }
            }
        }
        lockOn++;
    }
}

void animseqLockOnDrawOutline(Gfx **gfx, s32 x, s32 y, s32 width, s32 height, s32 red, s32 green, s32 blue,
                                      s32 alpha) {
    u32 colour;
    s32 x2;
    s32 y2;
    FrontRectangle *rect;
    FrontRectangle rects[8];

    colour = (red << 24) | (green << 16) | (blue << 8) | (alpha & 0xFF);
    x2 = x + width;
    y2 = y + height;
    rect = rects;
    rect->x1 = x - 2;
    rect->y1 = y - 2;
    rect->x2 = x2 + 2;
    rect->y2 = y + 3;
    rect->colour = 0;
    rect++;
    rect->x1 = x;
    rect->y1 = y;
    rect->x2 = x2 + 1;
    rect->y2 = y + 1;
    rect->colour = colour;
    rect++;
    rect->x1 = x - 2;
    rect->y1 = y - 2;
    rect->x2 = x + 3;
    rect->y2 = y2 + 2;
    rect->colour = 0;
    rect++;
    rect->x1 = x;
    rect->y1 = y + 1;
    rect->x2 = x + 1;
    rect->y2 = y2;
    rect->colour = colour;
    rect++;
    rect->x1 = x2 - 2;
    rect->y1 = y - 2;
    rect->x2 = x2 + 3;
    rect->y2 = y2 + 2;
    rect->colour = 0;
    rect++;
    rect->x1 = x2;
    rect->y1 = y + 1;
    rect->x2 = x2 + 1;
    rect->y2 = y2;
    rect->colour = colour;
    rect++;
    rect->x1 = x - 2;
    rect->y1 = y2 - 2;
    rect->x2 = x2 + 2;
    rect->y2 = y2 + 3;
    rect->colour = 0;
    rect++;
    rect->x1 = x;
    rect->y1 = y2;
    rect->x2 = x2 + 1;
    rect->y2 = y2 + 1;
    rect->colour = colour;
    frontDrawRectangles(gfx, 8, rects, FALSE);
}

void animseqLockOnDraw(Gfx **gfx) {
    s32 i;
    s32 j;
    s32 size;
    s32 lastSize;
    s32 alpha;
    f32 x;
    f32 y;
    s8 *sizes;
    LockOnPath *path;
    LockOnObject *obj;
    AnimLockOn *lockOn;

    lockOn = animlockon;
    i = ANIM_LOCKON_COUNT;
    while (i--) {
        if (lockOn->timer != -1) {
            path = animpath[lockOn->pathId];
            if (path != NULL) {
                obj = path->obj;
                if (obj != NULL) {
                    if (camProjectPoint(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, &x, &y,
                                        TRUE)) {
                        sizes = lockOn->sizes;
                        alpha = 160;
                        lastSize = -1;
                        j = ANIM_LOCKON_TRAIL_COUNT;
                        while (j--) {
                            size = *sizes * 8 + 16;
                            if (size != lastSize) {
                                animseqLockOnDrawOutline(gfx, (s32) x - size, (s32) y - size, size * 2,
                                                                 size * 2, lockOn->red, lockOn->green, lockOn->blue,
                                                                 alpha);
                                lastSize = size;
                            }
                            alpha -= 52;
                            sizes++;
                        }
                    }
                }
            }
        }
        lockOn++;
    }
}

void animseqStartNoisyFade(s32 red, s32 green, s32 blue, s32 alpha, s32 time) {
    fadeR = red;
    fadeG = green;
    fadeB = blue;
    fadeFromA = fadeA;
    fadeToA = alpha;
    fadeTime = time;
    fadeCount = time;
}

void animseqUpdateNoisyFade(s32 updateRate) {
    if (fadeCount != 0) {
        fadeA = fadeToA;
        fadeCount -= updateRate;
        if (fadeCount > 0) {
            fadeA += (fadeFromA - fadeToA) * fadeCount / fadeTime;
        } else {
            fadeCount = 0;
        }
    }
}

void animseqDrawNoisyFade(Gfx **gfx) {
    s32 scale;
    s32 red;
    s32 green;
    s32 blue;
    s32 width;
    s32 height;

    if (fadeA != 0) {
        viGetCurrentSize(&width, &height);
        scale = 255 - fadeA;
        red = (fadeR * scale) >> 8;
        green = (fadeG * scale) >> 8;
        blue = (fadeB * scale) >> 8;
        gSPDisplayList((*gfx)++, gNoisyFadeDisplayList);
        gDPSetPrimColor((*gfx)++, 0, 0, red, green, blue, fadeA);
        gDPFillRectangle((*gfx)++, 0, 0, width, height);
        texDPInit(gfx);
        gDPSetPrimColorRGBA((*gfx)++, -1);
    }
}

void animseqUpdateTrackFade(u8 *visible, Track *track, s32 updateRate) {
    s32 i;
    s32 j;
    s32 red;
    s32 green;
    s32 blue;
    TrackSegment *segment;
    TrackSegmentColours *segmentColours;
    Vertex *vertex;
    u8 *colours;
    u16 *dirtyBits;

    red = trackFadeEnd;
    if (trackFadeCount != 0) {
        if (updateRate < trackFadeCount) {
            trackFadeCount -= updateRate;
            red += (trackFadeStart - trackFadeEnd) * trackFadeCount / trackFadeTime;
        } else {
            trackFadeCount = 0;
        }
        trackFade = red;
    }
    if (runlinkIsModuleLoaded(MANTISLIGHTING_MODULE)) {
        mantisLightingGetTrackFade(&red, &green, &blue);
    } else if (runlinkIsModuleLoaded(DAY_MODULE)) {
        dayGetTrackFade(&red, &green, &blue);
    } else {
        green = red;
        blue = red;
    }
    if (runlinkIsModuleLoaded(GIRLMAGIC_MODULE)) {
        girlMagicTrackFade(&red, &green, &blue);
    }
    segment = track->segments;
    i = track->numSegments;
    while (i--) {
        if (*visible) {
            segmentColours = segment->unk34;
            if (segmentColours != NULL) {
                dirtyBits = segmentColours->dirtyBits;
                j = (segment->numVertices + 15) >> 4;
                while (j--) {
                    *dirtyBits++ = 0;
                }
                colours = segmentColours->colours;
                vertex = segment->vertices;
                j = segment->numVertices;
                while (j--) {
                    vertex->r = (colours[0] * red) >> 8;
                    vertex->g = (colours[1] * green) >> 8;
                    vertex->b = (colours[2] * blue) >> 8;
                    vertex++;
                    colours += 3;
                }
                segment->unk32 = 0;
            }
        }
        segment++;
        visible++;
    }
    if (numexceptions > 0) {
        trackFadeExceptions();
    }
}
