// RunLink resolves these imports on load. Keep the original header prototypes.
#define multiPlayerGame rl_multiPlayerGame
#define mmAlloc rl_mmAlloc
#define texLoadTexture rl_texLoadTexture
#define mathOneFloatPY rl_mathOneFloatPY
#define mmFree rl_mmFree
#define texFreeTexture rl_texFreeTexture
#define camGetProjZ rl_camGetProjZ
#define objDrawTracer rl_objDrawTracer

#include "common.h"
#include "camera.h"
#include "memory.h"
#include "textures.h"
#include "math/math.h"
#include "overlays/spark.h"

#define SPARK_COUNT 80
#define SPARK_COUNT_MULTIPLAYER 40
#define SPARK_FADE_TIME 32
#define SPARK_DRAW_FLAGS 0x200

// Parameters read by sparkAdd.
typedef struct SparkParams {
    /* 0x00 */ Vec2s rotation;
    /* 0x04 */ f32 speed;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ f32 length;
    /* 0x18 */ s16 textureId;
    /* 0x1A */ u8 duration;
    /* 0x1B */ u8 opacity;
    /* 0x1C */ u32 startColour;
    /* 0x20 */ u32 endColour;
} SparkParams;

typedef union SparkColour {
    u32 rgba;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    };
} SparkColour;

/* Size: 0x58 bytes */
typedef struct Spark {
    /* 0x00 */ Triangle triangles[2];
    /* 0x20 */ TextureHeader *texture;
    /* 0x24 */ SparkColour startColour;
    /* 0x28 */ SparkColour endColour;
    /* 0x2C */ Vec3f position;
    /* 0x38 */ Vec3f lastPosition;
    /* 0x44 */ Vec3f velocity;
    /* 0x50 */ f32 length;
    /* 0x54 */ s16 timer;
    /* 0x56 */ s16 opacity;
} Spark;

extern u8 multiPlayerGame;

f32 camGetProjZ(f32 x, f32 y, f32 z);
void objDrawTracer(Gfx **dList, Vertex **vtx, TextureHeader *texture, Triangle *triangles, Vec3f *position,
                   Vec3f *lastPosition, f32 length, u32 startColour, u32 endColour, s32 flags);

s32 gSparkCount = 0;
f32 gSparkGravity = 0.15f;

Spark *gSparks[SPARK_COUNT];

// These exported functions are also called through the import table.
extern void rl_sparkFree(Spark *spark);

void sparkSetGravity(f32 gravity) {
    gSparkGravity = gravity;
}

Spark *sparkAdd(SparkParams *params) {
    s32 maxSparks;
    s32 u;
    s32 v;
    Spark *spark;
    Triangle *tri;

    spark = NULL;
    if (multiPlayerGame) {
        maxSparks = SPARK_COUNT_MULTIPLAYER;
    } else {
        maxSparks = SPARK_COUNT;
    }
    if (gSparkCount < maxSparks) {
        spark = (Spark *) mmAlloc(sizeof(Spark), COLOUR_TAG_ORANGE);
        if (spark != NULL) {
            spark->texture = texLoadTexture(params->textureId);
            if (spark->texture != NULL) {
                u = (spark->texture->width - 1) << 5;
                v = (spark->texture->height - 1) << 5;
                tri = spark->triangles;
                tri->flags = BACKFACE_DRAW;
                tri->vi0 = 0;
                tri->uv0.u = u;
                tri->uv0.v = 0;
                tri->vi1 = 1;
                tri->uv1.u = u;
                tri->uv1.v = v;
                tri->vi2 = 2;
                tri->uv2.u = 0;
                tri->uv2.v = 0;
                tri++;
                tri->flags = BACKFACE_DRAW;
                tri->vi0 = 1;
                tri->uv0.u = u;
                tri->uv0.v = v;
                tri->vi1 = 2;
                tri->uv1.u = 0;
                tri->uv1.v = 0;
                tri->vi2 = 3;
                tri->uv2.u = 0;
                tri->uv2.v = v;
                spark->startColour.rgba = params->startColour;
                spark->endColour.rgba = params->endColour;
                spark->opacity = params->opacity;
#ifdef VERSION_pal
                spark->timer = params->duration * 5;
#else
                spark->timer = params->duration * 6;
#endif
                spark->startColour.a = spark->opacity;
                if (spark->timer < SPARK_FADE_TIME) {
                    spark->startColour.a = (spark->opacity * spark->timer) >> 5;
                }
                spark->endColour.a = 255;
                spark->position.x = params->position.x;
                spark->position.y = params->position.y;
                spark->position.z = params->position.z;
                spark->lastPosition.x = params->position.x;
                spark->lastPosition.y = params->position.y;
                spark->lastPosition.z = params->position.z;
                spark->velocity.z = -params->speed;
                mathOneFloatPY((Vec3s *) &params->rotation, &spark->velocity);
                spark->length = params->length;
                gSparks[gSparkCount] = spark;
                gSparkCount++;
            }
        } else {
            mmFree(spark);
            spark = NULL;
        }
    }
    return spark;
}

void sparkFree(Spark *spark) {
    s32 i;
    Spark **sparks;

    i = gSparkCount;
    sparks = gSparks;
    while (i--) {
        if (spark == *sparks) {
            while (i--) {
                sparks[0] = sparks[1];
                sparks++;
            }
            if (spark->texture != NULL) {
                texFreeTexture(spark->texture);
            }
            mmFree(spark);
            gSparkCount--;
            return;
        }
        sparks++;
    }
}

void sparkFreeAll(void) {
    while (gSparkCount != 0) {
        rl_sparkFree(gSparks[0]);
    }
}

void sparkUpdate(s32 updateRate) {
    s32 i;
    s32 j;
    Spark *spark;

    if (updateRate != 0) {
        i = 0;
        while (i < gSparkCount) {
            spark = gSparks[i++];
            spark->timer -= updateRate;
            if (spark->timer > 0) {
                spark->lastPosition.x = spark->position.x;
                spark->lastPosition.y = spark->position.y;
                spark->lastPosition.z = spark->position.z;
                j = updateRate;
                while (j--) {
                    spark->position.x += spark->velocity.x;
                    spark->position.y += spark->velocity.y;
                    spark->position.z += spark->velocity.z;
                    spark->velocity.y -= gSparkGravity;
                }
                spark->startColour.a = spark->opacity;
                if (spark->timer < SPARK_FADE_TIME) {
                    spark->startColour.a = (spark->opacity * spark->timer) >> 5;
                }
            } else {
                rl_sparkFree(spark);
                i--;
            }
        }
    }
}

void sparkDraw(Gfx **dList, Vertex **vtx) {
    s32 i;
    s32 j;
    Spark *spark;
    f32 depths[SPARK_COUNT];
    f32 depth;

    i = 0;
    while (i < gSparkCount) {
        spark = gSparks[i];
        depths[i++] = camGetProjZ(spark->position.x, spark->position.y, spark->position.z);
    }
    j = gSparkCount;
    while (j--) {
        for (i = 0; i < j; i++) {
            if (depths[i + 1] < depths[i]) {
                spark = gSparks[i];
                depth = depths[i];
                gSparks[i] = gSparks[i + 1];
                depths[i] = depths[i + 1];
                gSparks[i + 1] = spark;
                depths[i + 1] = depth;
            }
        }
    }
    i = 0;
    while (i < gSparkCount) {
        spark = gSparks[i++];
        objDrawTracer(dList, vtx, spark->texture, spark->triangles, &spark->position, &spark->lastPosition,
                      spark->length, spark->startColour.rgba, spark->endColour.rgba, SPARK_DRAW_FLAGS);
    }
}
