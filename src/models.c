#include "models.h"
#include "common.h"
#include "main.h"
#include "memory.h"
#include "pi.h"
#include "rzip.h"
#include "charControl.h"
#include "math/math.h"

/* Object data used by behaviour 0x18 (squaddies). */
typedef struct SquaddieData {
    /* 0x00 */ u32 pad0_10 : 22;
    /*      */ u32 unk0_9 : 1;
    /*      */ u32 pad0_0 : 9;
    /* 0x04 */ u8 pad4[2];
    /* 0x06 */ u8 pad6_2 : 6;
    /*      */ u8 unk6_0 : 2;
    /* 0x07 */ u8 pad7[0x24 - 0x7];
    /* 0x24 */ Object *unk24;
    /* 0x28 */ u8 pad28[0x48 - 0x28];
    /* 0x48 */ u8 pad48[0x54 - 0x48];
    /* 0x54 */ Vec3s *unk54;
    /* 0x58 */ u8 pad58[0x68 - 0x58];
    /* 0x68 */ Vec3f unk68;
    /* 0x74 */ Vec3f unk74;
    /* 0x80 */ Vec3f unk80;
    /* 0x8C */ u8 pad8C[0x9C - 0x8C];
    /* 0x9C */ s16 unk9C;
} SquaddieData;

/* Object data used by behaviour 0xA7: supplies its own base matrix. */
typedef struct MatrixObjectData {
    /* 0x00 */ u8 pad0[0x48];
    /* 0x48 */ Matrix unk48;
} MatrixObjectData;

typedef struct BaddyData {
    /* 0x00 */ u8 pad0[0x30];
    /* 0x30 */ u8 unk30;
    /* 0x31 */ s8 unk31;
    /* 0x32 */ s8 unk32;
    /* 0x33 */ s8 unk33;
    /* 0x34 */ u8 pad34[0x3A - 0x34];
    /* 0x3A */ u8 unk3A;
    /* 0x3B */ u8 pad3B[2];
    /* 0x3D */ u8 unk3D;
} BaddyData;

extern u8 antsasmrpants;

TextureHeader *texLoadTexture(s32 textureId);
void mathTranslateMtx(Matrix mtx, f32 x, f32 y, f32 z);
void matrixYaw(s16 angle, Matrix mtx);
void matrixRoll(s16 angle, Matrix mtx);
void matrixPitch(s16 angle, Matrix mtx);
void camConvertMatrixList(Matrix *mtx, s32 count);
void gen_anim_data(Matrix **mtx, Matrix base, void *anim, ModelLimb *limbs, s32 numLimbs, s16 *tiltList);
s16 *SquaddieGetTiltList(Object *obj);
s16 *mizarTiltList(Object *obj);
s16 *multiCharArmGetTiltList(Object *obj);
s16 *frontMenuPodiumGetTiltList(void);
s16 *frontMultiStatsBarGetTiltList(void);
s16 *frontKeyboardGetTiltList(void);
BaddyData *GetBaddyData(Object *obj);
extern u8 D_800A4E70_A5A70;

void texModelTextureLoad(u8 arg0);
void texDPInit(Gfx **dList);
void texDPTextureX(Gfx **dList, TextureHeader *texhead, s32 flags, s32 texOffset);
s32 texGetTextureNum(TextureHeader *tex);
void texLoadTextureAddr(s32 textureId, TextureHeader *addr);

#define MODEL_DMA_ADDR(addr) ((u32) (addr) & 0x0FFFFFFF)

/* Like gSPVertexJFG, but the first vertex slot is carried in the length field. */
#define gSPVertexSlotJFG(pkt, v, n, v0) \
    gDma1p(pkt, G_VTX, v, ((((n) << 3) + ((n) << 1)) + 8) | ((v0) << 9), ((n) << 3) | (((u32) (v)) & 6))

const char D_800AC900[] = "Error: Model no. out of range on load. !!\n";
const char D_800AC92C[] = "TEXTURE ERROR!!\n%d,%d\n";
const char D_800AC944[] = "Error: Model table overflow!!\n";
const char D_800AC964[] = "CREATE LOD MODEL :: null model pointer!";
const char D_800AC98C[] = "WARNING :: createModelInstance called with NULL pointer\n";
const char D_800AC9C8[] = "MODELS Error: Tryed to deallocate non-existent model!\n";
const char D_800ACA00[] = "MODELS Error : cannot free NULL model instance pointer!!\n";
const char D_800ACA3C[] = "modLoadAnim: Overflowed AnimTab!\n";
const char D_800ACA60[] = "modFreeAnim : NULL anim!!\n";
const char D_800ACA7C[] = "Anim Error: Tryed to deallocate non-existent anim!!\n";
const char D_800ACAB4[] = "modLoadAnimEvent: Overflowed AnimEventTab!\n";
const char D_800ACAE0[] = "modFreeAnimEvents : NULL anim event table!!\n";
const char D_800ACB10[] = "Anim Event Error: Tryed to deallocate non-existent anim event!\n";

/**
 * Two Byte memcpy
 */
void modCopyHalfwords(u16 *src, u16 *dest, s32 len) {
    len = (len + 1) >> 1;
    while (len--) {
        *dest++ = *src++;
    }
}

#ifdef VERSION_kiosk
#define SIZEOF_gModelCache 0x230
#else
#define SIZEOF_gModelCache 0x2A8
#endif

void modInitModels(void) {
    s32 *temp;

    gModelCache = (s32 *) mmAlloc(SIZEOF_gModelCache, COLOUR_TAG_GREEN);
    D_800F6F18_B1758 = (s32 *) mmAlloc(0x190, COLOUR_TAG_GREEN);
    gModelCacheCount = 0;
    D_800F6F24_B1764 = 0;
    D_800F6F58_B1798 = (s32 *) mmAlloc(0x2000, COLOUR_TAG_GREEN);
    gObjectModelTable = (s32 *) piRomLoad(0x26);
    gNumModelIDs = 0;
    while (gObjectModelTable[gNumModelIDs] != -1) {
        gNumModelIDs++;
    }
    gNumModelIDs--;
    temp = (s32 *) mmAlloc(0xA0, COLOUR_TAG_GREEN);
    D_800F6F28_B1768 = temp;
    D_800F6F38_B1778 = D_800F6F2C_B176C = (s32 *) ((u8 *) temp + 0x80);
    D_800F6F34_B1774 = (s32 *) ((u8 *) temp + 0x90);
    D_800F6F30_B1770 = (s32 *) mmAlloc(0x800, COLOUR_TAG_GREEN);
    D_800F6F3C_B177C = (s32 *) mmAlloc(0x100, COLOUR_TAG_GREEN);
    D_800F6F40_B1780 = 0;
}

ModelInstance_JFG *modLoadModel(s32 modelId, s32 flags) {
    s32 i;
    s32 j;
    s32 cacheIndex;
    s32 isSimple;
    s32 pad;
    s32 start;
    s32 size;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    s8 usedFreeSlot;
    s8 usedNewSlot;
    s32 pad2[2];
    s32 allocSize;
    s32 k;
    s32 first;
    s32 last;

    isSimple = modelId & 0x8000;
    modelId ^= isSimple;
    if (modelId >= gNumModelIDs) {
        modelId = 0;
    }
    if (antsasmrpants) {
        if (modelId == 0x1BD) {
            modelId = 0x383;
        }
        if (modelId == 0x1BE) {
            modelId = 0x384;
        }
    }

    for (i = 0; i < gModelCacheCount; i++) {
        if (modelId == gModelCache[ASSETCACHE_ID(i)]) {
            model = (ObjectModel_JFG *) gModelCache[ASSETCACHE_PTR(i)];
            if (isSimple) {
                modInst = modCreateSimpleInstance((struct_8003BED0_arg0 *) model);
            } else {
                modInst = modCreateModelInstance(model, flags & 3);
            }
            if (modInst != NULL) {
                model->references++;
                if (!isSimple) {
                    modResetInstanceAnim(modInst);
                }
            }
            return modInst;
        }
    }

    usedFreeSlot = FALSE;
    usedNewSlot = FALSE;
    if (D_800F6F24_B1764 > 0) {
        D_800F6F24_B1764--;
        cacheIndex = D_800F6F18_B1758[D_800F6F24_B1764];
        usedFreeSlot = TRUE;
    } else {
        cacheIndex = gModelCacheCount;
        usedNewSlot = TRUE;
        gModelCacheCount++;
    }

    start = gObjectModelTable[modelId];
    size = gObjectModelTable[modelId + 1] - start;
    allocSize = rzipUncompressSizeROM(0x27, start) + 0x80;
    model = (ObjectModel_JFG *) mmAlloc2(allocSize, COLOUR_TAG_RED);
    if (model == NULL) {
        if (usedFreeSlot) {
            D_800F6F24_B1764++;
        }
        if (usedNewSlot) {
            gModelCacheCount--;
        }
        return NULL;
    }
    piRomLoadSection(0x27, (u8 *) model + allocSize - size, start, size);
    rzipUncompress((u8 *) model + allocSize - size, (u8 *) model);

    if (model->unk7C != 0) {
        model->unk84 = (Gfx **) mmAlloc2((model->unk7C + 1) * sizeof(Gfx *), COLOUR_TAG_RED);
        if (model->unk84 == NULL) {
            if (usedFreeSlot) {
                D_800F6F24_B1764++;
            }
            if (usedNewSlot) {
                gModelCacheCount--;
            }
            return NULL;
        }
    } else {
        model->unk84 = NULL;
    }

    model->textures = (ModelTexture *) ((u8 *) model->textures + (s32) model);
    model->vertices = (ModelVertex *) ((u8 *) model->vertices + (s32) model);
    model->unk20 = (void *) ((u8 *) model->unk20 + (s32) model);
    model->batches = (ModelBatch *) ((u8 *) model->batches + (s32) model);
    model->unk80 = (u8 *) model->unk80 + (s32) model;
    model->unk30 = (ModelPoint *) ((u8 *) model->unk30 + (s32) model);
    model->unk34 = (ModelSphere *) ((u8 *) model->unk34 + (s32) model);
    model->unk38 = (ModelSphere *) ((u8 *) model->unk38 + (s32) model);
    model->unk6C = (void *) ((u8 *) model->unk6C + (s32) model);
    if (model->unk70 != NULL) {
        model->unk70 = (void *) ((u8 *) model->unk70 + (s32) model);
    }
    model->unk58 = NULL;
    model->unk68 = (void *) ((u8 *) model->unk68 + (s32) model);
    if (model->unk54 != NULL) {
        model->unk54 = (ModelLimb *) ((u8 *) model->unk54 + (s32) model);
    }
    model->references = 1;
    model->unk4E = 0;
    model->unk60 = NULL;
    model->unk50 = NULL;
    model->unk28 = NULL;
    model->unk74 = NULL;
    model->unk78 = NULL;

    for (i = 0; i < model->numberOfTextures; i++) {
        model->textures[i].texture = texLoadTexture(model->textures[i].textureId);
        if (model->textures[i].texture == NULL) {
            for (j = 0; j < i; j++) {
                texFreeTexture(model->textures[j].texture);
                model->textures[j].texture = NULL;
            }
            for (; j < model->numberOfTextures; j++) {
                model->textures[j].texture = NULL;
            }
            goto fail;
        }
    }

    for (i = 0; i < model->numberOfBatches; i++) {
        if (model->batches[i].textureIndex != 0xFF && model->batches[i].textureIndex >= model->numberOfTextures) {
            goto fail;
        }
    }

    if (modLoadModelAnims(model, modelId) != 0) {
        goto fail;
    }
    if (model->unk11) {
        model->unk28 = (ModelTextureState *) mmAlloc2(model->numberOfTextures * sizeof(ModelTextureState), COLOUR_TAG_RED);
        if (model->unk28 == NULL) {
            goto fail;
        }
    }
    if (model->unk7C != 0) {
        first = 0;
        for (k = 0; k < model->unk7C; k++) {
            last = model->unk80[k] - 1;
            makeModelGfx(&model->unk84[k], model, 0, 0, first, last, 0);
            first = last + 1;
        }
        makeModelGfx(&model->unk84[k], model, 0, 0, first, 0xFF, 0);
    } else {
        model->unk2C = makeModelGfx(&model->unk74, model, 0, 0, 0, 0xFF, 0);
        if (model->unk74 == NULL) {
            goto fail;
        }
        makeModelGfx(&model->unk78, model, 4, 0, 0, 0xFF, 0);
        if (model->unk78 == NULL) {
            goto fail;
        }
    }

    if (isSimple) {
        modInst = modCreateSimpleInstance((struct_8003BED0_arg0 *) model);
    } else {
        modInst = modCreateModelInstance(model, flags & 3);
    }
    if (modInst != NULL) {
        if (!isSimple) {
            modResetInstanceAnim(modInst);
        }
        gModelCache[ASSETCACHE_ID(cacheIndex)] = modelId;
        gModelCache[ASSETCACHE_PTR(cacheIndex)] = (s32) model;
        if (gModelCacheCount < 85) {
            return modInst;
        }
    }

fail:
    if (usedNewSlot) {
        gModelCacheCount--;
    }
    if (usedFreeSlot) {
        D_800F6F24_B1764++;
    }
    modFreeObjectModel(model);
    return NULL;
}

/**
 * Set a list of matrices to identity.
 */
void modSetIdentityMatrices(s32 count, Matrix *mtx) {
    while (count > 0) {
        count--;
        (*mtx)[0][0] = 1.0f;
        (*mtx)[0][1] = 0.0f;
        (*mtx)[0][2] = 0.0f;
        (*mtx)[0][3] = 0.0f;
        (*mtx)[1][0] = 0.0f;
        (*mtx)[1][1] = 1.0f;
        (*mtx)[1][2] = 0.0f;
        (*mtx)[1][3] = 0.0f;
        (*mtx)[2][0] = 0.0f;
        (*mtx)[2][1] = 0.0f;
        (*mtx)[2][2] = 1.0f;
        (*mtx)[2][3] = 0.0f;
        (*mtx)[3][0] = 0.0f;
        (*mtx)[3][1] = 0.0f;
        (*mtx)[3][2] = 0.0f;
        (*mtx)[3][3] = 1.0f;
        mtx++;
    }
}

void *modCreateSimpleInstance(struct_8003BED0_arg0 *arg0) {
    u16 *temp_a1;
    struct_8003BED0_alloc *temp_v0;

    temp_v0 = (struct_8003BED0_alloc *) mmAlloc2(arg0->unk12 * 0xA + 0x10, COLOUR_TAG_BLUE);
    if (temp_v0 != NULL) {
        temp_a1 = (u16 *) ((u8 *) temp_v0 + 0x10);
        temp_v0->unk0 = arg0;
        temp_v0->unk4 = temp_a1;
        temp_v0->unkA = 2;
        temp_v0->unkB = 0;
        temp_v0->unkC = 0;
        modCopyHalfwords(arg0->unk1C, temp_a1, arg0->unk12 * 0xA);
    }
    return temp_v0;
}

#define ALIGN_UP(value, size)                              \
    if (value & (size - 1)) {                              \
        value = value - (value & (size - 1)) + size;       \
    }

ModelInstance_JFG *modCreateModelInstance(ObjectModel_JFG *model, s32 flags) {
    s32 i;
    s32 j;
    s32 unused;
    s32 mtxSize;
    s32 vtxSize;
    s32 size2E;
    s32 size2F;
    s32 size2D;
    s32 texSize;
    ModelVertex *src;
    ModelVertex *dst;
    Vec3f *point;
    s32 *words;
    ModelVertex *vtx;
    ModelInstance_JFG *modInst;
    s32 group;
    s32 pad;

    if (model->unk4E != 0) {
        mtxSize = model->unk4F * sizeof(Matrix);
    } else {
        mtxSize = 0;
    }
    vtxSize = model->numberOfVertices * sizeof(ModelVertex);
    ALIGN_UP(vtxSize, 8);
    size2E = model->unk2E * sizeof(Vec3f);
    ALIGN_UP(size2E, 4);
    size2F = model->unk2F * sizeof(Vec3f);
    ALIGN_UP(size2F, 4);
    size2D = model->unk2D * sizeof(Vec3f);
    ALIGN_UP(size2D, 4);
    texSize = 0;
    if (model->unk11) {
        texSize = model->numberOfTextures * sizeof(ModelTextureState) + 0xA8;
    }

    modInst = (ModelInstance_JFG *) mmAlloc2((mtxSize * 2) + (vtxSize * flags) + size2E + size2F + size2D + texSize +
                                                 sizeof(ModelInstance_JFG),
                                             COLOUR_TAG_BLUE);
    if (modInst != NULL) {
        if (model->unk4F != 0 && mtxSize != 0) {
            modInst->unk10[0] = (f32 *) ((u8 *) modInst + sizeof(ModelInstance_JFG));
            modInst->unk10[1] = (f32 *) ((u8 *) modInst->unk10[0] + mtxSize);
            modSetIdentityMatrices(model->unk4F, (Matrix *) modInst->unk10[0]);
            modSetIdentityMatrices(model->unk4F, (Matrix *) modInst->unk10[1]);
        } else {
            modInst->unk10[0] = NULL;
            modInst->unk10[1] = NULL;
        }
        if (flags > 0) {
            modInst->unk18[0] = (ModelVertex *) ((u8 *) modInst + (mtxSize * 2) + sizeof(ModelInstance_JFG));
        } else {
            modInst->unk18[0] = model->vertices;
        }
        if (flags > 1) {
            modInst->unk18[1] = (ModelVertex *) ((u8 *) modInst->unk18[0] + vtxSize);
        } else {
            modInst->unk18[1] = modInst->unk18[0];
        }
        if (model->unk2E) {
            modInst->unk6C = (Vec3f *) ((u8 *) modInst + (mtxSize * 2) + (vtxSize * flags) + sizeof(ModelInstance_JFG));
        } else {
            modInst->unk6C = NULL;
        }
        if (model->unk2F) {
            modInst->unk70 =
                (Vec3f *) ((u8 *) modInst + (mtxSize * 2) + (vtxSize * flags) + size2E + sizeof(ModelInstance_JFG));
        } else {
            modInst->unk70 = NULL;
        }
        if (model->unk2D) {
            modInst->unk68 = (Vec3f *) ((u8 *) modInst + (mtxSize * 2) + (vtxSize * flags) + size2E + size2F +
                                        sizeof(ModelInstance_JFG));
        } else {
            modInst->unk68 = NULL;
        }
        if (model->unk11) {
            modInst->unk74 = (ModelTextureState *) ((u8 *) modInst + (mtxSize * 2) + (vtxSize * flags) + size2E +
                                                    size2F + size2D + sizeof(ModelInstance_JFG));
            i = (s32) &modInst->unk74[model->numberOfTextures];
            ALIGN_UP(i, 8);
            modInst->unk78[0] = (s16 *) i;
            modInst->unk78[1] = (s16 *) i + 40;
            for (i = 0; i < 2; i++) {
                for (j = 0; j < 40; j++) {
                    modInst->unk78[i][j] = 0;
                }
            }
        } else {
            modInst->unk74 = NULL;
            modInst->unk78[0] = NULL;
            modInst->unk78[1] = NULL;
        }
        for (i = 0; i < flags; i++) {
            src = model->vertices;
            dst = modInst->unk18[i];
            for (j = 0; j < model->numberOfVertices; j++) {
                dst->x = src->x;
                dst->y = src->y;
                dst->z = src->z;
                dst->r = src->r;
                dst->g = src->g;
                dst->b = src->b;
                dst->a = src->a;
                src++;
                dst++;
            }
        }
        if (model->unk4E == 0) {
            point = modInst->unk68;
            for (i = 0; i < model->unk2D; i++) {
                vtx = &model->vertices[model->unk30[i].vertexIndex];
                point->x = vtx->x;
                point->y = vtx->y;
                point->z = vtx->z;
                point++;
            }
        } else {
            group = 3;
            while (group--) {
                if (group == 2) {
                    i = model->unk2D;
                    point = modInst->unk68;
                } else if (group == 1) {
                    i = model->unk2E;
                    point = modInst->unk6C;
                } else {
                    i = model->unk2F;
                    point = modInst->unk70;
                }
                while (i--) {
                    point->x = 0.0f;
                    point->y = 0.0f;
                    point->z = 0.0f;
                    point++;
                }
            }
        }
        if (modInst->unk74 != NULL) {
            for (i = 0; i < model->numberOfTextures; i++) {
                modInst->unk74[i].unk0 = model->unk28[i].unk0;
                modInst->unk74[i].unk2 = model->unk28[i].unk2;
                modInst->unk74[i].unk4 = model->unk28[i].unk4;
            }
        }
        words = &modInst->unk20;
        i = 17;
        while (i--) {
            *words++ = 0;
        }
        modInst->objModel = model;
        modInst->unk4 = modInst->unk18[0];
        modInst->unk8[0] = 0;
        modInst->unkB = 0;
        modInst->unkC = NULL;
        modInst->unkA = 2;
        modInst->unk24[0] = 0;
        modInst->unk38[0] = 0.0f;
        modInst->unk28[0] = 0.0f;
        modCopyHalfwords(model->unk3C, modInst->unk8C, sizeof(modInst->unk8C));
    }
    return modInst;
}

void modFreeModel(ModelInstance_JFG *modInst) {
    ObjectModel_JFG *model;
    s32 i;
    s32 modelIndex;

    if (modInst != NULL) {
        model = modInst->objModel;
        if (modInst->unkC != NULL) {
            mmFree(modInst->unkC);
        }

        if (model->unk64) {
            for (i = 0; i < 2; i++) {
                if (modInst->unk80[i] != NULL) {
                    modFreeAnim(modInst->unk80[i]);
                }
            }
        }
        mmFree(modInst);
        model->references--;
        if (model->references <= 0) {
            i = 0;
            modelIndex = -1;
            while (i < gModelCacheCount) {
                if (model == (ObjectModel_JFG *) gModelCache[ASSETCACHE_PTR(i)]) {
                    modelIndex = i;
                }
                i++;
            }

            if (modelIndex != -1) {
                modFreeObjectModel(model);
                D_800F6F18_B1758[D_800F6F24_B1764] = modelIndex;
                D_800F6F24_B1764++;
                gModelCache[ASSETCACHE_ID(modelIndex)] = -1;
                gModelCache[ASSETCACHE_PTR(modelIndex)] = -1;
            }
        }
    }
}

void modFreeObjectModel(ObjectModel_JFG *mdl) {
    s32 animsFreed;
    s32 animIndex;

    if (mdl->numberOfTextures > 0) {
        animsFreed = 0;
        animIndex = 0;
        do {
            if (mdl->textures[animIndex].texture != NULL) {
                texFreeTexture(mdl->textures[animIndex].texture);
            }
            animsFreed++;
            animIndex++;
        } while (animsFreed < mdl->numberOfTextures);
    }

    if (mdl->unk60 != NULL) {
        mmFree(mdl->unk60);
    }

    if (mdl->unk28 != NULL) {
        mmFree(mdl->unk28);
    }

    if (mdl->unk74 != NULL) {
        mmFree(mdl->unk74);
    }

    if (mdl->unk78 != NULL) {
        mmFree(mdl->unk78);
    }

    // free the animations
    if (mdl->unk4E != 0) {
        if (mdl->unk64 == 0) {
            if (mdl->unk50 != NULL) {
                animsFreed = 0;
                animIndex = 0;
                do {
                    modFreeAnim(mdl->unk50[animIndex]);
                    animsFreed++;
                    animIndex++;
                } while (animsFreed < mdl->unk4E);
                mmFree(mdl->unk50);
            }
        }
        if (mdl->unk5C != NULL) {
            mmFree(mdl->unk5C);
        }
        mmFree(mdl->unk58);
    }

    if (mdl->unk84 != NULL) {
        animsFreed = mdl->unk7C + 1;
        while (animsFreed--) {
            mmFree(mdl->unk84[animsFreed]);
        }
        mmFree(mdl->unk84);
    }
    mmFree(mdl);
}

s32 modLoadModelAnims(ObjectModel_JFG *model, s32 modelId) {
    s32 start;
    s32 end;
    s32 i;
    s32 j;
    s32 size;

    piRomLoadSection(0x28, D_800F6F2C_B176C, (modelId & ~3) << 1, 0x10);
    start = ((u16 *) D_800F6F2C_B176C)[(modelId & 3) + 0] >> 1;
    end = ((u16 *) D_800F6F2C_B176C)[(modelId & 3) + 1] >> 1;
    model->unk4E = end - start;
    if (start == end) {
        return 0;
    }
    size = ((model->unk4E & ~3) + 4) << 1;
    if (start & 3) {
        size += 8;
    }
    piRomLoadSection(0x29, D_800F6F28_B1768, (start & ~3) << 1, size);
    start &= 3;
    model->unk58 = modLoadLimbChannelMap(modelId);
    if (model->unk58 == NULL) {
        return 1;
    }
    if (model->unk64 == 0) {
        model->unk50 = (s8 **) mmAlloc2(model->unk4E * sizeof(s8 *), COLOUR_TAG_RED);
    }
    model->unk5C = (s16 *) mmAlloc2(model->unk4E * sizeof(s16), COLOUR_TAG_RED);
    if (model->unk64 == 0) {
        if (model->unk50 == NULL) {
            mmFree(model->unk58);
            return 1;
        }
        i = 0;
        do {
            model->unk50[i] = modLoadAnim(((s16 *) D_800F6F28_B1768)[start]);
            if (model->unk50[i] == NULL) {
                for (j = 0; j < i; j++) {
                    modFreeAnim(model->unk50[j]);
                }
                mmFree(model->unk50);
                mmFree(model->unk58);
                mmFree(model->unk5C);
                model->unk50 = NULL;
                return 1;
            }
            model->unk5C[i] = ((s16 *) D_800F6F28_B1768)[start];
            i++;
            start++;
        } while (i < model->unk4E);
    } else {
        for (i = 0; i < model->unk4E; i++, start++) {
            model->unk5C[i] = ((s16 *) D_800F6F28_B1768)[start];
        }
    }
    return 0;
}

void modResetInstanceAnim(ModelInstance_JFG *modInst) {
    ObjectModel_JFG *model;
    ModelAnim *anim;

    model = modInst->objModel;
    modInst->unk24[0] = 0;
    modInst->unk5C = 0;
    modInst->unk5E = 0;
    modInst->unk8[0] = 0;
    modInst->unk30[0] = 0.0f;
    modInst->unk28[0] = 0.0f;
    modInst->unk40[0] = 0.0f;
    modInst->unk38[0] = 0.0f;
    if (model->unk4E != 0) {
        if (model->unk64) {
            modInst->unk80[0] = modLoadAnim(modInst->objModel->unk5C[0]);
            modInst->unk80[1] = modLoadAnim(modInst->objModel->unk5C[0]);
            modInst->unk88[0] = modInst->objModel->unk5C[0];
            modInst->unk88[1] = modInst->objModel->unk5C[0];
            anim = (ModelAnim *) modInst->unk80[0];
        } else {
            anim = (ModelAnim *) model->unk50[modInst->unk24[0]];
        }
        modInst->unk60[0] = anim->unk8;
        modInst->unk8[0] = anim->unk1 & 0xF0;
        modInst->unk38[0] = modInst->unk60[0][3];
        if (modInst->unk8[0] == 0) {
            modInst->unk38[0] -= 1.0f;
        }
        modInst->unk8[1] = modInst->unk8[0];
        modInst->unk60[1] = modInst->unk60[0];
        modInst->unk24[1] = modInst->unk24[0];
        modInst->unk28[1] = modInst->unk28[0];
        modInst->unk38[1] = modInst->unk38[0];
        modInst->unk40[1] = modInst->unk40[0];
        modInst->unk30[1] = modInst->unk30[0];
    }
}

s8 *modLoadLimbChannelMap(s32 modelId) {
    s32 start;
    s32 end;
    s32 size;
    s32 index;
    s8 *data;

    piRomLoadSection(0x2C, D_800F6F38_B1778, (modelId & ~1) << 2, 0x10);
    index = modelId & 1;
    start = D_800F6F38_B1778[index];
    end = D_800F6F38_B1778[index + 1];
    size = end - start;
    data = (s8 *) mmAlloc2(size, COLOUR_TAG_RED);
    if (data == NULL) {
        return NULL;
    }
    piRomLoadSection(0x2D, data, start, size);
    return data;
}

s8 *modLoadAnim(s16 animId) {
    s32 i;
    s32 slot;
    s32 start;
    s32 size;
    s8 *anim;

    slot = -1;
    for (i = 0; i < D_800F6F40_B1780; i++) {
        if (animId == D_800F6F30_B1770[ASSETCACHE_ID(i)]) {
            anim = (s8 *) D_800F6F30_B1770[ASSETCACHE_PTR(i)];
            (*anim)++;
            return anim;
        }
        if (D_800F6F30_B1770[ASSETCACHE_ID(i)] == -1) {
            slot = i;
        }
    }
    if (slot == -1) {
        slot = D_800F6F40_B1780;
        if (slot >= 256) {
            return NULL;
        }
        D_800F6F40_B1780++;
    }
    piRomLoadSection(0x2A, D_800F6F34_B1774, (animId & ~1) << 2, 0x10);
    start = D_800F6F34_B1774[(animId & 1) + 0];
    size = D_800F6F34_B1774[(animId & 1) + 1] - start;
    anim = (s8 *) mmAlloc2(size, COLOUR_TAG_GREEN);
    if (anim == NULL) {
        return NULL;
    }
    piRomLoadSection(0x2B, anim, start, size);
    *anim = 1;
    D_800F6F30_B1770[ASSETCACHE_ID(slot)] = animId;
    D_800F6F30_B1770[ASSETCACHE_PTR(slot)] = (s32) anim;
    return anim;
}

void modFreeAnim(s8 *anim) {
    s32 i;
    s32 slot;

    if (anim != NULL) {
        (*anim)--;
        if (*anim <= 0) {
            slot = -1;
            for (i = 0; i < D_800F6F40_B1780; i++) {
                if (anim == (s8 *) D_800F6F30_B1770[ASSETCACHE_PTR(i)]) {
                    slot = i;
                }
            }
            if (slot != -1) {
                mmFree(anim);
                D_800F6F30_B1770[ASSETCACHE_ID(slot)] = -1;
                D_800F6F30_B1770[ASSETCACHE_PTR(slot)] = -1;
            }
        }
    }
}

void modGenAnimMatrices(ModelInstance_JFG *modInst, ObjectModel_JFG *model, Object *obj, f32 scaleY, f32 offsetY) {
    s32 i;
    s32 j;
    s32 temp;
    s32 numAnims;
    s32 frame;
    Vec3f *out;
    s16 *tiltList;
    Matrix *mtx;
    Matrix baseMtx;
    ModelVertex *vtx;
    f32 *pointMtx;
    Vec3s *rotation;
    BaddyData *baddy;
    s8 *limbData;
    s32 pad1;
    SquaddieData *data;
    Object *parent;
    ModelAnim *anim;
    s32 pad2;
    f32 x;
    f32 y;
    f32 z;

    data = (SquaddieData *) obj->racer;
    if (obj->behaviorId == 0x18 && (parent = data->unk24) != NULL &&
        (rotation = ((SquaddieData *) parent->racer)->unk54) != NULL && data->unk0_9) {
        mathTranslateMtx(baseMtx, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position);
        matrixYaw(rotation->y_rotation, baseMtx);
        matrixRoll(rotation->z_rotation, baseMtx);
        matrixPitch(rotation->x_rotation, baseMtx);
        matrixYaw(obj->segment.trans.rotation.y_rotation - rotation->y_rotation, baseMtx);
        matrixScale(obj->segment.trans.scale, obj->segment.trans.scale, obj->segment.trans.scale, baseMtx);
    } else if (obj->behaviorId == 0xA7) {
        mtx = &((MatrixObjectData *) obj->racer)->unk48;
        pointMtx = (f32 *) mtx;
        for (j = 0; j < 16; j++) {
            ((f32 *) baseMtx)[j] = *pointMtx++;
        }
    } else {
        matrix_SCL_RPY_XYZ(&obj->segment.trans, baseMtx);
        if (offsetY != 0.0f) {
            mathTransY(baseMtx, offsetY);
        }
        if (scaleY != 1.0f) {
            mathSquashY(baseMtx, scaleY);
        }
    }

    modInst->unkB ^= 1;
    mtx = (Matrix *) modInst->unk10[modInst->unkB];
    modInst->unk4 = modInst->unk18[modInst->unkB];
    modInst->unk28[0] = modInst->unk38[0] * obj->segment.unk28;
    numAnims = 1;
    if (modInst->unk5E != 0) {
        numAnims = 2;
    }

    if (model->unk64) {
        for (i = 0; i < numAnims; i++) {
            if (modInst->unk80[i] != NULL && modInst->unk88[i] != modInst->unk24[i]) {
                modFreeAnim(modInst->unk80[i]);
                modInst->unk80[i] = NULL;
            }
            if (modInst->unk80[i] == NULL) {
                modInst->unk80[i] = modLoadAnim(model->unk5C[modInst->unk24[i]]);
                modInst->unk88[i] = modInst->unk24[i];
                anim = (ModelAnim *) modInst->unk80[i];
                modInst->unk60[i] = anim->unk8;
                modInst->unk8[i] = anim->unk1 & 0xF0;
                modInst->unk38[i] = modInst->unk60[i][3];
                if (modInst->unk8[i] == 0) {
                    modInst->unk38[i] -= 1.0f;
                }
                temp = anim->unk1 & 0xF;
                if (temp != 0) {
                    modInst->unk5E = 0x3FF;
                    modInst->unk5C = 0x3FF / temp;
                    numAnims = 2;
                }
            }
        }
    }

    for (i = 0; i < numAnims; i++) {
        limbData = &model->unk58[modInst->unk24[i] * model->unk4F];
        for (j = 0; j < model->unk4F; j++) {
            model->unk54[j].unk2[i] = limbData[j];
        }
        if (model->unk64) {
            anim = (ModelAnim *) modInst->unk80[i];
        } else {
            anim = (ModelAnim *) model->unk50[modInst->unk24[i]];
        }
        temp = modInst->unk60[i][5] & 0xFF;
        frame = modInst->unk28[i];
        if (frame != modInst->unk28[i]) {
            modInst->unk58[i] = temp;
        } else {
            modInst->unk58[i] = 0;
        }
        if (modInst->unk8[i] != 0 && frame == modInst->unk38[i] - 1.0f) {
            modInst->unk58[i] = -temp * frame;
        }
        modInst->unk50[i] = (s8 *) anim + anim->unk2 + temp * frame;
    }

    if (modInst->unk5E != 0) {
        if (obj->behaviorId != 1) {
            if (D_800F6F54_B1794) {
                modInst->unk5E -= modInst->unk5C;
            }
        } else if (mainGetPauseMode() == 0) {
            modInst->unk5E -= modInst->unk5C;
        }
        if (modInst->unk5E < 0) {
            modInst->unk5E = 0;
        }
    }

    switch (obj->behaviorId) {
        case 1:
            tiltList = controlPlayerTiltList(obj);
            break;
        case 0x33:
            tiltList = (s16 *) ((u8 *) obj->racer + 0x4E);
            break;
        case 0x93:
            tiltList = (s16 *) ((u8 *) obj->racer + 4);
            break;
        case 2:
            tiltList = controlSidekickTiltList(obj);
            break;
        case 0x18:
            tiltList = SquaddieGetTiltList(obj);
            break;
        case 0x6C:
            tiltList = mizarTiltList(obj);
            break;
        case 0x5C:
            tiltList = multiCharArmGetTiltList(obj);
            break;
        case 0x65:
            tiltList = frontMenuPodiumGetTiltList();
            break;
        case 0x83:
            tiltList = frontMultiStatsBarGetTiltList();
            break;
        case 0x82:
            tiltList = (s16 *) ((u8 *) obj->racer + 0x42);
            break;
        case 0x90:
            tiltList = frontKeyboardGetTiltList();
            break;
        default:
            tiltList = D_800A2EC4_A3AC4;
            break;
    }
    gen_anim_data(&mtx, baseMtx, &modInst->unk20, model->unk54, model->unk4F, tiltList);

    out = modInst->unk68;
    for (i = 0; i < model->unk2D; i++) {
        vtx = &model->vertices[model->unk30[i].vertexIndex];
        mathMtxXFMF((f32 (*)[4]) &modInst->unk10[modInst->unkB][model->unk30[i].matrixIndex * 16], vtx->x, vtx->y, vtx->z, &out->x, &out->y, &out->z);
        out++;
    }
    out = modInst->unk6C;
    for (i = 0; i < model->unk2E; i++) {
        vtx = &model->vertices[model->unk34[i].vertexIndex];
        mathMtxXFMF((f32 (*)[4]) &modInst->unk10[modInst->unkB][model->unk34[i].matrixIndex * 16], vtx->x, vtx->y, vtx->z, &out->x, &out->y, &out->z);
        out++;
    }
    out = modInst->unk70;
    for (i = 0; i < model->unk2F; i++) {
        vtx = &model->vertices[model->unk38[i].vertexIndex];
        mathMtxXFMF((f32 (*)[4]) &modInst->unk10[modInst->unkB][model->unk38[i].matrixIndex * 16], vtx->x, vtx->y, vtx->z, &out->x, &out->y, &out->z);
        out++;
    }

    if (obj->behaviorId == 0x18 && parent != NULL) {
        data->unk74.x = obj->segment.trans.x_position;
        data->unk74.y = obj->segment.trans.y_position;
        data->unk74.z = obj->segment.trans.z_position;
        data->unk80.x = obj->segment.trans.x_position;
        data->unk80.y = obj->segment.trans.y_position;
        data->unk80.z = obj->segment.trans.z_position;
        if (data->unk6_0 < 2U) {
            data->unk6_0++;
        }
        baddy = GetBaddyData(obj);
        if (baddy != NULL) {
            pointMtx = &modInst->unk10[modInst->unkB][baddy->unk30 * 16];
            mathMtxXFMF((f32 (*)[4]) pointMtx, baddy->unk31, baddy->unk32, baddy->unk33, &data->unk68.x, &data->unk68.y,
                        &data->unk68.z);
            mathMtxXFMF((f32 (*)[4]) pointMtx, baddy->unk31, baddy->unk32, baddy->unk33 - 64.0f, &x, &y, &z);
            data->unk9C = Arctanf(data->unk68.x - x, data->unk68.z - z);
            if (baddy->unk3A) {
                pointMtx = &modInst->unk10[modInst->unkB][baddy->unk3A * 16];
                data->unk74.x = pointMtx[12];
                data->unk74.y = pointMtx[13];
                data->unk74.z = pointMtx[14];
            }
            if (baddy->unk3D) {
                pointMtx = &modInst->unk10[modInst->unkB][baddy->unk3D * 16];
                data->unk80.x = pointMtx[12];
                data->unk80.y = pointMtx[13];
                data->unk80.z = pointMtx[14];
            }
        } else {
            data->unk68.x = obj->segment.trans.x_position;
            data->unk68.y = obj->segment.trans.y_position;
            data->unk68.z = obj->segment.trans.z_position;
            data->unk9C = obj->segment.trans.rotation.y_rotation;
        }
    }
    mtx = (Matrix *) modInst->unk10[modInst->unkB];
    camConvertMatrixList(mtx, model->unk4F);
}

void modelSetModelFlags(s32 flags) {
    D_800A2EC0_A3AC0 = flags;
}

s32 modelGetModelFlags(void) {
    return D_800A2EC0_A3AC0;
}

s32 makeModelGfx(Gfx **dList, ObjectModel_JFG *model, s32 flags, s32 disabledFlags, s32 firstLimb, s32 lastLimb,
                 s32 untextured) {
    s32 i;
    s32 j;
    s32 start;
    s32 end;
    s32 numVertices;
    s32 numTriangles;
    s32 verticesOffset;
    s32 facesOffset;
    s32 batchFlags;
    s32 texOffset;
    s32 prevTexOffset;
    u32 size;
    s32 texEnabled;
    s32 temp;
    s32 numStates;
    s8 slots[3];
    TextureHeader *tex;
    TextureHeader *prevTex;
    ModelBatch *batch;
    Triangle *triangles;
    ModelTextureState *state;
    Gfx *gfx;
    Gfx *src;

    batch = model->batches;
    texModelTextureLoad(1);
    if (flags & 4) {
        D_800A4E70_A5A70 = 1;
    }
    disabledFlags = ~disabledFlags;
    gfx = (Gfx *) D_800F6F58_B1798;
    prevTex = (TextureHeader *) -1;
    prevTexOffset = -1;
    if (firstLimb == 0 && untextured == 0) {
        modClearMatrixSlots();
        texDPInit(&gfx);
    } else if (untextured != 0) {
        modClearMatrixSlots();
        texDPInit(NULL);
        gDPPipeSync(gfx++);
        gSPSetGeometryMode(gfx++, G_FOG | G_ZBUFFER);
    }
    state = model->unk28;
    numStates = 0;
    i = 0;
    while (i < model->numberOfBatches) {
        temp = batch->matrixIndex[0];
        batchFlags = batch->flags;
        if (temp >= firstLimb && temp <= lastLimb && !(batch->flags & 0x400)) {
            verticesOffset = batch->verticesOffset;
            facesOffset = batch->facesOffset;
            numVertices = batch[1].verticesOffset - verticesOffset;
            numTriangles = batch[1].facesOffset - facesOffset;
            triangles = &model->unk20[facesOffset];
            temp = batch->textureIndex;
            if (temp == 0xFF || untextured != 0) {
                texOffset = 0;
                tex = NULL;
                texEnabled = FALSE;
            } else {
                texOffset = batch->texOffset << 14;
                tex = model->textures[temp].texture;
                texEnabled = TRUE;
            }
            batchFlags = (batchFlags | flags | D_800A2EC0_A3AC0) & disabledFlags;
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
                numStates++;
            }
            prevTex = tex;
            prevTexOffset = texOffset;
            texDPTextureX(&gfx, tex, batchFlags, texOffset);
            if (model->unk4E == 0) {
                gSPVertexJFG(gfx++, MODEL_DMA_ADDR(verticesOffset * sizeof(ModelVertex)), numVertices, 0);
            } else {
                modAssignMatrixSlots(&gfx, batch->matrixIndex, slots, model, i, 0);
                j = 0;
                start = 0;
                while (start < numVertices) {
                    gSPSelectMatrixDKR(gfx++, slots[j]);
                    if (j < 2) {
                        end = batch->vertexEnd[j];
                    } else {
                        end = numVertices;
                    }
                    gSPVertexSlotJFG(gfx++, MODEL_DMA_ADDR((verticesOffset + start) * sizeof(ModelVertex)), end - start,
                                     start);
                    start = end;
                    j++;
                }
            }
            gSPPolygon(gfx++, MODEL_DMA_ADDR(triangles), numTriangles, texEnabled);
        }
        i++;
        batch++;
    }
    gDPPipeSync(gfx++);
    gSPEndDisplayList(gfx++);
    size = gfx - (Gfx *) D_800F6F58_B1798;
    gfx = *dList = (Gfx *) mmAlloc2(size * sizeof(Gfx), COLOUR_TAG_RED);
    if (gfx != NULL) {
        src = (Gfx *) D_800F6F58_B1798;
        for (i = 0; (u32) i < size; i++) {
            gfx->words.w0 = src->words.w0;
            gfx->words.w1 = src->words.w1;
            gfx++;
            src++;
        }
    }
    texModelTextureLoad(0);
    D_800A4E70_A5A70 = 0;
    return numStates;
}

/**
 * Forget which limb matrices are loaded in the three matrix slots.
 */
void modClearMatrixSlots(void) {
    s32 i;

    for (i = 0; i < 3; i++) {
        D_800F6F48_B1788[i] = -1;
        D_800F6F4C_B178C[i] = 1000;
    }
}

/**
 * Pick a matrix slot for each limb used by a batch, loading the matrices that are not resident yet.
 * D_800F6F4C counts the batches until each resident matrix is needed again.
 */
void modAssignMatrixSlots(Gfx **dList, s8 *matrixIndex, s8 *slots, ObjectModel_JFG *model, s32 batchIndex, s32 matrices) {
    s32 i;
    s32 j;
    s32 k;
    s32 limb;
    s32 slot;
    s32 furthest;
    ModelBatch *batch;

    for (i = 0; i < 3; i++) {
        if (D_800F6F48_B1788[i] != -1) {
            limb = D_800F6F48_B1788[i];
            D_800F6F4C_B178C[i]--;
            if (D_800F6F4C_B178C[i] <= 0) {
                D_800F6F4C_B178C[i] = 1;
                for (j = batchIndex + 1; j < model->numberOfBatches; j++) {
                    batch = &model->batches[j];
                    if (limb == batch->matrixIndex[0] || limb == batch->matrixIndex[1] ||
                        limb == batch->matrixIndex[2]) {
                        j = model->numberOfBatches;
                    } else {
                        D_800F6F4C_B178C[i]++;
                    }
                }
            }
        }
    }

    for (k = 0; k < 3; k++) {
        slots[k] = -1;
        if (matrixIndex[k] != -1) {
            for (i = 0; i < 3; i++) {
                if (D_800F6F48_B1788[i] == matrixIndex[k]) {
                    slots[k] = i + 1;
                }
            }
            if (slots[k] == -1) {
                slot = -1;
                for (i = 0; i < 3 && slot == -1; i++) {
                    if (D_800F6F48_B1788[i] == -1) {
                        slot = i;
                    }
                }
                if (slot == -1) {
                    for (i = 0, furthest = 0; i < 3; i++) {
                        if (D_800F6F48_B1788[i] != matrixIndex[0] && D_800F6F48_B1788[i] != matrixIndex[1] &&
                            D_800F6F48_B1788[i] != matrixIndex[2] && furthest < D_800F6F4C_B178C[i]) {
                            furthest = D_800F6F4C_B178C[i];
                            slot = i;
                        }
                    }
                }
                D_800F6F48_B1788[slot] = matrixIndex[k];
                D_800F6F4C_B178C[slot] = 0;
                slots[k] = slot + 1;
                gSPMatrix((*dList)++, MODEL_DMA_ADDR((matrixIndex[k] << 6) + matrices), slots[k] | 0x80);
            }
        }
    }
}

/**
 * Build a standalone model from the batches of a range of limbs, baking in the current pose.
 * The result is centred on its average vertex, which becomes the position of the limb object.
 */
void modMakeLimbModel(Gfx **dList, Object *limbObj, Object *obj, s32 flags, s32 disabledFlags, s32 firstLimb,
                      s32 lastLimb) {
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    s32 numBatches;
    ModelBatch *batch;
    Gfx *gfx;
    SeveredLimbData *limb;
    ModelVertex *dstVtx;
    Triangle *dstTri;
    TextureHeader *prevTex;
    ModelTextureState *state;
    s32 prevTexOffset;
    s32 k;
    s32 i;
    s32 temp;
    s32 facesOffset;
    s32 index;
    TextureHeader *tex;
    s32 batchFlags;
    s32 texOffset;
    s32 pad2;
    s32 texEnabled;
    Triangle *triStart;
    ModelVertex *vtxStart;
    Triangle *tri;
    ModelVertex *vtx;
    Gfx *src;
    f32 fx;
    f32 fy;
    f32 fz;
    s32 x;
    s32 y;
    s32 z;
    f32 avgX;
    f32 avgY;
    f32 avgZ;
    u32 size;
    s32 pad;
    s32 numVertices;

    // Segment 0x3A is the signed index of the active model instance.
    modInst = ((ModelInstance_JFG **) obj->sprites)[((s8 *) obj->segment.pad3A)[0]];
    model = modInst->objModel;
    numBatches = model->numberOfBatches;
    batch = model->batches;
    gfx = (Gfx *) D_800F6F58_B1798;
    limb = (SeveredLimbData *) limbObj->racer;
    dstVtx = limb->vertices;
    dstTri = limb->triangles;
    prevTex = (TextureHeader *) -1;
    state = model->unk28;
    prevTexOffset = -1;
    batchFlags = 0;
    vtxStart = dstVtx;
    triStart = dstTri;
    numVertices = 0;
    disabledFlags = ~disabledFlags;
    texDPInit(&gfx);
    while (numBatches--) {
        temp = batch->matrixIndex[0];
        if (temp >= firstLimb && temp <= lastLimb && !(batch->flags & 0x400)) {
            temp = batch->textureIndex;
            if (temp == 0xFF) {
                texOffset = 0;
                tex = NULL;
                texEnabled = FALSE;
            } else {
                texOffset = batch->texOffset << 14;
                tex = model->textures[temp].texture;
                texEnabled = TRUE;
            }
            batchFlags = (batchFlags | flags | D_800A2EC0_A3AC0) & disabledFlags;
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
            tri = &model->unk20[facesOffset];
            for (k = 0; k < batch[1].facesOffset - facesOffset; k++) {
                x = 0;
                y = 0;
                z = 0;
                for (i = 0; i < 3; i++) {
                    index = tri->verticesArray[i + 1] + batch->verticesOffset;
                    vtx = &modInst->unk4[index];
                    if (tri->verticesArray[i + 1] < batch->vertexEnd[0]) {
                        index = batch->matrixIndex[0];
                    } else if (tri->verticesArray[i + 1] < batch->vertexEnd[1]) {
                        index = batch->matrixIndex[1];
                    } else {
                        index = batch->matrixIndex[2];
                    }
                    mathMtxXFMF((f32 (*)[4]) &modInst->unk10[modInst->unkB][index * 16], vtx->x, vtx->y, vtx->z, &fx,
                                &fy, &fz);
                    x += fx;
                    y += fy;
                    z += fz;
                    dstVtx->x = fx;
                    dstVtx->y = fy;
                    dstVtx->z = fz;
                    dstVtx->r = vtx->r;
                    dstVtx->g = vtx->g;
                    dstVtx->b = vtx->b;
                    dstVtx->a = vtx->a;
                    dstVtx++;
                }
                dstTri->flags = BACKFACE_DRAW;
                dstTri->vi0 = numVertices;
                dstTri->vi1 = numVertices + 1;
                dstTri->vi2 = numVertices + 2;
                numVertices += 3;
                dstTri->uv0.u = tri->uv0.u;
                dstTri->uv0.v = tri->uv0.v;
                dstTri->uv1.u = tri->uv1.u;
                dstTri->uv1.v = tri->uv1.v;
                dstTri->uv2.u = tri->uv2.u;
                dstTri->uv2.v = tri->uv2.v;
                tri++;
                dstTri++;
                if (numVertices == 24) {
                    gSPVertexJFG(gfx++, MODEL_DMA_ADDR(vtxStart), 24, 0);
                    i = 8;
                    while (i--) {
                        gSPPolygon(gfx++, MODEL_DMA_ADDR(triStart), 1, texEnabled);
                        triStart++;
                    }
                    vtxStart = dstVtx;
                    numVertices = 0;
                }
            }
            if (numVertices != 0) {
                gSPVertexJFG(gfx++, MODEL_DMA_ADDR(vtxStart), numVertices, 0);
                i = numVertices / 3;
                while (i--) {
                    gSPPolygon(gfx++, MODEL_DMA_ADDR(triStart), 1, texEnabled);
                    triStart++;
                }
                vtxStart = dstVtx;
                numVertices = 0;
            }
        }
        batch++;
    }
    gDPPipeSync(gfx++);
    gSPEndDisplayList(gfx++);
    size = gfx - (Gfx *) D_800F6F58_B1798;
    gfx = *dList = (Gfx *) mmAlloc2(size * sizeof(Gfx), COLOUR_TAG_RED);
    if (gfx != NULL) {
        src = (Gfx *) D_800F6F58_B1798;
        while (size--) {
            gfx->words.w0 = src->words.w0;
            gfx->words.w1 = src->words.w1;
            gfx++;
            src++;
        }
    }

    numVertices = dstVtx - limb->vertices;
    dstVtx = limb->vertices;
    avgX = 0.0f;
    avgY = 0.0f;
    avgZ = 0.0f;
    i = numVertices;
    while (i--) {
        avgX += dstVtx->x;
        avgY += dstVtx->y;
        avgZ += dstVtx->z;
        dstVtx++;
    }
    avgX /= numVertices;
    avgY /= numVertices;
    avgZ /= numVertices;
    dstVtx = limb->vertices;
    i = numVertices;
    while (i--) {
        dstVtx->x -= avgX;
        dstVtx->y -= avgY;
        dstVtx->z -= avgZ;
        dstVtx++;
    }
    limbObj->segment.trans.x_position = avgX;
    limbObj->segment.trans.y_position = avgY;
    limbObj->segment.trans.z_position = avgZ;
}

s16 *modLoadAnimEvents(s16 animId) {
    s32 i;
    s32 slot;
    s32 start;
    s32 size;
    s16 *events;

    slot = -1;
    for (i = 0; i < D_800F6F44_B1784; i++) {
        if (animId == D_800F6F3C_B177C[ASSETCACHE_ID(i)]) {
            events = (s16 *) D_800F6F3C_B177C[ASSETCACHE_PTR(i)];
            (*events)++;
            return events;
        }
        if (D_800F6F3C_B177C[ASSETCACHE_ID(i)] == -1) {
            slot = i;
        }
    }
    if (slot == -1) {
        slot = D_800F6F44_B1784;
        if (slot >= 32) {
            return NULL;
        }
        D_800F6F44_B1784++;
    }
    piRomLoadSection(0x43, D_800F6F34_B1774, (animId & ~1) << 2, 0x10);
    start = D_800F6F34_B1774[(animId & 1) + 0];
    size = D_800F6F34_B1774[(animId & 1) + 1] - start;
    events = (s16 *) mmAlloc2(size, COLOUR_TAG_GREEN);
    if (events == NULL) {
        return NULL;
    }
    piRomLoadSection(0x44, events, start, size);
    *events = 1;
    D_800F6F3C_B177C[ASSETCACHE_ID(slot)] = animId;
    D_800F6F3C_B177C[ASSETCACHE_PTR(slot)] = (s32) events;
    return events;
}

void modFreeAnimEvents(s16 *events) {
    s32 i;
    s32 slot;

    if (events != NULL) {
        (*events)--;
        if (*events <= 0) {
            slot = -1;
            for (i = 0; i < D_800F6F44_B1784; i++) {
                if (events == (s16 *) D_800F6F3C_B177C[ASSETCACHE_PTR(i)]) {
                    slot = i;
                }
            }
            if (slot != -1) {
                mmFree(events);
                D_800F6F3C_B177C[ASSETCACHE_ID(slot)] = -1;
                D_800F6F3C_B177C[ASSETCACHE_PTR(slot)] = -1;
            }
        }
    }
}

/**
 * Lend out the display list build buffer. size is its capacity in commands.
 */
s32 *modGetMakeBuffer(s32 *size) {
    *size = 0x400;
    return D_800F6F58_B1798;
}

void modSetTextureFrame(ModelInstance_JFG *modInst, s32 textureIndex, s32 frame) {
    s32 i;
    s32 index;
    s16 *offsets;
    ObjectModel_JFG *model;
    ModelTextureState *state;
    TextureHeader *tex;

    model = modInst->objModel;
    state = modInst->unk74;
    offsets = modInst->unk78[modInst->unkB];
    for (i = 0; i < model->unk2C; i++) {
        index = state->unk4 & 0xFF;
        tex = model->textures[index].texture;
        if (index == textureIndex) {
            state->unk0 = frame;
        }
        *offsets++ = (state->unk0 >> 8) * tex->textureSize;
        if (state->unk2 >= 0) {
            *offsets++ = (state->unk2 >> 8) * tex->textureSize;
        }
        state++;
    }
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
/**
 * Free the textures of every cached model whose id is not in the -1 terminated keepIds.
 */
void modSuspendModelTextures(s16 *keepIds) {
    s32 i;
    s32 j;
    s32 keep;
    ObjectModel_JFG *model;
    SuspendedTexture *entry;

    D_800A2ECC_A3ACC = 0;
    D_800A2EC8_A3AC8 = (SuspendedTexture *) mmAlloc(125 * sizeof(SuspendedTexture), COLOUR_TAG_GREEN);
    entry = D_800A2EC8_A3AC8;
    for (i = 0; i < gModelCacheCount && D_800A2ECC_A3ACC < 125; i++) {
        if (gModelCache[ASSETCACHE_ID(i)] != -1) {
            model = (ObjectModel_JFG *) gModelCache[ASSETCACHE_PTR(i)];
            keep = FALSE;
            for (j = 0; keepIds[j] != -1 && !keep; j++) {
                if (keepIds[j] == gModelCache[ASSETCACHE_ID(i)]) {
                    keep = TRUE;
                }
            }
            if (!keep) {
                for (j = 0; j < model->numberOfTextures && D_800A2ECC_A3ACC < 125; j++) {
                    entry->texture = model->textures[j].texture;
                    entry->textureId = texGetTextureNum(model->textures[j].texture);
                    texFreeTexture(model->textures[j].texture);
                    entry++;
                    D_800A2ECC_A3ACC++;
                }
            }
        }
    }
}

/**
 * Reload the suspended textures at their original addresses.
 */
void modResumeModelTextures(void) {
    s32 i;
    SuspendedTexture *entry;

    if (D_800A2EC8_A3AC8 != NULL) {
        entry = D_800A2EC8_A3AC8;
        for (i = 0; i < D_800A2ECC_A3ACC; i++) {
            if (entry->texture != NULL) {
                texLoadTextureAddr(entry->textureId, entry->texture);
            }
            entry++;
        }
        mmFree(D_800A2EC8_A3AC8);
        D_800A2ECC_A3ACC = 0;
    }
}
#endif
