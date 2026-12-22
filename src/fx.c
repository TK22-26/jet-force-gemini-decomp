#include "fx.h"
#include "common.h"
#include "camera.h"
#include "gameVi.h"
#include "level.h"
#include "memory.h"
#include "menu.h"
#include "runLink.h"
#include "textures.h"
#include "track.h"
#include "math/math.h"
#include "libc/stdio.h"

#define NUM_LEVEL_EFFECTS 32
#define LEVEL_EFFECT_SPRITE 4
#define LEVEL_EFFECT_SPRITE_ID 0x57

/* Size: 0x2C. The transform and the animation value line up with ObjectSegment1. */
typedef struct LevelEffect {
    /* 0x00 */ Vec3s rotation;
    /* 0x06 */ u8 type;   // 0 = free slot
    /* 0x07 */ u8 loaded; // Resources are allocated
    /* 0x08 */ f32 scale;
    /* 0x0C */ Vec3f position;
    /* 0x18 */ s16 timeLeft;
    /* 0x1A */ s16 age;
    /* 0x1C */ s16 levelNum;
    /* 0x1E */ u8 pad1E[6];
    /* 0x24 */ TextureSprite *sprite;
    /* 0x28 */ f32 animValue;
} LevelEffect;

/* Size: 0x28. The triangles and both vertex buffers follow in the same allocation. */
typedef struct Cone {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ TextureHeader *outerTexture;
    /* 0x08 */ Vertex *vertices[2];
    /* 0x10 */ Triangle *triangles;
    /* 0x14 */ u8 numVertices;
    /* 0x15 */ u8 numSides; // 0 = double cone with eight sides
    /* 0x16 */ u8 vertexBuffer;
    /* 0x18 */ f32 radius;
    /* 0x1C */ s16 yaw;
    /* 0x1E */ s16 pitch;
    /* 0x20 */ s16 length;
    /* 0x22 */ s16 x;
    /* 0x24 */ s16 y;
    /* 0x26 */ s16 z;
} Cone;

extern LevelEffect D_80102760_B1750[NUM_LEVEL_EFFECTS];

s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);

void fxLevelEffectPreloadStub(LevelEffect *effect);
void fxLoadLevelEffectResources(LevelEffect *effect);
void fxFreeLevelEffectResources(LevelEffect *effect);
void fxBuildSimpleCone(Cone *cone, s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length);
void fxBuildConeWithOuterRing(Cone *cone, s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length);
void fxMakeConeTextureCoords(Cone *cone, s16 angle);
void fxTransformConePoints(s32 count, s16 x, s16 y, s16 z, s16 yaw, s16 pitch, Vec3f *in, Vertex *out);

void fxInitLevelEffects(void) {
    s32 i;
    LevelEffect *effect;

    for (i = 0, effect = D_80102760_B1750; i < NUM_LEVEL_EFFECTS; i++, effect++) {
        effect->type = 0;
        effect->loaded = FALSE;
    }
}

void fxAddLevelEffect(s32 type, f32 x, f32 y, f32 z, s16 yRot, s16 xRot, s16 zRot, f32 scale, s32 duration) {
    s32 i;
    LevelEffect *slot;
    LevelEffect *effect;
    s32 loaded;

    slot = D_80102760_B1750;
    effect = NULL;
    for (i = 0; i < NUM_LEVEL_EFFECTS && effect == NULL; i++, slot++) {
        if (slot->type == 0) {
            effect = slot;
        }
    }

    // Every slot is taken. Prefer the oldest unloaded effect, then the oldest loaded one.
    if (effect == NULL) {
        slot = D_80102760_B1750;
        effect = slot;
        loaded = slot->loaded;
        slot++;
        for (i = 1; i < NUM_LEVEL_EFFECTS; i++, slot++) {
            if (!slot->loaded) {
                if (loaded || effect->age < slot->age) {
                    loaded = FALSE;
                    effect = slot;
                }
            } else if (loaded && effect->age < slot->age) {
                effect = slot;
            }
        }
    }

    if (effect->loaded) {
        fxFreeLevelEffectResources(effect);
    }
    effect->rotation.y_rotation = yRot;
    effect->rotation.x_rotation = xRot;
    effect->rotation.z_rotation = zRot;
    effect->type = type;
    effect->scale = scale;
    effect->position.x = x;
    effect->position.y = y;
    effect->position.z = z;
    effect->timeLeft = duration;
    effect->age = 0;
    effect->levelNum = levelGetNumber();
    effect->animValue = 0.0f;
    fxLevelEffectPreloadStub(effect);
    fxLoadLevelEffectResources(effect);
}

void fxClearLevelEffects(void) {
    LevelEffect *effect;
    s32 i;

    effect = D_80102760_B1750;
    for (i = 0; i < NUM_LEVEL_EFFECTS; i++, effect++) {
        if (effect->loaded) {
            fxFreeLevelEffectResources(effect);
        }
        effect->type = 0;
    }
}

void fxLevelFreeLevelEffects(void) {
    LevelEffect *effect;
    s32 i;

    effect = D_80102760_B1750;
    for (i = 0; i < NUM_LEVEL_EFFECTS; i++, effect++) {
        if (effect->loaded) {
            fxFreeLevelEffectResources(effect);
        }
    }
}

void fxLevelAllocateLevelEffects(s32 levelNum) {
    LevelEffect *effect;
    s32 i;

    effect = D_80102760_B1750;
    for (i = 0; i < NUM_LEVEL_EFFECTS; i++, effect++) {
        if (effect->type != 0 && levelNum == effect->levelNum) {
            fxLoadLevelEffectResources(effect);
        }
    }
}

void fxLevelEffectPreloadStub(LevelEffect *effect) {
}

void fxLoadLevelEffectResources(LevelEffect *effect) {
    if (!effect->loaded) {
        if (effect->type == LEVEL_EFFECT_SPRITE) {
            effect->sprite = texLoadSprite(LEVEL_EFFECT_SPRITE_ID, 0);
        }
        effect->loaded = TRUE;
    }
}

void fxFreeLevelEffectResources(LevelEffect *effect) {
    if (effect->loaded) {
        if (effect->type == LEVEL_EFFECT_SPRITE) {
            texFreeSprite(effect->sprite);
        }
        effect->loaded = FALSE;
    }
}

void fxUpdateLevelEffects(s32 updateRate) {
    s32 i;
    s32 flags;
    LevelEffect *effect;

    for (i = 0, effect = D_80102760_B1750; i < NUM_LEVEL_EFFECTS; i++, effect++) {
        if (effect->type != 0) {
            effect->timeLeft -= updateRate;
            effect->age += updateRate;
            if (effect->timeLeft <= 0) {
                effect->timeLeft = 0;
                if (effect->loaded) {
                    fxFreeLevelEffectResources(effect);
                }
                effect->type = 0;
            } else if (effect->type == LEVEL_EFFECT_SPRITE) {
                flags = 1;
                if (texAnimateSprite(effect->sprite, &flags, 0xF, &effect->animValue, updateRate)) {
                    effect->timeLeft = 0;
                }
            }
        }
    }
}

void fxDrawLevelEffects(Gfx **dList, Mtx **mtx, Vertex **vtx, UNUSED Triangle **tris) {
    s32 i;
    s32 count;
    s32 sorted;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 distances[NUM_LEVEL_EFFECTS];
    LevelEffect *effect;
    LevelEffect *effects[NUM_LEVEL_EFFECTS];
    Camera *camera;

    camera = camGetPtr();
    for (i = 0, count = 0, effect = D_80102760_B1750; i < NUM_LEVEL_EFFECTS; i++, effect++) {
        if (effect->type != 0 && effect->loaded) {
            dx = camera->trans.x_position - effect->position.x;
            dy = camera->trans.y_position - effect->position.y;
            dz = camera->trans.z_position - effect->position.z;
            effects[count] = effect;
            distance = (dx * dx) + (dy * dy) + (dz * dz);
            distances[count] = distance;
            count++;
        }
    }

    if (count > 0) {
        // Draw the furthest effects first.
        do {
            sorted = TRUE;
            for (i = 0; i < count - 1; i++) {
                if (distances[i] < distances[i + 1]) {
                    distance = distances[i];
                    effect = effects[i];
                    distances[i] = distances[i + 1];
                    effects[i] = effects[i + 1];
                    distances[i + 1] = distance;
                    effects[i + 1] = effect;
                    sorted = FALSE;
                }
            }
        } while (!sorted);

        for (i = 0; i < count; i++) {
            effect = effects[i];
            if (effect->type == LEVEL_EFFECT_SPRITE) {
                camDoSprite(dList, mtx, vtx, (ObjectSegment1 *) effect, (Sprite *) effect->sprite, 2, 255);
            }
        }
    }
}

void fxFreeCone(Cone *cone) {
    if (cone->texture != NULL) {
        texFreeTexture(cone->texture);
    }
    if (cone->outerTexture != NULL) {
        texFreeTexture(cone->outerTexture);
    }
    mmFree(cone);
}

Cone *fxAllocateCone(s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length, s32 numSides, s32 textureId,
                     s32 outerTextureId) {
    s32 triangleSize;
    s32 vertexSize;
    Cone *cone;

    if (numSides == 0) {
        triangleSize = 40 * sizeof(Triangle);
        vertexSize = 34 * sizeof(Vertex);
    } else {
        triangleSize = numSides * sizeof(Triangle);
        vertexSize = (numSides + 1) * sizeof(Vertex);
    }
    cone = (Cone *) mmAlloc(sizeof(Cone) + triangleSize + (vertexSize * 2), COLOUR_TAG_WHITE);
    if (cone != NULL) {
        if (textureId >= 0) {
            cone->texture = texLoadTexture(textureId);
        } else {
            cone->texture = NULL;
        }
        if (outerTextureId >= 0) {
            cone->outerTexture = texLoadTexture(outerTextureId);
        } else {
            cone->outerTexture = NULL;
        }
        cone->triangles = (Triangle *) (cone + 1);
        cone->vertices[0] = (Vertex *) ((u8 *) cone->triangles + triangleSize);
        cone->vertices[1] = (Vertex *) ((u8 *) cone->vertices[0] + vertexSize);
        cone->numVertices = numSides + 1;
        cone->numSides = numSides;
        cone->vertexBuffer = 0;
        cone->yaw = yaw;
        cone->pitch = pitch;
        cone->length = length;
        cone->radius = radius;
        cone->x = x;
        cone->y = y;
        cone->z = z;
        if (numSides + 1 == 1) {
            fxBuildConeWithOuterRing(cone, x, y, z, yaw, pitch, radius, length);
        } else {
            fxBuildSimpleCone(cone, x, y, z, yaw, pitch, radius, length);
        }
        fxMakeConeTextureCoords(cone, 0);
    }
    return cone;
}

void fxBuildSimpleCone(Cone *cone, s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length) {
    s32 i;
    s32 count;
    s32 angle;
    s32 step;
    Vec3f *point;
    Vec3f points[17];
    Triangle *tri;

    points[0].x = 0.0f;
    points[0].y = 0.0f;
    points[0].z = -length;
    point = &points[1];
    angle = 0;
    count = cone->numSides;
    step = 0x10000 / count;
    while (count--) {
        point->x = Sinf(angle) * radius;
        point->y = Cosf(angle) * radius;
        point->z = 0.0f;
        point++;
        angle += step;
    }
    for (i = 0; i < 2; i++) {
        fxTransformConePoints(cone->numVertices, x, y, z, yaw, pitch, points, cone->vertices[i]);
    }
    tri = cone->triangles;
    for (i = 1; i <= cone->numSides; i++) {
        tri->flags = 0;
        tri->vi0 = i;
        tri->vi1 = i + 1;
        tri->vi2 = 0;
        tri++;
    }
    tri[-1].vi1 = 1;
}

void fxBuildConeWithOuterRing(Cone *cone, s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length) {
    s32 i;
    f32 sine;
    f32 cosine;
    f32 outerRadius;
    f32 outerLength;
    Vec3f *point;
    Vec3f points[17];
    Triangle *tri;
    s32 angle;

    outerRadius = radius * 4.0f;
    outerLength = length * 0.33f;
    points[0].x = 0.0f;
    points[0].y = 0.0f;
    points[0].z = -length;
    point = &points[1];
    for (i = 0; i < 8; i++) {
        angle = i << 13;
        sine = Sinf(angle);
        cosine = Cosf(angle);
        point[0].x = radius * sine;
        point[0].y = radius * cosine;
        point[0].z = 0.0f;
        point[8].x = outerRadius * sine;
        point[8].y = outerRadius * cosine;
        point[8].z = -outerLength;
        point++;
    }
    for (i = 0; i < 2; i++) {
        fxTransformConePoints(17, x, y, z, yaw, pitch, points, cone->vertices[i]);
    }
    tri = cone->triangles;
    for (i = 1; i < 9; i++) {
        tri->flags = 0;
        tri->vi0 = i;
        tri->vi1 = i + 8;
        tri->vi2 = (i & 7) + 9;
        tri++;
        tri->flags = 0;
        tri->vi0 = i;
        tri->vi1 = (i & 7) + 9;
        tri->vi2 = (i & 7) + 1;
        tri++;
    }
    for (i = 1; i < 9; i++) {
        tri->flags = 0;
        tri->vi0 = i;
        tri->vi1 = (i & 7) + 9;
        tri->vi2 = i + 8;
        tri++;
        tri->flags = 0;
        tri->vi0 = i;
        tri->vi1 = (i & 7) + 1;
        tri->vi2 = (i & 7) + 9;
        tri++;
    }
    for (i = 1; i < 9; i++) {
        tri->flags = 0;
        tri->vi0 = i;
        tri->vi1 = (i & 7) + 1;
        tri->vi2 = 0;
        tri++;
    }
}

void fxMakeConeTextureCoords(Cone *cone, s16 angle) {
    s32 i;
    s32 u;
    s32 v;
    s32 step;
    Triangle *tri;
    f32 sine;
    s16 us[20];
    s16 vs[20];
    s32 j;
    f32 cosine;
    s32 numSides;
    s32 startAngle;

    if (cone == NULL) {
        return;
    }
    startAngle = angle;
    if (cone->texture != NULL) {
        u = cone->texture->width << 4;
        v = cone->texture->height << 4;
        tri = cone->triangles;
        if (!cone->numSides) {
            for (j = 0; j < 8; j++) {
                sine = Sinf(startAngle);
                cosine = Cosf(startAngle);
                us[j + 1] = (s32) (102.4f * sine) + u;
                vs[j + 1] = (s32) (102.4f * cosine) + v;
                us[j + 9] = (s32) ((u - 1) * sine) + u;
                vs[j + 9] = (s32) ((v - 1) * cosine) + v;
                startAngle += 0x2000;
            }
            numSides = 32;
            while (numSides--) {
                tri->uv0.u = us[tri->vi0];
                tri->uv0.v = vs[tri->vi0];
                tri->uv1.u = us[tri->vi1];
                tri->uv1.v = vs[tri->vi1];
                tri->uv2.u = us[tri->vi2];
                tri->uv2.v = vs[tri->vi2];
                tri++;
            }
            numSides = 8;
            step = 0x2000;
        } else {
            numSides = cone->numSides;
            step = 0x10000 / numSides;
        }
        for (i = 0; i <= numSides; i++, angle += step) {
            us[i] = (s32) (Sinf(angle) * (u - 1)) + u;
            vs[i] = (s32) (Cosf(angle) * (v - 1)) + v;
        }
        for (i = 0; i < numSides; i++) {
            tri->uv0.u = us[i];
            tri->uv0.v = vs[i];
            tri->uv1.u = us[i + 1];
            tri->uv1.v = vs[i + 1];
            tri->uv2.u = u;
            tri->uv2.v = v;
            tri++;
        }
    }
}

void fxMakeConeLength(Cone *cone, s16 length, s32 intensity) {
    Vertex *vertices;
    Vec3f points[8];
    Vec3f *point;
    s32 i;
    f32 scale;
    f32 radius;
    f32 outerLength;

    if (cone != NULL) {
        cone->vertexBuffer ^= 1;
        vertices = cone->vertices[cone->vertexBuffer];
        point = points;
        point->z = -length;
        mathOneFloatPY((Vec3s *) &cone->yaw, point);
        vertices->x = (s32) points[0].x + cone->x;
        vertices->y = (s32) points[0].y + cone->y;
        vertices->z = (s32) points[0].z + cone->z;
        if (cone->numSides == 0) {
            radius = cone->radius;
            outerLength = cone->length;
            if (intensity < 128) {
                scale = 0.0f;
            } else if (intensity >= 256) {
                scale = 1.0f;
            } else {
                scale = (intensity - 127) * (1.0f / 128.0f);
            }
            radius *= 1.0f + (2.0f * scale);
            outerLength *= 0.25f * scale;
            for (i = 0; i < 8; i++) {
                point->x = Sinf(i << 13) * radius;
                point->y = Cosf(i << 13) * radius;
                point->z = -outerLength;
                point++;
            }
            fxTransformConePoints(8, cone->x, cone->y, cone->z, cone->yaw, cone->pitch, points, &vertices[9]);
        }
    }
}

void fxDrawCone(Gfx **dList, Cone *cone, s32 flags, u8 alpha) {
    s32 textured;

    if (cone != NULL) {
        gDPPipeSync((*dList)++);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, alpha);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 0);
        textured = (cone->texture != NULL) ? TRIN_ENABLE_TEXTURE : TRIN_DISABLE_TEXTURE;
        if (!cone->numSides) {
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(cone->vertices[cone->vertexBuffer]), 17, 0);
            texDPTextureX(dList, cone->outerTexture, flags, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(cone->triangles), 16, textured);
            texDPTextureX(dList, cone->texture, flags, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(&cone->triangles[32]), 8, textured);
            texDPTextureX(dList, cone->outerTexture, flags, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(&cone->triangles[16]), 16, textured);
        } else {
            texDPTextureX(dList, cone->texture, flags, 0);
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(cone->vertices[cone->vertexBuffer]), cone->numVertices, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(cone->triangles), cone->numSides, textured);
        }
        gDPPipeSync((*dList)++);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    }
}

void fxTransformConePoints(s32 count, s16 x, s16 y, s16 z, s16 yaw, s16 pitch, Vec3f *in, Vertex *out) {
    f32 sinPitch;
    f32 cosPitch;
    f32 sinYaw;
    f32 cosYaw;
    f32 inX;
    f32 inY;
    f32 inZ;
    f32 depth;

    sinPitch = Sinf(pitch);
    cosPitch = Cosf(pitch);
    sinYaw = Sinf(yaw);
    cosYaw = Cosf(yaw);
    while (count--) {
        inX = in->x;
        inY = in->y;
        inZ = in->z;
        in++;
        depth = (inZ * cosPitch) + (inY * sinPitch);
        out->x = (s32) ((inX * cosYaw) + (depth * sinYaw)) + x;
        out->y = (s32) ((inY * cosPitch) - (inZ * sinPitch)) + y;
        out->z = (s32) ((depth * cosYaw) - (inX * sinYaw)) + z;
        out->r = 255;
        out->g = 255;
        out->b = 255;
        out->a = 255;
        out++;
    }
}

#define WAKE_FLAG_SINGLE_STRIP 1
#define WAKE_FLAG_ACTIVE 2
#define WAKE_POINT_START 0x80 // First point of a new strip
#define WAKE_MAX_BATCH 16
#define CLEAR_SCREEN_MAX_VERTICES 16
#define CLEAR_SCREEN_MAX_TRIANGLES 16

/* Size: 0x10 */
typedef struct WakeSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ Vertex *outerVertices; // NULL for a single strip
    /* 0x08 */ Triangle *triangles;
    /* 0x0C */ s16 numVertices;
    /* 0x0E */ s16 numTriangles;
} WakeSegment;

/* Size: 0x14 */
typedef struct WakePoint {
    /* 0x00 */ u8 timeLeft;
    /* 0x01 */ u8 opacity;
    /* 0x02 */ s16 angle;
    /* 0x04 */ s16 texV;
    /* 0x06 */ s16 y;
    /* 0x08 */ f32 x;
    /* 0x0C */ f32 z;
    /* 0x10 */ f32 width;
} WakePoint;

/* Size: 0x40. The triangles, segments, points and vertices follow in the same allocation. */
typedef struct Wake {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 maxPoints;
    /* 0x02 */ u8 buffer;
    /* 0x03 */ u8 lifetime;
    /* 0x04 */ f32 startWidth;
    /* 0x08 */ s16 opacity;
    /* 0x0A */ s16 texSpeed;
    /* 0x0C */ f32 widthSpeed;
    /* 0x10 */ WakeSegment *segments;
    /* 0x14 */ WakePoint *points;
    /* 0x18 */ Vertex *vertices[4]; // Two buffers, then two outer buffers
    /* 0x28 */ Triangle *triangles[2];
    /* 0x30 */ TextureHeader *texture;
    /* 0x34 */ s16 texFrame;
    /* 0x36 */ s16 frameSpeed;
    /* 0x38 */ u8 numSegments;
    /* 0x39 */ u8 firstPoint;
    /* 0x3A */ u8 nextPoint;
    /* 0x3B */ u8 numPoints;
    /* 0x3C */ u8 pad3C[4];
} Wake;

/* Size: 0x88 */
typedef struct WakeRipple {
    /* 0x00 */ Triangle triangles[2];
    /* 0x20 */ Vertex vertices[2][4];
    /* 0x70 */ TextureHeader *texture;
    /* 0x74 */ u8 buffer;
    /* 0x75 */ u8 visible;
    /* 0x76 */ s16 opacity;
    /* 0x78 */ s16 texFrame;
    /* 0x7A */ s16 frameSpeed;
    /* 0x7C */ f32 radius;
    /* 0x80 */ f32 height;
    /* 0x84 */ Wake *wake;
} WakeRipple;

/* The object header fields used to create a ripple and its wake. */
typedef struct WakeHeader {
    /* 0x00 */ u8 pad0[0x73];
    /* 0x73 */ s8 wakeType; // -1 = no wake
    /* 0x74 */ u8 pad74[4];
    /* 0x78 */ f32 rippleRadius;
    /* 0x7C */ s16 rippleTexture;
    /* 0x7E */ s16 rippleFrameSpeed;
    /* 0x80 */ f32 wakeStartWidth;
    /* 0x84 */ f32 wakeEndWidth;
    /* 0x88 */ f32 wakeLifetime;
    /* 0x8C */ s16 wakeTexture;
    /* 0x8E */ s16 wakeFrameSpeed;
} WakeHeader;

/* The Object fields used by the ripple functions. */
typedef struct WakeObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ f32 xVelocity;
    /* 0x20 */ f32 yVelocity;
    /* 0x24 */ f32 zVelocity;
    /* 0x28 */ u8 pad28[0x18];
    /* 0x40 */ WakeHeader *header;
    /* 0x44 */ u8 pad44[0x14];
    /* 0x58 */ WakeRipple *ripple;
} WakeObject;

s32 D_800A6780_A7380 = FALSE; // Clear screen effects are disabled
s32 D_800A6784_A7384 = TRUE;
s32 D_800A6788_A7388 = 0;
s32 D_800A678C_A738C = 0;
s32 D_800A6790_A7390 = 0;
u16 D_800A6794_A7394 = 0;
u16 D_800A6798_A7398 = 0;
u16 D_800A679C_A739C = 0;
s8 D_800A67A0_A73A0 = 0;
Vertex *D_800A67A4_A73A4[2] = { NULL, NULL };
Triangle *D_800A67AC_A73AC[2] = { NULL, NULL };
s32 D_800A67B4_A73B4 = 0;
Gfx D_800A67B8_A73B8[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetTextureLUT(G_TT_NONE),
    gsDPSetTextureDetail(G_TD_CLAMP),
    gsDPSetTexturePersp(G_TP_NONE),
    gsDPSetTextureFilter(G_TF_BILERP),
    gsDPSetTextureConvert(G_TC_FILT),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsDPSetRenderMode(G_RM_CLD_SURF, G_RM_CLD_SURF2),
    gsSPEndDisplayList(),
};
s16 D_800A6810_A7410[] = {
    -480, 120,  -320, 120,  -160, 120,  0, 120,  160, 120,  320, 120,  480, 120,
    -480, -120, -320, -120, -160, -120, 0, -120, 160, -120, 320, -120, 480, -120,
};
s16 D_800A6848_A7448[] = {
    -160, 360, -160, 240, -160, 120, -160, 0, -160, -120, -160, -240, -160, -240,
    160,  360, 160,  240, 160,  120, 160,  0, 160,  -120, 160,  -240, 160,  -240,
};
u8 D_800A6880_A7480[] = { 0, 2, 4, 14, 16, 18, 8, 10, 12, 22, 24, 26 };
u8 D_800A688C_A748C[] = { 4, 6, 8, 18, 20, 22, 4, 6, 8, 18, 20, 22 };
u8 D_800A6898_A7498[] = { 0, 3, 1, 1, 3, 4, 1, 4, 2, 2, 4, 5, 6, 9, 7, 7, 9, 10, 7, 10, 8, 8, 10, 11 };
u8 D_800A68B0_A74B0[] = { 255, 255, 0, 255, 255, 0, 0, 255, 255, 0, 255, 255 };
s16 D_800A68BC_A74BC[] = {
    -800, 120,  -480, 120,  -160, 120,  160, 120,  480, 120,  800, 120,
    -800, -120, -480, -120, -160, -120, 160, -120, 480, -120, 800, -120,
};
u8 D_800A68EC_A74EC[] = { 0, 2, 4, 12, 14, 8, 10, 18, 20, 22 };
u8 D_800A68F8_A74F8[] = { 4, 6, 8, 16, 18, 4, 6, 14, 16, 18 };
u8 D_800A6904_A7504[] = { 0, 1, 3, 1, 3, 4, 1, 4, 2, 5, 7, 8, 5, 8, 6, 6, 8, 9 };
u8 D_800A6918_A7518[] = { 255, 255, 0, 255, 0, 0, 255, 0, 255, 255 };
Gfx D_800A6928_A7528[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_FOG),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_1CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_CLD_SURF | G_RM_CLD_SURF2),
    gsSPEndDisplayList(),
};

s32 D_800A6950_A7550 = 0; // Wake opacity
Gfx D_800A6958_A7558[] = {
    gsDPSetCombineLERP(0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_DISABLE | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_1CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_ZB_CLD_SURF | G_RM_ZB_CLD_SURF2),
};
extern Gfx D_A6958[]; // Physical address of D_800A6958_A7558

extern s32 D_80102D38_B1D28;
extern u8 D_80102D50_B1D40;
extern u8 D_80102D58_B1D48;
extern u8 D_80102D70_B1D60;
extern u8 D_80102D88_B1D78;
extern s32 D_80102D8C_B1D7C;
extern s32 D_80102D90_B1D80;
extern s32 D_80102D94_B1D84;
extern s32 D_80102D98_B1D88;
extern s32 D_80102DA0_B1D90;
extern s32 D_80102DA4_B1D94;
extern f32 D_80102DA8_B1D98;
extern f32 D_80102DAC_B1D9C;
extern Vec3f *D_80102DB0_B1DA0;
extern Vec3f *D_80102DB4_B1DA4;
extern Vec3f *D_80102DB8_B1DA8;
extern s32 D_80102DBC_B1DAC;

void camOrthoYAspect(f32 aspect);

Wake *wakeAllocate(s32 singleStrip, f32 lifetime, f32 startWidth, f32 endWidth, s32 textureId, f32 frameSpeed);
void wakeUpdate(Wake *wake, f32 x, f32 y, f32 z, s16 angle, s32 updateRate);
void wakeDraw(Wake *wake, Gfx **dList);
void fxResetScreenTransition(void);
void fxSetupScreenFade(UnkScreenStruct *screen);
void fxUpdateScreenFade(s32 updateRate);
void fxDrawScreenFade(Gfx **dList, Mtx **mtx, Vertex **vtx);
void fxSetupScreenWipe(UnkScreenStruct *screen, s32 numVertices, s32 numTriangles, s16 *points, u8 *startPoints,
                         u8 *endPoints, u8 *startAlphas, u8 *endAlphas, u8 *indices);
void fxUpdateScreenWipe(s32 updateRate);
void fxDrawLeftRightWipe(Gfx **dList, Mtx **mtx, Vertex **vtx);
void fxDrawTopBottomWipe(Gfx **dList, Mtx **mtx, Vertex **vtx);
void fxDrawSlantedWipe(Gfx **dList, Mtx **mtx, Vertex **vtx);
void fxSetupColourTransition(UnkScreenStruct *screen);
void fxUpdateColourTransition(s32 updateRate);
void fxDrawColourTransition(Gfx **dList, Mtx **mtx, Vertex **vtx);
void fxResetCpuTextures(void);

Wake *wakeAllocate(s32 singleStrip, f32 lifetime, f32 startWidth, f32 endWidth, s32 textureId, f32 frameSpeed) {
    s32 i;
    s32 j;
    u8 *data;
    Wake *wake;
    s32 numFrames;
    s32 numPoints;
    s32 size;
    s32 numSegments;
    s32 numVertices;
    s32 numVertexBuffers;
    s32 numBuffers;
    s32 numTriangles;
    s32 segmentSize;
    s32 pointSize;
    s32 vertexSize;
    s32 triangleSize;

#ifdef VERSION_pal
    numFrames = lifetime * 50.0f;
#else
    numFrames = lifetime * 60.0f;
#endif
    numPoints = (numFrames + 5) >> 1;
    numSegments = numPoints;
    segmentSize = numSegments * sizeof(WakeSegment);
    pointSize = numPoints * sizeof(WakePoint);
    numVertices = numPoints * 2;
    vertexSize = numVertices * sizeof(Vertex);
    triangleSize = numVertices * sizeof(Triangle);
    numVertexBuffers = 2;
    numTriangles = numPoints * 2;
    numBuffers = 2;
    if (!singleStrip) {
        numVertexBuffers = 4;
    }
    size = segmentSize + pointSize + (numVertexBuffers * vertexSize) + (numBuffers * triangleSize) + sizeof(Wake);
    wake = (Wake *) mmAlloc2(size, COLOUR_TAG_BLUE);
    if (wake != NULL) {
        data = (u8 *) (wake + 1);
        for (i = 0; i < numBuffers; i++) {
            wake->triangles[i] = (Triangle *) (data + (i * triangleSize));
        }
        data = (u8 *) wake->triangles[1] + triangleSize;
        wake->segments = (WakeSegment *) data;
        data += segmentSize;
        wake->points = (WakePoint *) data;
        wake->vertices[2] = NULL;
        wake->vertices[3] = NULL;
        data += pointSize;
        for (i = 0; i < numVertexBuffers; i++) {
            wake->vertices[i] = (Vertex *) (data + (i * vertexSize));
        }
        wake->texture = texLoadTexture(textureId);
        if (wake->texture != NULL) {
            if (singleStrip) {
                wake->flags = WAKE_FLAG_SINGLE_STRIP;
            } else {
                wake->flags = 0;
            }
            wake->maxPoints = numPoints;
            wake->buffer = 0;
            wake->lifetime = numFrames;
            wake->startWidth = startWidth;
            wake->opacity = 0;
            wake->texSpeed = ((wake->texture->height - 1) << 8) / wake->lifetime;
            wake->widthSpeed = (endWidth - startWidth) / wake->lifetime;
            for (i = 0; i < numVertexBuffers; i++) {
                for (j = 0; j < numVertices; j++) {
                    wake->vertices[i][j].r = 255;
                    wake->vertices[i][j].g = 255;
                    wake->vertices[i][j].b = 255;
                }
            }
            for (i = 0; i < numBuffers; i++) {
                for (j = 0; j < numTriangles; j++) {
                    wake->triangles[i][j].flags = BACKFACE_DRAW;
                }
            }
            wake->texFrame = 0;
#ifdef VERSION_pal
            wake->frameSpeed = (frameSpeed * 256.0f) / 50.0f;
#else
            wake->frameSpeed = (frameSpeed * 256.0f) / 60.0f;
#endif
            wake->numSegments = 0;
            wake->firstPoint = 0;
            wake->nextPoint = 0;
            wake->numPoints = 0;
        } else {
            mmFree(wake);
            wake = NULL;
        }
    }
    return wake;
}

s32 wakeSetupRipple(WakeObject *obj, WakeRipple *ripple) {
    s32 i;
    s32 j;
    s32 size;
    s32 offset;
    s32 u;
    s32 v;
    Triangle *tri;
    WakeHeader *header;

    if ((s32) ripple & 7) {
        size = 8 - ((s32) ripple & 7);
        ripple = (WakeRipple *) ((u8 *) ripple + size);
    } else {
        size = 0;
    }
    size += (s32) mmAlign4((u8 *) sizeof(WakeRipple));
    obj->ripple = ripple;
    header = obj->header;
    ripple->texture = texLoadTexture(header->rippleTexture);
    if (ripple->texture == NULL) {
        return 0;
    }
    u = (ripple->texture->width - 1) << 5;
    v = (ripple->texture->height - 1) << 5;
    tri = ripple->triangles;
    tri->flags = BACKFACE_DRAW;
    tri->vi0 = 0;
    tri->uv0.u = u;
    tri->uv0.v = 0;
    tri->vi1 = 1;
    tri->uv1.u = 0;
    tri->uv1.v = 0;
    tri->vi2 = 2;
    tri->uv2.u = u;
    tri->uv2.v = v;
    tri++;
    tri->flags = BACKFACE_DRAW;
    tri->vi0 = 1;
    tri->uv0.u = 0;
    tri->uv0.v = 0;
    tri->vi1 = 2;
    tri->uv1.u = u;
    tri->uv1.v = v;
    tri->vi2 = 3;
    tri->uv2.u = 0;
    tri->uv2.v = v;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            ripple->vertices[i][j].r = 255;
            ripple->vertices[i][j].g = 255;
            ripple->vertices[i][j].b = 255;
            ripple->vertices[i][j].a = 255;
        }
    }
    ripple->buffer = 0;
    ripple->visible = FALSE;
    ripple->opacity = 0;
    ripple->texFrame = 0;
    ripple->frameSpeed = header->rippleFrameSpeed;
    ripple->radius = header->rippleRadius;
    trackPolyHeight(obj->trans.x_position, obj->trans.z_position, &ripple->height, 0x2000);
    ripple->wake = NULL;
    if (header->wakeType != -1) {
        ripple->wake = wakeAllocate(header->wakeType, header->wakeLifetime, header->wakeStartWidth,
                                    header->wakeEndWidth, header->wakeTexture, header->wakeFrameSpeed);
    }
    return size;
}

void wakeFree(Wake *wake) {
    if (wake->texture != NULL) {
        texFreeTexture(wake->texture);
    }
    mmFree(wake);
}

void wakeFreeRipple(WakeRipple *ripple) {
    if (ripple->texture != NULL) {
        texFreeTexture(ripple->texture);
    }
    if (ripple->wake != NULL) {
        wakeFree(ripple->wake);
    }
}

void wakeUpdate(Wake *wake, f32 x, f32 y, f32 z, s16 angle, s32 updateRate) {
    s32 index;
    s32 count;
    s32 newStrip;
    s32 started;
    s32 numVertices;
    s32 numTriangles;
    s32 vi;
    s32 v;
    s32 u;
    s32 alpha;
    f32 sine;
    f32 cosine;
    WakePoint *point;
    Vertex *vertices;
    Vertex *outerVertices;
    Triangle *tri;

    // Retire the oldest points.
    index = wake->firstPoint;
    count = wake->numPoints;
    while (count--) {
        point = &wake->points[index];
        index++;
        if (index >= wake->maxPoints) {
            index = 0;
        }
        if (updateRate >= point->timeLeft) {
            wake->firstPoint = index;
            wake->numPoints--;
        } else {
            count = 0;
        }
    }
    wake->points[wake->firstPoint].opacity |= WAKE_POINT_START;

    newStrip = FALSE;
    if (wake->flags & WAKE_FLAG_ACTIVE) {
        if (wake->opacity == 0) {
            newStrip = TRUE;
        }
        wake->opacity += 64;
        if (wake->opacity > 255) {
            wake->opacity = 255;
        }
        D_800A6950_A7550 += updateRate * 16;
        if (D_800A6950_A7550 > 255) {
            D_800A6950_A7550 = 255;
        }
    } else {
        wake->opacity -= 64;
        if (wake->opacity < 0) {
            wake->opacity = 0;
        }
        D_800A6950_A7550 -= updateRate * 16;
        if (D_800A6950_A7550 < 0) {
            D_800A6950_A7550 = 0;
        }
    }

    if (wake->opacity != 0 && wake->numPoints < wake->maxPoints) {
        point = &wake->points[wake->nextPoint];
        point->timeLeft = wake->lifetime;
        point->opacity = wake->opacity >> 1;
        if (newStrip) {
            point->opacity |= WAKE_POINT_START;
        }
        point->angle = angle;
        point->texV = (wake->texture->height - 1) << 8;
        point->y = y;
        point->x = x;
        point->z = z;
        point->width = wake->startWidth;
        wake->nextPoint++;
        if (wake->nextPoint >= wake->maxPoints) {
            wake->nextPoint = 0;
        }
        wake->numPoints++;
    }

    wake->buffer = 1 - wake->buffer;
    wake->numSegments = 0;
    if (wake->numPoints != 0) {
        vertices = wake->vertices[wake->buffer];
        outerVertices = wake->vertices[wake->buffer + 2];
        tri = wake->triangles[wake->buffer];
        index = wake->firstPoint;
        vi = 0;
        numTriangles = 0;
        numVertices = 0;
        started = FALSE;
        u = (wake->texture->width - 1) << 5;
        while (index != wake->nextPoint) {
            point = &wake->points[index];
            index++;
            if (index >= wake->maxPoints) {
                index = 0;
            }
            if (point->opacity & WAKE_POINT_START) {
                vi = 0;
                if (started) {
                    wake->segments[wake->numSegments].numVertices = numVertices;
                    wake->segments[wake->numSegments].numTriangles = numTriangles;
                    wake->numSegments++;
                }
                started = TRUE;
                wake->segments[wake->numSegments].vertices = vertices;
                wake->segments[wake->numSegments].outerVertices = outerVertices;
                wake->segments[wake->numSegments].triangles = tri;
                numTriangles = 0;
                numVertices = 0;
            }
            point->timeLeft -= updateRate;
            point->width += wake->widthSpeed * updateRate;
            point->texV -= wake->texSpeed * updateRate;
            sine = Sinf(point->angle) * point->width;
            cosine = Cosf(point->angle) * point->width;
            alpha = ((point->opacity & 0x7F) * D_800A6950_A7550) >> 7;
            vertices->x = point->x - cosine;
            vertices->y = point->y;
            vertices->z = point->z + sine;
            vertices->a = alpha;
            vertices++;
            numVertices += 2;
            if (outerVertices == NULL) {
                vertices->x = point->x + cosine;
                vertices->z = point->z - sine;
            } else {
                vertices->x = point->x;
                vertices->z = point->z;
                outerVertices->x = point->x + cosine;
                outerVertices->y = point->y;
                outerVertices->z = point->z - sine;
                outerVertices->a = alpha;
                outerVertices++;
                outerVertices->x = vertices->x;
                outerVertices->y = point->y;
                outerVertices->z = vertices->z;
                outerVertices->a = alpha;
                outerVertices++;
            }
            vertices->y = point->y;
            vertices->a = alpha;
            vertices++;
            v = point->texV >> 3;
            if (vi != 0) {
                tri->vi2 = vi;
                tri->uv2.u = 0;
                tri->uv2.v = v;
                tri++;
                tri->vi1 = vi;
                tri->uv1.u = 0;
                tri->uv1.v = v;
                tri->vi2 = vi + 1;
                tri->uv2.u = u;
                tri->uv2.v = v;
                tri++;
                numTriangles += 2;
                if (vi + 2 > WAKE_MAX_BATCH) {
                    vi = 0;
                }
            }
            tri[0].vi0 = vi;
            tri[0].uv0.u = 0;
            tri[0].uv0.v = v;
            tri[0].vi1 = vi + 1;
            tri[0].uv1.u = u;
            tri[0].uv1.v = v;
            tri[1].vi0 = vi + 1;
            tri[1].uv0.u = u;
            tri[1].uv0.v = v;
            vi += 2;
        }
        wake->segments[wake->numSegments].numVertices = numVertices;
        wake->segments[wake->numSegments].numTriangles = numTriangles;
        wake->numSegments++;
        wake->texFrame += wake->frameSpeed * updateRate;
        while (wake->texFrame >= wake->texture->numOfTextures) {
            wake->texFrame -= wake->texture->numOfTextures;
        }
    }
}

void wakeUpdateRipple(WakeObject *obj, s32 updateRate) {
    Vertex *vertex;
    s32 height;
    WakeRipple *ripple;
    s16 angle;

    ripple = obj->ripple;
    if (ripple != NULL) {
        if (ripple->visible) {
            ripple->opacity += 32;
            if (ripple->opacity > 255) {
                ripple->opacity = 255;
            }
        } else {
            ripple->opacity -= 32;
            if (ripple->opacity < 0) {
                ripple->opacity = 0;
            }
        }
        if (ripple->frameSpeed != 0 && ripple->texture != NULL) {
            ripple->texFrame += ripple->frameSpeed * updateRate;
            while (ripple->texFrame >= ripple->texture->numOfTextures) {
                ripple->texFrame -= ripple->texture->numOfTextures;
            }
        }
        if (ripple->opacity != 0) {
            ripple->buffer = 1 - ripple->buffer;
            height = ripple->height;
            vertex = ripple->vertices[ripple->buffer];
            vertex->x = obj->trans.x_position + ripple->radius;
            vertex->y = height;
            vertex->z = obj->trans.z_position - ripple->radius;
            vertex++;
            vertex->x = obj->trans.x_position - ripple->radius;
            vertex->y = height;
            vertex->z = obj->trans.z_position - ripple->radius;
            vertex++;
            vertex->x = obj->trans.x_position + ripple->radius;
            vertex->y = height;
            vertex->z = obj->trans.z_position + ripple->radius;
            vertex++;
            vertex->x = obj->trans.x_position - ripple->radius;
            vertex->y = height;
            vertex->z = obj->trans.z_position + ripple->radius;
        }
        angle = Arctanf(obj->xVelocity, obj->zVelocity);
        if (ripple->wake != NULL) {
            wakeUpdate(ripple->wake, obj->trans.x_position, ripple->height, obj->trans.z_position, angle, updateRate);
        }
    }
}

void wakeDraw(Wake *wake, Gfx **dList) {
    s32 i;
    s32 frac;
    s32 numTriangles;
    s32 count;
    Vertex *vertices;
    Vertex *outerVertices;
    Triangle *triangles;

    if (wake->numSegments > 0) {
        texDPTextureX(dList, wake->texture, 0x1F, wake->texFrame << 8);
        if (wake->texture->flags & 0x40) {
            frac = wake->texFrame & 0xFF;
        } else {
            frac = 255;
        }
        gDPSetEnvColor((*dList)++, frac, frac, frac, frac);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        for (i = 0; i < wake->numSegments; i++) {
            vertices = wake->segments[i].vertices;
            outerVertices = wake->segments[i].outerVertices;
            triangles = wake->segments[i].triangles;
            numTriangles = wake->segments[i].numTriangles;
            while (numTriangles != 0) {
                if (numTriangles > WAKE_MAX_BATCH) {
                    numTriangles -= WAKE_MAX_BATCH;
                    count = WAKE_MAX_BATCH;
                } else {
                    count = numTriangles;
                    numTriangles = 0;
                }
                gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertices), count + 2, 0);
                gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), count, TRIN_ENABLE_TEXTURE);
                vertices += count;
                if (outerVertices != NULL) {
                    gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(outerVertices), count + 2, 0);
                    gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), count, TRIN_ENABLE_TEXTURE);
                    outerVertices += count;
                }
                triangles = (Triangle *) ((u8 *) triangles + (count * 16));
            }
        }
        if (frac != 255) {
            gDPPipeSync((*dList)++);
            gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        }
    }
}

void wakeDrawRipple(WakeRipple *ripple, Gfx **dList) {
    s32 frac;

    if (ripple != NULL && ripple->texture != NULL) {
        if (ripple->opacity != 0) {
            texDPTextureX(dList, ripple->texture, 0xF, ripple->texFrame << 8);
            gDkrDmaDisplayList((*dList)++, D_A6958, 2);
            if (ripple->texture->flags & 0x40) {
                frac = ripple->texFrame & 0xFF;
            } else {
                frac = 255;
            }
            gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255,
                            ((255 - (D_800A6950_A7550 >> 1)) * ripple->opacity) >> 8);
            gDPSetEnvColor((*dList)++, frac, frac, frac, frac);
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(ripple->vertices[ripple->buffer]), 4, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(ripple->triangles), 2, TRIN_ENABLE_TEXTURE);
            texDPInit(dList);
        }
        if (ripple->wake != NULL) {
            wakeDraw(ripple->wake, dList);
        }
        gDPPipeSync((*dList)++);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
    }
}

void fxInit(void) {
    Triangle **triangles = D_800A67AC_A73AC;
    Vertex **vertices = D_800A67A4_A73A4;
    Vec3f **points = &D_80102DB0_B1DA0;
    Vec3f **pointSpeeds = &D_80102DB4_B1DA4;

    D_800A67AC_A73AC[0] =
        (Triangle *) mmAlloc((2 * CLEAR_SCREEN_MAX_TRIANGLES * sizeof(Triangle)) +
                                 (2 * CLEAR_SCREEN_MAX_VERTICES * sizeof(Vertex)) +
                                 (3 * CLEAR_SCREEN_MAX_VERTICES * sizeof(Vec3f)),
                             COLOUR_TAG_YELLOW);
    triangles[1] = D_800A67AC_A73AC[0] + CLEAR_SCREEN_MAX_TRIANGLES;
    vertices[0] = (Vertex *) (D_800A67AC_A73AC[1] + CLEAR_SCREEN_MAX_TRIANGLES);
    vertices[1] = D_800A67A4_A73A4[0] + CLEAR_SCREEN_MAX_VERTICES;
    *points = (Vec3f *) (D_800A67A4_A73A4[1] + CLEAR_SCREEN_MAX_VERTICES);
    *pointSpeeds = D_80102DB0_B1DA0 + CLEAR_SCREEN_MAX_VERTICES;
    D_80102DB8_B1DA8 = D_80102DB4_B1DA4 + CLEAR_SCREEN_MAX_VERTICES;
    fxResetCpuTextures();
}

void disableClearScreen(void) {
    D_800A6780_A7380 = TRUE;
}

void enableClearScreen(void) {
    D_800A6780_A7380 = FALSE;
}

s32 fxFadeOn(void) {
    if (D_800A6784_A7384 && (D_800A6794_A7394 || (D_800A6798_A7398 && D_800A67A0_A73A0))) {
        return TRUE;
    }
    return FALSE;
}

#if defined(VERSION_pal) || defined(VERSION_jpn)
u32 fxGetFadeFillColour(void) {
    u32 pixel = ((D_80102D50_B1D40 & 0xF8) << 8) | ((D_80102D58_B1D48 & 0xF8) << 3) | ((D_80102D70_B1D60 & 0xF8) >> 2);

    pixel |= pixel << 16;
    return pixel;
}
#endif

// has a match here: https://decomp.me/scratch/fDplg
// but should probably only be ported in here once more of the fx code and it's data / bss has been defined
s32 setupClearScreen(UnkScreenStruct *screen) {
    if (D_800A6780_A7380) {
        return 0;
    }
    fxResetScreenTransition();
    D_800A6784_A7384 = TRUE;
    if (screen == NULL) {
        return 0;
    }
    D_800A6794_A7394 = screen->unk4;
    D_800A679C_A739C = screen->unk4;
    D_800A6798_A7398 = screen->unk6;
    D_800A67A0_A73A0 = !(screen->unk0 & 0x80);
    D_80102D38_B1D28 = screen->unk0 & 0x3F;
    D_800A678C_A738C = screen->unk0 & 0x40;
    D_800A6788_A7388 = 0;
    if (!D_800A67A0_A73A0) {
        D_800A6788_A7388 += 2;
    }
    if (D_800A6794_A7394 > 0) {
        D_80102D8C_B1D7C = D_80102D50_B1D40;
        D_80102D90_B1D80 = D_80102D58_B1D48;
        D_80102D94_B1D84 = D_80102D70_B1D60;
        D_80102D50_B1D40 = screen->unk1;
        D_80102D58_B1D48 = screen->unk2;
        D_80102D70_B1D60 = screen->unk3;
        switch (D_80102D38_B1D28) {
            case 0:
                fxSetupScreenFade(screen);
                break;
            case 1:
                fxSetupScreenWipe(screen, 12, 8, D_800A6810_A7410, D_800A6880_A7480, D_800A688C_A748C,
                                    D_800A68B0_A74B0, D_800A68B0_A74B0, D_800A6898_A7498);
                break;
            case 2:
                fxSetupScreenWipe(screen, 12, 8, D_800A6848_A7448, D_800A6880_A7480, D_800A688C_A748C,
                                    D_800A68B0_A74B0, D_800A68B0_A74B0, D_800A6898_A7498);
                break;
            case 3:
            case 4:
            case 5:
                fxSetupScreenWipe(screen, 10, 6, D_800A68BC_A74BC, D_800A68EC_A74EC, D_800A68F8_A74F8,
                                    D_800A6918_A7518, D_800A6918_A7518, D_800A6904_A7504);
                break;
            case 6:
                fxSetupColourTransition(screen);
                break;
        }
    }
    return D_800A6790_A7390;
}

s32 updateClearScreen(s32 updateRate) {
    if (D_800A6788_A7388) {
        D_800A6788_A7388--;
        updateRate = 0;
    } else if (updateRate > 5) {
        updateRate = 5;
    }
    if (D_800A6790_A7390) {
        if (D_800A6794_A7394 == 0) {
            D_800A6790_A7390 = -1;
        }
        if (D_800A6794_A7394 == 0 && D_800A6798_A7398 == 0) {
            fxResetScreenTransition();
        } else {
            if (D_800A6794_A7394 > 0) {
                D_800A67B4_A73B4 = 1 - D_800A67B4_A73B4;
            }
            switch (D_80102D38_B1D28) {
                case 0:
                    fxUpdateScreenFade(updateRate);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                    fxUpdateScreenWipe(updateRate);
                    break;
                case 6:
                    fxUpdateColourTransition(updateRate);
                    break;
            }
        }
    }
    return D_800A6790_A7390;
}

void drawClearScreen(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    if (D_800A6790_A7390) {
        if (osTvType == OS_TV_TYPE_PAL) {
            camOrthoYAspect(1.4f);
        } else {
            camOrthoYAspect(1.2f);
        }
        camStandardOrtho(dList, mtx);
        camOrthoYAspect(1.0f);
        switch (D_80102D38_B1D28) {
            case 0:
                fxDrawScreenFade(dList, mtx, vtx);
                break;
            case 1:
                fxDrawLeftRightWipe(dList, mtx, vtx);
                break;
            case 2:
                fxDrawTopBottomWipe(dList, mtx, vtx);
                break;
            case 3:
            case 4:
            case 5:
                fxDrawSlantedWipe(dList, mtx, vtx);
                break;
            case 6:
                fxDrawColourTransition(dList, mtx, vtx);
                break;
        }
        camSetView(dList, mtx);
    }
}

void fxResetScreenTransition(void) {
    D_800A6790_A7390 = 0;
    D_800A67B4_A73B4 = 0;
}

void fxSetupScreenFade(UnkScreenStruct *screen) {
    if (screen->unk0 & 0x80) {
        D_80102DA8_B1D98 = 255.0f;
        D_80102DAC_B1D9C = -255.0f / D_800A6794_A7394;
    } else {
        D_80102DA8_B1D98 = 0.0f;
        D_80102DAC_B1D9C = 255.0f / D_800A6794_A7394;
    }
    D_800A6790_A7390 = 1;
}

void fxUpdateScreenFade(s32 updateRate) {
    s32 done;

    do {
        done = TRUE;
        if (D_800A6794_A7394 > 0) {
            if (updateRate < D_800A6794_A7394) {
                D_80102DA8_B1D98 += D_80102DAC_B1D9C * updateRate;
                D_800A6794_A7394 -= updateRate;
            } else {
                if (D_80102DAC_B1D9C < 0.0f) {
                    D_80102DA8_B1D98 = 0.0f;
                } else {
                    D_80102DA8_B1D98 = 255.0f;
                }
                updateRate -= D_800A6794_A7394;
                done = FALSE;
                D_800A6794_A7394 = 0;
            }
            if (D_80102DA8_B1D98 < 0.0f) {
                D_80102DA8_B1D98 = 0.0f;
            } else if (D_80102DA8_B1D98 > 255.0f) {
                D_80102DA8_B1D98 = 255.0f;
            }
            D_80102D88_B1D78 = D_80102DA8_B1D98;
        } else if (D_800A6798_A7398 != 0xFFFF) {
            if (updateRate < D_800A6798_A7398) {
                D_800A6798_A7398 -= updateRate;
            } else {
                updateRate -= D_800A6798_A7398;
                D_800A6798_A7398 = 0;
                if (D_800A678C_A738C) {
                    D_800A678C_A738C = 0;
                    D_800A6794_A7394 = D_800A679C_A739C;
                    D_80102DAC_B1D9C = -D_80102DAC_B1D9C;
                    done = FALSE;
                }
            }
        }
    } while (!done && updateRate > 0);
}

void fxDrawScreenFade(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    gSPDisplayList((*dList)++, D_800A67B8_A73B8);
    gDPSetPrimColor((*dList)++, 0, 0, D_80102D50_B1D40, D_80102D58_B1D48, D_80102D70_B1D60, D_80102D88_B1D78);
    gDPSetCombineMode((*dList)++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPFillRectangle((*dList)++, 0, 0, width, height);
    texDPInit(dList);
}

void fxSetupScreenWipe(UnkScreenStruct *screen, s32 numVertices, s32 numTriangles, s16 *points, u8 *startPoints,
                         u8 *endPoints, u8 *startAlphas, u8 *endAlphas, u8 *indices) {
    s32 i;
    s32 j;
    f32 scaleX;
    f32 scaleY;
    f32 invDuration;
    u8 *temp;

    viGetScaleXY(&scaleX, &scaleY);
    if (screen->unk0 & 0x80) {
        temp = startPoints;
        startPoints = endPoints;
        endPoints = temp;
        temp = startAlphas;
        startAlphas = endAlphas;
        endAlphas = temp;
    }
    invDuration = 1.0f / D_800A6794_A7394;
    for (i = 0; i < numVertices; i++) {
        D_80102DB0_B1DA0[i].x = points[startPoints[i]] * scaleX;
        D_80102DB0_B1DA0[i].y = points[startPoints[i] + 1] * scaleY;
        D_80102DB0_B1DA0[i].z = startAlphas[i];
        D_80102DB8_B1DA8[i].x = points[endPoints[i]] * scaleX;
        D_80102DB8_B1DA8[i].y = points[endPoints[i] + 1] * scaleY;
        D_80102DB8_B1DA8[i].z = endAlphas[i];
        D_80102DB4_B1DA4[i].x = (D_80102DB8_B1DA8[i].x - D_80102DB0_B1DA0[i].x) * invDuration;
        D_80102DB4_B1DA4[i].y = (D_80102DB8_B1DA8[i].y - D_80102DB0_B1DA0[i].y) * invDuration;
        D_80102DB4_B1DA4[i].z = (D_80102DB8_B1DA8[i].z - D_80102DB0_B1DA0[i].z) * invDuration;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < numVertices; j++) {
            D_800A67A4_A73A4[i][j].z = -16;
            D_800A67A4_A73A4[i][j].r = D_80102D50_B1D40;
            D_800A67A4_A73A4[i][j].g = D_80102D58_B1D48;
            D_800A67A4_A73A4[i][j].b = D_80102D70_B1D60;
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < numTriangles; j++) {
            D_800A67AC_A73AC[i][j].flags = BACKFACE_DRAW;
            D_800A67AC_A73AC[i][j].vi0 = indices[j * 3];
            D_800A67AC_A73AC[i][j].uv0.u = 0;
            D_800A67AC_A73AC[i][j].uv0.v = 0;
            D_800A67AC_A73AC[i][j].vi1 = indices[j * 3 + 1];
            D_800A67AC_A73AC[i][j].uv1.u = 0;
            D_800A67AC_A73AC[i][j].uv1.v = 0;
            D_800A67AC_A73AC[i][j].vi2 = indices[j * 3 + 2];
            D_800A67AC_A73AC[i][j].uv2.u = 0;
            D_800A67AC_A73AC[i][j].uv2.v = 0;
        }
    }
    D_800A6790_A7390 = 1;
    D_80102DBC_B1DAC = numVertices;
}

void fxUpdateScreenWipe(s32 updateRate) {
    s32 i;
    f32 rate;

    rate = updateRate;
    if (D_800A6794_A7394 > 0) {
        if (updateRate < D_800A6794_A7394) {
            for (i = 0; i < D_80102DBC_B1DAC; i++) {
                D_80102DB0_B1DA0[i].x += rate * D_80102DB4_B1DA4[i].x;
                D_80102DB0_B1DA0[i].y += rate * D_80102DB4_B1DA4[i].y;
                D_80102DB0_B1DA0[i].z += rate * D_80102DB4_B1DA4[i].z;
            }
            D_800A6794_A7394 -= updateRate;
        } else {
            for (i = 0; i < D_80102DBC_B1DAC; i++) {
                D_80102DB0_B1DA0[i].x = D_80102DB8_B1DA8[i].x;
                D_80102DB0_B1DA0[i].y = D_80102DB8_B1DA8[i].y;
                D_80102DB0_B1DA0[i].z = D_80102DB8_B1DA8[i].z;
            }
            D_800A6794_A7394 = 0;
        }
        for (i = 0; i < D_80102DBC_B1DAC; i++) {
            D_800A67A4_A73A4[D_800A67B4_A73B4][i].x = D_80102DB0_B1DA0[i].x;
            D_800A67A4_A73A4[D_800A67B4_A73B4][i].y = D_80102DB0_B1DA0[i].y;
            D_800A67A4_A73A4[D_800A67B4_A73B4][i].a = (s32) D_80102DB0_B1DA0[i].z;
        }
    } else if (D_800A6798_A7398 != 0xFFFF) {
        if (updateRate < D_800A6798_A7398) {
            D_800A6798_A7398 -= updateRate;
        } else {
            D_800A6798_A7398 = 0;
        }
    }
}

void fxDrawLeftRightWipe(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    texDPInit(dList);
    gSPDisplayList((*dList)++, D_800A6928_A7528);
    gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(D_800A67A4_A73A4[D_800A67B4_A73B4]), 12, 0);
    gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(D_800A67AC_A73AC[D_800A67B4_A73B4]), 8, TRIN_DISABLE_TEXTURE);
    texDPInit(dList);
}

void fxDrawTopBottomWipe(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    texDPInit(dList);
    gSPDisplayList((*dList)++, D_800A6928_A7528);
    gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(D_800A67A4_A73A4[D_800A67B4_A73B4]), 12, 0);
    gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(D_800A67AC_A73AC[D_800A67B4_A73B4]), 8, TRIN_DISABLE_TEXTURE);
    texDPInit(dList);
}

void fxDrawSlantedWipe(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    texDPInit(dList);
    gSPDisplayList((*dList)++, D_800A6928_A7528);
    gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(D_800A67A4_A73A4[D_800A67B4_A73B4]), 10, 0);
    gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(D_800A67AC_A73AC[D_800A67B4_A73B4]), 6, TRIN_DISABLE_TEXTURE);
    texDPInit(dList);
}

void fxSetupColourTransition(UnkScreenStruct *screen) {
    D_80102D8C_B1D7C <<= 16;
    D_80102D90_B1D80 <<= 16;
    D_80102D94_B1D84 <<= 16;
    D_80102D88_B1D78 = 255;
    D_80102DA8_B1D98 = 255.0f;
    D_80102DAC_B1D9C = 0.0f;
    D_80102D98_B1D88 = ((D_80102D50_B1D40 << 16) - D_80102D8C_B1D7C) / D_800A6794_A7394;
    D_80102DA0_B1D90 = ((D_80102D58_B1D48 << 16) - D_80102D90_B1D80) / D_800A6794_A7394;
    D_80102DA4_B1D94 = ((D_80102D70_B1D60 << 16) - D_80102D94_B1D84) / D_800A6794_A7394;
    D_800A6790_A7390 = 1;
}

void fxUpdateColourTransition(s32 updateRate) {
    s32 done;

    do {
        done = TRUE;
        if (D_800A6794_A7394 > 0) {
            D_80102D8C_B1D7C += D_80102D98_B1D88 * updateRate;
            D_80102D90_B1D80 += D_80102DA0_B1D90 * updateRate;
            D_80102D94_B1D84 += D_80102DA4_B1D94 * updateRate;
            if (updateRate >= D_800A6794_A7394) {
                D_80102D8C_B1D7C = D_80102D50_B1D40 << 16;
                D_80102D90_B1D80 = D_80102D58_B1D48 << 16;
                D_80102D94_B1D84 = D_80102D70_B1D60 << 16;
                updateRate -= D_800A6794_A7394;
                D_800A6794_A7394 = 0;
            } else {
                D_800A6794_A7394 -= updateRate;
            }
        } else if (D_800A6798_A7398 != 0xFFFF) {
            D_800A6798_A7398 -= updateRate;
            if (D_800A6798_A7398 <= 0) {
                D_800A6798_A7398 = 0;
            }
        }
    } while (!done);
}

void fxDrawColourTransition(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    gSPDisplayList((*dList)++, D_800A67B8_A73B8);
    gDPSetPrimColor((*dList)++, 0, 0, D_80102D8C_B1D7C >> 16, D_80102D90_B1D80 >> 16, D_80102D94_B1D84 >> 16, 255);
    gDPSetCombineMode((*dList)++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPFillRectangle((*dList)++, 0, 0, width, height);
    texDPInit(dList);
}

#define MAX_LINES 148
#define MAX_TINY_STRINGS 16
#define TINY_STRING_LENGTH 32
#define MAX_SCREEN_EFFECTS 4
#define NUM_CPU_TEXTURES 4

#define LINE_TYPE_MASK 0xF
#define LINE_FLAG_RED 0x10
#define LINE_FLAG_BRIGHT 0x20
#define LINE_FLAG_MIRROR 0x40
#define LINE_FLAG_DIM 0x80

/* The low four bits of a line's type. Zero is a plain horizontal or vertical line. */
enum LineTypes {
    LINE_STRAIGHT,
    LINE_THICK,
    LINE_DIAGONAL,
    LINE_GLOW,
    LINE_CORNER_1,
    LINE_CORNER_2,
    LINE_CORNER_3,
    LINE_CORNER_4,
    LINE_GREEN_LIT,
    LINE_GREEN_SHADED,
    LINE_RED_LIT,
    LINE_RED_SHADED,
    LINE_BAND_HORIZONTAL,
    LINE_BAND_VERTICAL,
    LINE_NUMBER,
    LINE_BLUE
};

/* Size: 8 bytes. A queued line. Numbers keep their value in x2 and the number of digits in y2. */
typedef struct FxLine {
    /* 0x00 */ s16 x1;
    /* 0x02 */ s16 x2;
    /* 0x04 */ s32 y1 : 12;
    /* 0x05 */ s32 y2 : 12;
    /* 0x07 */ s32 type : 8;
} FxLine;

/* Size: 0x24 */
typedef struct TinyString {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ u8 text[TINY_STRING_LENGTH];
} TinyString;

/* Size: 0x14 */
typedef struct ScreenEffect {
    /* 0x00 */ s32 *screen;
    /* 0x04 */ s16 width;
    /* 0x06 */ s16 height;
    /* 0x08 */ s16 x1;
    /* 0x0A */ s16 y1;
    /* 0x0C */ s16 x2;
    /* 0x0E */ s16 y2;
    /* 0x10 */ s32 colour;
} ScreenEffect;

typedef void (*CpuTextureFunc)(s32 index, TextureHeader *texture, s32 init);

// RunLink stores the trap address in each unloaded slot and resolves it before dispatch.
typedef union CpuTextureSlot {
    CpuTextureFunc generate;
    void *address;
} CpuTextureSlot;


extern u8 D_80102CE0_B1CD0; // Night vision primitive colour
extern u8 D_80102CE1_B1CD1;
extern u8 D_80102CE2_B1CD2;
extern u8 D_80102CE3_B1CD3; // Night vision environment colour
extern u8 D_80102CE4_B1CD4;
extern u8 D_80102CE5_B1CD5;
extern ScreenEffect D_80102CE8_B1CD8[MAX_SCREEN_EFFECTS];
extern TextureHeader *D_80102D40_B1D30[NUM_CPU_TEXTURES];
extern s32 D_80102D54_B1D44; // One bit for each CPU texture used in this frame
extern u8 *CpuTexSpaceA[NUM_CPU_TEXTURES];
extern u8 *CpuTexSpaceB[NUM_CPU_TEXTURES];
extern u8 D_80102D9C_B1D8C[NUM_CPU_TEXTURES]; // The function is in an overlay
extern FxLine D_80102DC0_B1DB0[2][MAX_LINES];
extern TinyString sniperStructs[2][MAX_TINY_STRINGS];
extern s32 D_80103B80_B2B70[2]; // Number of queued lines
extern s32 D_80103B88_B2B78[2]; // Number of queued strings
extern s32 D_80103B90_B2B80;    // Queue being filled
extern s32 D_80103B94_B2B84;    // Player whose window clips the lines, or -1

extern s32 *currentScreen;
extern s32 *otherScreen;

void frontPlayerScreenLimits(s32 player, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
s32 mathSin(s16 angle);

s32 fxClipLineToWindow(s16 *x1, s16 *y1, s16 *x2, s16 *y2, s32 left, s32 top, s32 right, s32 bottom);
void fxDrawLine(s16 x1, s16 y1, s16 x2, s16 y2, u8 type);
void PlotAddRGB(u16 *pixel, s8 red, s8 green, s8 blue);
void PlotAddRG(u16 *pixel, u8 red, u8 green);
void fxDrawGreenBand(u16 *screen, s32 x1, s32 y1, s32 x2, s32 y2, s32 vertical);
void fxDrawSevenSegmentDigit(u16 *screen, u8 segments, s32 x, s32 y, s32 red);
void fxDrawSevenSegmentNumber(s32 x, s32 y, s32 value, s32 numDigits, s32 red);
void fxTinyPrint(s16 x, s16 y, u8 *text);
void fxScreenEffect(Gfx **dList, s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 colour);

// Corner shapes as pairs of offsets
s8 D_800A6968_A7568[] = {
    1, 3,  0, 2,  1, 2,  2, 2,  -1, 1,  0, 1,  1, 1,  2, 1,  3, 1,
    -2, 0,  -1, 0,  0, 0,  1, 0,  2, 0,  -1, -1,  0, -1,  1, -1,  0, -2,
};
s8 D_800A698C_A758C[] = {
    -1, 3,  -1, 2,  0, 2,  -1, 1,  0, 1,  1, 1,  -1, 0,  0, 0,  1, 0,
    2, 0,  -1, -1,  0, -1,  1, -1,  -1, -2,  0, -2,  -1, -3,
};
s8 D_800A69AC_A75AC[] = {
    1, 3,  0, 2,  1, 2,  -1, 1,  0, 1,  1, 1,  -2, 0,  -1, 0,  0, 0,
    1, 0,  -3, -1,  -2, -1,  -1, -1,  0, -1,  1, -1,
};
s8 D_800A69CC_A75CC[] = {
    -3, 1,  -2, 1,  -1, 1,  0, 1,  1, 1,  -2, 0,  -1, 0,  0, 0,  1, 0,
    -1, -1,  0, -1,  1, -1,  0, -2,  1, -2,  1, -3,
};
// Tiny font shades, six rows for each glyph
u8 D_800A69EC_A75EC[318] = {
#include "jfg_pixels/font.h"
};
// Tiny font glyph widths
u8 D_800A6B2C_A772C[] = { 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 4, 4, 4, 4, 3, 5 };
// Tiny font glyph offsets
u16 D_800A6B40_A7740[] = {
    0, 18, 24, 42, 60, 78, 96, 114, 132,
    150, 168, 174, 198, 222, 246, 270, 288,
};
// Rows of a digit, three bits for the segment of each pixel
s32 D_800A6B64_A7764[17] = {
#include "jfg_pixels/digits.h"
};
// Lit segments of 0-9, minus and blank
u8 D_800A6BA8_A77A8[] = {
    0xEE, 0x48, 0xBA, 0xDA, 0x5C, 0xD6, 0xF6, 0x4E, 0xFE, 0xDE, 0x10, 0x00,
};

void fxInitLines(void) {
    D_80103B80_B2B70[0] = 0;
    D_80103B80_B2B70[1] = 0;
    D_80103B88_B2B78[0] = 0;
    D_80103B88_B2B78[1] = 0;
    D_80103B90_B2B80 = 0;
    D_80103B94_B2B84 = -1;
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
// Clips a line to a window. Returns FALSE if none of it is visible.
s32 fxClipLineToWindow(s16 *x1, s16 *y1, s16 *x2, s16 *y2, s32 left, s32 top, s32 right, s32 bottom) {
    s32 minX;
    s32 minY;
    s32 maxX;
    s32 maxY;
    s32 swapped;
    s32 dx;
    s32 dy;
    s32 tempX;
    s32 tempY;

    if (*x1 <= *x2) {
        minX = *x1;
        minY = *y1;
        maxX = *x2;
        maxY = *y2;
        swapped = FALSE;
    } else {
        minX = *x2;
        minY = *y2;
        maxX = *x1;
        maxY = *y1;
        swapped = TRUE;
    }
    if (maxX < left || minX > right) {
        return FALSE;
    }
    if (minX != maxX) {
        dx = maxX - minX;
        dy = maxY - minY;
        if (maxX > right) {
            maxY = (((right - minX) * dy) / dx) + minY;
            maxX = right;
        }
        if (minX < left) {
            minY = (((left - minX) * dy) / dx) + minY;
            minX = left;
        }
    }
    if (maxY < minY) {
        tempX = minX;
        tempY = minY;
        minX = maxX;
        minY = maxY;
        maxX = tempX;
        maxY = tempY;
        swapped ^= 1;
    }
    if (maxY < top || minY > bottom) {
        return FALSE;
    }
    if (minY != maxY) {
        dx = maxX - minX;
        dy = maxY - minY;
        if (maxY > bottom) {
            maxX = (((bottom - minY) * dx) / dy) + minX;
            maxY = bottom;
        }
        if (minY < top) {
            minX = (((top - minY) * dx) / dy) + minX;
            minY = top;
        }
    }
    if (swapped) {
        *x1 = maxX;
        *y1 = maxY;
        *x2 = minX;
        *y2 = minY;
    } else {
        *x1 = minX;
        *y1 = minY;
        *x2 = maxX;
        *y2 = maxY;
    }
    return TRUE;
}
#endif

void fxDrawLine(s16 x1, s16 y1, s16 x2, s16 y2, u8 type) {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    FxLine *line;
    s32 width;
    s32 height;
    s32 temp;

    if (D_80103B80_B2B70[D_80103B90_B2B80] < MAX_LINES) {
        if (D_80103B94_B2B84 != -1) {
            frontPlayerScreenLimits(D_80103B94_B2B84, &left, &top, &right, &bottom);
            left++;
            top++;
            right -= 2;
            bottom -= 2;
        } else {
            viGetCurrentSize(&width, &height);
            left = 1;
            top = 1;
            right = width - 2;
            bottom = height - 2;
        }
        if (fxClipLineToWindow(&x1, &y1, &x2, &y2, left, top, right, bottom)) {
            if (x1 != x2 || y1 != y2) {
                temp = type & LINE_TYPE_MASK;
                if (temp != LINE_BAND_HORIZONTAL && temp != LINE_BAND_VERTICAL && temp != LINE_DIAGONAL) {
                    if (x2 < x1) {
                        temp = x1;
                        x1 = x2;
                        x2 = temp;
                    }
                    if (y2 < y1) {
                        temp = y1;
                        y1 = y2;
                        y2 = temp;
                    }
                }
                line = &D_80102DC0_B1DB0[D_80103B90_B2B80][D_80103B80_B2B70[D_80103B90_B2B80]++];
                line->x1 = x1;
                line->y1 = y1;
                line->x2 = x2;
                line->y2 = y2;
                line->type = type;
            }
        }
    }
}

void fxDrawLineInWindow(s16 x1, s16 y1, s16 x2, s16 y2, u8 type, s32 window) {
    s32 oldWindow;

    oldWindow = D_80103B94_B2B84;
    D_80103B94_B2B84 = window;
    fxDrawLine(x1, y1, x2, y2, type);
    D_80103B94_B2B84 = oldWindow;
}

void fxSetClipWindow(s32 window) {
    D_80103B94_B2B84 = window;
}

void fxTinyPrint(s16 x, s16 y, u8 *text) {
    TinyString *string;
    u8 *dest;
    s32 i;
    s32 width;
    s32 height;

    if (!multiPlayerGame) {
        viGetCurrentSize(&width, &height);
        if (x > 0 && x <= width - 6 && y > 0 && y <= height - 6) {
            if (D_80103B88_B2B78[D_80103B90_B2B80] < MAX_TINY_STRINGS) {
                string = &sniperStructs[D_80103B90_B2B80][D_80103B88_B2B78[D_80103B90_B2B80]++];
                string->x = x;
                string->y = y;
                dest = string->text;
                i = TINY_STRING_LENGTH;
                while (i--) {
                    *dest++ = *text++;
                }
            }
        }
    }
}

void fxInttostr(u8 *text, s32 value, s32 decimals) {
    s32 divisor;
    s32 digit;
    s32 started;

    divisor = 1000000;
    started = FALSE;
    if (value < 0) {
        value = -value;
        *text++ = '-';
    }
    do {
        digit = value / divisor;
        value %= divisor;
        if (digit != 0 || started || divisor == 100) {
            *text++ = digit + '0';
            started = TRUE;
        }
        divisor /= 10;
        if (divisor == 10) {
            if (decimals) {
                *text++ = '.';
            } else {
                divisor = 0;
            }
        }
    } while (divisor != 0);
    *text = '\0';
}

#ifdef VERSION_kiosk
#pragma GLOBAL_ASM("asm/nonmatchings/fx/ClipPoint.s")
#endif

void fxDrawLine3D(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2, u8 type) {
    FxLine *line;
    f32 screenX;
    f32 screenY;
    s16 startX;
    s16 startY;
    s16 endX;
    s16 endY;
    s32 width;
    s32 height;

    if (D_80103B80_B2B70[D_80103B90_B2B80] < MAX_LINES) {
        if (camProjectPoint(x1, y1, z1, &screenX, &screenY, TRUE)) {
            startX = screenX;
            startY = screenY;
            if (camProjectPoint(x2, y2, z2, &screenX, &screenY, TRUE)) {
                endX = screenX;
                endY = screenY;
                viGetCurrentSize(&width, &height);
                if (fxClipLineToWindow(&startX, &startY, &endX, &endY, 1, 1, width - 2, height - 2)) {
                    if (startX != endX || startY != endY) {
                        line = &D_80102DC0_B1DB0[D_80103B90_B2B80][D_80103B80_B2B70[D_80103B90_B2B80]++];
                        line->x1 = startX;
                        line->y1 = startY;
                        line->x2 = endX;
                        line->y2 = endY;
                        line->type = type;
                    }
                }
            }
        }
    }
}

void PlotAddRGB(u16 *pixel, s8 red, s8 green, s8 blue) {
    s16 r;
    s16 g;
    s16 b;

    r = ((*pixel >> 11) & 0x1F) + red;
    g = ((*pixel >> 6) & 0x1F) + green;
    b = ((*pixel >> 1) & 0x1F) + blue;
    if (r > 31) {
        r = 31;
    }
    if (g > 31) {
        g = 31;
    }
    if (b > 31) {
        b = 31;
    }
    if (r < 0) {
        r = 0;
    }
    if (g < 0) {
        g = 0;
    }
    if (b < 0) {
        b = 0;
    }
    *pixel = (r << 11) | (g << 6) | (b << 1) | 1;
}

void PlotAddRG(u16 *pixel, u8 red, u8 green) {
    s16 r;
    s16 g;
    s16 b;

    r = ((*pixel >> 11) & 0x1F) + red;
    g = ((*pixel >> 6) & 0x1F) + green;
    b = (*pixel >> 1) & 0x1F;
    if (r > 31) {
        r = 31;
    }
    if (g > 31) {
        g = 31;
    }
    *pixel = (r << 11) | (g << 6) | (b << 1) | 1;
}

// Draws a green band two pixels wide.
void fxDrawGreenBand(u16 *screen, s32 x1, s32 y1, s32 x2, s32 y2, s32 vertical) {
    u16 *pixel;
    u16 *before;
    u16 *next;
    u16 *after;
    s32 width;
    s32 height;
    s32 count;
    s32 step;
    s32 colour;
    s32 green;

    viGetCurrentSize(&width, &height);
    if ((!vertical && x2 < x1) || (vertical && y2 < y1)) {
        count = x1;
        x1 = x2;
        x2 = count;
        count = y1;
        y1 = y2;
        y2 = count;
    }
    pixel = &screen[(y1 * width) + x1];
    if (!vertical) {
        next = pixel + width;
        before = &pixel[-width];
        after = next + width;
        count = x2 - x1 + 1;
        step = 1;
        if (y1 < y2) {
            step = width + 1;
        }
        if (y2 < y1) {
            step -= width;
        }
    } else {
        next = pixel + 1;
        before = pixel - 1;
        after = pixel + 2;
        count = y2 - y1 + 1;
        step = width;
        if (x1 < x2) {
            step = width + 1;
        }
        if (x2 < x1) {
            step--;
        }
    }
    while (count--) {
        *before = *before;
        before += step;
        *after = *after;
        after += step;
        colour = *pixel;
        green = colour & 0x7C0;
        colour ^= green;
        green += 0x200;
        if (green & 0xF800) {
            green = 0x7C0;
        }
        *pixel = colour | green;
        pixel += step;
        colour = *next;
        green = colour & 0x7C0;
        colour ^= green;
        green += 0x200;
        if (green & 0xF800) {
            green = 0x7C0;
        }
        *next = colour | green;
        next += step;
    }
}

// Draws one digit of a seven-segment display.
void fxDrawSevenSegmentDigit(u16 *screen, u8 segments, s32 x, s32 y, s32 red) {
    s32 row;
    s32 col;
    s32 bits;
    s32 mask;
    s32 shift;
    s32 segment;
    s32 amount;
    s32 colour;
    s32 channel;
    u16 *pixel;
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    pixel = &screen[(y * width) + x];
    if (red) {
        mask = 0xF800;
        shift = 11;
    } else {
        mask = 0x7C0;
        shift = 6;
    }
    for (row = 0; row < 17; row++) {
        bits = D_800A6B64_A7764[row];
        for (col = 0; col < 9; col++) {
            segment = bits & 7;
            bits >>= 3;
            if (segment != 0) {
                amount = 4;
                if (segments & (1 << segment)) {
                    amount = 16;
                }
                colour = *pixel;
                channel = colour & mask;
                colour ^= channel;
                channel += amount << shift;
                if (channel & ~mask) {
                    channel = mask;
                }
                *pixel = colour | channel;
            }
            pixel++;
        }
        pixel += width - 9;
    }
}

// Draws a number in seven-segment digits, padded with blank digits on the left.
void fxDrawSevenSegmentNumber(s32 x, s32 y, s32 value, s32 numDigits, s32 red) {
    s32 i;
    s32 length;
    u8 segments;
    u8 character;
    u8 text[32];

    length = 0;
    i = 0;
    sprintf((char *) text, "%d", value);
    while (text[length] != '\0') {
        length++;
    }
    if (length <= numDigits) {
        do {
            segments = D_800A6BA8_A77A8[11];
            if (length < numDigits) {
                length++;
            } else {
                character = text[i];
                if (character == '-') {
                    segments = D_800A6BA8_A77A8[10];
                } else if (character >= '0' && character <= '9') {
                    segments = D_800A6BA8_A77A8[character - '0'];
                }
                i++;
            }
            fxDrawSevenSegmentDigit((u16 *) currentScreen, segments, x, y, red);
            x += 10;
        } while (text[i] != '\0');
    }
}

void fxDrawDigitalNumber(s32 x, s32 y, s32 value, s32 numDigits, s32 red) {
    FxLine *line;

    if (D_80103B80_B2B70[D_80103B90_B2B80] < MAX_LINES) {
        line = &D_80102DC0_B1DB0[D_80103B90_B2B80][D_80103B80_B2B70[D_80103B90_B2B80]++];
        line->x1 = x;
        line->y1 = y;
        line->x2 = value;
        line->y2 = numDigits;
        line->type = LINE_NUMBER;
        if (red) {
            line->type |= LINE_FLAG_RED;
        }
    }
}

void fxOutputLines(void) {
    u16 *pixel;
    s32 accumulator;
    s32 previous;
    s32 slope;
    s32 count;
    s32 step;
    s32 minorStep;
    s32 stride;
    s32 width;
    s32 height;
    s32 numItems;
    s32 type;
    s32 dx;
    s32 dy;
    s32 absX;
    FxLine *line;
    TinyString *string;
    u8 *glyph;
    s8 *points;
    u8 *text;
    u8 character;
    u8 glyphWidth;
    s8 red;
    s8 green;
    s32 absY;
    s32 row;
    s32 col;
    u8 shade;
    u16 *start;
    s32 temp;

    viGetCurrentSize(&width, &height);
    stride = width;
    D_80103B90_B2B80 ^= 1;
    line = D_80102DC0_B1DB0[D_80103B90_B2B80];
    numItems = D_80103B80_B2B70[D_80103B90_B2B80];
    red = 0;
    green = 8;
    while (numItems != 0) {
        type = line->type & LINE_TYPE_MASK;
        if (type == LINE_NUMBER) {
            dx = line->x1;
            fxDrawSevenSegmentNumber(dx, line->y1, line->x2, line->y2, line->type & LINE_FLAG_RED);
        } else if ((temp = type == LINE_BAND_VERTICAL) || type == LINE_BAND_HORIZONTAL) {
            fxDrawGreenBand((u16 *) currentScreen, line->x1, line->y1, line->x2, line->y2, temp);
        } else {
            pixel = (line->y1 * stride) + (u16 *) currentScreen + line->x1;
            points = NULL;
            if (line->type & LINE_FLAG_RED) {
                red = 24;
                green = 0;
            } else {
                red = 0;
                green = 8;
            }
            if (line->type & LINE_FLAG_BRIGHT) {
                green <<= 1;
            } else if (line->type & LINE_FLAG_DIM) {
                green = 6;
            }
            switch (type) {
                case LINE_GLOW:
                case LINE_GREEN_LIT:
                case LINE_GREEN_SHADED:
                case LINE_RED_LIT:
                case LINE_RED_SHADED:
                case LINE_BLUE:
                    dx = line->x1 - line->x2;
                    dy = line->y1 - line->y2;
                    previous = -1;
                    if (dx < 0) {
                        absX = -dx;
                    } else {
                        absX = dx;
                    }
                    if (dy < 0) {
                        absY = -dy;
                    } else {
                        absY = dy;
                    }
                    if (absX > absY) {
                        count = absX;
                        accumulator = line->y1 << 16;
                        slope = (dy << 16) / absX;
                        if (dx < 0) {
                            step = 1;
                        } else {
                            step = -1;
                        }
                        if (dy < 0) {
                            minorStep = stride;
                        } else {
                            minorStep = -stride;
                        }
                    } else {
                        count = absY;
                        accumulator = line->x1 << 16;
                        slope = (dx << 16) / absY;
                        if (dy < 0) {
                            step = stride;
                        } else {
                            step = -stride;
                        }
                        if (dx < 0) {
                            minorStep = 1;
                        } else {
                            minorStep = -1;
                        }
                    }
                    while (count--) {
                        switch (line->type & LINE_TYPE_MASK) {
                            case LINE_GLOW:
                                PlotAddRG(pixel - stride - 1, red, green);
                                PlotAddRG(pixel - stride, red << 1, green << 1);
                                PlotAddRG(pixel - stride + 1, red, green);
                                PlotAddRG(pixel - 1, red << 1, green << 1);
                                PlotAddRG(pixel, red << 2, green << 2);
                                PlotAddRG(pixel + 1, red << 1, green << 1);
                                PlotAddRG(pixel + stride - 1, red, green);
                                PlotAddRG(pixel + stride, red << 1, green << 1);
                                PlotAddRG(pixel + stride + 1, red, green);
                                break;
                            case LINE_GREEN_LIT:
                                PlotAddRG(pixel - stride, 0, 16);
                                PlotAddRG(pixel - 1, 0, 16);
                                PlotAddRG(pixel, 0, 16);
                                PlotAddRG(pixel + 1, 0, 16);
                                PlotAddRGB(pixel + stride, 16, 16, 16);
                                break;
                            case LINE_GREEN_SHADED:
                                PlotAddRG(pixel - stride, 0, 16);
                                PlotAddRG(pixel - 1, 0, 16);
                                PlotAddRG(pixel, 0, 16);
                                PlotAddRG(pixel + 1, 0, 16);
                                PlotAddRGB(pixel + stride, -16, -16, -16);
                                break;
                            case LINE_RED_LIT:
                                PlotAddRG(pixel - stride, 16, 0);
                                PlotAddRG(pixel - 1, 16, 0);
                                PlotAddRG(pixel, 16, 0);
                                PlotAddRG(pixel + 1, 16, 0);
                                PlotAddRGB(pixel + stride, 16, 16, 16);
                                break;
                            case LINE_RED_SHADED:
                                PlotAddRG(pixel - stride, 16, 0);
                                PlotAddRG(pixel - 1, 16, 0);
                                PlotAddRG(pixel, 16, 0);
                                PlotAddRG(pixel + 1, 16, 0);
                                PlotAddRGB(pixel + stride, -16, -16, -16);
                                break;
                            case LINE_BLUE:
                                PlotAddRGB(pixel - stride, 0, 0, 16);
                                PlotAddRGB(pixel - 1, 0, 0, 16);
                                PlotAddRGB(pixel, 0, 0, 16);
                                PlotAddRGB(pixel + 1, 0, 0, 16);
                                PlotAddRGB(pixel + stride, 16, 16, 16);
                                break;
                        }
                        pixel += step;
                        accumulator += slope;
                        if (previous != accumulator >> 16) {
                            pixel += minorStep;
                            previous = accumulator >> 16;
                        }
                    }
                    break;
                case LINE_DIAGONAL:
                    if (line->x1 < line->x2) {
                        count = line->x2 - line->x1;
                        step = 1;
                    } else {
                        count = line->x1 - line->x2;
                        step = -1;
                    }
                    step += (line->y1 < line->y2) ? stride : -stride;
                    while (count--) {
                        if (pixel < (u16 *) currentScreen) {
                            break;
                        }
                        PlotAddRG(pixel, red, green);
                        pixel += step;
                    }
                    break;
                case LINE_THICK:
                    count = line->x2 - line->x1 + 1;
                    while (count--) {
                        PlotAddRG(pixel - stride, red, green);
                        PlotAddRG(pixel, red, green);
                        PlotAddRG(pixel + stride, red, green);
                        pixel++;
                    }
                    break;
                case LINE_CORNER_1:
                    count = 18;
                    points = D_800A6968_A7568;
                    break;
                case LINE_CORNER_2:
                    count = 16;
                    points = D_800A698C_A758C;
                    break;
                case LINE_CORNER_3:
                    count = 15;
                    points = D_800A69AC_A75AC;
                    break;
                case LINE_CORNER_4:
                    count = 15;
                    points = D_800A69CC_A75CC;
                    break;
                case LINE_STRAIGHT:
                    if (line->y1 == line->y2) {
                        count = line->x2 - line->x1 + 1;
                        while (count--) {
                            PlotAddRG(pixel++, red, green);
                        }
                    } else if (line->x1 == line->x2) {
                        count = line->y2 - line->y1 + 1;
                        while (count--) {
                            PlotAddRG(pixel, red, green);
                            pixel += stride;
                        }
                    }
                    break;
            }
            if (points != NULL) {
                while (count--) {
                    absX = *points++;
                    absY = *points++;
                    if (line->type & LINE_FLAG_MIRROR) {
                        absX = -absX;
                    }
                    PlotAddRG(pixel + (absY * stride) + absX, red, green);
                }
            }
        }
        line++;
        numItems--;
    }
    D_80103B80_B2B70[D_80103B90_B2B80] = 0;

    red <<= 1;
    green <<= 1;
    string = sniperStructs[D_80103B90_B2B80];
    numItems = D_80103B88_B2B78[D_80103B90_B2B80];
    while (numItems != 0) {
        pixel = string->x + (u16 *) currentScreen + (string->y * stride);
        text = string->text;
        count = TINY_STRING_LENGTH;
        while (count-- && (character = *text++)) {
            start = pixel;
            switch (character) {
                case '.':
                    character = 10;
                    break;
                case 'L':
                    character = 11;
                    break;
                case 'O':
                    character = 12;
                    break;
                case 'C':
                    character = 13;
                    break;
                case 'K':
                    character = 14;
                    break;
                case '-':
                    character = 15;
                    break;
                case '#':
                    character = 16;
                    break;
                default:
                    character -= '0';
                    break;
            }
            glyph = &D_800A69EC_A75EC[D_800A6B40_A7740[character]];
            glyphWidth = D_800A6B2C_A772C[character];
            row = 6;
            while (row--) {
                col = glyphWidth;
                while (col--) {
                    if ((shade = *glyph++)) {
                        temp = shade;
                        PlotAddRG(pixel, red >> temp, green >> temp);
                    }
                    pixel++;
                }
                pixel += stride - glyphWidth;
            }
            pixel = start + glyphWidth + 1;
            if (character == 16) {
                pixel--;
            }
        }
        string++;
        numItems--;
    }
    D_80103B88_B2B78[D_80103B90_B2B80] = 0;
}

Gfx D_800A6BB8_A77B8[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_PERSP | G_CYC_1CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_XLU_SURF | G_RM_XLU_SURF2),
    gsDPFillRectangle(31, 96, 32, 117),
    gsDPFillRectangle(32, 96, 46, 97),
    gsDPFillRectangle(32, 116, 54, 117),
    gsDPFillRectangle(31, 124, 32, 165),
    gsDPFillRectangle(32, 124, 54, 125),
    gsDPFillRectangle(32, 144, 42, 145),
    gsDPFillRectangle(32, 164, 47, 165),
    gsDPFillRectangle(24, 192, 25, 225),
    gsDPFillRectangle(25, 224, 54, 225),
    gsDPFillRectangle(80, 224, 241, 225),
    gsDPFillRectangle(80, 206, 81, 224),
    gsDPFillRectangle(92, 210, 93, 224),
    gsDPFillRectangle(126, 214, 127, 224),
    gsDPFillRectangle(160, 196, 161, 224),
    gsDPFillRectangle(194, 214, 195, 224),
    gsDPFillRectangle(228, 210, 229, 224),
    gsDPFillRectangle(240, 206, 241, 224),
    gsDPFillRectangle(104, 15, 217, 16),
    gsDPFillRectangle(104, 16, 105, 34),
    gsDPFillRectangle(112, 16, 113, 30),
    gsDPFillRectangle(128, 16, 129, 26),
    gsDPFillRectangle(160, 16, 161, 44),
    gsDPFillRectangle(192, 16, 193, 26),
    gsDPFillRectangle(208, 16, 209, 30),
    gsDPFillRectangle(216, 16, 217, 34),
    gsDPFillRectangle(295, 15, 296, 50),
    gsDPFillRectangle(266, 15, 295, 16),
    gsDPFillRectangle(288, 96, 289, 117),
    gsDPFillRectangle(274, 96, 288, 97),
    gsDPFillRectangle(266, 116, 288, 117),
    gsDPFillRectangle(288, 124, 289, 165),
    gsDPFillRectangle(266, 124, 288, 125),
    gsDPFillRectangle(278, 144, 288, 145),
    gsDPFillRectangle(272, 164, 288, 165),
    gsDPFillRectangle(295, 192, 296, 225),
    gsDPFillRectangle(266, 224, 295, 225),
    gsSPEndDisplayList(),
};
s32 D_800A6D00_A7900 = 0;   // Night vision fade, 0 = off
s32 D_800A6D04_A7904 = FALSE; // The next screen effect uses the night vision colours
u8 D_800A6D08_A7908 = FALSE;  // Night vision is fading in
u8 D_800A6D0C_A790C = TRUE;   // Cleared to skip the screen effect for one frame

void fxInitNightVision(s32 active) {
    if (active) {
        D_800A6D00_A7900 = 32;
    } else {
        D_800A6D00_A7900 = 1;
    }
    D_800A6D08_A7908 = TRUE;
    D_800A6D0C_A790C = TRUE;
}

void fxFreeNightVision(s32 immediate) {
    if (immediate) {
        D_800A6D00_A7900 = 0;
    } else {
        D_800A6D00_A7900 = 32;
    }
    D_800A6D08_A7908 = FALSE;
}

s32 fxNightVision(void) {
    return D_800A6D00_A7900;
}

void fxDrawNightVision(Gfx **dList) {
    s32 i;
    s32 j;
    s32 y;
    s32 random;
    s32 width;
    s32 height;
    u8 *digit;
    u8 text[16];

    if (D_800A6D00_A7900 != 0) {
        viGetCurrentSize(&width, &height);
        if (D_800A6D00_A7900 <= 32) {
            D_80102CE0_B1CD0 = (((0 - 255) * D_800A6D00_A7900) >> 5) + 255;
            D_80102CE1_B1CD1 = (((239 - 255) * D_800A6D00_A7900) >> 5) + 255;
            D_80102CE2_B1CD2 = (((59 - 255) * D_800A6D00_A7900) >> 5) + 255;
            D_80102CE3_B1CD3 = 0;
            D_80102CE4_B1CD4 = (16 * D_800A6D00_A7900) >> 5;
            D_80102CE5_B1CD5 = (4 * D_800A6D00_A7900) >> 5;
            if (D_800A6D08_A7908) {
                D_800A6D00_A7900++;
            } else {
                D_800A6D00_A7900--;
            }
        }
        if (D_800A6D0C_A790C) {
            D_800A6D04_A7904 = TRUE;
            fxScreenEffect(dList, otherScreen, width, height, 0, 0, width, height, 0);
        }
        D_800A6D0C_A790C = TRUE;
        gDPSetPrimColor((*dList)++, 0, 0, 0, 255, 0, D_800A6D00_A7900 * 5);
        gSPDisplayList((*dList)++, D_800A6BB8_A77B8);
        texDPInit(dList);
        y = 200;
        i = 3;
        while (i--) {
            random = mathRnd(0, 255);
            digit = text;
            j = 8;
            while (j--) {
                *digit++ = (random & 1) + '0';
                random >>= 1;
            }
            *digit = '\0';
            fxTinyPrint(40, y, text);
            y += 6;
        }
    }
}

void fxNightVisionSkip(void) {
    D_800A6D0C_A790C = FALSE;
}

void fxSPDPRipple(Gfx **dList, s32 x1, s32 y1, s32 x2, s32 y2, s32 updateRate) {
    static s16 phase1 = 0;
    static s16 phase2 = 0x5555;
    static s16 phase3 = 0xAAAA;
    LevelHeader *level;
    s32 y;
    s32 unused1;
    s32 angle1;
    s32 angle2;
    s32 angle3;
    s32 lightAlpha;
    s32 midAlpha;
    s32 darkAlpha;
    s32 height;
    s32 red;
    s32 green;
    s32 blue;
    s32 alpha;
    s32 unused2;
    s32 unused3;

    level = levelGetLevel();
    if (level != NULL && level->padF6 != 0) {
        texDPTextureX(dList, NULL, 4, 0);
        gDPSetCombineMode((*dList)++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
        phase1 += (updateRate * 0x2000) >> 4;
        phase2 += (updateRate * -0x3C00) >> 4;
        phase3 += (updateRate * 0x1800) >> 4;
        angle1 = phase1 + (y1 * 0x400);
        angle2 = phase2 + (y1 * 0xBA2);
        angle3 = phase3 + (y1 * 0x28F);
        lightAlpha = (level->padF6 * 88) >> 7;
        midAlpha = (level->padF6 * 80) >> 7;
        darkAlpha = (level->padF6 * 72) >> 7;
        for (y = y1; y < y2; y++) {
            height = ((mathSin(angle1) * 192) + (mathSin(angle2) * 96) + (mathSin(angle3) * 64)) >> 8;
            if (height < 0) {
                height = -height;
                red = 8;
                green = 32;
                blue = 160;
                alpha = darkAlpha;
            } else {
                red = 128;
                green = 192;
                blue = 255;
                alpha = lightAlpha;
            }
            height = (height > 0x10000) ? 0x10000 : height;
            red = (((red - 32) * height) >> 16) + 32;
            green = (((green - 120) * height) >> 16) + 120;
            blue = (((blue - 255) * height) >> 16) + 255;
            alpha = (((alpha - midAlpha) * height) >> 16) + midAlpha;
            gDPSetPrimColor((*dList)++, 0, 0, red, green, blue, alpha);
            gDPFillRectangle((*dList)++, x1, y, x2, y + 1);
            gDPPipeSync((*dList)++);
            angle1 += 0x400;
            angle2 += 0xBA2;
            angle3 += 0x28F;
        }
        texDPInit(dList);
    }
}

Gfx D_800A6D20_A7920[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, 1, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, 1),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_OPA_SURF | G_RM_OPA_SURF2),
    gsSPEndDisplayList(),
};
Gfx D_800A6D48_A7948[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, 1, NOISE, 0, ENVIRONMENT, COMBINED, 0, 0, 0, 1),
    gsDPSetOtherMode(G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_NONE | G_CYC_2CYCLE | G_PM_NPRIMITIVE | 0x0000000F,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_NOOP | G_RM_OPA_SURF2),
    gsSPEndDisplayList(),
};
// Loads of four screen rows. The image of the first command is replaced.
Gfx D_800A6D70_A7970[] = {
    gsDPLoadTextureBlock(NULL, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, 4, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                         G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD),
};
Gfx D_800A6DA8_A79A8[] = {
    gsDPLoadTextureBlock(NULL, G_IM_FMT_RGBA, G_IM_SIZ_16b, 448, 4, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                         G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD),
    gsDPLoadTextureBlock(NULL, G_IM_FMT_RGBA, G_IM_SIZ_16b, 512, 4, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                         G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD),
};
s32 D_800A6E18_A7A18 = 0; // Number of queued screen effects
void GenerateSpitTexture(s32 index, TextureHeader *tex, s32 init);
void GenerateFireTexture(s32 index, TextureHeader *tex, s32 init);
void GenerateTorchFireTex(s32 index, TextureHeader *tex, s32 init);

/* RunLink registers these callbacks in the resident data section. */
CpuTextureSlot D_800A6E1C_A7A1C[NUM_CPU_TEXTURES] = {
    { GenerateSpitTexture },
    { GenerateFireTexture },
    { GenerateTorchFireTex },
    { NULL },
};

void fxQueueScreenEffect(s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 colour) {
    ScreenEffect *effect;

    if (D_800A6E18_A7A18 < MAX_SCREEN_EFFECTS) {
        effect = &D_80102CE8_B1CD8[D_800A6E18_A7A18++];
        effect->screen = screen;
        effect->width = width;
        effect->height = height;
        effect->x1 = x1;
        effect->y1 = y1;
        effect->x2 = x2;
        effect->y2 = y2;
        effect->colour = colour;
    }
}

void fxUnQueueScreenEffect(Gfx **dList) {
    s32 i;
    ScreenEffect *effect;

    for (i = 0, effect = D_80102CE8_B1CD8; i < D_800A6E18_A7A18; i++, effect++) {
        fxScreenEffect(dList, effect->screen, effect->width, effect->height, effect->x1, effect->y1, effect->x2,
                       effect->y2, effect->colour);
    }
    D_800A6E18_A7A18 = 0;
}

void fxScreenEffect(Gfx **dList, s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 colour) {
    Gfx *load;
    u16 *image;
    s32 y;
    s32 s;

    switch (viGetVideoMode()) {
        default:
            load = D_800A6D70_A7970;
            break;
        case VIDEO_MODE_HIGH_RES_WIDESCREEN:
            load = D_800A6DA8_A79A8;
            break;
        case VIDEO_MODE_MED_RES:
            load = D_800A6DA8_A79A8;
            break;
    }
    if (D_800A6D04_A7904) {
        D_800A6D04_A7904 = FALSE;
        gSPDisplayList((*dList)++, D_800A6D48_A7948);
        gDPSetPrimColor((*dList)++, 0, 0, D_80102CE0_B1CD0, D_80102CE1_B1CD1, D_80102CE2_B1CD2, 255);
        gDPSetEnvColor((*dList)++, D_80102CE3_B1CD3, D_80102CE4_B1CD4, D_80102CE5_B1CD5, 255);
    } else {
        gSPDisplayList((*dList)++, D_800A6D20_A7920);
        gDPSetPrimColorRGBA((*dList)++, colour);
    }
    image = (width * y1) + (u16 *) screen;
    s = x1 << 5;
    x1 <<= 2;
    y1 <<= 2;
    x2 <<= 2;
    y2 <<= 2;
    while (y1 < y2) {
        (*dList)->words.w0 = load->words.w0;
        (*dList)->words.w1 = (u32) image;
        (*dList)++;
        gDkrDmaDisplayList((*dList)++, OS_K0_TO_PHYSICAL(load + 1), 6);
        image += width * 4;
        y = y1;
        y1 += 16;
        if (y1 > y2) {
            y1 = y2;
        }
        gSPTextureRectangle((*dList)++, x1, y, x2, y1, G_TX_RENDERTILE, s, 0, 0x400, 0x400);
    }
    texDPInit(dList);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
}

void fxResetCpuTextures(void) {
    s32 i;

    D_80102D54_B1D44 = 0;
    i = NUM_CPU_TEXTURES;
    while (i--) {
        CpuTexSpaceA[i] = NULL;
        CpuTexSpaceB[i] = NULL;
        D_80102D9C_B1D8C[i] = D_800A6E1C_A7A1C[i].address == (void *) TrapDanglingJump;
    }
}

void fxGenerateTextures(void) {
    s32 i;

    i = NUM_CPU_TEXTURES;
    while (i--) {
        if (D_80102D54_B1D44 & (1 << i)) {
            runlinkEnsureJumpIsValid(&(D_800A6E1C_A7A1C + i)->address);
            if (D_800A6E1C_A7A1C[i].generate != NULL) {
                D_800A6E1C_A7A1C[i].generate(i, D_80102D40_B1D30[i], FALSE);
            }
        }
    }
    D_80102D54_B1D44 = 0;
}

void fxCpuTextureRequired(s32 id, TextureHeader *texture) {
    u8 *spaceA;
    u8 *spaceB;
    s32 size;

    id--;
    D_80102D54_B1D44 |= 1 << id;
    D_80102D40_B1D30[id] = texture;
    if (CpuTexSpaceA[id] == NULL) {
        CpuTexSpaceA[id] = spaceA = (u8 *) mmAlloc(texture->width * texture->height, COLOUR_TAG_BLUE);
        CpuTexSpaceB[id] = spaceB = (u8 *) mmAlloc(texture->width * texture->height, COLOUR_TAG_BLUE);
        if (CpuTexSpaceA[id] == NULL || CpuTexSpaceB[id] == NULL) {
            CpuTexSpaceA[id] = NULL;
            CpuTexSpaceB[id] = NULL;
        } else {
            size = texture->width * texture->height;
            while (size--) {
                *spaceA++ = 0;
                *spaceB++ = 0;
            }
            runlinkEnsureJumpIsValid(&(D_800A6E1C_A7A1C + id)->address);
            if (D_800A6E1C_A7A1C[id].generate != NULL) {
                D_800A6E1C_A7A1C[id].generate(id, D_80102D40_B1D30[id], TRUE);
            }
        }
    }
}

void fxCpuTextureFlush(void) {
    s32 i;

    i = NUM_CPU_TEXTURES;
    while (i--) {
        if (CpuTexSpaceA[i] != NULL) {
            mmFree(CpuTexSpaceA[i]);
            mmFree(CpuTexSpaceB[i]);
            CpuTexSpaceA[i] = NULL;
            CpuTexSpaceB[i] = NULL;
        }
        if (D_80102D9C_B1D8C[i]) {
            D_800A6E1C_A7A1C[i].address = (void *) TrapDanglingJump;
        }
    }
    D_80102D54_B1D44 = 0;
}
