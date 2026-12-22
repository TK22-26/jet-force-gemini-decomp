// RunLink resolves these imports on load. Keep the original header prototypes.
#define trackGetFog rl_trackGetFog
#define trackFadeFog rl_trackFadeFog
#define objSetupObject rl_objSetupObject
#define hitInitObjectHit rl_hitInitObjectHit
#define objGetPlayerNo rl_objGetPlayerNo
#define joyGetPressed rl_joyGetPressed
#define mainGetGameCharacter rl_mainGetGameCharacter
#define amSndPlayXYZ rl_amSndPlayXYZ
#define setupClearScreen rl_setupClearScreen
#define blastdoorStatus rl_blastdoorStatus
#define amSndStopXYZ rl_amSndStopXYZ
#define mainPauseDisable rl_mainPauseDisable
#define objGetObjList rl_objGetObjList
#define camGetPtr rl_camGetPtr
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define dAngle rl_dAngle
#define objMoveXYZ rl_objMoveXYZ
#define modLoadModel rl_modLoadModel
#define modFreeModel rl_modFreeModel
#define objAnimSetMove rl_objAnimSetMove
#define modGenAnimMatrices rl_modGenAnimMatrices
#define mmFree rl_mmFree
#define makeModelGfx rl_makeModelGfx

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "fx.h"
#include "joy.h"
#include "math/math.h"
#include "memory.h"
#include "models.h"
#include "objects.h"
#include "track.h"

#define BEHAVIOR_TRANSFORMER 124

#define OBJECT_TRANSFORMER_LIGHTS 0x2C2

#define SOUND_TRANSFORMER_START 0x18
#define SOUND_TRANSFORMER_CHANGE 0xDB

#ifdef VERSION_pal
#define TRANSFORMER_TICKS_PER_SECOND 50
#define TRANSFORMER_CAMERA_DAMPING 0.9701f
#define TRANSFORMER_ANGLE_DAMPING 0.8228f
#define TRANSFORMER_SPIN_STEP 10
#define TRANSFORMER_SPIN_LIMIT 230
#define TRANSFORMER_LIFT_DAMPING 0.9403f
#define TRANSFORMER_MOVE_DAMPING 0.976f
#define TRANSFORMER_RISE_LIMIT 0.12f
#define TRANSFORMER_FALL_LIMIT -0.36f
#else
#define TRANSFORMER_TICKS_PER_SECOND 60
#define TRANSFORMER_CAMERA_DAMPING 0.975f
#define TRANSFORMER_ANGLE_DAMPING 0.85f
#define TRANSFORMER_SPIN_STEP 8
#define TRANSFORMER_SPIN_LIMIT 192
#define TRANSFORMER_LIFT_DAMPING 0.95f
#define TRANSFORMER_MOVE_DAMPING 0.98f
#define TRANSFORMER_RISE_LIMIT 0.1f
#define TRANSFORMER_FALL_LIMIT -0.3f
#endif

typedef enum TransformerState {
    TRANSFORMER_IDLE,
    TRANSFORMER_FADE_OUT,
    TRANSFORMER_CHANGE,
    TRANSFORMER_FADE_IN,
    TRANSFORMER_LOWER,
    TRANSFORMER_FINISH,
    TRANSFORMER_WAIT
} TransformerState;

typedef struct Object_Transformer {
    /* 0x00 */ f32 radiusSquared;
    /* 0x04 */ f32 minY;
    /* 0x08 */ f32 maxY;
    /* 0x0C */ u8 costume;
    /* 0x0D */ u8 state;
    /* 0x0E */ u8 nextState; // Entered when the timer runs out.
    /* 0x0F */ u8 timer;
    /* 0x10 */ SoundMask *sound;
    /* 0x14 */ Object *lights;
    /* 0x18 */ u8 needsLights;
    /* 0x19 */ u8 fogRed;
    /* 0x1A */ u8 fogGreen;
    /* 0x1B */ u8 fogBlue;
    /* 0x1C */ s16 fogNear;
    /* 0x1E */ s16 fogFar;
} Object_Transformer;

typedef struct LevelObjectEntryTransformer {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 radius;
    /* 0x0B */ s8 minY;
    /* 0x0C */ s8 maxY;
    /* 0x0D */ u8 costume;
} LevelObjectEntryTransformer;

typedef struct TransformerLight {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 unk2;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s8 unk4;
    /* 0x05 */ s8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 red;
    /* 0x08 */ u8 green;
    /* 0x09 */ u8 blue;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
} TransformerLight;

typedef struct LevelObjectEntryLights {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 count;
    /* 0x0B */ TransformerLight lights[8];
} LevelObjectEntryLights;

typedef struct Object_Lights {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 brightness;
} Object_Lights;

typedef struct TransformerPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x48 - 0x2];
    /* 0x048 */ f32 unk48;
    /* 0x04C */ u8 pad4C[0x118 - 0x4C];
    /* 0x118 */ f32 unk118;
    /* 0x11C */ u8 pad11C[0x189 - 0x11C];
    /* 0x189 */ u8 costume;
    /* 0x18A */ u8 pad18A[0x19F - 0x18A];
    /* 0x19F */ u8 transforming;
    /* 0x1A0 */ u8 pad1A0[0x568 - 0x1A0];
    /* 0x568 */ u8 unk568;
    /* 0x569 */ u8 pad569[0x594 - 0x569];
    /* 0x594 */ f32 lift;
    /* 0x598 */ u8 pad598[0x5C8 - 0x598];
    /* 0x5C8 */ s16 invincibleTimer;
} TransformerPlayer;

// Attached model at Object + 0x50 and + 0x1C.
typedef struct AttachedModel {
    /* 0x00 */ u8 pad0[0x34];
    /* 0x34 */ Gfx *dList;
    /* 0x38 */ u8 pad38[0x60 - 0x38];
    /* 0x60 */ ModelInstance_JFG *body;
    /* 0x64 */ ModelInstance_JFG *head;
    /* 0x68 */ ModelInstance_JFG *ownHead;
} AttachedModel;

typedef struct TransformerShadow {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ u8 flags;
    /* 0x0D */ u8 padD[0x1C - 0xD];
    /* 0x1C */ AttachedModel *model;
} TransformerShadow;

#define OBJ_TIMER(obj) ((obj)->unk88)
#define OBJ_ACTIVE(obj) (*(s32 *) (obj)->pad8C)
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_MOVE(obj) (*(s8 *) &(obj)->segment.pad3A[1])
#define OBJ_SHADOW(obj) (*(TransformerShadow **) (obj)->pad4C)
#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)

void trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *unk18, u8 *r, u8 *g, u8 *b, s8 *unk33);
void hitInitObjectHit(Object *obj, s32 arg1, s32 arg2, s32 arg3, s16 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8,
                      f32 arg9, f32 argA, u16 argB);
Object *objGetPlayerNo(s32 playerNo);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void blastdoorStatus(s32 id, s32 open);
void mainPauseDisable(s32 arg0);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);

void transformerCameraInit(Object *obj, s32 angle, s32 smooth);
void transformerReplacePlayerModels(Object *obj, s32 bodyModel, s32 headModel);

UnkScreenStruct gTransformerFadeIn = { 0x80, 255, 255, 255, TRANSFORMER_TICKS_PER_SECOND, 0 };
UnkScreenStruct gTransformerFadeOut = { 0, 255, 255, 255, TRANSFORMER_TICKS_PER_SECOND, 0xFFFF };

// Model numbers for each costume.
s16 gJunoBodies[16] = { 0xDA, 0xF8, 0xF9, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA, 0xDA };
s16 gJunoHeads[16] = { 0x31A, 0xF8, 0xF9, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A, 0x31A };
s16 gJunoAltBodies[16] = { 0xDB, 0xF8, 0xF9, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB };
s16 gJunoAltHeads[16] = { 0xDB, 0xF8, 0xF9, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB };
s16 gVelaBodies[16] = { 0xDC, 0xFA, 0xFB, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC, 0xDC };
s16 gVelaHeads[16] = { 0x31C, 0xFA, 0xFB, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C, 0x31C };
s16 gVelaAltBodies[16] = { 0xDD, 0xFA, 0xFB, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD };
s16 gVelaAltHeads[16] = { 0xDD, 0xFA, 0xFB, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD };
u8 gTransformerModels[16] = { 0, 0, 1 };
LevelObjectEntryLights gTransformerLights = {
    { OBJECT_TRANSFORMER_LIGHTS, 0, 0, 0, 0, 0 },
    8,
    {
        { 0x00, 0x40, 0, 0, 30, 40, 0, 255, 0, 0, 10, 8, 9, 0 },
        { 0x61, 0x00, 0, 0, 20, 35, 0, 255, 0, 128, 10, 8, 10, 0 },
        { 0x00, 0xC0, 0, 0, 40, -30, 0, 255, 0, 255, 10, 8, 11, 0 },
        { 0x61, 0x80, 0, 0, 30, -25, 0, 128, 0, 255, 10, 8, 12, 0 },
        { 0x00, 0x40, 0, 0, -25, 35, 0, 0, 0, 255, 10, 8, 12, 0 },
        { 0x61, 0x00, 0, 0, -30, 30, 0, 128, 0, 255, 10, 8, 11, 0 },
        { 0x00, 0xC0, 0, 0, -35, 25, 0, 255, 0, 255, 10, 8, 10, 0 },
        { 0x61, 0x80, 0, 0, -40, 20, 0, 255, 0, 128, 10, 8, 9, 0 },
    },
};

f32 gTransformerTargetX;
f32 gTransformerTargetY;
f32 gTransformerTargetZ;
f32 gTransformerCentreX;
f32 gTransformerCentreY;
f32 gTransformerCentreZ;
f32 gTransformerDistance;
f32 gTransformerHeight;
s16 gTransformerAngle;
s16 gTransformerSpin;
s16 gTransformerSmooth;
f32 gTransformerStartDistance;
f32 gTransformerStartHeight;
s16 gTransformerStartAngle;

void transformerSaveAndFadeFog(Object_Transformer *transformer, f32 timer) {
    s16 unk18;
    s8 unk33;

    trackGetFog(0, &transformer->fogNear, &transformer->fogFar, &unk18, &transformer->fogRed, &transformer->fogGreen,
                &transformer->fogBlue, &unk33);
    trackFadeFog(0, 0, 0, 0, 960, 990, timer);
}

void transformerRestoreFog(Object_Transformer *transformer, f32 timer) {
    trackFadeFog(0, transformer->fogRed, transformer->fogGreen, transformer->fogBlue, transformer->fogNear,
                 transformer->fogFar, timer);
}

void transformerUpdateLights(Object *obj, Object_Transformer *transformer, s32 updateRate) {
    Object_Lights *lights;

    if (transformer->needsLights) {
        gTransformerLights.common.x = obj->segment.trans.x_position;
        gTransformerLights.common.y = obj->segment.trans.y_position + 62.5f;
        gTransformerLights.common.z = obj->segment.trans.z_position;
        transformer->needsLights = FALSE;
        transformer->lights = objSetupObject(&gTransformerLights.common, OBJECT_SPAWN_UNK01);
    }
    if (transformer->lights != NULL) {
        lights = (Object_Lights *) transformer->lights->racer;
        if (OBJ_ACTIVE(obj)) {
            lights->brightness += updateRate * 2;
            if (lights->brightness > 255) {
                lights->brightness = 255;
            }
        } else {
            lights->brightness -= updateRate * 16;
            if (lights->brightness < 0) {
                lights->brightness = 0;
            }
        }
    }
}

s16 *transformerGetBodyModels(TransformerPlayer *player) {
    switch (player->character) {
        case 0:
            return gJunoBodies;
        case 4:
            return gJunoAltBodies;
        case 1:
            return gVelaBodies;
        case 5:
            return gVelaAltBodies;
    }
    return NULL;
}

s16 *transformerGetHeadModels(TransformerPlayer *player) {
    switch (player->character) {
        case 0:
            return gJunoHeads;
        case 4:
            return gJunoAltHeads;
        case 1:
            return gVelaHeads;
        case 5:
            return gVelaAltHeads;
    }
    return NULL;
}

void transformerInit(Object *obj, LevelObjectEntryTransformer *entry) {
    Object_Transformer *transformer;

    transformer = (Object_Transformer *) obj->racer;
    transformer->radiusSquared = entry->radius;
    transformer->radiusSquared *= transformer->radiusSquared;
    transformer->minY = obj->segment.trans.y_position + entry->minY;
    transformer->maxY = obj->segment.trans.y_position + entry->maxY;
    transformer->costume = entry->costume & 0xF;
    transformer->state = TRANSFORMER_IDLE;
    transformer->nextState = TRANSFORMER_IDLE;
    transformer->timer = 0;
    transformer->lights = NULL;
    transformer->needsLights = TRUE;
    OBJ_MODEL_INDEX(obj) = gTransformerModels[transformer->costume];
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
}

void transformerControl(Object *obj, s32 updateRate) {
    s32 buttons;
    s32 bodyModel;
    s32 headModel;
    f32 dx;
    f32 dz;
    f32 distanceSquared;
    Object_Transformer *transformer;
    Object *playerObj;
    TransformerPlayer *player;
    MultiCharacter *character;

    playerObj = objGetPlayerNo(0);
    if (playerObj != NULL) {
        transformer = (Object_Transformer *) obj->racer;
        player = (TransformerPlayer *) playerObj->racer;
        buttons = joyGetPressed(0);
        character = mainGetGameCharacter(0, player->character);
        transformerUpdateLights(obj, transformer, updateRate);
        switch (transformer->state) {
            case TRANSFORMER_IDLE:
                if ((buttons & A_BUTTON) && !player->unk568 && playerObj->unk4C->unk6 >= 0x100 &&
                    (character->unk12 > 0 || character->unk4.lower5) && transformerGetBodyModels(player)) {
                    dx = playerObj->segment.trans.x_position - obj->segment.trans.x_position;
                    dz = playerObj->segment.trans.z_position - obj->segment.trans.z_position;
                    distanceSquared = dx * dx + dz * dz;
                    if (distanceSquared < transformer->radiusSquared &&
                        playerObj->segment.trans.y_position >= transformer->minY &&
                        playerObj->segment.trans.y_position <= transformer->maxY) {
                        player->transforming = TRUE;
                        OBJ_TIMER(obj) = 0;
                        OBJ_ACTIVE(obj) = TRUE;
                        transformerCameraInit(playerObj, 0, TRUE);
                        transformerSaveAndFadeFog(transformer, 4.0f);
                        amSndPlayXYZ(SOUND_TRANSFORMER_START, obj->segment.trans.x_position,
                                     obj->segment.trans.y_position, obj->segment.trans.z_position, 1,
                                     &transformer->sound);
                        transformer->state = TRANSFORMER_WAIT;
                        transformer->timer = 4 * TRANSFORMER_TICKS_PER_SECOND;
                        transformer->nextState = TRANSFORMER_FADE_OUT;
                    }
                }
                break;
            case TRANSFORMER_FADE_OUT:
                setupClearScreen(&gTransformerFadeOut);
                transformer->state = TRANSFORMER_WAIT;
                transformer->timer = 5 * TRANSFORMER_TICKS_PER_SECOND / 4;
                transformer->nextState = TRANSFORMER_CHANGE;
                break;
            case TRANSFORMER_CHANGE:
                if (character->unk4.lower5 == transformer->costume || character->unk12 <= 0) {
                    player->costume = 0;
                    character->unk4.lower5 = 0;
                    blastdoorStatus(0, TRUE);
                    blastdoorStatus(1, FALSE);
                } else {
                    player->costume = transformer->costume;
                    character->unk4.lower5 = transformer->costume;
                    character->unk12--;
                    blastdoorStatus(0, FALSE);
                    blastdoorStatus(1, TRUE);
                }
                bodyModel = transformerGetBodyModels(player)[character->unk4.lower5];
                headModel = transformerGetHeadModels(player)[character->unk4.lower5];
                transformerReplacePlayerModels(playerObj, bodyModel, headModel);
                if (transformer->sound != NULL) {
                    amSndStopXYZ(transformer->sound);
                }
                amSndPlayXYZ(SOUND_TRANSFORMER_CHANGE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
                transformer->state = TRANSFORMER_FADE_IN;
                break;
            case TRANSFORMER_FADE_IN:
                setupClearScreen(&gTransformerFadeIn);
                transformer->timer = TRANSFORMER_TICKS_PER_SECOND;
                transformer->state = TRANSFORMER_WAIT;
                transformer->nextState = TRANSFORMER_LOWER;
                break;
            case TRANSFORMER_LOWER:
                OBJ_ACTIVE(obj) = FALSE;
                transformer->timer = TRANSFORMER_TICKS_PER_SECOND;
                transformer->state = TRANSFORMER_WAIT;
                transformer->nextState = TRANSFORMER_FINISH;
                transformerRestoreFog(transformer, 1.0f);
                break;
            case TRANSFORMER_FINISH:
                player->transforming = FALSE;
                player->lift = 0.0f;
                player->unk118 = 0.0f;
                transformer->state = TRANSFORMER_IDLE;
                break;
            case TRANSFORMER_WAIT:
                if (updateRate < transformer->timer) {
                    transformer->timer -= updateRate;
                } else {
                    transformer->state = transformer->nextState;
                }
                break;
        }
        if (transformer->state != TRANSFORMER_IDLE) {
            if (player->invincibleTimer < 10) {
                player->invincibleTimer = 10;
            }
            mainPauseDisable(10);
        }
    }
}

Object *transformerFindObject(void) {
    s32 first;
    s32 last;
    Object **objects;
    Object *transformer;

    objects = objGetObjList(&first, &last);
    transformer = NULL;
    while (first < last) {
        if (objects[first++]->behaviorId == BEHAVIOR_TRANSFORMER) {
            transformer = objects[first - 1];
        }
    }
    return transformer;
}

void transformerCameraInit(Object *obj, s32 angle, s32 smooth) {
    f32 dx;
    f32 dz;
    Camera *camera;

    camera = camGetPtr();
    gTransformerCentreX = obj->segment.trans.x_position;
    gTransformerCentreY = obj->segment.trans.y_position + 4.0f;
    gTransformerCentreZ = obj->segment.trans.z_position;
    gTransformerTargetX = obj->segment.trans.x_position;
    gTransformerTargetY = obj->segment.trans.y_position + 50.0f;
    gTransformerTargetZ = obj->segment.trans.z_position;
    dx = camera->trans.x_position - gTransformerCentreX;
    dz = camera->trans.z_position - gTransformerCentreZ;
    gTransformerDistance = sqrtf(dx * dx + dz * dz);
    gTransformerHeight = camera->trans.y_position - gTransformerCentreY;
    if (smooth) {
        gTransformerAngle = 0x8000 - Arctanf(dx, dz);
    } else {
        gTransformerAngle = angle;
    }
    gTransformerSpin = 0;
    gTransformerSmooth = smooth;
    gTransformerStartDistance = gTransformerDistance;
    gTransformerStartHeight = gTransformerHeight;
    gTransformerStartAngle = angle;
}

void transformerCamera(Camera *camera, s32 updateRate) {
    s16 pitch;
    s16 yaw;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 blend;
    Object *transformer;

    if (gTransformerSmooth) {
        blend = 1.0f - Powerf(TRANSFORMER_CAMERA_DAMPING, updateRate);
    } else {
        blend = 1.0f;
    }
    transformer = transformerFindObject();
    if (transformer != NULL && !OBJ_ACTIVE(transformer)) {
        gTransformerDistance += (gTransformerStartDistance - gTransformerDistance) * blend;
        gTransformerHeight += (gTransformerStartHeight - gTransformerHeight) * blend;
    } else {
        gTransformerDistance += (120.0f - gTransformerDistance) * blend;
        gTransformerHeight += (0.0f - gTransformerHeight) * blend;
    }
    gTransformerSpin += updateRate * TRANSFORMER_SPIN_STEP;
    if (gTransformerSpin > TRANSFORMER_SPIN_LIMIT) {
        gTransformerSpin = TRANSFORMER_SPIN_LIMIT;
    }
    gTransformerAngle += gTransformerSpin * updateRate;
    camera->trans.x_position = gTransformerCentreX + Sinf(gTransformerAngle) * gTransformerDistance;
    camera->trans.y_position = gTransformerCentreY + gTransformerHeight;
    camera->trans.z_position = gTransformerCentreZ - Cosf(gTransformerAngle) * gTransformerDistance;
    dx = camera->trans.x_position - gTransformerTargetX;
    dy = camera->trans.y_position - gTransformerTargetY;
    dz = camera->trans.z_position - gTransformerTargetZ;
    yaw = 0x8000 - Arctanf(dx, dz);
    pitch = Arctanf(dy, sqrtf(dx * dx + dz * dz));
    if (gTransformerSmooth) {
        blend = 1.0f - Powerf(TRANSFORMER_ANGLE_DAMPING, updateRate);
    } else {
        blend = 1.0f;
    }
    camera->trans.rotation.y_rotation = dAngle(camera->trans.rotation.y_rotation, yaw, blend);
    camera->trans.rotation.x_rotation = dAngle(camera->trans.rotation.x_rotation, pitch, blend);
    gTransformerSmooth = TRUE;
}

void transformerMovePlayer(Object *obj, TransformerPlayer *player, s32 updateRate) {
    f32 x;
    f32 y;
    f32 z;
    f32 damping;
    f32 blend;
    Object *transformer;

    transformer = transformerFindObject();
    if (transformer != NULL) {
        damping = Powerf(TRANSFORMER_LIFT_DAMPING, updateRate);
        obj->segment.unk20 *= damping;
        blend = 1.0f - damping;
        if (OBJ_ACTIVE(transformer)) {
            player->lift += (1.0f - player->lift) * blend;
        } else {
            player->lift += (0.0f - player->lift) * blend;
        }
        OBJ_TIMER(transformer) += updateRate;
        x = transformer->segment.trans.x_position;
        y = transformer->segment.trans.y_position + (Sinf(OBJ_TIMER(transformer) << 8) * 8.0f + 40.0f) * player->lift;
        z = transformer->segment.trans.z_position;
        blend = 1.0f - Powerf(TRANSFORMER_MOVE_DAMPING, updateRate);
        x = (x - obj->segment.trans.x_position) * blend;
        y = (y - obj->segment.trans.y_position) * blend;
        z = (z - obj->segment.trans.z_position) * blend;
        if (y > updateRate * TRANSFORMER_RISE_LIMIT) {
            y = updateRate * TRANSFORMER_RISE_LIMIT;
        }
        if (obj->segment.unk20 < TRANSFORMER_FALL_LIMIT) {
            obj->segment.unk20 = TRANSFORMER_FALL_LIMIT;
        }
        objMoveXYZ(obj, x, y, z);
    }
}

void transformerReplacePlayerModels(Object *obj, s32 bodyModel, s32 headModel) {
    ObjectModel_JFG *objModel;
    ModelInstance_JFG *modInst;
    TransformerPlayer *player;
    AttachedModel *attached;

    modInst = modLoadModel(bodyModel, 1);
    if (modInst != NULL) {
        modFreeModel(OBJ_MODELS(obj)[0]);
        OBJ_MODELS(obj)[0] = modInst;
        player = (TransformerPlayer *) obj->racer;
        objAnimSetMove(obj, OBJ_MOVE(obj), obj->segment.unk28);
        objModel = modInst->objModel;
        modGenAnimMatrices(modInst, objModel, obj, player->unk48, 0.0f);
        modInst->unkA = 0;
        if (OBJ_SHADOW(obj)->flags & 8) {
            if (OBJ_SHADOW(obj)->model != NULL) {
                attached = OBJ_SHADOW(obj)->model;
                if (attached->dList != NULL) {
                    mmFree(attached->dList);
                }
                if (attached->ownHead != NULL) {
                    modFreeModel(attached->ownHead);
                    attached->ownHead = NULL;
                }
                if (bodyModel != headModel) {
                    attached->body = modInst;
                    attached->head = attached->ownHead = modLoadModel(headModel, 1);
                    makeModelGfx(&attached->dList, attached->head->objModel, 0x400, 11, 0, 0xFF, 1);
                } else {
                    attached->body = modInst;
                    attached->head = modInst;
                    makeModelGfx(&attached->dList, objModel, 0x400, 11, 0, 0xFF, 1);
                }
            }
        }
    }
}
