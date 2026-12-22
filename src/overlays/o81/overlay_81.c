// RunLink resolves these imports on load. Keep the original header prototypes.
#define texLoadTexture rl_texLoadTexture
#define texFreeTexture rl_texFreeTexture
#define texDPTextureX rl_texDPTextureX
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define mathRnd rl_mathRnd
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mathMtxCatF rl_mathMtxCatF
#define mathMtxXFMF rl_mathMtxXFMF
#define camGetRotationMtx rl_camGetRotationMtx
#define camGetProjOrgMtx rl_camGetProjOrgMtx
#define camRestoreModelMtx rl_camRestoreModelMtx

#include "common.h"
#include "camera.h"
#include "math/math.h"
#include "memory.h"
#include "textures.h"

#define CHARGE_EFFECT_COUNT 4
#define CHARGE_EFFECT_TEXTURE 599

/* Size: 0x18 bytes. A spark that falls into the centre of the effect. */
typedef struct ChargeParticle {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 size;
    /* 0x02 */ s16 opacity;
    /* 0x04 */ Vec3f offset;
    /* 0x10 */ f32 distance; // Fraction of the starting offset.
    /* 0x14 */ f32 speed;
} ChargeParticle;

/* Size: 0x18 bytes */
typedef struct ChargeEffect {
    /* 0x00 */ u8 activeCount;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 targetCount;
    /* 0x03 */ u8 maxCount;
    /* 0x04 */ u8 vertexSet;
    /* 0x05 */ u8 minSize;
    /* 0x06 */ u8 maxSize;
    /* 0x07 */ u8 spread; // Cone angle in units of 128.
    /* 0x08 */ f32 radius;
    /* 0x0C */ ChargeParticle *particles;
    /* 0x10 */ Vertex *vertices[2];
} ChargeEffect;

s32 gChargeEffectCount = 0;
s32 D_overlay_81_00000BE4 = 0; // unused
Triangle gChargeTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0 }, { 0 }, { 0 } },
    { { { BACKFACE_DRAW, 1, 2, 3 } }, { 0 }, { 0 }, { 0 } },
};
TextureHeader *gChargeTexture = NULL;

ChargeEffect gChargeEffects[CHARGE_EFFECT_COUNT];

extern void rl_mathRpyXyzMtx(Matrix dest, ObjectTransform *trans);

void chargeEffectInit(void) {
    s32 i;
    s32 u;
    s32 v;

    if ((gChargeTexture = texLoadTexture(CHARGE_EFFECT_TEXTURE)) != NULL) {
        u = (gChargeTexture->width - 1) << 5;
        v = (gChargeTexture->width - 1) << 5;
        gChargeTriangles[0].uv1.u = u;
        gChargeTriangles[0].uv2.v = v;
        gChargeTriangles[1].uv0.u = u;
        gChargeTriangles[1].uv1.v = v;
        gChargeTriangles[1].uv2.u = u;
        gChargeTriangles[1].uv2.v = v;
        for (i = 0; i < CHARGE_EFFECT_COUNT; i++) {
            gChargeEffects[i].particles = NULL;
        }
    }
}

ChargeEffect *chargeEffectCreate(s32 maxCount, s32 minSize, s32 maxSize, f32 angle, f32 radius) {
    s32 i;
    s32 j;
    Vertex *vertex;
    ChargeEffect *effect;

    effect = NULL;
    if (gChargeEffectCount < CHARGE_EFFECT_COUNT) {
        if (gChargeEffectCount == 0) {
            chargeEffectInit();
        }
        for (i = 0; gChargeEffects[i].particles != NULL; i++) {}
        effect = &gChargeEffects[i];
        effect->activeCount = 0;
        effect->unk1 = 0;
        effect->targetCount = 0;
        effect->maxCount = maxCount;
        effect->vertexSet = 0;
        effect->minSize = minSize;
        effect->maxSize = maxSize;
        effect->spread = (s32) (angle * 1.4223f);
        effect->radius = radius * -0.01f;
        effect->particles =
            (ChargeParticle *) mmAlloc(maxCount * (sizeof(ChargeParticle) + (2 * 4 * sizeof(Vertex))), COLOUR_TAG_GREEN);
        if (effect->particles == NULL) {
            return NULL;
        }
        for (i = 0; i < maxCount; i++) {
            effect->particles[i].active = FALSE;
        }
        effect->vertices[0] = (Vertex *) &effect->particles[maxCount];
        effect->vertices[1] = effect->vertices[0] + (maxCount << 2);
        for (j = 0; j < 2; j++) {
            vertex = effect->vertices[j];
            for (i = 0; i < maxCount * 4; i++) {
                vertex->r = 255;
                vertex->g = 255;
                vertex->b = 255;
                vertex->a = 255;
                vertex++;
            }
        }
        gChargeEffectCount++;
    }
    return effect;
}

void chargeEffectFree(ChargeEffect *effect) {
    if (effect->particles != NULL) {
        mmFree(effect->particles);
        effect->particles--;
        if (gChargeEffectCount == 1 && gChargeTexture != NULL) {
            texFreeTexture(gChargeTexture);
            gChargeTexture = NULL;
        }
        gChargeEffectCount--;
    }
}

void chargeEffectSetPower(ChargeEffect *effect, f32 power) {
    if (power < 0.0f) {
        power = 0.0f;
    }
    if (power > 1.0f) {
        power = 1.0f;
    }
    effect->targetCount = (s32) (effect->maxCount * power);
}

void chargeEffectUpdate(ChargeEffect *effect, s32 updateRate) {
    s32 i;
    s32 spawnCount;
    s32 yaw;
    s32 pitch;
    f32 distance;
    ChargeParticle *particle;

    if (effect->activeCount != 0) {
        particle = effect->particles;
        for (i = 0; i < effect->maxCount; i++, particle++) {
            if (particle->active) {
                particle->opacity += updateRate << 4;
                if (particle->opacity > 255) {
                    particle->opacity = 255;
                }
                particle->speed += 0.005f * updateRate;
                particle->distance -= particle->speed * updateRate;
                if (particle->distance <= 0.0f) {
                    particle->active = FALSE;
                    effect->activeCount--;
                }
            }
        }
    }
    if (effect->activeCount < effect->targetCount) {
        i = effect->targetCount - effect->activeCount;
        spawnCount = i;
        if (spawnCount > 4) {
            spawnCount = 4;
        }
    } else {
        spawnCount = 0;
    }
    while (spawnCount--) {
        particle = effect->particles;
        while (particle->active) {
            particle++;
        }
        yaw = mathRnd(-0x8000, 0x7FFF);
        pitch = mathRnd(0, effect->spread << 7);
        distance = mathRnd(60, 100) * effect->radius;
        particle->active = TRUE;
        particle->opacity = 0;
        particle->size = mathRnd(effect->minSize, effect->maxSize);
        particle->offset.x = distance * Sinf(pitch) * Sinf(yaw);
        particle->offset.y = Cosf(pitch) * distance;
        particle->offset.z = distance * Sinf(pitch) * Cosf(yaw);
        particle->distance = 1.0f;
        particle->speed = 0.0f;
        effect->activeCount++;
    }
}

void chargeEffectDraw(Gfx **dList, Mtx **mtx, ChargeEffect *effect, Vec3s *rotation, Vec3f *position, Matrix parentMtx) {
    s32 i;
    s32 ix;
    s32 iy;
    s32 iz;
    s32 power;
    Vertex *vertex;
    ChargeParticle *particle;
    Matrix *cameraMtx;
    f32 x;
    f32 y;
    f32 z;
    Matrix rotationMtx;
    Matrix modelMtx;
    Matrix worldMtx;
    Mtx *projMtx;
    ObjectTransform trans;
    s32 red;
    s32 green;
    s32 blue;

    if (effect->activeCount != 0) {
        cameraMtx = camGetRotationMtx();
        trans.rotation.y_rotation = rotation->y_rotation;
        trans.rotation.x_rotation = rotation->x_rotation;
        trans.rotation.z_rotation = rotation->z_rotation;
        trans.scale = 1.0f;
        trans.x_position = 0;
        trans.y_position = 0;
        trans.z_position = 0;
        for (i = 0; i < 16; i++) {
            ((f32 *) rotationMtx)[i] = ((f32 *) parentMtx)[i];
        }
        rotationMtx[3][0] = 0.0f;
        rotationMtx[3][1] = 0.0f;
        rotationMtx[3][2] = 0.0f;
        rl_mathRpyXyzMtx(modelMtx, &trans);
        mathMtxCatF(modelMtx, rotationMtx, worldMtx);
        worldMtx[3][0] = position->x;
        worldMtx[3][1] = position->y;
        worldMtx[3][2] = position->z;
        mathMtxCatF(worldMtx, *cameraMtx, modelMtx);
        projMtx = camGetProjOrgMtx();
        gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(projMtx), G_MTX_DKR_INDEX_1);
        texDPTextureX(dList, gChargeTexture, 0x216, 0);
        power = (effect->activeCount << 16) / effect->maxCount;
        gDPSetEnvColor((*dList)++, (((0 - 255) * power) >> 16) + 255, 0, ((255 - 0) * power) >> 16, 255);
        effect->vertexSet = 1 - effect->vertexSet;
        vertex = effect->vertices[effect->vertexSet];
        particle = effect->particles;
        for (i = 0; i < effect->maxCount; i++, particle++) {
            if (particle->active) {
                mathMtxXFMF(modelMtx, particle->offset.x * particle->distance, particle->offset.y * particle->distance,
                            particle->offset.z * particle->distance, &x, &y, &z);
                ix = x;
                iy = y;
                iz = z;
                red = (s32) (particle->distance * (255 - 255)) + 255;
                green = (s32) (particle->distance * (255 - 255)) + 255;
                blue = (s32) (particle->distance * (85 - 255)) + 255;
                gDPSetPrimColor((*dList)++, 0, 0, red, green, blue, 255);
                gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertex), 4, 0);
                gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gChargeTriangles), 2, TRIN_ENABLE_TEXTURE);
                vertex->x = ix - particle->size;
                vertex->y = iy + particle->size;
                vertex->z = iz;
                vertex->a = particle->opacity;
                vertex++;
                vertex->x = ix + particle->size;
                vertex->y = iy + particle->size;
                vertex->z = iz;
                vertex->a = particle->opacity;
                vertex++;
                vertex->x = ix - particle->size;
                vertex->y = iy - particle->size;
                vertex->z = iz;
                vertex->a = particle->opacity;
                vertex++;
                vertex->x = ix + particle->size;
                vertex->y = iy - particle->size;
                vertex->z = iz;
                vertex->a = particle->opacity;
                vertex++;
            }
        }
        camRestoreModelMtx(dList);
    }
}
