// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define controlEmptyPlayersHand rl_controlEmptyPlayersHand
#define objFreeObject rl_objFreeObject
#define objMoveXYZ rl_objMoveXYZ
#define trackNearestIntersection rl_trackNearestIntersection
#define mathMtxXFMF rl_mathMtxXFMF
#define partUpdateTriggers rl_partUpdateTriggers
#define amSndPlayXYZ rl_amSndPlayXYZ
#define trackLightMove rl_trackLightMove
#define hitBridgeMoveWith rl_hitBridgeMoveWith

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#define SOUND_FLARE_EXTINGUISHED 0x214

#define SURFACE_EXTINGUISHES 0x2000

// Behaviours of the objects a flare can land on.
#define BEHAVIOR_REJECTS_FLARE 7
#define BEHAVIOR_BRIDGE 0x37
#define BEHAVIOR_TIMED 0x4E

typedef struct FlareEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ u8 padE;
    /* 0x0F */ u8 lifetime; // Tenths of a second.
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *holder;
} FlareEntry;

typedef struct Flare {
    /* 0x00 */ Object *holder; // Player still carrying the flare.
    /* 0x04 */ void *trackLight;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ Object *target; // Object the flare is attached to.
    /* 0x10 */ Vec3f offset;   // Position relative to the target.
    /* 0x1C */ s16 landed;
    /* 0x1E */ s16 lifetime;
} Flare;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ Object *object;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec3f normal;
    /* 0x1C */ u8 pad1C[0x8];
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

// Movement state at Object + 0x5C. Two inverse matrices are followed by two forward matrices.
typedef struct FlareTargetMotion {
    /* 0x000 */ Matrix inverse[2];
    /* 0x080 */ Matrix matrices[2];
    /* 0x100 */ u8 pad100[0x24];
    /* 0x124 */ s16 rotationZ;
    /* 0x126 */ s16 rotationX;
    /* 0x128 */ s16 rotationY;
    /* 0x12A */ u8 pad12A;
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ s16 active;
} FlareTargetMotion;

#define OBJ_MOTION(obj) ((FlareTargetMotion *) (obj)->unk5C)

s32 __MODULE00096 = 96;

extern s32 rl___MODULE00096;

void controlEmptyPlayersHand(Object *player);
void objFreeObject(Object *obj);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void partUpdateTriggers(Object *obj, s32 updateRate);
void trackLightMove(void *trackLight, f32 x, f32 y, f32 z);
void hitBridgeMoveWith(Object *bridge, f32 *offsetX, f32 *offsetY, f32 *offsetZ, f32 *x, f32 *y, f32 *z);
f32 rl_sqrtf(f32 value);

void flareInit(Object *obj, FlareEntry *entry) {
    Flare *flare;

    flare = (Flare *) obj->racer;
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->segment.unk24 = -entry->speed;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.rotation.z_rotation = 0;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    flare->trackLight = NULL;
    flare->unk8 = 0;
    flare->landed = FALSE;
#ifdef VERSION_pal
    flare->lifetime = entry->lifetime * 5;
#else
    flare->lifetime = entry->lifetime * 6;
#endif
    flare->holder = entry->holder;
}

void flareControl(Object *obj, s32 updateRate) {
    TrackIntersection hit;
    Vec3f oldPosition;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 scale;
    f32 rate;
    Flare *flare;
    Object *target;
    FlareTargetMotion *motion;

    flare = (Flare *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00096, 2, 2);
    if (flare->lifetime == 0) {
        if (flare->holder != NULL) {
            controlEmptyPlayersHand(flare->holder);
        }
        objFreeObject(obj);
        return;
    }
    if (flare->lifetime <= updateRate) {
        rate = flare->lifetime;
        flare->lifetime = 0;
    } else {
        flare->lifetime -= updateRate;
        rate = updateRate;
    }
    if (flare->holder == NULL) {
        if (!flare->landed) {
            oldPosition.x = obj->segment.trans.x_position;
            oldPosition.y = obj->segment.trans.y_position;
            oldPosition.z = obj->segment.trans.z_position;
            obj->segment.trans.rotation.x_rotation += updateRate << 10;
            obj->segment.trans.rotation.y_rotation += updateRate << 11;
#if defined(VERSION_pal) || defined(VERSION_jpn)
#ifdef VERSION_pal
            dy = obj->segment.unk20 * rate + -0.05f * rate * rate * 1.44f;
            obj->segment.unk20 += -0.1f * rate * 1.2f;
#else
            dy = obj->segment.unk20 * rate + -0.05f * rate * rate;
            obj->segment.unk20 += -0.1f * rate;
#endif
            dx = obj->segment.unk1C * rate;
            dz = obj->segment.unk24 * rate;
            objMoveXYZ(obj, dx, dy, dz);
#else
            dx = obj->segment.unk1C * rate;
            dy = obj->segment.unk20 * rate + -0.05f * rate * rate;
            dz = obj->segment.unk24 * rate;
            objMoveXYZ(obj, dx, dy, dz);
            obj->segment.unk20 += -0.1f * rate;
#endif
            if ((flare->landed =
                     trackNearestIntersection(obj, &oldPosition, &obj->segment.trans.position, &hit, 0, 0))) {
                scale = obj->segment.unk1C * obj->segment.unk1C + obj->segment.unk20 * obj->segment.unk20 +
                        obj->segment.unk24 * obj->segment.unk24;
                if (scale > 0.0f) {
                    scale = 1.0f / rl_sqrtf(scale);
                }
                dx = hit.position.x - obj->segment.unk1C * scale - obj->segment.trans.x_position;
                dy = hit.position.y - obj->segment.unk20 * scale - obj->segment.trans.y_position;
                dz = hit.position.z - obj->segment.unk24 * scale - obj->segment.trans.z_position;
                objMoveXYZ(obj, dx, dy, dz);
                flare->target = hit.object;
                if (flare->target != NULL) {
                    if (flare->target->behaviorId == BEHAVIOR_REJECTS_FLARE) {
                        flare->target = NULL;
                        flare->lifetime = 10;
                    } else {
                        motion = OBJ_MOTION(flare->target);
                        mathMtxXFMF(motion->inverse[motion->matrixIndex], obj->segment.trans.x_position,
                                    obj->segment.trans.y_position, obj->segment.trans.z_position, &flare->offset.x,
                                    &flare->offset.y, &flare->offset.z);
                    }
                } else if (hit.surfaceFlags & SURFACE_EXTINGUISHES) {
                    obj->segment.trans.rotation.x_rotation = 0;
                    obj->segment.trans.rotation.z_rotation = 0;
                    obj->unk84 = 6;
                    partUpdateTriggers(obj, updateRate);
                    objFreeObject(obj);
                    amSndPlayXYZ(SOUND_FLARE_EXTINGUISHED, obj->segment.trans.x_position,
                                 obj->segment.trans.y_position, obj->segment.trans.z_position, 4, NULL);
                    return;
                } else if (hit.unk28 == 3) {
                    obj->segment.unk1C = hit.normal.x * 8.0f;
                    obj->segment.unk20 = hit.normal.y;
                    obj->segment.unk24 = hit.normal.z * 8.0f;
                    flare->landed = FALSE;
                }
            }
            if (flare->trackLight != NULL) {
                trackLightMove(flare->trackLight, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position);
            }
            obj->unk84 = 1;
            partUpdateTriggers(obj, updateRate);
        } else if (flare->target != NULL) {
            target = flare->target;
            motion = OBJ_MOTION(target);
            if (target->behaviorId == BEHAVIOR_BRIDGE) {
                hitBridgeMoveWith(target, &flare->offset.x, &flare->offset.y, &flare->offset.z,
                                  &obj->segment.trans.x_position, &obj->segment.trans.y_position,
                                  &obj->segment.trans.z_position);
            } else if (target->behaviorId == BEHAVIOR_TIMED) {
                if (target->unk88 <= 0) {
                    flare->target = NULL;
                    flare->landed = FALSE;
                    obj->segment.unk1C = 0.0f;
                    obj->segment.unk20 = 0.0f;
                    obj->segment.unk24 = 0.0f;
                }
            } else if (motion->active) {
                mathMtxXFMF(motion->matrices[motion->matrixIndex], flare->offset.x, flare->offset.y, flare->offset.z,
                            &dx, &dy, &dz);
                obj->segment.trans.rotation.y_rotation += target->segment.trans.rotation.y_rotation - motion->rotationY;
                obj->segment.trans.rotation.x_rotation += target->segment.trans.rotation.x_rotation - motion->rotationX;
                obj->segment.trans.rotation.z_rotation += target->segment.trans.rotation.z_rotation - motion->rotationZ;
                objMoveXYZ(obj, dx - obj->segment.trans.x_position, dy - obj->segment.trans.y_position,
                           dz - obj->segment.trans.z_position);
            }
            if (flare->trackLight != NULL) {
                trackLightMove(flare->trackLight, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position);
            }
        }
    }
}

void flareThrow(Object *obj, s16 rotationY, s16 rotationX, f32 speed) {
    Flare *flare;

    flare = (Flare *) obj->racer;
    flare->holder = NULL;
    obj->segment.trans.rotation.y_rotation = rotationY;
    obj->segment.trans.rotation.x_rotation = rotationX;
    obj->segment.unk24 = -speed;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
}
