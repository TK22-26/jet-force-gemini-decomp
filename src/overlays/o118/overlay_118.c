// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define hitInitObjectHit rl_hitInitObjectHit
#define objGetPlayerNo rl_objGetPlayerNo
#define mathRnd rl_mathRnd
#define sparkAdd rl_sparkAdd
#define animseqPlay rl_animseqPlay
#define animseqPause rl_animseqPause
#define animseqStartPath rl_animseqStartPath
#define animseqStopPath rl_animseqStopPath
#define animseqHoldPath rl_animseqHoldPath
#define animseqSetupGroup rl_animseqSetupGroup
#define amSndPlay rl_amSndPlay
#define robotUpdateObjectives rl_robotUpdateObjectives
#define objAnimDframe rl_objAnimDframe
#define fxFadeOn rl_fxFadeOn
#define setupClearScreen rl_setupClearScreen
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define robotMission rl_robotMission
#define robotFinished rl_robotFinished

#include "common.h"
#include "anim.h"
#include "audio.h"
#include "fx.h"
#include "math/math.h"
#include "objects.h"

#define BEHAVIOR_ROBOT 2
#define OBJECT_ANIMATED_COLLECTABLE 0x2C5

#define SOUND_TARGET_DESTROYED 0x22
#define SOUND_ROBOT_COLLECT 0x8A

#define ROBOTCHECK_FINISH 255

// Values passed to robotUpdateObjectives.
typedef enum RobotObjective {
    ROBOT_OBJECTIVE_COLLECT,
    ROBOT_OBJECTIVE_TARGET,
    ROBOT_OBJECTIVE_CHECK
} RobotObjective;

// What happens to the animation sequence when a target is destroyed.
typedef enum RobotTargetAction {
    ROBOTTARGET_PLAY,
    ROBOTTARGET_PAUSE,
    ROBOTTARGET_START_PATH,
    ROBOTTARGET_STOP_PATH,
    ROBOTTARGET_HOLD_PATH,
    ROBOTTARGET_SETUP_GROUP
} RobotTargetAction;

typedef struct RobotTargetEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 objective;
    /* 0x0B */ u8 health;
    /* 0x0C */ u8 sparkCount;
    /* 0x0D */ u8 changeModel;
    /* 0x0E */ u8 rotationY;
    /* 0x0F */ u8 rotationX;
    /* 0x10 */ u8 action;
    /* 0x11 */ u8 path;
} RobotTargetEntry;

// Stored inside the object at 0x88.
typedef struct RobotTarget {
    /* 0x00 */ u8 objective;
    /* 0x01 */ u8 health;
    /* 0x02 */ u8 sparkCount;
    /* 0x03 */ u8 changeModel;
    /* 0x04 */ u8 action;
    /* 0x05 */ u8 path;
    /* 0x06 */ s16 opacity;
} RobotTarget;

typedef struct RobotCollectableEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 objective;
    /* 0x0B */ u8 radius;
} RobotCollectableEntry;

// Stored inside the object at 0x88.
typedef struct RobotCollectable {
    /* 0x00 */ f32 radius;
    /* 0x04 */ s16 objective;
    /* 0x06 */ s16 opacity; // Fades to zero once collected.
} RobotCollectable;

typedef struct RobotCheckEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 objective;
    /* 0x0B */ u8 type;
    /* 0x0C */ u8 radius;
    /* 0x0D */ u8 rotationY;
    /* 0x0E */ u8 rotationX;
} RobotCheckEntry;

// The robot must be behind this plane and inside the radius.
typedef struct RobotCheck {
    /* 0x00 */ Vec3f normal;
    /* 0x0C */ f32 distance;
    /* 0x10 */ f32 radius;
    /* 0x14 */ s16 objective;
    /* 0x16 */ s16 type;
} RobotCheck;

typedef struct RobotPlayer {
    /* 0x000 */ u8 pad0[0x10D];
    /* 0x10D */ u8 robotActive;
    /* 0x10E */ u8 pad10E[0x50C - 0x10E];
    /* 0x50C */ Object *robot;
} RobotPlayer;

typedef struct Robot {
    /* 0x00 */ Vec3f position;
} Robot;

// Parameters read by sparkAdd.
typedef struct SparkParams {
    /* 0x00 */ s16 rotationY;
    /* 0x02 */ s16 rotationX;
    /* 0x04 */ f32 speed;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ f32 length;
    /* 0x18 */ s16 textureId;
    /* 0x1A */ u8 duration;
    /* 0x1B */ u8 opacity;
    /* 0x1C */ u32 startColour;
    /* 0x20 */ u32 endColour;
} SparkParams;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define TARGET_DATA(obj) ((RobotTarget *) &(obj)->unk88)
#define COLLECTABLE_DATA(obj) ((RobotCollectable *) &(obj)->unk88)

#if defined(VERSION_jpn)
UnkScreenStruct gCollectFlash = { 64, 95, 95, 95, 10, 0 };
#elif defined(VERSION_pal)
UnkScreenStruct gCollectFlash = { 64, 255, 255, 255, 5, 0 };
#else
UnkScreenStruct gCollectFlash = { 64, 255, 255, 255, 6, 0 };
#endif

extern u8 robotMission;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
Object *objGetPlayerNo(s32 playerNo);
void *sparkAdd(SparkParams *params);
void animseqPlay(void);
void animseqPause(void);
void animseqStartPath(u8 pathId);
void animseqStopPath(u8 pathId);
void animseqHoldPath(u8 pathId);
void robotUpdateObjectives(s32 objective, s32 type);
void robotFinished(RobotPlayer *player);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);

// Find the robot in the object list.
Object *robotcollectableFindRobot(void) {
    s32 first;
    s32 last;
    Object *robot;
    Object **objList;

    robot = NULL;
    objList = objGetObjList(&first, &last);
    for (; first < last; first++) {
        if (objList[first]->behaviorId == BEHAVIOR_ROBOT) {
            robot = objList[first];
        }
    }
    return robot;
}

void robottargetInit(Object *obj, RobotTargetEntry *entry) {
    RobotTarget *target;

    target = TARGET_DATA(obj);
    target->objective = entry->objective;
    target->health = entry->health;
    target->sparkCount = entry->sparkCount;
    target->changeModel = entry->changeModel;
    target->action = entry->action;
    target->path = entry->path;
    target->opacity = 255;
    obj->segment.trans.rotation.y_rotation = entry->rotationY << 8;
    obj->segment.trans.rotation.x_rotation = entry->rotationX << 8;
    OBJ_MODEL_INDEX(obj) = 0;
    hitInitObjectHit(obj, target->health << 8, 0, 8, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
}

void robottargetControl(Object *obj, s32 updateRate) {
    s32 i;
    SparkParams spark;
    ObjectHit *hit;
    Object *player;
    RobotPlayer *playerData;
    RobotTarget *target;

    target = TARGET_DATA(obj);
    hit = obj->unk4C;
    if (hit != NULL && obj->unk5C != NULL && hit->unk6 > 0) {
        player = objGetPlayerNo(0);
        if (player != NULL) {
            playerData = (RobotPlayer *) player->racer;
            if (playerData != NULL && playerData->robotActive == TRUE) {
                hit->unk6 -= obj->unk5C->unk130;
            }
        }
        if (hit->unk6 <= 0) {
            if (target->changeModel) {
                OBJ_MODEL_INDEX(obj) = 1;
            }
            i = target->sparkCount;
            if (i) {
                spark.position.x = obj->segment.trans.x_position;
                spark.position.y = obj->segment.trans.y_position;
                spark.position.z = obj->segment.trans.z_position;
                spark.textureId = 20;
                spark.duration = 10;
                spark.opacity = 255;
                spark.startColour = 0xFFFF80FF;
                spark.endColour = 0xFF0000FF;
                while (i--) {
                    spark.rotationY = mathRnd(-0x8000, 0x7FFF);
                    spark.rotationX = mathRnd(-0x3000, 0x3C00);
                    spark.speed = mathRnd(70, 90) * 0.1f;
                    spark.length = mathRnd(25, 50) * 0.1f;
                    sparkAdd(&spark);
                }
            }
            switch (target->action) {
                case ROBOTTARGET_PLAY:
                    animseqPlay();
                    break;
                case ROBOTTARGET_PAUSE:
                    animseqPause();
                    break;
                case ROBOTTARGET_START_PATH:
                    animseqStartPath(target->path);
                    break;
                case ROBOTTARGET_STOP_PATH:
                    animseqStopPath(target->path);
                    break;
                case ROBOTTARGET_HOLD_PATH:
                    animseqHoldPath(target->path);
                    break;
                case ROBOTTARGET_SETUP_GROUP:
                    animseqSetupGroup(target->path);
                    break;
            }
            hit->unk6 = 0;
            amSndPlay(SOUND_TARGET_DESTROYED, NULL);
            robotUpdateObjectives(target->objective, ROBOT_OBJECTIVE_TARGET);
        }
    }
}

void robotcollectableInit(Object *obj, RobotCollectableEntry *entry) {
    RobotCollectable *collectable;

    collectable = COLLECTABLE_DATA(obj);
    collectable->radius = (u32) entry->radius;
    collectable->objective = entry->objective;
    collectable->opacity = 255;
}

void robotcollectableControl(Object *obj, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 radius;
    Object *robotObj;
    Object *player;
    RobotPlayer *playerData;
    Robot *robot;
    RobotCollectable *collectable;

    collectable = COLLECTABLE_DATA(obj);
    if (collectable->opacity == 255) {
        if (obj->unk4A == OBJECT_ANIMATED_COLLECTABLE) {
            objAnimDframe(obj, 0.01f, updateRate);
        } else {
            obj->segment.trans.rotation.y_rotation += updateRate << 8;
        }
        robotObj = NULL;
        player = objGetPlayerNo(0);
        if (player != NULL) {
            playerData = (RobotPlayer *) player->racer;
            if (playerData != NULL && playerData->robotActive == TRUE) {
                robotObj = robotcollectableFindRobot();
            }
        }
        if (robotObj != NULL) {
            robot = (Robot *) robotObj->racer;
            radius = collectable->radius;
            radius *= radius;
            dx = obj->segment.trans.x_position - robot->position.x;
            dy = obj->segment.trans.y_position - robot->position.y;
            dz = obj->segment.trans.z_position - robot->position.z;
            distance = dx * dx + dy * dy + dz * dz;
            if (distance < radius) {
                if (!fxFadeOn()) {
                    setupClearScreen(&gCollectFlash);
                }
                amSndPlay(SOUND_ROBOT_COLLECT, NULL);
                robotUpdateObjectives(collectable->objective, ROBOT_OBJECTIVE_COLLECT);
                collectable->opacity -= updateRate << 4;
            }
        }
    } else if (collectable->opacity > 0) {
        if (obj->unk4A == OBJECT_ANIMATED_COLLECTABLE) {
            objAnimDframe(obj, 0.01f, updateRate);
        } else {
            obj->segment.trans.rotation.y_rotation += updateRate << 8;
        }
        collectable->opacity -= updateRate << 4;
        if (collectable->opacity < 0) {
            collectable->opacity = 0;
        }
    }
}

void robotcheckInit(Object *obj, RobotCheckEntry *entry) {
    RobotCheck *check;

    check = (RobotCheck *) obj->racer;
    obj->segment.trans.scale = (u32) entry->radius * 0.04f;
    obj->segment.trans.rotation.y_rotation = entry->rotationY << 10;
    obj->segment.trans.rotation.x_rotation = entry->rotationX << 10;
    obj->segment.trans.rotation.z_rotation = 0;
    check->normal.x = Sinf(obj->segment.trans.rotation.y_rotation) * Cosf(obj->segment.trans.rotation.x_rotation);
    check->normal.y = -Sinf(obj->segment.trans.rotation.x_rotation);
    check->normal.z = Cosf(obj->segment.trans.rotation.y_rotation) * Cosf(obj->segment.trans.rotation.x_rotation);
    check->distance = -(check->normal.x * obj->segment.trans.x_position +
                        check->normal.y * obj->segment.trans.y_position +
                        check->normal.z * obj->segment.trans.z_position);
    check->radius = entry->radius * 4;
    check->objective = entry->objective;
    check->type = entry->type;
}

void robotcheckControl(Object *obj, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 radiusSquared;
    f32 side;
    Object *player;
    Object *robot;
    RobotPlayer *playerData;
    RobotCheck *check;
    f32 x;
    f32 y;
    f32 z;

    check = (RobotCheck *) obj->racer;
    if (robotMission && check->type != 0) {
        player = objGetPlayerNo(0);
        if (player != NULL) {
            playerData = (RobotPlayer *) player->racer;
            robot = playerData->robot;
            if (robot != NULL) {
                x = robot->segment.trans.x_position;
                dx = x - obj->segment.trans.x_position;
                y = robot->segment.trans.y_position;
                dy = y - obj->segment.trans.y_position;
                z = robot->segment.trans.z_position;
                dz = z - obj->segment.trans.z_position;
                radiusSquared = check->radius * check->radius;
                distance = dx * dx + dy * dy + dz * dz;
                if (distance < radiusSquared) {
                    side = check->normal.x * x + check->normal.y * y + check->normal.z * z + check->distance;
                    if (side < 0.0f) {
                        robotUpdateObjectives(check->objective, ROBOT_OBJECTIVE_CHECK);
                        if (check->type == ROBOTCHECK_FINISH && playerData->robotActive == TRUE) {
                            robotFinished(playerData);
                        }
                    }
                }
            }
        }
    }
}
