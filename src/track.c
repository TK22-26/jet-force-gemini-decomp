#include "track.h"
#include "camera.h"
#include "common.h"
#include "fx.h"
#include "gameVi.h"
#include "main.h"
#include "math/math.h"
#include "memory.h"
#include "objects.h"
#include "overlays/animseq.h"
#include "overlays/beam.h"
#include "overlays/blood.h"
#include "overlays/overlay1.h"
#include "overlays/overlay12.h"
#include "overlays/overlay39.h"
#include "overlays/spark.h"
#include "runLink.h"
#include "textures.h"
#include "weather.h"

// Set up line numbers here for the diRcpTrace function that uses the line number of the file.
#ifdef VERSION_kiosk
#define TRACE_LINE_1 500
#define TRACE_LINE_2 633
#else
#define TRACE_LINE_1 504
#define TRACE_LINE_2 TRACK_TRACE_LINE(637)
#endif

#if defined(VERSION_pal) || defined(VERSION_jpn)
#define TRACK_TRACE_LINE(line) ((line) + 3)
#else
#define TRACK_TRACE_LINE(line) (line)
#endif

#ifdef VERSION_pal
extern u8 D_800FE70C;
f32 camGetFOV(void);
#endif

// LevelHeader in DKR
typedef struct {
    // 0x10 offset added here somewhere?
    u8 pad0[0x69];
    s8 unk69;
    u8 pad6A[0x6C - 0x6A];
    s8 unk6C;
    u8 pad6D[0xA0 - 0x6D];
    s16 unkA0;
    u8 padA2[0xB0 - 0xA2];
    u8 unkB0;
    u8 unkB1;
    s8 unkB2;
    s8 unkB3;
    TextureHeader *unkB4;
    s16 unkB8;
    s16 unkBA;
    PulsatingLightData *unkBC;
    u8 padC0[0xCD - 0xC0];
    s8 unkCD;
    /* 0xCE */ u8 BGColourBottomR;
    /* 0xCF */ u8 BGColourBottomG;
    /* 0xD0 */ u8 BGColourBottomB;
    /* 0xD1 */ u8 BGColourTopR;
    /* 0xD2 */ u8 BGColourTopG;
    /* 0xD3 */ u8 BGColourTopB;
    u8 padD4[0xE1 - 0xD4];
    u8 unkE1;
    u8 padE2[0xEC - 0xE2];
    s16 maxEdges;
    u8 padEE[0xF2 - 0xEE];
    s8 unkF2;
} TrackLevel;

typedef struct {
    u8 pad0[0x12];
    u16 unk12;
    u16 unk14;
} WaterEffectTexture;

/* Size: 0x8 Bytes */
typedef struct {
    s16 leftNode;
    s16 rightNode;
    u8 splitType; // 0 = X, 1 = Y, otherwise Z
    u8 segmentIndex;
    s16 splitValue;
} TrackBspNode;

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

// Precalculated vertex colours for a segment, see trackRestoreVertexColours.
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
    s32 *triangleMasksXZ;      // One for each triangle, see getXZCompareMask
    u8 *triangleMasksY;        // One for each triangle, see getYCompareMask
    TrackFacet *facets;        // One for each triangle
    Vec4f *planes;
    u8 *edgeBits;              // One for each triangle, bits 0-2 are the edges to collide with
                               // and bits 3-5 the edges that are ledges
    s16 numVertices;
    u8 pad26[0x28 - 0x26];
    s16 unk28; // Number of batches
    u8 pad2A[0x30 - 0x2A];
    s16 unk30; // Offset into Track.segmentsBitfields
    s8 unk32;
    u8 pad33;
    TrackSegmentColours *unk34;
    u8 pad38[0x46 - 0x38];
    u8 unk46;
    u8 unk47;
} Track_Unk4;

typedef struct {
    Track_Unk0 *unk0; // textures? in DKR
    Track_Unk4 *segments;
    TrackBoundingBox *boundingBoxes;
    u8 padC[0x10 - 0xC];
    u8 *segmentsBitfields;
    TrackBspNode *bspNodes;
    s16 unk18; // Number of textures
    s16 unk1A;
    u16 pad1C;
    s16 unk1E;
} Track;

/* Size: 0x14 Bytes */
typedef struct {
    /* 0x00 */ f32 y;
    /* 0x04 */ Vec3f normal;
    union {
        /* 0x10 */ s32 batchFlags;
        struct {
            u8 pad10[0x13 - 0x10];
            /* 0x13 */ s8 surfaceType;
        };
    };
} TrackHeight;

// Edge of a triangle that a character can hang from or climb
/* Size: 0x20 Bytes */
typedef struct {
    /* 0x00 */ Vec3f start;
    /* 0x0C */ Vec3f end;
    /* 0x18 */ f32 position; // 0 = at the start, 1 = at the end
    /* 0x1C */ Vec4f *plane;
} TrackLedge;

typedef struct TrackTreeNode {
    s32 unk0;
    struct TrackTreeNode *left;
    struct TrackTreeNode *right;
} TrackTreeNode;

/* Size: 0x8 Bytes */
typedef struct {
    TextureHeader *texture;
    s16 trianglesOffset;
    s16 verticesOffset;
} TrackShadowBatch;

// Fields of the level entry for fog changers
typedef struct {
    u8 pad0[0xB];
    u8 r;
    u8 g;
    u8 b;
    s16 near;
    s16 far;
    s16 switchTimer;
} TrackFogChangerEntry;

typedef struct {
    /* 0x00 */ ObjectTransform trans;
    u8 pad18[0x3C - 0x18];
    /* 0x3C */ TrackFogChangerEntry *entry;
    u8 pad40[0x88 - 0x40];
    /* 0x88 */ f32 radiusSquared;
} TrackFogChanger;

/* Size: 0x8 Bytes */
// Two copies of a segment's vertices, swapped each frame while lighting is active.
typedef struct {
    Vertex *vertices[2];
} TrackVertexBuffers;

/* Size: 0x80 Bytes */
typedef struct {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius; // 0 when the light is free
    /* 0x10 */ f32 innerRadius;
    /* 0x14 */ f32 radiusSquared;
    /* 0x18 */ f32 innerRadiusSquared;
    /* 0x1C */ f32 falloffScale;
    /* 0x20 */ u8 colours[32][3];
} TrackLight;

// Fields of ObjectHeader that are only known from this file.
typedef struct {
    u8 pad0[0xA2];
    u8 unkA2;
} TrackSkyHeader;

typedef struct {
    u8 pad0[0x16];
    s16 drawDistance;
} TrackObjectHeader;

typedef struct TrackObjectShadow {
    u8 pad0[0x8];
    u16 unk8; // Texture frame
    u8 padA[0xC - 0xA];
    u8 unkC;
    u8 padD[0xF - 0xD];
    u8 unkF; // Number of batch ranges
    s16 unk10[3]; // First batch of each range, or -1
    s16 unk16[3]; // End of each range
    struct TrackObjectShadow *unk1C;
} TrackObjectShadow;

// View of Object with the fields that this file needs and structs.h does not name yet.
typedef struct {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x2E - 0x18];
    /* 0x2E */ s16 segmentIndex;
    /* 0x30 */ u8 pad30[0x34 - 0x30];
    /* 0x34 */ f32 unk34;
    /* 0x38 */ u8 pad38;
    /* 0x39 */ u8 opacity;
    /* 0x3A */ u8 pad3A[0x40 - 0x3A];
    /* 0x40 */ TrackObjectHeader *header;
    /* 0x44 */ u8 pad44[0x48 - 0x44];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ u8 pad4C[0x50 - 0x4C];
    /* 0x50 */ TrackObjectShadow *shadow;
    /* 0x54 */ u8 pad54[0x58 - 0x54];
    /* 0x58 */ void *waterEffect;
    /* 0x5C */ void *unk5C;
    /* 0x60 */ u8 pad60[0x68 - 0x60];
    /* 0x68 */ void *unk68;
    /* 0x6C */ u8 pad6C[0x8C - 0x6C];
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ u8 pad90[0x92 - 0x90];
    /* 0x92 */ u8 unk92;
} TrackObject;

typedef struct {
    u8 pad0[0x620];
    u32 unk620_26 : 6;
    u32 unk620_20 : 6;
    u32 unk620_0 : 20;
} TrackPlayerWeapon;

typedef struct {
    /* 0x000 */ s8 playerIndex;
    u8 pad1[0x19C - 0x1];
    /* 0x19C */ s8 unk19C;
    u8 pad19D[0x564 - 0x19D];
    /* 0x564 */ TrackPlayerWeapon *unk564;
    /* 0x568 */ u8 unk568;
    u8 pad569[0x5C0 - 0x569];
    /* 0x5C0 */ s32 unk5C0;
} TrackPlayer;

typedef struct {
    u8 pad0[0x24];
    TrackObject *unk24;
    u8 pad28[0x90 - 0x28];
    s16 opacity;
} TrackSquaddie;

// Result of the player and beam collision tests. trackGetIntersect clears it through 0x27.
/* Size: 0x28 Bytes */
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ Vec3f edgeNormal;
    /* 0x1C */ f32 distanceSquared;
    /* 0x20 */ s32 batchFlags;
    /* 0x24 */ u8 surfaceType;
    /* 0x25 */ u8 hitFlags; // 1 = nearest, 2 = floor, 4 = wall, 8 = ceiling, 0x80 = gave up
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

// Result of trackNearestIntersection
/* Size: 0x2C Bytes */
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ Vec4f plane;
    /* 0x20 */ f32 distance;
    /* 0x24 */ s32 batchFlags;
    /* 0x28 */ s32 surfaceType;
} TrackNearestResult;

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

typedef struct {
    Vec3f points[3];
} TrackFrustumPlane;

// .bss
extern s16 fadeA; // 0x801046EE

// .data

// main .data
extern u8 gameInWindow; // 0x800A321C

// anim .data
extern s32 numanimlockons; // 0x800A74E0

// TODO: Move to .h files
void diRcpTrace(Gfx *, const char *, s32);
void levelUpdateColourCycling(s32);
void objClearFlashes(s32);
void shadowChangeBuffer(void);
void shadowGenerate(s32, s32 updateRate);
Object *objSetupObject(LevelObjectEntryCommon *, s32);
void camOffsetZero(Gfx **dlist, Mtx **mtx);

// forward declarations
void trackDrawUnderwaterRipple(s32);
void trackAnimateTextures(s32 updateRate);
void trackDrawGradientBackground(void);
void trackDrawCameraView(s32, s32 updateRate);
void trackUpdateViewPlanes(void);
void trackUpdateFog(s32, s32);
void trackApplyFog(s32);

#define TEXTURE_SCROLL_COUNT 16

// .bss
extern Object **generalBuffer;   // 0x800F2FB0

// .data

// main .data
extern s32 D_800A3330_A3F30;

extern u8 multiPlayerGame;
extern u8 racingInGame;
extern s16 trackFadeCount; // 0x801046FC
extern s16 trackFade;      // 0x80104704

// TODO: Move to .h files
Object *objGetObject(s32 index);
Object **objGetPlayerlist(s32 *count);
s32 objPartInv(s32 *last);
void objDrawPlayerEffects(Gfx **dList, Mtx **mtx, Object *obj);
void objPrintObject(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj);
void objScrollTexture(Object *obj, s32 updateRate);
void objZsortGroup(s32 first, s32 last);
void setObjectViewNormal(f32 x, f32 y, f32 z);
void texDisableModes(s32 flags);
void texEnableModes(s32 flags);
void fxDrawLevelEffects(Gfx **dList, Mtx **mtx, Vertex **vtx, Triangle **tris);
void wakeDrawRipple(void *waterEffect, Gfx **dList);
void partDraw(Gfx **dList, Mtx **mtx);
void trackLightAsm(Track *track, TrackLight *light, u8 *visibleSegments);
void animseqUpdateTrackFade(u8 *visibleSegments, Track *track, s32 updateRate);
void animshipDrawThrusters(Gfx **dList, Mtx **mtx, Object *obj);
void bloodSpurtsDraw(Gfx **dList, Mtx **mtx, Vertex **vtx);
void dropletDrawAll(Gfx **dList, Mtx **mtx, Vertex **vtx);
void flamethrowerDraw(Object *obj, void *weapon, Gfx **dList, Mtx **mtx, Vertex **vtx);
void hoovertankDrawEffects(Gfx **dList, Mtx **mtx, Object *obj);
void mantismissileDrawThruster(Gfx **dList, Mtx **mtx, Object *obj);
void mineDraw(Gfx **dList, Mtx **mtx, Object *obj);
void mizarDrawEffects(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj);
void realReflectCreateList(s32 count, Object **objects);
void realReflectPrint(Gfx **dList, Mtx **mtx, Vertex **vtx);
void regionidDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj);
void sparkDraw(Gfx **dList, Vertex **vtx);
void underWaterLightsUpdate(u8 *visibleSegments, Track *track, s32 updateRate);

// forward declarations
void trackLightFreeMem(void);
void trackLightColour(TrackLight *light, s32 red, s32 green, s32 blue, s32 intensity);
void trackUpdateLighting(s32 arg0, s32 updateRate);
void trackDrawFlamethrowers(Gfx **dList, Mtx **mtx, Vertex **vtx);
void trackDrawScene(s32 arg0, s32 updateRate);
void trackDrawBlock(s32 segmentIndex, s32 renderMode);
void trackBuildBlockOrder(s32 nodeIndex, s32 segmentIndex, s32 segmentIndex2, u8 *segmentsOrder,
                         s32 *segmentsOrderIndex);
void trackAddVisibleBlock(s32 segmentIndex, s32 *segmentsOrderIndex, u8 *segmentsOrder);
s32 trackIsBoxInView(TrackBoundingBox *box);
s32 trackGetPlayerOpacity(TrackObject *obj);
s32 trackUpdateObjectVisibility(TrackObject *obj);
void trackDrawObjectShadow(TrackObject *obj, TrackObjectShadow *shadow);
void trackUpdateViewDirection(void);
void trackSetWaterTextures(TextureHeader *texture, s32 texOffset, s32 flags);

#define TRACK_HEIGHT_COUNT 20

f32 camDistance(f32 x, f32 y, f32 z);
u8 ammoPickupGetFade(TrackObject *obj, s32 cameraIndex);
s32 getXZCompareMask(TrackBoundingBox *box, s32 x1, s32 z1, s32 x2, s32 z2);
s32 getYCompareMask(TrackBoundingBox *box, s32 y1, s32 y2);
s32 mathXZInTri(s32 x, s32 z, Vertex *v0, Vertex *v1, Vertex *v2);
void hitPolyEdgeBuffer(void);
s32 hitPolyPlaneTest(Object *obj, Vec3f *start, Vec3f *end, TrackIntersect *result, f32 radius, u16 surface, f32 arg6);
s32 hitPolyEdgeTest(Vec3f *start, Vec3f *end, TrackIntersect *result, f32 radius, u16 surface);
s32 hitNearestIntersection(Object *obj, Vec3f *start, Vec3f *end, TrackNearestResult *result, s32 ignoreFlags);
s32 trackGetBlockList(s32 x, s32 z, s16 *blocks);
s32 trackPolyPlaneTest(Vec3f *start, Vec3f *end, TrackIntersect *result, f32 radius, u16 surface, f32 arg5);
s32 trackPolyEdgeTest(Vec3f *start, Vec3f *end, TrackIntersect *result, f32 radius, u16 surface);
s32 trackCylinderIntersect(Vec3f *pos, Vec3f *dir, Vec3f *base, Vec3f *axis, f32 radius, f32 *tNear, f32 *tFar);
s32 trackSphereIntersect(Vec3f *pos, Vec3f *dir, Vec3f *center, f32 radius, f32 *tNear, f32 *tFar);
void trackPolyEdgeBuffer(void);
s32 trackClip3D(f32 *x1, f32 *y1, f32 *z1, f32 *x2, f32 *y2, f32 *z2, Vec3f *min, Vec3f *max, f32 *tNear, f32 *tFar);
s32 trackClipLineRange(f32 denom, f32 num, f32 *tNear, f32 *tFar);
s32 trackGetBlock(f32 xPos, f32 yPos, f32 zPos);
s32 trackGetCubeBlockList(s32 *blocks, s16 minX, s16 minY, s16 minZ, s16 maxX, s16 maxY, s16 maxZ);
s32 trackIsPointNearEdgeXZ(f32 x, f32 z, f32 x1, f32 z1, f32 x2, f32 z2, f32 radiusSquared);
s32 trackGetHighestSetBitIndex(u32 value);
void trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *unk18, u8 *r, u8 *g, u8 *b, s8 *unk33);
void controlFreePlayersStuff(void);
void shadowFreeBuffers(void);
void shadowGetBuffers(s32 flags, Vertex **vertices, Triangle **triangles, TrackShadowBatch **batches);
void objFreeObject(Object *obj);
void objDoFrees(void);
void objFreeAll(void);
void animseqFreeLevelData(void);
s32 osCartTest4_6105(u32 devAddr);
TextureHeader *texFrame(TextureHeader *texHead, s32 offset);

// either trackDrawSkyPlane or trackDrawSkyObject take an argument, probably not both
void trackDrawSkyPlane(void);
void trackDrawSkyObject(s32 updateRate);

// In this struct, data is rightshifted 16 bytes, so make the smooth transition more precise.
typedef struct EnvironmentFog {
    /* 0x00 */ s32 r;
    /* 0x04 */ s32 g;
    /* 0x08 */ s32 b;
    /* 0x0C */ s32 near;
    /* 0x10 */ s32 far;
} EnvironmentFog;

typedef struct EnvironmentFogCompact {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ s8 unk33;
    /* 0x04 */ s16 near;
    /* 0x06 */ s16 far;
} EnvironmentFogCompact;

/* Size: 0x40 bytes */
typedef struct FogData {
    EnvironmentFog fog; // Current fog properties. What you'll actually see ingame.
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x20 */ EnvironmentFog
        addFog; // Fog override. This will apply over the current fog to give a smooth transition effect.
    EnvironmentFogCompact intendedFog; // Fog properties the game will try to be if the switch timer is 0.
    /* 0x38 */ s32 switchTimer;
    /* 0x3C */ Object *fogChanger;
} FogData;

// .data
s8 D_800A0CD0_A18D0 = 1;
s8 D_800A0CD4_A18D4 = 0;
s8 D_800A0CD8_A18D8 = 1;
s32 D_800A0CDC_A18DC = 0; // Not referenced
u8 beamScrollFlag = FALSE;
u8 D_800A0CE4_A18E4[16] = { 0x80, 0, 0, 0, 0, 30, 0, 0, 0x83, 0, 0, 0, 0, 30, 0, 0 }; // Not referenced
// Three points of each side of the view volume
TrackFrustumPlane D_800A0CF4_A18F4[3] = {
    { { { 50.0f, 0.0f, 32.0f }, { -50.0f, 0.0f, 32.0f }, { -50.0f, 100.0f, 32.0f } } },
    { { { 0.0f, 0.0f, 32.0f }, { 130.0f, 60.0f, -68.0f }, { 130.0f, -60.0f, -68.0f } } },
    { { { 0.0f, 0.0f, 32.0f }, { -130.0f, -60.0f, -68.0f }, { -130.0f, 60.0f, -68.0f } } },
};
Track *track = NULL;
TrackLevel *level = NULL;
WaterEffectTexture *watereffecttexture = NULL;
s32 watereffectframe = 0;
s32 D_800A0D70_A1970 = 0;                 // Maximum number of track lights
s32 D_800A0D74_A1974 = 0;                 // Number of active track lights
TrackLight *D_800A0D78_A1978 = NULL;      // Track lights
s32 D_800A0D7C_A197C = 0;                 // Current index into TrackVertexBuffers
TrackVertexBuffers *D_800A0D80_A1980 = NULL; // One for each segment
s32 numexceptions = 0;
void *exceptionList = NULL;
s32 numtexturescrolls = 0;
// Vertex and colour indices of the sky, then two triangles from offset 24
u8 D_800A0D90_A1990[56] = {
    0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4, 5, 6, 1, 1, 0, 5, 3, 2, 7, 7, 8, 3,
    0x40, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x40, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Gfx D_800A0DC8_A19C8[] = {
    gsDPPipeSync(),
    gsSPSetGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(TEXEL0, PRIMITIVE, TEXEL1, PRIMITIVE, 0, 0, 0, TEXEL1, COMBINED, 0, SHADE, 0, 0, 0, 0, COMBINED),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_2CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_FOG_SHADE_A | G_RM_ZB_XLU_SURF2),
    gsSPEndDisplayList(),
};
Gfx D_800A0DF0_A19F0[] = {
    gsDPPipeSync(),
    gsSPSetGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(TEXEL1, TEXEL0, ENV_ALPHA, TEXEL0, TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, PRIMITIVE, SHADE, COMBINED,
                       SHADE, 0, 0, 0, COMBINED),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_2CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_FOG_SHADE_A | G_RM_ZB_XLU_SURF2),
    gsSPEndDisplayList(),
};
Gfx D_800A0E18_A1A18[] = {
    gsDPPipeSync(),
    gsSPSetGeometryMode(G_ZBUFFER),
    gsSPClearGeometryMode(G_FOG),
    gsDPSetCombineLERP(TEXEL1, TEXEL0, ENV_ALPHA, TEXEL0, TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, PRIMITIVE, SHADE, COMBINED,
                       SHADE, COMBINED, 0, SHADE, 0),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_2CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_NOOP | G_RM_ZB_XLU_SURF2),
    gsSPEndDisplayList(),
};
Gfx D_800A0E48_A1A48[] = {
    gsDPPipeSync(),
    gsSPSetGeometryMode(G_ZBUFFER),
    gsSPClearGeometryMode(G_FOG),
    gsDPSetCombineLERP(TEXEL1, TEXEL0, LOD_FRACTION, TEXEL0, TEXEL1, TEXEL0, LOD_FRACTION, TEXEL0, 1, SHADE, COMBINED,
                       SHADE, 0, 0, 0, COMBINED),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_LOD |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_2CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_NOOP | G_RM_ZB_XLU_SURF2),
    gsSPEndDisplayList(),
};

// .bss
Gfx *gTrackDL;
Mtx *gTrackMtxPtr;
Vertex *gTrackVtxPtr;
Triangle *gTrackTriPtr;
Camera *D_800F2F80_B1760;
s32 D_800F2F84_B1764;
Object *D_800F2F88_B1768;
s32 D_800F2F8C_B176C;
s32 D_800F2F90_B1770;
s32 D_800F2F94_B1774; // Not referenced
s32 gSceneRenderSkyDome;
s32 nohitsflag; // Not referenced
s32 globflags;
s32 skyframe;
u32 skyflags;
s16 D_800F2FAC_B178C;
Object **generalBuffer;
Vec4f D_800F2FB8_B1798[3]; // Sides of the view volume in world space
TrackHeight D_800F2FE8_B17C8[TRACK_HEIGHT_COUNT];
TrackHeight *D_800F3178_B1958[TRACK_HEIGHT_COUNT];
void *TrackMem;
f32 D_800F31CC_B19AC;
f32 D_800F31D0_B19B0;
f32 D_800F31D4_B19B4;
f32 D_800F31D8_B19B8;
s32 trackwaveanim; // Not referenced
u8 trackVisibleBlocks[128];
FogData D_800F3260_F3E60[4];
Vec3i D_800F3360_B1B40;
s32 D_800F3370_B1B50[TEXTURE_SCROLL_COUNT];
TrackEdge *trackEdges;
s32 D_800F33B4_B1B94; // Number of edges in trackEdges
// A positive entry identifies the segment for subsequent TrackFacet pointers.
s32 *PLlist;
s16 *PLgrps;
s16 *PLpolys;
s32 PLno;

void trackUpdateFX(s32 arg0) {
    if (runlinkIsModuleLoaded(1) != 0) {
        dropletUpdateAll(arg0);
    }
    if (runlinkIsModuleLoaded(8) != 0) {
        bloodSpurtUpdateAll(arg0);
    }
    if (runlinkIsModuleLoaded(10) != 0) {
        sparkUpdate(arg0);
    }
}

void trackDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, Triangle **tris, s32 updateRate) {
    PulsatingLightData *temp_a0;
    s32 temp_s2;
    s32 targetUpdateRate;
    s32 var_v0;

    temp_s2 = mainGetNumberOfCameras();
    if (frontMenuFrameTrackDrawingOn() == 0) {
        return;
    }

    gTrackDL = *dList;
    gTrackMtxPtr = *mtx;
    gTrackVtxPtr = *vtx;
    gTrackTriPtr = *tris;

    diRcpTrace(gTrackDL, "track/track.c", TRACE_LINE_1);

    camSetNo(0);
    gSceneRenderSkyDome = 1;
    D_800F2F8C_B176C = 0;
    if (mainGetPauseMode() != 0) {
        targetUpdateRate = 0;
    } else {
        targetUpdateRate = updateRate;
    }
    if (watereffecttexture != NULL) {
        var_v0 = watereffectframe;
        var_v0 += (watereffecttexture->unk14 * targetUpdateRate);
        while (var_v0 >= watereffecttexture->unk12) {
            var_v0 -= watereffecttexture->unk12;
        }
        watereffectframe = var_v0;
    }
    shadowGenerate(1, updateRate);
    levelUpdateColourCycling(targetUpdateRate);
    temp_a0 = level->unkBC;
    // Cursed
    if (temp_a0 != (PulsatingLightData *) -1) {
        updateMixCycle(temp_a0, targetUpdateRate);
    }
    if (level->unk6C == 2) {
        D_800A0CD0_A18D0 = 0;
    } else {
        D_800A0CD0_A18D0 = 1;
    }
    if (level->unk6C == 1 || level->unk6C == 2 || level->unkCD != 0) {
        globflags = 1;
    }
    if (level->unk69 == -1) {
        var_v0 = ((level->unkB4->width << 9) - 1);
        level->unkB8 = (level->unkB8 + (level->unkB2 * targetUpdateRate)) & var_v0;
        var_v0 = ((level->unkB4->height << 9) - 1);
        level->unkBA = (level->unkBA + (level->unkB3 * targetUpdateRate)) & var_v0;
        texAnimateTexture(level->unkB4, &skyflags, &skyframe, targetUpdateRate);
    }
    texDPInit(&gTrackDL);

    gDkrDisableBillboard(gTrackDL++);
    gSPClearGeometryMode(gTrackDL++, G_CULL_FRONT);
    gDPSetBlendColor(gTrackDL++, 0x00, 0x00, 0x00, 0x64);
    gDPSetPrimColor(gTrackDL++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    gDPSetEnvColor(gTrackDL++, 0xFF, 0xFF, 0xFF, 0);
    rainSetFog();
    trackUpdateFog(temp_s2, targetUpdateRate);
    if (track->unk1E > 0) {
        trackAnimateTextures(targetUpdateRate);
    }
    if (beamScrollFlag != 0) {
        beamScroll(targetUpdateRate);
    }
    fxUpdateLevelEffects(targetUpdateRate);
    if (gameInWindow != 0 && temp_s2 == 1) {
        camEnableUserView(0, 1);
        camUserViewTick();
    }
    for (D_800F2F84_B1764 = 0; D_800F2F84_B1764 < temp_s2; D_800F2F84_B1764++) {
        trackApplyFog(D_800F2F84_B1764);
        gDPPipeSync(gTrackDL++);
        camSetNo(D_800F2F84_B1764);
#ifdef VERSION_pal
        if (D_800FE70C) {
            camSetFOV(camGetFOV(), 1);
        }
#endif
        camSetView(&gTrackDL, &gTrackMtxPtr);
        trackUpdateViewPlanes();
        objClearFlashes(1);
        fxSetClipWindow(D_800F2F84_B1764);
        if (temp_s2 < 2) {
            if (level->unk69 == -1) {
                trackDrawSkyPlane();
            } else {
                trackDrawSkyObject(updateRate);
            }
        } else {
            trackDrawGradientBackground();
        }

        diRcpTrace(gTrackDL, "track/track.c", TRACE_LINE_2);

        gDPPipeSync(gTrackDL++);
        trackDrawCameraView(temp_s2, updateRate);
        setWeatherLimits(-1, -0x200);
        if (level->unkA0 > 0 && temp_s2 < 2) {
            doWeather(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, &gTrackTriPtr, targetUpdateRate);
        }
        if (temp_s2 < 2) {
            camlightUpdateAll();
            camlightVisibilityCheck();
            camlightDraw(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr);
            trackDrawUnderwaterRipple(targetUpdateRate);
            fxDrawNightVision(&gTrackDL);
        }
    }
    if (numanimlockons > 0) {
        animseqLockOnDraw(&gTrackDL);
    }

    animseqPrintCaptions(&gTrackDL);
    if (fadeA != 0) {
        animseqDrawNoisyFade(&gTrackDL);
    }

    camDisableUserView(0, 1);
    camResetView(&gTrackDL);
    gDPPipeSync(gTrackDL++);
    gDkrDisableBillboard(gTrackDL++);
    shadowChangeBuffer();
    *dList = gTrackDL;
    *mtx = gTrackMtxPtr;
    *vtx = gTrackVtxPtr;
    *tris = gTrackTriPtr;
}

void trackDrawUnderwaterRipple(s32 arg0) {
    s32 var_s0;
    s32 sp60;
    s32 sp5C;
    f32 sp58;
    f32 sp54;
    Camera *camera;
    f32 sp4C;
    f32 sp48;
    f32 sp44;
    f32 temp_f0;
    f32 var_f20;
    s32 pad;

    camera = camGetPtr();
    if (camGetWaterLine(camGetNo()) == 0) {
        return;
    }

    sp58 = camera->trans.position.f[0] - (Sinf(camera->trans.rotation.s[0] + 0x8000) * 10.0f);
    var_f20 = camera->trans.position.f[2] - (Cosf(camera->trans.rotation.s[0] + 0x8000) * 10.0f);
    if ((trackPolyHeight(sp58, var_f20, &sp54, 0x2000) & 0x2000) == 0) {
        return;
    }

    if ((camera->trans.position.f[1] - 16.0f) < sp54) {
        viGetCurrentSize(&sp60, &sp5C);
        sp44 = Sinf(camera->trans.rotation.s[1]);
        temp_f0 = Cosf(camera->trans.rotation.s[1]);
        sp54 = sp54 - camera->trans.position.f[1];
        if (sp54 >= 10.0f) {
            fxSPDPRipple(&gTrackDL, 0, 0, sp60, sp5C, arg0);
            D_801008B4_BB0F4 = 0;
            return;
        }

        var_f20 = (sp54 * sp44) - (10.0f * temp_f0);
        sp54 = (sp54 * temp_f0) + (10.0f * sp44);
        if (var_f20 > 0.0f) {
            var_f20 = -var_f20;
        }
        if (camProjectPoint(0, sp54, var_f20, &sp4C, &sp48, 0) != 0) {
            var_s0 = sp48;
            if (var_s0 < sp5C) {
                if (var_s0 < 0) {
                    var_s0 = 0;
                }
                fxSPDPRipple(&gTrackDL, 0, var_s0, sp60, sp5C, arg0);
                D_801008B4_BB0F4 = var_s0;
            }
        }
    }
}

// track_tex_anim in DKR
void trackAnimateTextures(s32 updateRate) {
    s32 segmentNumber;
    TextureHeader *temp_a0;
    s32 batchNumber;
    Track_Unk4_UnkC *batch;
    Track_Unk4 *segments;
    s32 sp58;

    segments = track->segments;
    for (segmentNumber = 0; segmentNumber < track->unk1A; segmentNumber++) {
        batch = segments[segmentNumber].batches;
        for (batchNumber = 0; batchNumber < segments[segmentNumber].unk28; batchNumber++) {
            if (batch[batchNumber].unkC & 0x10000) {
                if (batch[batchNumber].unk0 != 0xFF) {
                    temp_a0 = track->unk0[batch[batchNumber].unk0].unk0;
                    if ((temp_a0->numOfTextures != 0x100) && (temp_a0->frameAdvanceDelay != 0)) {
                        sp58 = batch[batchNumber].unkA;
                        texAnimateTexture(temp_a0, &batch[batchNumber].unkC, &sp58, updateRate);
                        batch[batchNumber].unkA = sp58;
                    }
                }
            }
        }
    }
}

void initSky(s32 arg0) {
    LevelObjectEntryCommon spawnObject;

    if (arg0 == -1) {
        D_800F2F88_B1768 = NULL;
        D_800F2FAC_B178C = arg0;
    } else {
        spawnObject.x = 0;
        spawnObject.y = 0;
        spawnObject.z = 0;
        spawnObject.size = sizeof(LevelObjectEntryCommon);
        spawnObject.objectID = arg0;
        D_800F2F88_B1768 = objSetupObject(&spawnObject, OBJECT_SPAWN_UNK02);
        D_800F2FAC_B178C = arg0;
        if (D_800F2F88_B1768 != NULL) {
            D_800F2F88_B1768->segment.unk3C = 0;
            D_800F2F88_B1768->unk4A = -1;
        }
    }
}

void trackSkySet(s32 skyDome) {
    gSceneRenderSkyDome = skyDome;
}

// trackbg_render_flashy in DKR
void trackDrawSkyPlane(void) {
    Triangle *tris;
    Vertex *verts;
    s32 vCoordMask;
    s32 uCoordMask;
    f32 scaledXSin;
    f32 scaledXCos;
    f32 var_f16;
    s16 uCoords[9];
    s16 vCoords[9];
    f32 xCos;
    f32 xSin;
    f32 pad_sp108;
    Camera *camera;
    UNUSED f32 pad_sp100;
    f32 xPositions[9];
    f32 zPositions[9];
    Vec3f pos;
    s32 i;
    s32 var_v0;
    s32 var_v1;
    s32 var_a1;
    s32 var_a2;
    s32 var_a3;
    u8 *var_v0_3;
    f32 var_f14;
    s16 vertY;
    s16 vTempCoord;
    s16 uTempCoord;
    LevelHeader_70 *pad2;
    LevelHeader_70 *var_t2;
    LevelHeader_70 *levelHeader;
    TextureHeader *texHeader;

    verts = gTrackVtxPtr;
    tris = gTrackTriPtr;

    camera = camGetPtr();
    texHeader = level->unkB4;
    D_800F2FAC_B178C = -1;

    uCoordMask = (texHeader->width << 5) - 1;
    vCoordMask = (texHeader->height << 5) - 1;
    xSin = Sinf(-camera->trans.rotation.s[0]);
    xCos = Cosf(-camera->trans.rotation.s[0]);

    scaledXSin = xSin * 1280.0f;
    scaledXCos = xCos * 1280.0f;
    pad_sp100 = 2.0f * scaledXSin;
    xPositions[0] = -scaledXCos - (xSin * 1280.0f);
    zPositions[0] = -scaledXCos + (xSin * 1280.0f);
    xPositions[1] = scaledXCos - (xSin * 1280.0f);
    zPositions[1] = -scaledXCos - (xSin * 1280.0f);
    xPositions[2] = scaledXCos + scaledXSin;
    zPositions[2] = scaledXCos - (xSin * 1280.0f);
    xPositions[3] = -scaledXCos + (xSin * 1280.0f);
    zPositions[3] = scaledXCos + (xSin * 1280.0f);
    xPositions[4] = 0.0f;
    zPositions[4] = 0.0f;

    xPositions[5] = -(xCos * 1280.0f) - (2.0f * scaledXSin);
    zPositions[5] = scaledXSin + -(2.0f * (xCos * 1280.0f));
    xPositions[6] = (xCos * 1280.0f) - (2.0f * scaledXSin);
    zPositions[6] = -(2.0f * (xCos * 1280.0f)) - scaledXSin;
    xPositions[7] = (xCos * 1280.0f) + (2.0f * scaledXSin);
    zPositions[7] = (2.0f * (xCos * 1280.0f)) - scaledXSin;
    xPositions[8] = -(xCos * 1280.0f) + (2.0f * scaledXSin);
    zPositions[8] = (2.0f * (xCos * 1280.0f)) + scaledXSin;

    scaledXCos = 1280.0f;
    var_f14 = scaledXCos * 0.25f;

    var_a1 = texHeader->width * 16 * level->unkB0;
    var_a2 = texHeader->height * 16 * level->unkB1;

    var_v0 = ((s32) (camera->trans.x_position * ((scaledXCos * 0.25f) / var_a1)) + (level->unkB8 >> 4)) & uCoordMask;
    var_v1 = ((s32) (camera->trans.z_position * ((scaledXCos * 0.25f) / var_a2)) + (level->unkBA >> 4)) & vCoordMask;

    var_f14 = var_a1 * xCos;
    pos.z = var_a1 * xCos;
    pos.x = var_a1 * xCos;
    var_f16 = var_a2 * xSin;
    xCos = var_f16;
    pad_sp108 = var_f16;

    // @fake
    var_a2 = texHeader->height * 16 * level->unkB1;

    uCoords[0] = (s16) (-var_f14 - pad_sp108) + var_v0;
    vCoords[0] = (s16) (var_f16 - var_f14) + var_v1;
    uCoords[1] = (s16) (var_f14 - pad_sp108) + var_v0;
    vCoords[1] = (s16) (-var_f14 - var_f16) + var_v1;
    uCoords[2] = (s16) (var_f14 + var_f16) + var_v0;
    vCoords[2] = (s16) (var_f14 - var_f16) + var_v1;
    uCoords[3] = (s16) (var_f16 - var_f14) + var_v0;
    vCoords[3] = (s16) (var_f14 + var_f16) + var_v1;

    uCoords[4] = var_v0;
    vCoords[4] = var_v1;

    uCoords[5] = (s16) (-var_f14 - (2.0f * xCos)) + var_v0;
    vCoords[5] = (s16) (var_f16 - (2.0f * var_f14)) + var_v1;
    uCoords[6] = (s16) (var_f14 - (2.0f * xCos)) + var_v0;
    vCoords[6] = (s16) ((-(2.0f * var_f14)) - var_f16) + var_v1;
    uCoords[7] = (s16) (pos.f[2] + (2.0f * xCos)) + var_v0;
    vCoords[7] = (s16) ((2.0f * pos.x) - var_f16) + var_v1;
    uCoords[8] = (s16) ((2.0f * xCos) - pos.z) + var_v0;
    vCoords[8] = (s16) ((2.0f * pos.x) + var_f16) + var_v1;

    camOffsetZero(&gTrackDL, &gTrackMtxPtr);
    texDPTextureX(&gTrackDL, texHeader, 0x10, skyframe << 8);
    gDPSetPrimColor(gTrackDL++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    gDPSetEnvColor(gTrackDL++, 0xFF, 0xFF, 0xFF, 0xFF);
    gSPVertexJFG(gTrackDL++, OS_K0_TO_PHYSICAL(gTrackVtxPtr), 9, 0);
    gSPPolygon(gTrackDL++, OS_K0_TO_PHYSICAL(gTrackTriPtr), 8, 1);
    gDPPipeSync(gTrackDL++);

    vertY = camera->trans.position.f[1] + 192.0f;
    for (i = 0; i < 9; i++) {
        verts->x = camera->trans.position.f[0] + xPositions[i];
        verts->y = vertY;
        verts->z = camera->trans.position.f[2] + zPositions[i];
        verts->r = 0xFF;
        verts->g = 0xFF;
        verts->b = 0xFF;
        verts->a = (i <= 4) ? (255) : (0);
        verts++;
    }

    var_v0_3 = D_800A0D90_A1990;
    for (i = 0; i < 8; i++) {
        tris->flags = BACKFACE_DRAW;
        tris->vi0 = *var_v0_3;
        tris->uv0.u = uCoords[*var_v0_3];
        tris->uv0.v = vCoords[*var_v0_3];
        var_v0_3 += 1;
        tris->vi1 = *var_v0_3;
        tris->uv1.u = uCoords[*var_v0_3];
        tris->uv1.v = vCoords[*var_v0_3];
        var_v0_3 += 1;
        tris->vi2 = *var_v0_3;
        tris->uv2.u = uCoords[*var_v0_3];
        tris->uv2.v = vCoords[*var_v0_3];
        var_v0_3 += 1;
        tris++;
    }
    gTrackVtxPtr = verts;
    gTrackTriPtr = tris;
}

// trackbg_render_gradient in DKR
void trackDrawGradientBackground(void) {
    s32 width;
    s32 height;
    u32 sp54;
    u32 sp50;
    u32 sp4C;
    u32 sp48;
    u8 topR;
    u8 topG;
    u8 topB;
    u8 bottomR;
    u8 bottomG;
    u8 bottomB;
    Vertex *verts;

    verts = gTrackVtxPtr;
    D_800F2FAC_B178C = -1;
    camStandardOrtho(&gTrackDL, &gTrackMtxPtr);
    texDPInit(&gTrackDL);
    texDPTextureX(&gTrackDL, NULL, 8, 0);
    gSPVertexJFG(gTrackDL++, OS_K0_TO_PHYSICAL(verts), 4, 0);
    gSPPolygon(gTrackDL++, OS_K0_TO_PHYSICAL(&D_800A0D90_A1990[24]), 2, 0);
    camSetView(&gTrackDL, &gTrackMtxPtr);
    topR = level->BGColourTopR;
    topG = level->BGColourTopG;
    topB = level->BGColourTopB;
    bottomR = level->BGColourBottomR;
    bottomG = level->BGColourBottomG;
    bottomB = level->BGColourBottomB;
    viGetCurrentSize(&width, &height);
    camGetWindowLimits(camGetMode(), camGetNo(), &sp54, &sp50, &sp4C, &sp48);
    width = (u32) width >> 1;
    height = (u32) height >> 1;
    verts->x = sp54 - ((u32) width);
    verts->y = ((u32) height) - sp48;
    verts->z = 0x10;
    verts->r = topR;
    verts->g = topG;
    verts->b = topB;
    verts->a = 0xFF;
    verts++;

    verts->x = sp4C - ((u32) width);
    verts->y = ((u32) height) - sp48;
    verts->z = 0x10;
    verts->r = topR;
    verts->g = topG;
    verts->b = topB;
    verts->a = 0xFF;
    verts++;

    verts->x = sp54 - ((u32) width);
    verts->y = ((u32) height) - sp50;
    verts->z = 0x10;
    verts->r = bottomR;
    verts->g = bottomG;
    verts->b = bottomB;
    verts->a = 0xFF;

    verts++;

    verts->x = sp4C - ((u32) width);
    verts->y = ((u32) height) - sp50;
    verts->z = 0x10;
    verts->r = bottomR;
    verts->g = bottomG;
    verts->b = bottomB;
    verts->a = 0xFF;
    verts++;

    gTrackVtxPtr = verts;
}

void trackDrawSkyObject(s32 updateRate) {
    Camera *camera;

    if (D_800F2F88_B1768 != NULL) {
        camera = camGetPtr();
        if (level->unk69 == 0) {
            D_800F2F88_B1768->segment.trans.position.x = camera->trans.position.x + camera->shake.x;
            D_800F2F88_B1768->segment.trans.position.y = camera->trans.position.y + camera->shake.y;
            D_800F2F88_B1768->segment.trans.position.z = camera->trans.position.z + camera->shake.z;
            D_800F2F88_B1768->segment.trans.rotation.y_rotation += level->unkE1 * updateRate;
            if (((TrackSkyHeader *) D_800F2F88_B1768->segment.header)->unkA2 != 0xFF) {
                objScrollTexture(D_800F2F88_B1768, updateRate);
            }
        } else {
            D_800F2F88_B1768->segment.trans.position.x = camera->shake.x;
            D_800F2F88_B1768->segment.trans.position.y = camera->shake.y;
            D_800F2F88_B1768->segment.trans.position.z = camera->shake.z;
        }
        camOffsetZero(&gTrackDL, &gTrackMtxPtr);
        if (gSceneRenderSkyDome != 0) {
            objPrintObject(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, D_800F2F88_B1768);
        }
    }
}

Object *trackGetSky(void) {
    return D_800F2F88_B1768;
}

void trackDrawCameraView(s32 arg0, s32 updateRate) {
    D_800F2F80_B1760 = camGetPtr();
    trackUpdateViewDirection();
    setObjectViewNormal(D_800F3360_B1B40.x / 65536.0f, D_800F3360_B1B40.y / 65536.0f, D_800F3360_B1B40.z / 65536.0f);
    if (D_800F2F80_B1760->unk3E >= 0 && D_800F2F80_B1760->unk3E < track->unk1A) {
        D_800F2F90_B1770 = track->segments[D_800F2F80_B1760->unk3E].unk30;
    } else {
        D_800F2F90_B1770 = -1;
    }
    D_800F31CC_B19AC = D_800F2F80_B1760->trans.position.x;
    D_800F31D0_B19B0 = D_800F2F80_B1760->trans.position.y;
    D_800F31D4_B19B4 = D_800F2F80_B1760->trans.position.z;
    trackDrawScene(arg0, updateRate);
}

void trackAddTextureScroll(s32 textureIndex, s32 uSpeed, s32 vSpeed) {
    if (numtexturescrolls < TEXTURE_SCROLL_COUNT) {
        D_800F3370_B1B50[numtexturescrolls] = (textureIndex << 24) | ((uSpeed & 0xFFF) << 12) | (vSpeed & 0xFFF);
        numtexturescrolls++;
    }
}

void trackUpdateTextureScroll(void) {
    s32 *scroll;
    s32 numScrolls;
    s32 numSegments;
    s32 numBatches;
    s32 numTriangles;
    s32 textureIndex;
    s32 uSpeed;
    s32 vSpeed;
    s32 uMask;
    s32 vMask;
    s32 u0;
    s32 v0;
    s32 u1;
    s32 v1;
    s32 u2;
    s32 v2;
    TextureHeader *texture;
    Track_Unk4 *segment;
    Track_Unk4_UnkC *batch;
    Triangle *tri;

    if (track != NULL && (numScrolls = numtexturescrolls) != 0) {
        scroll = D_800F3370_B1B50;
        while (numScrolls--) {
            textureIndex = *scroll++;
            uSpeed = textureIndex << 8;
            vSpeed = textureIndex << 20;
            textureIndex = (textureIndex >> 24) & 0xFF;
            uSpeed >>= 20;
            vSpeed >>= 20;
            texture = track->unk0[textureIndex].unk0;
            if (texture->width <= 64 && texture->height <= 64) {
                uMask = (texture->width << 8) - 1;
                vMask = (texture->height << 8) - 1;
            } else {
                uMask = (texture->width << 6) - 1;
                vMask = (texture->height << 6) - 1;
            }
            segment = track->segments;
            numSegments = track->unk1A;
            while (numSegments--) {
                batch = segment->batches;
                numBatches = segment->unk28;
                while (numBatches--) {
                    if (textureIndex == batch->unk0) {
                        tri = &segment->triangles[batch->facesOffset];
                        numTriangles = batch[1].facesOffset - batch[0].facesOffset;
                        while (numTriangles--) {
                            u0 = tri->uv0.u;
                            v0 = tri->uv0.v;
                            u1 = tri->uv1.u - u0;
                            v1 = tri->uv1.v - v0;
                            u2 = tri->uv2.u - u0;
                            v2 = tri->uv2.v - v0;
                            u0 = (u0 + uSpeed) & uMask;
                            v0 = (v0 + vSpeed) & vMask;
                            tri->uv0.u = u0;
                            tri->uv0.v = v0;
                            tri->uv1.u = u0 + u1;
                            tri->uv1.v = v0 + v1;
                            tri->uv2.u = u0 + u2;
                            tri->uv2.v = v0 + v2;
                            tri++;
                        }
                    }
                    batch++;
                }
                segment++;
            }
        }
    }
    numtexturescrolls = 0;
}

void trackLightAllocate(s32 maxLights, s32 useVertexBuffers) {
    s32 i;
    s32 size;
    s32 failed;
    u8 *src;
    u8 *dst;
    Track_Unk4 *segment;
    TrackVertexBuffers *buffers;

    failed = TRUE;
    D_800A0D74_A1974 = 0;
    D_800A0D70_A1970 = maxLights;
    D_800A0D78_A1978 = (TrackLight *) mmAlloc(D_800A0D70_A1970 * sizeof(TrackLight), COLOUR_TAG_RED);
    if (D_800A0D78_A1978 != NULL) {
        i = D_800A0D70_A1970;
        while (i--) {
            D_800A0D78_A1978[i].radius = 0.0f;
        }
        failed = useVertexBuffers;
        if (useVertexBuffers) {
            buffers = (TrackVertexBuffers *) mmAlloc(track->unk1A * sizeof(TrackVertexBuffers), COLOUR_TAG_RED);
            if (buffers != NULL) {
                segment = track->segments;
                D_800A0D7C_A197C = 1;
                D_800A0D80_A1980 = buffers;
                i = 0;
                failed = FALSE;
                for (; i < track->unk1A; i++) {
                    size = segment->numVertices * sizeof(Vertex);
                    src = (u8 *) segment->vertices;
                    buffers->vertices[0] = (Vertex *) src;
                    buffers->vertices[1] = (Vertex *) mmAlloc(size, COLOUR_TAG_RED);
                    dst = (u8 *) buffers->vertices[1];
                    if (dst != NULL) {
                        while (size--) {
                            *dst++ = *src++;
                        }
                    } else {
                        failed = TRUE;
                    }
                    buffers++;
                    segment++;
                }
            }
        }
    }
    if (failed) {
        trackLightFreeMem();
    }
}

void trackLightFreeMem(void) {
    s32 i;

    if (D_800A0D80_A1980 != NULL) {
        i = track->unk1A;
        while (i--) {
            if (D_800A0D80_A1980[i].vertices[1] != NULL) {
                mmFree(D_800A0D80_A1980[i].vertices[1]);
            }
        }
        mmFree(D_800A0D80_A1980);
        D_800A0D80_A1980 = NULL;
    }
    if (D_800A0D78_A1978 != NULL) {
        mmFree(D_800A0D78_A1978);
        D_800A0D78_A1978 = NULL;
    }
    D_800A0D74_A1974 = 0;
    D_800A0D70_A1970 = 0;
}

TrackLight *trackLightAdd(f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, s32 red, s32 green, s32 blue) {
    s32 i;
    TrackLight *light;

    if (radius <= 0.0f) {
        return NULL;
    }
    light = D_800A0D78_A1978;
    i = D_800A0D70_A1970;
    while (i--) {
        if (light->radius == 0.0f) {
            light->pos.x = x;
            light->pos.y = y;
            light->pos.z = z;
            light->radius = radius;
            light->innerRadius = innerRadius;
            light->radiusSquared = radius * radius;
            light->innerRadiusSquared = innerRadius * innerRadius;
            light->falloffScale = 31.99f / (radius - innerRadius);
            trackLightColour(light, red, green, blue, 255);
            D_800A0D74_A1974++;
            return light;
        }
        light++;
    }
    return NULL;
}

void trackLightDelete(TrackLight *light) {
    if (light != NULL && light->radius != 0.0f) {
        light->radius = 0.0f;
        D_800A0D74_A1974--;
    }
}

void trackLightColour(TrackLight *light, s32 red, s32 green, s32 blue, s32 intensity) {
    s32 i;
    s32 redStep;
    s32 greenStep;
    s32 blueStep;
    u8 *colour;

    if (light != NULL) {
        if (intensity < 255) {
            red = (red * intensity) >> 8;
            green = (green * intensity) >> 8;
            blue = (blue * intensity) >> 8;
        }
        colour = light->colours[0];
        redStep = red;
        greenStep = green;
        blueStep = blue;
        i = 32;
        while (i--) {
            colour[0] = red >> 5;
            colour[1] = green >> 5;
            colour[2] = blue >> 5;
            red += redStep;
            green += greenStep;
            blue += blueStep;
            colour += 3;
        }
    }
}

void trackLightMove(TrackLight *light, f32 x, f32 y, f32 z) {
    if (light != NULL) {
        light->pos.x = x;
        light->pos.y = y;
        light->pos.z = z;
    }
}

void trackRestoreVertexColours(void) {
    s32 numSegments;
    s32 numVertices;
    s32 mask;
    u32 dirty;
    u8 *visible;
    u8 *colour;
    u8 *colours;
    u16 *dirtyBits;
    Vertex *vertex;
    Vertex *vertices;
    Track_Unk4 *segment;

    visible = &trackVisibleBlocks[1];
    segment = track->segments;
    numSegments = track->unk1A;
    if (D_800A0D80_A1980 != NULL) {
        mask = 1;
    } else {
        mask = -1;
    }
    while (numSegments--) {
        if (*visible && (segment->unk32 & mask) && segment->unk34 != NULL) {
            colours = segment->unk34->colours;
            vertices = segment->vertices;
            numVertices = segment->numVertices;
            if (mask > 0) {
                while (numVertices--) {
                    vertices->r = colours[0];
                    vertices->g = colours[1];
                    vertices->b = colours[2];
                    vertices++;
                    colours += 3;
                }
                segment->unk32 ^= 1;
            } else {
                numVertices = (numVertices + 15) >> 4;
                dirtyBits = segment->unk34->dirtyBits;
                while (numVertices--) {
                    vertex = vertices;
                    colour = colours;
                    dirty = *dirtyBits;
                    *dirtyBits = 0;
                    while (dirty) {
                        if (dirty & 1) {
                            vertex->r = colour[0];
                            vertex->g = colour[1];
                            vertex->b = colour[2];
                        }
                        vertex++;
                        colour += 3;
                        dirty >>= 1;
                    }
                    vertices += 16;
                    colours += 48;
                    dirtyBits++;
                }
                segment->unk32 = 0;
            }
        }
        segment++;
        visible++;
    }
}

void trackUpdateLighting(s32 arg0, s32 updateRate) {
    s32 i;
    Track_Unk4 *segment;
    TrackVertexBuffers *buffers;
    TrackLight *light;

    if (track == NULL || numberOfCameras >= 2) {
        return;
    }
    if ((arg0 && D_800A0D80_A1980 != NULL) || (!arg0 && D_800A0D80_A1980 == NULL)) {
        return;
    }
    buffers = D_800A0D80_A1980;
    if (buffers != NULL) {
        D_800A0D7C_A197C ^= 1;
        segment = track->segments;
        i = track->unk1A;
        while (i--) {
            segment->vertices = buffers->vertices[D_800A0D7C_A197C];
            segment->unk32 = ((segment->unk32 << 1) & 2) | ((segment->unk32 >> 1) & 1);
            segment++;
            buffers++;
        }
    }
    if (runlinkIsModuleLoaded(27)) {
        underWaterLightsUpdate(&trackVisibleBlocks[1], track, updateRate);
    } else if (trackFade != 255 || trackFadeCount != 0 || runlinkIsModuleLoaded(23) || runlinkIsModuleLoaded(29)) {
        animseqUpdateTrackFade(&trackVisibleBlocks[1], track, updateRate);
    } else {
        trackRestoreVertexColours();
    }
    light = D_800A0D78_A1978;
    i = D_800A0D70_A1970;
    while (i--) {
        if (light->radius != 0.0f) {
            trackLightAsm(track, light, &trackVisibleBlocks[1]);
        }
        light++;
    }
}

void trackDrawFlamethrowers(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    Object *player;
    TrackPlayerWeapon *weapon;
    s32 numPlayers;
    Object **players;
    TrackPlayer *racer;
    Gfx *dl;
    Mtx *mtxPtr;
    Vertex *vtxPtr;

    dl = *dList;
    mtxPtr = *mtx;
    vtxPtr = *vtx;
    players = objGetPlayerlist(&numPlayers);
    while (numPlayers--) {
        player = players[numPlayers];
        racer = (TrackPlayer *) player->racer;
        weapon = racer->unk564;
        if (weapon != NULL && weapon->unk620_20 != 0) {
            flamethrowerDraw(player, weapon, &dl, &mtxPtr, &vtxPtr);
        }
    }
    *dList = dl;
    *mtx = mtxPtr;
    *vtx = vtxPtr;
}

void trackDrawScene(s32 arg0, s32 updateRate) {
    s32 last;
    s32 numSegments;
    s32 i;
    s32 j;
    s32 first;
    s32 numObjects;
    u8 segments[128];
    TrackObject **objects;
    TrackObject *obj;

    first = objPartInv(&last);
    objects = (TrackObject **) generalBuffer;
    if (track->unk1A >= 2) {
        numSegments = 0;
        trackBuildBlockOrder(0, 0, track->unk1A - 1, segments, &numSegments);
    } else {
        numSegments = 1;
        segments[0] = 0;
    }
    objZsortGroup(first, last - 1);
    texDPInit(&gTrackDL);
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1596));
    trackVisibleBlocks[0] = TRUE;
    for (i = 1; i <= track->unk1A; i++) {
        trackVisibleBlocks[i] = FALSE;
    }
    if (D_800A0CD0_A18D0 || D_800A0CD4_A18D4) {
        for (i = numSegments - 1; i >= 0; i--) {
            trackDrawBlock(segments[i], 0x10000000);
            trackVisibleBlocks[segments[i] + 1] = TRUE;
        }
    }
    if (track->unk1A < 2) {
        trackVisibleBlocks[1] = TRUE;
    }
    trackUpdateLighting(0, updateRate);
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1616));
    if (D_800A0CD0_A18D0) {
        for (i = 0; i < numSegments;) {
            trackDrawBlock(segments[i++], 0);
        }
    }
    i = first;
    if (!D_800A0CD8_A18D8) {
        i = last;
    }
    numObjects = 0;
    while (i < last) {
        obj = (TrackObject *) objGetObject(i++);
        if (obj != NULL) {
            if ((trackVisibleBlocks[obj->segmentIndex + 1] && trackUpdateObjectVisibility(obj)) ||
                obj->behaviorId == 36 || obj->behaviorId == 142) {
                objects[numObjects] = obj;
                numObjects++;
            }
        }
    }
    if (level->unkF2) {
        realReflectCreateList(numObjects, (Object **) objects);
    }
    if (racingInGame || multiPlayerGame) {
        for (i = 0; i < numObjects;) {
            obj = objects[i];
            if (obj->unk4A == 507) {
                objPrintObject(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
                numObjects--;
                j = i;
                while (j < numObjects) {
                    objects[j] = objects[j + 1];
                    j++;
                }
            } else {
                i++;
            }
        }
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1667));
    for (i = 0; i < numObjects;) {
        obj = objects[i++];
        if (obj->unk5C != NULL && !(obj->trans.flags & 0xC) && obj->opacity == 255) {
            objPrintObject(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
        }
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1679));
    for (i = numObjects - 1; i >= 0;) {
        obj = objects[i--];
        if (obj->shadow != NULL && !obj->unk92) {
            if ((obj->shadow->unkC & 0x18) && obj->shadow->unk1C != NULL) {
                trackDrawObjectShadow(obj, obj->shadow->unk1C);
            }
            trackDrawObjectShadow(obj, obj->shadow);
        }
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1699));
    for (i = 0; i < numObjects;) {
        obj = objects[i++];
        if (!(obj->trans.flags & 0xC) && obj->opacity == 255 && obj->unk5C == NULL) {
            objPrintObject(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
        }
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1711));
    for (i = numObjects - 1; i >= 0;) {
        obj = objects[i--];
        if (obj->trans.flags & 8) {
            objPrintObject(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
        }
    }
    if (runlinkIsModuleLoaded(8)) {
        bloodSpurtsDraw(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr);
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1727));
    if (D_800A0CD0_A18D0) {
        for (i = numSegments - 1; i >= 0;) {
            trackDrawBlock(segments[i--], 4);
        }
    }
    if (level->unkF2) {
        diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1741));
        realReflectPrint(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr);
        if (D_800A0CD0_A18D0) {
            for (i = numSegments - 1; i >= 0;) {
                trackDrawBlock(segments[i--], 0x20000000);
            }
            for (i = numObjects - 1; i >= 0;) {
                obj = objects[i--];
                if (obj->shadow != NULL && obj->unk92) {
                    if ((obj->shadow->unkC & 0x18) && obj->shadow->unk1C != NULL) {
                        trackDrawObjectShadow(obj, obj->shadow->unk1C);
                    }
                    trackDrawObjectShadow(obj, obj->shadow);
                }
            }
        }
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1768));
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1776));
    for (i = numObjects - 1; i >= 0;) {
        obj = objects[i--];
        if (obj->waterEffect != NULL) {
            wakeDrawRipple(obj->waterEffect, &gTrackDL);
        }
    }
    if (runlinkIsModuleLoaded(1)) {
        dropletDrawAll(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr);
    }
    if (runlinkIsModuleLoaded(10)) {
        sparkDraw(&gTrackDL, &gTrackVtxPtr);
    }
    fxDrawLevelEffects(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, &gTrackTriPtr);
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1799));
    for (i = numObjects - 1; i >= 0;) {
        obj = objects[i--];
        if ((obj->trans.flags & 4) || obj->opacity < 255) {
            objPrintObject(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
        }
        if (obj->trans.flags & 0x200) {
            switch (obj->behaviorId) {
                case 1:
                    objDrawPlayerEffects(&gTrackDL, &gTrackMtxPtr, (Object *) obj);
                    break;
                case 167:
                    mineDraw(&gTrackDL, &gTrackMtxPtr, (Object *) obj);
                    break;
                case 95:
                case 150:
                    animshipDrawThrusters(&gTrackDL, &gTrackMtxPtr, (Object *) obj);
                    break;
                case 108:
                    mizarDrawEffects(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
                    break;
                case 169:
                    mantismissileDrawThruster(&gTrackDL, &gTrackMtxPtr, (Object *) obj);
                    break;
                case 133:
                    hoovertankDrawEffects(&gTrackDL, &gTrackMtxPtr, (Object *) obj);
                    break;
                case 136:
                    regionidDraw(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr, (Object *) obj);
                    break;
            }
        }
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1829));
    if (D_800A3330_A3F30 == 0 && camGetMode() == 0) {
        partDraw(&gTrackDL, &gTrackMtxPtr);
    }
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1841));
    trackDrawFlamethrowers(&gTrackDL, &gTrackMtxPtr, &gTrackVtxPtr);
    globflags = 0;
    diRcpTrace(gTrackDL, "track/track.c", TRACK_TRACE_LINE(1846));
}

// render_level_segment in DKR
void trackDrawBlock(s32 segmentIndex, s32 renderMode) {
    s32 pad0;
    s32 endBatch;
    s32 pad1;
    s32 mask;
    s32 value;
    s32 i;
    s32 flags;
    s32 texOffset;
    s32 pad2[2];
    s32 hasTexture;
    s32 isWater;
    Vertex *vertices;
    Triangle *triangles;
    TextureHeader *texture;
    Track_Unk4 *segment;
    Track_Unk4_UnkC *batch;

    segment = &track->segments[segmentIndex];
    mask = 0x10000400;
    value = 0;
    switch (renderMode) {
        case 0x10000000:
            texDisableModes(2);
            endBatch = segment->unk46;
            i = 0;
            value = 0x10000000;
            break;
        case 4:
            mask = 0x30000400;
            i = segment->unk47;
            endBatch = segment->unk28;
            break;
        case 0x20000000:
            mask = 0x30000400;
            value = 0x20000000;
            i = segment->unk47;
            endBatch = segment->unk28;
            break;
        default:
            i = segment->unk46;
            endBatch = segment->unk47;
            break;
    }
    batch = &segment->batches[i];
    for (; i < endBatch; i++, batch++) {
        flags = batch->unkC;
        if (value == (flags & mask)) {
            if (batch->unk0 != 0xFF) {
                texture = track->unk0[batch->unk0].unk0;
                hasTexture = TRUE;
            } else {
                texture = NULL;
                hasTexture = FALSE;
            }
            vertices = &segment->vertices[batch->verticesOffset];
            triangles = &segment->triangles[batch->facesOffset];
            texOffset = batch->unkA << 8;
            if (texture != NULL && (texture->flags & 0x40) && (flags & 0x30) != 0x20) {
                gDPSetEnvColor(gTrackDL++, (texOffset >> 8) & 0xFF, (texOffset >> 8) & 0xFF, (texOffset >> 8) & 0xFF, (texOffset >> 8) & 0xFF);
            } else {
                gDPSetEnvColor(gTrackDL++, 0xFF, 0xFF, 0xFF, 0);
            }
            if (!(flags & 0x180)) {
                flags |= globflags;
            }
            isWater = flags & 0x4000;
            if (isWater && texture != NULL) {
                trackSetWaterTextures(texture, texOffset, flags);
            } else {
                texDPTextureX(&gTrackDL, texture, flags | 2, texOffset);
            }
            gSPVertexJFG(gTrackDL++, OS_K0_TO_PHYSICAL(vertices),
                         batch[1].verticesOffset - batch[0].verticesOffset, 0);
            gDma1p(gTrackDL++, G_POL, OS_K0_TO_PHYSICAL(triangles),
                   (batch[1].facesOffset - batch[0].facesOffset) * 16,
                   ((batch[1].facesOffset - batch[0].facesOffset - 1) << 4) | hasTexture);
            if (isWater) {
                texDPInit(&gTrackDL);
            }
        }
    }
    if (renderMode == 0x10000000) {
        texEnableModes(2);
    }
}

// traverse_segments_bsp_tree in DKR
void trackBuildBlockOrder(s32 nodeIndex, s32 segmentIndex, s32 segmentIndex2, u8 *segmentsOrder,
                         s32 *segmentsOrderIndex) {
    TrackBspNode *node;
    s32 cameraValue;

    node = &track->bspNodes[nodeIndex];
    if (node->splitType == 0) {
        cameraValue = D_800F2F80_B1760->trans.position.x;
    } else if (node->splitType == 1) {
        cameraValue = D_800F2F80_B1760->trans.position.y;
    } else {
        cameraValue = D_800F2F80_B1760->trans.position.z;
    }

    if (cameraValue < node->splitValue) {
        if (node->leftNode != -1) {
            trackBuildBlockOrder(node->leftNode, segmentIndex, node->segmentIndex - 1, segmentsOrder,
                                segmentsOrderIndex);
        } else {
            trackAddVisibleBlock(segmentIndex, segmentsOrderIndex, segmentsOrder);
        }
        if (node->rightNode != -1) {
            trackBuildBlockOrder(node->rightNode, node->segmentIndex, segmentIndex2, segmentsOrder, segmentsOrderIndex);
        } else {
            trackAddVisibleBlock(segmentIndex2, segmentsOrderIndex, segmentsOrder);
        }
    } else {
        if (node->rightNode != -1) {
            trackBuildBlockOrder(node->rightNode, node->segmentIndex, segmentIndex2, segmentsOrder, segmentsOrderIndex);
        } else {
            trackAddVisibleBlock(segmentIndex2, segmentsOrderIndex, segmentsOrder);
        }
        if (node->leftNode != -1) {
            trackBuildBlockOrder(node->leftNode, segmentIndex, node->segmentIndex - 1, segmentsOrder,
                                segmentsOrderIndex);
        } else {
            trackAddVisibleBlock(segmentIndex, segmentsOrderIndex, segmentsOrder);
        }
    }
}

// add_segment_to_order in DKR
void trackAddVisibleBlock(s32 segmentIndex, s32 *segmentsOrderIndex, u8 *segmentsOrder) {
    u8 visible;

    if (segmentIndex < track->unk1A) {
        if (D_800F2F90_B1770 != -1) {
            visible = track->segmentsBitfields[D_800F2F90_B1770 + (segmentIndex >> 3)];
            visible >>= segmentIndex & 7;
        } else {
            visible = TRUE;
        }
        if ((visible & 1) && trackIsBoxInView(&track->boundingBoxes[segmentIndex])) {
            segmentsOrder[*segmentsOrderIndex] = segmentIndex;
            (*segmentsOrderIndex)++;
        }
    }
}

// get_level_segment_index_from_position in DKR
s32 trackGetBlock(f32 xPos, f32 yPos, f32 zPos) {
    s32 i;
    s32 x;
    s32 y;
    s32 z;
    s32 x1;
    s32 z1;
    s32 x2;
    s32 z2;
    s32 heightDiff;
    s32 minHeightDiff;
    s32 result;
    TrackBoundingBox *box;
    TrackBoundingBox *boxes;

    result = -1;
    if (track != NULL) {
        boxes = track->boundingBoxes;
        minHeightDiff = 0x7FFF;
        box = boxes;
        for (i = 0; i < track->unk1A; i++) {
            x = xPos;
            x1 = box->x1;
            x2 = box->x2;
            z1 = box->z1;
            z2 = box->z2;
            if (x <= x2 && x >= x1) {
                z = zPos;
                if (z <= z2 && z >= z1) {
                    y = yPos;
                    heightDiff = (box->y1 + box->y2) >> 1;
                    heightDiff -= y;
                    if (heightDiff < 0) {
                        heightDiff = -heightDiff;
                    }
                    if (heightDiff < minHeightDiff) {
                        minHeightDiff = heightDiff;
                        result = i;
                    }
                }
            }
            box++;
        }
    }
    return result;
}

s32 trackGetBlockList(s32 x, s32 z, s16 *blocks) {
    s32 i;
    s32 count;
    TrackBoundingBox *box;

    count = 0;
    for (i = 0; i < track->unk1A; i++) {
        box = &track->boundingBoxes[i];
        if (x < box->x2 + 4 && box->x1 - 4 < x && z < box->z2 + 4 && box->z1 - 4 < z) {
            *blocks = i;
            count++;
            blocks++;
        }
    }
    return count;
}

s32 trackGetCubeBlockList(s32 *blocks, s16 minX, s16 minY, s16 minZ, s16 maxX, s16 maxY, s16 maxZ) {
    s32 i;
    s32 count;
    TrackBoundingBox *box;

    minX -= 4;
    minY -= 4;
    minZ -= 4;
    maxX += 4;
    maxY += 4;
    maxZ += 4;
    for (i = 0, count = 0; i < track->unk1A; i++) {
        box = &track->boundingBoxes[i];
        if (box->x2 >= minX && maxX >= box->x1 && box->z2 >= minZ && maxZ >= box->z1 && box->y2 >= minY &&
            maxY >= box->y1) {
            *blocks = i;
            count++;
            blocks++;
        }
    }
    return count;
}

TrackBoundingBox *trackBlockDim(s32 segmentIndex) {
    if (segmentIndex < 0 || track->unk1A < segmentIndex) {
        return NULL;
    }
    return &track->boundingBoxes[segmentIndex];
}

void trackUpdateViewPlanes(void) {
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
    f32 invLength;
    f32 w;
    s32 i;
    Matrix *mtx;
    TrackFrustumPlane *in;
    Vec4f *out;

    in = D_800A0CF4_A18F4;
    out = D_800F2FB8_B1798;
    mtx = camGetInvProjMtx();
    for (i = 0; i < 3; i++) {
        mathMtxXFMF(*mtx, in->points[0].x, in->points[0].y, in->points[0].z, &x1, &y1, &z1);
        mathMtxXFMF(*mtx, in->points[1].x, in->points[1].y, in->points[1].z, &x2, &y2, &z2);
        mathMtxXFMF(*mtx, in->points[2].x, in->points[2].y, in->points[2].z, &x3, &y3, &z3);
        nx = ((z2 - z3) * y1) + (y2 * (z3 - z1)) + (y3 * (z1 - z2));
        ny = ((x2 - x3) * z1) + (z2 * (x3 - x1)) + (z3 * (x1 - x2));
        nz = ((y2 - y3) * x1) + (x2 * (y3 - y1)) + (x3 * (y1 - y2));
        invLength = 1.0f / sqrtf((nx * nx) + (ny * ny) + (nz * nz));
        if (invLength > 0.0f) {
            nx *= invLength;
            ny *= invLength;
            nz *= invLength;
        }
        w = -((x1 * nx) + (y1 * ny) + (z1 * nz));
        out->x = nx;
        out->y = ny;
        out->z = nz;
        out->w = w;
        in++;
        out++;
    }
}

// should_segment_be_visible in DKR
s32 trackIsBoxInView(TrackBoundingBox *box) {
    f32 centerX;
    f32 centerY;
    f32 centerZ;
    UNUSED s32 pad[7];
    s64 distance;
    s32 i;
    s32 j;
    s32 visible;
    f32 x;
    f32 y;
    f32 z;
    f32 w;

    for (j = 0; j < 3; j++) {
        x = D_800F2FB8_B1798[j].x;
        y = D_800F2FB8_B1798[j].y;
        z = D_800F2FB8_B1798[j].z;
        w = D_800F2FB8_B1798[j].w;
        for (i = 0, visible = FALSE; i < 8 && !visible; i++) {
            if (i & 1) {
                distance = box->x1 * x;
            } else {
                distance = box->x2 * x;
            }
            if (i & 2) {
                distance += box->y1 * y;
            } else {
                distance += box->y2 * y;
            }
            if (i & 4) {
                distance += box->z1 * z;
            } else {
                distance += box->z2 * z;
            }
            distance += w;
            if (distance > 0) {
                visible = TRUE;
            }
        }
        if (i == 8 && !visible) {
            return FALSE;
        }
    }
    centerX = (box->x2 + box->x1) >> 1;
    centerY = (box->y2 + box->y1) >> 1;
    centerZ = (box->z2 + box->z1) >> 1;
    D_800F31D8_B19B8 = camDistance(centerX, centerY, centerZ);
    if (D_800F31D8_B19B8 < 1000.0f) {
        D_800F2F8C_B176C = 1;
    } else {
        D_800F2F8C_B176C = 0;
    }
    return TRUE;
}

s32 trackGetPlayerOpacity(TrackObject *obj) {
    s32 opacity;
    TrackPlayer *player;

    opacity = 255;
    player = obj->unk68;
    if (player->unk5C0 == 0) {
        if (player->unk568 == 10) {
            opacity = 255 - (player->unk19C << 1);
        } else if (camGetNo() == player->playerIndex) {
            opacity = 255 - (player->unk19C << 2);
            if (multiPlayerGame) {
                opacity -= player->unk19C;
            }
            if (opacity < 0) {
                opacity = 0;
            }
        }
    }
    return opacity;
}

// check_if_in_draw_range in DKR
s32 trackUpdateObjectVisibility(TrackObject *obj) {
    s32 i;
    s32 visible;
    TrackSquaddie *squaddie;
    s32 fade;
    f32 distance;
    f32 maxDistance;
    UNUSED s32 pad[2];
    f32 nx;
    f32 ny;
    f32 nz;
    f32 w;
    UNUSED f32 x;
    f32 y;
    f32 z;
    f32 temp;
    f32 radius;

    visible = TRUE;
    switch (obj->behaviorId) {
        case 2:
            squaddie = obj->unk68;
            obj->opacity = squaddie->opacity;
            if (squaddie->unk24 != NULL) {
                fade = trackGetPlayerOpacity(squaddie->unk24);
                if (fade != 255) {
                    obj->opacity = (obj->opacity * fade) >> 8;
                }
            }
            break;
        case 1:
            obj->opacity = trackGetPlayerOpacity(obj);
            break;
        case 38:
            squaddie = obj->unk68;
            obj->opacity = ((u8 *) squaddie)[8];
            break;
        case 24:
            obj->opacity = 255 - ((u8 *) obj->unk68)[0x55];
            break;
        case 43:
        case 61:
        case 80:
        case 81:
            obj->opacity = obj->unk8C & 0xFF;
            break;
        case 66:
            obj->opacity = ammoPickupGetFade(obj, camGetNo());
            break;
        case 85:
        case 86:
            obj->opacity = obj->unk8C & 0xFF;
            break;
        case 94:
            obj->opacity = obj->unk8C;
            break;
        case 84:
        case 168:
            obj->opacity = ((u8 *) obj->unk68)[7];
            break;
        case 102:
        case 103:
            obj->opacity = obj->unk8C & 0xFF;
            break;
        case 110:
            if (obj->unk8C >= 255) {
                obj->opacity = 255;
            } else {
                obj->opacity = obj->unk8C;
            }
            break;
        case 122:
        case 123:
        case 126:
        case 134:
        case 166:
        case 167:
            obj->opacity = obj->unk8C;
            break;
        default:
            obj->opacity = 255;
            break;
        case 36:
        case 46:
        case 47:
        case 48:
        case 49:
        case 51:
        case 64:
        case 82:
        case 113:
        case 139:
        case 161:
        case 171:
            break;
    }
    if (obj->opacity == 0) {
        return FALSE;
    }
    i = obj->header->drawDistance;
    if (i) {
        distance = camDistance(obj->trans.position.x, obj->trans.position.y, obj->trans.position.z);
        maxDistance = i;
        if (maxDistance < distance) {
            visible = FALSE;
        } else {
            temp = maxDistance - distance;
            maxDistance *= 0.3f;
            if (temp < maxDistance) {
                obj->opacity = (s32) (obj->opacity * (temp / maxDistance));
            }
        }
    }
    for (i = 0; i < 3 && visible; i++) {
        nx = D_800F2FB8_B1798[i].x;
        ny = D_800F2FB8_B1798[i].y;
        nz = D_800F2FB8_B1798[i].z;
        w = D_800F2FB8_B1798[i].w;
        y = obj->trans.position.y;
        z = obj->trans.position.z;
        radius = obj->unk34;
        temp = (obj->trans.position.x * nx) + (ny * y) + (nz * z) + w + radius;
        if (temp < 0.0f) {
            visible = FALSE;
        }
    }
    return visible;
}

s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result) {
    s32 hit;
    s32 found;
    s32 tries;

    if (surface & 0x10) {
        trackPolyEdgeBuffer();
        hitPolyEdgeBuffer();
    }
    result->unk0 = 0;
    result->hitFlags = 0;
    result->normal.x = 0.0f;
    result->normal.y = 0.0f;
    result->normal.z = 0.0f;
    result->edgeNormal.x = 0.0f;
    result->edgeNormal.y = 0.0f;
    result->edgeNormal.z = 0.0f;
    result->distanceSquared = 1024000000.0f;
    result->surfaceType = 0;
    result->batchFlags = 0;
    result->unk26 = 0;
    result->unk27 = 0;
    found = FALSE;
    tries = 0;
    if (!(surface & 0x40)) {
        do {
            hit = FALSE;
            if (hitPolyPlaneTest(obj, start, end, result, radius, surface, radius)) {
                hit = TRUE;
                found = TRUE;
            }
            if (trackPolyPlaneTest(start, end, result, radius, surface, radius)) {
                hit = TRUE;
                found = TRUE;
            }
            if (surface & 0x10) {
                if (hitPolyEdgeTest(start, end, result, radius, surface)) {
                    hit = TRUE;
                    found = TRUE;
                }
                if (trackPolyEdgeTest(start, end, result, radius, surface)) {
                    hit = TRUE;
                    found = TRUE;
                }
            }
            if (hit) {
                tries++;
                if (tries > 5) {
                    end->x = start->x;
                    end->y = start->y;
                    end->z = start->z;
                    result->hitFlags = 0;
                    hit = FALSE;
                    found = FALSE;
                }
            }
        } while (hit && !(surface & 0x40));
    }
    return found;
}

s32 trackGetPlayerIntersect(Object *obj, Vec3f *delta, f32 *starts, f32 *ends, f32 *radii, f32 *offsets,
                            u16 *surfaces, TrackIntersect *results, s32 count, s32 *arg9, Vec3f *normalSum) {
    f32 radius;
    s32 hits;
    s32 bit;
    s32 j;
    s32 k;
    s32 hit;
    s32 pointTries;
    u16 surface;
    s32 i;
    s32 wall;
    s32 floor;
    s32 flags;
    f32 *start;
    s32 tries;
    s32 nearest;
    s32 stop;
    f32 *end;
    TrackIntersect *result;
    f32 *startPos;
    f32 *endPos;

    normalSum->x = 0.0f;
    normalSum->y = 0.0f;
    normalSum->z = 0.0f;
    *arg9 = -1;
    for (j = 0; j < count; j++) {
        result = &results[j];
        result->unk0 = 0;
        result->hitFlags = 0;
        result->normal.x = 0.0f;
        result->normal.y = 0.0f;
        result->normal.z = 0.0f;
        result->edgeNormal.x = 0.0f;
        result->edgeNormal.y = 0.0f;
        result->edgeNormal.z = 0.0f;
        result->distanceSquared = 1024000000.0f;
        result->surfaceType = 0;
        result->batchFlags = 0;
        result->unk26 = 0;
        result->unk27 = 0;
    }
    trackPolyEdgeBuffer();
    hitPolyEdgeBuffer();
    flags = 0;
    tries = 0;
    stop = FALSE;
    do {
        i = 0;
        hits = 0;
        bit = 1;
        do {
            radius = radii[i];
            surface = surfaces[i];
            pointTries = 0;
            j = i + i + i;
            result = &results[i];
            startPos = &starts[j];
            hit = TRUE;
            while (hit && !(surface & 0x40)) {
                hit = FALSE;
                endPos = &ends[j];
                if (hitPolyPlaneTest(obj, (Vec3f *) startPos, (Vec3f *) endPos, result, radius, surface, 0.0f)) {
                    normalSum->x += result->edgeNormal.x;
                    normalSum->y += result->edgeNormal.y;
                    normalSum->z += result->edgeNormal.z;
                    hits |= bit;
                    hit = TRUE;
                }
                if (trackPolyPlaneTest((Vec3f *) startPos, (Vec3f *) endPos, result, radius, surface, 0.0f)) {
                    normalSum->x += result->edgeNormal.x;
                    normalSum->y += result->edgeNormal.y;
                    normalSum->z += result->edgeNormal.z;
                    hits |= bit;
                    hit = TRUE;
                }
                if (hitPolyEdgeTest((Vec3f *) startPos, (Vec3f *) endPos, result, radius, surface)) {
                    normalSum->x += result->edgeNormal.x;
                    normalSum->y += result->edgeNormal.y;
                    normalSum->z += result->edgeNormal.z;
                    hits |= bit;
                    hit = TRUE;
                }
                if (trackPolyEdgeTest((Vec3f *) startPos, (Vec3f *) endPos, result, radius, surface)) {
                    normalSum->x += result->edgeNormal.x;
                    normalSum->y += result->edgeNormal.y;
                    normalSum->z += result->edgeNormal.z;
                    hits |= bit;
                    hit = TRUE;
                }
                if (hit) {
                    if (result->surfaceType == 3) {
                        *arg9 = i;
                    }
                    pointTries++;
                    if (pointTries > 10) {
                        endPos[0] = startPos[0];
                        endPos[1] = startPos[1];
                        endPos[2] = startPos[2];
                        hit = FALSE;
                        result->distanceSquared = 0.0f;
                        result->hitFlags |= 0x80;
                    } else if ((result->hitFlags & 0x12) && (result->hitFlags & 0x48)) {
                        endPos[0] = startPos[0];
                        endPos[1] = startPos[1];
                        endPos[2] = startPos[2];
                        hit = FALSE;
                        result->distanceSquared = 0.0f;
                    }
                }
            }
            bit <<= 1;
            i++;
        } while (i < count);
        j = hits;
        if (j && offsets != NULL) {
            radius = 1024000000.0f;
            bit = 1;
            for (j = 0; j < count; j++) {
                if (hits & bit) {
                    if ((results + j)->distanceSquared < radius) {
                        nearest = j;
                        radius = (results + j)->distanceSquared;
                    }
                }
                bit <<= 1;
            }
            result = &results[nearest];
            result->hitFlags |= 1;
            k = nearest + nearest + nearest;
            end = (f32 *) ((u8 *) ends + k * sizeof(f32));
            start = &offsets[k];
            delta->x = end[0] - start[0];
            delta->y = end[1] - start[1];
            delta->z = end[2] - start[2];
            start = offsets;
            end = ends;
            for (j = 0; j < count; j++) {
                end[0] = start[0] + delta->x;
                end[1] = start[1] + delta->y;
                end[2] = start[2] + delta->z;
                end += 3;
                start += 3;
            }
        }
        flags |= hits;
        tries++;
        if (tries > 10) {
            end = ends;
            start = starts;
            for (j = 0; j < count; j++) {
                end[0] = start[0];
                end[1] = start[1];
                end[2] = start[2];
                end += 3;
                start += 3;
            }
            hits = 0;
            flags |= 0xFFFF0000;
        } else {
            wall = FALSE;
            floor = FALSE;
            for (j = 0; j < count; j++) {
                if (results[j].hitFlags & 0x48) {
                    wall = TRUE;
                }
                if (results[j].hitFlags & 0x12) {
                    floor = TRUE;
                }
            }
            if (wall && floor) {
                end = ends;
                start = starts;
                for (j = 0; j < count; j++) {
                    if (results[j].hitFlags) {
                        results[j].hitFlags |= 1;
                    }
                    end[0] = start[0];
                    end[1] = start[1];
                    end[2] = start[2];
                    end += 3;
                    start += 3;
                }
                stop = TRUE;
                flags |= 0x11110000;
            }
        }
    } while (hits && !stop);
    return flags;
}

s32 trackPolyPlaneTest(Vec3f *start, Vec3f *end, TrackIntersect *result, f32 radius, u16 surface, f32 arg5) {
    s32 i;
    Track_Unk4 *segment;
    TrackFacet *facet;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 endDistance;
    f32 startDistance;
    f32 t;
    f32 px;
    f32 py;
    f32 pz;
    f32 edgeA;
    f32 edgeB;
    f32 edgeC;
    f32 edgeD;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    s32 found;
    s32 j;
    s32 inside;
    s32 entry;
    s32 inverted;
    Vec4f *planes;
    Vec4f *plane;
    s16 angle;

    found = FALSE;
    for (i = 0; i < PLno; i++) {
        entry = PLlist[i];
        if (entry > 0) {
            segment = (Track_Unk4 *) (entry | 0x80000000);
        } else {
            facet = (TrackFacet *) entry;
            planes = segment->planes;
            plane = planes;
            plane += facet->basePlane;
            a = plane->x;
            b = plane->y;
            c = plane->z;
            d = plane->w;
            d -= radius;
            endDistance = (a * end->f[0]) + (b * end->f[1]) + (c * end->f[2]) + d;
            if (endDistance < 0.0f) {
                startDistance = (a * start->f[0]) + (b * start->f[1]) + (c * start->f[2]) + d;
                if (startDistance >= 0.0f) {
                    t = startDistance / (startDistance - endDistance);
                    px = end->f[0] - start->f[0];
                    py = end->f[1] - start->f[1];
                    pz = end->f[2] - start->f[2];
                    dx = px * t;
                    dy = py * t;
                    dz = pz * t;
                    px = start->f[0] + dx - (radius * a);
                    py = start->f[1] + dy - (radius * b);
                    pz = start->f[2] + dz - (radius * c);
                    inside = TRUE;
                    for (j = 0; j < 3 && inside; j++) {
                        plane = planes;
                        entry = facet->edgePlanes[j];
                        inverted = entry & 0x8000;
                        plane += facet->edgePlanes[j] ^ inverted;
                        edgeA = plane->x;
                        edgeB = plane->y;
                        edgeC = plane->z;
                        edgeD = plane->w;
                        distance = (edgeA * px) + (edgeB * py) + (edgeC * pz) + edgeD;
                        if (inverted) {
                            distance = -distance;
                        }
                        if (distance > arg5) {
                            inside = FALSE;
                        }
                    }
                    if (inside) {
                        found = TRUE;
                        result->distanceSquared = (dx * dx) + (dy * dy) + (dz * dz);
                        if (surface & 0x81) {
                            if (surface & 1) {
                                radius += 0.01f;
                                end->f[0] = (radius * a) + px;
                                end->f[1] = (radius * b) + py;
                                end->f[2] = (radius * c) + pz;
                            } else {
                                endDistance = 0.01f - endDistance;
                                end->f[0] += endDistance * a;
                                end->f[1] += endDistance * b;
                                end->f[2] += endDistance * c;
                            }
                            result->normal.x = a;
                            result->normal.y = b;
                            result->normal.z = c;
                            if (b >= 0.707f) {
                                result->hitFlags |= 2;
                            } else if (b <= -0.866f) {
                                result->hitFlags |= 8;
                            } else {
                                result->hitFlags |= 4;
                            }
                        } else if (b >= 0.707f) {
                            end->f[1] = (-((a * end->f[0]) + (c * end->f[2]) + d) / b) + 0.01f;
                            result->normal.x = a;
                            result->normal.y = b;
                            result->normal.z = c;
                            result->hitFlags |= 2;
                        } else if (b <= -0.866f) {
                            endDistance = 0.01f - endDistance;
                            end->f[0] += endDistance * a;
                            end->f[1] += endDistance * b;
                            end->f[2] += endDistance * c;
                            result->hitFlags |= 8;
                        } else {
                            startDistance = -endDistance;
                            px = end->f[0] + (startDistance * a);
                            py = end->f[1] + (startDistance * b);
                            pz = end->f[2] + (startDistance * c);
                            dx = end->f[0] - px;
                            dy = end->f[1] - py;
                            dz = end->f[2] - pz;
                            angle = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
                            t = Cosf(angle);
                            if (t != 0.0f) {
                                endDistance = (startDistance + 0.01f) / t;
                                t = sqrtf((a * a) + (c * c));
                                end->f[0] += endDistance * (a / t);
                                end->f[2] += endDistance * (c / t);
                            } else {
                                end->f[0] = px;
                                end->f[1] = py;
                                end->f[2] = pz;
                            }
                            result->hitFlags |= 4;
                        }
                        result->edgeNormal.x = a;
                        result->edgeNormal.y = b;
                        result->edgeNormal.z = c;
                        result->surfaceType = track->unk0[segment->batches[PLgrps[i]].unk0].surfaceType;
                        result->batchFlags = segment->batches[PLgrps[i]].unkC;
                        i = PLno;
                    }
                }
            }
        }
    }
    return found;
}

s32 trackPolyEdgeTest(Vec3f *start, Vec3f *end, TrackIntersect *result, f32 radius, u16 surface) {
    s32 i;
    s32 found;
    f32 tNear;
    f32 tFar;
    Vec3f dir;
    f32 length;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
    f32 distance;
    f32 t;
    f32 qx;
    f32 qy;
    f32 qz;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 px;
    f32 py;
    f32 pz;
    TrackEdge *edge;
    Track_Unk4 *segment;
    s16 angle;

    dx = end->f[0] - start->x;
    dy = end->f[1] - start->y;
    dz = end->f[2] - start->z;
    length = (dx * dx) + (dy * dy) + (dz * dz);
    if (length > 0.0f) {
        length = sqrtf(length);
        dir.x = dx / length;
        dir.y = dy / length;
        dir.z = dz / length;
    } else {
        return FALSE;
    }
    found = FALSE;
    for (i = 0; i < D_800F33B4_B1B94; i++) {
        edge = &trackEdges[i];
        if (trackCylinderIntersect(start, &dir, &edge->start, &edge->dir, radius, &tNear, &tFar) && tNear >= 0.0f &&
            tNear <= length) {
            px = (dir.x * tNear) + start->x;
            py = (dir.y * tNear) + start->y;
            pz = (dir.z * tNear) + start->z;
            d = px - edge->start.x;
            dy = py - edge->start.y;
            dz = pz - edge->start.z;
            t = ((d * edge->dir.f[0]) + (dy * edge->dir.f[1]) + (dz * edge->dir.f[2])) /
                ((edge->dir.f[0] * edge->dir.f[0]) + (edge->dir.f[1] * edge->dir.f[1]) + (edge->dir.f[2] * edge->dir.f[2]));
            if (t >= 0.0f && t <= edge->length) {
                found = TRUE;
                dx = (edge->dir.f[0] * t) + edge->start.x;
                dy = (edge->dir.f[1] * t) + edge->start.y;
                dz = (edge->dir.f[2] * t) + edge->start.z;
                nx = px - dx;
                ny = py - dy;
                nz = pz - dz;
            }
        }
        if (!found) {
            if (trackSphereIntersect(start, &dir, &edge->start, radius, &tNear, &tFar) && tNear >= 0.0f &&
                tNear <= length) {
                found = TRUE;
                px = (dir.x * tNear) + start->x;
                py = (dir.y * tNear) + start->y;
                pz = (dir.z * tNear) + start->z;
                nx = px - edge->start.x;
                ny = py - edge->start.y;
                nz = pz - edge->start.z;
            }
        }
        if (!found) {
            if (trackSphereIntersect(start, &dir, &edge->end, radius, &tNear, &tFar) && tNear >= 0.0f &&
                tNear <= length) {
                found = TRUE;
                px = (dir.x * tNear) + start->x;
                py = (dir.y * tNear) + start->y;
                pz = (dir.z * tNear) + start->z;
                nx = px - edge->end.f[0];
                ny = py - edge->end.f[1];
                nz = pz - edge->end.f[2];
            }
        }
        if (found) {
            nx /= radius;
            ny /= radius;
            nz /= radius;
            d = -((px * nx) + (py * ny) + (pz * nz));
            distance = (nx * end->f[0]) + (ny * end->f[1]) + (nz * end->f[2]) + d;
            if (surface & 0x81) {
                if (surface & 1) {
                    end->f[0] = px;
                    end->f[1] = py;
                    end->f[2] = pz;
                } else {
                    distance = 0.01f - distance;
                    end->f[0] += distance * nx;
                    end->f[1] += distance * ny;
                    end->f[2] += distance * nz;
                }
                result->normal.x = nx;
                result->normal.y = ny;
                result->normal.z = nz;
                if (ny >= 0.707f) {
                    result->hitFlags |= 2;
                } else if (ny <= -0.866f) {
                    result->hitFlags |= 8;
                } else {
                    result->hitFlags |= 4;
                }
            } else if (ny >= 0.707f) {
                end->f[1] = (-((nx * end->f[0]) + (nz * end->f[2]) + d) / ny) + 0.01f;
                result->normal.x = nx;
                result->normal.y = ny;
                result->normal.z = nz;
                result->hitFlags |= 2;
            } else if (ny <= -0.866f) {
                distance = 0.01f - distance;
                end->f[0] += distance * nx;
                end->f[1] += distance * ny;
                end->f[2] += distance * nz;
                result->hitFlags |= 8;
            } else {
                t = -distance;
                qx = end->f[0] + (t * nx);
                qy = end->f[1] + (t * ny);
                qz = end->f[2] + (t * nz);
                dx = end->f[0] - qx;
                dy = end->f[1] - qy;
                dz = end->f[2] - qz;
                angle = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
                d = Cosf(angle);
                if (d != 0.0f) {
                    distance = (t + 0.01f) / d;
                    d = sqrtf((nx * nx) + (nz * nz));
                    px = nx / d;
                    pz = nz / d;
                    end->f[0] += distance * px;
                    end->f[2] += distance * pz;
                } else {
                    end->f[0] = qx;
                    end->f[1] = qy;
                    end->f[2] = qz;
                }
                result->hitFlags |= 4;
            }
            result->distanceSquared = tNear * tNear;
            result->edgeNormal.x = nx;
            result->edgeNormal.y = ny;
            result->edgeNormal.z = nz;
            segment = edge->segment;
            result->surfaceType = track->unk0[segment->batches[edge->batchIndex].unk0].surfaceType;
            result->batchFlags = segment->batches[edge->batchIndex].unkC;
            result->unk26 = edge->unk2E;
            i = D_800F33B4_B1B94;
        }
    }
    return found;
}

// Graphics Gems IV, "Intersecting a ray with a cylinder"
s32 trackCylinderIntersect(Vec3f *pos, Vec3f *dir, Vec3f *base, Vec3f *axis, f32 radius, f32 *tNear, f32 *tFar) {
    f32 length;
    f32 rc[3];
    f32 n[3];
    f32 o[3];
    f32 d;
    f32 t;
    f32 s;
    s32 hit;
    f32 denom;

    rc[0] = pos->f[0] - base->f[0];
    rc[1] = pos->f[1] - base->f[1];
    rc[2] = pos->f[2] - base->f[2];
    n[0] = (dir->f[1] * axis->f[2]) - (dir->f[2] * axis->f[1]);
    n[1] = (dir->f[2] * axis->f[0]) - (dir->f[0] * axis->f[2]);
    n[2] = (dir->f[0] * axis->f[1]) - (dir->f[1] * axis->f[0]);
    length = (n[0] * n[0]) + (n[1] * n[1]) + (n[2] * n[2]);
    if (length == 0.0f) {
        return FALSE;
    }
    length = sqrtf(length);
    n[0] /= length;
    n[1] /= length;
    n[2] /= length;
    d = (rc[0] * n[0]) + (rc[1] * n[1]) + (rc[2] * n[2]);
    if (d < 0.0f) {
        d = -d;
    }
    hit = d <= radius;
    if (hit) {
        o[0] = (rc[1] * axis->f[2]) - (rc[2] * axis->f[1]);
        o[1] = (rc[2] * axis->f[0]) - (rc[0] * axis->f[2]);
        o[2] = (rc[0] * axis->f[1]) - (rc[1] * axis->f[0]);
        denom = (o[0] * n[0]) + (o[1] * n[1]) + (o[2] * n[2]);
        t = -denom / length;
        o[0] = (n[1] * axis->f[2]) - (n[2] * axis->f[1]);
        o[1] = (n[2] * axis->f[0]) - (n[0] * axis->f[2]);
        o[2] = (n[0] * axis->f[1]) - (n[1] * axis->f[0]);
        length = sqrtf((o[0] * o[0]) + (o[1] * o[1]) + (o[2] * o[2]));
        o[0] /= length;
        o[1] /= length;
        o[2] /= length;
        denom = (dir->f[0] * o[0]) + (dir->f[1] * o[1]) + (dir->f[2] * o[2]);
        s = sqrtf((radius * radius) - (d * d)) / denom;
        if (s < 0.0f) {
            s = -s;
        }
        *tNear = t - s;
        *tFar = t + s;
    }
    return hit;
}

s32 trackSphereIntersect(Vec3f *pos, Vec3f *dir, Vec3f *center, f32 radius, f32 *tNear, f32 *tFar) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dot;
    f32 dotSquared;
    f32 c;
    f32 s;
    s32 hit;

    dx = pos->f[0] - center->f[0];
    dy = pos->f[1] - center->f[1];
    dz = pos->f[2] - center->f[2];
    dot = (dx * dir->f[0]) + (dy * dir->f[1]) + (dz * dir->f[2]);
    c = (dx * dx) + (dy * dy) + (dz * dz) - (radius * radius);
    dotSquared = dot * dot;
    hit = c <= dotSquared;
    if (hit) {
        s = sqrtf(dotSquared - c);
        *tNear = -dot - s;
        *tFar = -dot + s;
    }
    return hit;
}

void trackPolyEdgeBuffer(void) {
    s32 i;
    s32 j;
    Track_Unk4 *segment;
    s32 k;
    s32 mask;
    s32 polyIndex;
    s32 batchIndex;
    f32 dx;
    f32 dy;
    f32 dz;
    Triangle *triangle;
    Vertex *vertices;
    Vertex *v0;
    Vertex *v1;
    TrackEdge *edge;

    D_800F33B4_B1B94 = 0;
    for (i = 0; i < PLno; i++) {
        if (PLlist[i] > 0) {
            segment = (Track_Unk4 *) (PLlist[i] | 0x80000000);
        } else {
            batchIndex = PLgrps[i];
            polyIndex = PLpolys[i];
            triangle = &segment->triangles[polyIndex];
            vertices = segment->batches[batchIndex].verticesOffset + segment->vertices;
            for (j = 0; j < 3; j++) {
                mask = 1 << j;
                if (segment->edgeBits[polyIndex] & mask) {
                    edge = &trackEdges[D_800F33B4_B1B94];
                    k = j + 1;
                    if (k >= 3) {
                        k = 0;
                    }
                    v0 = &vertices[triangle->verticesArray[j + 1]];
                    v1 = &vertices[triangle->verticesArray[k + 1]];
                    edge->start.x = v0->x;
                    edge->start.y = v0->y;
                    edge->start.z = v0->z;
                    edge->end.x = v1->x;
                    edge->end.y = v1->y;
                    edge->end.z = v1->z;
                    dx = edge->end.x - edge->start.x;
                    dy = edge->end.y - edge->start.y;
                    dz = edge->end.z - edge->start.z;
                    edge->length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                    if (edge->length > 0.0f) {
                        edge->dir.x = dx / edge->length;
                        edge->dir.y = dy / edge->length;
                        edge->dir.z = dz / edge->length;
                        edge->segment = segment;
                        edge->batchIndex = PLgrps[i];
                        edge->unk2E = 0;
                        if (segment->triangles[polyIndex].flags & (mask << 2)) {
                            edge->unk2E = 1;
                        }
                        D_800F33B4_B1B94++;
                        if (D_800F33B4_B1B94 >= level->maxEdges) {
                            i = PLno;
                            j = 3;
                        }
                    }
                }
            }
        }
    }
}

// Finds the first polygon that the line from start to end crosses from front to back, then lets objects in front of it win.
s32 trackNearestIntersection(Object *obj, Vec3f *start, Vec3f *end, void *arg3, s32 ignoreFlags, s32 onlyFlags) {
    Track_Unk4 *segments[20];
    TrackBoundingBox *box;
    TrackFacet *facet;
    Vec4f *planes;
    Track_Unk4 *segment;
    Vec4f *hitPlane;
    f32 nearT[20];
    Vec3f hitPos;
    Vec3f min;
    Vec3f max;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 edgeA;
    f32 edgeB;
    f32 edgeC;
    f32 edgeD;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 tNear;
    f32 tFar;
    f32 t;
    f32 distance;
    f32 endDistance;
    f32 startDistance;
    s32 minX;
    s32 minY;
    s32 minZ;
    s32 maxX;
    s32 maxY;
    s32 maxZ;
    Vec4f *plane;
    s32 i;
    s32 count;
    s32 j;
    s32 k;
    s32 found;
    s32 temp;
    s32 lastTri;
    s32 flags;
    s32 batchNumber;
    s32 inside;
    s32 masksXZ[20];
    s32 maskXZ;
    s32 polyMask;
    s32 batchFlags;
    u8 masksY[20];
    u8 maskY;
    u8 polyMaskY;
    u8 surfaceType;

    count = 0;
    for (i = 0; i < track->unk1A; i++) {
        box = &track->boundingBoxes[i];
        min.x = box->x1;
        min.y = box->y1;
        min.z = box->z1;
        max.x = box->x2;
        max.y = box->y2;
        max.z = box->z2;
        x1 = start->f[0];
        y1 = start->f[1];
        z1 = start->f[2];
        x2 = end->f[0];
        y2 = end->f[1];
        z2 = end->f[2];
        if (trackClip3D(&x1, &y1, &z1, &x2, &y2, &z2, &min, &max, &tNear, &tFar)) {
            minX = x1;
            minY = y1;
            minZ = z1;
            maxX = x2;
            maxY = y2;
            maxZ = z2;
            if (maxX < minX) {
                inside = maxX;
                maxX = minX;
                minX = inside;
            }
            if (maxY < minY) {
                inside = maxY;
                maxY = minY;
                minY = inside;
            }
            if (maxZ < minZ) {
                inside = maxZ;
                maxZ = minZ;
                minZ = inside;
            }
            masksXZ[count] = getXZCompareMask(box, minX, minZ, maxX, maxZ);
            masksY[count] = getYCompareMask(box, minY, maxY);
            nearT[count] = tNear;
            segments[count] = &track->segments[i];
            inside = count;
            while (inside > 0 && nearT[inside] < nearT[inside - 1]) {
                tNear = nearT[inside];
                nearT[inside] = nearT[inside - 1];
                nearT[inside - 1] = tNear;
                segment = segments[inside];
                segments[inside] = segments[inside - 1];
                segments[inside - 1] = segment;
                maskXZ = masksXZ[inside];
                masksXZ[inside] = masksXZ[inside - 1];
                masksXZ[inside - 1] = maskXZ;
                maskY = masksY[inside];
                masksY[inside] = masksY[inside - 1];
                masksY[inside - 1] = maskY;
                inside--;
            }
            count++;
            if (count >= 20) {
                i = track->unk1A;
            }
        }
    }
    dx = end->f[0] - start->f[0];
    dy = end->f[1] - start->f[1];
    dz = end->f[2] - start->f[2];
    found = FALSE;
    tFar = 1.0f;
    hitPos.x = end->f[0];
    hitPos.y = end->f[1];
    hitPos.z = end->f[2];
    ignoreFlags |= 0xCE000880;
    for (i = 0; i < count && !found; i++) {
        segment = segments[i];
        maskXZ = masksXZ[i];
        maskY = masksY[i];
        planes = segment->planes;
        for (batchNumber = 0; batchNumber < segment->unk28; batchNumber++) {
            flags = segment->batches[batchNumber].unkC;
            temp = segment->batches[batchNumber].facesOffset;
            j = temp;
            lastTri = segment->batches[batchNumber + 1].facesOffset;
            if (flags & ignoreFlags) {
                j = lastTri;
            } else if (onlyFlags && !(flags & onlyFlags)) {
                j = lastTri;
            }
            for (k = j; k < lastTri; k++) {
                polyMask = segment->triangleMasksXZ[k] & maskXZ;
                polyMaskY = segment->triangleMasksY[k] & maskY;
                if ((polyMask & 0xFFFF) && (polyMask & 0xFFFF0000) && (polyMaskY & 0xFF)) {
                    facet = &segment->facets[k];
                    plane = planes;
                    plane += facet->basePlane;
                    a = plane->x;
                    b = plane->y;
                    c = plane->z;
                    d = plane->w;
                    endDistance = (a * end->f[0]) + (b * end->f[1]) + (c * end->f[2]) + d;
                    if (endDistance < 0.0f) {
                        startDistance = (a * start->f[0]) + (b * start->f[1]) + (c * start->f[2]) + d;
                        if (startDistance >= 0.0f) {
                            t = startDistance / (startDistance - endDistance);
                            x1 = start->f[0] + (dx * t);
                            y1 = start->f[1] + (dy * t);
                            z1 = start->f[2] + (dz * t);
                            inside = TRUE;
                            for (j = 0; j < 3 && inside; j++) {
                                // The top bit means that the plane's normal is inverted
                                temp = facet->edgePlanes[j];
                                plane = planes;
                                plane += temp ^ (facet->edgePlanes[j] & 0x8000);
                                edgeA = plane->x;
                                edgeB = plane->y;
                                edgeC = plane->z;
                                edgeD = plane->w;
                                distance = (edgeA * x1) + (edgeB * y1) + (edgeC * z1) + edgeD;
                                distance = (temp & 0x8000) ? -distance : distance;
                                if (distance > 0.0f) {
                                    inside = FALSE;
                                }
                            }
                            if (inside && t < tFar) {
                                tFar = t;
                                hitPos.x = x1;
                                hitPos.y = y1;
                                hitPos.z = z1;
                                batchFlags = segment->batches[batchNumber].unkC;
                                surfaceType = track->unk0[segment->batches[batchNumber].unk0].surfaceType;
                                hitPlane = &planes[facet->basePlane & 0xFFFF];
                                found = TRUE;
                            }
                        }
                    }
                }
            }
        }
    }
    if (onlyFlags == 0 && hitNearestIntersection(obj, start, &hitPos, arg3, ignoreFlags)) {
        found = TRUE;
    } else if (found) {
        ((TrackNearestResult *) arg3)->unk0 = 0;
        ((TrackNearestResult *) arg3)->pos.x = hitPos.x;
        ((TrackNearestResult *) arg3)->pos.y = hitPos.y;
        ((TrackNearestResult *) arg3)->pos.z = hitPos.z;
        ((TrackNearestResult *) arg3)->plane.x = hitPlane->x;
        ((TrackNearestResult *) arg3)->plane.y = hitPlane->y;
        ((TrackNearestResult *) arg3)->plane.z = hitPlane->z;
        ((TrackNearestResult *) arg3)->plane.w = hitPlane->w;
        dx *= tFar;
        dy *= tFar;
        dz *= tFar;
        ((TrackNearestResult *) arg3)->distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        ((TrackNearestResult *) arg3)->batchFlags = batchFlags;
        ((TrackNearestResult *) arg3)->surfaceType = surfaceType;
    } else {
        ((TrackNearestResult *) arg3)->distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    }
    return found;
}

// Liang-Barsky line clipping
s32 trackClip3D(f32 *x1, f32 *y1, f32 *z1, f32 *x2, f32 *y2, f32 *z2, Vec3f *min, Vec3f *max, f32 *tNear, f32 *tFar) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 tE;
    f32 tL;
    s32 visible;

    dx = *x2 - *x1;
    dy = *y2 - *y1;
    dz = *z2 - *z1;
    visible = FALSE;
    if (dx == 0.0f && dy == 0.0f && dz == 0.0f && *x1 >= min->x && *x1 <= max->x && *y1 >= min->y && *y1 <= max->y &&
        *z1 >= min->z && *z1 <= max->z) {
        visible = TRUE;
        *tNear = 0.0f;
        *tFar = 0.0f;
    } else {
        tE = 0.0f;
        tL = 1.0f;
        if (trackClipLineRange(dx, min->x - *x1, &tE, &tL)) {
            if (trackClipLineRange(-dx, *x1 - max->x, &tE, &tL)) {
                if (trackClipLineRange(dy, min->y - *y1, &tE, &tL)) {
                    if (trackClipLineRange(-dy, *y1 - max->y, &tE, &tL)) {
                        if (trackClipLineRange(dz, min->z - *z1, &tE, &tL)) {
                            if (trackClipLineRange(-dz, *z1 - max->z, &tE, &tL)) {
                                visible = TRUE;
                                if (tL < 1.0f) {
                                    *x2 = *x1 + (tL * dx);
                                    *y2 = *y1 + (tL * dy);
                                    *z2 = *z1 + (tL * dz);
                                }
                                *tFar = tL;
                                if (tE > 0.0f) {
                                    *x1 += tE * dx;
                                    *y1 += tE * dy;
                                    *z1 += tE * dz;
                                }
                                *tNear = tE;
                            }
                        }
                    }
                }
            }
        }
    }
    return visible;
}

s32 trackClipLineRange(f32 denom, f32 num, f32 *tNear, f32 *tFar) {
    f32 t;

    if (denom > 0.0f) {
        t = num / denom;
        if (t > *tFar) {
            return FALSE;
        } else if (t > *tNear) {
            *tNear = t;
        }
    } else if (denom < 0.0f) {
        t = num / denom;
        if (t < *tNear) {
            return FALSE;
        } else if (t < *tFar) {
            *tFar = t;
        }
    } else if (num > 0.0f) {
        return FALSE;
    }
    return TRUE;
}

s32 trackPolyHeight(f32 xPos, f32 zPos, f32 *yOut, s32 flags) {
    s32 x;
    s32 z;
    s32 numBlocks;
    s32 mask;
    s32 batchNumber;
    s32 i;
    u32 polyMask;
    s32 batchFlags;
    s32 blockNumber;
    s16 blocks[32];
    Track_Unk4 *segment;
    Track_Unk4_UnkC *batch;
    Triangle *tri;
    Vertex *vertices;
    Vertex *v0;
    Vertex *v1;
    Vertex *v2;

    x = xPos;
    z = zPos;
    numBlocks = trackGetBlockList(x, z, blocks);
    *yOut = -32768.0f;
    blockNumber = 0;
    while (blockNumber < numBlocks) {
        mask = getXZCompareMask(&track->boundingBoxes[blocks[blockNumber]], x, z, x, z);
        segment = &track->segments[blocks[blockNumber++]];
        batch = segment->batches;
        for (batchNumber = 0; batchNumber < segment->unk28; batchNumber++) {
            batchFlags = batch->unkC;
            if (batchFlags & flags) {
                tri = &segment->triangles[batch->facesOffset];
                vertices = &segment->vertices[batch->verticesOffset];
                for (i = batch[0].facesOffset; i < batch[1].facesOffset; i++) {
                    polyMask = segment->triangleMasksXZ[i] & mask;
                    if ((polyMask >> 16) && (polyMask & 0xFFFF)) {
                        v0 = &vertices[tri->vi0];
                        v1 = &vertices[tri->vi1];
                        v2 = &vertices[tri->vi2];
                        if (mathXZInTri(x, z, v0, v1, v2)) {
                            *yOut = v0->y;
                            return batchFlags;
                        }
                    }
                    tri++;
                }
            }
            batch++;
        }
    }
    return 0;
}

s32 trackGetLedgeCrossed(Vec3f *start, Vec3f *end, TrackLedge *ledge) {
    Track_Unk4 *segment;
    s32 i;
    s32 j;
    s32 k;
    s32 found;
    f32 normal[3];
    f32 dir[3];
    f32 temp[3];
    f32 v0[3];
    f32 v1[3];
    f32 edge[3];
    s32 side;
    s32 polyIndex;
    s32 batchIndex;
    u8 ledgeBits;
    f32 dot;
    f32 t;
    Triangle *triangle;
    Vertex *vertices;
    s16 *vertex0;
    s16 *vertex1;

    dir[0] = end->f[0] - start->f[0];
    dir[1] = end->f[1] - start->f[1];
    dir[2] = end->f[2] - start->f[2];
    found = 0;
    for (i = 0; i < PLno && !found; i++) {
        if (PLlist[i] > 0) {
            segment = (Track_Unk4 *) (PLlist[i] | 0x80000000);
        } else {
            batchIndex = PLgrps[i];
            polyIndex = PLpolys[i];
            triangle = &segment->triangles[polyIndex];
            vertices = segment->batches[batchIndex].verticesOffset + segment->vertices;
            ledgeBits = segment->edgeBits[polyIndex];
            ledgeBits >>= 3;
            if (ledgeBits & 7) {
                for (j = 0; j < 3; j++) {
                    if (ledgeBits & (1 << j)) {
                        k = j + 1;
                        if (k >= 3) {
                            k = 0;
                        }
                        vertex0 = (s16 *) &vertices[triangle->verticesArray[j + 1]];
                        vertex1 = (s16 *) &vertices[triangle->verticesArray[k + 1]];
                        v0[0] = vertex0[0];
                        v0[1] = vertex0[1];
                        v0[2] = vertex0[2];
                        v1[0] = vertex1[0];
                        v1[1] = vertex1[1];
                        v1[2] = vertex1[2];
                        temp[0] = 0.0f;
                        temp[1] = 10.0f;
                        temp[2] = 0.0f;
                        edge[0] = v1[0] - v0[0];
                        edge[1] = v1[1] - v0[1];
                        edge[2] = v1[2] - v0[2];
                        normal[0] = (temp[1] * edge[2]) - (temp[2] * edge[1]);
                        normal[1] = (temp[2] * edge[0]) - (temp[0] * edge[2]);
                        normal[2] = (temp[0] * edge[1]) - (temp[1] * edge[0]);
                        dot = (dir[0] * normal[0]) + (dir[1] * normal[1]) + (dir[2] * normal[2]);
                        if (dot != 0.0f) {
                            if (dot < 0.0f) {
                                side = -1;
                            } else {
                                side = 1;
                            }
                            temp[0] = (v0[0] - start->f[0]) * normal[0];
                            temp[1] = (v0[1] - start->f[1]) * normal[1];
                            temp[2] = (v0[2] - start->f[2]) * normal[2];
                            t = (temp[0] + temp[1] + temp[2]) / dot;
                            if (t >= 0.0f && t <= 1.0f) {
                                temp[0] = start->f[0] + (dir[0] * t);
                                temp[1] = start->f[1] + (dir[1] * t);
                                temp[2] = start->f[2] + (dir[2] * t);
                                dot = (edge[0] * edge[0]) + (edge[1] * edge[1]) + (edge[2] * edge[2]);
                                temp[0] = (temp[0] - v0[0]) * edge[0];
                                temp[1] = (temp[1] - v0[1]) * edge[1];
                                temp[2] = (temp[2] - v0[2]) * edge[2];
                                t = (temp[0] + temp[1] + temp[2]) / dot;
                                if (t >= 0.0f && t <= 1.0f) {
                                    found = side;
                                    ledge->start.f[0] = v0[0];
                                    ledge->start.f[1] = v0[1];
                                    ledge->start.f[2] = v0[2];
                                    ledge->end.f[0] = v1[0];
                                    ledge->end.f[1] = v1[1];
                                    ledge->end.f[2] = v1[2];
                                    ledge->plane = (Vec4f *) &((f32 *) segment->planes)[segment->facets[polyIndex].basePlane << 2];
                                    ledge->position = t;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return found;
}

s32 trackGetAdjacentLedge(TrackLedge *ledge, TrackLedge *adjacent) {
    Track_Unk4 *segment;
    s32 i;
    s32 j;
    s32 k;
    s32 found;
    s32 start[3];
    s32 end[3];
    s32 polyIndex;
    s32 batchIndex;
    u8 ledgeBits;
    Triangle *triangle;
    Vertex *vertices;
    s16 *vertex0;
    s16 *vertex1;

    start[0] = ledge->start.f[0];
    start[1] = ledge->start.f[1];
    start[2] = ledge->start.f[2];
    end[0] = ledge->end.f[0];
    end[1] = ledge->end.f[1];
    end[2] = ledge->end.f[2];
    found = FALSE;
    for (i = 0; i < PLno && !found; i++) {
        if (PLlist[i] > 0) {
            segment = (Track_Unk4 *) (PLlist[i] | 0x80000000);
        } else {
            batchIndex = PLgrps[i];
            polyIndex = PLpolys[i];
            triangle = &segment->triangles[polyIndex];
            vertices = segment->batches[batchIndex].verticesOffset + segment->vertices;
            ledgeBits = segment->edgeBits[polyIndex];
            ledgeBits >>= 3;
            if (ledgeBits & 7) {
                for (j = 0; j < 3; j++) {
                    if (ledgeBits & (1 << j)) {
                        k = j + 1;
                        if (k >= 3) {
                            k = 0;
                        }
                        vertex0 = (s16 *) &vertices[triangle->verticesArray[j + 1]];
                        vertex1 = (s16 *) &vertices[triangle->verticesArray[k + 1]];
                        if (ledge->position < 0.5f) {
                            if (start[0] == vertex1[0] && start[1] == vertex1[1] && start[2] == vertex1[2]) {
                                found = TRUE;
                                adjacent->start.f[0] = vertex0[0];
                                adjacent->start.f[1] = vertex0[1];
                                adjacent->start.f[2] = vertex0[2];
                                adjacent->end.f[0] = vertex1[0];
                                adjacent->end.f[1] = vertex1[1];
                                adjacent->end.f[2] = vertex1[2];
                            }
                        } else {
                            if (end[0] == vertex0[0] && end[1] == vertex0[1] && end[2] == vertex0[2]) {
                                found = TRUE;
                                adjacent->start.f[0] = vertex0[0];
                                adjacent->start.f[1] = vertex0[1];
                                adjacent->start.f[2] = vertex0[2];
                                adjacent->end.f[0] = vertex1[0];
                                adjacent->end.f[1] = vertex1[1];
                                adjacent->end.f[2] = vertex1[2];
                            }
                        }
                    }
                }
            }
        }
    }
    return found;
}

s32 trackCylinderHeights(f32 x, f32 z, f32 minY, f32 maxY, f32 radius, s32 ignoreFlags, s32 ceilings,
                         TrackHeight ***heights) {
    TrackHeight *temp;
    TrackHeight **list;
    TrackHeight *entries;
    s32 planeIndex;
    s32 polyMask;
    s32 batchFlags;
    s32 firstTriangle;
    s32 lastTriangle;
    f32 x0;
    f32 z0;
    f32 x1;
    f32 z1;
    f32 x2;
    f32 z2;
    f32 y;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    Triangle *triangle;
    Vertex *v0;
    Vertex *v1;
    Vertex *v2;
    s32 vertexOffset;
    Track_Unk4 *segment;
    s32 inside;
    s32 radiusInt;
    s32 numBlocks;
    s32 i;
    s32 j;
    s32 k;
    s32 blocks[32];
    s32 xInt;
    s32 zInt;
    s32 count;
    s32 sorted;
    s32 mask;
    s16 min[3];
    s16 max[3];
    s8 surfaceType;

    if (heights != NULL) {
        *heights = NULL;
    }
    xInt = x;
    radiusInt = radius;
    zInt = z;
    min[0] = xInt - radiusInt;
    min[1] = minY;
    min[2] = zInt - radiusInt;
    max[0] = xInt + radiusInt;
    max[1] = maxY;
    max[2] = zInt + radiusInt;
    numBlocks = trackGetCubeBlockList(blocks, min[0], min[1], min[2], max[0], max[1], max[2]);
    if (numBlocks == 0 || numBlocks >= 8) {
        return 0;
    }
    count = 0;
    for (i = 0; i < numBlocks; i++) {
        segment = &track->segments[blocks[i]];
        mask = getXZCompareMask(&track->boundingBoxes[blocks[i]], min[0], min[2], max[0], max[2]);
        for (j = 0; j < segment->unk28; j++) {
            firstTriangle = segment->batches[j].facesOffset;
            vertexOffset = segment->batches[j].verticesOffset;
            lastTriangle = segment->batches[j + 1].facesOffset;
            batchFlags = segment->batches[j].unkC;
            if (batchFlags & 0x2000) {
                surfaceType = 2;
            } else {
                surfaceType = track->unk0[segment->batches[j].unk0].surfaceType;
            }
            if (batchFlags & ignoreFlags) {
                firstTriangle = lastTriangle;
            }
            for (k = firstTriangle; k < lastTriangle; k++) {
                polyMask = segment->triangleMasksXZ[k] & mask;
                planeIndex = segment->facets[k].basePlane << 2;
                b = ((f32 *) segment->planes)[planeIndex + 1];
                if (((u32) polyMask >> 16) && (polyMask & 0xFFFF) && ((!ceilings && b > 0.0f) || (ceilings && b < 0.0f))) {
                    triangle = &segment->triangles[k];
                    v0 = triangle->vi0 + vertexOffset + segment->vertices;
                    v1 = triangle->vi1 + vertexOffset + segment->vertices;
                    v2 = triangle->vi2 + vertexOffset + segment->vertices;
                    if (!(v0->y < min[1] && v1->y < min[1] && v2->y < min[1]) && !(v0->y > max[1] && v1->y > max[1] && v2->y > max[1])) {
                        if (ceilings) {
                            inside = mathXZInTri(xInt, zInt, v2, v1, v0);
                        } else {
                            inside = mathXZInTri(xInt, zInt, v0, v1, v2);
                        }
                        if (!inside) {
                            x0 = v0->x;
                            z0 = v0->z;
                            x1 = v1->x;
                            z1 = v1->z;
                            x2 = v2->x;
                            z2 = v2->z;
                            if (trackIsPointNearEdgeXZ(x, z, x0, z0, x1, z1, radius * radius)) {
                                inside = TRUE;
                            } else if (trackIsPointNearEdgeXZ(x, z, x1, z1, x2, z2, radius * radius)) {
                                inside = TRUE;
                            } else if (trackIsPointNearEdgeXZ(x, z, x2, z2, x0, z0, radius * radius)) {
                                inside = TRUE;
                            }
                        }
                        if (inside) {
                            a = ((f32 *) segment->planes)[planeIndex];
                            c = ((f32 *) segment->planes)[planeIndex + 2];
                            d = ((f32 *) segment->planes)[planeIndex + 3];
                            if (heights != NULL) {
                                D_800F2FE8_B17C8[count].y = -(((a * x) + (c * z) + d) / b);
                                D_800F2FE8_B17C8[count].batchFlags = segment->batches[j].unkC;
                                D_800F2FE8_B17C8[count].normal.x = a;
                                D_800F2FE8_B17C8[count].normal.y = b;
                                D_800F2FE8_B17C8[count].normal.z = c;
                                D_800F2FE8_B17C8[count].surfaceType = surfaceType;
                                count++;
                                if (count >= TRACK_HEIGHT_COUNT) {
                                    k = lastTriangle;
                                    j = segment->unk28;
                                    i = numBlocks;
                                }
                            } else {
                                y = -(((a * x) + (c * z) + d) / b);
                                if (y >= minY && y <= maxY) {
                                    count = 1;
                                    k = lastTriangle;
                                    j = segment->unk28;
                                    i = numBlocks;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (heights != NULL) {
        list = D_800F3178_B1958;
        entries = D_800F2FE8_B17C8;
        // The sort reuses polyMask as its index. A separate variable changes the registers.
        for (polyMask = 0; polyMask < count; polyMask++) {
            list[polyMask] = &entries[polyMask];
        }
        do {
            for (polyMask = 0, sorted = TRUE; polyMask < count - 1; polyMask++) {
                if (list[polyMask]->y < list[polyMask + 1]->y) {
                    temp = list[polyMask];
                    list[polyMask] = list[polyMask + 1];
                    list[polyMask + 1] = temp;
                    sorted = FALSE;
                }
            }
        } while (!sorted);
        *heights = D_800F3178_B1958;
    }
    return count;
}

// Whether a point is within the given distance of a line segment, on the XZ plane
s32 trackIsPointNearEdgeXZ(f32 x, f32 z, f32 x1, f32 z1, f32 x2, f32 z2, f32 radiusSquared) {
    f32 edgeX;
    f32 edgeZ;
    f32 lengthSquared;
    f32 startSquared;
    f32 dot;
    f32 t;
    f32 nearX;
    f32 nearZ;
    f32 distanceSquared;
    s32 near;

    near = FALSE;
    edgeX = x2 - x1;
    edgeZ = z2 - z1;
    lengthSquared = (edgeX * edgeX) + (edgeZ * edgeZ);
    startSquared = ((x - x1) * (x - x1)) + ((z - z1) * (z - z1));
    if (lengthSquared > 0.0f) {
        dot = ((x - x1) * edgeX) + ((z - z1) * edgeZ);
        t = dot / lengthSquared;
        if (t >= 0.0f && t <= 1.0f) {
            nearX = (t * edgeX) + x1;
            nearZ = (t * edgeZ) + z1;
            edgeX = x - nearX;
            edgeZ = z - nearZ;
            distanceSquared = (edgeX * edgeX) + (edgeZ * edgeZ);
            if (distanceSquared <= radiusSquared) {
                near = TRUE;
            }
        }
    }
    if (!near && startSquared <= radiusSquared) {
        near = TRUE;
    }
    return near;
}

Triangle *trackGetNearestPoly(f32 x, f32 y, f32 z, f32 *height, Vec4f **plane, s32 ignoreFlags) {
    s32 blockIndex;
    s32 k;
    Triangle *nearest;
    Track_Unk4_UnkC *batch;
    Track_Unk4 *segment;
    Triangle *triangle;
    Vertex *vertices;
    s32 *masksXZ;
    u8 *masksY;
    f32 *polyPlane;
    u32 polyMask;
    s32 i;
    f32 polyY;
    f32 diff;
    f32 distance;
    f32 minDistance;
    s32 xInt;
    s32 mask;
    s32 zInt;
    u8 polyMaskY;
    u8 maskY;

    blockIndex = trackGetBlock(x, y, z);
    if (blockIndex < 0) {
        return NULL;
    }
    nearest = NULL;
    minDistance = 32768.0f;
    xInt = x;
    zInt = z;
    mask = getXZCompareMask(&track->boundingBoxes[blockIndex], xInt, zInt, xInt, zInt);
    maskY = getYCompareMask(&track->boundingBoxes[blockIndex], y, y);
    segment = &track->segments[blockIndex];
    batch = segment->batches;
    for (i = 0; i < segment->unk28; i++) {
        if (!(batch->unkC & ignoreFlags)) {
            k = batch->facesOffset;
            triangle = &segment->triangles[k];
            vertices = &segment->vertices[batch->verticesOffset];
            masksXZ = &segment->triangleMasksXZ[k];
            masksY = &segment->triangleMasksY[k];
            for (; k < batch[1].facesOffset; k++) {
                polyMask = *masksXZ++ & mask;
                polyMaskY = *masksY++ & maskY;
                if ((polyMask & 0xFFFF) && (polyMask >> 16) && (polyMaskY & 0xFF)) {
                    if (mathXZInTri(xInt, zInt, &vertices[triangle->vi0], &vertices[triangle->vi1],
                                    &vertices[triangle->vi2])) {
                        polyPlane = &((f32 *) segment->planes)[segment->facets[k].basePlane << 2];
                        if (polyPlane[1] != 0.0f) {
                            polyY = -(((polyPlane[0] * x) + (polyPlane[2] * z) + polyPlane[3]) / polyPlane[1]);
                            diff = y - polyY;
                            distance = diff;
                            if (y < polyY) {
                                distance = -diff;
                            }
                            if (distance < minDistance) {
                                                                if (height != NULL) {
                                    *height = polyY;
                                }
                                if (plane != NULL) {
                                    *plane = (Vec4f *) polyPlane;
                                }
                                nearest = triangle;
                                minDistance = distance;
                            }
                        }
                    }
                }
                triangle++;
            }
        }
        batch++;
    }
    return nearest;
}

s32 trackGetHeights(f32 x, f32 z, s32 ignoreFlags, TrackHeight ***heights) {
    s32 count;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    Triangle *triangle;
    Vertex *v0;
    Vertex *v1;
    Vertex *v2;
    s32 n;
    s32 sorted;
    TrackHeight *temp;
    s32 planeIndex;
    s32 numBlocks;
    s32 i;
    s32 j;
    s32 k;
    u32 polyMask;
    s32 vertexOffset;
    TrackHeight **list;
    s16 blocks[32];
    s32 firstTriangle;
    s32 lastTriangle;
    Track_Unk4 *segment;
    s32 xInt;
    s32 zInt;
    TrackHeight *entries;
    s32 mask;
    s8 surfaceType;

    *heights = NULL;
    xInt = x;
    zInt = z;
    numBlocks = trackGetBlockList(xInt, zInt, blocks);
    if (numBlocks == 0 || numBlocks >= 32) {
        return 0;
    }
    count = 0;
    for (i = 0; i < numBlocks; i++) {
        segment = &track->segments[blocks[i]];
        mask = getXZCompareMask(&track->boundingBoxes[blocks[i]], xInt, zInt, xInt, zInt);
        for (j = 0; j < segment->unk28; j++) {
            firstTriangle = segment->batches[j].facesOffset;
            vertexOffset = segment->batches[j].verticesOffset;
            lastTriangle = segment->batches[j + 1].facesOffset;
            if (segment->batches[j].unkC & 0x2000) {
                surfaceType = 2;
            } else {
                surfaceType = track->unk0[segment->batches[j].unk0].surfaceType;
            }
            if (segment->batches[j].unkC & ignoreFlags) {
                firstTriangle = lastTriangle;
            }
            for (k = firstTriangle; k < lastTriangle; k++) {
                polyMask = segment->triangleMasksXZ[k] & mask;
                planeIndex = segment->facets[k].basePlane << 2;
                b = ((f32 *) segment->planes)[planeIndex + 1];
                if ((polyMask >> 16) && (polyMask & 0xFFFF) && b > 0.0f) {
                    triangle = &segment->triangles[k];
                    v0 = triangle->vi0 + vertexOffset + segment->vertices;
                    v1 = triangle->vi1 + vertexOffset + segment->vertices;
                    v2 = triangle->vi2 + vertexOffset + segment->vertices;
                    if (mathXZInTri(xInt, zInt, v0, v1, v2)) {
                        a = ((f32 *) segment->planes)[planeIndex];
                        c = ((f32 *) segment->planes)[planeIndex + 2];
                        d = ((f32 *) segment->planes)[planeIndex + 3];
                        D_800F2FE8_B17C8[count].y = -(((a * x) + (c * z) + d) / b);
                        D_800F2FE8_B17C8[count].batchFlags = segment->batches[j].unkC;
                        D_800F2FE8_B17C8[count].surfaceType = surfaceType;
                        D_800F2FE8_B17C8[count].normal.y = b;
                        D_800F2FE8_B17C8[count].normal.x = a;
                        D_800F2FE8_B17C8[count].normal.z = c;
                        count++;
                        if (count >= TRACK_HEIGHT_COUNT) {
                            stubbed_printf("trackGetHeights: Height list overflow\n");
                            k = lastTriangle;
                            j = segment->unk28;
                            i = numBlocks;
                        }
                    }
                }
            }
        }
    }
    list = D_800F3178_B1958;
    entries = D_800F2FE8_B17C8;
    // Needs to be on one line to match
    for (n = 0; n < count; n++) { list[n] = &entries[n]; }
    do {
        for (n = 0, sorted = TRUE; n < count - 1; n++) {
            if (list[n]->y < list[n + 1]->y) {
                temp = list[n];
                list[n] = list[n + 1];
                list[n + 1] = temp;
                sorted = FALSE;
            }
        }
    } while (!sorted);
    *heights = D_800F3178_B1958;
    return count;
}

Track *trackGetTrack(void) {
    return track;
}

void trackFreeAll(void) {
    s32 i;

    trackLightFreeMem();
    if (exceptionList != NULL) {
        mmFree(exceptionList);
        exceptionList = NULL;
        numexceptions = 0;
    }
    controlFreePlayersStuff();
    if (watereffecttexture != NULL) {
        texFreeTexture((TextureHeader *) watereffecttexture);
        watereffecttexture = NULL;
    }
    for (i = 0; i < track->unk1A; i++) {
        if (track->segments[i].unk34 != NULL) {
            mmFree(track->segments[i].unk34);
        }
    }
    for (i = 0; i < track->unk18; i++) {
        texFreeTexture(track->unk0[i].unk0);
    }
    mmFree(TrackMem);
    mmFree(PLlist);
    mmFree(PLgrps);
    mmFree(PLpolys);
    if (osCartTest4_6105((u32) osRomBase)) {
        mmFree(trackEdges);
    }
    shadowFreeBuffers();
    if (D_800F2F88_B1768 != NULL) {
        objFreeObject(D_800F2F88_B1768);
        objDoFrees();
    }
    animseqFreeLevelData();
    objFreeAll();
    track = NULL;
    if (generalBuffer != NULL) {
        mmFree(generalBuffer);
        generalBuffer = NULL;
    }
    beamScrollFlag = 0;
}

void trackMakeAbsolute(TrackTreeNode *node, s32 base) {
    if (node != NULL) {
        if (node->left != NULL) {
            node->left = (TrackTreeNode *) ((s32) node->left + base);
        }
        if (node->right != NULL) {
            node->right = (TrackTreeNode *) ((s32) node->right + base);
        }
        trackMakeAbsolute(node->left, base);
        trackMakeAbsolute(node->right, base);
    }
}

// render_object_shadow in DKR
void trackDrawObjectShadow(TrackObject *obj, TrackObjectShadow *shadow) {
    s32 i;
    s32 j;
    s32 numVertices;
    s32 numTriangles;
    Vertex *vertex;
    Triangle *triangle;
    TrackShadowBatch *batches;
    Triangle *triangles;
    TrackShadowBatch *batch;
    Vertex *vertices;
    u8 flags;

    flags = shadow->unkC;
    if (flags != 0) {
        shadowGetBuffers(flags, &vertices, &triangles, &batches);
        for (i = 0; i < shadow->unkF; i++) {
            if (shadow->unk10[i] != -1) {
                j = shadow->unk10[i];
                batch = &batches[j];
                numVertices = vertices[batch->verticesOffset].a;
                numVertices = obj->opacity * numVertices;
                numVertices >>= 8;
                if (numVertices > 0) {
                    gDPSetPrimColor(gTrackDL++, 0, 0, 0, 0, 0, numVertices);
                    while (j < shadow->unk16[i]) {
                        texDPTextureX(&gTrackDL, batch->texture, 0xE, shadow->unk8 << 8);
                        numTriangles = batch->trianglesOffset;
                        numVertices = batch->verticesOffset;
                        triangle = &triangles[numTriangles];
                        vertex = &vertices[numVertices];
                        numTriangles = batch[1].trianglesOffset - numTriangles;
                        numVertices = batch[1].verticesOffset - numVertices;
                        gSPVertexJFG(gTrackDL++, OS_K0_TO_PHYSICAL(vertex), numVertices, 0);
                        gSPPolygon(gTrackDL++, OS_K0_TO_PHYSICAL(triangle), numTriangles, 1);
                        j++;
                        batch++;
                    }
                    gDPSetPrimColor(gTrackDL++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
                }
            }
        }
    }
}


void trackSetFog(s32 fogIdx, s16 near, s16 far, s16 arg3, u8 red, u8 green, u8 blue, s8 arg7) {
    s32 tempNear;
    FogData *fogData;

    fogData = &D_800F3260_F3E60[fogIdx];

    if (far < near) {
        tempNear = near;
        near = far;
        far = tempNear;
    }

    if (far > 1023) {
        far = 1023;
    }
    if (near >= far - 5) {
        near = far - 5;
    }

    fogData->addFog.near = 0;
    fogData->addFog.far = 0;
    fogData->addFog.r = 0;
    fogData->addFog.g = 0;
    fogData->addFog.b = 0;
    fogData->fog.r = red << 16;
    fogData->fog.g = green << 16;
    fogData->fog.b = blue << 16;
    fogData->fog.near = near << 16;
    fogData->fog.far = far << 16;
    fogData->unk14 = near << 16;
    fogData->unk18 = arg3 << 16;
    fogData->intendedFog.unk33 = arg7;
    fogData->intendedFog.near = near;
    fogData->intendedFog.far = far;
    fogData->switchTimer = 0;
    fogData->fogChanger = NULL;
    fogData->intendedFog.r = red;
    fogData->intendedFog.g = green;
    fogData->intendedFog.b = blue;
}

void trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *unk18, u8 *r, u8 *g, u8 *b, s8 *unk33) {
    FogData *fogData;

    if (runlinkIsModuleLoaded(39) != 0) {
        mantisLightingGetFog(near, far, r, g, b);
        *unk18 = 0;
        *unk33 = 0;
    } else if (runlinkIsModuleLoaded(23) != 0) {
        dayGetFog(near, far, r, g, b);
        *unk18 = 0;
        *unk33 = 0;
    } else {
        fogData = &D_800F3260_F3E60[playerID];
        *near = fogData->fog.near >> 16;
        *far = fogData->fog.far >> 16;
        *unk18 = fogData->unk18 >> 16;
        *r = fogData->fog.r >> 16;
        *g = fogData->fog.g >> 16;
        *b = fogData->fog.b >> 16;
        *unk33 = fogData->intendedFog.unk33 & 0x7F;
    }
    if (runlinkIsModuleLoaded(29) != 0) {
        girlMagicFog(r, g, b, near, far, unk33);
    }
}

void trackSetFogOff(s32 playerID) {
    D_800F3260_F3E60[playerID].addFog.near = 0;
    D_800F3260_F3E60[playerID].addFog.far = 0;
    D_800F3260_F3E60[playerID].addFog.r = 0;
    D_800F3260_F3E60[playerID].addFog.g = 0;
    D_800F3260_F3E60[playerID].addFog.b = 0;
    D_800F3260_F3E60[playerID].fog.near = 1018 << 16;
    D_800F3260_F3E60[playerID].fog.far = 1023 << 16;
    D_800F3260_F3E60[playerID].intendedFog.r = D_800F3260_F3E60[playerID].fog.r >> 16;
    D_800F3260_F3E60[playerID].intendedFog.g = D_800F3260_F3E60[playerID].fog.g >> 16;
    D_800F3260_F3E60[playerID].intendedFog.b = D_800F3260_F3E60[playerID].fog.b >> 16;
    D_800F3260_F3E60[playerID].intendedFog.near = 1018;
    D_800F3260_F3E60[playerID].intendedFog.far = 1023;
    D_800F3260_F3E60[playerID].switchTimer = 0;
    D_800F3260_F3E60[playerID].fogChanger = NULL;
}

// update_fog in DKR
void trackUpdateFog(s32 numCameras, s32 updateRate) {
    s32 i;

    for (i = 0; i < numCameras; i++) {
        if (D_800F3260_F3E60[i].intendedFog.unk33 > 0) {
            D_800F3260_F3E60[i].fog.near += (updateRate * (D_800F3260_F3E60[i].intendedFog.unk33 & 0x7F)) << 11;
            if (D_800F3260_F3E60[i].fog.near > D_800F3260_F3E60[i].unk18) {
                D_800F3260_F3E60[i].fog.near =
                    D_800F3260_F3E60[i].unk18 + (D_800F3260_F3E60[i].unk18 - D_800F3260_F3E60[i].fog.near);
                D_800F3260_F3E60[i].intendedFog.unk33 |= 0x80;
            }
        } else if (D_800F3260_F3E60[i].intendedFog.unk33 < 0) {
            D_800F3260_F3E60[i].fog.near -= (updateRate * (D_800F3260_F3E60[i].intendedFog.unk33 & 0x7F)) << 11;
            if (D_800F3260_F3E60[i].fog.near < D_800F3260_F3E60[i].unk14) {
                D_800F3260_F3E60[i].fog.near =
                    D_800F3260_F3E60[i].unk14 + (D_800F3260_F3E60[i].unk14 - D_800F3260_F3E60[i].fog.near);
                D_800F3260_F3E60[i].intendedFog.unk33 ^= 0x80;
            }
        } else if (D_800F3260_F3E60[i].switchTimer > 0) {
            if (updateRate < D_800F3260_F3E60[i].switchTimer) {
                D_800F3260_F3E60[i].fog.r += D_800F3260_F3E60[i].addFog.r * updateRate;
                D_800F3260_F3E60[i].fog.g += D_800F3260_F3E60[i].addFog.g * updateRate;
                D_800F3260_F3E60[i].fog.b += D_800F3260_F3E60[i].addFog.b * updateRate;
                D_800F3260_F3E60[i].fog.near += D_800F3260_F3E60[i].addFog.near * updateRate;
                D_800F3260_F3E60[i].fog.far += D_800F3260_F3E60[i].addFog.far * updateRate;
                D_800F3260_F3E60[i].switchTimer -= updateRate;
            } else {
                D_800F3260_F3E60[i].fog.r = D_800F3260_F3E60[i].intendedFog.r << 16;
                D_800F3260_F3E60[i].fog.g = D_800F3260_F3E60[i].intendedFog.g << 16;
                D_800F3260_F3E60[i].fog.b = D_800F3260_F3E60[i].intendedFog.b << 16;
                D_800F3260_F3E60[i].fog.near = D_800F3260_F3E60[i].intendedFog.near << 16;
                D_800F3260_F3E60[i].fog.far = D_800F3260_F3E60[i].intendedFog.far << 16;
                D_800F3260_F3E60[i].switchTimer = 0;
            }
        }
    }
}

// apply_fog in DKR
void trackApplyFog(s32 playerID) {
    s16 near;
    s16 far;
    s16 unk18;
    u8 r;
    u8 g;
    u8 b;
    s8 unk33;

    trackGetFog(playerID, &near, &far, &unk18, &r, &g, &b, &unk33);
    gDPSetFogColor(gTrackDL++, r, g, b, 0xFF);
    gSPFogPosition(gTrackDL++, near, far);
}

// obj_loop_fogchanger in DKR
void trackChangeFog(Object *obj) {
    s32 temp;
    s32 i;
    s32 numPlayers;
    s32 index;
    s32 playerIndex;
    s32 near;
    s32 far;
    s32 r;
    s32 g;
    s32 b;
    s32 switchTimer;
    f32 x;
    f32 z;
    f32 radiusSquared;
    TrackFogChangerEntry *entry;
    FogData *fogData;
    Object **players;
    Object *player;
    TrackPlayer *racer;
    Camera *cameras;

    cameras = NULL;
    entry = ((TrackFogChanger *) obj)->entry;
    players = objGetPlayerlist(&numPlayers);
    for (i = 0; i < numPlayers; i++) {
        index = -1;
        if (players != NULL) {
            racer = (TrackPlayer *) players[i]->racer;
            playerIndex = racer->playerIndex;
            if (playerIndex >= 0 && playerIndex < 4 && obj != D_800F3260_F3E60[playerIndex].fogChanger) {
                index = playerIndex;
                x = players[i]->segment.trans.x_position;
                z = players[i]->segment.trans.z_position;
            }
        } else if (i < 4 && obj != D_800F3260_F3E60[i].fogChanger) {
            index = i;
            x = cameras[i].trans.x_position;
            z = cameras[i].trans.z_position;
        }
        if (index != -1) {
            x -= obj->segment.trans.x_position;
            z -= obj->segment.trans.z_position;
            radiusSquared = ((TrackFogChanger *) obj)->radiusSquared;
            if ((x * x) + (z * z) < radiusSquared) {
                near = entry->near;
                far = entry->far;
                r = entry->r;
                g = entry->g;
                b = entry->b;
                switchTimer = entry->switchTimer;
                if (far < near) {
                    temp = near;
                    near = far;
                    far = temp;
                }
                if (far > 1023) {
                    far = 1023;
                }
                if (near >= far - 5) {
                    near = far - 5;
                }
                fogData = &D_800F3260_F3E60[index];
                fogData->intendedFog.r = r;
                fogData->intendedFog.g = g;
                fogData->intendedFog.b = b;
                fogData->intendedFog.near = near;
                fogData->intendedFog.far = far;
                fogData->addFog.r = ((r << 16) - fogData->fog.r) / switchTimer;
                fogData->addFog.g = ((g << 16) - fogData->fog.g) / switchTimer;
                fogData->addFog.b = ((b << 16) - fogData->fog.b) / switchTimer;
                fogData->addFog.near = ((near << 16) - fogData->fog.near) / switchTimer;
                fogData->addFog.far = ((far << 16) - fogData->fog.far) / switchTimer;
                fogData->switchTimer = switchTimer;
                fogData->fogChanger = obj;
            }
        }
    }
}

void trackFadeFog(s32 fogIdx, s32 red, s32 green, s32 blue, s32 near, s32 far, f32 timer) {
    s32 temp;
    s32 switchTimer;
    FogData *fogData;

    fogData = &D_800F3260_F3E60[fogIdx];

    if (osTvType == OS_TV_TYPE_PAL) {
        switchTimer = (timer * 50.0f);
    } else {
        switchTimer = (timer * 60.0f);
    }

    if (far < near) {
        temp = near;
        near = far;
        far = temp;
    }

    if (far > 1023) {
        far = 1023;
    }
    if (near >= far - 5) {
        near = far - 5;
    }

    fogData->intendedFog.r = red;
    fogData->intendedFog.g = green;
    fogData->intendedFog.b = blue;
    fogData->intendedFog.near = near;
    fogData->intendedFog.far = far;

    if (switchTimer > 0) {
        fogData->switchTimer = switchTimer;
        fogData->addFog.r = ((red << 16) - fogData->fog.r) / switchTimer;
        fogData->addFog.g = ((green << 16) - fogData->fog.g) / switchTimer;
        fogData->addFog.b = ((blue << 16) - fogData->fog.b) / switchTimer;
        fogData->addFog.near = ((near << 16) - fogData->fog.near) / switchTimer;
        fogData->addFog.far = ((far << 16) - fogData->fog.far) / switchTimer;
    } else {
        fogData->switchTimer = 0;
        fogData->fog.r = red << 16;
        fogData->fog.g = green << 16;
        fogData->fog.b = blue << 16;
        fogData->fog.near = near << 16;
        fogData->fog.far = far << 16;
    }
    fogData->fogChanger = NULL;
}

// compute_scene_camera_transform_matrix in DKR
void trackUpdateViewDirection(void) {
    Matrix mtx;
    ObjectTransform trans;
    f32 x;
    f32 y;
    f32 z;

    x = 0.0f;
    y = 0.0f;
    z = -65536.0f;
    trans.rotation.s[2] = D_800F2F80_B1760->trans.rotation.s[2];
    trans.rotation.s[1] = D_800F2F80_B1760->trans.rotation.s[1];
    trans.rotation.s[0] = D_800F2F80_B1760->trans.rotation.s[0];
    trans.x_position = 0.0f;
    trans.y_position = 0.0f;
    trans.z_position = 0.0f;
    matrix_RPY_XYZ(&trans, mtx);
    mathMtxXFMF(mtx, x, y, z, &x, &y, &z);
    D_800F3360_B1B40.x = x;
    D_800F3360_B1B40.y = y;
    D_800F3360_B1B40.z = z;
}

// Index of the highest bit that is set, or -1
s32 trackGetHighestSetBitIndex(u32 value) {
    s32 bit;

    bit = -1;
    while (value) {
        bit++;
        value >>= 1;
    }
    return bit;
}

void trackSetWaterTextures(TextureHeader *texture, s32 texOffset, s32 flags) {
    s32 maskS;
    s32 maskT;
    TextureHeader *waterTexture;
    s32 waterMaskS;
    s32 waterMaskT;
    s32 waterOffset;
    s32 shiftS;
    s32 shiftT;
    s32 blend;
    TextureHeader *frame;
    TextureHeader *waterFrame;

    frame = texFrame(texture, texOffset);
    if (texture->unk1B > 1) {
        gTrackDL->words.w0 = texture->cmd->words.w0;
        gTrackDL->words.w1 = (u32) frame;
        gTrackDL++;
        gSPDisplayList(gTrackDL++, &texture->cmd[1]);
        gSPDisplayList(gTrackDL++, D_800A0E48_A1A48);
    } else {
        maskS = trackGetHighestSetBitIndex(texture->width);
        maskT = trackGetHighestSetBitIndex(texture->height);
        waterTexture = (TextureHeader *) watereffecttexture;
        if (waterTexture != NULL) {
            waterOffset = watereffectframe;
            blend = FALSE;
        } else {
            waterTexture = texture;
            waterOffset = (texOffset >> 8) + 0x100;
            if (waterOffset >= texture->numOfTextures) {
                waterOffset -= texture->numOfTextures;
            }
            waterOffset <<= 8;
            blend = TRUE;
        }
        waterFrame = texFrame(waterTexture, waterOffset);
        waterMaskS = trackGetHighestSetBitIndex(waterTexture->width);
        waterMaskT = trackGetHighestSetBitIndex(waterTexture->height);
        shiftS = (maskS - waterMaskS) & 0xF;
        shiftT = (maskT - waterMaskT) & 0xF;
        gDPLoadMultiBlockS(gTrackDL++, waterFrame, 0x100, 1, G_IM_FMT_IA, G_IM_SIZ_8b, waterTexture->width,
                           waterTexture->height, 0, 0, 0, waterMaskS, waterMaskT, shiftS, shiftT);
        if (!blend) {
            gDPLoadTextureBlockS(gTrackDL++, frame, G_IM_FMT_RGBA, G_IM_SIZ_16b, texture->width, texture->height, 0, 0,
                                 0, maskS, maskT, 0, 0);
            gSPDisplayList(gTrackDL++, D_800A0DC8_A19C8);
        } else {
            gDPLoadTextureBlockS(gTrackDL++, frame, G_IM_FMT_IA, G_IM_SIZ_8b, texture->width, texture->height, 0, 0, 0,
                                 maskS, maskT, 0, 0);
            if ((flags & 0x70) == 0x10) {
                gSPDisplayList(gTrackDL++, D_800A0E18_A1A18);
            } else {
                gSPDisplayList(gTrackDL++, D_800A0DF0_A19F0);
            }
            texOffset >>= 8;
            gDPSetEnvColor(gTrackDL++, texOffset & 0xFF, texOffset & 0xFF, texOffset & 0xFF, texOffset & 0xFF);
        }
    }
}
