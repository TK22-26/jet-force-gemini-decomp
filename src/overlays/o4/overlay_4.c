// RunLink resolves these imports on load. Keep the original header prototypes.
#define cloneDoneMsgQueue rl_cloneDoneMsgQueue
#define cloneTaskActive rl_cloneTaskActive
#define rcpFast3d rl_rcpFast3d
#define osRecvMesg rl_osRecvMesg
#define mmFree rl_mmFree
#define mmAlloc rl_mmAlloc
#define modFreeModel rl_modFreeModel
#define makeModelGfx rl_makeModelGfx
#define levelGetLevel rl_levelGetLevel
#define sqrtf rl_sqrtf
#define dAngle rl_dAngle
#define matrixID rl_matrixID
#define matrix_XYZ_YPR rl_matrix_XYZ_YPR
#define mathMtxCatF rl_mathMtxCatF
#define mathMtxXFMF rl_mathMtxXFMF
#define mathMtxF2L rl_mathMtxF2L
#define mathOneFloatPY rl_mathOneFloatPY
#define diRcpTrace rl_diRcpTrace
#define segSetBase rl_segSetBase
#define rcpInitDpNoSize rl_rcpInitDpNoSize
#define NullTextureOffsets rl_NullTextureOffsets

#include "common.h"
#include "diRcpTrace.h"
#include "f3ddkr.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "memory.h"
#include "models.h"
#include "rcpFast3d.h"

#define CLONE_TEXTURE_SIZE 64
#define CLONE_MAX_LIGHTS 4
#define CLONE_MAX_TASKS 15
#define CLONE_BASE_SCALE 0.05f

/* Drawing task type for a clone image. See rcpFast3d. */
#define RCP_TASK_CLONE 3

typedef enum CloneState {
    CLONE_STATE_IDLE,
    CLONE_STATE_DRAW,
    CLONE_STATE_REDRAW
} CloneState;

typedef enum CloneScaleMode {
    CLONE_SCALE_HEADER,
    CLONE_SCALE_SPHERES,
    CLONE_SCALE_FIXED
} CloneScaleMode;

/* The texture header in front of the generated image. Size: 0x20 bytes. */
typedef struct CloneTexture {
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
} CloneTexture;

/* Size: 0x20 bytes */
typedef struct CloneLight {
    /* 0x00 */ Vec3f direction;
    /* 0x0C */ u8 padC[0x9];
    /* 0x15 */ u8 intensity;
    /* 0x16 */ u8 pad16[0xA];
} CloneLight;

typedef struct CloneLighting {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ s16 numLights;
    /* 0x10 */ CloneLight lights[1]; // The first entry is the ambient light.
} CloneLighting;

/* Flattens the model along the direction of one light. Size: 0x48 bytes. */
typedef struct CloneProjection {
    /* 0x00 */ MatrixStorage mtx;
    /* 0x40 */ CloneLight *light;
    /* 0x44 */ s32 intensity;
} CloneProjection;

/* The first two angles of a Vec3s. Size: 4 bytes. */
typedef struct CloneAngle {
    /* 0x00 */ s16 yaw;
    /* 0x02 */ s16 pitch;
} CloneAngle;

/* A shadow that draws the model's silhouette into its own texture. */
typedef struct CloneShadow {
    /* 0x00 */ f32 scale;
    /* 0x04 */ CloneTexture *texture;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 flags;
    /* 0x0D */ u8 maxShadows;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 numShadows;
    /* 0x10 */ u8 pad10[0xC];
    /* 0x1C */ struct CloneShadow *clone; // Set on the object's own shadow.
    /* 0x20 */ u8 *pixels;                // IA8, 64x64. The texture header is just before it.
    /* 0x24 */ void *allocation;
    /* 0x28 */ Gfx *dlBegin;
    /* 0x2C */ Mtx *matrices;
    /* 0x30 */ Gfx *dlEnd;
    /* 0x34 */ Gfx *modelGfx;
    /* 0x38 */ Gfx *childGfx[10];
    /* 0x60 */ ModelInstance_JFG *model;
    /* 0x64 */ ModelInstance_JFG *shadowModel;
    /* 0x68 */ ModelInstance_JFG *unk68;
    /* 0x6C */ Matrix mtx;
    /* 0xAC */ f32 fixedScale;
    /* 0xB0 */ f32 diameter;
    /* 0xB4 */ CloneAngle angle;
    /* 0xB8 */ u8 numChildren;
    /* 0xB9 */ u8 state;
    /* 0xBA */ u8 scaleMode;
} CloneShadow;

typedef struct CloneObjectHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 numModels;
    /* 0x20 */ s8 numChildren;
    /* 0x21 */ u8 pad21[0x5C - 0x21];
    /* 0x5C */ f32 cloneScale;
    /* 0x60 */ s8 shadowModelIndex; // -1 to use the visible model.
} CloneObjectHeader;

struct CloneObject;

typedef struct CloneChildren {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ struct CloneObject *object;
} CloneChildren;

/* View of Object with the fields used by the clone shadows. */
typedef struct CloneObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x3A - 0x18];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[0x40 - 0x3B];
    /* 0x40 */ CloneObjectHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[0x50 - 0x4A];
    /* 0x50 */ CloneShadow *shadow;
    /* 0x54 */ CloneLighting *lighting;
    /* 0x58 */ u8 pad58[0x60 - 0x58];
    /* 0x60 */ CloneChildren *children;
    /* 0x64 */ u8 pad64[0x68 - 0x64];
    /* 0x68 */ void *data;
    /* 0x6C */ ModelInstance_JFG **modelInstances;
    /* 0x70 */ u8 pad70[0x8C - 0x70];
    /* 0x8C */ s32 childModelIndex;
} CloneObject;

/* View of LevelHeader with the direction of the level's main light. */
typedef struct CloneLevel {
    /* 0x00 */ u8 pad0[0xD4];
    /* 0xD4 */ s16 lightYaw;
    /* 0xD6 */ s16 lightPitch;
    /* 0xD8 */ u8 padD8[0xDE - 0xD8];
    /* 0xDE */ u8 lightIntensity;
} CloneLevel;

/* The image, its header and room to align them. */
#define CLONE_ALLOC_SIZE (CLONE_TEXTURE_SIZE * CLONE_TEXTURE_SIZE + 0xB4)

Gfx gCloneTextureCommands[] = {
    gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 0),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0),
    gsDPLoadSync(),
    gsDPLoadBlock(G_TX_LOADTILE, 0, 0, 2047, 256),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_IA, G_IM_SIZ_8b, 8, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP,
                G_TX_NOMASK, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, (CLONE_TEXTURE_SIZE - 1) << G_TEXTURE_IMAGE_FRAC,
                    (CLONE_TEXTURE_SIZE - 1) << G_TEXTURE_IMAGE_FRAC),
};

/* Fits the image to the screen. */
Matrix gCloneScreenMtx = {
    { 1.0f / 32.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f / 32.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, -1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};

/* Looks straight down. */
Matrix gCloneViewMtx = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, -1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};

Vp gCloneViewport = { { { 128, 128, 1023, 0 }, { 128, 128, 0, 0 } } };

s8 gCloneCount = 0;

CloneProjection gCloneProjections[CLONE_MAX_LIGHTS];
CloneShadow *gCloneQueue[CLONE_MAX_TASKS];

extern OSMesgQueue cloneDoneMsgQueue;
extern s32 NullTextureOffsets[];

s16 dAngle(s16 arg0, s16 arg1, f32 arg2);
// The compiled code sign-extends the angle, unlike the u16 prototype in math.h.
extern s16 rl_Arctanf(f32 x, f32 z);
s32 rcpFast3d(Gfx *dlBegin, Gfx *dlEnd, s32 taskType, void *framebuffer);
void rcpInitDpNoSize(Gfx **dList);

void cloneQueueShadowTask(CloneObject *obj, CloneProjection **projections, s32 count);
void cloneMakeLightProjection(CloneAngle *angle, s32 intensity, CloneProjection *projection);
s32 cloneAllocShadowBuffers(CloneObject *obj, CloneShadow *clone);
void cloneMakeShadowModelGfx(CloneObject *obj, CloneShadow *clone, s32 flags, s32 disabledFlags);
void cloneBlurShadowTexture(CloneShadow *clone);

s32 cloneSetupShadow(CloneObject *obj) {
    ObjectModel_JFG *objModel;
    CloneShadow *clone;
    CloneTexture *texture;

    clone = obj->shadow->clone;
    if (!cloneAllocShadowBuffers(obj, clone)) {
        return FALSE;
    }
    clone->fixedScale = 1.0f;
    clone->model = obj->modelInstances[obj->modelIndex];
    if (obj->header->shadowModelIndex >= 0) {
        clone->shadowModel = obj->modelInstances[obj->header->shadowModelIndex];
    } else {
        clone->shadowModel = clone->model;
    }
    objModel = clone->model->objModel;
    if (objModel->unk2F) {
        clone->scaleMode = CLONE_SCALE_SPHERES;
    }
    cloneMakeShadowModelGfx(obj, clone, 0x400, 0xB);
    texture = (CloneTexture *) (clone->pixels - sizeof(CloneTexture));
    texture->width = CLONE_TEXTURE_SIZE;
    texture->height = CLONE_TEXTURE_SIZE;
    texture->format = 5;
    texture->posX = 0;
    texture->posY = 0;
    texture->cpuTextureId = 0;
    texture->flags = 0;
    texture->numberOfInstances = 1;
    texture->numberOfCommands = sizeof(gCloneTextureCommands);
    texture->cmd = gCloneTextureCommands;
    texture->unk10 = 0;
    texture->numOfTextures = 0;
    texture->frameAdvanceDelay = 0;
    texture->textureSize = CLONE_TEXTURE_SIZE * CLONE_TEXTURE_SIZE;
    texture->unk18 = 0;
    texture->unk19 = 0;
    texture->unk1A = 0;
    texture->unk1B = 0;
    texture->unk1C = 2;
    texture->isCompressed = FALSE;
    texture->unk1E = 2;
    texture->unk1F = 0;
    clone->texture = texture;
    clone->scale = obj->shadow->scale;
    clone->flags = obj->shadow->flags | 0x20;
    clone->maxShadows = obj->shadow->maxShadows;
    clone->unkE = obj->shadow->unkE;
    clone->numShadows = 0;
    clone->unk8 = 0;
    clone->unkA = 0;
    return TRUE;
}

/* Draws the queued images. Each one is blurred while the next is being drawn. */
void cloneTasksQueueAndWait(void) {
    CloneShadow *clone;
    CloneShadow *previous;
    OSMesg mesg;
    s32 i;

    mesg = NULL;
    for (i = 0; i < gCloneCount; i++) {
        clone = gCloneQueue[i];
        if (i > 0) {
            previous = gCloneQueue[i - 1];
        } else {
            previous = NULL;
        }
        if (clone->state != CLONE_STATE_IDLE) {
            rcpFast3d(clone->dlBegin, clone->dlEnd, RCP_TASK_CLONE, clone->pixels);
            clone->state = CLONE_STATE_IDLE;
            if (previous != NULL) {
                cloneBlurShadowTexture(previous);
            }
            osRecvMesg(&cloneDoneMsgQueue, &mesg, OS_MESG_BLOCK);
        }
    }
    cloneBlurShadowTexture(clone);
    gCloneCount = 0;
}

void cloneDelete(CloneShadow *clone) {
    s32 i;

    mmFree(clone->allocation);
    mmFree(clone->dlBegin);
    mmFree(clone->matrices);
    if (clone->modelGfx != NULL) {
        mmFree(clone->modelGfx);
    }
    if (clone->unk68 != NULL) {
        modFreeModel(clone->unk68);
    }
    for (i = 0; i < clone->numChildren; i++) {
        mmFree(clone->childGfx[i]);
    }
}

s32 cloneShadowCreate(CloneObject *obj, s32 useLights, f32 updateRate) {
    CloneLevel *level;
    CloneShadow *clone;
    ObjectModel_JFG *objModel;
    ModelInstance_JFG *model;
    CloneProjection *projections[CLONE_MAX_LIGHTS * 2];
    CloneProjection *swap;
    CloneLight *light;
    ObjectTransform trans;
    MatrixStorage mtx;
    CloneLighting *lighting;
    CloneProjection *projection;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;
    Vec3f *pos;
    f32 maxX;
    f32 minZ;
    f32 maxZ;
    f32 scale;
    f32 dirX;
    f32 dirY;
    f32 dirZ;
    s32 count;
    s16 yaw;
    s16 pitch;
    CloneAngle angle;
    s32 intensity;

    clone = obj->shadow->clone;
    model = clone->model;
    if (model->unkA != 0) {
        if (clone->dlEnd == NULL) {
            return FALSE;
        }
        clone->state = CLONE_STATE_REDRAW;
        cloneTaskActive = TRUE;
        gCloneQueue[gCloneCount++] = clone;
        return TRUE;
    }
    objModel = model->objModel;
    level = (CloneLevel *) levelGetLevel();
    count = 0;
    if (useLights) {
        lighting = obj->lighting;
        if (lighting != NULL && lighting->numLights >= 2) {
            for (i = 1; i < lighting->numLights; i++) {
                gCloneProjections[count].light = &lighting->lights[i];
                count++;
            }
            for (i = 0; i < count; i++) {
                projections[i] = &gCloneProjections[i];
            }
            // Brightest first.
            for (i = count - 1; i > 0; i--) {
                for (j = 0; j < i; j++) {
                    if (projections[j]->light->intensity < projections[j + 1]->light->intensity) {
                        swap = projections[j];
                        projections[j] = projections[j + 1];
                        projections[j + 1] = swap;
                    }
                }
            }
            if (clone->maxShadows < count) {
                count = clone->maxShadows;
            }
            if (count) {
                light = projections[0]->light;
                dirX = light->direction.x;
                dirZ = light->direction.z;
                dirY = light->direction.y;
                yaw = rl_Arctanf(-dirX, -dirZ);
                pitch = rl_Arctanf(dirY, sqrtf((dirX * dirX) + (dirZ * dirZ)));
                if (light->intensity < level->lightIntensity) {
                    // Turn towards a dim light gradually.
                    dirZ = (1.0f / level->lightIntensity) * light->intensity;
                    angle.yaw = dAngle(level->lightYaw, yaw, dirZ);
                    angle.pitch = dAngle(level->lightPitch, pitch, dirZ);
                    angle.yaw = dAngle(angle.yaw, clone->angle.yaw, dirZ);
                    angle.pitch = dAngle(angle.pitch, clone->angle.pitch, dirZ);
                    clone->angle.yaw = angle.yaw;
                    clone->angle.pitch = angle.pitch;
                    intensity = level->lightIntensity;
                } else {
                    angle.yaw = yaw;
                    angle.pitch = pitch;
                    clone->angle.yaw = *(s16 *) &angle.yaw;
                    clone->angle.pitch = *(s16 *) &angle.pitch;
                    intensity = light->intensity;
                }
                cloneMakeLightProjection(&angle, intensity, projections[0]);
                for (i = 1; i < count; i++) {
                    light = projections[i]->light;
                    dirX = light->direction.x;
                    dirZ = light->direction.z;
                    dirY = light->direction.y;
                    angle.yaw = rl_Arctanf(-dirX, -dirZ);
                    angle.pitch = rl_Arctanf(dirY, sqrtf((dirX * dirX) + (dirZ * dirZ)));
                    intensity = light->intensity;
                    cloneMakeLightProjection(&angle, intensity, projections[i]);
                }
            }
        } else if (level->lightIntensity > 0) {
            angle.yaw = level->lightYaw;
            angle.pitch = level->lightPitch;
            clone->angle.yaw = angle.yaw;
            clone->angle.pitch = angle.pitch;
            count = 1;
            intensity = level->lightIntensity;
            projection = gCloneProjections;
            projections[0] = projection;
            cloneMakeLightProjection(&angle, intensity, projection);
        }
    } else if (level->lightIntensity > 0) {
        // Straight down.
        projections[count] = &gCloneProjections[count];
        gCloneProjections[count].intensity = level->lightIntensity;
        count++;
        projection = projections[0];
        matrixID(&projection->mtx);
        projection->mtx.values[1][1] = 0.0f;
    } else {
        return FALSE;
    }
    trans.position.x = -obj->trans.position.x;
    trans.position.y = -obj->trans.position.y;
    trans.position.z = -obj->trans.position.z;
    trans.rotation.z_rotation = 0;
    trans.rotation.x_rotation = 0;
    trans.rotation.y_rotation = 0;
    matrix_XYZ_YPR(&trans, clone->mtx);
    if (clone->scaleMode == CLONE_SCALE_HEADER) {
        scale = obj->header->cloneScale * obj->trans.scale;
    } else if (clone->scaleMode == CLONE_SCALE_SPHERES) {
        dirZ = 32000.0f;
        maxX = -32000.0f;
        minZ = 32000.0f;
        maxZ = -32000.0f;
        for (j = 0; j < count; j++) {
            mathMtxCatF(clone->mtx, projections[j]->mtx.values, mtx.values);
            for (i = 0; i < objModel->unk2F; i++) {
                pos = &model->unk70[i];
                dirX = ((f32 *) &objModel->unk38[i])[2] * obj->trans.scale;
                mathMtxXFMF(mtx.values, pos->x, pos->y, pos->z, &x, &y, &z);
                if (maxX < x + dirX) {
                    maxX = x + dirX;
                }
                if (x - dirX < dirZ) {
                    dirZ = x - dirX;
                }
                if (maxZ < z + dirX) {
                    maxZ = z + dirX;
                }
                if (z - dirX < minZ) {
                    minZ = z - dirX;
                }
            }
        }
        if (dirZ < 0.0f) {
            dirZ = -dirZ;
        }
        if (minZ < 0.0f) {
            minZ = -minZ;
        }
        if (maxX < dirZ) {
            maxX = dirZ;
        }
        if (maxZ < minZ) {
            maxZ = minZ;
        }
        if (maxZ < maxX) {
            dirX = maxX + 10.0f;
        } else {
            dirX = maxZ + 10.0f;
        }
        dirX += dirX;
        dirZ = (100.0f / clone->diameter) * dirX;
        dirZ -= 100.0f;
        // Keep the old size until it changes by five percent.
        if (dirZ > -5.0f && dirZ < 5.0f) {
            dirX = clone->diameter;
        } else {
            clone->diameter = dirX;
        }
        clone->scale = CLONE_BASE_SCALE * dirX;
        scale = 64.0f / dirX;
    } else if (clone->scaleMode == CLONE_SCALE_FIXED) {
        scale = clone->fixedScale;
    }
    matrixID(&mtx);
    mtx.values[0][0] = scale;
    mtx.values[1][1] = scale;
    mtx.values[2][2] = scale;
    mathMtxCatF(clone->mtx, mtx.values, clone->mtx);
    cloneQueueShadowTask(obj, projections, count);
    return TRUE;
}

/* Builds the display list that draws the flattened models into the image. */
void cloneQueueShadowTask(CloneObject *obj, CloneProjection **projections, s32 count) {
    Gfx *gdl;
    Mtx *matrices;
    s32 i;
    s32 shade;
    ModelInstance_JFG *model;
    ModelInstance_JFG *child;
    ModelInstance_JFG *shadowModel;
    CloneShadow *clone;
    CloneObject *childObj;
    void *childMtx;
    Matrix mtx;
    Matrix screenMtx;
    Gfx *dlStart;
    s32 childIndex;
    s32 hasChild;

    clone = obj->shadow->clone;
    model = clone->model;
    shadowModel = clone->shadowModel;
    if (gCloneCount >= CLONE_MAX_TASKS) {
        return;
    }
    hasChild = FALSE;
    if (obj->behaviorId == 51) {
        childIndex = obj->childModelIndex;
        hasChild = TRUE;
        childMtx = obj->data;
    }
    {
        Mtx *start = clone->matrices;

        matrices = start;
    }
    dlStart = clone->dlBegin;
    gdl = dlStart;
    diRcpTrace(dlStart, "clone/clone.c", 605);
    segSetBase(&gdl, 0, 0);
    segSetBase(&gdl, 1, (s32) clone->pixels);
    gDPSetCycleType(gdl++, G_CYC_FILL);
    gDPSetColorImage(gdl++, G_IM_FMT_I, G_IM_SIZ_8b, CLONE_TEXTURE_SIZE, OS_K0_TO_PHYSICAL(clone->pixels));
    gDPSetFillColor(gdl++, 0);
    gDPSetScissor(gdl++, G_SC_NON_INTERLACE, 0, 0, CLONE_TEXTURE_SIZE, CLONE_TEXTURE_SIZE);
    gDPFillRectangle(gdl++, 0, 0, CLONE_TEXTURE_SIZE - 1, CLONE_TEXTURE_SIZE - 1);
    rcpInitDpNoSize(&gdl);
    gSPClearGeometryMode(gdl++, G_SHADE | G_SHADING_SMOOTH | G_CULL_BOTH | G_FOG | G_LIGHTING |
                                    G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD);
    gSPTexture(gdl++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDkrDisableBillboard(gdl++);
    gSPViewport(gdl++, OS_K0_TO_PHYSICAL(&gCloneViewport));
    gSPClipRatio(gdl++, FRUSTRATIO_2);
    gDPSetScissor(gdl++, G_SC_NON_INTERLACE, 1, 1, CLONE_TEXTURE_SIZE - 1, CLONE_TEXTURE_SIZE - 1);
    for (i = count - 1; i >= 0; i--) {
        shade = projections[i]->intensity;
        gDPSetPrimColor(gdl++, 0, 0, shade, shade, shade, 255);
        gDPSetEnvColor(gdl++, shade, shade, shade, 255);
        mathMtxCatF(clone->mtx, projections[i]->mtx.values, mtx);
        mathMtxCatF(mtx, gCloneViewMtx, mtx);
        mathMtxCatF(mtx, gCloneScreenMtx, screenMtx);
        mathMtxF2L(screenMtx, matrices);
        gSPMatrix(gdl++, OS_K0_TO_PHYSICAL(matrices++), G_MTX_DKR_INDEX_0);
        fast3d_cmd(gdl++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_K0_TO_PHYSICAL(model->unk10[model->unkB]), 0, 24),
                   OS_K0_TO_PHYSICAL(shadowModel->unk4));
        gDma1p(gdl++, G_TEXDMA, OS_K0_TO_PHYSICAL(NullTextureOffsets), 0x50, 0);
        gSPDisplayList(gdl++, OS_K0_TO_PHYSICAL(clone->modelGfx));
        fast3d_cmd(gdl++, _SHIFTL(G_DMAOFFSETS, 24, 8), 0);
        if (hasChild) {
            childObj = obj->children->object;
            child = childObj->modelInstances[childIndex];
            mathMtxCatF(childMtx, screenMtx, mtx);
            mathMtxF2L(mtx, matrices);
            gSPMatrix(gdl++, OS_K0_TO_PHYSICAL(matrices++), G_MTX_DKR_INDEX_1);
            fast3d_cmd(gdl++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_K0_TO_PHYSICAL(child->unk10[child->unkB]), 0, 24),
                       OS_K0_TO_PHYSICAL(child->unk4));
            gSPDisplayList(gdl++, OS_K0_TO_PHYSICAL(clone->childGfx[childIndex]));
            fast3d_cmd(gdl++, _SHIFTL(G_DMAOFFSETS, 24, 8), 0);
        }
    }
    gSPSelectMatrixDKR(gdl++, G_MTX_DKR_INDEX_0);
    gDPFullSync(gdl++);
    gSPEndDisplayList(gdl++);
    diRcpTrace(gdl, "clone/clone.c", 679);
    clone->dlEnd = gdl;
    clone->state = CLONE_STATE_DRAW;
    cloneTaskActive = TRUE;
    gCloneQueue[gCloneCount++] = clone;
}

/* Makes a matrix that flattens the model onto the ground along the light. */
void cloneMakeLightProjection(CloneAngle *angle, s32 intensity, CloneProjection *projection) {
    s32 pad;
    Vec3f direction;
    f32 x;
    f32 y;
    f32 z;

    // Keep the light above the horizon so the shadow doesn't stretch too far.
    if (angle->pitch < 0) {
        angle->pitch = 0;
    }
    angle->pitch -= 0x4000;
    angle->pitch >>= 1;
    angle->pitch += 0x4000;
    direction.x = 0.0f;
    direction.y = 0.0f;
    direction.z = -1.0f;
    mathOneFloatPY((Vec3s *) angle, &direction);
    x = direction.x;
    y = direction.y;
    z = direction.z;
    projection->intensity = intensity;
    matrixID(&projection->mtx);
    projection->mtx.values[0][0] = 1.2f;
    projection->mtx.values[1][0] = -(x / y);
    projection->mtx.values[1][1] = 0.0f;
    projection->mtx.values[1][2] = -(z / y);
    projection->mtx.values[2][2] = 1.2f;
}

s32 cloneAllocShadowBuffers(CloneObject *obj, CloneShadow *clone) {
    s32 pad;
    s32 numCommands;
    s32 numMatrices;

    clone->allocation = mmAlloc(CLONE_ALLOC_SIZE, COLOUR_TAG_ORANGE);
    if (clone->allocation == NULL) {
        return FALSE;
    }
    clone->pixels = (u8 *) ((((s32) clone->allocation + 0x20) & ~0x3F) + 0x80);
    if (obj->behaviorId == 1) {
        numCommands = 40;
        numMatrices = 6;
    } else {
        numCommands = 60;
        numMatrices = 10;
    }
    clone->dlBegin = (Gfx *) mmAlloc(numCommands * sizeof(Gfx), COLOUR_TAG_ORANGE);
    if (clone->dlBegin == NULL) {
        mmFree(clone->allocation);
        return FALSE;
    }
    clone->matrices = (Mtx *) mmAlloc(numMatrices * sizeof(Mtx), COLOUR_TAG_ORANGE);
    if (clone->matrices == NULL) {
        mmFree(clone->allocation);
        mmFree(clone->dlBegin);
        return FALSE;
    }
    return TRUE;
}

/* Makes untextured copies of the models' display lists. */
void cloneMakeShadowModelGfx(CloneObject *obj, CloneShadow *clone, s32 flags, s32 disabledFlags) {
    s32 i;
    CloneObject *child;
    ModelInstance_JFG *model;
    ObjectModel_JFG *objModel;

    objModel = clone->shadowModel->objModel;
    makeModelGfx(&clone->modelGfx, objModel, flags, disabledFlags, 0, 255, TRUE);
    if (obj->behaviorId != 1 && obj->header->numChildren > 0) {
        i = 0;
        child = obj->children->object;
        clone->numChildren = child->header->numModels;
        for (; i < clone->numChildren; i++) {
            model = child->modelInstances[i];
            makeModelGfx(&clone->childGfx[i], model->objModel, flags, disabledFlags, 0, 255, TRUE);
        }
    }
}

/* Softens the image by averaging the eight neighbours of each pixel, then moves the result into the alpha nibble. */
void cloneBlurShadowTexture(CloneShadow *clone) {
    u8 *pixel;
    s32 i;
    s32 j;
    u16 sum;
    u32 *word;

    pixel = clone->pixels;
    i = CLONE_TEXTURE_SIZE - 2;
    while (i--) {
        j = CLONE_TEXTURE_SIZE - 2;
        while (j--) {
            sum = pixel[0];
            sum += pixel[1];
            sum += pixel[2];
            sum += pixel[0x40];
            sum += pixel[0x42];
            sum += pixel[0x80];
            sum += pixel[0x81];
            sum += pixel[0x82];
            pixel[0x41] = sum >> 3;
            pixel++;
        }
        pixel += 2;
    }
    word = (u32 *) clone->pixels;
    i = (CLONE_TEXTURE_SIZE * CLONE_TEXTURE_SIZE) / sizeof(u32);
    while (i--) {
        *word = (*word & 0xF0F0F0F0) >> 4;
        word++;
    }
}
