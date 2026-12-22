// RunLink resolves these imports on load.
#define generalBuffer rl_generalBuffer
#define nohitsflag rl_nohitsflag
#define globflags rl_globflags
#define skyframe rl_skyframe
#define skyflags rl_skyflags
#define trackwaveanim rl_trackwaveanim
#define TrackMem rl_TrackMem
#define trackEdges rl_trackEdges
#define PLlist rl_PLlist
#define PLgrps rl_PLgrps
#define PLpolys rl_PLpolys
#define PLno rl_PLno
#define track rl_track
#define level rl_level
#define watereffecttexture rl_watereffecttexture
#define watereffectframe rl_watereffectframe
#define beamScrollFlag rl_beamScrollFlag
#define numtexturescrolls rl_numtexturescrolls
#define cpuTraceTrackBufStatus rl_cpuTraceTrackBufStatus
#define animseqLoadLevelData rl_animseqLoadLevelData
#define camSetMode rl_camSetMode
#define initSky rl_initSky
#define levelGetLevel rl_levelGetLevel
#define mainGetNumberOfCameras rl_mainGetNumberOfCameras
#define mainPreNMI rl_mainPreNMI
#define mathBreakPoint rl_mathBreakPoint
#define mmAlign16 rl_mmAlign16
#define mmAlign4 rl_mmAlign4
#define mmAlloc rl_mmAlloc
#define mmAllocAtAddr rl_mmAllocAtAddr
#define mmFree rl_mmFree
#define mmGetDelay rl_mmGetDelay
#define mmSetDelay rl_mmSetDelay
#define modelSetModelFlags rl_modelSetModelFlags
#define objLoadObjList rl_objLoadObjList
#define objSetupPlayers rl_objSetupPlayers
#define osCartDmaTest3_6105 rl_osCartDmaTest3_6105
#define piRomLoad rl_piRomLoad
#define piRomLoadSection rl_piRomLoadSection
#define realReflectSurfaces rl_realReflectSurfaces
#define rzipUncompress rl_rzipUncompress
#define setTexMemColour rl_setTexMemColour
#define shadowChangeBuffer rl_shadowChangeBuffer
#define shadowGenerate rl_shadowGenerate
#define shadowInitBuffers rl_shadowInitBuffers
#define texLoadTexture rl_texLoadTexture
#define trackLightAllocate rl_trackLightAllocate

#include "common.h"
#include "level.h"
#include "main.h"
#include "src/memory.h"
#include "models.h"
#include "pi.h"
#include "rzip.h"
#include "textures.h"

// macros.h maps this to a builtin outside of the matching compiler.
#undef sqrtf
#define sqrtf rl_sqrtf

#define TRACK_MEM_SIZE 0x9F000
#define TRACK_ASSET_TABLE 0x24
#define TRACK_ASSET_DATA 0x25
#define TRACK_NO_WATER_LEVEL (-10000)

// Triangle flags
#define TRIANGLE_LEDGE_A 0x01
#define TRIANGLE_LEDGE_B 0x02
#define TRIANGLE_NO_COLLISION 0x80

// Batch flags
#define BATCH_NO_EDGES 0x880
#define BATCH_WATER 0x2000

#define FACET_PLANE_INVERTED 0x8000

// LevelHeader in DKR
typedef struct {
    u8 pad0[0x68];
    u8 unk68;
    s8 unk69;
    u8 pad6A[0x6C - 0x6A];
    s8 unk6C;
    u8 pad6D[0x88 - 0x6D];
    s16 unk88;
    u8 pad8A[0xEA - 0x8A];
    s16 unkEA;
    s16 maxEdges;
    u8 padEE[0xF2 - 0xEE];
    s8 unkF2;
    u8 padF3[0x105 - 0xF3];
    u8 unk105;
    u8 unk106;
} TrackLevel;

/* Size: 0xC Bytes */
typedef struct {
    s16 x1;
    s16 y1;
    s16 z1;
    s16 x2;
    s16 y2;
    s16 z2;
} TrackBoundingBox;

/* Size: 0x8 Bytes */
// Indices into Track_Unk4.planes. The top bit of an edge plane means that its normal is inverted.
typedef struct {
    u16 basePlane;
    u16 edgePlanes[3];
} TrackFacet;

typedef struct {
    u8 *colours;    // RGB for each vertex
    u16 *dirtyBits; // One bit for each vertex
} TrackSegmentColours;

/* Size: 0x8 Bytes */
typedef struct {
    TextureHeader *unk0;
    u8 pad4[0x7 - 0x4];
    u8 surfaceType;
} Track_Unk0;

/* Size: 0x10 Bytes */
typedef struct {
    u8 unk0;
    u8 pad1[0x6 - 0x1];
    s16 verticesOffset;
    s16 facesOffset;
    u16 unkA;
    u32 unkC;
} Track_Unk4_UnkC;

// LevelModelSegment in DKR
/* Size: 0x48 Bytes */
typedef struct {
    Vertex *vertices;
    Triangle *triangles;
    u8 pad8[0xC - 0x8];
    Track_Unk4_UnkC *batches;
    s32 *triangleMasksXZ; // One for each triangle
    u8 *triangleMasksY;   // One for each triangle
    TrackFacet *facets;   // One for each triangle
    f32 *planes; // Four for each plane
    u8 *edgeBits; // One for each triangle, bits 0-2 are the edges to collide with
                  // and bits 3-5 the edges that are ledges
    s16 numVertices;
    s16 numTriangles;
    s16 unk28; // Number of batches
    u8 pad2A[0x30 - 0x2A];
    s16 unk30;
    s8 unk32;
    u8 pad33;
    TrackSegmentColours *unk34;
    u8 pad38[0x3C - 0x38];
    s16 unk3C;
    s16 unk3E;  // Number of water batches
    s16 *unk40; // Indices of the water batches
    s16 unk44;  // Height of the highest water batch
    u8 unk46;
    u8 unk47;
} Track_Unk4;

typedef struct {
    Track_Unk0 *unk0; // textures? in DKR
    Track_Unk4 *segments;
    TrackBoundingBox *boundingBoxes;
    void *unkC;
    u8 *segmentsBitfields;
    void *bspNodes;
    s16 unk18; // Number of textures
    s16 unk1A; // Number of segments
    u8 pad1C[0x2C - 0x1C];
    s32 unk2C; // Size of the uncompressed data
} Track;

// Edge of a triangle in the polygon list
/* Size: 0x30 Bytes */
typedef struct {
    /* 0x00 */ Vec3f start;
    /* 0x0C */ Vec3f end;
    /* 0x18 */ Vec3f dir;
    /* 0x24 */ f32 length;
    /* 0x28 */ Track_Unk4 *segment;
    /* 0x2C */ s16 batchIndex;
    /* 0x2E */ s16 unk2E;
} TrackEdge;

extern Object **generalBuffer;
extern s32 nohitsflag;
extern s32 globflags;
extern s32 skyframe;
extern u32 skyflags;
extern s32 trackwaveanim;
extern void *TrackMem;
extern TrackEdge *trackEdges;
extern s32 *PLlist;
extern s16 *PLgrps;
extern s16 *PLpolys;
extern s32 PLno;
extern Track *track;
extern TrackLevel *level;
extern TextureHeader *watereffecttexture;
extern s32 watereffectframe;
extern u8 beamScrollFlag;
extern s32 numtexturescrolls;
extern u8 cpuTraceTrackBufStatus;

void animseqLoadLevelData(s32 levelId);
s32 camSetMode(s32 mode);
void initSky(s32 arg0);
void mathBreakPoint(void);
void objLoadObjList(s32 listId, s32 index);
void objSetupPlayers(s32 startId);
s32 osCartDmaTest3_6105(void);
void realReflectSurfaces(Track *arg0);
void shadowChangeBuffer(void);
void shadowGenerate(s32 flags, s32 updateRate);
void shadowInitBuffers(Track *arg0, s32 arg1, s32 numVertices, s32 numTriangles, s32 numBatches);
f32 sqrtf(f32 value);
void trackLightAllocate(s32 maxLights, s32 useVertexBuffers);

void trackLoadTrack(s32 trackId);
void trackBuildTriangleMasks(Track_Unk4 *segment, TrackBoundingBox *box, s32 segmentIndex);
s32 trackBuildCollisionPlanes(Track_Unk4 *segment);
s32 trackFindTriangleEdge(Track_Unk4 *segment, s32 triangleIndex, Vertex *v0, Vertex *v1);
void trackListWaterBatches(Track_Unk4 *segment);

const char D_overlay_24_00001960_1F43490[] = "ERROR!! TrackMem overflow .. %d\n";

s32 *D_overlay_24_00001990;

void trackInit(s32 trackId, s32 skyId, s32 startId, s32 objectListId, s32 commonListId, s32 levelId) {
    generalBuffer = (Object **) mmAlloc(0x800, 0xFFFF);
    level = (TrackLevel *) levelGetLevel();
    nohitsflag = FALSE;
    if (level->unk6C == 1 || level->unk6C == 2) {
        nohitsflag = TRUE;
    }
    trackLoadTrack(trackId);
    trackwaveanim = 0;
    camSetMode(mainGetNumberOfCameras() - 1);
    objLoadObjList(commonListId, 0);
    objLoadObjList(objectListId, 1);
    animseqLoadLevelData(levelId);
    objSetupPlayers(startId);
    globflags = 0;
    shadowInitBuffers(track, trackwaveanim, 500, 200, 100);
    shadowGenerate(2, 0);
    shadowGenerate(1, 0);
    shadowChangeBuffer();
    shadowGenerate(2, 0);
    shadowGenerate(1, 0);
    shadowChangeBuffer();
    if (level->unk68 == 0) {
        modelSetModelFlags(0);
    }
    initSky(skyId);
    if (level->unk68 == 0) {
        modelSetModelFlags(8);
    }
    skyframe = 0;
    skyflags = 0x10000;
    if (level->unk88 != -1) {
        watereffecttexture = texLoadTexture(level->unk88);
        watereffectframe = 0;
    }
    beamScrollFlag = FALSE;
    if (level->unkF2) {
        realReflectSurfaces(track);
    }
}

void trackLoadTrack(s32 trackId) {
    s32 i;
    s32 offset;
    s32 size;
    s32 n;
    s32 delay;
    s32 count;
    s32 buffer;
    u8 *ptr;
    Track_Unk4 *segment;
    Vertex *vertex;
    u8 *colour;
    u16 *dirtyBits;
    TrackSegmentColours *colours;

    setTexMemColour(COLOUR_TAG_GREEN);
    PLlist = (s32 *) mmAlloc(level->unkEA * sizeof(s32), COLOUR_TAG_YELLOW);
    PLgrps = (s16 *) mmAlloc(level->unkEA * sizeof(s16), COLOUR_TAG_YELLOW);
    PLpolys = (s16 *) mmAlloc(level->unkEA * sizeof(s16), COLOUR_TAG_YELLOW);
    trackEdges = (TrackEdge *) mmAlloc(level->maxEdges * sizeof(TrackEdge), COLOUR_TAG_YELLOW);
    PLno = 0;
    TrackMem = mmAlloc(TRACK_MEM_SIZE, COLOUR_TAG_YELLOW);
    track = TrackMem;
    if (track == NULL) {
        mathBreakPoint();
    }
    mainPreNMI();
    D_overlay_24_00001990 = (s32 *) piRomLoad(TRACK_ASSET_TABLE);
    for (count = 0; D_overlay_24_00001990[count] != -1; count++) {}
    count--;
    if (trackId >= count) {
        trackId = 0;
    }
    offset = D_overlay_24_00001990[trackId];
    size = D_overlay_24_00001990[trackId + 1] - offset;
    buffer = (s32) track;
    buffer -= size;
    buffer += TRACK_MEM_SIZE;
    buffer -= buffer % 16;
    mainPreNMI();
    piRomLoadSection(TRACK_ASSET_DATA, (void *) buffer, offset, size);
    rzipUncompress((u8 *) buffer, (u8 *) track);
    mmFree(D_overlay_24_00001990);
    mainPreNMI();

    offset = (s32) track;
    track->unk0 = (Track_Unk0 *) ((s32) track->unk0 + offset);
    track->segments = (Track_Unk4 *) ((s32) track->segments + offset);
    track->boundingBoxes = (TrackBoundingBox *) ((s32) track->boundingBoxes + offset);
    track->unkC = (void *) ((s32) track->unkC + offset);
    track->segmentsBitfields = (u8 *) ((s32) track->segmentsBitfields + offset);
    track->bspNodes = (void *) ((s32) track->bspNodes + offset);
    for (i = 0; i < track->unk1A; i++) {
        track->segments[i].vertices = (Vertex *) ((s32) track->segments[i].vertices + offset);
        track->segments[i].triangles = (Triangle *) ((s32) track->segments[i].triangles + offset);
        track->segments[i].batches = (Track_Unk4_UnkC *) ((s32) track->segments[i].batches + offset);
        track->segments[i].facets = (TrackFacet *) ((s32) track->segments[i].facets + offset);
    }

    ptr = (u8 *) track + track->unk2C;
    for (i = 0; i < track->unk1A; i++) {
        ptr = mmAlign4(ptr);
        track->segments[i].triangleMasksXZ = (s32 *) ptr;
        ptr += track->segments[i].numTriangles * sizeof(s32);
        track->segments[i].triangleMasksY = ptr;
        ptr += track->segments[i].numTriangles;
        trackBuildTriangleMasks(&track->segments[i], &track->boundingBoxes[i], i);
        track->segments[i].edgeBits = ptr;
        ptr += track->segments[i].numTriangles;
        ptr = mmAlign16(ptr);
        track->segments[i].planes = (f32 *) ptr;
        ptr += trackBuildCollisionPlanes(&track->segments[i]) * (4 * sizeof(f32));
        ptr = mmAlign4(ptr);
        track->segments[i].unk3C = 0;
        track->segments[i].unk40 = (s16 *) ptr;
        trackListWaterBatches(&track->segments[i]);
        ptr = (u8 *) &((s16 *) ptr)[track->segments[i].unk3E];
    }

    if (osCartDmaTest3_6105() == 0) {
        for (i = 0; i < track->unk18; i++) {
            track->unk0[i].unk0 = (TextureHeader *) i;
        }
    }

    size = (s32) ptr - (s32) track;
    mainPreNMI();
    delay = mmGetDelay();
    mmSetDelay(0);
    mmFree(TrackMem);
    mmAllocAtAddr(size, TrackMem, COLOUR_TAG_YELLOW);
    mmSetDelay(delay);
    mainPreNMI();
    for (i = 0; i < track->unk18; i++) {
        track->unk0[i].unk0 = texLoadTexture((s32) track->unk0[i].unk0 | 0x8000);
    }
    mainPreNMI();

    segment = track->segments;
    for (i = 0; i < track->unk1A; i++, segment++) {
        size = ((segment->numVertices + 15) >> 4) << 1;
        colours = (TrackSegmentColours *) mmAlloc(size + (segment->numVertices * 3 + sizeof(TrackSegmentColours)), COLOUR_TAG_GREY);
        if (colours != NULL) {
            segment->unk34 = colours;
            dirtyBits = (u16 *) (colours + 1);
            colour = (u8 *) colours + size + sizeof(TrackSegmentColours);
            colours->dirtyBits = dirtyBits;
            colours->colours = colour;
            n = segment->numVertices;
            vertex = segment->vertices;
            while (n--) {
                *colour++ = vertex->r;
                *colour++ = vertex->g;
                *colour++ = vertex->b;
                vertex++;
            }
            n = size >> 1;
            while (n--) {
                *dirtyBits++ = 0;
            }
            segment->unk32 = 0;
        }
    }
    mainPreNMI();
    setTexMemColour(COLOUR_TAG_MAGENTA);
    numtexturescrolls = 0;
    trackLightAllocate(level->unk105, level->unk106);
    cpuTraceTrackBufStatus = 0;
}

// Work out which parts of the segment's bounding box each triangle touches.
void trackBuildTriangleMasks(Track_Unk4 *segment, TrackBoundingBox *box, s32 segmentIndex) {
    s32 verticesOffset;
    s32 vertexIndex;
    s32 tri;
    s32 lastTri;
    s32 firstTri;
    s32 batch;
    s32 maskXZ;
    s32 bit;
    Vertex *vertices;
    Vertex *vertex;
    u8 maskY;
    s16 i;
    s16 step;
    s16 low;
    s16 high;
    s16 maxX;
    s16 minX;
    s16 maxY;
    s16 minY;
    s16 maxZ;
    s16 minZ;
    s16 x;
    s16 y;
    s16 z;

    for (batch = 0; batch < segment->unk28; batch++) {
        firstTri = segment->batches[batch].facesOffset;
        verticesOffset = segment->batches[batch].verticesOffset;
        lastTri = segment->batches[batch + 1].facesOffset;
        for (tri = firstTri; tri < lastTri; tri++) {
            if (segment->triangles[tri].flags & TRIANGLE_NO_COLLISION) {
                segment->triangleMasksXZ[tri] = 0;
                segment->triangleMasksY[tri] = 0;
            } else {
                maxX = -0x7FBC;
                maxY = -0x7FBC;
                maxZ = -0x7FBC;
                minX = 0x7FBC;
                minY = 0x7FBC;
                minZ = 0x7FBC;
                vertices = segment->vertices;
                for (vertexIndex = 0, maskXZ = 0, maskY = 0; vertexIndex < 3; vertexIndex++) {
                    vertex = &vertices[segment->triangles[tri].verticesArray[vertexIndex + 1] + verticesOffset];
                    x = vertex->x;
                    y = vertex->y;
                    z = vertex->z;
                    if (x > maxX) {
                        maxX = x;
                    }
                    if (x < minX) {
                        minX = x;
                    }
                    if (y > maxY) {
                        maxY = y;
                    }
                    if (y < minY) {
                        minY = y;
                    }
                    if (z > maxZ) {
                        maxZ = z;
                    }
                    if (z < minZ) {
                        minZ = z;
                    }
                }
                step = ((box->x2 - box->x1) >> 4) + 1;
                bit = 1;
                high = step + box->x1;
                for (i = 0, low = box->x1; i < 16; i++) {
                    if (high >= minX && maxX >= low) {
                        maskXZ |= bit;
                    }
                    high += step;
                    low += step;
                    bit <<= 1;
                }
                step = ((box->z2 - box->z1) >> 4) + 1;
                high = step + box->z1;
                for (i = 0, low = box->z1; i < 16; i++) {
                    if (high >= minZ && maxZ >= low) {
                        maskXZ |= bit;
                    }
                    high += step;
                    low += step;
                    bit <<= 1;
                }
                segment->triangleMasksXZ[tri] = maskXZ;
                step = ((box->y2 - box->y1) >> 3) + 1;
                bit = 1;
                high = step + box->y1;
                for (i = 0, low = box->y1; i < 8; i++) {
                    if (high >= minY && maxY >= low) {
                        maskY |= bit;
                    }
                    high += step;
                    low += step;
                    bit <<= 1;
                }
                segment->triangleMasksY[tri] = maskY;
            }
        }
    }
}

// Generate the collision planes of a segment: one for each triangle, then one for each shared edge.
s32 trackBuildCollisionPlanes(Track_Unk4 *segment) {
    s32 numPlanes;
    f32 *basePlane;
    s32 pad;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 x3;
    f32 y3;
    f32 z3;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 length;
    f32 dy;
    f32 ex;
    f32 ey;
    f32 ez;
    f32 *otherPlane;
    s32 edge;
    s32 i;
    s32 j;
    s32 tri;
    s32 other;
    s32 lastTri;
    s32 verticesOffset;
    s32 batch;
    s32 base;
    s32 firstTri;
    s32 vi0;
    s32 vi1;
    s32 vi2;
    s32 triangleIndex;
    s32 pad3;
    s32 numBasePlanes;
    s32 pad4;
    s32 pad5;
    s32 otherEdge;
    s32 m;
    f32 dot;
    Vertex *vertex;

    numPlanes = 0;
    for (batch = 0; batch < segment->unk28; batch++) {
        firstTri = segment->batches[batch].facesOffset;
        lastTri = segment->batches[batch + 1].facesOffset;
        verticesOffset = segment->batches[batch].verticesOffset;
        for (tri = firstTri; tri < lastTri; tri++) {
            if (!(segment->triangles[tri].flags & TRIANGLE_NO_COLLISION)) {
                vertex = &segment->vertices[segment->triangles[tri].vi0 + verticesOffset];
                x1 = vertex->x;
                y1 = vertex->y;
                z1 = vertex->z;
                vertex = &segment->vertices[segment->triangles[tri].vi1 + verticesOffset];
                x2 = vertex->x;
                y2 = vertex->y;
                z2 = vertex->z;
                vertex = &segment->vertices[segment->triangles[tri].vi2 + verticesOffset];
                x3 = vertex->x;
                y3 = vertex->y;
                z3 = vertex->z;
                nx = (y2 - y1) * (z3 - z2) - (z2 - z1) * (y3 - y2);
                ny = (z2 - z1) * (x3 - x2) - (x2 - x1) * (z3 - z2);
                nz = (x2 - x1) * (y3 - y2) - (y2 - y1) * (x3 - x2);
                length = sqrtf(nx * nx + ny * ny + nz * nz);
                if (length > 0.0f) {
                    nx /= length;
                    ny /= length;
                    nz /= length;
                }
                segment->edgeBits[tri] = 0;
                segment->planes[numPlanes << 2] = nx;
                segment->planes[(numPlanes << 2) + 1] = ny;
                segment->planes[(numPlanes << 2) + 2] = nz;
                segment->planes[(numPlanes << 2) + 3] = -(x1 * nx + y1 * ny + z1 * nz);
                numPlanes++;
            }
        }
    }

    if (nohitsflag) {
        return numPlanes;
    }

    numBasePlanes = numPlanes;
    for (batch = 0; batch < segment->unk28; batch++) {
        firstTri = segment->batches[batch].facesOffset;
        verticesOffset = segment->batches[batch].verticesOffset;
        lastTri = segment->batches[batch + 1].facesOffset;
        if (segment->batches[batch].unkC & BATCH_NO_EDGES) {
            firstTri = lastTri;
        }
        for (tri = firstTri; tri < lastTri; tri++) {
            if (!(segment->triangles[tri].flags & TRIANGLE_NO_COLLISION)) {
                triangleIndex = tri;
                base = segment->facets[tri].basePlane;
                basePlane = &segment->planes[base << 2];
                nx = segment->planes[base << 2];
                ny = segment->planes[(base << 2) + 1];
                nz = segment->planes[(base << 2) + 2];
                for (edge = 0; edge < 3; edge++) {
                    i = edge + 1;
                    if (i >= 3) {
                        i = 0;
                    }
                    j = i + 1;
                    if (j >= 3) {
                        j = 0;
                    }
                    vi0 = segment->triangles[triangleIndex].verticesArray[edge + 1] + verticesOffset;
                    vi1 = segment->triangles[tri].verticesArray[i + 1] + verticesOffset;
                    vi2 = segment->triangles[tri].verticesArray[j + 1] + verticesOffset;
                    other = segment->facets[tri].edgePlanes[edge];
                    if (other < numBasePlanes) {
                        if ((segment->triangles[tri].flags & TRIANGLE_LEDGE_A) &&
                            (segment->triangles[other].flags & TRIANGLE_LEDGE_B)) {
                            otherEdge = trackFindTriangleEdge(segment, other, &segment->vertices[vi0],
                                                                 &segment->vertices[vi1]);
                            segment->triangles[tri].flags &= ~TRIANGLE_LEDGE_A;
                            segment->edgeBits[other] |= 1 << (otherEdge + 3);
                        } else if ((segment->triangles[tri].flags & TRIANGLE_LEDGE_B) &&
                                   (segment->triangles[other].flags & TRIANGLE_LEDGE_A)) {
                            segment->triangles[other].flags &= ~TRIANGLE_LEDGE_A;
                            segment->edgeBits[tri] |= 1 << (edge + 3);
                        }
                        otherPlane = &segment->planes[other << 2];
                        ex = segment->planes[other << 2] + nx;
                        ey = segment->planes[(other << 2) + 1] + ny;
                        ez = segment->planes[(other << 2) + 2] + nz;
                        vertex = &segment->vertices[vi0];
                        x1 = vertex->x;
                        y1 = vertex->y;
                        z1 = vertex->z;
                        vertex = &segment->vertices[vi1];
                        x2 = vertex->x;
                        y2 = vertex->y;
                        z2 = vertex->z;
                        x3 = x1 + ex * 5.0f;
                        y3 = y1 + ey * 5.0f;
                        z3 = z1 + ez * 5.0f;
                        ex = (y2 - y1) * (z3 - z1) - (z2 - z1) * (y3 - y1);
                        ey = (z2 - z1) * (x3 - x1) - (x2 - x1) * (z3 - z1);
                        ez = (x2 - x1) * (y3 - y1) - (y2 - y1) * (x3 - x1);
                        length = sqrtf(ex * ex + ey * ey + ez * ez);
                        if (length > 0.0f) {
                            ex /= length;
                            ey /= length;
                            ez /= length;
                        }
                        if (other != base) {
                            m = 0;
                            do {
                                if (segment->facets[other].edgePlanes[m] == base) {
                                    segment->facets[other].edgePlanes[m] = numPlanes | FACET_PLANE_INVERTED;
                                }
                            } while (++m < 3);
                            vertex = &segment->vertices[vi2];
                            x3 = vertex->x;
                            y3 = vertex->y;
                            z3 = vertex->z;
                            dot = x3 * otherPlane[0] + y3 * otherPlane[1] + z3 * otherPlane[2] + otherPlane[3];
                            if (dot < 0.0f) {
                                segment->edgeBits[tri] |= 1 << edge;
                            }
                            dot = basePlane[0] * otherPlane[0] + basePlane[1] * otherPlane[1] + basePlane[2] * otherPlane[2];
                            if (dot < 0.0f) {
                                dy = y2 - y1;
                                if (y2 < y1) {
                                    dy = -(y2 - y1);
                                }
                                if (sqrtf((x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1)) >= dy) {
                                    segment->triangles[tri].flags |= (1 << edge) << 2;
                                }
                            }
                        } else {
                            segment->edgeBits[tri] |= 1 << edge;
                        }
                        segment->facets[tri].edgePlanes[edge] = numPlanes;
                        segment->planes[numPlanes << 2] = ex;
                        segment->planes[(numPlanes << 2) + 1] = ey;
                        segment->planes[(numPlanes << 2) + 2] = ez;
                        segment->planes[(numPlanes << 2) + 3] = -(x1 * ex + y1 * ey + z1 * ez);
                        numPlanes++;
                    }
                }
            }
        }
    }
    return numPlanes;
}

// Find the edge of a triangle that lies between two vertices.
s32 trackFindTriangleEdge(Track_Unk4 *segment, s32 triangleIndex, Vertex *v0, Vertex *v1) {
    s32 batch;
    s32 i;
    s32 j;
    s32 result;
    s32 firstTri;
    s32 lastTri;
    s32 verticesOffset;
    Vertex *vertex;
    s16 x0;
    s16 y0;
    s16 z0;
    s16 x1;
    s16 y1;
    s16 z1;
    s16 x2;
    s16 y2;
    s16 z2;
    s16 x3;
    s16 y3;
    s16 z3;

    result = -1;
    x0 = v0->x;
    y0 = v0->y;
    z0 = v0->z;
    x1 = v1->x;
    y1 = v1->y;
    z1 = v1->z;
    for (batch = 0; batch < segment->unk28; batch++) {
        firstTri = segment->batches[batch].facesOffset;
        lastTri = segment->batches[batch + 1].facesOffset;
        if (triangleIndex >= firstTri && triangleIndex < lastTri) {
            verticesOffset = segment->batches[batch].verticesOffset;
            for (i = 0; i < 3; i++) {
                j = i + 1;
                if (j >= 3) {
                    j = 0;
                }
                vertex = &segment->vertices[segment->triangles[triangleIndex].verticesArray[i + 1] + verticesOffset];
                x2 = vertex->x;
                y2 = vertex->y;
                z2 = vertex->z;
                vertex = &segment->vertices[segment->triangles[triangleIndex].verticesArray[j + 1] + verticesOffset];
                x3 = vertex->x;
                y3 = vertex->y;
                z3 = vertex->z;
                if ((x0 == x2 && y0 == y2 && z0 == z2 && x1 == x3 && y1 == y3 && z1 == z3) ||
                    (x0 == x3 && y0 == y3 && z0 == z3 && x1 == x2 && y1 == y2 && z1 == z2)) {
                    result = i;
                    i = 3;
                }
            }
        }
    }
    return result;
}

// List the water batches of a segment and find the height of the highest one.
void trackListWaterBatches(Track_Unk4 *segment) {
    s32 i;
    s32 count;
    s16 y;

    segment->unk44 = TRACK_NO_WATER_LEVEL;
    count = 0;
    for (i = 0; i < segment->unk28; i++) {
        if (segment->batches[i].unkC & BATCH_WATER) {
            segment->unk40[count++] = i;
            y = segment->vertices[segment->batches[i].verticesOffset].y;
            if (segment->unk44 == TRACK_NO_WATER_LEVEL || segment->unk44 < y) {
                segment->unk44 = y;
            }
        }
    }
    segment->unk3E = count;
}
