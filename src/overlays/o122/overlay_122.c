// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define objFreeObject rl_objFreeObject
#define objTvTimes rl_objTvTimes
#define hitInitObjectHit rl_hitInitObjectHit
#define GetAutoAimTarget rl_GetAutoAimTarget
#define objRegisterDependancy rl_objRegisterDependancy
#define objRemoveDependancy rl_objRemoveDependancy
#define GetBaddyData rl_GetBaddyData
#define SquaddieLightAndAnimate rl_SquaddieLightAndAnimate
#define mathMtxXFMF rl_mathMtxXFMF
#define mathMtxCatF rl_mathMtxCatF
#define mathRnd rl_mathRnd
#define mathDiffAngle rl_mathDiffAngle
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define matrixYaw rl_matrixYaw
#define Arctanf rl_Arctanf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define sqrtf rl_sqrtf
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define hitBridgeMoveWith rl_hitBridgeMoveWith
#define objMoveXYZ rl_objMoveXYZ
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define amSndPlayXYZ rl_amSndPlayXYZ
#define partUpdateTriggers rl_partUpdateTriggers
#define GetRange rl_GetRange
#define camPushFloatModelMtx rl_camPushFloatModelMtx

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#define BEHAVIOR_PLAYER 0x01
#define BEHAVIOR_SQUADDIE 0x18
#define BEHAVIOR_BRIDGE 0x37
#define BEHAVIOR_4E 0x4E
#define BEHAVIOR_57 0x57
#define BEHAVIOR_5A 0x5A
#define BEHAVIOR_SHURIKEN 0x99

#define SHURIKEN_MAX 10
#define SHURIKEN_DAMAGE 0xA00
#define SHURIKEN_LIFETIME 600
#define SHURIKEN_SPIN 0x1D6B
#define SHURIKEN_MAX_TURN 1500
#define SHURIKEN_SURFACES 0xCE000000
#define SHURIKEN_SOUND_STICK 0x9A

#define SHURIKEN_STUCK 0x01
#define SHURIKEN_NEW 0x02
#define SHURIKEN_RETURNING 0x04
#define SHURIKEN_NO_TARGET 0x08
#define SHURIKEN_BOUNCED 0x20

#define HEADER_DEFLECTS 0x8000
#define SURFACE_FLAG_400 0x400
#define SURFACE_FLAG_2000 0x2000
#define SURFACE_TYPE_3 3

/* State at Object + 0x68. hit.c shares the owner, target and flags. */
typedef struct Shuriken {
    /* 0x00 */ Object *owner;
    /* 0x04 */ Object *target;
    /* 0x08 */ Vec3f prevPosition;
    /* 0x14 */ Vec3f acceleration;
    /* 0x20 */ u8 pad20[0x4];
    /* 0x24 */ f32 turn;
    /* 0x28 */ f32 prevTurn;
    /* 0x2C */ u8 pad2C[0x4];
    /* 0x30 */ Object *stuckObj;
    /* 0x34 */ Matrix stuckMtx; // Relative to stuckObj. The last row is the position.
    /* 0x74 */ s16 unk74;
    /* 0x76 */ s16 prevYaw;
    /* 0x78 */ s16 spin;
    /* 0x7A */ Vec3s tumble;
    /* 0x80 */ u16 lifetime;
    /* 0x82 */ u8 flags;
    /* 0x84 */ u32 age;
} Shuriken;

typedef struct ShurikenEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0C */ Object *owner;
} ShurikenEntry;

/* Collision state at Object + 0x5C. */
typedef struct ShurikenStuckState {
    /* 0x000 */ Matrix inverse[2];
    /* 0x080 */ Matrix matrices[2];
    /* 0x100 */ u8 pad100[0x2A];
    /* 0x12A */ s8 unk12A;
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ s16 valid;
    /* 0x12E */ u8 pad12E[0x2];
    /* 0x130 */ s16 unk130;
} ShurikenStuckState;

/* Squaddie type data returned by GetBaddyData. */
typedef struct ShurikenBaddyData {
    /* 0x00 */ u8 pad0[0x36];
    /* 0x36 */ u8 targetMatrix;
} ShurikenBaddyData;

typedef struct ShurikenModel {
    /* 0x00 */ u8 pad0[0xB];
    /* 0x0B */ s8 matrixIndex;
    /* 0x0C */ u8 padC[0x4];
    /* 0x10 */ f32 *matrices[2]; // Flat 4x4 matrices
} ShurikenModel;

typedef struct ShurikenCollision {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
} ShurikenCollision;

typedef struct ShurikenHeader {
    /* 0x00 */ u8 pad0[0x50];
    /* 0x50 */ ShurikenCollision *collision;
} ShurikenHeader;

typedef struct TrackIntersect {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 unk10[4];
    /* 0x20 */ s32 flags;
    /* 0x24 */ u8 surface;
    /* 0x25 */ u8 pad25[0x3];
} TrackIntersect;

// The particle triggers to run. particles.c declares this mask as unsigned.
#define OBJ_TRIGGER_MASK(obj) (*(u32 *) &(obj)->unk84)
#define OBJ_STUCK(obj) ((ShurikenStuckState *) (obj)->unk5C)
#define OBJ_MODELS(obj) ((ShurikenModel **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_COLLISION(obj) (((ShurikenHeader *) (obj)->segment.header)->collision)

s32 __MODULE00122 = 122;

const char D_overlay_122_000010C0_1FC8FA8[] = "GNL:NULL Target\n";

extern s32 rl___MODULE00122; // The same word, reached through the import table.

void matrixYaw(s16 angle, Matrix mtx);
void objFreeObject(Object *obj);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 arg10, u16 flags);
Object *GetAutoAimTarget(Object *obj, u8 *sphere);
void objRegisterDependancy(Object *obj, Object *target);
void objRemoveDependancy(Object *obj);
ShurikenBaddyData *GetBaddyData(Object *obj);
void SquaddieLightAndAnimate(Object *obj);
void hitBridgeMoveWith(Object *bridge, f32 *offsetX, f32 *offsetY, f32 *offsetZ, f32 *x, f32 *y, f32 *z);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void partUpdateTriggers(Object *obj, s32 updateRate);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix mf);

// This exported function is also called through the import table.
extern void rl_ShirukenBounce(Object *obj, Shuriken *shuriken);

void ShirukenInit(Object *obj, ShurikenEntry *entry) {
    Shuriken *shuriken;
    s32 first;
    s32 last;
    s32 i;
    s32 count;
    u32 maxAge;
    u8 sphere;
    Object **objects;
    Object *other;
    Object *oldest;

    shuriken = (Shuriken *) obj->racer;
    count = 0;
    maxAge = 0;
    objects = objGetObjList(&first, &last);
    for (i = first; i < last; i++) {
        other = objects[i];
        if (other->behaviorId == BEHAVIOR_SHURIKEN && !other->unkA0) {
            count++;
            if (((Shuriken *) other->racer)->age > maxAge) {
                oldest = other;
                maxAge = ((Shuriken *) other->racer)->age;
            }
        }
    }
    if (count > SHURIKEN_MAX) {
        objFreeObject(oldest);
    }
    shuriken->flags = SHURIKEN_NEW;
    shuriken->prevPosition.x = obj->segment.trans.x_position;
    shuriken->prevPosition.y = obj->segment.trans.y_position;
    shuriken->prevPosition.z = obj->segment.trans.z_position;
    shuriken->unk74 = 0;
    shuriken->acceleration.x = 0.0f;
    shuriken->acceleration.y = 0.0f;
    shuriken->acceleration.z = 0.0f;
    shuriken->turn = 0.0f;
    shuriken->prevTurn = 0.0f;
    shuriken->owner = entry->owner;
    shuriken->lifetime = objTvTimes(SHURIKEN_LIFETIME);
    shuriken->age = 0;
    hitInitObjectHit(obj, SHURIKEN_DAMAGE, 1, 2, 0, 0, 0, 16.0f, 16.0f, 1.0f, 0.75f, 0x11);
    obj->unk7C[0] |= 2;
    shuriken->target = GetAutoAimTarget(shuriken->owner, &sphere);
    if (shuriken->target != NULL) {
        objRegisterDependancy(obj, shuriken->target);
    } else {
        shuriken->flags |= SHURIKEN_NO_TARGET;
    }
}

/**
 * Find the point on an object that the shuriken should fly towards. Returns FALSE once the object has gone.
 */
s32 shirukenGetTargetPoint(Object *target, f32 *x, f32 *y, f32 *z) {
    ShurikenBaddyData *baddy;
    ShurikenModel *model;

    if (target == NULL || target->unkA0) {
        return FALSE;
    }
    if (target->behaviorId == BEHAVIOR_SQUADDIE) {
        baddy = GetBaddyData(target);
        if (baddy != NULL) {
            SquaddieLightAndAnimate(target);
            model = OBJ_MODELS(target)[OBJ_MODEL_INDEX(target)];
            mathMtxXFMF((f32(*)[4]) & model->matrices[model->matrixIndex][baddy->targetMatrix * 16], 0.0f, 0.0f, 0.0f,
                        x, y, z);
        } else {
            *x = target->segment.trans.x_position;
            *y = target->segment.trans.y_position + 40.0f;
            *z = target->segment.trans.z_position;
        }
    } else if (target->behaviorId == BEHAVIOR_PLAYER || target->behaviorId == BEHAVIOR_5A) {
        *x = target->segment.trans.x_position;
        *y = target->segment.trans.y_position + (target->unk4C->unk28 * 0.75f);
        *z = target->segment.trans.z_position;
    } else {
        *x = target->segment.trans.x_position;
        *y = target->segment.trans.y_position;
        *z = target->segment.trans.z_position;
    }
    return TRUE;
}

void ShirukenControl(Object *obj, s32 updateRate) {
    Shuriken *shuriken;
    Object *stuckObj;
    ShurikenStuckState *stuck;
    f32 range;
    f32 delta;
    s32 turnDiff;
    f32 *offset;
    TrackIntersect hit;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 accelX;
    f32 accelZ;
    s16 yaw;
    s16 oldYaw;
    s16 diff;
    f32 speed;
    f32 x;
    f32 y;
    f32 z;
    Matrix mtx;

    delta = updateRate;
    shuriken = (Shuriken *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00122, 2, 2);
    shuriken->age++;
    if (obj->unk4C->unk6 != SHURIKEN_DAMAGE) {
        obj->unk4C->unk6 = SHURIKEN_DAMAGE;
        shuriken->flags &= ~SHURIKEN_STUCK;
        shuriken->flags |= SHURIKEN_BOUNCED;
    }
    if (shuriken->flags & SHURIKEN_STUCK) {
        if (shuriken->stuckObj != NULL) {
            stuckObj = shuriken->stuckObj;
            offset = shuriken->stuckMtx[3];
            stuck = OBJ_STUCK(stuckObj);
            if (stuckObj->behaviorId == BEHAVIOR_BRIDGE) {
                hitBridgeMoveWith(stuckObj, &offset[0], &offset[1], &offset[2], &obj->segment.trans.x_position,
                                  &obj->segment.trans.y_position, &obj->segment.trans.z_position);
            } else if (stuck->valid) {
                mathMtxXFMF(stuck->matrices[stuck->matrixIndex], offset[0], offset[1], offset[2], &x, &y, &z);
                objMoveXYZ(obj, x - obj->segment.trans.x_position, y - obj->segment.trans.y_position,
                           z - obj->segment.trans.z_position);
            }
        }
    } else if (shuriken->flags & SHURIKEN_BOUNCED) {
        if (!(obj->unk7C[0] & 2)) {
            obj->segment.trans.rotation.y_rotation += shuriken->tumble.x;
            obj->segment.trans.rotation.x_rotation += shuriken->tumble.y;
            obj->segment.trans.rotation.z_rotation += shuriken->tumble.z;
        }
    } else {
        shuriken->spin += SHURIKEN_SPIN;
        shuriken->prevPosition.x = obj->segment.trans.x_position;
        shuriken->prevPosition.y = obj->segment.trans.y_position;
        shuriken->prevPosition.z = obj->segment.trans.z_position;
        objMoveXYZ(obj, obj->segment.unk1C * delta, obj->segment.unk20 * delta, obj->segment.unk24 * delta);
        trackMakePolylist(1, &shuriken->prevPosition, &obj->segment.trans.position, &OBJ_COLLISION(obj)->radius,
                          SHURIKEN_SURFACES, 0, 0);
        if (trackGetIntersect(obj, &shuriken->prevPosition, &obj->segment.trans.position, OBJ_COLLISION(obj)->radius,
                              OBJ_COLLISION(obj)->surface, &hit)) {
            if (hit.obj != NULL && (hit.obj->segment.header->unk14 & HEADER_DEFLECTS)) {
                rl_ShirukenBounce(obj, shuriken);
            } else if (hit.obj != NULL && hit.obj->behaviorId == BEHAVIOR_4E) {
                hit.obj->unk88 = 1;
                OBJ_STUCK(hit.obj)->unk130 = 10;
                OBJ_STUCK(hit.obj)->unk12A = 1;
            } else if (hit.obj != NULL && hit.obj->behaviorId == BEHAVIOR_57) {
                hit.obj->unk4C->unk6 = 0;
                objRemoveDependancy(obj);
                shuriken->target = shuriken->owner;
                shuriken->flags |= SHURIKEN_RETURNING;
            } else if (hit.flags & SURFACE_FLAG_400) {
                rl_ShirukenBounce(obj, shuriken);
                obj->segment.unk1C = 0;
                obj->segment.unk20 = 0;
                obj->segment.unk24 = 0;
            } else if (hit.flags & SURFACE_FLAG_2000) {
                shuriken->flags |= SHURIKEN_BOUNCED;
                shuriken->target = NULL;
                obj->unk7C[0] &= ~2;
                shuriken->tumble.x = mathRnd(-1000, 1000);
                shuriken->tumble.y = mathRnd(-1000, 1000);
                shuriken->tumble.z = mathRnd(-1000, 1000);
            } else if (hit.surface == SURFACE_TYPE_3) {
                shuriken->flags |= SHURIKEN_BOUNCED;
                shuriken->target = NULL;
                obj->unk7C[0] &= ~2;
                shuriken->tumble.x = mathRnd(-5000, 5000);
                shuriken->tumble.y = mathRnd(-5000, 5000);
                shuriken->tumble.z = mathRnd(-5000, 5000);
                obj->segment.unk1C = hit.normal.x * 3.0f;
                obj->segment.unk20 = hit.normal.y * 3.0f;
                obj->segment.unk24 = hit.normal.z * 3.0f;
            } else {
                obj->segment.unk1C = 0.0f;
                obj->segment.unk20 = 0.0f;
                obj->segment.unk24 = 0.0f;
                shuriken->stuckObj = hit.obj;
                if (shuriken->stuckObj != NULL) {
                    stuck = OBJ_STUCK(shuriken->stuckObj);
                    matrix_SCL_RPY_XYZ(&obj->segment.trans, mtx);
                    matrixYaw(shuriken->spin, mtx);
                    mathMtxCatF(mtx, stuck->inverse[stuck->matrixIndex], shuriken->stuckMtx);
                }
                if (!(shuriken->flags & SHURIKEN_STUCK)) {
                    amSndPlayXYZ(SHURIKEN_SOUND_STICK, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                }
                shuriken->flags |= SHURIKEN_STUCK;
                shuriken->flags &= ~SHURIKEN_NO_TARGET;
            }
        }
        if (shuriken->target == NULL) {
            OBJ_TRIGGER_MASK(obj) = 1;
            partUpdateTriggers(obj, updateRate);
            if (!(shuriken->flags & SHURIKEN_STUCK)) {
                obj->segment.trans.rotation.y_rotation = Arctanf(obj->segment.unk1C, obj->segment.unk24);
                obj->segment.trans.rotation.x_rotation =
                    -Arctanf(obj->segment.unk20, sqrtf((obj->segment.unk1C * obj->segment.unk1C) +
                                                       (obj->segment.unk24 * obj->segment.unk24)));
            }
        } else {
            if (!shirukenGetTargetPoint(shuriken->target, &x, &y, &z)) {
                objRemoveDependancy(obj);
                shuriken->flags |= SHURIKEN_RETURNING;
                shuriken->target = shuriken->owner;
                x = shuriken->target->segment.trans.x_position;
                y = shuriken->target->segment.trans.y_position + (shuriken->target->unk4C->unk28 * 0.75f);
                z = shuriken->target->segment.trans.z_position;
            }
            range = GetRange(obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, x, y, z);
            if (!(shuriken->flags & SHURIKEN_NO_TARGET)) {
                dx = x - obj->segment.trans.x_position;
                dy = y - obj->segment.trans.y_position;
                dz = z - obj->segment.trans.z_position;
                if (range != 0.0f) {
                    dx /= range;
                    dy /= range;
                    dz /= range;
                }
                dx *= 5.5f;
                dy *= 5.5f;
                dz *= 5.5f;
                accelX = (dx - obj->segment.unk1C) * 0.27f;
                accelZ = (dz - obj->segment.unk24) * 0.27f;
                shuriken->acceleration.x += (accelX - shuriken->acceleration.x) * 0.17f;
                shuriken->acceleration.z += (accelZ - shuriken->acceleration.z) * 0.17f;
                oldYaw = Arctanf(obj->segment.unk1C, obj->segment.unk24);
                dx = obj->segment.unk1C + shuriken->acceleration.x;
                dz = obj->segment.unk24 + shuriken->acceleration.z;
                yaw = Arctanf(dx, dz);
                speed = sqrtf((dx * dx) + (dz * dz));
                diff = mathDiffAngle(oldYaw, yaw);
                if (diff > SHURIKEN_MAX_TURN) {
                    diff = SHURIKEN_MAX_TURN;
                } else if (diff < -SHURIKEN_MAX_TURN) {
                    diff = -SHURIKEN_MAX_TURN;
                }
                yaw = oldYaw + diff;
                if (speed < 4.0f) {
                    speed = 4.0f;
                }
                obj->segment.unk1C = Sinf(yaw) * speed;
                obj->segment.unk24 = Cosf(yaw) * speed;
                if (shuriken->flags & SHURIKEN_NEW) {
                    diff = 0;
                } else {
                    diff = mathDiffAngle(yaw, shuriken->prevYaw);
                }
                obj->segment.trans.rotation.y_rotation = Arctanf(obj->segment.unk1C, obj->segment.unk24);
                obj->segment.trans.rotation.z_rotation = diff * 10;
                obj->segment.trans.rotation.x_rotation =
                    -Arctanf(obj->segment.unk20, sqrtf((obj->segment.unk1C * obj->segment.unk1C) +
                                                       (obj->segment.unk24 * obj->segment.unk24)));
                if (diff < 0) {
                    shuriken->turn = -diff;
                } else {
                    shuriken->turn = diff;
                }
                if (shuriken->flags & SHURIKEN_NEW) {
                    shuriken->acceleration.y = 0.0f;
                } else {
                    shuriken->turn = shuriken->prevTurn + ((shuriken->turn - shuriken->prevTurn) * 0.5f);
                    turnDiff = mathDiffAngle((s32) shuriken->prevTurn, (s32) shuriken->turn);
                    shuriken->acceleration.y = (dy - obj->segment.unk20) + (turnDiff * 0.01f);
                }
                if (shuriken->acceleration.y >= 0.0f) {
                    shuriken->acceleration.y = sqrtf(shuriken->acceleration.y);
                } else {
                    shuriken->acceleration.y = -sqrtf(-shuriken->acceleration.y);
                }
                obj->segment.unk20 += shuriken->acceleration.y;
                shuriken->prevYaw = yaw;
                shuriken->flags &= ~SHURIKEN_NEW;
                shuriken->prevTurn = shuriken->turn;
                if (updateRate >= shuriken->lifetime) {
                    objRemoveDependancy(obj);
                    shuriken->target = shuriken->owner;
                    shuriken->flags |= SHURIKEN_RETURNING;
                } else {
                    shuriken->lifetime -= updateRate;
                }
            }
            OBJ_TRIGGER_MASK(obj) = 1;
            partUpdateTriggers(obj, updateRate);
        }
    }
}

void ShirukenPushMtx(Gfx **dList, Mtx **mtx, Object *obj) {
    Shuriken *shuriken;
    Object *stuckObj;
    Matrix mf;
    ShurikenStuckState *stuck;

    shuriken = (Shuriken *) obj->racer;
    stuckObj = shuriken->stuckObj;
    if (stuckObj != NULL && stuckObj->behaviorId != BEHAVIOR_BRIDGE) {
        stuck = OBJ_STUCK(stuckObj);
        mathMtxCatF(shuriken->stuckMtx, stuck->matrices[stuck->matrixIndex], mf);
        camPushFloatModelMtx(dList, mtx, mf);
    } else {
        matrix_SCL_RPY_XYZ(&obj->segment.trans, mf);
        matrixYaw(shuriken->spin, mf);
        camPushFloatModelMtx(dList, mtx, mf);
    }
}

void ShirukenBounce(Object *obj, Shuriken *shuriken) {
    shuriken->target = shuriken->owner;
    shuriken->flags |= SHURIKEN_BOUNCED;
    obj->unk7C[0] &= ~2;
    obj->segment.unk1C *= -0.5f;
    obj->segment.unk20 = mathRnd(0, 5);
    obj->segment.unk24 *= -0.5f;
    shuriken->tumble.x = mathRnd(-5000, 5000);
    shuriken->tumble.y = mathRnd(-5000, 5000);
    shuriken->tumble.z = mathRnd(-5000, 5000);
}
