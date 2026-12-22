#include "common.h"
#include "camera.h"
#include "level.h"
#include "math/math.h"
#include "models.h"
#include "memory.h"
#include "objects.h"

#define SHADOW_BUFFER_COUNT 4
#define SHADOW_MAX_VERTICES 32
#define SHADOW_MAX_POLY_POINTS 8
#define SHADOW_MAX_HIT_MODELS 16
#define SHADOW_MAX_MODEL_TRIANGLES 128

/* Size: 8 bytes. A run of shadow triangles that share a texture. */
typedef struct ShadowBatch {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s16 trianglesOffset;
    /* 0x06 */ s16 verticesOffset;
} ShadowBatch;

/* Size: 6 bytes. Direction and strength of a light that casts a shadow. */
typedef struct ShadowLight {
    /* 0x00 */ s16 yaw;
    /* 0x02 */ s16 pitch;
    /* 0x04 */ s16 intensity;
} ShadowLight;

/* Size: 0x20 bytes */
typedef struct ObjectShadow {
    /* 0x00 */ f32 scale;
    /* 0x04 */ TextureHeader *texture;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 flags;
    /* 0x0D */ u8 maxShadows;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 numShadows;
    /* 0x10 */ s16 batchStart[3];
    /* 0x16 */ s16 batchEnd[3];
    /* 0x1C */ struct ObjectShadow *clone;
} ObjectShadow;

/* Size: 0x20 bytes */
typedef struct ShadowLightSource {
    /* 0x00 */ Vec3f direction;
    /* 0x0C */ u8 padC[0x9];
    /* 0x15 */ u8 intensity;
    /* 0x16 */ u8 pad16[0xA];
} ShadowLightSource;

typedef struct ShadowLighting {
    /* 0x00 */ f32 brightness; // Eases towards the brightness of the surface below the object
    /* 0x04 */ u8 pad4[0xA];
    /* 0x0E */ s16 numLights;
    /* 0x10 */ ShadowLightSource lights[1];
} ShadowLighting;

typedef struct ShadowObjectHeader {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ u16 unk14;
    /* 0x16 */ u8 pad16[0x58 - 0x16];
    /* 0x58 */ f32 unk58;
    /* 0x5C */ u8 pad5C[0xC];
    /* 0x68 */ s16 drawDistance;
    /* 0x6A */ s16 fadeDistance;
    /* 0x6C */ s16 minY;
    /* 0x6E */ s16 maxY;
} ShadowObjectHeader;

typedef struct ShadowObjectHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 unkA;
} ShadowObjectHit;

typedef struct ShadowObjectModel {
    /* 0x000 */ Matrix inverseMatrices[2];
    /* 0x080 */ Matrix matrices[2];
    /* 0x100 */ Vec3f min;
    /* 0x10C */ Vec3f max;
    /* 0x118 */ u8 pad118[0x13];
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ u8 pad12C[0x7];
    /* 0x133 */ u8 modelIndex;
} ShadowObjectModel;

/* Size: 0xE bytes */
typedef struct ShadowModelFacet {
    /* 0x00 */ u16 planeIndex;
    /* 0x02 */ u8 pad2[0xC];
} ShadowModelFacet;

/* Collision data of a model */
typedef struct ShadowModelCollision {
    /* 0x00 */ ShadowModelFacet *facets;
    /* 0x04 */ u8 pad4[0x8];
    /* 0x0C */ f32 *planes; // Four values for each plane
} ShadowModelCollision;

/* View of Object with the fields used to cast shadows. */
typedef struct ShadowObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x16];
    /* 0x2E */ s16 blockIndex; // -1 when outside of the track
    /* 0x30 */ f32 distance;
    /* 0x34 */ u8 pad34[0xC];
    /* 0x40 */ ShadowObjectHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ s16 objectID;
    /* 0x4C */ ShadowObjectHit *hit;
    /* 0x50 */ ObjectShadow *shadow;
    /* 0x54 */ ShadowLighting *lighting;
    /* 0x58 */ u8 pad58[0x4];
    /* 0x5C */ ShadowObjectModel *hitModel;
    /* 0x60 */ u8 pad60[0xC];
    /* 0x6C */ ModelInstance_JFG **models;
} ShadowObject;

/* Size: 0x48 bytes. State shared while one shadow is projected. */
typedef struct ShadowState {
    /* 0x00 */ ShadowObject *obj;
    /* 0x04 */ TextureHeader *texture;
    /* 0x08 */ Vec4f *plane;
    /* 0x0C */ s16 minY;
    /* 0x0E */ s16 maxY;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ f32 yOffset;
    /* 0x18 */ f32 highestY;
    /* 0x1C */ f32 fadeStart;
    /* 0x20 */ f32 fadeRange;
    /* 0x24 */ f32 textureScale;
    /* 0x28 */ f32 area;
    /* 0x2C */ f32 halfWidth;
    /* 0x30 */ f32 halfLength;
    /* 0x34 */ f32 castLength;
    /* 0x38 */ f32 minX;
    /* 0x3C */ f32 minZ;
    /* 0x40 */ f32 maxX;
    /* 0x44 */ f32 maxZ;
} ShadowState;

/* Size: 0x10 bytes. A corner of a polygon while it is clipped to the shadow. */
typedef struct ShadowPoint {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 edgeIndex; // -1 when the point does not lie on an edge of the shadow.
} ShadowPoint;

/* Size: 0x10 bytes */
typedef struct ShadowVertex {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ Vec4f *plane;
} ShadowVertex;

/* Size: 0x20 bytes. A point where a polygon crosses an edge of the shadow. */
typedef struct ShadowEdgeVertex {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ Vec4f *plane;
    /* 0x10 */ f32 x1;
    /* 0x14 */ f32 z1;
    /* 0x18 */ f32 x2;
    /* 0x1C */ f32 z2;
} ShadowEdgeVertex;

/* Size: 0xC bytes */
typedef struct ShadowPolygon {
    /* 0x00 */ u8 numPoints;
    /* 0x01 */ u8 edgeFlags; // Bit n is set when point n indexes an edge vertex.
    /* 0x02 */ u8 points[SHADOW_MAX_POLY_POINTS];
    /* 0x0A */ s16 surface;
} ShadowPolygon;

/* Size: 0x14 bytes */
typedef struct ShadowModelTriangle {
    /* 0x00 */ VertexPosition vertices[3];
    /* 0x12 */ s16 pad12;
} ShadowModelTriangle;

/* Size: 0x10 bytes */
typedef struct ShadowTrackBatch {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u16 unkA;
    /* 0x0C */ u32 flags;
} ShadowTrackBatch;

/* Size: 0x48 bytes */
typedef struct ShadowTrackSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ Triangle *triangles;
    /* 0x08 */ u8 pad8[0x4];
    /* 0x0C */ ShadowTrackBatch *batches;
    /* 0x10 */ s32 *triangleMasks;
    /* 0x14 */ u8 pad14[0x4];
    /* 0x18 */ CollisionFacetPlanes *collisionFacets;
    /* 0x1C */ f32 *collisionPlanes;
    /* 0x20 */ u8 pad20[0x8];
    /* 0x28 */ s16 numberOfBatches;
    /* 0x2A */ u8 pad2A[0x1E];
} ShadowTrackSegment;

/* Size: 0xC bytes */
typedef struct ShadowTrackBounds {
    /* 0x00 */ s16 x1;
    /* 0x02 */ s16 y1;
    /* 0x04 */ s16 z1;
    /* 0x06 */ s16 x2;
    /* 0x08 */ s16 y2;
    /* 0x0A */ s16 z2;
} ShadowTrackBounds;

typedef struct ShadowTrack {
    /* 0x00 */ void *textures;
    /* 0x04 */ ShadowTrackSegment *segments;
    /* 0x08 */ ShadowTrackBounds *boundingBoxes;
} ShadowTrack;

/* .data */
extern Vertex *D_800A0E80_A1A80[SHADOW_BUFFER_COUNT];
extern Triangle *D_800A0E90_A1A90[SHADOW_BUFFER_COUNT];
extern ShadowBatch *D_800A0EA0_A1AA0[SHADOW_BUFFER_COUNT];
extern Vertex *D_800A0EB0_A1AB0;
extern Triangle *D_800A0EB4_A1AB4;
extern ShadowBatch *D_800A0EB8_A1AB8;
extern s32 D_800A0EBC_A1ABC; // Vertices used in the current buffer
extern s32 D_800A0EC0_A1AC0; // Triangles used in the current buffer
extern s32 D_800A0EC4_A1AC4; // Batches used in the current buffer
extern s32 D_800A0EC8_A1AC8; // Buffer being filled, 0 or 1
extern ShadowLight D_800A0ECC_A1ACC;
extern f32 D_800A0ED4_A1AD4[]; // Darkness of each surface
extern s32 D_800A0EFC_A1AFC;

/* .bss */
extern s32 D_800F33D0_B1750; // Number of entries in D_800F33D8_B1758
extern ShadowVertex D_800F33D8_B1758[SHADOW_MAX_VERTICES];
extern s32 D_800F35D8_B1958[4]; // Number of vertices on each edge of the shadow
extern ShadowEdgeVertex D_800F35E8_B1968[4][SHADOW_MAX_VERTICES];
extern s32 D_800F45E8_B2968; // Number of entries in D_800F45F0_B2970
extern ShadowPolygon D_800F45F0_B2970[64];
extern ShadowModelTriangle D_800F48F0_B2C70[SHADOW_MAX_MODEL_TRIANGLES];
extern Vec4f D_800F52F0_B3670[SHADOW_MAX_MODEL_TRIANGLES];
extern f32 D_800F5AF0_B3E70; // Opacity of the shadows of the current object
extern s32 D_800F5AF4_B3E74; // Number of entries in D_800F52F0_B3670
extern s32 D_800F5AF8_B3E78;
extern s32 D_800F5AFC_B3E7C;
extern s32 D_800F5B00_B3E80; // Vertices in each buffer
extern s32 D_800F5B04_B3E84; // Triangles in each buffer
extern s32 D_800F5B08_B3E88; // Batches in each buffer
extern ShadowTrack *D_800F5B0C_B3E8C;
extern s32 D_800F5B10_B3E90;
extern f32 D_800F5B14_B3E94;

f32 camDistance(f32 x, f32 y, f32 z);
s32 cloneShadowCreate(ShadowObject *obj, s32 arg1, f32 updateRate);
s32 cloneBlobCreate(ShadowObject *obj);
s32 getXZCompareMask(ShadowTrackBounds *bounds, s32 minX, s32 minZ, s32 maxX, s32 maxZ);
ShadowObject **hitGetHitModels(s32 *count);
s32 mathXZInTri(s32 x, s32 z, Vertex *v0, Vertex *v1, Vertex *v2);
void matrixTransposeVectorMultiply(Matrix mtx, Vec4f *in, Vec4f *out);
void shadowBoundingBox(s32 count, Vec2f *points, f32 *minX, f32 *minZ, f32 *maxX, f32 *maxZ);
s32 shadowBoxPolyOverlap(f32 minX, f32 minZ, f32 maxX, f32 maxZ, s32 count, ShadowPoint *points);
void shadowMakeYs(s32 count, ShadowVertex *vertices, s32 *edgeCounts, ShadowEdgeVertex (*edgeVertices)[SHADOW_MAX_VERTICES]);
void shadowYHeight(ShadowState *state, ShadowPoint *points);
s32 trackGetCubeBlockList(s32 *blocks, s16 minX, s16 minY, s16 minZ, s16 maxX, s16 maxY, s16 maxZ);

void shadowProjectObject(ShadowObject *obj, ShadowLight *light, ObjectShadow *shadow);
void shadowAddTrackPolygons(ShadowState *state, Vec2f *corners, ShadowTrackSegment *segment, s32 mask);
void shadowAddModelPolygons(ShadowState *state, Vec2f *corners);
s32 shadowClipPolygon(ShadowState *state, s32 numPoints, ShadowPoint *points, s32 numCorners, Vec2f *corners);
s32 shadowBuildGeometry(ShadowState *state, ShadowLight *light, ObjectShadow *shadow);
void shadowUpdateObjectBrightness(ShadowObject *obj);
s32 shadowGetModelTriangles(ShadowObject *obj, ShadowModelTriangle *triangles, Vec4f *planes, f32 minX, f32 minZ, f32 maxX,
                        f32 maxZ);

void shadowInitBuffers(ShadowTrack *track, s32 arg1, s32 numVertices, s32 numTriangles, s32 numBatches) {
    s32 i;
    s32 verticesSize;
    s32 trianglesSize;
    s32 batchesSize;

    D_800F5B0C_B3E8C = track;
    D_800F5B10_B3E90 = arg1;
    D_800F5B00_B3E80 = numVertices;
    D_800F5B04_B3E84 = numTriangles;
    D_800F5B08_B3E88 = numBatches;
    verticesSize = numVertices * sizeof(Vertex);
    D_800A0E80_A1A80[0] = (Vertex *) mmAlloc(verticesSize * SHADOW_BUFFER_COUNT, COLOUR_TAG_YELLOW);
    trianglesSize = numTriangles * sizeof(Triangle);
    D_800A0E90_A1A90[0] = (Triangle *) mmAlloc(trianglesSize * SHADOW_BUFFER_COUNT, COLOUR_TAG_YELLOW);
    batchesSize = numBatches * sizeof(ShadowBatch);
    D_800A0EA0_A1AA0[0] = (ShadowBatch *) mmAlloc(batchesSize * SHADOW_BUFFER_COUNT, COLOUR_TAG_YELLOW);
    for (i = 1; i < SHADOW_BUFFER_COUNT; i++) {
        D_800A0E80_A1A80[i] = (Vertex *) ((u8 *) D_800A0E80_A1A80[i - 1] + verticesSize);
        D_800A0E90_A1A90[i] = (Triangle *) ((u8 *) D_800A0E90_A1A90[i - 1] + trianglesSize);
        D_800A0EA0_A1AA0[i] = (ShadowBatch *) ((u8 *) D_800A0EA0_A1AA0[i - 1] + batchesSize);
    }
    D_800A0EC8_A1AC8 = 0;
}

void shadowFreeBuffers(void) {
    if (D_800A0E80_A1A80[0] != NULL) {
        mmFree(D_800A0E80_A1A80[0]);
        D_800A0E80_A1A80[0] = NULL;
    }
    if (D_800A0E90_A1A90[0] != NULL) {
        mmFree(D_800A0E90_A1A90[0]);
        D_800A0E90_A1A90[0] = NULL;
    }
    if (D_800A0EA0_A1AA0[0] != NULL) {
        mmFree(D_800A0EA0_A1AA0[0]);
        D_800A0EA0_A1AA0[0] = NULL;
    }
}

void shadowChangeBuffer(void) {
    D_800A0EC8_A1AC8 ^= 1;
}

void shadowGetBuffers(s32 flags, Vertex **vertices, Triangle **triangles, ShadowBatch **batches) {
    s32 buffer;

    buffer = D_800A0EC8_A1AC8;
    if (flags & 2) {
        buffer += 2;
    }
    *vertices = D_800A0E80_A1A80[buffer];
    *triangles = D_800A0E90_A1A90[buffer];
    *batches = D_800A0EA0_A1AA0[buffer];
}

void shadowGenerate(s32 flags, s32 updateRate) {
    ShadowObject *obj;
    ObjectShadow *shadow;
    ObjectShadow *clone;
    s32 first;
    s32 last;
    s32 i;
    s32 j;
    s32 numLights;
    ShadowLight *temp;
    ShadowLight directions[4];
    ShadowLight *lights[4];
    LevelHeader *level;
    ShadowObjectHeader *header;
    ShadowObject **objects;
    ShadowLighting *lighting;
    ShadowLightSource *source;
    f32 distance;
    f32 x;
    f32 y;
    f32 z;

    last = (flags & 2) | D_800A0EC8_A1AC8;
    D_800A0EB0_A1AB0 = D_800A0E80_A1A80[last];
    D_800A0EBC_A1ABC = 0;
    D_800A0EB4_A1AB4 = D_800A0E90_A1A90[last];
    D_800A0EC0_A1AC0 = 0;
    D_800A0EB8_A1AB8 = D_800A0EA0_A1AA0[last];
    D_800A0EC4_A1AC4 = 0;
    D_800F5B14_B3E94 = 1.0f - Powerf(0.9f, updateRate);
    level = levelGetLevel();
    D_800A0ECC_A1ACC.yaw = ((s16 *) level)[0xD4 / 2];
    D_800A0ECC_A1ACC.pitch = ((s16 *) level)[0xD6 / 2];
    D_800A0ECC_A1ACC.intensity = ((u8 *) level)[0xDE];
    objects = (ShadowObject **) objGetObjList(&first, &last);
    while (first < last) {
        obj = objects[first];
        first++;
        shadow = obj->shadow;
        if (shadow != NULL) {
            if (shadow->flags & flags) {
                header = obj->header;
                distance = 0.0f;
                if ((shadow->flags & flags) == 1) {
                    if (camGetMode() == 0) {
                        distance = camDistance(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
                    } else if (obj->behaviorId != 1 && obj->objectID != 0x278) {
                        distance = 32768.0f;
                    }
                }
                if ((shadow->flags & 0x18) && shadow->clone != NULL) {
                    clone = shadow->clone;
                    clone->numShadows = 0;
                } else {
                    clone = NULL;
                }
                shadow->numShadows = 0;
                if (shadow->scale > 0.0f && !(obj->trans.flags & 0x400) && !(header->unk14 & 1) &&
                    distance < header->drawDistance) {
                    if (header->fadeDistance < distance) {
                        D_800F5AF0_B3E70 =
                            (header->drawDistance - distance) / (header->drawDistance - header->fadeDistance);
                    } else {
                        D_800F5AF0_B3E70 = 1.0f;
                    }
                    if (shadow->flags & 4) {
                        j = 0;
                        if (clone != NULL) {
                            if (clone->flags & 8) {
                                j = cloneShadowCreate(obj, 0, updateRate);
                            } else if (clone->flags & 0x10) {
                                j = cloneBlobCreate(obj);
                            }
                        }
                        if (j) {
                            shadowProjectObject(obj, NULL, clone);
                        } else {
                            shadowProjectObject(obj, NULL, shadow);
                        }
                    } else if (clone != NULL && (clone->flags & 8)) {
                        if (cloneShadowCreate(obj, 1, updateRate)) {
                            shadowProjectObject(obj, NULL, clone);
                        } else {
                            shadowProjectObject(obj, NULL, shadow);
                        }
                    } else {
                        numLights = 0;
                        if (clone != NULL && (clone->flags & 0x10)) {
                            if (cloneBlobCreate(obj)) {
                                shadowProjectObject(obj, NULL, clone);
                            } else {
                                shadowProjectObject(obj, NULL, shadow);
                            }
                        } else if (D_800A0ECC_A1ACC.intensity > 0) {
                            numLights = 1;
                            lights[0] = &D_800A0ECC_A1ACC;
                        }
                        lighting = obj->lighting;
                        if (lighting != NULL) {
                            for (i = 1; i < lighting->numLights; i++) {
                                source = &lighting->lights[i];
                                if (lighting->lights[i].direction.y > 0.0f) {
                                    x = source->direction.x;
                                    y = source->direction.y;
                                    z = source->direction.z;
                                    lights[numLights] = &directions[numLights];
                                    directions[numLights].yaw = Arctanf(-x, -z);
                                    directions[numLights].pitch = Arctanf(y, sqrtf((x * x) + (z * z)));
                                    directions[numLights].intensity = source->intensity;
                                    numLights++;
                                }
                            }
                        }
                        if (shadow->maxShadows < numLights) {
                            for (i = numLights - 1; i > 0; i--) {
                                for (j = 0; j < i; j++) {
                                    if (lights[j]->intensity < lights[j + 1]->intensity) {
                                        temp = lights[j];
                                        lights[j] = lights[j + 1];
                                        lights[j + 1] = temp;
                                    }
                                }
                            }
                        }
                        for (i = 0; shadow->numShadows < shadow->maxShadows && i < numLights; i++) {
                            shadowProjectObject(obj, lights[i], shadow);
                        }
                    }
                }
                if (obj->lighting != NULL) {
                    shadowUpdateObjectBrightness(obj);
                }
            }
        }
    }
    D_800A0EB8_A1AB8[D_800A0EC4_A1AC4].trianglesOffset = D_800A0EC0_A1AC0;
    D_800A0EB8_A1AB8[D_800A0EC4_A1AC4].verticesOffset = D_800A0EBC_A1ABC;
}

void shadowProjectObject(ShadowObject *obj, ShadowLight *light, ObjectShadow *shadow) {
    s32 i;
    s32 y;
    s32 drawn;
    s32 blocks[32];
    s32 numBlocks;
    f32 widthSin;
    f32 distance;
    f32 lengthSin;
    f32 widthCos;
    f32 castCos;
    f32 sine;
    f32 cosine;
    ShadowState state;
    Vec2f corners[4];

    y = obj->trans.y_position;
    state.obj = obj;
    state.yOffset = 2.0f;
    shadow->batchStart[shadow->numShadows] = D_800A0EC4_A1AC4;
    state.texture = shadow->texture;
    state.minY = obj->header->minY + y;
    state.maxY = obj->header->maxY + y;
    if (obj->behaviorId != 1) {
        distance = obj->distance;
        if (distance < 0.0f) {
            distance = -distance;
        }
        distance -= 250.0f;
        if (distance < 0.0f) {
            distance = 0.0f;
        }
        if (distance > 1024.0f) {
            distance = 1024.0f;
        }
        state.yOffset += distance * 0.01f;
    }
    state.textureScale = shadow->scale;
    state.halfWidth = state.textureScale * 10.0f;
    state.halfLength = state.textureScale * 10.0f;
    state.castLength = 1.0f;
    if (light != NULL) {
        distance = Cosf(light->pitch);
        if (distance > 0.0f) {
            sine = Sinf(light->pitch);
            if (sine != 0.0f) {
                distance /= sine;
                if (distance > 2) {
                    distance = 2;
                }
            } else {
                distance = 2.0f;
            }
            state.castLength += (0.25f * distance * shadow->unkE) / state.halfLength;
        }
    }
    state.castLength *= state.halfLength;
    state.area = 2.0f * state.halfWidth * (state.halfLength + state.castLength);
    state.fadeStart = obj->header->minY * 0.125f;
    if (state.fadeStart < 0.0f) {
        state.fadeStart = -state.fadeStart;
    }
    state.fadeRange = 7.0f * state.fadeStart;
    state.highestY = -32768.0f;
    state.textureScale = 144.0f / state.textureScale;
    for (i = 0; i < 4; i++) {
        corners[i].x = obj->trans.x_position;
        corners[i].y = obj->trans.z_position;
    }
    if (light != NULL) {
        sine = Sinf(light->yaw);
        cosine = Cosf(light->yaw);
        widthSin = state.halfWidth * sine;
        lengthSin = state.halfLength * sine;
        sine = state.castLength * sine;
        widthCos = state.halfWidth * cosine;
        castCos = state.castLength * cosine;
        corners[0].x += -widthCos - lengthSin;
        corners[0].y += widthSin + -(state.halfLength * cosine);
        corners[1].x += widthCos - lengthSin;
        corners[1].y += -(state.halfLength * cosine) - widthSin;
        corners[2].x += widthCos + sine;
        corners[2].y += castCos - widthSin;
        corners[3].x += -widthCos + sine;
        corners[3].y += castCos + widthSin;
    } else {
        corners[0].x += state.halfWidth;
        corners[0].y += state.halfLength;
        corners[1].x -= state.halfWidth;
        corners[1].y += state.halfLength;
        corners[2].x -= state.halfWidth;
        corners[2].y -= state.halfLength;
        corners[3].x += state.halfWidth;
        corners[3].y -= state.halfLength;
    }
    shadowBoundingBox(4, corners, &state.minX, &state.minZ, &state.maxX, &state.maxZ);
    numBlocks = trackGetCubeBlockList(blocks, state.minX, state.minY, state.minZ, state.maxX, state.maxY, state.maxZ);
    D_800F45E8_B2968 = 0;
    D_800F33D0_B1750 = 0;
    for (i = 0; i < 4; i++) {
        D_800F35D8_B1958[i] = 0;
    }
    D_800F5AF8_B3E78 = -1;
    D_800F5AFC_B3E7C = -1;
    D_800F5AF4_B3E74 = 0;
    D_800A0EFC_A1AFC = 0;
    if (obj->objectID == 0x3F || obj->objectID == 0x40 || obj->objectID == 0x41 || obj->objectID == 0x42) {
        D_800A0EFC_A1AFC = 1;
    }
    for (i = 0; i < numBlocks; i++) {
        if (blocks[i] >= 0) {
            shadowAddTrackPolygons(&state, corners, &D_800F5B0C_B3E8C->segments[blocks[i]],
                                getXZCompareMask(&D_800F5B0C_B3E8C->boundingBoxes[blocks[i]], state.minX, state.minZ,
                                                 state.maxX, state.maxZ));
        }
    }
    shadowAddModelPolygons(&state, corners);
    drawn = TRUE;
    if (D_800F45E8_B2968 > 0) {
        shadowMakeYs(D_800F33D0_B1750, D_800F33D8_B1758, D_800F35D8_B1958, D_800F35E8_B1968);
        if (!shadowBuildGeometry(&state, light, shadow)) {
            drawn = FALSE;
        }
    }
    shadow->batchEnd[shadow->numShadows] = D_800A0EC4_A1AC4;
    if (drawn) {
        shadow->numShadows++;
    }
}

void shadowAddTrackPolygons(ShadowState *state, Vec2f *corners, ShadowTrackSegment *segment, s32 mask) {
    ShadowPoint points[SHADOW_MAX_POLY_POINTS];
    s32 i;
    s32 j;
    s32 lastFace;
    s32 k;
    s32 l;
    s32 found;
    s32 planeIndex;
    s32 numPoints;
    s32 y;
    s32 minY;
    s32 surface;
    s32 maxY;
    u32 flags;
    Vertex *vertices;
    Triangle *triangle;

    for (i = 0; i < segment->numberOfBatches; i++) {
        flags = segment->batches[i].flags;
        if ((!D_800A0EFC_A1AFC && !(flags & 0x3480)) || (D_800A0EFC_A1AFC && (flags & 0x400))) {
            vertices = &segment->vertices[segment->batches[i].verticesOffset];
            j = segment->batches[i].facesOffset;
            lastFace = segment->batches[i + 1].facesOffset;
            surface = (segment->batches[i].flags >> 22) & 7;
            for (; j < lastFace; j++) {
                planeIndex = segment->collisionFacets[j].basePlaneIndex * 4;
                if ((segment->triangleMasks[j] & mask & 0xFFFF) && (segment->triangleMasks[j] & mask & 0xFFFF0000) &&
                    segment->collisionPlanes[planeIndex + 1] > 0.5f) {
                    triangle = &segment->triangles[j];
                    maxY = minY = vertices[triangle->verticesArray[1]].y;
                    for (l = 1; l < 3; l++) {
                        y = vertices[triangle->verticesArray[l + 1]].y;
                        if (y < minY) {
                            minY = y;
                        } else if (y > maxY) {
                            maxY = y;
                        }
                    }
                    if (state->maxY >= minY && maxY >= state->minY) {
                        for (l = 0; l < 3; l++) {
                            points[l].x = vertices[triangle->verticesArray[l + 1]].x;
                            points[l].z = vertices[triangle->verticesArray[l + 1]].z;
                            points[l].edgeIndex = -1;
                        }
                        if (shadowBoxPolyOverlap(state->minX, state->minZ, state->maxX, state->maxZ, 3, points)) {
                            state->plane = (Vec4f *) &segment->collisionPlanes[planeIndex];
                            if (state->fadeStart > 0.0f) {
                                shadowYHeight(state, points);
                            }
                            numPoints = shadowClipPolygon(state, 3, points, 4, corners);
                            if (numPoints > 2) {
                                D_800F45F0_B2970[D_800F45E8_B2968].edgeFlags = 0;
                                for (k = 0; k < numPoints; k++) {
                                    if (points[k].edgeIndex < 0) {
                                        found = -1;
                                        l = 0;
                                        while (l < D_800F33D0_B1750 && found == -1) {
                                            if (D_800F33D8_B1758[l].x == points[k].x &&
                                                D_800F33D8_B1758[l].z == points[k].z) {
                                                found = l;
                                            }
                                            l++;
                                        }
                                        if (found == -1) {
                                            if (D_800F33D0_B1750 >= SHADOW_MAX_VERTICES) {
                                                D_800F33D0_B1750 = SHADOW_MAX_VERTICES - 1;
                                            }
                                            D_800F33D8_B1758[D_800F33D0_B1750].x = points[k].x;
                                            D_800F33D8_B1758[D_800F33D0_B1750].plane = state->plane;
                                            D_800F33D8_B1758[D_800F33D0_B1750].z = points[k].z;
                                            D_800F45F0_B2970[D_800F45E8_B2968].points[k] = D_800F33D0_B1750++;
                                        } else {
                                            D_800F45F0_B2970[D_800F45E8_B2968].points[k] = found;
                                        }
                                    } else {
                                        D_800F45F0_B2970[D_800F45E8_B2968].points[k] = points[k].edgeIndex;
                                        D_800F45F0_B2970[D_800F45E8_B2968].edgeFlags |= 1 << k;
                                    }
                                }
                                D_800F45F0_B2970[D_800F45E8_B2968].numPoints = numPoints;
                                D_800F45F0_B2970[D_800F45E8_B2968].surface = surface;
                                D_800F45E8_B2968++;
                                if (D_800F5AF8_B3E78 >= 0 && surface != D_800F5AF8_B3E78) {
                                    D_800F5AFC_B3E7C = 0;
                                }
                                D_800F5AF8_B3E78 = surface;
                            }
                        }
                    }
                }
            }
        }
    }
}

void shadowAddModelPolygons(ShadowState *state, Vec2f *corners) {
    ShadowObject **models;
    ShadowObject *other;
    ShadowObject *obj;
    ShadowPoint points[SHADOW_MAX_POLY_POINTS];
    f32 distances[SHADOW_MAX_HIT_MODELS];
    f32 dx;
    f32 dz;
    f32 min[2];
    f32 max[2];
    s32 j;
    s32 k;
    s32 l;
    s32 numPoints;
    s32 count;
    s32 numTriangles;
    s32 numModels;
    s32 minY;
    s32 maxY;
    s32 found;
    s32 i;
    s32 overlaps;
    s32 order[SHADOW_MAX_HIT_MODELS];

    obj = state->obj;
    min[0] = obj->trans.x_position - 20.0f;
    min[1] = obj->trans.z_position - 20.0f;
    max[0] = obj->trans.x_position + 20.0f;
    max[1] = obj->trans.z_position + 20.0f;
    models = hitGetHitModels(&numModels);
    count = 0;
    for (i = 0; i < numModels; i++) {
        other = models[i];
        if (other->hit->unkA & 1) {
            if (other->hitModel != NULL) {
                overlaps = TRUE;
                if (min[0] < other->hitModel->min.x && max[0] < other->hitModel->min.x) {
                    overlaps = FALSE;
                } else if (min[0] > other->hitModel->max.x && max[0] > other->hitModel->max.x) {
                    overlaps = FALSE;
                }
                if (min[1] < other->hitModel->min.z && max[1] < other->hitModel->min.z) {
                    overlaps = FALSE;
                } else if (min[1] > other->hitModel->max.z && max[1] > other->hitModel->max.z) {
                    overlaps = FALSE;
                }
                if (overlaps) {
                    dx = ((other->hitModel->max.x - other->hitModel->min.x) * 0.5f) - obj->trans.x_position;
                    dz = ((other->hitModel->max.z - other->hitModel->min.z) * 0.5f) - obj->trans.z_position;
                    order[count] = i;
                    dx = (dx * dx) + (dz * dz);
                    distances[count] = dx;
                    numTriangles = count;
                    while (numTriangles > 0 && distances[numTriangles] < distances[numTriangles - 1]) {
                        dx = distances[numTriangles];
                        distances[numTriangles] = distances[numTriangles - 1];
                        distances[numTriangles - 1] = dx;
                        k = order[numTriangles];
                        order[numTriangles] = order[numTriangles - 1];
                        order[numTriangles - 1] = k;
                        numTriangles--;
                    }
                    count++;
                    if (count >= SHADOW_MAX_HIT_MODELS - 1) {
                        i = numModels;
                    }
                }
            }
        }
    }
    for (i = 0; i < count; i++) {
        other = models[order[i]];
        if (obj != other) {
            numTriangles = shadowGetModelTriangles(other, D_800F48F0_B2C70, &D_800F52F0_B3670[D_800F5AF4_B3E74],
                                               state->minX, state->minZ, state->maxX, state->maxZ);
            for (j = 0; j < numTriangles; j++) {
                maxY = minY = D_800F48F0_B2C70[j].vertices[0].y;
                if (D_800F48F0_B2C70[j].vertices[1].y < minY) {
                    minY = D_800F48F0_B2C70[j].vertices[1].y;
                } else if (D_800F48F0_B2C70[j].vertices[1].y > maxY) {
                    maxY = D_800F48F0_B2C70[j].vertices[1].y;
                }
                if (D_800F48F0_B2C70[j].vertices[2].y < minY) {
                    minY = D_800F48F0_B2C70[j].vertices[2].y;
                } else if (D_800F48F0_B2C70[j].vertices[2].y > maxY) {
                    maxY = D_800F48F0_B2C70[j].vertices[2].y;
                }
                if (state->maxY >= minY && maxY >= state->minY) {
                    points[0].x = D_800F48F0_B2C70[j].vertices[0].x;
                    points[0].z = D_800F48F0_B2C70[j].vertices[0].z;
                    points[0].edgeIndex = -1;
                    points[1].x = D_800F48F0_B2C70[j].vertices[1].x;
                    points[1].z = D_800F48F0_B2C70[j].vertices[1].z;
                    points[1].edgeIndex = -1;
                    points[2].x = D_800F48F0_B2C70[j].vertices[2].x;
                    points[2].z = D_800F48F0_B2C70[j].vertices[2].z;
                    points[2].edgeIndex = -1;
                    state->plane = &(&D_800F52F0_B3670[D_800F5AF4_B3E74])[j];
                    // IDO allocates .5f separately from the 0.5f above. The matching registers need two constants.
                    if ((&D_800F52F0_B3670[D_800F5AF4_B3E74])[j].y > .5f) {
                        if (state->fadeStart > 0.0f) {
                            shadowYHeight(state, points);
                        }
                        numPoints = shadowClipPolygon(state, 3, points, 4, corners);
                        if (numPoints > 2) {
                            D_800F45F0_B2970[D_800F45E8_B2968].edgeFlags = 0;
                            for (k = 0; k < numPoints; k++) {
                                if (points[k].edgeIndex < 0) {
                                    found = -1;
                                    l = 0;
                                    while (l < D_800F33D0_B1750 && found == -1) {
                                        if (D_800F33D8_B1758[l].x == points[k].x &&
                                            D_800F33D8_B1758[l].z == points[k].z) {
                                            found = l;
                                        }
                                        l++;
                                    }
                                    if (found == -1) {
                                        if (D_800F33D0_B1750 >= SHADOW_MAX_VERTICES) {
                                            D_800F33D0_B1750 = SHADOW_MAX_VERTICES - 1;
                                        }
                                        D_800F33D8_B1758[D_800F33D0_B1750].x = points[k].x;
                                        D_800F33D8_B1758[D_800F33D0_B1750].plane = state->plane;
                                        D_800F33D8_B1758[D_800F33D0_B1750].z = points[k].z;
                                        D_800F45F0_B2970[D_800F45E8_B2968].points[k] = D_800F33D0_B1750++;
                                    } else {
                                        D_800F45F0_B2970[D_800F45E8_B2968].points[k] = found;
                                    }
                                } else {
                                    D_800F45F0_B2970[D_800F45E8_B2968].points[k] = points[k].edgeIndex;
                                    D_800F45F0_B2970[D_800F45E8_B2968].edgeFlags |= 1 << k;
                                }
                            }
                            D_800F45F0_B2970[D_800F45E8_B2968].numPoints = numPoints;
                            D_800F45F0_B2970[D_800F45E8_B2968].surface = 0;
                            D_800F45E8_B2968++;
                        }
                    }
                }
            }
            D_800F5AF4_B3E74 += numTriangles;
        }
    }
}

s32 shadowClipPolygon(ShadowState *state, s32 numPoints, ShadowPoint *points, s32 numCorners, Vec2f *corners) {
    ShadowPoint buffer[SHADOW_MAX_POLY_POINTS];
    ShadowPoint *src;
    ShadowPoint *dst;
    ShadowPoint *temp;
    ShadowEdgeVertex *edge;
    s32 i;
    s32 j;
    s32 next;
    s32 count;
    s32 numEdges;
    s32 index;
    s32 found;
    s32 numSides;
    s32 pad;
    f32 a;
    f32 b;
    f32 c;
    f32 d0;
    f32 d1;
    f32 t;

    src = points;
    dst = buffer;
    numSides = numPoints;
    i = 0;
    while (i < numCorners && numSides >= 3) {
        next = i + 1;
        if (next >= numCorners) {
            next = 0;
        }
        b = corners[next].y;
        b -= corners[i].y;
        a = corners[next].x - corners[i].x;
        a = -a;
        if (corners[i].x < corners[next].x) {
            c = -((b * corners[i].x) + (corners[i].y * a));
        } else {
            c = -((b * corners[next].x) + (corners[next].y * a));
        }
        for (j = 0, count = 0; j < numSides; j++) {
            next = j + 1;
            if (next >= numSides) {
                next = 0;
            }
            d0 = (b * src[j].x) + (src[j].z * a) + c;
            d1 = (b * src[next].x) + (src[next].z * a) + c;
            if ((d0 >= 0.0f && d1 < 0.0f) || (d0 < 0.0f && d1 >= 0.0f)) {
                found = -1;
                numEdges = D_800F35D8_B1958[i];
                index = i * SHADOW_MAX_VERTICES;
                edge = &D_800F35E8_B1968[0][index];
                for (; numEdges > 0; numEdges--) {
                    if ((edge->x1 == src[j].x && edge->z1 == src[j].z && edge->x2 == src[next].x &&
                         edge->z2 == src[next].z) ||
                        (edge->x1 == src[next].x && edge->z1 == src[next].z && edge->x2 == src[j].x &&
                         edge->z2 == src[j].z)) {
                        found = index;
                        break;
                    }
                    edge++;
                    index++;
                }
                if (found >= 0) {
                    dst[count].edgeIndex = found;
                    dst[count].x = edge->x;
                    dst[count].z = edge->z;
                    count++;
                    if (count >= SHADOW_MAX_POLY_POINTS) {
                        return 0;
                    }
                } else {
                    t = d0 / (d0 - d1);
                    dst[count].x = src[j].x + (t * (src[next].x - src[j].x));
                    dst[count].z = src[j].z + (t * (src[next].z - src[j].z));
                    edge->x1 = src[j].x;
                    edge->z1 = src[j].z;
                    edge->x2 = src[next].x;
                    edge->z2 = src[next].z;
                    edge->x = dst[count].x;
                    edge->z = dst[count].z;
                    edge->plane = state->plane;
                    dst[count].edgeIndex = index;
                    count++;
                    if (count >= SHADOW_MAX_POLY_POINTS) {
                        return 0;
                    }
                    D_800F35D8_B1958[i]++;
                }
            }
            if (d1 <= 0) {
                dst[count].edgeIndex = src[next].edgeIndex;
                dst[count].x = src[next].x;
                dst[count].z = src[next].z;
                count++;
                if (count >= SHADOW_MAX_POLY_POINTS) {
                    return 0;
                }
            }
        }
        temp = src;
        src = dst;
        numSides = count;
        i++;
        dst = temp;
    }
    if (numSides >= 3) {
        if (src != points) {
            for (j = 0; j < numSides; j++) {
                points[j].x = src[j].x;
                points[j].z = src[j].z;
                points[j].edgeIndex = src[j].edgeIndex;
            }
        }
    } else {
        numSides = 0;
    }
    return numSides;
}

s32 shadowBuildGeometry(ShadowState *state, ShadowLight *light, ObjectShadow *shadow) {
    s32 i;
    s32 j;
    u32 texCoords[10];
    s32 alpha;
    s32 flags;
    s32 numVertices;
    s32 vertexCount;
    s32 triangleCount;
    s32 batchCount;
    Vertex *vertex;
    Triangle *triangle;
    ShadowBatch *batch;
    ShadowPolygon *polygon;
    u8 *points;
    f32 sine;
    f32 cosine;
    f32 opacity;
    f32 distance;
    f32 scaleU;
    f32 scaleV;
    f32 halfWidth;
    f32 halfLength;
    f32 originX;
    f32 originZ;
    f32 x;
    f32 y;
    f32 z;

    if (shadow->flags & 0x20) {
        sine = 0.0f;
        cosine = 1.0f;
    } else if (light != NULL) {
        sine = Sinf(light->yaw);
        cosine = Cosf(light->yaw);
    } else {
        sine = Sinf(state->obj->trans.rotation.y_rotation);
        cosine = Cosf(state->obj->trans.rotation.y_rotation);
    }
    opacity = 255.0f;
    scaleU = (state->texture->width << 4) / state->halfWidth;
    scaleV = (state->texture->height << 5) / (state->halfLength + state->castLength);
    halfWidth = state->halfWidth;
    halfLength = state->halfLength;
    if (state->fadeStart > 0.0f) {
        distance = state->obj->trans.y_position - state->highestY;
        if (state->fadeStart < distance) {
            opacity *= 1.0f - ((distance - state->fadeStart) / state->fadeRange);
            if (opacity < 0.0f) {
                opacity = 0.0f;
            }
        }
        if (distance > 0.0f) {
            y = (distance / state->obj->header->unk58) + 1.0f;
            scaleU *= y;
            halfWidth /= y;
            scaleV *= y;
            halfLength /= y;
        }
    }
    alpha = opacity * D_800F5AF0_B3E70;
    if (light != NULL) {
        alpha = (light->intensity * alpha) >> 8;
    }
    numVertices = 25;
    vertexCount = D_800A0EBC_A1ABC;
    triangleCount = D_800A0EC0_A1AC0;
    batchCount = D_800A0EC4_A1AC4;
    originX = state->obj->trans.x_position;
    originZ = state->obj->trans.z_position;
    vertex = &D_800A0EB0_A1AB0[vertexCount];
    triangle = &D_800A0EB4_A1AB4[triangleCount];
    batch = &D_800A0EB8_A1AB8[batchCount];
    polygon = D_800F45F0_B2970;
    for (i = 0; i < D_800F45E8_B2968; i++) {
        if (polygon->numPoints + numVertices >= 24) {
            batch->texture = state->texture;
            batch->verticesOffset = vertexCount;
            batch->trianglesOffset = triangleCount;
            batch++;
            batchCount++;
            numVertices = 0;
        }
        if (batchCount >= D_800F5B08_B3E88) {
            return FALSE;
        }
        points = (u8 *) polygon;
        flags = polygon->edgeFlags;
        for (j = 0; j < polygon->numPoints; j++) {
            if (flags & 1) {
                x = D_800F35E8_B1968[0][points[2]].x;
                y = D_800F35E8_B1968[0][points[2]].y;
                z = D_800F35E8_B1968[0][points[2]].z;
            } else {
                x = D_800F33D8_B1758[points[2]].x;
                y = D_800F33D8_B1758[points[2]].y;
                z = D_800F33D8_B1758[points[2]].z;
            }
            flags >>= 1;
            vertex->x = x;
            vertex->y = state->yOffset + y;
            vertex->z = z;
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = alpha;
            vertex++;
            vertexCount++;
            if (vertexCount >= D_800F5B00_B3E80) {
                return FALSE;
            }
            points++;
            x -= originX;
            z -= originZ;
            y = x;
            x = (x * cosine) - (z * sine);
            z = (z * cosine) + (y * sine);
            texCoords[j] = ((s16) ((z + halfLength) * scaleV) & 0xFFFF) | ((s32) (scaleU * (x + halfWidth)) << 16);
        }
        for (j = 1; j < polygon->numPoints - 1; j++) {
            triangle->flags = 0;
            triangle->vi0 = numVertices + j;
            triangle->vi1 = numVertices + j + 1;
            triangle->vi2 = numVertices;
            triangle->uv0.texCoords = texCoords[j];
            triangle->uv1.texCoords = texCoords[j + 1];
            triangle->uv2.texCoords = texCoords[0];
            triangle++;
            triangleCount++;
            if (triangleCount >= D_800F5B04_B3E84) {
                return FALSE;
            }
        }
        numVertices += polygon->numPoints;
        polygon++;
    }
    D_800A0EBC_A1ABC = vertexCount;
    D_800A0EC0_A1AC0 = triangleCount;
    D_800A0EC4_A1AC4 = batchCount;
    return TRUE;
}

void shadowUpdateObjectBrightness(ShadowObject *obj) {
    s32 maxY;
    s32 minY;
    s32 block;
    s32 y;
    s32 lowest;
    s32 highest;
    s32 i;
    s32 j;
    s32 found;
    s32 surface;
    s32 mask;
    Vertex *vertices;
    Triangle *triangle;
    ShadowTrackSegment *segment;

    maxY = (s32) obj->trans.y_position + obj->header->maxY;
    minY = (s32) obj->trans.y_position + obj->header->minY;
    found = FALSE;
    block = obj->blockIndex;
    if (block != -1) {
        mask = getXZCompareMask(&D_800F5B0C_B3E8C->boundingBoxes[block], obj->trans.x_position - 16.0f,
                                obj->trans.z_position - 16.0f, obj->trans.x_position + 16.0f,
                                obj->trans.z_position + 16.0f);
        segment = &D_800F5B0C_B3E8C->segments[block];
        for (i = 0; i < segment->numberOfBatches && !found; i++) {
            if (!(segment->batches[i].flags & 0x3480)) {
                surface = (segment->batches[i].flags >> 22) & 7;
                vertices = &segment->vertices[segment->batches[i].verticesOffset];
                for (j = segment->batches[i].facesOffset; j < segment->batches[i + 1].facesOffset && !found; j++) {
                    y = segment->triangleMasks[j] & mask;
                    if ((y & 0xFFFF) && ((u32) y >> 16)) {
                        triangle = &segment->triangles[j];
                        highest = lowest = vertices[triangle->verticesArray[1]].y;
                        for (block = 1; block < 3; block++) {
                            y = vertices[triangle->verticesArray[block + 1]].y;
                            if (y < lowest) {
                                lowest = y;
                            } else if (y > highest) {
                                highest = y;
                            }
                        }
                        if (highest >= minY && lowest <= maxY) {
                            if (mathXZInTri(obj->trans.x_position, obj->trans.z_position,
                                            &vertices[triangle->verticesArray[1]],
                                            &vertices[triangle->verticesArray[2]],
                                            &vertices[triangle->verticesArray[3]])) {
                                found = TRUE;
                                obj->lighting->brightness +=
                                    (1.0f - D_800A0ED4_A1AD4[surface] - obj->lighting->brightness) *
                                    D_800F5B14_B3E94;
                            }
                        }
                    }
                }
            }
        }
    }
}

s32 shadowGetModelTriangles(ShadowObject *obj, ShadowModelTriangle *triangles, Vec4f *planes, f32 minX, f32 minZ, f32 maxX,
                        f32 maxZ) {
    ShadowPoint points[SHADOW_MAX_POLY_POINTS];
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ShadowModelCollision *collision;
    Triangle *triangle; // Unused
    ShadowModelTriangle *outTriangle;
    Vec4f *outPlane;
    ModelVertex *vertex;
    f32 *modelPlanes;
    f32 (*inverseMatrix)[4];
    f32 (*matrix)[4];
    f32 x;
    f32 y;
    f32 z;
    f32 plane[4];
    s32 k;
    s32 i;
    s32 j;
    s32 lastFace;
    s32 pad; // Unused
    s32 verticesOffset;
    s32 count;
    s32 index;
    s32 facetOffset;

    modInst = obj->models[obj->hitModel->modelIndex];
    model = modInst->objModel;
    if (modInst->unkC != NULL) {
        collision = (ShadowModelCollision *) modInst->unkC;
    } else {
        collision = model->unk60;
    }
    inverseMatrix = obj->hitModel->inverseMatrices[obj->hitModel->matrixIndex];
    matrix = obj->hitModel->matrices[obj->hitModel->matrixIndex];
    modelPlanes = collision->planes;
    outTriangle = triangles;
    outPlane = planes;
    count = 0;
    for (i = 0; i < model->numberOfBatches; i++) {
        if (!(model->batches[i].flags & 0x1C80)) {
            verticesOffset = model->batches[i].verticesOffset;
            index = model->batches[i].facesOffset;
            lastFace = model->batches[i + 1].facesOffset;
            if (index < lastFace) {
                j = index;
                facetOffset = index * sizeof(ShadowModelFacet);
                do {
                    index = ((ShadowModelFacet *) ((u8 *) collision->facets + facetOffset))->planeIndex;
                    matrixTransposeVectorMultiply(inverseMatrix, (Vec4f *) &modelPlanes[index * 4], (Vec4f *) plane);
                    if (plane[1] * obj->trans.scale > 0.5f) {
                        for (k = 0; k < 3; k++) {
                            vertex = &modInst->unk4[model->unk20[j].verticesArray[k + 1] + verticesOffset];
                            x = vertex->x;
                            y = vertex->y;
                            z = vertex->z;
                            mathMtxXFMF(matrix, x, y, z, &points[k].x, &points[k].y, &points[k].z);
                        }
                        if (shadowBoxPolyOverlap(minX, minZ, maxX, maxZ, 3, points)) {
                            outTriangle->vertices[0].x = points[0].x;
                            outTriangle->vertices[0].y = points[0].y;
                            outTriangle->vertices[0].z = points[0].z;
                            outTriangle->vertices[1].x = points[1].x;
                            outTriangle->vertices[1].y = points[1].y;
                            outTriangle->vertices[1].z = points[1].z;
                            outTriangle->vertices[2].x = points[2].x;
                            outTriangle->vertices[2].y = points[2].y;
                            outTriangle->vertices[2].z = points[2].z;
                            outTriangle++;
                            outPlane->x = plane[0] * obj->trans.scale;
                            outPlane->y = plane[1] * obj->trans.scale;
                            outPlane->z = plane[2] * obj->trans.scale;
                            outPlane->w = plane[3] * obj->trans.scale;
                            outPlane++;
                            count++;
                        }
                    }
                    j++;
                    facetOffset += sizeof(ShadowModelFacet);
                } while (j < lastFace);
            }
        }
    }
    return count;
}
