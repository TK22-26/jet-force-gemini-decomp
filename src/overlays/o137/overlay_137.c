// RunLink resolves these imports on load. Keep the original header prototypes.
#define camGetPtr rl_camGetPtr
#define camGetProjectionMtx rl_camGetProjectionMtx
#define camGetProjZ rl_camGetProjZ
#define camDoSpriteDirect rl_camDoSpriteDirect
#define mathMtxF2L rl_mathMtxF2L
#define mathMtxCatF rl_mathMtxCatF
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define matrix_XYZ_YPR_SCL rl_matrix_XYZ_YPR_SCL
#define matrixYaw rl_matrixYaw
#define NullTextureOffsets rl_NullTextureOffsets
#define swpolygons rl_swpolygons
#define mainGetGameCharacter rl_mainGetGameCharacter
#define flamethrowerDraw rl_flamethrowerDraw
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define objDrawTracer rl_objDrawTracer
#define objPrintObject rl_objPrintObject
#define trackPolyHeight rl_trackPolyHeight
#define trackNearestIntersection rl_trackNearestIntersection

#include "common.h"
#include "camera.h"
#include "main.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "textures.h"
#include "track.h"

#define MAX_REFLECT_OBJECTS 60
#define MAX_REFLECT_SURFACES 15

#define BATCH_REFLECTIVE 0x20000000

#define NUM_TEXTURE_OFFSETS 20

/* Shared with src/objects.c. */
#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                       \
    {                                                                                  \
        Gfx *_g = (Gfx *) (pkt);                                                       \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);     \
        _g->words.w1 = (unsigned int) (vtxOffset);                                     \
    }
#define gSPLoadTextureOffsets(pkt, offsets, count) gDma1p(pkt, G_TEXDMA, offsets, (count) * 4, 0)

/* Size: 0x10 bytes. Same layout as the batches in src/track.c. */
typedef struct ReflectBatch {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u32 flags;
} ReflectBatch;

/* Size: 0x48 bytes */
typedef struct ReflectSegment {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ Triangle *triangles;
    /* 0x08 */ u8 pad8[0x4];
    /* 0x0C */ ReflectBatch *batches;
    /* 0x10 */ u8 pad10[0x18];
    /* 0x28 */ s16 numBatches;
    /* 0x2A */ u8 pad2A[0x1E];
} ReflectSegment;

typedef struct ReflectTrack {
    /* 0x00 */ void *textures;
    /* 0x04 */ ReflectSegment *segments;
    /* 0x08 */ u8 pad8[0x12];
    /* 0x1A */ s16 numSegments;
} ReflectTrack;

typedef struct ReflectHeader {
    /* 0x00 */ u8 pad0[0x1E];
    /* 0x1E */ s8 modelType;
    /* 0x1F */ s8 numModels;
    /* 0x20 */ u8 pad20[0x8C];
    /* 0xAC */ void **assets;
    /* 0xB0 */ u8 padB0[0x1C];
    /* 0xCC */ f32 lodDistance; // 0 = unused
} ReflectHeader;

typedef struct ReflectHit {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ Vec3f unkC;
    /* 0x18 */ Vec3f unk18;
} ReflectHit;

/* Child objects, the first one is the gun. */
typedef struct ReflectChildren {
    /* 0x00 */ s32 count;
    /* 0x04 */ struct ReflectObject *objects[10];
} ReflectChildren;

/* View of Object with the fields used for reflections, see SetupObject in src/objects.c. */
typedef struct ReflectObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x21];
    /* 0x39 */ u8 opacity;
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[0x5];
    /* 0x40 */ ReflectHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[0x2];
    /* 0x4C */ ReflectHit *hit;
    /* 0x50 */ u8 pad50[0x10];
    /* 0x60 */ ReflectChildren *children;
    /* 0x64 */ u8 pad64[0x4];
    /* 0x68 */ void *data; // Layout depends on the behavior
    /* 0x6C */ void **models;
    /* 0x70 */ u8 pad70[0x1C];
    union {
        /* 0x8C */ s32 startId;
        /* 0x8C */ s32 colour;
    };
    /* 0x90 */ u8 pad90[0x2];
    /* 0x92 */ u8 reflected;
} ReflectObject;

/* Behavior 1 */
typedef struct ReflectPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x76];
    /* 0x078 */ Matrix gunMtx;
    /* 0x0B8 */ u8 padB8[0x4AC];
    /* 0x564 */ struct ReflectFlamethrower *flamethrower;
} ReflectPlayer;

typedef struct ReflectFlamethrower {
    /* 0x000 */ u8 pad0[0x620];
    /* 0x620 */ u32 unk620_26 : 6;
    /*       */ u32 unk620_20 : 6;
    /*       */ u32 unk620_0 : 20;
} ReflectFlamethrower;

/* Behavior 153 */
typedef struct ShurikenData {
    /* 0x00 */ u8 pad0[0x78];
    /* 0x78 */ s16 spin;
} ShurikenData;

/* Behavior 64 */
typedef struct SeveredLimbDraw {
    /* 0x00 */ SeveredLimbData limb;
    /* 0x0C */ Gfx *limbModel;
    /* 0x10 */ Gfx *stumpModel;
} SeveredLimbDraw;

/* Behavior 162 */
typedef struct TracerData {
    /* 0x00 */ Triangle triangles[2];
    /* 0x20 */ u8 pad20[0x43];
    /* 0x63 */ u8 unk63;
    /* 0x64 */ u8 pad64[0x8];
    /* 0x6C */ f32 width;
} TracerData;

/* Behavior 152 */
typedef struct FireData {
    /* 0x000 */ Triangle triangles[6][16];
    /* 0x600 */ Vertex vertices[6][18];
    /* 0xA38 */ u8 padA38[0x1C];
    /* 0xA54 */ f32 spriteScale;
    /* 0xA58 */ u8 padA58[0x1E];
    /* 0xA76 */ s16 spriteAngle;
    /* 0xA78 */ s16 unkA78;
    /* 0xA7A */ u8 padA7A[0x5];
    /* 0xA7F */ u8 drawSprite;
    /* 0xA80 */ u8 padA80[0x3];
    /* 0xA83 */ u8 colourIndex;
} FireData;

typedef struct ShockwaveColour {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ u8 red;
    /* 0x09 */ u8 green;
    /* 0x0A */ u8 blue;
    /* 0x0B */ u8 padB[0x5];
} ShockwaveColour;

/* Behavior 40, Object_Shockwave in src/explosion.c. */
typedef struct ShockwaveData {
    /* 0x000 */ Vertex vertices[2 * 20]; // Two buffers
    /* 0x190 */ TextureHeader *texture;
    /* 0x194 */ u8 pad194[0x18];
    /* 0x1AC */ ShockwaveColour envColour;
    /* 0x1BC */ ShockwaveColour primColour;
    /* 0x1CC */ u32 texFlags;
    /* 0x1D0 */ s32 texOffset;
    /* 0x1D4 */ u16 alpha;
    /* 0x1D6 */ u16 fadeRate;
    /* 0x1D8 */ s16 lifetime;
    /* 0x1DA */ u8 bufferIndex;
} ShockwaveData;

/* Size: 0x8 bytes */
typedef struct ReflectEntry {
    /* 0x00 */ ReflectObject *object;
    /* 0x04 */ f32 height; // Of the surface it is reflected in
} ReflectEntry;

typedef struct ReflectIntersect {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ Vec3f position;
    /* 0x10 */ u8 pad10[0x20];
} ReflectIntersect;

s32 gReflectMtxIndex = 0;
u32 gReflectFireColours[2][2] = { { 0x00FF00FF, 0x00FFFFFF }, { 0x00FF00FF, 0x00FF00FF } };

Mtx gReflectMtx[2];
s32 gNumReflectSurfaces;
s32 gNumReflectObjects;
ReflectEntry gReflectObjects[MAX_REFLECT_OBJECTS];
s16 gReflectSurfaces[MAX_REFLECT_SURFACES];

extern u32 NullTextureOffsets[NUM_TEXTURE_OFFSETS];
extern Triangle swpolygons[20];

Matrix *camGetProjectionMtx(void);
f32 camGetProjZ(f32 x, f32 y, f32 z);
void camDoSpriteDirect(Gfx **dList, Mtx **mtx, Vertex **vtx, TextureSprite *sprite, s16 x, s16 y, s16 z, s16 angle,
                       f32 scale, f32 arg9, s32 flags, u8 opacity);
void matrix_XYZ_YPR_SCL(ObjectTransform *trans, Matrix dest);
void matrixYaw(s16 angle, Matrix mtx);
void flamethrowerDraw(ReflectObject *obj, void *weapon, Gfx **dList, Mtx **mtx, Vertex **vtx);
void objDrawTracer(Gfx **dList, Vertex **vtx, TextureHeader *texture, Triangle *triangles, Vec3f *start, Vec3f *end,
                   f32 width, u32 primColour, u32 envColour, s32 flags);
void objPrintObject(Gfx **dList, Mtx **mtx, Vertex **vtx, ReflectObject *obj);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);

s32 realReflectFindSurfaceForObject(ReflectObject *obj, Camera *camera, f32 *height);

void realReflectSurfaces(ReflectTrack *track) {
    s32 i;
    s32 j;
    s32 k;
    s32 isNew;
    s32 faceOffset;
    s32 vertexOffset;
    Vertex *vertex;
    s16 y;
    ReflectSegment *segment;
    ReflectBatch *batch;

    gNumReflectSurfaces = 0;
    for (i = 0; i < track->numSegments; i++) {
        segment = &track->segments[i];
        for (j = 0; j < segment->numBatches; j++) {
            batch = &segment->batches[j];
            if (batch->flags & BATCH_REFLECTIVE) {
                faceOffset = batch->facesOffset;
                vertexOffset = batch->verticesOffset;
                vertex = &segment->vertices[segment->triangles[faceOffset].vi0 + vertexOffset];
                y = vertex->y;
                isNew = TRUE;
                for (k = 0; k < gNumReflectSurfaces; k++) {
                    if (y == gReflectSurfaces[k]) {
                        isNew = FALSE;
                    }
                }
                if (isNew) {
                    gReflectSurfaces[gNumReflectSurfaces++] = y;
                    if (gNumReflectSurfaces >= MAX_REFLECT_SURFACES) {
                        j = segment->numBatches;
                        i = track->numSegments;
                    }
                }
            }
        }
    }
}

void realReflectCreateList(s32 count, ReflectObject **objects) {
    Camera *camera;
    ReflectObject *obj;
    f32 height;
    s32 i;

    camera = camGetPtr();
    gNumReflectObjects = 0;
    i = count - 1;
    while (i >= 0) {
        obj = objects[i--];
        if (realReflectFindSurfaceForObject(obj, camera, &height)) {
            obj->reflected = TRUE;
            gReflectObjects[gNumReflectObjects].object = obj;
            gReflectObjects[gNumReflectObjects].height = height;
            gNumReflectObjects++;
            if (gNumReflectObjects >= MAX_REFLECT_OBJECTS) {
                i = -1;
            }
        } else {
            obj->reflected = FALSE;
        }
    }
}

void realReflectPrint(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    ReflectObject *obj;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelInstance_JFG *lodModInst;
    ObjectModel_JFG *lodModel;
    Gfx *modelDList;
    s32 lod;
    s32 drawModel;
    ReflectPlayer *player;
    ReflectObject *gun;
    ModelInstance_JFG *gunModel;
    f32 *gunMtx;
    u32 *texOffsets;
    s32 weapon;
    s32 j;
    s32 opacity;
    ShockwaveData *shock;
    Matrix *projection;
    UNUSED s32 pad;
    Vec3f end;
    Vec3f start;
    Matrix worldToModel;
    Matrix modelToWorld;
    Matrix result;
    f32 height;
    f32 depth;
    f32 savedY;
    ObjectTransform inverse;
    ObjectTransform trans;
    s32 matrixChanged;
    s32 i;
    s32 hasTexOffsets;

    gReflectMtxIndex ^= 1;
    projection = camGetProjectionMtx();
    mathMtxF2L(*projection, &gReflectMtx[gReflectMtxIndex]);
    gSPSetGeometryMode((*dList)++, G_CULL_FRONT);
    matrixChanged = FALSE;
    i = 0;
    while (i < gNumReflectObjects) {
        obj = gReflectObjects[i].object;
        height = gReflectObjects[i].height;
        i++;
        depth = obj->trans.y_position - height;
        if (depth < 0.0f) {
            depth = -depth;
        }
        if (!(obj->trans.flags & 0x400) && obj->header->modelType == 0) {
            modInst = obj->models[obj->modelIndex];
            model = modInst->objModel;
            hasTexOffsets = FALSE;
            lod = 0;
            drawModel = FALSE;
            if (model->unk11) {
                hasTexOffsets = TRUE;
            }
            if (obj->header->lodDistance > 0.0f) {
                if (obj->header->lodDistance <
                    -camGetProjZ(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position)) {
                    lod++;
                }
            }
            if (obj->modelIndex + lod >= obj->header->numModels) {
                lod = 0;
            }
            lodModInst = obj->models[obj->modelIndex + lod];
            lodModel = lodModInst->objModel;
            if (obj->opacity == 255) {
                modelDList = lodModel->unk74;
            } else {
                modelDList = lodModel->unk78;
            }
            if (!model->unk4E) {
                trans.x_position = obj->trans.x_position;
                trans.y_position = height - depth;
                trans.z_position = obj->trans.z_position;
                trans.scale = -obj->trans.scale;
                trans.rotation.z_rotation = obj->trans.rotation.z_rotation;
                trans.rotation.x_rotation = obj->trans.rotation.x_rotation;
                trans.rotation.y_rotation = obj->trans.rotation.y_rotation + 0x8000;
                matrix_SCL_RPY_XYZ(&trans, modelToWorld);
                if (obj->behaviorId == 153) {
                    matrixYaw(((ShurikenData *) obj->data)->spin, modelToWorld);
                }
                mathMtxCatF(modelToWorld, *projection, result);
                mathMtxF2L(result, *mtx);
                gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(*mtx), G_MTX_DKR_INDEX_1);
                (*mtx)++;
                drawModel = TRUE;
            } else if (modInst->unkA == 0) {
                // The points are in world space, so mirror them around the object.
                inverse.x_position = -obj->trans.x_position;
                inverse.y_position = -obj->trans.y_position;
                inverse.z_position = -obj->trans.z_position;
                inverse.scale = 1.0f;
                inverse.rotation.z_rotation = -obj->trans.rotation.z_rotation;
                inverse.rotation.x_rotation = -obj->trans.rotation.x_rotation;
                inverse.rotation.y_rotation = -obj->trans.rotation.y_rotation;
                matrix_XYZ_YPR_SCL(&inverse, worldToModel);
                trans.x_position = obj->trans.x_position;
                trans.y_position = height - depth;
                trans.z_position = obj->trans.z_position;
                trans.scale = -1.0f;
                trans.rotation.z_rotation = obj->trans.rotation.z_rotation;
                trans.rotation.x_rotation = obj->trans.rotation.x_rotation;
                trans.rotation.y_rotation = obj->trans.rotation.y_rotation + 0x8000;
                matrix_SCL_RPY_XYZ(&trans, modelToWorld);
                mathMtxCatF(worldToModel, modelToWorld, result);
                mathMtxCatF(result, *projection, result);
                mathMtxF2L(result, *mtx);
                gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(*mtx), G_MTX_DKR_INDEX_0);
                (*mtx)++;
                matrixChanged = TRUE;
                drawModel = TRUE;
            }
            if (drawModel) {
                gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, obj->opacity);
                gSPDmaOffsets((*dList)++, OS_K0_TO_PHYSICAL(modInst->unk10[modInst->unkB]),
                              OS_K0_TO_PHYSICAL(lodModInst->unk4));
                if (hasTexOffsets) {
                    if (lod) {
                        gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
                    } else {
                        gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(modInst->unk78[modInst->unkB]),
                                              NUM_TEXTURE_OFFSETS);
                    }
                }
                gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(modelDList));
                gSPDmaOffsets((*dList)++, 0, 0);
                if (obj->behaviorId == 1 || obj->behaviorId == 51) {
                    if (obj->behaviorId == 1) {
                        player = obj->data;
                        weapon = mainGetGameCharacter(player->playerIndex, player->character)->unk70;
                        gunMtx = (f32 *) player->gunMtx;
                    } else {
                        gunMtx = obj->data;
                        weapon = obj->startId;
                    }
                    if (obj->children != NULL) {
                        gun = obj->children->objects[0];
                        if (gun != NULL) {
                            if (weapon > 8) {
                                weapon = 8;
                            }
                            gunModel = gun->models[weapon];
                            if (gunModel != NULL) {
                                if (obj->opacity < 255) {
                                    modelDList = gunModel->objModel->unk78;
                                } else {
                                    modelDList = gunModel->objModel->unk74;
                                }
                                if (gunModel->objModel->unk11) {
                                    texOffsets = (u32 *) gunModel->unk78[gunModel->unkB];
                                } else {
                                    texOffsets = NullTextureOffsets;
                                }
                                mathMtxF2L((f32(*)[4]) gunMtx, *mtx);
                                gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(*mtx), 0x81);
                                (*mtx)++;
                                gSPDmaOffsets((*dList)++, OS_K0_TO_PHYSICAL(gunModel->unk10[gunModel->unkB]),
                                              OS_K0_TO_PHYSICAL(gunModel->unk4));
                                gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(texOffsets), NUM_TEXTURE_OFFSETS);
                                gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(modelDList));
                                gSPDmaOffsets((*dList)++, 0, 0);
                            }
                        }
                    }
                    if (obj->behaviorId == 1) {
                        if (player->flamethrower != NULL && player->flamethrower->unk620_20) {
                            gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
                            flamethrowerDraw(obj, player->flamethrower, dList, mtx, vtx);
                        }
                    }
                }
                gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
                texDPInit(dList);
                gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
            }
        } else if (!(obj->trans.flags & 0x400) && obj->header->modelType == 4) {
            if (obj->behaviorId == 64) {
                SeveredLimbDraw *limb;

                limb = obj->data;
                trans.x_position = obj->trans.x_position;
                trans.y_position = height - depth;
                trans.z_position = obj->trans.z_position;
                trans.scale = -obj->trans.scale;
                trans.rotation.z_rotation = obj->trans.rotation.z_rotation;
                trans.rotation.x_rotation = obj->trans.rotation.x_rotation;
                trans.rotation.y_rotation = obj->trans.rotation.y_rotation + 0x8000;
                matrix_SCL_RPY_XYZ(&trans, modelToWorld);
                mathMtxCatF(modelToWorld, *projection, result);
                mathMtxF2L(result, *mtx);
                gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(*mtx), G_MTX_DKR_INDEX_1);
                (*mtx)++;
                texDPInit(dList);
                gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, obj->opacity);
                gDPSetEnvColor((*dList)++, 255, 255, 255, 0);
                gSPDmaOffsets((*dList)++, 0, 0);
                gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
                if (obj->opacity == 255) {
                    gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(limb->limbModel));
                } else {
                    gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(limb->stumpModel));
                }
                gSPDmaOffsets((*dList)++, 0, 0);
                gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
                texDPInit(dList);
                gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
                gDPSetEnvColor((*dList)++, 255, 255, 255, 0);
            } else if (obj->behaviorId == 162) {
                TracerData *tracer;

                tracer = obj->data;
                if (tracer->unk63) {
                    end.x = obj->hit->unkC.x;
                    end.y = height - (obj->hit->unkC.y - height);
                    end.z = obj->hit->unkC.z;
                } else {
                    end.x = obj->hit->unk18.x;
                    end.y = height - (obj->hit->unk18.y - height);
                    end.z = obj->hit->unk18.z;
                }
                start.x = obj->trans.x_position;
                start.y = height - depth;
                start.z = obj->trans.z_position;
                objDrawTracer(dList, vtx, obj->models[obj->modelIndex], tracer->triangles, &start, &end,
                              tracer->width, 0xFFFFFFFF, obj->colour | 0xFF, 0x200);
            } else if (obj->behaviorId == 152) {
                FireData *fire;

                fire = obj->data;
                if (fire->unkA78 != 0) {
                    Vertex *vertices;
                    Triangle *triangles;
                    s32 numVertices;
                    s32 numTriangles;
                    s32 textured;
                    TextureHeader *texture;

                    numVertices = 18;
                    numTriangles = 16;
                    textured = TRUE;
                    opacity = 192;
                    vertices = fire->vertices[0];
                    triangles = fire->triangles[0];
                    texture = obj->header->assets[0];
                    trans.x_position = obj->trans.x_position;
                    trans.y_position = height - depth;
                    trans.z_position = obj->trans.z_position;
                    trans.scale = -obj->trans.scale;
                    trans.rotation.z_rotation = obj->trans.rotation.z_rotation;
                    trans.rotation.x_rotation = obj->trans.rotation.x_rotation;
                    trans.rotation.y_rotation = obj->trans.rotation.y_rotation + 0x8000;
                    matrix_SCL_RPY_XYZ(&trans, modelToWorld);
                    mathMtxCatF(modelToWorld, *projection, result);
                    mathMtxF2L(result, *mtx);
                    gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(*mtx), G_MTX_DKR_INDEX_1);
                    (*mtx)++;
                    texDPTextureX(dList, texture, 0x206, 0);
                    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, opacity);
                    gDPSetEnvColorRGBA((*dList)++, gReflectFireColours[fire->colourIndex][0]);
                    for (j = 0; j < 3; j++) {
                        gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
                        gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), numTriangles, textured);
                        vertices += numVertices;
                        triangles += numTriangles;
                        gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
                        gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), numTriangles, textured);
                        vertices += numVertices;
                        triangles += numTriangles;
                        if (j == 0) {
                            gDPPipeSync((*dList)++);
                            gDPSetEnvColorRGBA((*dList)++, gReflectFireColours[fire->colourIndex][1]);
                        }
                    }
                    gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
                    if (fire->drawSprite) {
                        if (matrixChanged) {
                            gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(&gReflectMtx[gReflectMtxIndex]),
                                      G_MTX_DKR_INDEX_0);
                            matrixChanged = FALSE;
                        }
                        camDoSpriteDirect(dList, mtx, vtx, obj->header->assets[1], obj->trans.x_position,
                                          height - depth, obj->trans.z_position, fire->spriteAngle,
                                          fire->spriteScale, 0.0f, 0x20000006, opacity);
                    }
                    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
                    gDPSetEnvColor((*dList)++, 255, 255, 255, 0);
                }
            } else if (obj->behaviorId == 40) {
                if (obj->trans.rotation.x_rotation == 0) {
                    trans.x_position = obj->trans.x_position;
                    trans.y_position = height - depth;
                    trans.z_position = obj->trans.z_position;
                    trans.scale = -obj->trans.scale;
                    trans.rotation.z_rotation = obj->trans.rotation.z_rotation;
                    trans.rotation.x_rotation = obj->trans.rotation.x_rotation;
                    trans.rotation.y_rotation = obj->trans.rotation.y_rotation + 0x8000;
                    matrix_SCL_RPY_XYZ(&trans, modelToWorld);
                    shock = obj->data;
                    if (shock->texture->flags & 0x40) {
                        gDPSetEnvColor((*dList)++, shock->envColour.red, shock->envColour.green,
                                       shock->envColour.blue, shock->texOffset & 0xFF);
                    } else {
                        gDPSetEnvColor((*dList)++, shock->envColour.red, shock->envColour.green,
                                       shock->envColour.blue, 0xFF);
                    }
                    gDPSetPrimColor((*dList)++, 0, 0, shock->primColour.red, shock->primColour.green,
                                    shock->primColour.blue, shock->alpha >> 8);
                    mathMtxCatF(modelToWorld, *projection, result);
                    mathMtxF2L(result, *mtx);
                    gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(*mtx), G_MTX_DKR_INDEX_1);
                    (*mtx)++;
                    texDPTextureX(dList, shock->texture, 0x20E, shock->texOffset << 8);
                    gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(&shock->vertices[shock->bufferIndex * 20]), 20, 0);
                    gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(swpolygons), 16, TRIN_ENABLE_TEXTURE);
                    gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(&swpolygons[16]), 4, TRIN_ENABLE_TEXTURE);
                    gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
                    texDPInit(dList);
                    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
                    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
                }
            }
        } else if (!(obj->trans.flags & 0x400) && obj->header->modelType == 1) {
            if (matrixChanged) {
                gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(&gReflectMtx[gReflectMtxIndex]), G_MTX_DKR_INDEX_0);
                matrixChanged = FALSE;
            }
            savedY = obj->trans.y_position;
            obj->trans.y_position = height - depth;
            obj->trans.scale = -obj->trans.scale;
            objPrintObject(dList, mtx, vtx, obj);
            obj->trans.y_position = savedY;
        }
    }
    gSPClearGeometryMode((*dList)++, G_CULL_FRONT);
    if (matrixChanged) {
        gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(&gReflectMtx[gReflectMtxIndex]), G_MTX_DKR_INDEX_0);
    }
}

s32 realReflectFindSurfaceForObject(ReflectObject *obj, Camera *camera, f32 *height) {
    ReflectIntersect hit;
    Vec3f pos;
    ModelInstance_JFG *modInst;
    f32 radius;
    f32 y;
    f32 depth;
    s32 visible;
    s32 i;

    if (obj->header->modelType == 0) {
        modInst = obj->models[obj->modelIndex];
        radius = (s16) modInst->unk8C[4] * obj->trans.scale;
    } else {
        radius = 0.0f;
    }
    visible = FALSE;
    if ((trackPolyHeight(obj->trans.x_position, obj->trans.z_position, height, BATCH_REFLECTIVE) & BATCH_REFLECTIVE) &&
        *height - 5.0f < obj->trans.y_position) {
        visible = TRUE;
    } else {
        pos.x = obj->trans.x_position;
        pos.z = obj->trans.z_position;
        for (i = 0; i < gNumReflectSurfaces; i++) {
            y = gReflectSurfaces[i];
            depth = obj->trans.y_position - y;
            pos.y = y - depth - radius;
            if (trackNearestIntersection(0, &camera->trans.position, &pos, &hit, 0, BATCH_REFLECTIVE)) {
                visible = TRUE;
                *height = hit.position.y;
                i = gNumReflectSurfaces;
            }
        }
    }
    return visible;
}
