// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc rl_mmAlloc
#define mathRnd rl_mathRnd
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define camGetPtr rl_camGetPtr
#define camPushModelMtx rl_camPushModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objFreeObject rl_objFreeObject
#define amSndPlayXYZ rl_amSndPlayXYZ
#define texDPTextureX rl_texDPTextureX
#define multiPlayerGame rl_multiPlayerGame

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "f3ddkr.h"
#include "main.h"
#include "math/math.h"
#include "memory.h"
#include "menu.h"
#include "models.h"
#include "runLink.h"
#include "textures.h"

#define SOUND_GLASS_BREAK 211

#define OBJECT_FLAG_HIDDEN 0x400

#define SHARD_COUNT 40
#ifdef VERSION_pal
#define SHARD_LIFETIME 150
#else
#define SHARD_LIFETIME 180
#endif
// Vertices that fit in one gSPVertexJFG load, which is eight shards.
#define SHARD_BATCH_VERTICES 24

typedef struct GlassEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 rotationZ;
    /* 0x10 */ u8 scale; // Hundredths.
    /* 0x11 */ u8 pad11;
    /* 0x12 */ u8 health;
} GlassEntry;

typedef struct ShardCorner {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ s16 u;
    /* 0x0A */ s16 v;
} ShardCorner;

/* Size: 0x48 bytes */
typedef struct GlassShard {
    /* 0x00 */ s16 rotation[3];
    /* 0x06 */ s16 spin[3];
    /* 0x0C */ Vec3f position;
    /* 0x18 */ Vec3f velocity;
    /* 0x24 */ ShardCorner corners[3];
} GlassShard;

/* Size: 0x60 bytes */
typedef struct Glass {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ Triangle *paneTriangles[2];
    /* 0x0C */ Vertex *paneVertices;
    /* 0x10 */ GlassShard *shards; // NULL until the pane breaks.
    /* 0x14 */ Triangle *shardTriangles;
    /* 0x18 */ Vertex *shardVertices[2];
    /* 0x20 */ Triangle triangles[2][2];
} Glass;

// One allocation holds the triangles, the shards and both vertex buffers.
#define SHARD_TRIANGLES_SIZE (SHARD_COUNT * sizeof(Triangle))
#define SHARDS_SIZE (SHARD_COUNT * sizeof(GlassShard))
#define SHARD_VERTICES_SIZE (SHARD_COUNT * 3 * sizeof(Vertex))

typedef struct GlassHeader {
    /* 0x00 */ f32 scale;
} GlassHeader;

typedef struct GlassHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
} GlassHit;

typedef struct GlassDamage {
    /* 0x00 */ u8 pad0[0x12A];
    /* 0x12A */ s8 hitCount;
    /* 0x12B */ u8 pad12B[0x5];
    /* 0x130 */ s16 damage;
} GlassDamage;

#define OBJ_BUFFER(obj) (*(s32 *) (obj)->pad8C) // Vertex or triangle buffer in use, 0 or 1.

// Corners of each shard, in units of 1/128 of the pane.
u8 gShardCorners[SHARD_COUNT][6] = {
    { 0, 0, 0, 24, 24, 0 },          { 24, 0, 0, 24, 24, 24 },        { 24, 0, 64, 24, 64, 0 },
    { 24, 0, 24, 24, 64, 24 },       { 64, 0, 80, 32, 80, 0 },        { 64, 0, 64, 32, 80, 32 },
    { 80, 0, 80, 32, 104, 0 },       { 104, 0, 80, 32, 104, 32 },     { 104, 0, 104, 40, 128, 0 },
    { 128, 0, 104, 40, 128, 40 },    { 0, 24, 0, 56, 40, 24 },        { 40, 24, 0, 56, 40, 56 },
    { 40, 24, 64, 56, 64, 24 },      { 40, 24, 40, 56, 64, 56 },      { 64, 32, 64, 56, 104, 32 },
    { 104, 32, 64, 56, 104, 56 },    { 104, 40, 128, 80, 128, 40 },   { 104, 40, 104, 80, 128, 80 },
    { 0, 56, 32, 96, 32, 56 },       { 0, 56, 0, 96, 32, 96 },        { 32, 56, 32, 96, 48, 56 },
    { 48, 56, 32, 96, 48, 96 },      { 48, 56, 48, 80, 80, 56 },      { 80, 56, 48, 80, 80, 80 },
    { 80, 56, 104, 80, 104, 56 },    { 80, 56, 80, 80, 104, 80 },     { 0, 96, 0, 128, 16, 96 },
    { 16, 96, 0, 128, 16, 128 },     { 16, 96, 48, 128, 48, 96 },     { 16, 96, 16, 128, 48, 128 },
    { 48, 80, 48, 112, 72, 80 },     { 72, 80, 48, 112, 72, 112 },    { 72, 80, 96, 112, 96, 80 },
    { 72, 80, 72, 112, 96, 112 },    { 96, 80, 96, 104, 128, 80 },    { 128, 80, 96, 104, 128, 104 },
    { 48, 112, 96, 128, 96, 112 },   { 48, 112, 48, 128, 96, 128 },   { 96, 104, 128, 128, 128, 104 },
    { 96, 104, 96, 128, 128, 128 },
};
s32 __MODULE00101 = 101;
Vertex gPaneVertices[4] = {
    { 256, -256, 0, 255, 255, 255, 255 },
    { 256, 256, 0, 255, 255, 255, 255 },
    { -256, 256, 0, 255, 255, 255, 255 },
    { -256, -256, 0, 255, 255, 255, 255 },
};

extern s32 rl___MODULE00101; // The same word, reached through the import table.

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void objFreeObject(Object *obj);

void glassUpdateShards(Object *obj, Glass *glass, s32 updateRate);

// Break the pane into shards that fly apart.
void glassBreakIntoShards(Object *obj, Glass *glass) {
    s32 i;
    s32 j;
    s32 angle;
    s32 width;
    s32 height;
    s32 halfWidth;
    s32 halfHeight;
    f32 speed;
    f32 third;
    f32 max;
    f32 min;
    GlassShard *shard;
    Triangle *triangle;
    Vertex *vertex;
    u8 *corner;

    if (glass->shardTriangles == NULL) {
        glass->shardTriangles =
            (Triangle *) mmAlloc(SHARD_TRIANGLES_SIZE + SHARDS_SIZE + SHARD_VERTICES_SIZE * 2, COLOUR_TAG_BLUE);
    }
    if (glass->shardTriangles != NULL) {
        glass->shards = (GlassShard *) (glass->shardTriangles + SHARD_COUNT);
        glass->shardVertices[0] = (Vertex *) (glass->shards + SHARD_COUNT);
        glass->shardVertices[1] = glass->shardVertices[0] + SHARD_COUNT * 3;
        if (glass->texture != NULL) {
            width = glass->texture->width << 4;
            halfWidth = glass->texture->width << 3;
            height = glass->texture->height << 4;
            halfHeight = glass->texture->height << 3;
        } else {
            halfWidth = halfHeight = width = height = 0;
        }

        third = 0.3334f;
        max = 256.0f;
        min = -256.0f;
        shard = glass->shards;
        corner = gShardCorners[0];
        for (i = 0; i < SHARD_COUNT; i++) {
            shard->corners[0].x = ((corner[0] << 9) >> 7) + min;
            shard->corners[0].y = max - ((corner[1] << 9) >> 7);
            shard->corners[0].u = ((corner[0] * width) >> 7) + halfWidth;
            shard->corners[0].v = halfHeight - ((corner[1] * height) >> 7);
            shard->corners[1].x = ((corner[2] << 9) >> 7) + min;
            shard->corners[1].y = max - ((corner[3] << 9) >> 7);
            shard->corners[1].u = ((corner[2] * width) >> 7) + halfWidth;
            shard->corners[1].v = halfHeight - ((corner[3] * height) >> 7);
            shard->corners[2].x = ((corner[4] << 9) >> 7) + min;
            shard->corners[2].y = max - ((corner[5] << 9) >> 7);
            shard->corners[2].u = ((corner[4] * width) >> 7) + halfWidth;
            shard->corners[2].v = halfHeight - ((corner[5] * height) >> 7);
            shard->rotation[0] = 0;
            shard->rotation[1] = 0;
            shard->spin[0] = mathRnd(-2048, 2048);
            if (shard->spin[0] > 0) {
                if (shard->spin[0] < 256) {
                    shard->spin[0] = 256;
                }
            } else if (shard->spin[0] > -256) {
                shard->spin[0] = -256;
            }
            shard->spin[1] = mathRnd(-2048, 2048);
            if (shard->spin[1] > 0) {
                if (shard->spin[1] < 256) {
                    shard->spin[1] = 256;
                }
            } else if (shard->spin[1] > -256) {
                shard->spin[1] = -256;
            }
            shard->spin[2] = mathRnd(-2048, 2048);
            if (shard->spin[2] > 0) {
                if (shard->spin[2] < 256) {
                    shard->spin[2] = 256;
                }
            } else if (shard->spin[2] > -256) {
                shard->spin[2] = -256;
            }
            shard->position.x = (shard->corners[2].x + (shard->corners[1].x + shard->corners[0].x)) * third;
            shard->position.y = (shard->corners[2].y + (shard->corners[1].y + shard->corners[0].y)) * third;
            shard->corners[0].x -= shard->position.x;
            shard->corners[1].x -= shard->position.x;
            shard->corners[2].x -= shard->position.x;
            shard->corners[0].y -= shard->position.y;
            shard->corners[1].y -= shard->position.y;
            shard->corners[2].y -= shard->position.y;
            shard->position.z = 0.0f;
            speed = mathRnd(5, 15) * 0.1f;
            angle = mathRnd(-0x8000, 0x7FFF);
            shard->velocity.x = Sinf(angle) * speed;
            shard->velocity.y = mathRnd(0, 20) * 0.1f;
            shard->velocity.z = Cosf(angle) * speed;
            shard++;
            corner += 6;
        }

        triangle = glass->shardTriangles;
        for (i = 0, j = 0; i < SHARD_COUNT; i++) {
            triangle->flags = BACKFACE_DRAW;
            triangle->vi0 = j++;
            triangle->vi1 = j++;
            triangle->vi2 = j++;
            triangle++;
            if (j + 3 > SHARD_BATCH_VERTICES) {
                j = 0;
            }
        }
        for (i = 0; i < 2; i++) {
            vertex = glass->shardVertices[i];
            for (j = 0; j < SHARD_COUNT * 3; j++) {
                vertex->r = 255;
                vertex->g = 255;
                vertex->b = 255;
                vertex->a = 255;
                vertex++;
            }
        }
        glassUpdateShards(obj, glass, 1);
    }
}

// Move the shards and rebuild the vertices and texture coordinates for the current buffer.
void glassUpdateShards(Object *obj, Glass *glass, s32 updateRate) {
    GlassShard *shard;
    ShardCorner *corner;
    Triangle *triangle;
    Vertex *vertex;
    s32 width;
    s32 height;
    s32 shiftU;
    s32 shiftV;
    s32 yaw;
    s32 pitch;
    f32 accelX;
    f32 accelY;
    f32 accelZ;
    f32 gravity;
    f32 sinX;
    f32 cosX;
    f32 sinY;
    f32 cosY;
    f32 sinZ;
    f32 cosZ;
    f32 rolledX;
    f32 rolledY;
    Camera *camera;
    s32 i;
    s32 j;
    s32 u;
    s32 v;

    camera = camGetPtr();
    triangle = glass->shardTriangles;
    vertex = glass->shardVertices[OBJ_BUFFER(obj)];
    shard = glass->shards;
    if (glass->texture != NULL) {
        width = glass->texture->width << 4;
        height = glass->texture->height << 4;
        shiftU = 0;
        while (glass->texture->width >> shiftU) {
            shiftU++;
        }
        shiftU = 11 - shiftU;
        // The height probably belongs here.
        shiftV = 0;
        while (glass->texture->width >> shiftV) {
            shiftV++;
        }
        shiftV = 11 - shiftV;
    } else {
        height = width = 0;
        shiftV = shiftU = 0;
    }

    // Gravity in the space of the pane.
    sinX = Sinf(-obj->segment.trans.rotation.x_rotation);
    cosX = Cosf(-obj->segment.trans.rotation.x_rotation);
    sinZ = Sinf(-obj->segment.trans.rotation.z_rotation);
    cosZ = Cosf(-obj->segment.trans.rotation.z_rotation);
    gravity = -0.15f;
    accelX = sinZ * cosX * 0.15f;
    accelY = cosZ * cosX * gravity;
    accelZ = sinX * gravity;
    if (multiPlayerGame) {
        yaw = 0;
        pitch = 0;
    } else {
        yaw = camera->trans.rotation.y_rotation;
        pitch = camera->trans.rotation.x_rotation;
    }
    for (i = 0; i < SHARD_COUNT; i++) {
        j = updateRate;
        while (j--) {
            shard->position.x += shard->velocity.x;
            shard->position.y += shard->velocity.y;
            shard->position.z += shard->velocity.z;
            shard->rotation[0] += shard->spin[0];
            shard->rotation[1] += shard->spin[1];
            shard->rotation[2] += shard->spin[2];
            shard->velocity.x += accelX;
            shard->velocity.y += accelY;
            shard->velocity.z += accelZ;
        }
        sinY = Sinf(shard->rotation[0]);
        cosY = Cosf(shard->rotation[0]);
        sinX = Sinf(shard->rotation[1]);
        cosX = Cosf(shard->rotation[1]);
        sinZ = Sinf(shard->rotation[2]);
        cosZ = Cosf(shard->rotation[2]);
        for (j = 0, corner = shard->corners; j < 3; j++, corner++, vertex++) {
            rolledX = corner->x * cosZ - corner->y * sinZ;
            rolledY = corner->x * sinZ + corner->y * cosZ;
            vertex->x = shard->position.x + rolledX * cosY + rolledY * sinX * sinY;
            vertex->y = shard->position.y + rolledY * cosX;
            vertex->z = shard->position.z + rolledY * sinX * cosY - rolledX * sinY;
        }
        u = ((yaw - shard->rotation[0] - obj->segment.trans.rotation.y_rotation) >> shiftU) + width;
        v = ((-pitch - shard->rotation[1] - obj->segment.trans.rotation.x_rotation) >> shiftV) + height;
        triangle->uv0.u = shard->corners[0].u + u;
        triangle->uv0.v = shard->corners[0].v + v;
        triangle->uv1.u = shard->corners[1].u + u;
        triangle->uv1.v = shard->corners[1].v + v;
        triangle->uv2.u = shard->corners[2].u + u;
        triangle->uv2.v = shard->corners[2].v + v;
        triangle++;
        shard++;
    }
}

void glassInit(Object *obj, GlassEntry *entry) {
    Glass *glass;
    ModelInstance_JFG *model;
    ObjectModel_JFG *objModel;
    Triangle *triangle;
    s32 i;

    glass = (Glass *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.rotation.z_rotation = entry->rotationZ;
    obj->segment.trans.scale = ((GlassHeader *) obj->segment.header)->scale * entry->scale * 0.01f;
    obj->unk88 = entry->health << 8;
    if (obj->unk88 <= 0) {
        obj->unk88 = 256;
    }
    OBJ_BUFFER(obj) = 1;
    model = ((ModelInstance_JFG **) obj->sprites)[0];
    objModel = model->objModel;
    glass->texture = objModel->textures[0].texture;
    glass->paneTriangles[0] = glass->triangles[0];
    glass->paneTriangles[1] = glass->paneTriangles[0] + 2;
    glass->paneVertices = gPaneVertices;
    for (i = 0; i < 2; i++) {
        triangle = glass->paneTriangles[i];
        triangle->flags = BACKFACE_DRAW;
        triangle->vi0 = 0;
        triangle->vi1 = 1;
        triangle->vi2 = 2;
        triangle++;
        triangle->flags = BACKFACE_DRAW;
        triangle->vi0 = 0;
        triangle->vi1 = 2;
        triangle->vi2 = 3;
    }
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
}

void glassControl(Object *obj, s32 updateRate) {
    s16 yaw;
    s16 pitch;
    s32 width;
    s32 height;
    s32 u;
    s32 v;
    Glass *glass;
    GlassDamage *damage;
    Camera *camera;
    Triangle *triangle;

    runlinkSetDestructTimer(rl___MODULE00101, 2, 2);
    if (!(obj->segment.trans.flags & OBJECT_FLAG_HIDDEN)) {
        glass = (Glass *) obj->racer;
        damage = (GlassDamage *) obj->unk5C;
        camera = camGetPtr();
        OBJ_BUFFER(obj) = 1 - OBJ_BUFFER(obj);
        if (obj->unk88 <= 0) {
            obj->unk88 -= updateRate;
            if (-obj->unk88 > SHARD_LIFETIME) {
                if (obj->segment.unk3C != 0 && (((u8 *) obj->segment.unk3C)[3] & 1)) {
                    obj->segment.trans.flags |= OBJECT_FLAG_HIDDEN;
                } else {
                    objFreeObject(obj);
                }
            } else {
                glassUpdateShards(obj, glass, updateRate);
            }
        } else {
            // Slide the texture with the camera to fake a reflection.
            triangle = glass->paneTriangles[OBJ_BUFFER(obj)];
            u = glass->texture->width;
            v = glass->texture->height;
            width = u << 4;
            height = v << 4;
            yaw = -obj->segment.trans.rotation.y_rotation;
            pitch = -obj->segment.trans.rotation.x_rotation;
            if (!multiPlayerGame) {
                yaw += camera->trans.rotation.y_rotation;
                pitch -= camera->trans.rotation.x_rotation;
            }
            u = (u << 4) + ((u * yaw) >> 11);
            v = (v << 4) + ((v * pitch) >> 11);
            triangle->uv0.u = u + width;
            triangle->uv0.v = v - height;
            triangle->uv1.u = u + width;
            triangle->uv1.v = v + height;
            triangle->uv2.u = u - width;
            triangle->uv2.v = v + height;
            triangle++;
            triangle->uv0.u = u + width;
            triangle->uv0.v = v - height;
            triangle->uv1.u = u - width;
            triangle->uv1.v = v + height;
            triangle->uv2.u = u - width;
            triangle->uv2.v = v - height;
            if (damage->hitCount) {
                obj->unk88 -= damage->damage;
                if (obj->unk88 <= 0) {
                    obj->unk88 = 0;
                    ((GlassHit *) obj->unk4C)->flags &= ~1;
                    glassBreakIntoShards(obj, glass);
                    amSndPlayXYZ(SOUND_GLASS_BREAK, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                    if (glass->shards == NULL) {
                        objFreeObject(obj);
                    }
                }
            }
        }
    }
}

void glassDraw(Gfx **dList, Mtx **mtx, Object *obj) {
    Glass *glass;
    s32 vertexCount;
    s32 remaining;
    s32 triangleCount;
    Triangle *triangle;
    Vertex *vertex;

    runlinkSetDestructTimer(rl___MODULE00101, 2, 2);
    glass = (Glass *) obj->racer;
    camPushModelMtx(dList, mtx, &obj->segment.trans, 1.0f, 0.0f);
    texDPTextureX(dList, glass->texture, 15, 0);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
    if (obj->unk88 > 0) {
        gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(glass->paneVertices), 4, 0);
        gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(glass->paneTriangles[OBJ_BUFFER(obj)]), 2, TRIN_ENABLE_TEXTURE);
    } else {
        vertex = glass->shardVertices[OBJ_BUFFER(obj)];
        triangle = glass->shardTriangles;
        remaining = SHARD_COUNT * 3;
        do {
            if (remaining > SHARD_BATCH_VERTICES) {
                vertexCount = SHARD_BATCH_VERTICES;
                triangleCount = SHARD_BATCH_VERTICES / 3;
                remaining -= SHARD_BATCH_VERTICES;
            } else {
                vertexCount = remaining;
                triangleCount = remaining / 3;
                remaining = 0;
            }
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertex), vertexCount, 0);

            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangle), triangleCount, TRIN_ENABLE_TEXTURE);
            vertex = (Vertex *) ((u8 *) vertex + vertexCount * sizeof(Vertex));
            triangle = (Triangle *) ((u8 *) triangle + triangleCount * sizeof(Triangle));
        } while (remaining != 0);
    }
    camRestoreModelMtx(dList);
}
