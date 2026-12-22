// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc2 rl_mmAlloc2
#define mmAlign4 rl_mmAlign4
#define mmFree rl_mmFree
#define mmGetDelay rl_mmGetDelay
#define mmSetDelay rl_mmSetDelay
#define mmAllocAtAddr rl_mmAllocAtAddr

#include "common.h"
#include "memory.h"

#define PHIT_BUFFER_SIZE 0x8000
#define PHIT_USE_INSTANCE 4
#define BATCH_NO_PHIT 0x880
#define EDGE_REVERSED 0x8000

// Triangle vertex indices follow the flags byte.
#define TRI_VERTEX(tri, corner) ((tri)->verticesArray[(corner) + 1])

/* Size: 0x10 bytes */
typedef struct PhitBatch {
    /* 0x00 */ u8 pad0[6];
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ s32 flags;
} PhitBatch;

/* Size: 0x0E bytes */
typedef struct PhitFacet {
    /* 0x00 */ u16 basePlane;
    /* 0x02 */ u16 edgePlanes[3];
    /* 0x08 */ u16 neighbours[3];
} PhitFacet;

/* Size: 0x14 bytes */
typedef struct Phit {
    /* 0x00 */ PhitFacet *facets;
    /* 0x04 */ s32 *cellMasks;
    /* 0x08 */ u8 *edgeFlags;
    /* 0x0C */ f32 *planes;
    /* 0x10 */ s16 facePlaneCount;
    /* 0x12 */ s16 edgePlaneCount;
} Phit;

typedef struct PhitModel {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ s16 numberOfTriangles;
    /* 0x16 */ s16 numberOfBatches;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ Vertex *vertices;
    /* 0x20 */ Triangle *triangles;
    /* 0x24 */ PhitBatch *batches;
    /* 0x28 */ u8 pad28[0x26];
    /* 0x4E */ s8 numberOfAnimations;
    /* 0x4F */ u8 pad4F[0x11];
    /* 0x60 */ Phit *phit;
} PhitModel;

typedef struct PhitModelInstance {
    /* 0x00 */ PhitModel *model;
    /* 0x04 */ Vertex *vertices;
    /* 0x08 */ u8 pad8[4];
    /* 0x0C */ Phit *phit;
    /* 0x10 */ u8 pad10[0x7C];
    /* 0x8C */ s16 minX;
    /* 0x8E */ s16 minY;
    /* 0x90 */ s16 minZ;
    /* 0x92 */ s16 maxX;
    /* 0x94 */ s16 maxY;
    /* 0x96 */ s16 maxZ;
} PhitModelInstance;

typedef struct PhitObjectHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 numberOfModels;
    /* 0x20 */ u8 pad20[0x51];
    /* 0x71 */ s8 phitModelIndex;
} PhitObjectHeader;

typedef struct PhitObject {
    /* 0x00 */ u8 pad0[0x40];
    /* 0x40 */ PhitObjectHeader *header;
    /* 0x44 */ u8 pad44[0x28];
    /* 0x6C */ PhitModelInstance **modelInstances;
} PhitObject;

extern f32 rl_sqrtf(f32 value);

void modPhitBuildData(PhitModelInstance *instance, PhitModel *model, Phit **phit);
void modPhitCalcPlanes(PhitModelInstance *instance, PhitModel *model, Phit *phit);
void modPhitLinkNeighbours(PhitModelInstance *instance, PhitModel *model, Phit *phit);
s32 modPhitFindAdjacentFace(PhitModelInstance *instance, PhitModel *model, s32 face, s32 vertexA, s32 vertexB,
                                     s32 *batchOut, s32 *edgeOut);
s32 modPhitCompareEdges(Vertex *vertices, s32 vertexA, s32 vertexB, s32 vertexC, s32 vertexD);
void modPhitCalcCellMasks(PhitModelInstance *instance, PhitModel *model, Phit *phit);
s32 modPhitFindFaceEdge(PhitModelInstance *instance, PhitModel *model, s32 face, Vertex *vertexA,
                                     Vertex *vertexB);

void modPhitInit(PhitObject *obj, s32 flags) {
    s32 i;
    PhitModelInstance *instance;
    PhitModel *model;

    if (obj->header->phitModelIndex >= 0) {
        instance = obj->modelInstances[obj->header->phitModelIndex];
        model = instance->model;
        if (flags & PHIT_USE_INSTANCE) {
            modPhitBuildData(instance, model, &instance->phit);
        } else {
            modPhitBuildData(instance, model, &model->phit);
        }
    } else {
        for (i = 0; i < obj->header->numberOfModels; i++) {
            instance = obj->modelInstances[i];
            model = instance->model;
            if (flags & PHIT_USE_INSTANCE) {
                modPhitBuildData(instance, model, &instance->phit);
            } else {
                modPhitBuildData(instance, model, &model->phit);
            }
        }
    }
}

// Build the data in a scratch allocation, then shrink it in place.
void modPhitBuildData(PhitModelInstance *instance, PhitModel *model, Phit **phit) {
    s32 i;
    s32 *word;
    u8 *cursor;
    u8 *buffer;
    s32 planeCount;
    s32 size;
    s32 savedDelay;

    if (model->numberOfAnimations != 0 || *phit != NULL) {
        return;
    }
    buffer = (u8 *) mmAlloc2(PHIT_BUFFER_SIZE, COLOUR_TAG_RED);
    if (buffer != NULL) {
        word = (s32 *) buffer;
        i = PHIT_BUFFER_SIZE / 4;
        do {
            *word++ = 0;
            i--;
        } while (i != 0);
        *phit = (Phit *) buffer;
        (*phit)->facets = (PhitFacet *) (buffer + sizeof(Phit));
        cursor = buffer;
        cursor += model->numberOfTriangles * sizeof(PhitFacet);
        cursor = mmAlign4(cursor + sizeof(Phit));
        (*phit)->cellMasks = (s32 *) cursor;
        cursor += model->numberOfTriangles * sizeof(s32);
        (*phit)->edgeFlags = cursor;
        cursor += model->numberOfTriangles;
        cursor = mmAlign4(cursor);
        modPhitLinkNeighbours(instance, model, *phit);
        planeCount = (*phit)->edgePlaneCount + (*phit)->facePlaneCount;
        (*phit)->planes = (f32 *) cursor;
        cursor += planeCount * (4 * sizeof(f32));
        size = cursor - buffer;
        if (size > PHIT_BUFFER_SIZE) {
            mmFree(*phit);
            *phit = NULL;
        } else {
            savedDelay = mmGetDelay();
            mmSetDelay(0);
            mmFree(buffer);
            mmAllocAtAddr(size, buffer, COLOUR_TAG_RED);
            mmSetDelay(savedDelay);
            modPhitCalcPlanes(instance, model, *phit);
            modPhitCalcCellMasks(instance, model, *phit);
        }
    }
}

// Calculate the face planes and the planes that bound each edge.
void modPhitCalcPlanes(PhitModelInstance *instance, PhitModel *model, Phit *phit) {
    Vertex *vertex;
    f32 *facePlane;
    f32 *neighbourPlane;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 x3;
    f32 y3;
    f32 z3;
    f32 a;
    f32 b;
    f32 c;
    f32 length;
    f32 dot;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 distance;
    f32 run;
    f32 height;
    s32 neighbour;
    s32 j;
    s32 firstFace;
    s32 lastFace;
    s32 verticesOffset;
    s32 i;
    s32 first;
    s32 next;
    s32 last;
    s32 vertexA;
    s32 vertexB;
    s32 vertexC;
    s32 k;
    s32 planeCount;
    s32 facePlaneCount;
    s32 base;
    s32 edge;
    s32 index;
    s32 planeIndex;

    planeCount = 0;
    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        for (j = firstFace; j < lastFace; j++) {
            if (!(model->triangles[j].flags & TRI_FLAG_80)) {
                vertex = &instance->vertices[model->triangles[j].vi0 + verticesOffset];
                x1 = vertex->x;
                y1 = vertex->y;
                z1 = vertex->z;
                vertex = &instance->vertices[model->triangles[j].vi1 + verticesOffset];
                x2 = vertex->x;
                y2 = vertex->y;
                z2 = vertex->z;
                vertex = &instance->vertices[model->triangles[j].vi2 + verticesOffset];
                x3 = vertex->x;
                y3 = vertex->y;
                z3 = vertex->z;
                a = (y2 - y1) * (z3 - z2) - (z2 - z1) * (y3 - y2);
                b = (z2 - z1) * (x3 - x2) - (x2 - x1) * (z3 - z2);
                c = (x2 - x1) * (y3 - y2) - (y2 - y1) * (x3 - x2);
                length = rl_sqrtf(a * a + b * b + c * c);
                if (length > 0.0f) {
                    a /= length;
                    b /= length;
                    c /= length;
                }
                index = planeCount << 2;
                phit->planes[index + 0] = a;
                phit->planes[index + 1] = b;
                phit->planes[index + 2] = c;
                phit->planes[index + 3] = -(x1 * a + y1 * b + z1 * c);
                planeCount++;
                phit->facets[j].edgePlanes[0] = phit->facets[j].neighbours[0];
                phit->facets[j].edgePlanes[1] = phit->facets[j].neighbours[1];
                phit->facets[j].edgePlanes[2] = phit->facets[j].neighbours[2];
                phit->edgeFlags[j] &= 0xF8;
            }
        }
    }

    facePlaneCount = planeCount;
    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        if (model->batches[i].flags & BATCH_NO_PHIT) {
            lastFace = firstFace - 1;
        }
        for (j = firstFace; j < lastFace; j++) {
            if (!(model->triangles[j].flags & TRI_FLAG_80)) {
                base = phit->facets[j].basePlane;
                facePlane = &phit->planes[base * 4];
                a = phit->planes[base * 4 + 0];
                b = phit->planes[base * 4 + 1];
                c = phit->planes[base * 4 + 2];
                for (k = 0; k < 3; k++) {
                    first = k;
                    next = first + 1;
                    if (next >= 3) {
                        next = 0;
                    }
                    last = next + 1;
                    if (last >= 3) {
                        last = 0;
                    }
                    vertexA = TRI_VERTEX(&model->triangles[j], first) + verticesOffset;
                    vertexB = TRI_VERTEX(&model->triangles[j], next) + verticesOffset;
                    vertexC = TRI_VERTEX(&model->triangles[j], last) + verticesOffset;
                    neighbour = phit->facets[j].edgePlanes[k];
                    if (neighbour < facePlaneCount) {
                        index = neighbour * 4;
                        neighbourPlane = &phit->planes[index];
                        nx = phit->planes[index + 0] + a;
                        ny = phit->planes[index + 1] + b;
                        nz = phit->planes[index + 2] + c;
                        vertex = &instance->vertices[vertexA];
                        x1 = vertex->x;
                        y1 = vertex->y;
                        z1 = vertex->z;
                        vertex = &instance->vertices[vertexB];
                        x2 = vertex->x;
                        y2 = vertex->y;
                        z2 = vertex->z;
                        x3 = nx * 10.0f + x1;
                        y3 = ny * 10.0f + y1;
                        z3 = nz * 10.0f + z1;
                        nx = (y2 - y1) * (z3 - z2) - (z2 - z1) * (y3 - y2);
                        ny = (z2 - z1) * (x3 - x2) - (x2 - x1) * (z3 - z2);
                        nz = (x2 - x1) * (y3 - y2) - (y2 - y1) * (x3 - x2);
                        length = rl_sqrtf(nx * nx + ny * ny + nz * nz);
                        if (length > 0.0f) {
                            nx /= length;
                            ny /= length;
                            nz /= length;
                        }
                        if (neighbour != base) {
                            for (edge = 0; edge < 3; edge++) {
                                if (base == phit->facets[neighbour].edgePlanes[edge]) {
                                    phit->facets[neighbour].edgePlanes[edge] = planeCount | EDGE_REVERSED;
                                }
                            }
                            vertex = &instance->vertices[vertexC];
                            x3 = vertex->x;
                            y3 = vertex->y;
                            z3 = vertex->z;
                            distance = x3 * neighbourPlane[0] + y3 * neighbourPlane[1] + z3 * neighbourPlane[2] +
                                       neighbourPlane[3];
                            if (distance < 0.0f) {
                                phit->edgeFlags[j] |= 1 << k;
                            }
                            dot = facePlane[0] * neighbourPlane[0] + facePlane[1] * neighbourPlane[1] +
                                  facePlane[2] * neighbourPlane[2];
                            if (dot < 0.0f) {
                                height = y2 - y1;
                                if (y2 < y1) {
                                    height = -height;
                                }
                                run = rl_sqrtf((x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1));
                                if (run >= height) {
                                    model->triangles[j].flags |= (1 << k) << 2;
                                }
                            }
                        } else {
                            phit->edgeFlags[j] |= 1 << k;
                        }
                        phit->facets[j].edgePlanes[k] = planeCount;
                        planeIndex = planeCount << 2;
                        phit->planes[planeIndex + 0] = nx;
                        phit->planes[planeIndex + 1] = ny;
                        phit->planes[planeIndex + 2] = nz;
                        phit->planes[planeIndex + 3] = -(x1 * nx + y1 * ny + z1 * nz);
                        planeCount++;
                    }
                }
            }
        }
    }
}

// Find the face across every edge and allocate one plane per shared edge.
void modPhitLinkNeighbours(PhitModelInstance *instance, PhitModel *model, Phit *phit) {
    s32 planeCount;
    s32 i;
    s32 j;
    s32 verticesOffset;
    s32 firstFace;
    s32 lastFace;
    s32 k;
    s32 next;
    s32 neighbour;
    s32 vertexA;
    s32 vertexB;
    s32 neighbourEdge;
    s32 neighbourBatch;
    s32 base;
    s32 facePlaneCount;
    s32 reverseEdge;
    s32 edge;
    s32 face;

    planeCount = 0;
    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        for (j = firstFace; j < lastFace; j++) {
            if (!(model->triangles[j].flags & TRI_FLAG_80)) {
                phit->facets[j].basePlane = j;
                phit->edgeFlags[j] = 0;
                for (k = 0; k < 3; k++) {
                    neighbour = k + 1;
                    if (neighbour >= 3) {
                        neighbour = 0;
                    }
                    vertexA = TRI_VERTEX(&model->triangles[j], k) + verticesOffset;
                    vertexB = TRI_VERTEX(&model->triangles[j], neighbour) + verticesOffset;
                    face = modPhitFindAdjacentFace(instance, model, j, vertexA, vertexB, &neighbourBatch,
                                                            &neighbourEdge);
                    if (face != -1) {
                        phit->facets[j].neighbours[k] = face;
                    } else {
                        phit->facets[j].neighbours[k] = j;
                    }
                }
                planeCount++;
                phit->facets[j].edgePlanes[0] = phit->facets[j].neighbours[0];
                phit->facets[j].edgePlanes[1] = phit->facets[j].neighbours[1];
                phit->facets[j].edgePlanes[2] = phit->facets[j].neighbours[2];
            }
        }
    }

    facePlaneCount = planeCount;
    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        if (model->batches[i].flags & BATCH_NO_PHIT) {
            lastFace = firstFace - 1;
        }
        for (j = firstFace; j < lastFace; j++) {
            if (!(model->triangles[j].flags & TRI_FLAG_80)) {
                base = phit->facets[j].basePlane;
                for (k = 0; k < 3; k++) {
                    next = k + 1;
                    if (next >= 3) {
                        next = 0;
                    }
                    neighbour = phit->facets[j].edgePlanes[k];
                    if (neighbour < facePlaneCount) {
                        vertexA = TRI_VERTEX(&model->triangles[j], k) + verticesOffset;
                        vertexB = TRI_VERTEX(&model->triangles[j], next) + verticesOffset;
                        if ((model->triangles[j].flags & 1) && (model->triangles[neighbour].flags & 2)) {
                            reverseEdge = modPhitFindFaceEdge(
                                instance, model, neighbour, &model->vertices[vertexA], &model->vertices[vertexB]);
                            model->triangles[j].flags &= ~1;
                            phit->edgeFlags[neighbour] |= 1 << (reverseEdge + 3);
                        } else if ((model->triangles[j].flags & 2) && (model->triangles[neighbour].flags & 1)) {
                            model->triangles[neighbour].flags &= ~1;
                            phit->edgeFlags[j] |= 1 << (k + 3);
                        }
                        if (neighbour != base) {
                            for (edge = 0; edge < 3; edge++) {
                                if (base == phit->facets[neighbour].edgePlanes[edge]) {
                                    phit->facets[neighbour].edgePlanes[edge] = planeCount | EDGE_REVERSED;
                                }
                            }
                        }
                        phit->facets[j].edgePlanes[k] = planeCount;
                        planeCount++;
                    }
                }
            }
        }
    }
    phit->facePlaneCount = facePlaneCount;
    phit->edgePlaneCount = planeCount - facePlaneCount;
}

// Find another face that shares the edge.
s32 modPhitFindAdjacentFace(PhitModelInstance *instance, PhitModel *model, s32 face, s32 vertexA, s32 vertexB,
                                     s32 *batchOut, s32 *edgeOut) {
    s32 i;
    s32 lastFace;
    s32 firstFace;
    s32 verticesOffset;
    s32 j;
    s32 k;
    s32 next;
    s32 vertexC;
    s32 vertexD;

    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        if (model->batches[i].flags & BATCH_NO_PHIT) {
            lastFace = firstFace - 1;
        }
        for (j = firstFace; j < lastFace; j++) {
            if (!(model->triangles[j].flags & TRI_FLAG_80) && j != face) {
                for (k = 0; k < 3; k++) {
                    next = k + 1;
                    if (next >= 3) {
                        next = 0;
                    }
                    vertexC = TRI_VERTEX(&model->triangles[j], k) + verticesOffset;
                    vertexD = TRI_VERTEX(&model->triangles[j], next) + verticesOffset;
                    if (modPhitCompareEdges(instance->vertices, vertexA, vertexB, vertexC, vertexD)) {
                        *edgeOut = k;
                        *batchOut = i;
                        return j;
                    }
                }
            }
        }
    }
    return -1;
}

#define WITHIN_ONE(value, target) ((value) > (target) - 1 && (value) < (target) + 1)
#define SAME_POSITION(v1, v2) \
    (WITHIN_ONE((v1)->x, (v2)->x) && WITHIN_ONE((v1)->y, (v2)->y) && WITHIN_ONE((v1)->z, (v2)->z))

// Return 1 for shared vertices and 2 for separate vertices at the same positions.
s32 modPhitCompareEdges(Vertex *vertices, s32 vertexA, s32 vertexB, s32 vertexC, s32 vertexD) {
    Vertex *a;
    Vertex *b;
    Vertex *c;
    Vertex *d;

    if ((vertexA == vertexC && vertexB == vertexD) || (vertexA == vertexD && vertexB == vertexC)) {
        return 1;
    }
    a = &vertices[vertexA];
    b = &vertices[vertexB];
    c = &vertices[vertexC];
    d = &vertices[vertexD];
    if (SAME_POSITION(a, c)) {
        if (SAME_POSITION(b, d)) {
            return 2;
        }
    } else if (SAME_POSITION(a, d)) {
        if (SAME_POSITION(b, c)) {
            return 2;
        }
    }
    return 0;
}

// Divide the bounding box into eight slices per axis and record those each face touches.
void modPhitCalcCellMasks(PhitModelInstance *instance, PhitModel *model, Phit *phit) {
    s32 k;
    s32 j;
    s32 firstFace;
    s32 lastFace;
    s32 verticesOffset;
    s32 i;
    s32 mask;
    s32 bit;
    s16 x;
    s16 y;
    s16 z;
    s16 maxX;
    s16 minX;
    s16 maxY;
    s16 minY;
    s16 maxZ;
    s16 minZ;
    s16 low;
    s16 high;
    s16 step;
    s32 min;
    s32 max;
    Vertex *vertex;

    for (i = 0; i < model->numberOfBatches; i++) {
        firstFace = model->batches[i].facesOffset;
        verticesOffset = model->batches[i].verticesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        if (model->batches[i].flags & BATCH_NO_PHIT) {
            lastFace = firstFace - 1;
        }
        for (j = firstFace; j < lastFace; j++) {
            if (model->triangles[j].flags & TRI_FLAG_80) {
                phit->cellMasks[j] = 0;
            } else {
                maxX = -32000;
                maxY = -32000;
                maxZ = -32000;
                minX = 32000;
                minY = 32000;
                minZ = 32000;
                for (k = 0; k < 3; k++) {
                    vertex = &instance->vertices[TRI_VERTEX(&model->triangles[j], k) + verticesOffset];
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
                mask = 0;
                bit = 1;
                min = instance->minX;
                max = instance->maxX;
                step = ((max - min) >> 3) + 1;
                high = step + min;
                low = min;
                for (x = 0; x < 8; x++) {
                    if (high >= minX && low <= maxX) {
                        mask |= bit;
                    }
                    high += step;
                    low += step;
                    bit <<= 1;
                }
                min = instance->minZ;
                max = instance->maxZ;
                step = ((max - min) >> 3) + 1;
                high = step + min;
                low = min;
                for (x = 0; x < 8; x++) {
                    if (high >= minZ && low <= maxZ) {
                        mask |= bit;
                    }
                    high += step;
                    low += step;
                    bit <<= 1;
                }
                min = instance->minY;
                max = instance->maxY;
                step = ((max - min) >> 3) + 1;
                high = step + min;
                low = min;
                for (x = 0; x < 8; x++) {
                    if (high >= minY && low <= maxY) {
                        mask |= bit;
                    }
                    high += step;
                    low += step;
                    bit <<= 1;
                }
                phit->cellMasks[j] = mask;
            }
        }
    }
}

// Return the edge of the face that has the same end positions, or -1.
s32 modPhitFindFaceEdge(PhitModelInstance *instance, PhitModel *model, s32 face, Vertex *vertexA,
                                     Vertex *vertexB) {
    s32 result;
    s32 i;
    s32 k;
    s32 next;
    s32 firstFace;
    s32 lastFace;
    s32 verticesOffset;
    s16 ax;
    s16 ay;
    s16 az;
    s16 bx;
    s16 by;
    s16 bz;
    s16 x1;
    s16 y1;
    s16 z1;
    s16 x2;
    s16 y2;
    s16 z2;
    Vertex *vertex;

    result = -1;
    ax = vertexA->x;
    ay = vertexA->y;
    az = vertexA->z;
    bx = vertexB->x;
    by = vertexB->y;
    bz = vertexB->z;
    for (i = 0; i < model->numberOfBatches; i++) {
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        if (!(model->batches[i].flags & BATCH_NO_PHIT) && face >= firstFace && face < lastFace) {
            verticesOffset = model->batches[i].verticesOffset;
            for (k = 0; k < 3; k++) {
                next = k + 1;
                if (next >= 3) {
                    next = 0;
                }
                vertex = &instance->vertices[TRI_VERTEX(&model->triangles[face], k) + verticesOffset];
                x1 = vertex->x;
                y1 = vertex->y;
                z1 = vertex->z;
                vertex = &instance->vertices[TRI_VERTEX(&model->triangles[face], next) + verticesOffset];
                x2 = vertex->x;
                y2 = vertex->y;
                z2 = vertex->z;
                if ((ax == x1 && ay == y1 && az == z1 && bx == x2 && by == y2 && bz == z2) ||
                    (ax == x2 && ay == y2 && az == z2 && bx == x1 && by == y1 && bz == z1)) {
                    result = k;
                    k = 3;
                }
            }
        }
    }
    return result;
}
