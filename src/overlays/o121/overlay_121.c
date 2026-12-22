// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc2 rl_mmAlloc2
#define mmFree rl_mmFree
#define objFreeObject rl_objFreeObject
#define modelGetModelFlags rl_modelGetModelFlags
#define modGetMakeBuffer rl_modGetMakeBuffer
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define mathMtxXFMF rl_mathMtxXFMF
#define mathRnd rl_mathRnd
#define sqrtf rl_sqrtf

#include "common.h"
#include "f3ddkr.h"
#include "math/math.h"
#include "memory.h"
#include "models.h"
#include "objects.h"
#include "textures.h"

#define SHARD_GRAVITY 30000
#define SHARD_LIFETIME 200
#define SHARD_BATCH_VERTICES 24
#define SHARD_BATCH_TRIANGLES (SHARD_BATCH_VERTICES / 3)

#define BATCH_FLAG_HIDDEN 0x400
#define BATCH_NO_TEXTURE 0xFF

#define MODEL_DMA_ADDR(addr) ((u32) (addr) & 0x0FFFFFFF)

/* One loose triangle of the model. Size: 0x2C bytes. Positions and velocities are 16.16 fixed point. */
typedef struct Shard {
    /* 0x00 */ Vec3i position;
    /* 0x0C */ Vec3i velocity;
    /* 0x18 */ s16 x[3]; // Vertices relative to the position
    /* 0x1E */ s16 y[3];
    /* 0x24 */ s16 z[3];
} Shard;

/* State at Object + 0x68. */
typedef struct ShardCluster {
    /* 0x00 */ Shard *shards;
    /* 0x04 */ ModelVertex *vertices;
    /* 0x08 */ Triangle *triangles;
    /* 0x0C */ Gfx *dList;
    /* 0x10 */ Object *source;
    /* 0x14 */ s32 floorY; // 16.16 fixed point
    /* 0x18 */ u16 numShards;
    /* 0x1A */ s16 timer;
    /* 0x1C */ u8 pad1C[0x4];
    /* 0x20 */ Vec3f centre;
} ShardCluster;

typedef struct ShardClusterEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 firstLimb;
    /* 0x0B */ u8 lastLimb;
    /* 0x0C */ f32 floorY;
    /* 0x10 */ Object *source;
} ShardClusterEntry;

#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])

void objFreeObject(Object *obj);
void shardClusterBuildFromLimbs(Gfx **dList, Object *obj, Object *source, s32 flags, s32 disabledFlags,
                                       s32 firstLimb, s32 lastLimb);

void shardClusterInit(Object *obj, ShardClusterEntry *entry) {
    ShardCluster *cluster;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelBatch *batch;
    Shard *shard;
    s32 i;
    s32 sumX;
    s32 sumY;
    s32 sumZ;
    s32 j;

    cluster = (ShardCluster *) obj->racer;
    modInst = OBJ_MODELS(entry->source)[OBJ_MODEL_INDEX(entry->source)];
    model = modInst->objModel;
    i = model->numberOfBatches;
    batch = model->batches;
    sumX = 0;
    sumY = 0;
    sumZ = 0;
    cluster->shards = NULL;
    cluster->vertices = NULL;
    cluster->triangles = NULL;
    cluster->dList = NULL;
    cluster->source = entry->source;
    cluster->floorY = entry->floorY * 65536.0f;
    cluster->numShards = 0;
    cluster->timer = SHARD_LIFETIME;
    while (i--) {
        if (batch->matrixIndex[0] >= entry->firstLimb && batch->matrixIndex[0] <= entry->lastLimb &&
            !(batch->flags & BATCH_FLAG_HIDDEN)) {
            cluster->numShards += batch[1].facesOffset - batch->facesOffset;
        }
        batch++;
    }
    cluster->shards = (Shard *) mmAlloc2(cluster->numShards * sizeof(Shard), COLOUR_TAG_RED);
    if (cluster->shards != NULL) {
        cluster->vertices = (ModelVertex *) mmAlloc2(cluster->numShards * 3 * sizeof(ModelVertex), COLOUR_TAG_RED);
        if (cluster->vertices != NULL) {
            cluster->triangles = (Triangle *) mmAlloc2(cluster->numShards * sizeof(Triangle), COLOUR_TAG_RED);
            if (cluster->triangles != NULL) {
                shardClusterBuildFromLimbs(&cluster->dList, obj, entry->source, 6, 0, entry->firstLimb,
                                                  entry->lastLimb);
                if (cluster->dList != NULL) {
                    shard = cluster->shards;
                    i = cluster->numShards;
                    // The pointer never advances, so this averages the first shard with itself.
                    while (i--) {
                        sumX += shard->position.x;
                        sumY += shard->position.y;
                        sumZ += shard->position.z;
                    }
                    cluster->centre.x = sumX / (f32) cluster->numShards;
                    cluster->centre.y = sumY / (f32) cluster->numShards;
                    cluster->centre.z = sumZ / (f32) cluster->numShards;
                    return;
                }
            }
        }
    }
    objFreeObject(obj);
}

void shardClusterControl(Object *obj, s32 updateRate) {
    ShardCluster *cluster;
    Shard *shard;
    ModelVertex *vertex;
    s32 i;
    s32 j;

    cluster = (ShardCluster *) obj->racer;
    i = cluster->numShards;
    vertex = cluster->vertices;
    shard = cluster->shards;
    while (i--) {
        shard->velocity.y -= SHARD_GRAVITY;
        shard->position.x += shard->velocity.x;
        shard->position.y += shard->velocity.y;
        shard->position.z += shard->velocity.z;
        if (shard->position.y < cluster->floorY) {
            shard->position.y = cluster->floorY;
            shard->velocity.y = -(shard->velocity.y >> 1);
            if (shard->velocity.y == 0 || ((shard->position.x + shard->position.z) & 1)) {
                shard->velocity.x = 0;
                shard->velocity.y = 0;
                shard->velocity.z = 0;
            }
        }
        j = 3;
        while (j--) {
            vertex->x = shard->x[j] + (shard->position.x >> 16);
            vertex->y = shard->y[j] + (shard->position.y >> 16);
            vertex->z = shard->z[j] + (shard->position.z >> 16);
            vertex++;
        }
        shard++;
    }
    if (updateRate >= cluster->timer) {
        cluster->timer = 0;
        if (updateRate * 2 >= obj->segment.opacity) {
            objFreeObject(obj);
        } else {
            obj->segment.opacity -= updateRate * 2;
        }
    } else {
        cluster->timer -= updateRate * 2;
    }
}

void shardClusterDestroy(Object *obj) {
    ShardCluster *cluster;

    cluster = (ShardCluster *) obj->racer;
    if (cluster->vertices != NULL) {
        mmFree(cluster->vertices);
    }
    if (cluster->shards != NULL) {
        mmFree(cluster->shards);
    }
    if (cluster->triangles != NULL) {
        mmFree(cluster->triangles);
    }
    if (cluster->dList != NULL) {
        mmFree(cluster->dList);
    }
}

/**
 * Split the chosen limbs of a posed model into loose triangles and build a display list for them.
 */
void shardClusterBuildFromLimbs(Gfx **dList, Object *obj, Object *source, s32 flags, s32 disabledFlags,
                                       s32 firstLimb, s32 lastLimb) {
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    s32 i;
    ModelBatch *batch;
    ModelVertex *vertex;
    ModelVertex *srcVertex;
    Triangle *triangle;
    ShardCluster *cluster;
    TextureHeader *prevTex;
    ModelTextureState *state;
    s32 prevTexOffset;
    Gfx *gfx;
    Gfx *gfxStart;
    s32 face;
    TextureHeader *tex;
    s32 texOffset;
    s32 facesOffset;
    s32 temp;
    s32 limb;
    s32 batchFlags;
    s32 sumX;
    s32 sumY;
    s32 texEnabled;
    s32 sumZ;
    ModelVertex *batchVertices;
    Triangle *srcTriangle;
    Triangle *dmaTriangle;
    Shard *shard;
    f32 x;
    f32 y;
    f32 z;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 x3;
    f32 y3;
    f32 z3;
    f32 normalX;
    f32 normalY;
    f32 normalZ;
    f32 length;
    s32 j;
    s32 vertexIndex;
    s32 count;
    Gfx *src;
    s32 unused;
    s32 size;
    s32 numVertices;
    s32 modelFlags;

    modInst = OBJ_MODELS(source)[OBJ_MODEL_INDEX(source)];
    model = modInst->objModel;
    i = model->numberOfBatches;
    batch = model->batches;
    cluster = (ShardCluster *) obj->racer;
    vertex = cluster->vertices;
    triangle = cluster->triangles;
    shard = cluster->shards;
    prevTex = (TextureHeader *) -1;
    state = model->unk28;
    prevTexOffset = -1;
    batchFlags = 0;
    numVertices = 0;
    batchVertices = vertex;
    dmaTriangle = triangle;
    modelFlags = modelGetModelFlags();
    gfxStart = (Gfx *) modGetMakeBuffer(&size);
    gfx = gfxStart;
    disabledFlags = ~disabledFlags;
    texDPInit(&gfx);
    while (i--) {
        limb = batch->matrixIndex[0];
        if (limb >= firstLimb && limb <= lastLimb && !(batch->flags & BATCH_FLAG_HIDDEN)) {
            temp = batch->textureIndex;
            if (temp == BATCH_NO_TEXTURE) {
                texOffset = 0;
                tex = NULL;
                texEnabled = FALSE;
            } else {
                texOffset = batch->texOffset << 14;
                tex = model->textures[temp].texture;
                texEnabled = TRUE;
            }
            batchFlags = (batchFlags | flags | modelFlags) & disabledFlags;
            if (model->unk11 && tex != NULL && (tex != prevTex || texOffset != prevTexOffset)) {
                state->unk0 = texOffset;
                state->unk2 = -1;
                state->unk4 = (batch->flags & ~0xFF) | temp;
                if (tex->flags & 0x40) {
                    state->unk2 = texOffset + 0x100;
                    if (state->unk2 >= tex->numOfTextures) {
                        if (tex->unk18) {
                            state->unk2 = 0;
                        } else {
                            state->unk2 -= 0x100;
                        }
                    }
                }
                state++;
            }
            prevTex = tex;
            prevTexOffset = texOffset;
            texDPTextureX(&gfx, tex, batchFlags, texOffset);
            facesOffset = batch->facesOffset;
            srcTriangle = &model->unk20[facesOffset];
            for (face = 0; face < batch[1].facesOffset - facesOffset; face++) {
                sumX = 0;
                sumY = 0;
                sumZ = 0;
                for (j = 0; j < 3; j++) {
                    vertexIndex = srcTriangle->verticesArray[j + 1];
                    limb = vertexIndex;
                    limb += batch->verticesOffset;
                    srcVertex = &modInst->unk4[limb];
                    if (vertexIndex < batch->vertexEnd[0]) {
                        limb = batch->matrixIndex[0];
                    } else if (vertexIndex < batch->vertexEnd[1]) {
                        limb = batch->matrixIndex[1];
                    } else {
                        limb = batch->matrixIndex[2];
                    }
                    mathMtxXFMF((f32(*)[4]) & modInst->unk10[modInst->unkB][limb * 16], srcVertex->x, srcVertex->y,
                                srcVertex->z, &x, &y, &z);
                    sumX += x;
                    sumY += y;
                    sumZ += z;
                    vertex->x = x;
                    vertex->y = y;
                    vertex->z = z;
                    vertex->r = srcVertex->r;
                    vertex->g = srcVertex->g;
                    vertex->b = srcVertex->b;
                    vertex->a = srcVertex->a;
                    vertex++;
                }
                triangle->flags = BACKFACE_DRAW;
                triangle->vi0 = numVertices;
                triangle->vi1 = numVertices + 1;
                triangle->vi2 = numVertices + 2;
                numVertices += 3;
                triangle->uv0.u = srcTriangle->uv0.u;
                triangle->uv0.v = srcTriangle->uv0.v;
                triangle->uv1.u = srcTriangle->uv1.u;
                triangle->uv1.v = srcTriangle->uv1.v;
                triangle->uv2.u = srcTriangle->uv2.u;
                triangle->uv2.v = srcTriangle->uv2.v;
                triangle++;
                srcTriangle++;
                shard->position.x = (sumX << 16) / 3;
                shard->position.y = (sumY << 16) / 3;
                shard->position.z = (sumZ << 16) / 3;
                vertex -= 3;
                x = vertex->x;
                y = vertex->y;
                z = vertex->z;
                vertex++;
                x2 = vertex->x;
                y2 = vertex->y;
                z2 = vertex->z;
                vertex++;
                x3 = vertex->x;
                y3 = vertex->y;
                z3 = vertex->z;
                vertex++;
                normalX = ((y2 - y) * (z3 - z2)) - ((z2 - z) * (y3 - y2));
                normalY = ((z2 - z) * (x3 - x2)) - ((x2 - x) * (z3 - z2));
                normalZ = ((x2 - x) * (y3 - y2)) - ((y2 - y) * (x3 - x2));
                length = sqrtf((normalX * normalX) + (normalY * normalY) + (normalZ * normalZ));
                if (length > 0.0f) {
                    normalX /= length;
                    normalY /= length;
                    normalZ /= length;
                }
                length = mathRnd(50, 300) * 10000.0f;
                shard->velocity.x = normalX * length;
                shard->velocity.y = normalY * length;
                shard->velocity.z = normalZ * length;
                vertex -= 3;
                j = 3;
                while (j--) {
                    shard->x[j] = vertex->x - (shard->position.x >> 16);
                    shard->y[j] = vertex->y - (shard->position.y >> 16);
                    shard->z[j] = vertex->z - (shard->position.z >> 16);
                    vertex++;
                }
                shard++;
                if (numVertices == SHARD_BATCH_VERTICES) {
                    gSPVertexJFG(gfx++, MODEL_DMA_ADDR(batchVertices), SHARD_BATCH_VERTICES, 0);
                    j = SHARD_BATCH_TRIANGLES;
                    while (j--) {
                        gSPPolygon(gfx++, MODEL_DMA_ADDR(dmaTriangle), 1, texEnabled);
                        dmaTriangle++;
                    }
                    batchVertices = vertex;
                    numVertices = 0;
                }
            }
            if (numVertices != 0) {
                gSPVertexJFG(gfx++, MODEL_DMA_ADDR(batchVertices), numVertices, 0);
                j = numVertices / 3;
                while (j--) {
                    gSPPolygon(gfx++, MODEL_DMA_ADDR(dmaTriangle), 1, texEnabled);
                    dmaTriangle++;
                }
                batchVertices = vertex;
                numVertices = 0;
            }
        }
        batch++;
    }
    gDPPipeSync(gfx++);
    gSPEndDisplayList(gfx++);
    count = gfx - gfxStart;
    gfx = *dList = (Gfx *) mmAlloc2(count * sizeof(Gfx), COLOUR_TAG_RED);
    if (gfx != NULL) {
        src = gfxStart;
        while (count--) {
            gfx->words.w0 = src->words.w0;
            gfx->words.w1 = src->words.w1;
            src++;
            gfx++;
        }
    }
}
