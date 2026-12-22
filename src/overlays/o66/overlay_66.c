// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc rl_mmAlloc
#define animpath rl_animpath
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define camPushModelMtx rl_camPushModelMtx
#define texDPTextureX rl_texDPTextureX
#define camRestoreModelMtx rl_camRestoreModelMtx

#include "common.h"
#include "anim.h"
#include "camera.h"
#include "math/math.h"
#include "memory.h"
#include "textures.h"

// Named by diRcpDmaOffsets in src/diRcp.c. Clears the matrix and vertex offsets here.
#define gSPSetDMAOffsets(pkt, mtx, vtx) gDma0p(pkt, G_DMAOFFSETS, vtx, mtx)

#define WINDOW_NO_PATH 0xFF
#define WINDOW_HIDDEN 0x400
#define WINDOW_BATCH_HIDDEN 0x400

// Per-object data at Object 0x68.
typedef struct WindowFx {
    /* 0x00 */ Vertex *vertices[2];
    /* 0x08 */ u8 vertexSet;
    /* 0x09 */ u8 pathIndex;
    /* 0x0A */ u8 beamLength;
} WindowFx;

typedef struct WindowFxSpawn {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ Vec3s rotation;
    /* 0x10 */ u8 pathIndex;
    /* 0x11 */ u8 beamLength;
} WindowFxSpawn;

// The batch after the last one supplies the end offsets.
typedef struct WindowBatch {
    /* 0x00 */ u8 textureIndex; // 0xFF = No texture
    /* 0x01 */ u8 pad1[5];
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ u32 flags;
} WindowBatch;

typedef struct WindowModel {
    /* 0x00 */ u8 pad0[0x12];
    /* 0x12 */ s16 numberOfVertices;
    /* 0x14 */ u8 pad14[2];
    /* 0x16 */ s16 numberOfBatches;
    /* 0x18 */ TextureInfo *textures;
    /* 0x1C */ Vertex *vertices;
    /* 0x20 */ Triangle *triangles;
    /* 0x24 */ WindowBatch *batches;
} WindowModel;

typedef struct WindowModelInstance {
    /* 0x00 */ WindowModel *objModel;
    /* 0x04 */ Vertex *vertices;
} WindowModelInstance;

// Object layout for the fields this overlay uses.
typedef struct WindowObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x16];
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8 pad30[0xA];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[5];
    /* 0x40 */ f32 *header; // The default scale is first.
    /* 0x44 */ Vertex *vertices;
    /* 0x48 */ u8 pad48[0x20];
    /* 0x68 */ WindowFx *window;
    /* 0x6C */ WindowModelInstance **models;
} WindowObject;

typedef struct WindowPath {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ WindowObject *object;
    /* 0x0C */ u8 padC[0xA];
    /* 0x16 */ u8 flags;
} WindowPath;

typedef struct WindowLight {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ Vec3f position;
    /* 0x24 */ f32 radius;
    /* 0x28 */ u8 pad28[0x1C];
    /* 0x44 */ f32 intensity;
} WindowLight;

extern WindowLight *rl_lightGetStrongestEffect(f32 x, f32 y, f32 z);
// GCC syntax checks define sqrtf as a macro, so name the import directly.
extern f32 rl_sqrtf(f32 value);

// This exported function is also called through the import table.
extern void rl_windowMakeBeams(WindowObject *obj, f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, f32 intensity);

void windowfxInit(WindowObject *obj, WindowFxSpawn *spawn, s32 reinit) {
    s32 i;
    s32 j;
    s32 size;
    s16 *src;
    s16 *dst;
    WindowFx *window;
    WindowModelInstance *modInst;

    window = obj->window;
    obj->trans.rotation.x = spawn->rotation.x;
    obj->trans.rotation.y = spawn->rotation.y;
    obj->trans.rotation.z = spawn->rotation.z;
    if (reinit == 0) {
        modInst = obj->models[obj->modelIndex];
        if (modInst != NULL) {
            size = modInst->objModel->numberOfVertices * sizeof(Vertex);
            i = 2;
            while (i--) {
                window->vertices[i] = (Vertex *) mmAlloc(size, COLOUR_TAG_WHITE);
                if (window->vertices[i] != NULL) {
                    src = (s16 *) modInst->objModel->vertices;
                    dst = (s16 *) window->vertices[i];
                    j = (size + 1) >> 1;
                    while (j--) {
                        *dst++ = *src++;
                    }
                }
            }
        }
        window->vertexSet = 1;
    }
    window->pathIndex = spawn->pathIndex;
    window->beamLength = spawn->beamLength;
}

void windowfxControl(WindowObject *obj, UNUSED s32 updateRate) {
    f32 x;
    f32 y;
    f32 z;
    f32 radius;
    f32 innerRadius;
    f32 intensity;
    WindowFx *window;
    WindowPath *path;
    WindowObject *target;
    WindowLight *light;

    window = obj->window;
    if (window->pathIndex != WINDOW_NO_PATH) {
        obj->trans.flags |= WINDOW_HIDDEN;
        path = (WindowPath *) animpath[window->pathIndex];
        if (path != NULL && (path->flags & 1)) {
            target = path->object;
            if (target != NULL) {
                obj->trans.rotation.x = target->trans.rotation.x;
                obj->trans.rotation.y = target->trans.rotation.y;
                obj->trans.rotation.z = target->trans.rotation.z;
                obj->trans.scale = (*obj->header * target->trans.scale) / *target->header;
                obj->trans.x_position = target->trans.x_position;
                obj->trans.y_position = target->trans.y_position;
                obj->trans.z_position = target->trans.z_position;
                obj->unk2E = target->unk2E;
                obj->trans.flags &= ~WINDOW_HIDDEN;
            }
        }
    }
    if (!(obj->trans.flags & WINDOW_HIDDEN)) {
        light = rl_lightGetStrongestEffect(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
        if (light != NULL) {
            x = light->position.x;
            y = light->position.y;
            z = light->position.z;
            radius = light->radius;
            innerRadius = radius * 0.25f;
            intensity = light->intensity;
        } else {
            x = obj->trans.x_position;
            y = obj->trans.y_position;
            z = obj->trans.z_position;
            radius = 0.0f;
            innerRadius = 0.0f;
            intensity = 0.0f;
        }
        rl_windowMakeBeams(obj, x, y, z, radius, innerRadius, intensity);
    }
}

void windowMakeBeams(WindowObject *obj, f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, f32 intensity) {
    f32 cosine;
    f32 sine;
    f32 tempX; // Rotated light position, then the scaled vertex and its Y distance.
    f32 tempY;
    f32 tempZ;
    f32 dx;
    s32 srcZ;
    s32 alpha;
    f32 falloff;
    f32 dz;
    f32 distanceSq;
    f32 distance;
    f32 stretch;
    f32 length;
    f32 lengthStep;
    f32 scale;
    s32 count;
    f32 alphaStep;
    Vertex *src;
    Vertex *dst;
    WindowModelInstance *modInst;
    WindowModel *model;
    WindowFx *window;

    window = obj->window;
    modInst = obj->models[obj->modelIndex];
    if (modInst == NULL) {
        return;
    }
    model = modInst->objModel;
    if (model == NULL) {
        return;
    }
    x -= obj->trans.x_position;
    y -= obj->trans.y_position;
    z -= obj->trans.z_position;
    cosine = Cosf(-obj->trans.rotation.x);
    sine = Sinf(-obj->trans.rotation.x);
    tempX = x * cosine + z * sine;
    tempZ = z * cosine - x * sine;
    cosine = Cosf(-obj->trans.rotation.y);
    sine = Sinf(-obj->trans.rotation.y);
    tempY = y * cosine - tempZ * sine;
    tempZ = tempZ * cosine + y * sine;
    cosine = Cosf(-obj->trans.rotation.z);
    sine = Sinf(-obj->trans.rotation.z);
    x = tempX * cosine - tempY * sine;
    y = tempY * cosine + tempX * sine;
    z = tempZ;
    scale = obj->trans.scale;
    length = window->beamLength / scale;
    if (innerRadius < radius) {
        falloff = radius - innerRadius;
        alphaStep = intensity / falloff;
        lengthStep = length / falloff;
    } else {
        alphaStep = 0.0f;
        lengthStep = 0.0f;
    }
    window->vertexSet ^= 1;
    count = model->numberOfVertices;
    src = model->vertices;
    dst = window->vertices[window->vertexSet];
    modInst->vertices = dst;
    obj->vertices = dst;
    while (count--) {
        tempX = src->x * scale;
        tempY = src->y * scale;
        dx = tempX - x;
        tempZ = tempY - y;
        srcZ = src->z;
        dz = 0.0f - z;
        distanceSq = dx * dx + tempZ * tempZ + dz * dz;
        if (srcZ == 0) {
            if (distanceSq < innerRadius * innerRadius) {
                dst->a = intensity;
            } else if (distanceSq < radius * radius) {
                alpha = (radius - rl_sqrtf(distanceSq)) * alphaStep;
                dst->a = alpha;
            } else {
                dst->a = 0;
            }
        } else {
            if (distanceSq < radius * radius) {
                distance = rl_sqrtf(distanceSq);
                stretch = distance;
                if (distance > 0.0f) {
                    if (distance < innerRadius) {
                        stretch = length / distance;
                    } else {
                        stretch = ((radius - distance) * lengthStep) / distance;
                    }
                }
                dst->x = src->x + (s32) (dx * stretch);
                dst->y = src->y + (s32) (tempZ * stretch);
                dst->z = dz * stretch;
            } else {
                dst->x = src->x;
                dst->y = src->y;
                dst->z = 0;
            }
        }
        src++;
        dst++;
    }
}

void windowDrawBeams(Gfx **dList, Mtx **mtx, WindowObject *obj) {
    s32 count;
    s32 numVertices;
    s32 numTriangles;
    s32 textured;
    Vertex *vtx;
    Triangle *triangles;
    WindowBatch *batch;
    Vertex *vertices;
    TextureHeader *texture;
    WindowModelInstance *modInst;
    WindowModel *model;
    WindowFx *window;

    window = obj->window;
    modInst = obj->models[obj->modelIndex];
    model = modInst->objModel;
    camPushModelMtx(dList, mtx, &obj->trans, 1.0f, 0.0f);
    gSPSetDMAOffsets((*dList)++, 0, 0);
    vertices = window->vertices[window->vertexSet];
    count = model->numberOfBatches;
    batch = model->batches;
    if (vertices == NULL) {
        vertices = model->vertices;
    }
    if (batch->textureIndex == 0xFF) {
        texture = NULL;
        textured = FALSE;
    } else {
        texture = model->textures[batch->textureIndex].texture;
        textured = TRUE;
    }
    texDPTextureX(dList, texture, 0x16, 0);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 0);
    while (count--) {
        if (!(batch->flags & WINDOW_BATCH_HIDDEN)) {
            numVertices = batch->verticesOffset;
            numTriangles = batch->facesOffset;
            vtx = &vertices[numVertices];
            triangles = &model->triangles[numTriangles];
            numVertices = batch[1].verticesOffset - numVertices;
            numTriangles = batch[1].facesOffset - numTriangles;
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vtx), numVertices, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), numTriangles, textured);
        }
        batch++;
    }
    camRestoreModelMtx(dList);
    gDPPipeSync((*dList)++);
}
