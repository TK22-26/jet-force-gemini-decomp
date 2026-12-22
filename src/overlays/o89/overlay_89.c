// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathMtxXFMF rl_mathMtxXFMF
#define objRegisterDependancy rl_objRegisterDependancy
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objFreeObject rl_objFreeObject
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define objAnimTextures rl_objAnimTextures
#define mathRnd rl_mathRnd

#include "common.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "runLink.h"

#define ELECTROCUTION_POINTS 6

/* Size: 0x10 bytes */
typedef struct ElectrocutionBatch {
    /* 0x00 */ u8 textureIndex;
    /* 0x01 */ s8 joints[3];
    /* 0x04 */ s8 jointEnds[2]; // Vertices below each limit use the matching joint
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[0x2];
    /* 0x0C */ s32 flags;
} ElectrocutionBatch;

typedef struct ElectrocutionEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0C */ Object *target;
} ElectrocutionEntry;

typedef struct Electrocution {
    /* 0x00 */ Object *target;
    /* 0x04 */ u8 pad4[0xC];
    /* 0x10 */ s16 vertices[ELECTROCUTION_POINTS];
    /* 0x1C */ s8 directions[ELECTROCUTION_POINTS];
    /* 0x22 */ u8 timer;
    /* 0x23 */ u8 finished;
} Electrocution;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_MODEL(obj) (((ModelInstance_JFG **) (obj)->sprites)[OBJ_MODEL_INDEX(obj)])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])

s32 __MODULE00089 = 89;
extern s32 rl___MODULE00089;

const char D_overlay_89_00000470_1FB2CA8[] = "GVP:%x, %s, %d\n";

void objRegisterDependancy(Object *obj, Object *target);
void objFreeObject(Object *obj);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void objAnimTextures(Object *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);

s32 GetVtxPosition(Object *obj, s32 vertexIndex, f32 *x, f32 *y, f32 *z) {
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ElectrocutionBatch *batch;
    Triangle *triangle;
    ModelVertex *vertex;
    s32 numBatches;
    s32 i;
    s32 j;
    s32 index;
    s32 current;
    s32 joint;

    modInst = OBJ_MODEL(obj);
    model = modInst->objModel;
    batch = (ElectrocutionBatch *) model->batches;
    numBatches = model->numberOfBatches;
    if (obj->unkA0) {
        *x = obj->segment.trans.x_position;
        *y = obj->segment.trans.y_position;
        *z = obj->segment.trans.z_position;
        return FALSE;
    }
    while (numBatches--) {
        if (!(batch->flags & 0x400)) {
            triangle = &((Triangle *) model->unk20)[batch->facesOffset];
            for (i = 0; i < batch[1].facesOffset - batch->facesOffset; i++, triangle++) {
                for (j = 0; j < 3; j++) {
                    index = triangle->verticesArray[j + 1];
                    current = index;
                    current += batch->verticesOffset;
                    if (current == vertexIndex) {
                        vertex = &modInst->unk4[current];
                        if (index < batch->jointEnds[0]) {
                            joint = batch->joints[0];
                        } else if (index < batch->jointEnds[1]) {
                            joint = batch->joints[1];
                        } else {
                            joint = batch->joints[2];
                        }
                        mathMtxXFMF((f32(*)[4]) &modInst->unk10[modInst->unkB][joint * 16], vertex->x, vertex->y,
                                    vertex->z, x, y, z);
                        return TRUE;
                    }
                }
            }
        }
        batch++;
    }
    return FALSE;
}

void electrocutionInit(Object *obj, ElectrocutionEntry *entry) {
    Electrocution *data;

    data = (Electrocution *) obj->racer;
    data->target = entry->target;
    data->timer = 0;
    objRegisterDependancy(obj, data->target);
}

void electrocutionControl(Object *obj, s32 updateRate) {
    Electrocution *data;
    Object *target;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    s32 i;

    data = (Electrocution *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00089, 2, 2);
    if (data->finished) {
        objFreeObject(obj);
        return;
    }
    target = data->target;
    modInst = OBJ_MODEL(target);
    model = modInst->objModel;
    if (target->behaviorId != 24 && modInst->unkA) {
        if (model->unk4E) {
            modGenAnimMatrices(modInst, model, obj, 1.0f, 0.0f);
            lightObject(obj, modInst, OBJ_LIGHTING(obj), modInst->unk10[modInst->unkB]);
        } else {
            if (model->unk11) {
                modInst->unkB = 1 - modInst->unkB;
            }
            lightObject(obj, modInst, OBJ_LIGHTING(obj), modInst->unk10[modInst->unkB]);
        }
        if (model->unk11 > 0) {
            objAnimTextures(obj, model, modInst, modInst->unkA);
        }
        modInst->unkA = 0;
    }
    if (data->timer == 0) {
        data->timer = mathRnd(5, 18);
        i = ELECTROCUTION_POINTS;
        while (i--) {
            data->vertices[i] = mathRnd(0, model->numberOfVertices - 1);
            if (mathRnd(0, 1)) {
                data->directions[i] = 1;
            } else {
                data->directions[i] = -1;
            }
        }
    }
    i = ELECTROCUTION_POINTS;
    while (i--) {
        data->vertices[i] += data->directions[i];
        if (data->vertices[i] > model->numberOfVertices) {
            data->vertices[i] = 0;
        }
        if (data->vertices[i] < 0) {
            data->vertices[i] = model->numberOfVertices - 1;
        }
    }
    data->timer--;
}
