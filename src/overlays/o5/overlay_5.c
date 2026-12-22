// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmFree rl_mmFree
#define mmAlloc rl_mmAlloc
#define mathRnd rl_mathRnd
#define viGetCurrentSize rl_viGetCurrentSize
#define texDPInit rl_texDPInit
#define camGetPtr rl_camGetPtr
#define starfieldFastMove rl_starfieldFastMove
#define rainFastDraw rl_rainFastDraw

#include "camera.h"
#include "common.h"
#include "gameVi.h"
#include "math/math.h"
#include "memory.h"
#include "overlays/overlay5.h"
#include "textures.h"

#define STAR_NEAR 8.0f
#define STAR_FAR 300.0f

// Keep the top five bits of each eight-bit channel, with alpha set.
#define PACK_STAR_COLOUR(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xF8) << 3) | (((b) & 0xF8) >> 2) | 1)

// One opaque grey pixel. The coordinates are already clipped, so the fields are not masked.
#define DRAW_STAR(pkt, shade, x, y)                                                   \
    {                                                                                 \
        (pkt)->words.w0 = G_SETPRIMCOLOR << 24;                                       \
        (pkt)->words.w1 = ((shade) << 24) | ((shade) << 16) | ((shade) << 8) | 0xFF;  \
        (pkt)++;                                                                      \
        (pkt)->words.w0 = (G_FILLRECT << 24) | (((x) + 1) << 14) | (((y) + 1) << 2);  \
        (pkt)->words.w1 = ((x) << 14) | ((y) << 2);                                   \
        (pkt)++;                                                                      \
    }

// Volume that the particles wrap around in. The nine limits are passed to starfieldFastMove by value.
typedef struct ParticleField {
    /* 0x00 */ f32 minX;
    /* 0x04 */ f32 maxX;
    /* 0x08 */ f32 sizeX;
    /* 0x0C */ f32 minY;
    /* 0x10 */ f32 maxY;
    /* 0x14 */ f32 sizeY;
    /* 0x18 */ f32 minZ;
    /* 0x1C */ f32 maxZ;
    /* 0x20 */ f32 sizeZ;
    /* 0x24 */ f32 fadeRange;
    /* 0x28 */ f32 fadeScale;
    /* 0x2C */ s32 cameraValid;
    /* 0x30 */ Vec3f velocity;
    /* 0x3C */ Vec3f cameraPos;
} ParticleField;

s32 gStarCount = 0;
Vec3f *gStars = NULL;
s32 gRainCount = 0;
s32 gRainDraw = TRUE;
Vec3f *gRain = NULL;
Gfx gStarfieldDrawSettings[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_OPA_SURF | G_RM_OPA_SURF2),
    gsSPEndDisplayList(),
};

ParticleField gStarfield;
u16 *gStarColours;
ParticleField gRainField;
u32 *gRainColours;

void starfieldFastMove(s32 count, Vec3f *points, f32 dx, f32 dy, f32 dz, f32 minX, f32 maxX, f32 sizeX, f32 minY,
                       f32 maxY, f32 sizeY, f32 minZ, f32 maxZ, f32 sizeZ);
void rainFastDraw(u16 *screen, s32 width, s32 arg2, s32 count, Vec3f *points, u32 *colours, s32 angle, f32 velX,
                  f32 velY, f32 velZ, f32 scale);

Vec3f *starfieldActive(void) {
    return gStars;
}

void starfieldFree(void) {
    if (gStars != NULL) {
        mmFree(gStars);
        gStars = NULL;
        gStarColours = NULL;
    }
}

void starfieldInit(s32 count, s32 width, s32 height, s32 depth, u32 startColour, u32 endColour, s32 fadeRange) {
    s32 i;
    s32 startR;
    s32 startG;
    s32 startB;
    s32 deltaR;
    s32 deltaG;
    s32 deltaB;
    Vec3f *star;
    u16 *colour;

    gStars = (Vec3f *) mmAlloc(count * sizeof(Vec3f) + 256 * sizeof(u16), COLOUR_TAG_WHITE);
    gStarColours = (u16 *) ((u8 *) gStars + count * sizeof(Vec3f));
    gStarCount = count;
    gStarfield.sizeX = width;
    gStarfield.minX = gStarfield.sizeX * -0.5f;
    gStarfield.maxX = gStarfield.sizeX * 0.5f;
    gStarfield.sizeY = height;
    gStarfield.minY = gStarfield.sizeY * -0.5f;
    gStarfield.maxY = gStarfield.sizeY * 0.5f;
    gStarfield.sizeZ = depth;
    gStarfield.minZ = 1.0f;
    gStarfield.maxZ = gStarfield.sizeZ + 1.0f;
    gStarfield.fadeRange = fadeRange;
    gStarfield.fadeScale = 255.0f / gStarfield.fadeRange;
    gStarfield.cameraValid = FALSE;
    width <<= 7;
    height <<= 7;
    depth = (depth + 1) << 8;
    for (i = 0, star = gStars; i < gStarCount; i++) {
        star->x = mathRnd(-width, width) * (1.0f / 256.0f);
        star->y = mathRnd(-height, height) * (1.0f / 256.0f);
        star->z = mathRnd(256, depth) * (1.0f / 256.0f);
        star++;
    }
    startR = (startColour >> 24) & 0xFF;
    startG = (startColour >> 16) & 0xFF;
    startB = (startColour >> 8) & 0xFF;
    deltaR = ((endColour >> 24) & 0xFF) - startR;
    deltaG = ((endColour >> 16) & 0xFF) - startG;
    deltaB = ((endColour >> 8) & 0xFF) - startB;
    for (i = 0, colour = gStarColours; i < 256; i++) {
        *colour++ = PACK_STAR_COLOUR(((deltaR * i) >> 8) + startR, ((deltaG * i) >> 8) + startG,
                                     ((deltaB * i) >> 8) + startB);
    }
}

void starfieldMove(f32 velX, f32 velY, f32 velZ, s32 updateRate) {
    ParticleField *field = &gStarfield;

    field->velocity.x = velX;
    field->velocity.y = velY;
    field->velocity.z = velZ;
    if (gStars != NULL) {
        velX *= updateRate;
        velY *= updateRate;
        velZ *= updateRate;
        starfieldFastMove(gStarCount, gStars, velX, velY, velZ, field->minX, field->maxX, field->sizeX,
                          field->minY, field->maxY, field->sizeY, field->minZ, field->maxZ,
                          field->sizeZ);
    }
}

void starfieldDrawSP(Gfx **dList, f32 scale) {
    Gfx *gfx;
    Vec3f *star;
    s32 count;
    s32 x;
    u32 width;
    u32 height;
    s32 y;
    s32 shade;
    f32 perspective;
    UNUSED s32 pad[2];

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    star = gStars;
    count = gStarCount;
    gfx = *dList;
    gSPDisplayList(gfx++, gStarfieldDrawSettings);
    while (count--) {
        if (star->z >= STAR_NEAR && star->z < STAR_FAR) {
            perspective = scale / star->z;
            x = (s32) (star->x * perspective) + (width >> 1);
            y = (height >> 1) - (s32) (star->y * perspective);
            if (x >= 0 && y >= 0 && x < (s32) width && y < (s32) height) {
                shade = 255 - (s32) ((star->z - STAR_NEAR) * (255.0f / (STAR_FAR - STAR_NEAR)));
                DRAW_STAR(gfx, shade, x, y);
            }
        }
        star++;
    }
    *dList = gfx;
    texDPInit(dList);
}

Vec3f *rainActive(void) {
    return gRain;
}

void rainFree(void) {
    if (gRain != NULL) {
        mmFree(gRain);
        gRain = NULL;
    }
}

void rainInit(s32 count, s32 width, s32 height, s32 depth, s32 startColour, s32 endColour, s32 fadeRange) {
    s32 i;
    s32 startR;
    s32 startG;
    s32 startB;
    s32 startA;
    s32 deltaR;
    s32 deltaG;
    s32 deltaB;
    s32 deltaA;
    s32 blend;
    s32 r;
    s32 g;
    s32 b;
    s32 a;
    s32 dropSize;
    Vec3f *drop;
    u32 *colour;

    gRain = (Vec3f *) mmAlloc(count * (sizeof(Vec3f) + sizeof(u32)), COLOUR_TAG_WHITE);
    dropSize = count * sizeof(Vec3f);
    gRainColours = (u32 *) ((u8 *) gRain + dropSize);
    gRainCount = count;
    gRainField.sizeX = width;
    gRainField.minX = gRainField.sizeX * -0.5f;
    gRainField.maxX = gRainField.sizeX * 0.5f;
    gRainField.sizeY = height;
    gRainField.minY = gRainField.sizeY * -0.5f;
    gRainField.maxY = gRainField.sizeY * 0.5f;
    gRainField.sizeZ = depth;
    gRainField.minZ = gRainField.sizeZ * -0.5f;
    gRainField.maxZ = gRainField.sizeZ * 0.5f;
    gRainField.fadeRange = fadeRange;
    gRainField.fadeScale = 255.0f / gRainField.fadeRange;
    gRainField.cameraValid = FALSE;
    width <<= 7;
    height <<= 7;
    depth <<= 7;
    startR = ((u32) startColour >> 24) & 0xFF;
    startG = ((u32) startColour >> 16) & 0xFF;
    startB = ((u32) startColour >> 8) & 0xFF;
    startA = startColour & 0xFF;
    deltaR = (((u32) endColour >> 24) & 0xFF) - startR;
    deltaG = (((u32) endColour >> 16) & 0xFF) - startG;
    deltaB = (((u32) endColour >> 8) & 0xFF) - startB;
    deltaA = (endColour & 0xFF) - startA;
    for (i = 0, drop = gRain, colour = gRainColours; i < gRainCount; i++, drop++) {
        drop->x = mathRnd(-width, width) * (1.0f / 256.0f);
        drop->y = mathRnd(-height, height) * (1.0f / 256.0f);
        drop->z = mathRnd(-depth, depth) * (1.0f / 256.0f);
        blend = mathRnd(0, 255);
        r = ((deltaR * blend) >> 8) + startR;
        g = ((deltaG * blend) >> 8) + startG;
        b = ((deltaB * blend) >> 8) + startB;
        a = ((deltaA * blend) >> 8) + startA;
        *colour++ = (r << 24) | (g << 16) | (b << 8) | a;
    }
}

void rainMove(f32 velX, f32 velY, f32 velZ, s32 updateRate) {
    Camera *camera;
    f32 cameraVelX;
    f32 cameraVelY;
    f32 cameraVelZ;
    f32 invRate;
    ParticleField *field = &gRainField;

    camera = camGetPtr();
    if (field->cameraValid && updateRate != 0) {
        invRate = 1.0f / updateRate;
        cameraVelX = (field->cameraPos.x - camera->trans.x_position) * invRate;
        cameraVelY = (field->cameraPos.y - camera->trans.y_position) * invRate;
        cameraVelZ = (field->cameraPos.z - camera->trans.z_position) * invRate;
    } else {
        cameraVelZ = cameraVelY = cameraVelX = 0.0f;
    }
    field->cameraPos.x = camera->trans.x_position;
    field->cameraPos.y = camera->trans.y_position;
    field->cameraPos.z = camera->trans.z_position;
    field->cameraValid = TRUE;
    velX += cameraVelX;
    velY += cameraVelY;
    velZ += cameraVelZ;
    field->velocity.x = velX;
    field->velocity.y = velY;
    field->velocity.z = velZ;
    if (gRain != NULL) {
        velX *= updateRate;
        velY *= updateRate;
        velZ *= updateRate;
        starfieldFastMove(gRainCount, gRain, velX, velY, velZ, field->minX, field->maxX, field->sizeX,
                          field->minY, field->maxY, field->sizeY, field->minZ, field->maxZ,
                          field->sizeZ);
    }
}

void rainSetDraw(s32 draw) {
    gRainDraw = draw;
}

void rainResetCamera(void) {
    gRainField.cameraValid = FALSE;
}

void rainDraw(u16 *screen, s32 width, s32 arg2, f32 scale, f32 density) {
    s32 count;
    Camera *camera;
    ParticleField *field = &gRainField;

    if (gRainDraw) {
        count = gRainCount * density;
        if (gRain != NULL && count > 0) {
            camera = camGetPtr();
            rainFastDraw(screen, width, arg2, count, gRain, gRainColours, camera->trans.rotation.x + 0x8000,
                         field->velocity.x, field->velocity.y, field->velocity.z, scale);
        }
    }
}
