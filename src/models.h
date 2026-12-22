#ifndef _MODELS_H_
#define _MODELS_H_

#include "common.h"
#include "types.h"

extern s32 *gObjectModelTable;
extern s32 *gModelCache; // Size: 0x230 in kiosk, 0x2A8 in other versions
extern s32 *D_800F6F18_B1758;
extern s32 gModelCacheCount;
extern s32 gNumModelIDs;
extern s32 D_800F6F24_B1764;
extern s32 *D_800F6F28_B1768;
extern s32 *D_800F6F2C_B176C;
extern s32 *D_800F6F30_B1770;
extern s32 *D_800F6F34_B1774;
extern s32 *D_800F6F38_B1778;
extern s32 *D_800F6F3C_B177C;
extern s32 D_800F6F40_B1780;
extern s32 D_800F6F54_B1794;
extern s32 *D_800F6F58_B1798;
extern s32 D_800A2EC0_A3AC0;
extern s16 D_800A2EC4_A3AC4[];

typedef struct {
    u8 pad0[0x12];
    s16 unk12;
    u8 pad14[6];
    u16 *unk1C;
} struct_8003BED0_arg0;

typedef struct {
    struct_8003BED0_arg0 *unk0;
    u16 *unk4;
    u8 pad8[2];
    u8 unkA;
    u8 unkB;
    s32 unkC;
} struct_8003BED0_alloc;

/* Size: 8 bytes */
typedef struct ModelTexture {
    /* 0x00 */ TextureHeader *texture; // Filled in at load time.
    /* 0x04 */ u8 pad4[2];
    /* 0x06 */ s16 textureId;
} ModelTexture;

/* Size: 0xA bytes */
typedef struct ModelVertex {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ u8 r;
    /* 0x07 */ u8 g;
    /* 0x08 */ u8 b;
    /* 0x09 */ u8 a;
} ModelVertex;

/* Size: 0x10 bytes */
typedef struct ModelBatch {
    /* 0x00 */ u8 textureIndex; // 0xFF = no texture
    /* 0x01 */ s8 matrixIndex[3]; // Limb matrices used by the batch, -1 = unused
    /* 0x04 */ s8 vertexEnd[2]; // Vertices below vertexEnd[n] use matrixIndex[n], the rest use matrixIndex[2]
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA;
    /* 0x0B */ u8 texOffset;
    /* 0x0C */ s32 flags;
} ModelBatch;

/* Size: 8 bytes. Animated texture state, copied per instance. */
typedef struct ModelTextureState {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s32 unk4;
} ModelTextureState;

/* Size: 4 bytes */
typedef struct ModelPoint {
    /* 0x00 */ u16 vertexIndex;
    /* 0x02 */ u16 matrixIndex;
} ModelPoint;

/* Size: 0xC bytes */
typedef struct ModelSphere {
    /* 0x00 */ u16 vertexIndex;
    /* 0x02 */ s8 matrixIndex;
    /* 0x03 */ u8 pad3[9];
} ModelSphere;

/* Size: 0x10 bytes */
typedef struct ModelLimb {
    /* 0x00 */ u8 pad0[2];
    /* 0x02 */ s8 unk2[2];
    /* 0x04 */ u8 pad4[0xC];
} ModelLimb;

/* Header in front of the animation data */
typedef struct ModelAnim {
    /* 0x00 */ s8 references;
    /* 0x01 */ s8 unk1;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ u8 unk8[1];
} ModelAnim;

typedef struct ObjectModel_JFG {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u8 numberOfTextures;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ s16 numberOfVertices;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 numberOfBatches;
    /* 0x18 */ ModelTexture *textures;
    /* 0x1C */ ModelVertex *vertices;
    /* 0x20 */ Triangle *unk20;
    /* 0x24 */ ModelBatch *batches;
    /* 0x28 */ ModelTextureState *unk28;
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ ModelPoint *unk30;
    /* 0x34 */ ModelSphere *unk34;
    /* 0x38 */ ModelSphere *unk38;
    /* 0x3C */ u16 unk3C[6];
    /* 0x48 */ u8 pad48[0x4C - 0x48];
    /* 0x4C */ s16 references;
    /* 0x4E */ s8 unk4E;
    /* 0x4F */ s8 unk4F;
    /* 0x50 */ s8 **unk50;
    /* 0x54 */ ModelLimb *unk54;
    /* 0x58 */ s8 *unk58;
    /* 0x5C */ s16 *unk5C;
    /* 0x60 */ void *unk60;
    /* 0x64 */ u8 unk64;
    /* 0x65 */ u8 pad65[0x68 - 0x65];
    /* 0x68 */ void *unk68;
    /* 0x6C */ void *unk6C;
    /* 0x70 */ void *unk70;
    /* 0x74 */ Gfx *unk74;
    /* 0x78 */ Gfx *unk78;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ u8 *unk80;
    /* 0x84 */ Gfx **unk84;
} ObjectModel_JFG;

typedef struct ModInst_UnkC {
    u8 pad;
} ModInst_UnkC;

/* Size: 0x98 bytes */
typedef struct ModelInstance_JFG {
    /* 0x00 */ ObjectModel_JFG *objModel;
    /* 0x04 */ ModelVertex *unk4;
    /* 0x08 */ s8 unk8[2];
    /* 0x0A */ s8 unkA;
    /* 0x0B */ s8 unkB;
    /* 0x0C */ ModInst_UnkC *unkC;
    /* 0x10 */ f32 *unk10[2]; // Two buffers of flat 4x4 matrices, unkB selects one
    /* 0x18 */ ModelVertex *unk18[2];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u16 unk24[2];
    /* 0x28 */ f32 unk28[2];
    /* 0x30 */ f32 unk30[2];
    /* 0x38 */ f32 unk38[2];
    /* 0x40 */ f32 unk40[2];
    /* 0x48 */ s8 *unk48[2];
    /* 0x50 */ s8 *unk50[2];
    /* 0x58 */ s16 unk58[2];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ u8 *unk60[2];
    /* 0x68 */ Vec3f *unk68;
    /* 0x6C */ Vec3f *unk6C;
    /* 0x70 */ Vec3f *unk70;
    /* 0x74 */ ModelTextureState *unk74;
    /* 0x78 */ s16 *unk78[2]; // 40 entries each
    /* 0x80 */ s8 *unk80[2];
    /* 0x88 */ s16 unk88[2];
    /* 0x8C */ u16 unk8C[6];
} ModelInstance_JFG;

/* Size: 8 bytes */
typedef struct SuspendedTexture {
    /* 0x00 */ s32 textureId;
    /* 0x04 */ TextureHeader *texture;
} SuspendedTexture;

/* Object data of a severed limb */
typedef struct SeveredLimbData {
    /* 0x00 */ Object *unk0;
    /* 0x04 */ ModelVertex *vertices;
    /* 0x08 */ Triangle *triangles;
} SeveredLimbData;

extern s8 D_800F6F48_B1788[3];
extern s16 D_800F6F4C_B178C[3];
extern s32 D_800F6F44_B1784;
extern SuspendedTexture *D_800A2EC8_A3AC8;
extern s16 D_800A2ECC_A3ACC;

void modFreeObjectModel(ObjectModel_JFG *mdl);
void modFreeModel(ModelInstance_JFG *modInst);

void modCopyHalfwords(u16 *src, u16 *dest, s32 len);
void *modCreateSimpleInstance(struct_8003BED0_arg0 *arg0);
void modFreeAnim(s8 *arg0);
void texFreeTexture(TextureHeader *tex);

ModelInstance_JFG *modLoadModel(s32 modelId, s32 flags);
void modSetIdentityMatrices(s32 count, Matrix *mtx);
ModelInstance_JFG *modCreateModelInstance(ObjectModel_JFG *model, s32 flags);
s32 modLoadModelAnims(ObjectModel_JFG *model, s32 modelId);
void modResetInstanceAnim(ModelInstance_JFG *modInst);
s8 *modLoadLimbChannelMap(s32 modelId);
s8 *modLoadAnim(s16 animId);
void modGenAnimMatrices(ModelInstance_JFG *modInst, ObjectModel_JFG *model, Object *obj, f32 scaleY, f32 offsetY);
void modelSetModelFlags(s32 flags);
s32 modelGetModelFlags(void);
s32 makeModelGfx(Gfx **dList, ObjectModel_JFG *model, s32 flags, s32 disabledFlags, s32 firstLimb, s32 lastLimb, s32 untextured);
void modClearMatrixSlots(void);
void modAssignMatrixSlots(Gfx **dList, s8 *matrixIndex, s8 *slots, ObjectModel_JFG *model, s32 batchIndex, s32 matrices);
void modMakeLimbModel(Gfx **dList, Object *limbObj, Object *obj, s32 flags, s32 disabledFlags, s32 firstLimb, s32 lastLimb);
s16 *modLoadAnimEvents(s16 animId);
void modFreeAnimEvents(s16 *events);
s32 *modGetMakeBuffer(s32 *size);
void modSetTextureFrame(ModelInstance_JFG *modInst, s32 textureIndex, s32 frame);
void modSuspendModelTextures(s16 *keepIds);
void modResumeModelTextures(void);

#endif
