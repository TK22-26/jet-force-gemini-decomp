// RunLink resolves these imports on load.
#define mmAlloc rl_mmAlloc
#define trackGetCubeBlockList rl_trackGetCubeBlockList
#define trackGetTrack rl_trackGetTrack
#define exceptionList rl_exceptionList
#define numexceptions rl_numexceptions

#include "common.h"
#include "memory.h"
#include "objects.h"

#define MAX_FADE_EXCEPTIONS 128
#define MAX_CUBE_BLOCKS 32

/* Size: 0x48 bytes */
typedef struct TrackSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ u8 pad4[0x24 - 0x4];
    /* 0x24 */ s16 numberOfVertices;
    /* 0x26 */ u8 pad26[0x48 - 0x26];
} TrackSegment;

typedef struct Track {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ TrackSegment *segments;
} Track;

/* A vertex colour copied as two halfwords. */
typedef struct VertexColour {
    /* 0x00 */ s16 rg;
    /* 0x02 */ s16 ba;
} VertexColour;

/* Size: 8 bytes. The colour a track vertex keeps while the rest of the track fades. */
typedef struct FadeException {
    /* 0x00 */ VertexColour *target;
    /* 0x04 */ VertexColour colour;
} FadeException;

typedef struct LevelObjectEntryMarkerbox {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 width; // Extents either side of the centre.
    /* 0x0C */ s16 height;
    /* 0x0E */ s16 depth;
} LevelObjectEntryMarkerbox;

extern FadeException *exceptionList;
extern s32 numexceptions;

s32 trackGetCubeBlockList(s32 *blocks, s16 minX, s16 minY, s16 minZ, s16 maxX, s16 maxY, s16 maxZ);
Track *trackGetTrack(void);

void markerboxAddFadeExceptions(s16 x, s16 y, s16 z, s16 width, s16 height, s16 depth);

void markerboxInit(Object *obj, LevelObjectEntryMarkerbox *entry, s32 arg2) {
    if (obj->unk4A == 0x1C8) {
        markerboxAddFadeExceptions(entry->common.x, entry->common.y, entry->common.z, entry->width,
                                          entry->height, entry->depth);
    }
}

void markerboxAddFadeExceptions(s16 x, s16 y, s16 z, s16 width, s16 height, s16 depth) {
    Track *track;
    Vertex *vertex;
    s32 i;
    s32 blocks[MAX_CUBE_BLOCKS];
    s32 minX;
    s32 minY;
    s32 minZ;
    s32 maxX;
    s32 maxY;
    s32 maxZ;
    s32 count;
    s32 numVertices;
    TrackSegment *segment;

    minX = x - width;
    minY = y - height;
    minZ = z - depth;
    maxX = x + width;
    maxY = y + height;
    maxZ = z + depth;
    count = trackGetCubeBlockList(blocks, minX, minY, minZ, maxX, maxY, maxZ);
    if (count != 0) {
        if (exceptionList == NULL) {
            exceptionList = (FadeException *) mmAlloc(MAX_FADE_EXCEPTIONS * sizeof(FadeException), COLOUR_TAG_BLUE);
            numexceptions = 0;
        }
        if (exceptionList != NULL) {
            track = trackGetTrack();
            if (track != NULL) {
                for (i = 0; i < count && numexceptions < MAX_FADE_EXCEPTIONS; i++) {
                    segment = &track->segments[blocks[i]];
                    vertex = segment->vertices;
                    numVertices = segment->numberOfVertices;
                    while (numVertices--) {
                        x = vertex->x;
                        y = vertex->y;
                        z = vertex->z;
                        if (x >= minX && x <= maxX && y >= minY && y <= maxY && z >= minZ && z <= maxZ) {
                            exceptionList[numexceptions].target = (VertexColour *) &vertex->r;
                            exceptionList[numexceptions].colour.rg = ((VertexColour *) &vertex->r)->rg;
                            exceptionList[numexceptions].colour.ba = ((VertexColour *) &vertex->r)->ba;
                            numexceptions++;
                            if (numexceptions >= MAX_FADE_EXCEPTIONS) {
                                break;
                            }
                        }
                        vertex++;
                    }
                }
            }
        }
    }
}

void trackFadeExceptions(void) {
    s32 count;
    FadeException *exception;

    if (exceptionList != NULL) {
        count = numexceptions;
        exception = exceptionList;
        while (count--) {
            exception->target->rg = exception->colour.rg;
            exception->target->ba = exception->colour.ba;
            exception++;
        }
    }
}
