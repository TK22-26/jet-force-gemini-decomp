// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc2 rl_mmAlloc2
#define mmFree rl_mmFree

#include "common.h"
#include "memory.h"

#define BLOB_TEXTURE_SIZE 64
#define BLOB_BASE_RADIUS 0.05f
/* Marks a used entry in the edge table. The low bits hold the column. */
#define EDGE_SET 0x80

/* The texture header at the start of each generated image. Size: 0x20 bytes. */
typedef struct BlobTexture {
    /* 0x00 */ u8 width;
    /* 0x01 */ u8 height;
    /* 0x02 */ u8 format;
    /* 0x03 */ u8 posX;
    /* 0x04 */ u8 posY;
    /* 0x05 */ u8 cpuTextureId;
    /* 0x06 */ s16 flags;
    /* 0x08 */ u16 numberOfInstances;
    /* 0x0A */ s16 numberOfCommands;
    /* 0x0C */ Gfx *cmd;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u16 numOfTextures;
    /* 0x14 */ u16 frameAdvanceDelay;
    /* 0x16 */ s16 textureSize;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ u8 unk1A;
    /* 0x1B */ u8 unk1B;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 isCompressed;
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ u8 pixels[1]; // I4, two pixels per byte.
} BlobTexture;

/* A shadow that draws the generated image instead of a stock texture. Size: 0x38 bytes. */
typedef struct CloneBlob {
    /* 0x00 */ f32 scale;
    /* 0x04 */ BlobTexture *texture;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 pad10[0xC];
    /* 0x1C */ struct CloneBlob *blob; // Set on the object's own shadow.
    /* 0x20 */ BlobTexture *textures[2];
    /* 0x28 */ void *allocations[2];
    /* 0x30 */ f32 diameter;
    /* 0x34 */ u8 width;
    /* 0x35 */ u8 height;
    /* 0x36 */ s8 textureIndex;
} CloneBlob;

/* Size: 0xC bytes */
typedef struct BlobSphere {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ f32 radius;
} BlobSphere;

typedef struct BlobModel {
    /* 0x00 */ u8 pad0[0x2F];
    /* 0x2F */ u8 numSpheres;
    /* 0x30 */ u8 pad30[8];
    /* 0x38 */ BlobSphere *spheres;
} BlobModel;

typedef struct BlobModelInstance {
    /* 0x00 */ BlobModel *model;
    /* 0x04 */ u8 pad4[6];
    /* 0x0A */ s8 unkA;
    /* 0x0B */ u8 padB[0x70 - 0xB];
    /* 0x70 */ Vec3f *spherePositions;
} BlobModelInstance;

typedef struct BlobObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x3A - 0x18];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[0x50 - 0x3B];
    /* 0x50 */ CloneBlob *shadow;
    /* 0x54 */ u8 pad54[0x6C - 0x54];
    /* 0x6C */ BlobModelInstance **modelInstances;
} BlobObject;

Gfx gBlobTextureCommands[] = {
    gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 0),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0),
    gsDPLoadSync(),
    gsDPLoadBlock(G_TX_LOADTILE, 0, 0, 1023, 512),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_I, G_IM_SIZ_4b, 4, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP,
                G_TX_NOMASK, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, (BLOB_TEXTURE_SIZE - 1) << G_TEXTURE_IMAGE_FRAC,
                    (BLOB_TEXTURE_SIZE - 1) << G_TEXTURE_IMAGE_FRAC),
};

s32 gBlobWidth;
s32 gBlobHalfWidth;
s32 gBlobHeight;
s32 gBlobHalfHeight;
u8 *gBlobPixels;
u8 gBlobEdges[BLOB_TEXTURE_SIZE][2]; // First and last column of each row in the current circle.

void cloneBlobFillCircle(s32 centreX, s32 centreY, s32 radius);
void cloneBlobMarkCirclePoints(s32 centreX, s32 centreY, s32 x, s32 y);
void cloneBlobExtendRowEdges(s32 centreX, s32 centreY, s32 x, s32 y);
void cloneBlobFillRows(void);
void cloneBlobSmoothImage(void);

s32 cloneBlobSetup(BlobObject *obj) {
    CloneBlob *blob;
    BlobTexture *texture;
    s32 i;

    blob = obj->shadow->blob;
    blob->width = BLOB_TEXTURE_SIZE;
    blob->height = BLOB_TEXTURE_SIZE;
    blob->textureIndex = 0;
    blob->allocations[0] = mmAlloc2(((blob->width * blob->height) >> 1) + 0x28, COLOUR_TAG_ORANGE);
    if (blob->allocations[0] == NULL) {
        return FALSE;
    }
    blob->allocations[1] = mmAlloc2(((blob->width * blob->height) >> 1) + 0x28, COLOUR_TAG_ORANGE);
    if (blob->allocations[1] == NULL) {
        return FALSE;
    }
    blob->textures[0] = (BlobTexture *) (((s32) blob->allocations[0] & ~7) + 8);
    blob->textures[1] = (BlobTexture *) (((s32) blob->allocations[1] & ~7) + 8);
    for (i = 0; i < 2; i++) {
        texture = blob->textures[i];
        texture->width = blob->width;
        texture->height = blob->height;
        texture->format = 3;
        texture->posX = 0;
        texture->posY = 0;
        texture->cpuTextureId = 0;
        texture->flags = 0;
        texture->numberOfInstances = 1;
        texture->numberOfCommands = sizeof(gBlobTextureCommands);
        texture->cmd = gBlobTextureCommands;
        texture->unk10 = 0;
        texture->numOfTextures = 0;
        texture->frameAdvanceDelay = 0;
        texture->textureSize = (blob->width * blob->height) >> 1;
        texture->unk18 = 0;
        texture->unk19 = 0;
        texture->unk1A = 0;
        texture->unk1B = 0;
        texture->unk1C = 2;
        texture->isCompressed = FALSE;
        texture->unk1E = 2;
        texture->unk1F = 0;
    }
    blob->scale = obj->shadow->scale;
    blob->unkC = obj->shadow->unkC | 0x20;
    blob->unkD = 1;
    blob->unkE = obj->shadow->unkE;
    blob->unkF = 0;
    blob->unk8 = 0;
    blob->unkA = 0;
    blob->texture = blob->textures[0];
    return TRUE;
}

void cloneBlobDelete(CloneBlob *blob) {
    mmFree(blob->allocations[0]);
    mmFree(blob->allocations[1]);
}

/* Draws the object's collision spheres from above into the image that isn't on screen. */
s32 cloneBlobCreate(BlobObject *obj) {
    BlobModelInstance *instance;
    BlobModel *model;
    CloneBlob *blob;
    f32 objX;
    f32 objZ;
    f32 minX;
    f32 maxX;
    f32 minZ;
    f32 maxZ;
    f32 dx;
    f32 dz;
    f32 radius;
    f32 texelScale;
    f32 change;
    s32 x;
    s32 z;
    s32 size;
    s32 unused;
    s32 i;
    s32 *clear;
    Vec3f *pos;
    f32 low;
    f32 high;

    instance = obj->modelInstances[obj->modelIndex];
    if (instance->unkA != 0) {
        return FALSE;
    }
    model = instance->model;
    blob = obj->shadow->blob;
    blob->textureIndex ^= 1;
    blob->texture = blob->textures[blob->textureIndex];
    gBlobWidth = blob->width;
    gBlobHeight = blob->height;
    clear = (s32 *) blob->texture->pixels;
    i = (gBlobWidth >> 3) * gBlobHeight;
    while (i--) {
        *clear++ = 0;
    }
    objX = obj->trans.x_position;
    objZ = obj->trans.z_position;
    if (model->numSpheres) {
        minX = 32000.0f;
        maxX = -32000.0f;
        minZ = 32000.0f;
        maxZ = -32000.0f;
        for (i = 0; i < model->numSpheres; i++) {
            pos = &instance->spherePositions[i];
            radius = model->spheres[i].radius * obj->trans.scale;
            dx = pos->x - objX;
            dz = pos->z - objZ;
            low = dx - radius;
            high = dx + radius;
            if (maxX < high) {
                maxX = high;
            }
            if (low < minX) {
                minX = low;
            }
            low = dz - radius;
            high = dz + radius;
            if (maxZ < high) {
                maxZ = high;
            }
            if (low < minZ) {
                minZ = low;
            }
        }
        if (minX < 0.0f) {
            minX = -minX;
        }
        if (minZ < 0.0f) {
            minZ = -minZ;
        }
        if (maxX < minX) {
            maxX = minX;
        }
        if (maxZ < minZ) {
            maxZ = minZ;
        }
        if (maxZ < maxX) {
            radius = maxX + 2.0f;
        } else {
            radius = maxZ + 2.0f;
        }
        radius += radius;
        change = (100.0f / blob->diameter) * radius;
        change -= 100.0f;
        // Keep the old size until it changes by five percent.
        if (change > -5.0f && change < 5.0f) {
            radius = blob->diameter;
        } else {
            blob->diameter = radius;
        }
        blob->scale = BLOB_BASE_RADIUS * radius;
        texelScale = 64.0f / radius;
    }
    gBlobHalfWidth = gBlobWidth >> 1;
    gBlobHalfHeight = gBlobHeight >> 1;
    gBlobPixels = blob->texture->pixels;
    for (i = 0; i < model->numSpheres; i++) {
        pos = &instance->spherePositions[i];
        dx = pos->x;
        dz = pos->z;
        dx -= objX;
        dz -= objZ;
        dx *= texelScale;
        dz *= texelScale;
        size = model->spheres[i].radius * obj->trans.scale * texelScale;
        x = dx;
        if (-gBlobHalfWidth - size < x && x < gBlobHalfWidth + size) {
            z = dz;
            if (-gBlobHalfHeight - size < z && z < gBlobHalfHeight + size) {
                cloneBlobFillCircle(x, z, size);
            }
        }
    }
    cloneBlobSmoothImage();
    return TRUE;
}

/* Clears the edge table. */
void cloneBlobClearEdges(void) {
    s32 i;
    s32 *edges;

    i = 0;
    edges = (s32 *) gBlobEdges;
    while (i < (s32) (sizeof(gBlobEdges) / sizeof(s32))) {
        *edges++ = 0;
        i++;
    }
}

/* Fills a circle, using the midpoint algorithm to find its edges. */
void cloneBlobFillCircle(s32 centreX, s32 centreY, s32 radius) {
    s32 x;
    s32 y;
    s32 decision;
    s32 deltaEast;
    s32 deltaSouthEast;

    cloneBlobClearEdges();
    x = 0;
    y = radius;
    decision = 1 - radius;
    deltaEast = 3;
    deltaSouthEast = (radius * -2) + 5;
    cloneBlobMarkCirclePoints(centreX, centreY, x, y);
    while (x < y) {
        x++;
        if (decision < 0) {
            decision += deltaEast;
            deltaEast += 2;
            deltaSouthEast += 2;
        } else {
            decision += deltaSouthEast;
            deltaEast += 2;
            deltaSouthEast += 4;
            y--;
        }
        cloneBlobMarkCirclePoints(centreX, centreY, x, y);
    }
    cloneBlobFillRows();
}

/* Marks the eight points of a circle that share an offset. */
void cloneBlobMarkCirclePoints(s32 centreX, s32 centreY, s32 x, s32 y) {
    cloneBlobExtendRowEdges(centreX, centreY, x, y);
    cloneBlobExtendRowEdges(centreX, centreY, y, x);
    cloneBlobExtendRowEdges(centreX, centreY, y, -x);
    cloneBlobExtendRowEdges(centreX, centreY, x, -y);
    cloneBlobExtendRowEdges(centreX, centreY, -x, -y);
    cloneBlobExtendRowEdges(centreX, centreY, -y, -x);
    cloneBlobExtendRowEdges(centreX, centreY, -y, x);
    cloneBlobExtendRowEdges(centreX, centreY, -x, y);
}

/* Widens a row of the edge table to include a point. */
void cloneBlobExtendRowEdges(s32 centreX, s32 centreY, s32 x, s32 y) {
    centreX = centreX + x + gBlobHalfWidth;
    centreY = centreY + y + gBlobHalfHeight;
    if (centreX < 0) {
        centreX = 0;
    } else if (centreX >= gBlobWidth) {
        centreX = gBlobWidth - 1;
    }
    if (centreY < 0) {
        centreY = 0;
    } else if (centreY >= gBlobHeight) {
        centreY = gBlobHeight - 1;
    }
    centreX |= EDGE_SET;
    if (!(gBlobEdges[centreY][0] & EDGE_SET) && !(gBlobEdges[centreY][1] & EDGE_SET)) {
        gBlobEdges[centreY][0] = centreX;
    } else if ((gBlobEdges[centreY][0] & EDGE_SET) && !(gBlobEdges[centreY][1] & EDGE_SET)) {
        if (centreX < gBlobEdges[centreY][0]) {
            gBlobEdges[centreY][1] = gBlobEdges[centreY][0];
            gBlobEdges[centreY][0] = centreX;
        } else {
            gBlobEdges[centreY][1] = centreX;
        }
    } else if ((gBlobEdges[centreY][0] & EDGE_SET) && (gBlobEdges[centreY][1] & EDGE_SET)) {
        if (centreX < gBlobEdges[centreY][0]) {
            gBlobEdges[centreY][0] = centreX;
        } else if (gBlobEdges[centreY][1] < centreX) {
            gBlobEdges[centreY][1] = centreX;
        }
    }
}

/* Fills the span between the edges of each row. */
void cloneBlobFillRows(void) {
    s32 x;
    s32 y;
    u8 *row;

    row = gBlobPixels;
    for (y = 0; y < gBlobHeight; y++, row += gBlobWidth >> 1) {
        if ((gBlobEdges[y][0] & EDGE_SET) && (gBlobEdges[y][1] & EDGE_SET)) {
            for (x = gBlobEdges[y][0] & ~EDGE_SET; x <= (gBlobEdges[y][1] & ~EDGE_SET); x++) {
                if (x & 1) {
                    row[x >> 1] |= 0x08;
                } else {
                    row[x >> 1] |= 0x80;
                }
            }
        }
    }
}

/* Softens the image by averaging the eight neighbours of each pixel. */
void cloneBlobSmoothImage(void) {
    s32 x;
    s32 y;
    u8 sum;
    u8 average;
    u8 *pixel;

    pixel = gBlobPixels;
    y = gBlobHeight - 2;
    while (y--) {
        for (x = 0; x < (gBlobWidth >> 1) - 1; x++) {
            // Right pixel of the middle row's first byte.
            sum = pixel[0] >> 4;
            sum += pixel[0] & 0xF;
            sum += pixel[1] >> 4;
            sum += pixel[0x20] >> 4;
            sum += pixel[0x21] >> 4;
            sum += pixel[0x40] >> 4;
            sum += pixel[0x40] & 0xF;
            sum += pixel[0x41] >> 4;
            average = sum >> 3;
            pixel[0x20] &= 0xF0;
            pixel[0x20] |= average & 0xF;
            // Left pixel of the next byte.
            sum = pixel[0] & 0xF;
            sum += pixel[1] >> 4;
            sum += pixel[1] & 0xF;
            sum += pixel[0x20] & 0xF;
            sum += pixel[0x21] & 0xF;
            sum += pixel[0x40] & 0xF;
            sum += pixel[0x41] >> 4;
            sum += pixel[0x41] & 0xF;
            average = sum << 1;
            pixel[0x21] &= 0xF;
            pixel[0x21] |= average & 0xF0;
            pixel++;
        }
        pixel++;
    }
}
