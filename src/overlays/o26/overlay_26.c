// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define piRomLoad rl_piRomLoad
#define objGetTable rl_objGetTable
#define initColourCycle rl_initColourCycle
#define updateColourCycle rl_updateColourCycle
#define texLoadSprite rl_texLoadSprite
#define texLoadTexture rl_texLoadTexture
#define modLoadModel rl_modLoadModel
#define partFreeLib rl_partFreeLib
#define pointpolys rl_pointpolys
#define pointvtxinit rl_pointvtxinit
#define partlists rl_partlists
#define noparttypes rl_noparttypes
#define PartTab rl_PartTab
#define PartTypes rl_PartTypes
#define notrigtypes rl_notrigtypes
#define PartTrigTab rl_PartTrigTab
#define PartTrigs rl_PartTrigs
#define maxlines rl_maxlines
#define maxpointstreams rl_maxpointstreams
#define partvertices rl_partvertices
#define trivlut rl_trivlut
#define tripartpolys rl_tripartpolys
#define rectvlut rl_rectvlut
#define rectpartpolys rl_rectpartpolys
#define pointstreams rl_pointstreams
#define lines rl_lines
#define partgraphics rl_partgraphics
#define partlistsize rl_partlistsize
#define trigdatbuffers rl_trigdatbuffers
#define maxchildtriggerparticles rl_maxchildtriggerparticles

#include "common.h"
#include "math/math.h"
#include "memory.h"
#include "models.h"
#include "objects.h"
#include "pi.h"
#include "textures.h"

#define PARTICLE_ASSET_TYPES 0x35
#define PARTICLE_ASSET_TYPE_DATA 0x36
#define PARTICLE_ASSET_TRIGGERS 0x37
#define PARTICLE_ASSET_TRIGGER_DATA 0x38
#define PARTICLE_ASSET_TABLE 0x3C

#define PARTICLE_ASSET_MASK 0xC000
#define PARTICLE_ASSET_ID 0x3FFF
#define PARTICLE_ASSET_MODEL 0
#define PARTICLE_ASSET_SPRITE 0x8000
#define PARTICLE_ASSET_TEXTURE 0xC000

#define PARTICLE_FLAG_CYCLE_COLOURS 0x400
#define PARTICLE_FREE 0x80
#define PARTICLE_VTX_BATCH 24
#define PARTICLE_MAX_BATCH_TRIS 16
#define PARTICLE_MAX_COLOURS 255
#define PARTICLE_LINE_SEGMENTS 9
#define PARTICLE_STREAM_POINTS 15
#define PARTICLE_LINE_VERTICES 18
#define PARTICLE_STREAM_VERTICES 120

// Point streams have between two and eight points around their cross section.
#define POINT_SHAPE_MIN 2
#define POINT_SHAPE_MAX 8
#define POINT_SHAPE_COUNT (POINT_SHAPE_MAX - POINT_SHAPE_MIN + 1)
#define POINT_SHAPE_TRIANGLES 68
#define POINT_SHAPE_VERTICES 35
#define POINT_TEXTURE_SIZE (16 << 5)

// These layouts are shared with particles.c.

/* Size: 0x78 bytes */
typedef struct Particle {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x14];
    /* 0x2C */ s16 kind;
    /* 0x2E */ u8 pad2E[0x1E];
    /* 0x4C */ void *gfx;
    /* 0x50 */ u8 pad50[0x28];
} Particle;

/* Size: 0x38 bytes, followed by the particles and the mask of free particles. */
typedef struct ParticleList {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ s32 numVertices;
    /* 0x08 */ s32 numTriangles;
    /* 0x0C */ Vec2s *shape;
    /* 0x10 */ u8 pad10[0x4];
    /* 0x14 */ Particle *particles;
    /* 0x18 */ s32 count;
    /* 0x1C */ s32 active;
    /* 0x20 */ s32 *freeMask;
    /* 0x24 */ s32 lastMaskWord;
    /* 0x28 */ s32 full;
    /* 0x2C */ Triangle *triangles64;
    /* 0x30 */ Triangle *triangles32;
    /* 0x34 */ Triangle *triangles16;
} ParticleList;

/* PartTrigTab entry */
typedef struct ParticleTriggerType {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u8 pad4[0x98];
    /* 0x9C */ s32 *unk9C; // An objGetTable index in the asset, or -1
} ParticleTriggerType;

/* PartTab entry */
typedef struct ParticleType {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u8 pad4[0x1B];
    /* 0x1F */ u8 numColours;
    /* 0x20 */ u32 *colours;
    /* 0x24 */ u16 colourCycleId;
    /* 0x26 */ u8 childParticleType;
    /* 0x27 */ u8 childTriggerType;
} ParticleType;

/* Size: 0x28 bytes */
typedef struct ParticleChildTrigger {
    /* 0x00 */ u8 trigger[0x24];
    /* 0x24 */ u8 inUse;
    /* 0x25 */ u8 pad25[0x3];
} ParticleChildTrigger;

/* Size: 0x1C bytes */
typedef struct ParticleLineSegment {
    /* 0x00 */ Vec3s start;
    /* 0x06 */ Vec3s end;
    /* 0x0C */ u8 padC[0x10];
} ParticleLineSegment;

/* Size: 0x148 bytes */
typedef struct ParticleLine {
    /* 0x000 */ s32 numSegments;
    /* 0x004 */ ParticleLineSegment *segments[PARTICLE_LINE_SEGMENTS];
    /* 0x028 */ ParticleLineSegment segmentData[PARTICLE_LINE_SEGMENTS];
    /* 0x124 */ u8 state;
    /* 0x125 */ u8 pad125[0x23];
} ParticleLine;

/* Size: 0xC0 bytes */
typedef struct ParticlePointStream {
    /* 0x00 */ Particle *particles[PARTICLE_STREAM_POINTS];
    /* 0x3C */ s32 numParticles;
    /* 0x40 */ u8 pad40[0x64];
    /* 0xA4 */ u8 state;
    /* 0xA5 */ u8 padA5[0x1B];
} ParticlePointStream;

/* The start of the ColourCycleTable in textures.c. */
typedef struct ParticleColourCycleTable {
    /* 0x00 */ s32 numberFrames;
    /* 0x04 */ s32 totalTime;
} ParticleColourCycleTable;

extern Triangle *pointpolys[POINT_SHAPE_COUNT][2];
extern f32 *pointvtxinit[POINT_SHAPE_COUNT]; // x and y pairs
extern ParticleList *partlists[5];
extern s32 noparttypes;
extern ParticleType **PartTab;
extern ParticleType *PartTypes;
extern s32 notrigtypes;
extern ParticleTriggerType **PartTrigTab;
extern ParticleTriggerType *PartTrigs;
extern s32 maxlines;
extern s32 maxpointstreams;
extern Vertex *partvertices[2];
extern Vec2s trivlut[];
extern Triangle tripartpolys[];
extern Vec2s rectvlut[];
extern Triangle rectpartpolys[];
extern ParticlePointStream *pointstreams;
extern ParticleLine *lines;
extern void **partgraphics;
extern s32 partlistsize;
extern ParticleChildTrigger *trigdatbuffers;
extern s32 maxchildtriggerparticles;

void partFreeLib(void);

// This exported function is called through the import table.
extern void rl_partBuildCCTables(void);

ParticleList *partCreateList(Vec2s *shape, Triangle *triangles, s32 numVertices, s32 numTriangles,
                                               s32 count);
ParticleLine *partCreateLines(s32 count);
ParticlePointStream *partCreatePointStreams(s32 count);

const char D_overlay_26_00000FF0_1F45398[] = "Particle warning: colour cycle table exceeds 255 entries\n";

void partBuildPointShapes(void) {
    s32 i;
    s32 j;
    s32 numQuads;
    Triangle *front;
    Triangle *back;
    f32 *vtx;
    s16 angle;
    s16 step;
    f32 cosine;
    f32 sine;

    pointpolys[0][0] =
        (Triangle *) mmAlloc(2 * POINT_SHAPE_TRIANGLES * sizeof(Triangle), COLOUR_TAG_SEMITRANS_GREY);
    front = pointpolys[0][0];
    back = pointpolys[0][0] + POINT_SHAPE_TRIANGLES;
    for (i = POINT_SHAPE_MIN; i <= POINT_SHAPE_MAX; i++) {
        pointpolys[i - POINT_SHAPE_MIN][0] = front;
        pointpolys[i - POINT_SHAPE_MIN][1] = back;
        numQuads = i - 1;
        for (j = 0; j < numQuads; j++) {
            front[0].flags = BACKFACE_DRAW;
            front[0].vi0 = j;
            front[0].vi1 = j + 1;
            front[0].vi2 = j + i + 1;
            front[0].uv0.u = 0;
            front[0].uv0.v = 0;
            front[0].uv1.u = POINT_TEXTURE_SIZE;
            front[0].uv1.v = 0;
            front[0].uv2.u = POINT_TEXTURE_SIZE;
            front[0].uv2.v = POINT_TEXTURE_SIZE;
            front[1].flags = BACKFACE_DRAW;
            front[1].vi0 = j;
            front[1].vi1 = j + i + 1;
            front[1].vi2 = j + i;
            front[1].uv0.u = 0;
            front[1].uv0.v = 0;
            front[1].uv1.u = POINT_TEXTURE_SIZE;
            front[1].uv1.v = POINT_TEXTURE_SIZE;
            front[1].uv2.u = 0;
            front[1].uv2.v = POINT_TEXTURE_SIZE;
            front += 2;
            back[0].flags = BACKFACE_DRAW;
            back[0].vi0 = j + i;
            back[0].vi1 = j + i + 1;
            back[0].vi2 = j + 1;
            back[0].uv0.u = 0;
            back[0].uv0.v = 0;
            back[0].uv1.u = POINT_TEXTURE_SIZE;
            back[0].uv1.v = 0;
            back[0].uv2.u = POINT_TEXTURE_SIZE;
            back[0].uv2.v = POINT_TEXTURE_SIZE;
            back[1].flags = BACKFACE_DRAW;
            back[1].vi0 = j + i;
            back[1].vi1 = j + 1;
            back[1].vi2 = j;
            back[1].uv0.u = 0;
            back[1].uv0.v = 0;
            back[1].uv1.u = POINT_TEXTURE_SIZE;
            back[1].uv1.v = POINT_TEXTURE_SIZE;
            back[1].uv2.u = 0;
            back[1].uv2.v = POINT_TEXTURE_SIZE;
            back += 2;
        }
        if (i >= 3) {
            front[0].flags = BACKFACE_DRAW;
            front[0].vi0 = j;
            front[0].vi1 = 0;
            front[0].vi2 = i;
            front[0].uv0.u = 0;
            front[0].uv0.v = 0;
            front[0].uv1.u = POINT_TEXTURE_SIZE;
            front[0].uv1.v = 0;
            front[0].uv2.u = POINT_TEXTURE_SIZE;
            front[0].uv2.v = POINT_TEXTURE_SIZE;
            front[1].flags = BACKFACE_DRAW;
            front[1].vi0 = j;
            front[1].vi1 = i;
            front[1].vi2 = j + i;
            front[1].uv0.u = 0;
            front[1].uv0.v = 0;
            front[1].uv1.u = POINT_TEXTURE_SIZE;
            front[1].uv1.v = POINT_TEXTURE_SIZE;
            front[1].uv2.u = 0;
            front[1].uv2.v = POINT_TEXTURE_SIZE;
            front += 2;
            back[0].flags = BACKFACE_DRAW;
            back[0].vi0 = j + i;
            back[0].vi1 = i;
            back[0].vi2 = 0;
            back[0].uv0.u = 0;
            back[0].uv0.v = 0;
            back[0].uv1.u = POINT_TEXTURE_SIZE;
            back[0].uv1.v = 0;
            back[0].uv2.u = POINT_TEXTURE_SIZE;
            back[0].uv2.v = POINT_TEXTURE_SIZE;
            back[1].flags = BACKFACE_DRAW;
            back[1].vi0 = j + i;
            back[1].vi1 = 0;
            back[1].vi2 = j;
            back[1].uv0.u = 0;
            back[1].uv0.v = 0;
            back[1].uv1.u = POINT_TEXTURE_SIZE;
            back[1].uv1.v = POINT_TEXTURE_SIZE;
            back[1].uv2.u = 0;
            back[1].uv2.v = POINT_TEXTURE_SIZE;
            back += 2;
        }
    }

    vtx = (f32 *) mmAlloc(POINT_SHAPE_VERTICES * 2 * sizeof(f32), COLOUR_TAG_SEMITRANS_GREY);
    for (i = POINT_SHAPE_MIN; i <= POINT_SHAPE_MAX; i++) {
        angle = 0;
        pointvtxinit[i - POINT_SHAPE_MIN] = vtx;
        step = 0xFFFF / i;
        for (j = 0; j < i; j++) {
            cosine = Cosf(angle);
            sine = Sinf(angle);
            *vtx++ = (cosine * 2.0f) + (sine * 2.0f);
            *vtx++ = (cosine * 2.0f) - (sine * 2.0f);
            angle += step;
        }
    }
}

void partInitLib(void) {
    s32 i;

    for (i = 0; i < 5; i++) {
        partlists[i] = NULL;
    }

    PartTab = (ParticleType **) piRomLoad(PARTICLE_ASSET_TYPES);
    while ((s32) PartTab[noparttypes + 1] != -1) {
        noparttypes++;
    }
    PartTypes = (ParticleType *) piRomLoad(PARTICLE_ASSET_TYPE_DATA);
    for (i = 0; i < noparttypes; i++) {
        PartTab[i] = (ParticleType *) ((s32) PartTab[i] + (s32) PartTypes);
    }
    rl_partBuildCCTables();

    PartTrigTab = (ParticleTriggerType **) piRomLoad(PARTICLE_ASSET_TRIGGERS);
    while ((s32) PartTrigTab[notrigtypes + 1] != -1) {
        notrigtypes++;
    }
    PartTrigs = (ParticleTriggerType *) piRomLoad(PARTICLE_ASSET_TRIGGER_DATA);
    for (i = 0; i < notrigtypes; i++) {
        PartTrigTab[i] = (ParticleTriggerType *) ((s32) PartTrigTab[i] + (s32) PartTrigs);
        if (PartTrigTab[i]->unk9C != (s32 *) -1) {
            PartTrigTab[i]->unk9C = objGetTable((s32) PartTrigTab[i]->unk9C);
        } else {
            PartTrigTab[i]->unk9C = NULL;
        }
    }
}

void partBuildCCTables(void) {
    s32 i;
    s32 j;
    s32 numColours;
    u32 *colours;
    unkResetColourCycle cycle;
    ParticleType *type;

    for (i = 0; i < noparttypes; i++) {
        type = PartTab[i];
        if (type->flags & PARTICLE_FLAG_CYCLE_COLOURS) {
            for (j = 0; j < i; j++) {
                if (type->colourCycleId == PartTab[j]->colourCycleId) {
                    type->colours = PartTab[j]->colours;
                    type->numColours = ((ParticleColourCycleTable *) cycle.unkC)->totalTime;
                    if (type->numColours == 0) {
                        type->numColours = 1;
                    }
                    j = i;
                }
            }
            if (type->colours == NULL) {
                initColourCycle(&cycle, type->colourCycleId);
                numColours = ((ParticleColourCycleTable *) cycle.unkC)->totalTime;
                if (numColours == 0) {
                    numColours = 1;
                }
                if (numColours > PARTICLE_MAX_COLOURS) {
                    numColours = PARTICLE_MAX_COLOURS;
                }
                type->colours = (u32 *) mmAlloc(numColours * sizeof(u32), COLOUR_TAG_SEMITRANS_GREY);
                type->numColours = numColours;
                for (j = 0, colours = type->colours; j < numColours; j++) {
                    *colours++ = (cycle.unk8 << 24) | (cycle.unk9 << 16) | (cycle.unkA << 8) | cycle.unkB;
                    updateColourCycle(&cycle, 1);
                }
            }
        }
    }
}

void partSetupLib(s32 numTriangles, s32 numRectangles, s32 numSprites, s32 numLines, s32 numPointStreams,
                  s32 numModels, s32 numChildTriggers) {
    s32 i;
    s32 numVertices;
    s32 assetId;
    s16 *assets;

    partFreeLib();
    if (numTriangles < 0) {
        numTriangles = 16;
    }
    if (numRectangles < 0) {
        numRectangles = 16;
    }
    if (numSprites < 0) {
        numSprites = 208;
    }
    if (numModels < 0) {
        numModels = 15;
    }
    if (numLines < 0) {
        numLines = 160;
    }
    if (numPointStreams < 0) {
        numPointStreams = 64;
    }
    if (numChildTriggers < 0) {
        numChildTriggers = 32;
    }
    maxlines = numLines;
    maxpointstreams = numPointStreams;

    // One set of vertices for each frame buffer.
    numVertices = (numTriangles * 3) + (numRectangles * 4) + numSprites + (numLines * PARTICLE_LINE_VERTICES) +
                  (numPointStreams * PARTICLE_STREAM_VERTICES);
    partvertices[0] = (Vertex *) mmAlloc(numVertices * 2 * sizeof(Vertex), COLOUR_TAG_SEMITRANS_GREY);
    partvertices[1] = partvertices[0] + numVertices;

    partlists[0] = partCreateList(trivlut, tripartpolys, 3, 1, numTriangles);
    partlists[1] = partCreateList(rectvlut, rectpartpolys, 4, 2, numRectangles);
    partlists[2] = partCreateList(NULL, NULL, 0, 0, numSprites);
    partlists[3] = partCreateList(NULL, NULL, 0, 0, numModels);
    pointstreams = partCreatePointStreams(numPointStreams);
    lines = partCreateLines(maxlines);
    partBuildPointShapes();

    if (partgraphics == NULL) {
        assets = (s16 *) piRomLoad(PARTICLE_ASSET_TABLE);
        partlistsize = 0;
        while (assets[partlistsize] != -1) {
            partlistsize++;
        }
        partgraphics = (void **) mmAlloc(partlistsize * sizeof(void *), COLOUR_TAG_SEMITRANS_GREY);
        for (i = 0; i < partlistsize; i++) {
            assetId = assets[i];
            switch (assetId & PARTICLE_ASSET_MASK) {
                case PARTICLE_ASSET_SPRITE:
                    partgraphics[i] = texLoadSprite(assetId & PARTICLE_ASSET_ID, 1);
                    break;
                case PARTICLE_ASSET_TEXTURE:
                    partgraphics[i] = texLoadTexture(assetId & PARTICLE_ASSET_ID);
                    break;
                case PARTICLE_ASSET_MODEL:
                    partgraphics[i] = modLoadModel(assetId, 0);
                    break;
            }
        }
        mmFree(assets);
    }

    trigdatbuffers = (ParticleChildTrigger *) mmAlloc(numChildTriggers * sizeof(ParticleChildTrigger),
                                                      COLOUR_TAG_SEMITRANS_GREY);
    for (i = 0; i < numChildTriggers; i++) {
        trigdatbuffers[i].inUse = FALSE;
    }
    maxchildtriggerparticles = numChildTriggers;
}

ParticleList *partCreateList(Vec2s *shape, Triangle *triangles, s32 numVertices, s32 numTriangles,
                                               s32 count) {
    s32 i;
    s32 numMaskWords;
    s32 j;
    s32 size;
    s32 bit;
    s32 remainder;
    s32 batchTriangles;
    ParticleList *list;

    numMaskWords = count >> 5;
    remainder = count & 31;
    if (remainder) {
        numMaskWords++;
    }
    size = (count * sizeof(Particle)) + sizeof(ParticleList);
    size = size - (size & 3) + 4;
    list = (ParticleList *) mmAlloc(size + (numMaskWords * sizeof(s32)), COLOUR_TAG_SEMITRANS_GREY);
    list->count = count;
    list->freeMask = (s32 *) ((u8 *) list + size);
    list->particles = (Particle *) (list + 1);
    list->lastMaskWord = numMaskWords - 1;
    list->full = FALSE;
    list->active = 0;
    list->numVertices = numVertices;
    list->numTriangles = numTriangles;
    list->shape = shape;
    if (triangles != NULL) {
        batchTriangles = (PARTICLE_VTX_BATCH / numVertices) * numTriangles;
        if (batchTriangles > PARTICLE_MAX_BATCH_TRIS) {
            batchTriangles = PARTICLE_MAX_BATCH_TRIS;
        }
        list->triangles64 = triangles;
        list->triangles32 = triangles + batchTriangles;
        list->triangles16 = triangles + (batchTriangles * 2);
    } else {
        list->triangles64 = NULL;
        list->triangles32 = NULL;
        list->triangles16 = NULL;
    }
    for (i = 0; i < count; i++) {
        list->particles[i].gfx = NULL;
        list->particles[i].kind = PARTICLE_FREE;
    }
    for (i = 0; i <= list->lastMaskWord; i++) {
        list->freeMask[i] = -1;
    }
    if (remainder) {
        bit = 1;
        list->freeMask[list->lastMaskWord] = 0;
        for (j = remainder; j > 0; j--) {
            list->freeMask[list->lastMaskWord] |= bit;
            bit <<= 1;
        }
    }
    return list;
}

ParticleLine *partCreateLines(s32 count) {
    s32 i;
    s32 j;
    ParticleLine *line;
    ParticleLine *first;

    first = (ParticleLine *) mmAlloc(count * sizeof(ParticleLine), COLOUR_TAG_SEMITRANS_GREY);
    line = first;
    for (i = 0; i < count; i++) {
        line->numSegments = 0;
        line->state = 0;
        for (j = 0; j < PARTICLE_LINE_SEGMENTS; j++) {
            line->segments[j] = &line->segmentData[j];
        }
        line++;
    }
    return first;
}

ParticlePointStream *partCreatePointStreams(s32 count) {
    s32 i;
    s32 j;
    ParticlePointStream *first;
    ParticlePointStream *stream;

    first = (ParticlePointStream *) mmAlloc(count * sizeof(ParticlePointStream), COLOUR_TAG_SEMITRANS_GREY);
    stream = first;
    for (i = 0; i < count; i++) {
        stream->numParticles = 0;
        stream->state = 0;
        for (j = 0; j < PARTICLE_STREAM_POINTS; j++) {
            stream->particles[j] = NULL;
        }
        stream++;
    }
    partlists[4] = partCreateList(NULL, NULL, 0, 0, count * PARTICLE_STREAM_POINTS);
    return first;
}
