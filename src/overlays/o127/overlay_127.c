// RunLink resolves these imports on load. Keep the original header prototypes.
#define objAnimSetMove rl_objAnimSetMove
#define hitInitObjectHit rl_hitInitObjectHit
#define objGetPlayerNo rl_objGetPlayerNo
#define objFreeObject rl_objFreeObject
#define joyGetPressed rl_joyGetPressed
#define mainPauseDisable rl_mainPauseDisable
#define objAnimDframe rl_objAnimDframe
#define amSndPlay rl_amSndPlay
#define amSndStop rl_amSndStop
#define hinttextStart rl_hinttextStart
#define hinttextStop rl_hinttextStop
#define hinttextActive rl_hinttextActive
#define partUpdateTriggers rl_partUpdateTriggers
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mathOneFloatPY rl_mathOneFloatPY
#define objMoveXYZnocheck rl_objMoveXYZnocheck
#define objMoveXYZ rl_objMoveXYZ
#define pointListRPY rl_pointListRPY
#define Powerf rl_Powerf
#define objGetObjList rl_objGetObjList
#define camGetPtr rl_camGetPtr
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define dAngle rl_dAngle

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "joy.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"

#ifdef VERSION_pal
// PAL RunLink 2152 and 2153. The VI subtracts both borders from its height.
extern s8 rl_D_800FE70B;
extern u8 rl_D_800FE70C;
#endif

#define TERMINAL_RANGE 10000.0f // Squared distance
#define TERMINAL_MAX_HEIGHT 8.0f
#define TERMINAL_MAX_ANGLE 0x1555 // 30 degrees
#define TERMINAL_SCREEN_TEXTURE 7
#define TERMINAL_PAUSE_TIME 10

#define BEHAVIOR_HOLOGRAM 126
#define OBJECT_FLAG_HIDDEN 0x400

#define SOUND_TERMINAL_SPIN 446
#define SOUND_TERMINAL_BEEP 447

typedef enum TerminalState {
    TERMINAL_IDLE,
    TERMINAL_OPENING,
    TERMINAL_SPIN_UP,
    TERMINAL_SPIN_DOWN,
    TERMINAL_MESSAGE,
    TERMINAL_CLOSING
} TerminalState;

typedef struct TerminalEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 hintId;
    /* 0x0B */ u8 yaw;
} TerminalEntry;

typedef struct Terminal {
    /* 0x00 */ u8 state;
    /* 0x01 */ u8 hintId;
    /* 0x02 */ s16 timer;
    /* 0x04 */ f32 animSpeed;
    /* 0x08 */ Object *hologram;
    /* 0x0C */ s32 orbitAngle;
    /* 0x10 */ s32 orbitSpeed;
    /* 0x14 */ f32 acceleration;
    /* 0x18 */ f32 speed;
    /* 0x1C */ SoundHandle sound;
} Terminal;

// Stored inside the hologram object at 0x88.
typedef struct Hologram {
    /* 0x00 */ s32 bobAngle;
    /* 0x04 */ s32 visibleTimer;
} Hologram;

#define HOLOGRAM_DATA(obj) ((Hologram *) &(obj)->unk88)
#define OBJ_MODEL_INSTANCES(obj) ((ModelInstance_JFG **) (obj)->sprites)

const char D_overlay_127_00001150_1FCCDA0[] = "Range %.1f, Dy %.1f, Angle %04x\n";

static f32 sOriginX;
static f32 sOriginY;
static f32 sOriginZ;
static f32 sFocusX;
static f32 sFocusY;
static f32 sFocusZ;
static f32 sStartDistance;
static f32 sStartHeight;
static s16 sStartAngle;
static s16 sStartYaw;
static s16 sStartPitch;
static s16 sStartRoll;
static f32 sDistance;
static f32 sHeight;
static s16 sAngle;
static f32 sGoalDistance;
static f32 sGoalHeight;
static s16 sGoalAngle;
static f32 sMoveEase;
static f32 sTurnEase;
static s32 sLookAtFocus;

s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
Object *objGetPlayerNo(s32 playerNo);
void objFreeObject(Object *obj);
void mainPauseDisable(s32 time);
void hinttextStart(s32 hintId, s32 arg1);
void hinttextStop(void);
s32 hinttextActive(void);
void partUpdateTriggers(Object *obj, s32 updateRate);
void objMoveXYZnocheck(void);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);

// This exported function is also called through the import table.
extern void rl_terminalCameraInit(Object *obj);

void terminalUpdateScreen(Object *obj, s32 updateRate);

void terminalGetActivationArea(Object *obj, ControlPlayer *player, f32 *x, f32 *y, f32 *z, f32 *range) {
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    *range = TERMINAL_RANGE;
}

void terminalInit(Object *obj, TerminalEntry *entry) {
    Terminal *terminal;

    terminal = (Terminal *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->yaw << 8;
    terminal->state = TERMINAL_IDLE;
    terminal->hintId = entry->hintId;
    terminal->timer = 0;
    terminal->hologram = NULL;
    terminal->orbitAngle = 0;
    terminal->orbitSpeed = 0;
    terminal->sound = NULL;
    terminal->speed = 0.0f;
    terminal->acceleration = 0.0f;
    objAnimSetMove(obj, 0, 0.0f);
    objAnimSetMove(obj, 0, 0.0f);
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 4.0f, 4.0f, -1.0f, 1.0f, 1);
}

void terminalControl(Object *obj, s32 updateRate) {
    s32 first;
    s32 last;
    Object **objects;
    s32 i;
    Terminal *terminal;
    f32 x;
    f32 y;
    f32 z;
    s16 angle;
    f32 blend;
    f32 range;
    f32 offset[3];
    s32 follow;
    Object *hologram;
    Object *player;
    ControlPlayer *playerData;
    s32 count;

    player = objGetPlayerNo(0);
    if (player == NULL) {
        objFreeObject(obj);
        return;
    }
    terminal = (Terminal *) obj->racer;
    playerData = (ControlPlayer *) player->racer;
    obj->unk84 = 0;
    switch (terminal->state) {
        case TERMINAL_IDLE:
            if (joyGetPressed(0) & A_BUTTON) {
                terminalGetActivationArea(obj, playerData, &x, &y, &z, &range);
                x -= player->segment.trans.x_position;
                y -= player->segment.trans.y_position;
                z -= player->segment.trans.z_position;
                angle = player->segment.trans.rotation.y_rotation - obj->segment.trans.rotation.y_rotation - 0x8000;
                if ((x * x) + (z * z) < range && y >= -TERMINAL_MAX_HEIGHT && y <= TERMINAL_MAX_HEIGHT &&
                    angle >= -TERMINAL_MAX_ANGLE && angle <= TERMINAL_MAX_ANGLE) {
                    terminal->state = TERMINAL_OPENING;
                    rl_terminalCameraInit(obj);
                    mainPauseDisable(TERMINAL_PAUSE_TIME);
                    playerData->unk1F9 = 2;
                    objAnimSetMove(obj, 0, 0.0f);
                }
            }
            break;
        case TERMINAL_OPENING:
            mainPauseDisable(TERMINAL_PAUSE_TIME);
            objAnimDframe(obj, 0.0084f, updateRate);
            if (obj->segment.unk28 == 1.0f) {
                terminal->state = TERMINAL_SPIN_UP;
                terminal->timer = 120;
                terminal->animSpeed = 0.001f;
                objAnimSetMove(obj, 1, 0.0f);
            }
#ifdef VERSION_pal
            if (rl_D_800FE70B < 20) {
                rl_D_800FE70B += updateRate;
                if (rl_D_800FE70B > 20) {
                    rl_D_800FE70B = 20;
                }
                rl_D_800FE70C = TRUE;
            }
#endif
            break;
        case TERMINAL_SPIN_UP:
            mainPauseDisable(TERMINAL_PAUSE_TIME);
            objAnimDframe(obj, terminal->animSpeed, updateRate);
            terminal->animSpeed += 0.0002f * updateRate;
            if (terminal->animSpeed > 0.015f) {
                terminal->animSpeed = 0.015f;
            }
            if (terminal->animSpeed > 0.008f) {
                obj->unk84 = 1;
                if (terminal->sound == NULL) {
                    amSndPlay(SOUND_TERMINAL_SPIN, &terminal->sound);
                }
            }
            terminal->timer -= updateRate;
            if (terminal->timer <= 0) {
                terminal->state = TERMINAL_SPIN_DOWN;
                terminal->timer = 128;
                terminal->orbitAngle = 0;
                terminal->orbitSpeed = 255;
                if (terminal->sound != NULL) {
                    amSndStop(terminal->sound);
                }
                amSndPlay(SOUND_TERMINAL_BEEP, NULL);
            }
            break;
        case TERMINAL_SPIN_DOWN:
            mainPauseDisable(TERMINAL_PAUSE_TIME);
            objAnimDframe(obj, terminal->animSpeed, updateRate);
            terminal->animSpeed -= 0.0002f * updateRate;
            if (terminal->animSpeed < 0.005f) {
                terminal->animSpeed = 0.005f;
            }
            if (terminal->animSpeed > 0.008f) {
                obj->unk84 = 1;
            }
            terminal->timer -= updateRate;
            if (terminal->timer <= 0) {
                terminal->state = TERMINAL_MESSAGE;
                hinttextStart(terminal->hintId, 0);
            }
            break;
        case TERMINAL_MESSAGE:
            mainPauseDisable(TERMINAL_PAUSE_TIME);
            objAnimDframe(obj, terminal->animSpeed, updateRate);
            if (joyGetPressed(0) & START_BUTTON) {
                hinttextStop();
            }
            if (!hinttextActive()) {
                terminal->state = TERMINAL_CLOSING;
                objAnimSetMove(obj, 2, 1.0f);
                sGoalDistance = sStartDistance;
                sGoalHeight = sStartHeight;
                sGoalAngle = sStartAngle;
                sMoveEase = 0.95f;
                sTurnEase = 0.95f;
                sLookAtFocus = FALSE;
                terminal->speed = 0.0f;
                terminal->acceleration = 0.0f;
                amSndPlay(SOUND_TERMINAL_BEEP, NULL);
            }
            break;
        case TERMINAL_CLOSING:
            mainPauseDisable(TERMINAL_PAUSE_TIME);
            objAnimDframe(obj, -0.0084f, updateRate);
#ifdef VERSION_pal
            if (rl_D_800FE70B > 0) {
                rl_D_800FE70B -= updateRate;
                if (rl_D_800FE70B < 0) {
                    rl_D_800FE70B = 0;
                }
                rl_D_800FE70C = TRUE;
            }
#endif
            if (obj->segment.unk28 == 0.0f) {
                terminal->state = TERMINAL_IDLE;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                playerData->unk1F9 = 3;
#else
                playerData->unk1F9 = 0;
#endif
            }
            break;
    }
    partUpdateTriggers(obj, updateRate);
    hologram = terminal->hologram;
    if (hologram != NULL) {
        if (terminal->state == TERMINAL_SPIN_DOWN || terminal->state == TERMINAL_MESSAGE) {
            hologram->segment.trans.rotation.y_rotation = obj->segment.trans.rotation.y_rotation;
            hologram->segment.trans.rotation.x_rotation = -0x800;
            hologram->segment.trans.rotation.z_rotation = 0;
            hologram->unk84 = 0;
            if (terminal->orbitSpeed > 0) {
                i = updateRate * 2;
                while (i--) {
                    if (terminal->orbitAngle < 0xC000) {
                        terminal->orbitAngle += 0x100;
                        hologram->unk84 = 1;
                    } else if (terminal->orbitSpeed > 0) {
                        terminal->orbitAngle += terminal->orbitSpeed;
                        terminal->orbitSpeed -= 2;
                    }
                }
                offset[0] = Sinf(terminal->orbitAngle) * -85.0f;
                offset[1] = (Cosf((terminal->orbitAngle * 3) >> 2) * 55.0f) + 100.0f;
                offset[2] = (Cosf(terminal->orbitAngle) * 85.0f) + -35.0f;
                blend = 0.0f;
                hologram->segment.trans.rotation.y_rotation =
                    hologram->segment.trans.rotation.y_rotation - terminal->orbitAngle + (terminal->orbitSpeed << 6);
                hologram->segment.trans.rotation.z_rotation -= terminal->orbitSpeed << 4;
            } else {
                objAnimDframe(hologram, -0.0167f, updateRate);
                offset[0] = 0.0f;
                offset[1] = (Sinf(HOLOGRAM_DATA(hologram)->bobAngle) * 8.0f) + 100.0f;
                offset[2] = 50.0f;
                blend = 0.95f;
            }
            hologram->segment.trans.flags &= ~OBJECT_FLAG_HIDDEN;
            HOLOGRAM_DATA(hologram)->bobAngle += updateRate << 8;
            HOLOGRAM_DATA(hologram)->visibleTimer += updateRate << 2;
            if (HOLOGRAM_DATA(hologram)->visibleTimer > 255) {
                HOLOGRAM_DATA(hologram)->visibleTimer = 255;
            }
            partUpdateTriggers(hologram, updateRate);
            follow = TRUE;
        } else if (HOLOGRAM_DATA(hologram)->visibleTimer != 0) {
            i = updateRate;
            while (i--) {
                terminal->acceleration += 0.05f;
                terminal->speed += terminal->acceleration;
                hologram->segment.trans.rotation.x_rotation += 0x40;
                if (hologram->segment.trans.rotation.x_rotation > 0x4000) {
                    hologram->segment.trans.rotation.x_rotation = 0x4000;
                }
                if (terminal->speed > 5.0f) {
                    terminal->speed = 5.0f;
                }
            }
            offset[2] = -terminal->speed * updateRate;
            mathOneFloatPY(&hologram->segment.trans.rotation, (Vec3f *) offset);
            objMoveXYZnocheck();
            objMoveXYZ(hologram, offset[0], offset[1], offset[2]);
            HOLOGRAM_DATA(hologram)->visibleTimer -= updateRate * 2;
            if (HOLOGRAM_DATA(hologram)->visibleTimer <= 0) {
                HOLOGRAM_DATA(hologram)->visibleTimer = 0;
                hologram->segment.trans.flags |= OBJECT_FLAG_HIDDEN;
            }
            hologram->unk84 = 1;
            partUpdateTriggers(hologram, updateRate);
            follow = FALSE;
            objAnimDframe(hologram, 0.0167f, updateRate);
        } else {
            HOLOGRAM_DATA(hologram)->bobAngle = 0;
            HOLOGRAM_DATA(hologram)->visibleTimer = 0;
            hologram->segment.unk28 = 1.0f;
            follow = FALSE;
        }
        if (follow) {
            pointListRPY(1, &obj->segment.trans.rotation, offset, offset);
            x = offset[0] + obj->segment.trans.x_position;
            y = offset[1] + obj->segment.trans.y_position;
            z = offset[2] + obj->segment.trans.z_position;
            blend = 1.0f - Powerf(blend, updateRate);
            objMoveXYZnocheck();
            objMoveXYZ(hologram, (x - hologram->segment.trans.x_position) * blend,
                       (y - hologram->segment.trans.y_position) * blend,
                       (z - hologram->segment.trans.z_position) * blend);
        }
    } else {
        objects = objGetObjList(&first, &last);
        while (first < last) {
            hologram = objects[first++];
            if (hologram->behaviorId == BEHAVIOR_HOLOGRAM) {
                terminal->hologram = hologram;
                HOLOGRAM_DATA(hologram)->visibleTimer = 0;
                break;
            }
        }
    }
    terminalUpdateScreen(obj, updateRate);
}

void terminalCameraInit(Object *obj) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 offset[3];
    Camera *camera;

    camera = camGetPtr();
    offset[0] = 0.0f;
    offset[1] = 70.0f;
    offset[2] = -40.0f;
    pointListRPY(1, &obj->segment.trans.rotation, offset, offset);
    sFocusX = offset[0] + obj->segment.trans.x_position;
    sFocusY = offset[1] + obj->segment.trans.y_position;
    sFocusZ = offset[2] + obj->segment.trans.z_position;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 0.0f;
    pointListRPY(1, &obj->segment.trans.rotation, offset, offset);
    sOriginX = offset[0] + obj->segment.trans.x_position;
    sOriginY = offset[1] + obj->segment.trans.y_position;
    sOriginZ = offset[2] + obj->segment.trans.z_position;
    dx = camera->trans.x_position - sOriginX;
    dy = camera->trans.y_position - sOriginY;
    dz = camera->trans.z_position - sOriginZ;
    sStartDistance = sqrtf((dx * dx) + (dz * dz));
    sStartHeight = dy;
    sStartAngle = 0x8000 - Arctanf(dx, dz);
    sStartYaw = camera->trans.rotation.y_rotation;
    sStartPitch = camera->trans.rotation.x_rotation;
    sStartRoll = camera->trans.rotation.z_rotation;
    sDistance = sStartDistance;
    sHeight = sStartHeight;
    sAngle = sStartAngle;
    sGoalDistance = 200.0f;
    sGoalHeight = 100.0f;
    sGoalAngle = 0x2800 - obj->segment.trans.rotation.y_rotation;
    sMoveEase = 0.975f;
    sTurnEase = 0.9f;
    sLookAtFocus = TRUE;
}

void terminalCameraUpdate(Camera *camera, s32 updateRate) {
    s16 roll;
    s16 pitch;
    s16 yaw;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 blend;

    blend = 1.0f - Powerf(sMoveEase, updateRate);
    sDistance += (sGoalDistance - sDistance) * blend;
    sHeight += (sGoalHeight - sHeight) * blend;
    sAngle = dAngle(sAngle, sGoalAngle, blend);
    Sinf(sAngle);
    Cosf(sAngle);
    camera->trans.x_position = (Sinf(sAngle) * sDistance) + sOriginX;
    camera->trans.y_position = sOriginY + sHeight;
    camera->trans.z_position = sOriginZ - (Cosf(sAngle) * sDistance);
    if (sLookAtFocus) {
        dx = camera->trans.x_position - sFocusX;
        dy = camera->trans.y_position - sFocusY;
        dz = camera->trans.z_position - sFocusZ;
        yaw = 0x8000 - Arctanf(dx, dz);
        pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
        roll = 0;
    } else {
        yaw = sStartYaw;
        pitch = sStartPitch;
        roll = sStartRoll;
    }
    blend = 1.0f - Powerf(sTurnEase, updateRate);
    camera->trans.rotation.y_rotation = dAngle(camera->trans.rotation.y_rotation, yaw, blend);
    camera->trans.rotation.x_rotation = dAngle(camera->trans.rotation.x_rotation, pitch, blend);
    camera->trans.rotation.z_rotation = dAngle(camera->trans.rotation.z_rotation, roll, blend);
}

// Scrolls the screen texture while the terminal is idle. Otherwise the texture is moved back to its first repeat
// and the screen shows its other animation frame.
void terminalUpdateScreen(Object *obj, s32 updateRate) {
    ModelInstance_JFG *instance;
    ObjectModel_JFG *model;
    Terminal *terminal;
    TextureHeader *texture;
    s32 mask;
    ModelBatch *batch;
    s32 v2;
    s32 v1;
    s32 batchCount;
    s32 triangleCount;
    ModelTextureState *textureState;
    Triangle *triangle;
    s32 scroll;

    terminal = (Terminal *) obj->racer;
    instance = OBJ_MODEL_INSTANCES(obj)[0];
    model = instance->objModel;
    texture = model->textures[TERMINAL_SCREEN_TEXTURE].texture;
    mask = (texture->height << 5) - 1;
    scroll = updateRate << 4;
    batch = model->batches;
    batchCount = model->numberOfBatches;
    while (batchCount--) {
        if (batch->textureIndex == TERMINAL_SCREEN_TEXTURE) {
            triangle = &model->unk20[batch->facesOffset];
            triangleCount = batch[1].facesOffset - batch->facesOffset;
            while (triangleCount--) {
                if (terminal->state == TERMINAL_IDLE) {
                    v1 = triangle->uv1.v - triangle->uv0.v;
                    v2 = triangle->uv2.v - triangle->uv0.v;
                    triangle->uv0.v = (triangle->uv0.v + scroll) & mask;
                    triangle->uv1.v = triangle->uv0.v + v1;
                    triangle->uv2.v = triangle->uv0.v + v2;
                } else {
                    v1 = triangle->uv0.v;
                    if (triangle->uv1.v < v1) {
                        v1 = triangle->uv1.v;
                    }
                    // Original bug: v2 is a leftover delta here. The lowest coordinate is in v1.
                    if (triangle->uv2.v < v2) {
                        v2 = triangle->uv2.v;
                    }
                    triangle->uv0.v -= v1;
                    triangle->uv1.v -= v1;
                    triangle->uv2.v -= v1;
                }
                triangle++;
            }
        }
        batch++;
    }
    updateRate = model->unk2C;
    textureState = instance->unk74;
    while (updateRate--) {
        if (((u32) textureState->unk4 & 0xFF) == TERMINAL_SCREEN_TEXTURE) {
            if (terminal->state == TERMINAL_IDLE) {
                textureState->unk0 = 0;
            } else {
                textureState->unk0 = 0x100;
            }
        }
        textureState++;
    }
}
