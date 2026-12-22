// RunLink resolves these imports on load. Keep the original header prototypes.
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define mathMtxXFMF rl_mathMtxXFMF
#define mathMtxCatF rl_mathMtxCatF
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define matrixTransposeVectorMultiply rl_matrixTransposeVectorMultiply
#define Powerf rl_Powerf
#define Arctanf rl_Arctanf
#define sqrtf rl_sqrtf
#define objTvTimes rl_objTvTimes
#define objAddMine rl_objAddMine
#define objMoveXYZ rl_objMoveXYZ
#define objGetObjList rl_objGetObjList
#define objAnimDframe rl_objAnimDframe
#define objAnimTextures rl_objAnimTextures
#define objSetupObject rl_objSetupObject
#define objFreeObject rl_objFreeObject
#define hitInitObjectHit rl_hitInitObjectHit
#define hitBridgeMoveWith rl_hitBridgeMoveWith
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define trackPolyHeight rl_trackPolyHeight
#define trackNearestIntersection rl_trackNearestIntersection
#define partUpdateTriggers rl_partUpdateTriggers
#define explosionStart rl_explosionStart
#define explosionAddBlast rl_explosionAddBlast
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define camGetPtr rl_camGetPtr
#define camPushModelMtx rl_camPushModelMtx
#define camPushFloatModelMtx rl_camPushFloatModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define texDPInit rl_texDPInit
#define NullTextureOffsets rl_NullTextureOffsets

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "runLink.h"
#include "textures.h"
#include "track.h"

#define SOUND_EXPLOSION 34
#define SOUND_SPLASH 158
#define SOUND_ARMED 205
#define SOUND_REMOTE_BEEP 207
#define SOUND_TIMER_BEEP 208
#define OBJECT_FIRE_EXPLOSION 0x13C

#define BEHAVIOR_PLAYER 1
#define BEHAVIOR_DOOR 7
#define BEHAVIOR_SQUADDIE 24
#define BEHAVIOR_BRIDGE 55
#define BEHAVIOR_77 77
#define BEHAVIOR_78 78

#define SURFACE_FLAG_2000 0x2000
#define SURFACE_TYPE_3 3

#ifdef VERSION_pal
#define MINE_BEEP_TIME 50
#define MINE_STEP(v) ((v) * 1.2f)
#define MINE_GRAVITY_STEP(v) ((v) * 1.44f)
#else
#define MINE_BEEP_TIME 60
#define MINE_STEP(v) (v)
#define MINE_GRAVITY_STEP(v) (v)
#endif
#define MINE_TRIGGER_RANGE 80.0f
#define MINE_TRIGGER_UNDERWATER 8 // Trigger mask used once the mine is under water.

typedef enum MineType {
    MINE_PROXIMITY,
    MINE_TIMED,
    MINE_REMOTE
} MineType;

typedef enum MineState {
    MINE_FLYING,
    MINE_LANDED,
    MINE_ARMED,
    MINE_COUNTDOWN,
    MINE_WAITING,
    MINE_EXPLODE,
    MINE_FADE
} MineState;

typedef struct MineEntry {
    /* 0x00 */ u16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 thrown; // Zero when placed in the level.
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ u8 type;
    /* 0x0B */ u8 beeps;
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 lifetime; // Tenths of a second.
} MineEntry;

typedef struct Mine {
    /* 0x00 */ u8 type;
    /* 0x01 */ u8 state;
    /* 0x02 */ s8 timer;
    /* 0x03 */ s8 beeps;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 pulse;
    /* 0x06 */ s16 lifetime;
    /* 0x08 */ Matrix stuckMtx; // Relative to stuckObj. The last row is the position.
    /* 0x48 */ Matrix modelMtx;
    /* 0x88 */ Vec4f normal; // Relative to stuckObj.
    /* 0x98 */ s16 hasNormal;
    /* 0x9A */ s16 damaged;
    /* 0x9C */ Object *thrower;
    /* 0xA0 */ Object *owner;
    /* 0xA4 */ Object *stuckObj;
    /* 0xA8 */ SoundMask *sound;
    /* 0xAC */ u8 unkAC;
} Mine;

// Stored inside the object at 0x88.
typedef struct MineObjectData {
    /* 0x00 */ s32 underwater;
    /* 0x04 */ s32 opacity;
} MineObjectData;

/* Collision state at Object + 0x5C. */
typedef struct MineStuckState {
    /* 0x000 */ Matrix inverse[2];
    /* 0x080 */ Matrix matrices[2];
    /* 0x100 */ u8 pad100[0x2B];
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ s16 valid;
} MineStuckState;

typedef struct MineDoor {
    /* 0x00 */ u8 pad0[0x3E];
    /* 0x3E */ u16 flags;
} MineDoor;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec4f normal;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ u32 surface;
} TrackIntersection;

// Spawn entry read by fireExplosionInit in overlay 120.
typedef struct FireExplosionEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s8 type;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ s8 smallFragments;
    /* 0x13 */ s8 directed;
    /* 0x14 */ Object *owner;
} FireExplosionEntry;

#define OBJ_MINE_DATA(obj) ((MineObjectData *) &(obj)->unk88)
#define OBJ_STUCK(obj) ((MineStuckState *) (obj)->unk5C)
#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])

/* Offsets added to the addresses of the matrix and vertex commands that follow. */
#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                       \
    {                                                                                  \
        Gfx *_g = (Gfx *) (pkt);                                                       \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);     \
        _g->words.w1 = (unsigned int) (vtxOffset);                                     \
    }

#define gSPLoadTextureOffsets(pkt, offsets, count) gDma1p(pkt, G_TEXDMA, offsets, (count) * 4, 0)

#define NUM_TEXTURE_OFFSETS 20

s32 __MODULE00112 = 112;
u8 gMineBlastPower[3] = { 11, 11, 12 };

extern s32 rl___MODULE00112; // The same word, reached through the import table.
extern u32 NullTextureOffsets[NUM_TEXTURE_OFFSETS];

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 arg10, u16 flags);
void hitBridgeMoveWith(Object *bridge, f32 *offsetX, f32 *offsetY, f32 *offsetZ, f32 *x, f32 *y, f32 *z);
void matrixTransposeVectorMultiply(Matrix m, Vec4f *in, Vec4f *out);
void objAddMine(Object *obj);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void objAnimTextures(Object *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 power, Object *owner);
void explosionAddBlast(f32 x, f32 y, f32 z, f32 radius, f32 height, f32 arg5, s32 power, Object *owner);
void squadsAddInterestingEvent(s32 arg0, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix mf);

void mineRemove(Object *obj) {
    Mine *mine;

    mine = (Mine *) obj->racer;
    if (mine->state != MINE_EXPLODE) {
        if (mine->sound != NULL) {
            amSndStopXYZ(mine->sound);
        }
        mine->state = MINE_FADE;
        mine->unkAC = 0;
    }
}

void mineInit(Object *obj, MineEntry *entry) {
    Mine *mine;
    f32 radius;

    mine = (Mine *) obj->racer;
    if (entry->thrown == 0) {
        mine->type = MINE_PROXIMITY;
        mine->state = MINE_ARMED;
        mine->unk4 = 1;
        mine->pulse = mathRnd(0, 127);
        mine->thrower = NULL;
        mine->owner = NULL;
    } else {
        obj->segment.unk24 = -entry->speed;
        obj->segment.trans.rotation.y_rotation = entry->rotationY;
        obj->segment.trans.rotation.x_rotation = entry->rotationX;
        obj->segment.trans.rotation.z_rotation = 0;
        mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
        mine->type = entry->type;
        mine->state = MINE_FLYING;
        mine->timer = MINE_BEEP_TIME;
        mine->beeps = entry->beeps;
        mine->unk4 = entry->unk18;
        mine->pulse = 0;
        mine->lifetime = objTvTimes(entry->lifetime * 6);
        mine->thrower = entry->owner;
        mine->owner = entry->owner;
        obj->segment.unk3C = 0;
        if (mine->type == MINE_PROXIMITY || mine->type == MINE_TIMED) {
            objAddMine(obj);
        }
    }
    mine->damaged = FALSE;
    OBJ_MINE_DATA(obj)->underwater = 0;
    OBJ_MINE_DATA(obj)->opacity = 255;
    if (mine->type == MINE_PROXIMITY) {
        radius = 80.0f;
    } else if (mine->type == MINE_TIMED) {
        radius = 107.0f;
    } else {
        radius = 32.0f;
    }
    hitInitObjectHit(obj, 0x100, 1, 2, 0, 0, 0, radius, radius, -1.0f, 1.0f, 1);
    matrix_SCL_RPY_XYZ(&obj->segment.trans, mine->modelMtx);
}

void mineControl(Object *obj, s32 updateRate) {
    TrackIntersection intersection;
    s32 time;
    s32 found;
    s32 first;
    s32 last;
    s32 flags;
    f32 x;
    f32 y;
    f32 z;
    Mine *mine;
    f32 height;
    Vec3f prevPosition;
    f32 rate;
    f32 friction;
    Vec4f normal;
    Matrix mtx;
    FireExplosionEntry explosion;
    Object **objects;
    Object *owner;
    Object *other;
    Object *stuckObj;
    Object *newObj;
    MineStuckState *stuck;
    MineDoor *door;
    f32 *offset;
    ObjectModel_JFG *model;
    s32 pad1;
    ModelInstance_JFG *modInst;
    s32 pad2[2];
    s16 rotationX;
    f32 waterY;
    f32 positionY;

    mine = (Mine *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00112, 2, 2);
    if (mine->stuckObj != NULL) {
        stuckObj = mine->stuckObj;
        offset = mine->stuckMtx[3];
        stuck = OBJ_STUCK(stuckObj);
        if (stuckObj->behaviorId == BEHAVIOR_BRIDGE) {
            hitBridgeMoveWith(stuckObj, &offset[0], &offset[1], &offset[2],
                              &obj->segment.trans.x_position, &obj->segment.trans.y_position,
                              &obj->segment.trans.z_position);
        } else if (stuckObj->behaviorId == BEHAVIOR_DOOR) {
            door = (MineDoor *) stuckObj->racer;
            if (door->flags & 5) {
                mine->state = MINE_EXPLODE;
            }
        } else if (stuckObj->behaviorId == BEHAVIOR_78) {
            if (stuckObj->unk88 <= 0) {
                mine->state = MINE_EXPLODE;
            }
        } else if (stuck->valid) {
            mathMtxXFMF(stuck->matrices[stuck->matrixIndex], offset[0], offset[1], offset[2], &x, &y, &z);
            objMoveXYZ(obj, x - obj->segment.trans.x_position, y - obj->segment.trans.y_position,
                       z - obj->segment.trans.z_position);
        }
    }
    if (obj->unk4C != NULL) {
        if (mine->damaged) {
            obj->unk4C->unk6 -= updateRate << 4;
        }
        if (obj->unk4C->unk6 <= 0) {
            mine->state = MINE_EXPLODE;
        }
    }
    mine->damaged = FALSE;
    switch (mine->state) {
        case MINE_FLYING:
            prevPosition.x = obj->segment.trans.x_position;
            prevPosition.y = obj->segment.trans.y_position;
            prevPosition.z = obj->segment.trans.z_position;
            time = updateRate;
            if (updateRate >= mine->lifetime) {
                time = mine->lifetime;
                mine->lifetime = 0;
            } else {
                mine->lifetime -= updateRate;
            }
            if (OBJ_MINE_DATA(obj)->underwater == 0) {
                obj->segment.trans.rotation.x_rotation += updateRate << 10;
                obj->segment.trans.rotation.y_rotation += updateRate << 11;
            }
            rate = time;
            if (OBJ_MINE_DATA(obj)->underwater) {
                friction = Powerf(0.9f, time);
                obj->segment.unk1C *= friction;
                obj->segment.unk20 = (Powerf(0.7f, time) * (-0.4f - obj->segment.unk20)) + obj->segment.unk20;
                obj->segment.unk24 *= friction;
                y = MINE_STEP(obj->segment.unk20 * rate);
            } else {
                y = (MINE_STEP(obj->segment.unk20 * rate)) + (MINE_GRAVITY_STEP(-0.075f * rate * rate));
                obj->segment.unk20 += MINE_STEP(-0.15f * rate);
            }
            x = MINE_STEP(obj->segment.unk1C * rate);
            z = MINE_STEP(obj->segment.unk24 * rate);
            objMoveXYZ(obj, x, y, z);
            if (OBJ_MINE_DATA(obj)->underwater == 0) {
                if ((trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &waterY,
                                     SURFACE_FLAG_2000) &
                     SURFACE_FLAG_2000) &&
                    obj->segment.trans.y_position < waterY) {
                    OBJ_MINE_DATA(obj)->underwater = MINE_TRIGGER_UNDERWATER;
                    positionY = obj->segment.trans.y_position;
                    rotationX = obj->segment.trans.rotation.x_rotation;
                    obj->segment.trans.y_position = waterY;
                    obj->segment.trans.rotation.x_rotation = 0;
                    obj->unk84 = 6;
                    partUpdateTriggers(obj, 2);
                    amSndPlayXYZ(SOUND_SPLASH, obj->segment.trans.x_position, waterY, obj->segment.trans.z_position, 4,
                                 NULL);
                    obj->segment.trans.y_position = positionY;
                    obj->segment.trans.rotation.x_rotation = rotationX;
                }
            }
            if (trackNearestIntersection(obj, &prevPosition, &obj->segment.trans.position, &intersection,
                                         SURFACE_FLAG_2000, 0)) {
                objMoveXYZ(obj, intersection.position.x - obj->segment.trans.x_position,
                           intersection.position.y - obj->segment.trans.y_position,
                           intersection.position.z - obj->segment.trans.z_position);
                if (intersection.surface == SURFACE_TYPE_3) {
                    obj->segment.unk1C = intersection.normal.x * 8.0f;
                    obj->segment.unk20 = intersection.normal.y;
                    obj->segment.unk24 = intersection.normal.z * 8.0f;
                } else {
                    if (mine->type == MINE_PROXIMITY) {
                        mine->state = MINE_LANDED;
                    } else if (mine->type == MINE_TIMED) {
                        if (mine->beeps) {
                            mine->state = MINE_COUNTDOWN;
                        } else {
                            mine->state = MINE_EXPLODE;
                        }
                    } else {
                        mine->state = MINE_WAITING;
                    }
                    mine->stuckObj = intersection.obj;
                    if (mine->stuckObj != NULL) {
                        stuck = OBJ_STUCK(mine->stuckObj);
                        matrix_SCL_RPY_XYZ(&obj->segment.trans, mtx);
                        mathMtxCatF(mtx, stuck->inverse[stuck->matrixIndex], mine->stuckMtx);
                        matrixTransposeVectorMultiply(stuck->matrices[stuck->matrixIndex], &intersection.normal,
                                                      &mine->normal);
                    } else {
                        mine->normal.x = intersection.normal.x;
                        mine->normal.y = intersection.normal.y;
                        mine->normal.z = intersection.normal.z;
                        mine->normal.w = intersection.normal.w;
                    }
                    mine->hasNormal = TRUE;
                }
            } else if (mine->lifetime == 0) {
                mine->state = MINE_EXPLODE;
            }
            obj->unk84 = OBJ_MINE_DATA(obj)->underwater | 1;
            partUpdateTriggers(obj, updateRate);
            break;
        case MINE_LANDED:
        case MINE_ARMED:
            objects = objGetObjList(&first, &last);
            mine->pulse += updateRate * 4;
            found = FALSE;
            while (first < last && !found) {
                other = objects[first++];
                if (other->behaviorId == BEHAVIOR_PLAYER || other->behaviorId == BEHAVIOR_SQUADDIE ||
                    other->behaviorId == BEHAVIOR_77) {
                    x = other->segment.trans.x_position - obj->segment.trans.x_position;
                    y = other->segment.trans.y_position - obj->segment.trans.y_position;
                    z = other->segment.trans.z_position - obj->segment.trans.z_position;
                    if ((x * x) + (y * y) + (z * z) < MINE_TRIGGER_RANGE * MINE_TRIGGER_RANGE) {
                        found = TRUE;
                    }
                }
            }
            if (mine->state == MINE_LANDED && !found) {
                amSndPlayXYZ(SOUND_ARMED, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
                mine->state = MINE_ARMED;
            } else if (mine->state == MINE_ARMED) {
                objAnimDframe(obj, 0.0167f, updateRate);
                if (found) {
                    mine->state = MINE_EXPLODE;
                } else if (mine->sound == NULL) {
                    mine->unkAC = 1;
                } else if (mine->sound != NULL) {
                    amSndSetXYZ(mine->sound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                obj->segment.trans.z_position);
                }
            }
            break;
        case MINE_COUNTDOWN:
            mine->timer -= updateRate;
            if (mine->timer <= 0) {
                mine->beeps--;
                if (mine->beeps) {
                    amSndPlayXYZ(SOUND_TIMER_BEEP, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                    mine->timer += MINE_BEEP_TIME;
                } else {
                    mine->state = MINE_EXPLODE;
                }
            }
            break;
        case MINE_WAITING:
            if (mine->thrower == NULL) {
                mine->state = MINE_EXPLODE;
            } else {
                mine->timer -= updateRate;
                if (mine->timer <= 0) {
                    amSndPlayXYZ(SOUND_REMOTE_BEEP, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                    mine->timer += MINE_BEEP_TIME;
                }
            }
            break;
        case MINE_EXPLODE:
            if (mine->type == MINE_REMOTE) {
                owner = mine->thrower;
                if (owner != NULL && owner->behaviorId == BEHAVIOR_PLAYER &&
                    obj == ((ControlPlayer *) owner->racer)->unk1A0) {
                    ((ControlPlayer *) owner->racer)->unk1A0 = NULL;
                }
            }
            if (mine->sound != NULL) {
                amSndStopXYZ(mine->sound);
            }
            mine->unkAC = 0;
            flags = trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &height,
                                    SURFACE_FLAG_2000);
            if ((flags & SURFACE_FLAG_2000) && obj->segment.trans.y_position < height) {
                height -= obj->segment.trans.y_position;
                if (height < 10.0f) {
                    flags = 0;
                }
            } else {
                flags = 0;
            }
            owner = mine->owner;
            if (owner != NULL && owner->behaviorId != BEHAVIOR_PLAYER) {
                owner = NULL;
            }
            if (flags & SURFACE_FLAG_2000) {
                explosionStart(6, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position, gMineBlastPower[mine->type], owner);
            } else {
                if (mine->stuckObj != NULL) {
                    stuck = OBJ_STUCK(mine->stuckObj);
                    matrixTransposeVectorMultiply(stuck->inverse[stuck->matrixIndex], &mine->normal, &normal);
                    x = normal.x;
                    y = normal.y;
                    z = normal.z;
                } else {
                    x = mine->normal.x;
                    y = mine->normal.y;
                    z = mine->normal.z;
                }
                explosion.common.objectID = OBJECT_FIRE_EXPLOSION;
                explosion.common.x = obj->segment.trans.x_position;
                explosion.common.y = obj->segment.trans.y_position;
                explosion.common.z = obj->segment.trans.z_position;
                explosion.rotationY = Arctanf(x, z) + 0x8000;
                explosion.rotationX = Arctanf(y, sqrtf((x * x) + (z * z)));
                explosion.type = 2;
                explosion.smallFragments = 0;
                explosion.directed = mine->hasNormal;
                explosion.unk11 = gMineBlastPower[mine->type];
                explosion.owner = owner;
                newObj = objSetupObject(&explosion.common, OBJECT_SPAWN_UNK01);
                if (newObj != NULL) {
                    newObj->segment.unk3C = 0;
                }
                explosionAddBlast(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, 160.0f, 80.0f, 0.5f, gMineBlastPower[mine->type],
                                  owner);
            }
            amSndPlayXYZ(SOUND_EXPLOSION, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                      obj->segment.trans.z_position, 5, 1, 150);
            objFreeObject(obj);
            break;
        case MINE_FADE:
            mine->pulse += updateRate * 4;
            OBJ_MINE_DATA(obj)->opacity -= updateRate * 16;
            if (OBJ_MINE_DATA(obj)->opacity <= 0) {
                OBJ_MINE_DATA(obj)->opacity = 0;
                objFreeObject(obj);
            }
            break;
    }
    if (mine->stuckObj != NULL && mine->stuckObj->behaviorId != BEHAVIOR_BRIDGE) {
        stuck = OBJ_STUCK(mine->stuckObj);
        mathMtxCatF(mine->stuckMtx, stuck->matrices[stuck->matrixIndex], mine->modelMtx);
    } else {
        matrix_SCL_RPY_XYZ(&obj->segment.trans, mine->modelMtx);
    }
    modInst = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
    model = modInst->objModel;
    if (model->unk4E) {
        modGenAnimMatrices(modInst, model, obj, 1.0f, 0.0f);
        lightObject(obj, modInst, OBJ_LIGHTING(obj), modInst->unk10[modInst->unkB]);
    } else {
        if (model->unk11) {
            modInst->unkB ^= 1;
        }
        lightObject(obj, modInst, OBJ_LIGHTING(obj), mine->modelMtx[0]);
    }
    if (model->unk11) {
        objAnimTextures(obj, model, modInst, modInst->unkA);
    }
    modInst->unkA = 0;
}

void mineDraw(Gfx **dList, Mtx **mtx, Object *obj) {
    s32 opacity;
    ObjectTransform trans;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    Mine *mine;
    Camera *camera;

    runlinkSetDestructTimer(rl___MODULE00112, 2, 2);
    mine = (Mine *) obj->racer;
    if (mine->type == MINE_PROXIMITY && mine->pulse < 128) {
        camera = camGetPtr();
        modInst = OBJ_MODELS(obj)[1];
        if (modInst != NULL) {
            model = modInst->objModel;
            trans.scale = 1.0f - (mine->pulse / 127.0f);
            trans.scale = 1.0f - (trans.scale * trans.scale);
            trans.scale *= 80.0f / (s16) modInst->unk8C[0];
            trans.x_position = obj->segment.trans.x_position;
            trans.y_position = obj->segment.trans.y_position;
            trans.z_position = obj->segment.trans.z_position;
            opacity = 128 - mine->pulse;
            if (opacity > 64) {
                opacity = 64;
            }
            opacity = (OBJ_MINE_DATA(obj)->opacity * opacity) >> 8;
            gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
            if (mine->state != MINE_ARMED && mine->state != MINE_EXPLODE) {
                gDPSetPrimColor((*dList)++, 0, 0, 0, 255, 0, opacity);
            } else {
                gDPSetPrimColor((*dList)++, 0, 0, 255, 0, 0, opacity);
            }
            trans.rotation.y_rotation = -0x8000 - camera->trans.rotation.y_rotation;
            trans.rotation.x_rotation = 0;
            trans.rotation.z_rotation = 0;
            camPushModelMtx(dList, mtx, &trans, 1.0f, 0.0f);
            gSPDmaOffsets((*dList)++, 0, OS_K0_TO_PHYSICAL(modInst->unk4));
            gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
            gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->unk78));
            texDPInit(dList);
            trans.rotation.y_rotation = -0x8000 - camera->trans.rotation.y_rotation;
            trans.rotation.x_rotation = 0x4000;
            trans.rotation.z_rotation = 0;
            camPushModelMtx(dList, mtx, &trans, 1.0f, 0.0f);
            gSPDmaOffsets((*dList)++, 0, OS_K0_TO_PHYSICAL(modInst->unk4));
            gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
            gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->unk78));
            texDPInit(dList);
            gSPDmaOffsets((*dList)++, 0, 0);
            camRestoreModelMtx(dList);
            texDPInit(dList);
            gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        }
    }
}

void minePushMtx(Gfx **dList, Mtx **mtx, Object *obj) {
    Mine *mine;

    mine = (Mine *) obj->racer;
    camPushFloatModelMtx(dList, mtx, mine->modelMtx);
}
