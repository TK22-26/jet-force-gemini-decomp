// RunLink resolves these imports on load. Keep the original header prototypes.
#define fxAllocateCone rl_fxAllocateCone
#define mathRnd rl_mathRnd
#define hitInitObjectHit rl_hitInitObjectHit
#define mathSin rl_mathSin
#define fxMakeConeTextureCoords rl_fxMakeConeTextureCoords
#define fxMakeConeLength rl_fxMakeConeLength
#define animobjControl rl_animobjControl
#define fxFreeCone rl_fxFreeCone
#define amSndStopXYZ rl_amSndStopXYZ
#define pointListRPY rl_pointListRPY
#define camGetProjZ rl_camGetProjZ
#define camPushModelMtx rl_camPushModelMtx
#define fxDrawCone rl_fxDrawCone

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "models.h"
#include "objects.h"
#include "math/math.h"

#define SHIP_MAX_THRUSTERS 16
#define SHIP_CONE_FLAGS 6
#define SHIP_BEHAVIOR_HIT 150 // The behavior of ships that can be hit.
#define SHIP_MTX_SLOT 1

/* Size: 0x10 bytes. Thruster settings for a point on the ship's model. */
typedef struct ShipThruster {
    /* 0x00 */ s8 pointIndex;
    /* 0x01 */ u8 numSides; // 0 = double cone with eight sides
    /* 0x02 */ s16 textureId;
    /* 0x04 */ s16 outerTextureId;
    /* 0x06 */ s16 yaw;
    /* 0x08 */ s16 pitch;
    /* 0x0A */ s16 length;
    /* 0x0C */ f32 radius;
} ShipThruster;

typedef struct ShipType {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ s16 numThrusters;
    /* 0x04 */ ShipThruster *thrusters;
} ShipType;

/* Size: 0x28 bytes, shared with fx.c. */
typedef struct Cone {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ TextureHeader *outerTexture;
    /* 0x08 */ Vertex *vertices[2];
    /* 0x10 */ Triangle *triangles;
    /* 0x14 */ u8 numVertices;
    /* 0x15 */ u8 numSides;
    /* 0x16 */ u8 vertexBuffer;
    /* 0x18 */ f32 radius;
    /* 0x1C */ s16 yaw;
    /* 0x1E */ s16 pitch;
    /* 0x20 */ s16 length;
    /* 0x22 */ s16 x;
    /* 0x24 */ s16 y;
    /* 0x26 */ s16 z;
} Cone;

/* Size: 0xC bytes. The object data holds SHIP_MAX_THRUSTERS of these. */
typedef struct Thruster {
    /* 0x00 */ Cone *cone; // NULL if unused
    /* 0x04 */ u8 intensity;
    /* 0x05 */ u8 startIntensity;
    /* 0x06 */ u8 endIntensity;
    /* 0x07 */ u8 fadeTimer;
    /* 0x08 */ u8 fadeTime;
    /* 0x09 */ u8 flicker; // Angle in units of 256
    /* 0x0A */ u8 pointIndex;
    /* 0x0B */ u8 matrixIndex;
} Thruster;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)
#define OBJ_THRUSTERS(obj) ((Thruster *) (obj)->racer)
#define OBJ_SOUND(obj) ((SoundMask *) (obj)->unk88)

s32 mathSin(s16 angle);
f32 camGetProjZ(f32 x, f32 y, f32 z);
Cone *fxAllocateCone(s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length, s32 numSides, s32 textureId,
                     s32 outerTextureId);
void fxFreeCone(Cone *cone);
void fxMakeConeTextureCoords(Cone *cone, s16 angle);
void fxMakeConeLength(Cone *cone, s16 length, s32 intensity);
void fxDrawCone(Gfx **dList, Cone *cone, s32 flags, u8 alpha);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void animobjControl(Object *obj, s32 updateRate);

ShipThruster gShip106Thrusters[] = {
    { 0, 0, 17, 18, 0, 0, 750, 35.0f },
    { 1, 0, 17, 18, 0, 0, 750, 35.0f },
};

ShipThruster gShip08AThrusters[] = {
    { 0, 0, 17, 18, 0, 0, 750, 45.0f },
    { 1, 0, 17, 18, 0, 0, 750, 45.0f },
};

ShipThruster gShip10AThrusters[] = {
    { 0, 0, 17, 18, 0, 0, 750, 35.0f },
    { 1, 0, 17, 18, 0, 0, 750, 35.0f },
};

ShipThruster gShip2CBThrusters[] = {
    { 0, 0, 17, 18, 0, 0, 750, 35.0f },
    { 1, 0, 17, 18, 0, 0, 750, 35.0f },
};

ShipThruster gShip2ABThrusters[] = {
    { 0, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 1, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 2, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 3, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 4, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 5, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 6, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 7, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 8, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 9, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 10, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 11, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 12, 16, 17, 18, 0, 0, 800, 50.0f },
};

ShipThruster gShip2B2Thrusters[] = {
    { 0, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 1, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 2, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 3, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 4, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 5, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 6, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 7, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 8, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 9, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 10, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 11, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 12, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 13, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 14, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 15, 0, 17, 18, 0, -0x4000, 300, 25.0f },
};

ShipThruster gShip2A8Thrusters[] = {
    { 0, 0, 17, 18, 0, -0x4000, 750, 35.0f },
    { 1, 0, 17, 18, 0, -0x4000, 750, 35.0f },
};

ShipThruster gShip2AEThrusters[] = {
    { 1, 8, 16, 16, 0, -0x4000, 50, 20.0f },
    { 2, 8, 16, 16, 0, -0x4000, 50, 20.0f },
    { 3, 8, 16, 16, 0, -0x4000, 50, 20.0f },
    { 4, 8, 16, 16, 0, -0x4000, 50, 20.0f },
};

ShipThruster gShip2BEThrusters[] = {
    { 0, 0, 17, 18, -0x8000, 0, 410, 42.0f },
    { 1, 0, 17, 18, -0x8000, 0, 410, 42.0f },
};

ShipThruster gShip2D3Thrusters[] = {
    { 0, 0, 17, 18, -0x8000, 0, 300, 25.0f },
    { 1, 0, 17, 18, -0x8000, 0, 300, 25.0f },
    { 2, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 3, 0, 17, 18, 0, -0x4000, 300, 25.0f },
    { 4, 0, 17, 18, 0, -0x4000, 300, 25.0f },
};

ShipThruster gShip237Thrusters[] = {
    { 0, 0, 17, 18, 0, 0, 300, 35.0f },
};

ShipThruster gShip287Thrusters[] = {
    { 0, 0, 17, 18, 0, -0x4000, 180, 25.0f },
};

ShipThruster gShip325Thrusters[] = {
    { 1, 0, 17, 18, 0, -0x4000, 180, 16.0f },
    { 2, 0, 17, 18, 0, -0x4000, 180, 16.0f },
};

ShipType gShipTypes[] = {
    { 0x106, ARRAY_COUNT(gShip106Thrusters), gShip106Thrusters },
    { 0x08A, ARRAY_COUNT(gShip08AThrusters), gShip08AThrusters },
    { 0x10A, ARRAY_COUNT(gShip10AThrusters), gShip10AThrusters },
    { 0x2AB, ARRAY_COUNT(gShip2ABThrusters), gShip2ABThrusters },
    { 0x2B2, ARRAY_COUNT(gShip2B2Thrusters), gShip2B2Thrusters },
    { 0x2A8, ARRAY_COUNT(gShip2A8Thrusters), gShip2A8Thrusters },
    { 0x2AE, ARRAY_COUNT(gShip2AEThrusters), gShip2AEThrusters },
    { 0x2BE, ARRAY_COUNT(gShip2BEThrusters), gShip2BEThrusters },
    { 0x2CB, ARRAY_COUNT(gShip2CBThrusters), gShip2CBThrusters },
    { 0x2D3, ARRAY_COUNT(gShip2D3Thrusters), gShip2D3Thrusters },
    { 0x237, ARRAY_COUNT(gShip237Thrusters), gShip237Thrusters },
    { 0x287, ARRAY_COUNT(gShip287Thrusters), gShip287Thrusters },
    { 0x325, ARRAY_COUNT(gShip325Thrusters), gShip325Thrusters },
    { -1, 0, NULL },
};

void animshipInit(Object *obj, UNUSED LevelObjectEntryCommon *entry) {
    s32 count;
    ShipType *type;
    ShipThruster *settings;
    Thruster *thruster;
    ObjectModel_JFG *model;
    ModelVertex *vertex;
    ModelInstance_JFG *modelInst;
    Thruster *thrusters;

    thrusters = OBJ_THRUSTERS(obj);
    type = gShipTypes;
    count = 0;
    settings = NULL;
    while (settings == NULL && type->objectID >= 0) {
        if (type->objectID == obj->unk4A) {
            count = type->numThrusters;
            settings = type->thrusters;
        }
        type++;
    }
    modelInst = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
    model = modelInst->objModel;
    if (settings != NULL && model != NULL) {
        thruster = thrusters;
        while (count--) {
            vertex = &model->vertices[model->unk30[settings->pointIndex].vertexIndex];
            thruster->cone = fxAllocateCone(vertex->x, vertex->y, vertex->z, settings->yaw, settings->pitch,
                                            settings->radius, settings->length, settings->numSides,
                                            settings->textureId, settings->outerTextureId);
            thruster->flicker = mathRnd(0, 255);
            thruster->pointIndex = settings->pointIndex;
            thruster->matrixIndex = model->unk30[settings->pointIndex].matrixIndex;
            thruster++;
            settings++;
        }
    }
    if (obj->behaviorId == SHIP_BEHAVIOR_HIT) {
        hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
    }
}

void animshipControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 length;
    Cone *cone;
    Thruster *thruster;

    thruster = OBJ_THRUSTERS(obj);
    i = SHIP_MAX_THRUSTERS;
    while (i--) {
        cone = thruster->cone;
        if (cone != NULL) {
            if (thruster->fadeTimer < thruster->fadeTime) {
                thruster->fadeTimer += updateRate;
                if (thruster->fadeTimer >= thruster->fadeTime) {
                    thruster->fadeTimer = thruster->fadeTime;
                }
                thruster->intensity = thruster->startIntensity + (thruster->endIntensity - thruster->startIntensity) *
                                                                     thruster->fadeTimer / thruster->fadeTime;
            }
            thruster->flicker += updateRate << 4;
            length = ((((mathSin(thruster->flicker << 8) * cone->length) >> 20) + cone->length) *
                      thruster->intensity) >> 8;
            fxMakeConeTextureCoords(cone, thruster->flicker << 8);
            fxMakeConeLength(cone, length, thruster->intensity);
        }
        thruster++;
    }
    animobjControl(obj, updateRate);
}

void animshipFree(Object *obj) {
    s32 i;
    Thruster *thruster;

    thruster = OBJ_THRUSTERS(obj);
    i = SHIP_MAX_THRUSTERS;
    while (i--) {
        if (thruster->cone != NULL) {
            fxFreeCone(thruster->cone);
        }
        thruster++;
    }
    if (obj->unk88 != 0) {
        amSndStopXYZ((SoundMask *) obj->unk88);
    }
}

void animshipDrawThrusters(Gfx **dList, Mtx **mtx, Object *obj) {
    f32 x;
    f32 y;
    f32 z;
    s16 order[SHIP_MAX_THRUSTERS];
    s16 i;
    s16 j;
    s16 count;
    s16 slot;
    s16 temp;
    Vec3f position;
    f32 *matrices[SHIP_MAX_THRUSTERS];
    f32 depths[SHIP_MAX_THRUSTERS];
    Thruster *thruster;
    Thruster *thrusters[SHIP_MAX_THRUSTERS];
    Vec3f *point;
    f32 scale;
    ModelInstance_JFG *modelInst;
    ObjectModel_JFG *model;

    modelInst = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
    thruster = OBJ_THRUSTERS(obj);
    model = modelInst->objModel;
    count = 0;
    slot = SHIP_MAX_THRUSTERS;
    while (slot-- && thruster->cone != NULL) {
        if (thruster->intensity != 0) {
            point = &modelInst->unk68[thruster->pointIndex];
            if (model->unk4E == 0) {
                pointListRPY(1, &obj->segment.trans.rotation, point->f, position.f);
                scale = obj->segment.trans.scale;
                x = position.x * scale + obj->segment.trans.x_position;
                y = position.y * scale + obj->segment.trans.y_position;
                z = position.z * scale + obj->segment.trans.z_position;
            } else {
                x = point->x;
                y = point->y;
                z = point->z;
            }
            order[count] = count;
            depths[count] = camGetProjZ(x, y, z);
            thrusters[count] = thruster;
            matrices[count] = modelInst->unk10[modelInst->unkB] + (thruster->matrixIndex << 4);
            count++;
        }
        thruster++;
    }
    if (count > 0) {
        for (i = count - 1; i > 0; i--) {
            for (j = 0; j < i; j++) {
                if (depths[order[j + 1]] < depths[order[j]]) {
                    temp = order[j];
                    order[j] = order[j + 1];
                    order[j + 1] = temp;
                }
            }
        }
        if (model->unk4E == 0) {
            camPushModelMtx(dList, mtx, &obj->segment.trans, 1.0f, 0.0f);
            for (i = 0; i < count; i++) {
                fxDrawCone(dList, thrusters[order[i]]->cone, SHIP_CONE_FLAGS, thrusters[order[i]]->intensity);
            }
        } else {
            for (i = 0; i < count; i++) {
                gSPMatrix((*dList)++, OS_PHYSICAL_TO_K0(matrices[order[i]]), SHIP_MTX_SLOT | 0x80);
                fxDrawCone(dList, thrusters[order[i]]->cone, SHIP_CONE_FLAGS, thrusters[order[i]]->intensity);
            }
        }
        gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
    }
}
