// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define animseqWhichPathHasObject rl_animseqWhichPathHasObject
#define objAnimSetMove rl_objAnimSetMove
#define levelGetLevel rl_levelGetLevel
#define trackGetFog rl_trackGetFog
#define trackSetFog rl_trackSetFog
#define joyGetStickX rl_joyGetStickX
#define joyGetPressed rl_joyGetPressed
#define camSetNo rl_camSetNo
#define camGetPtr rl_camGetPtr
#define camGetFOV rl_camGetFOV
#define camSetFOV rl_camSetFOV
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define Powerf rl_Powerf
#define mathRnd rl_mathRnd
#define dAngle rl_dAngle
#define amSndStop rl_amSndStop
#define amSndPlay rl_amSndPlay
#define amSndSetVol rl_amSndSetVol
#define amSndSetPitchDirect rl_amSndSetPitchDirect
#define mainGetGame rl_mainGetGame
#define mainGetGameFlag rl_mainGetGameFlag
#define otherScreen rl_otherScreen

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "audio.h"
#include "camera.h"
#include "enums.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"

#define MENU_CAM_BEHAVIOR 0x46
#define MENU_CAM_FOCUS_BEHAVIOR 0x47
#define MENU_CAM_LINKED_BEHAVIOR 0x23
#define MENU_CAM_FOCUS_COUNT 8

#define MENU_CAM_REVERSE 1
#define MENU_CAM_ZOOMED 2
#define MENU_CAM_CHOSEN 4

/* The path record returned by animseqWhichPathHasObject. */
typedef struct MenuCamPath {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 speed;
} MenuCamPath;

typedef struct MenuCamFocusEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u8 selectAnim;
    /* 0x0B */ u8 selectSpeed;
    /* 0x0C */ u8 idleAnim;
    /* 0x0D */ u8 idleSpeed;
    /* 0x0E */ u8 index;
    /* 0x0F */ u8 padF;
    /* 0x10 */ s16 yaw;
    /* 0x12 */ s16 pitch;
    /* 0x14 */ s16 orbit;
    /* 0x16 */ s16 screenX;
    /* 0x18 */ s16 screenY;
    /* 0x1A */ s16 screenWidth;
    /* 0x1C */ u8 chosenAnim;
    /* 0x1D */ u8 chosenSpeed;
} MenuCamFocusEntry;

typedef struct MenuCamFocus {
    /* 0x00 */ Object *obj;
    /* 0x04 */ MenuCamPath *path;
} MenuCamFocus;

typedef struct MenuCamEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 zoomRadius;
    /* 0x0C */ u16 radius;
    /* 0x0E */ s16 zoomHeight;
    /* 0x10 */ s16 height;
    /* 0x12 */ s16 idleRadius;
    /* 0x14 */ s16 idleHeight;
    /* 0x16 */ s16 targetHeight;
    /* 0x18 */ u8 fogRed;
    /* 0x19 */ u8 fogGreen;
    /* 0x1A */ u8 fogBlue;
    /* 0x1C */ s16 fogNear;
    /* 0x1E */ s16 fogFar;
    /* 0x20 */ s16 linkId;
} MenuCamEntry;

typedef struct MenuCam {
    /* 0x00 */ s32 flags;
    /* 0x04 */ Object *focus[MENU_CAM_FOCUS_COUNT];
    /* 0x24 */ f32 zoom;
    /* 0x28 */ f32 idle;
    /* 0x2C */ f32 chosen;
    /* 0x30 */ s32 fogNear; // Fog values are 12.20 fixed point
    /* 0x34 */ s32 fogFar;
    /* 0x38 */ s32 fogRed;
    /* 0x3C */ s32 fogGreen;
    /* 0x40 */ s32 fogBlue;
    /* 0x44 */ SoundHandle sound;
    /* 0x48 */ s16 fogUnk18;
    /* 0x4A */ s16 yaw;
    /* 0x4C */ s16 targetYaw;
    /* 0x4E */ s16 targetPitch;
    /* 0x50 */ u8 initialised;
    /* 0x51 */ s8 current;
    /* 0x52 */ s8 last;
    /* 0x53 */ s8 inputDelay;
    /* 0x54 */ s8 idleDelay;
    /* 0x55 */ s8 fogUnk33;
    /* 0x56 */ u8 moving;
} MenuCam;

/* State of the objects that menuCamControl resets when a choice is made. */
typedef struct MenuCamLinked {
    /* 0x00 */ s16 linkId;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
} MenuCamLinked;

typedef struct MenuCamTV {
    /* 0x00 */ Object *menuCam;
    /* 0x04 */ s16 screenX;
    /* 0x06 */ s16 screenY;
    /* 0x08 */ s16 screenWidth;
    /* 0x0A */ s16 noiseDelay;
    /* 0x0C */ s16 noise;
    /* 0x10 */ SoundHandle sound;
} MenuCamTV;

typedef struct ArmModelTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ u8 pad4[4];
} ArmModelTexture;

typedef struct ArmModel {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ ArmModelTexture *textures;
    /* 0x1C */ u8 pad1C[0x10];
    /* 0x2C */ u8 animatedCount;
} ArmModel;

typedef struct ArmTextureAnim {
    /* 0x00 */ s16 frame;
    /* 0x02 */ s16 nextFrame;
    /* 0x04 */ s32 flags; // Texture index in the low byte
} ArmTextureAnim;

typedef struct ArmModelInstance {
    /* 0x00 */ ArmModel *model;
    /* 0x04 */ u8 pad4[7];
    /* 0x0B */ s8 bufferIndex;
    /* 0x0C */ u8 padC[0x68];
    /* 0x74 */ ArmTextureAnim *textureAnims;
    /* 0x78 */ s16 *offsets[2];
} ArmModelInstance;

typedef struct MultiCharArmEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 restYaw;
    /* 0x0C */ s16 raisedYaw;
    /* 0x0E */ u8 modelIndex;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ s16 switchRoll;
    /* 0x12 */ s16 roll;
} MultiCharArmEntry;

typedef struct MultiCharArm {
    /* 0x00 */ SoundHandle sound;
    /* 0x04 */ s16 restYaw;
    /* 0x06 */ s16 raisedYaw;
    /* 0x08 */ s16 roll;
    /* 0x0A */ s16 targetRoll;
    /* 0x0C */ s16 switchRoll;
    /* 0x0E */ s16 previousRoll;
    /* 0x10 */ u8 modelIndex;
    /* 0x11 */ u8 pad11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 status;
    /* 0x14 */ s8 character;
    /* 0x15 */ u8 pad15;
    /* 0x16 */ s8 direction;
    /* 0x17 */ u8 updatePicture;
    /* 0x18 */ u8 moving;
    /* 0x19 */ u8 smallPicture;
    /* 0x1A */ u8 firstPicture;
} MultiCharArm;

typedef struct MultiCharPicture {
    /* 0x00 */ s8 unk0;
    /* 0x01 */ s8 unk1;
    /* 0x02 */ u8 modelIndex;
    /* 0x03 */ u8 frame;
    /* 0x04 */ s32 flag;
} MultiCharPicture;

MultiCharPicture gMultiCharPictures[] = {
    { -1, -1, 0, 0, 0 },         { -1, -1, 0, 6, 0 },         { 0, 0, 0, 8, 1 << 0 },
    { 1, 0, 0, 10, 1 << 1 },     { 2, 0, 0, 12, 1 << 2 },     { 4, 0, 4, 0, 1 << 4 },
    { 5, 0, 4, 2, 1 << 5 },      { 6, 0, 4, 4, 1 << 6 },      { 0, 1, 4, 6, 1 << 8 },
    { 1, 1, 4, 8, 1 << 9 },      { 1, 3, 4, 10, 1 << 10 },    { 0, 3, 4, 12, 1 << 11 },
    { 0, 2, 8, 0, 1 << 12 },     { 1, 2, 8, 2, 1 << 13 },     { 1, 4, 8, 4, 1 << 14 },
    { 1, 5, 8, 6, 1 << 15 },     { 1, 6, 8, 8, 1 << 16 },     { 1, 7, 8, 10, 1 << 17 },
    { 1, 8, 8, 12, 1 << 18 },
};
s16 gMultiCharSmallFrames[] = { 0, 1, 2, -1, 3, 4, 5, -1 };
s32 gMenuCamCharacterFlags[] = { JUNO, VELA, LUPUS };
s32 gMenuCamDisableFlags[] = { DISABLE_JUNO_SELECT, DISABLE_VELA_SELECT, DISABLE_LUPUS_SELECT };

s16 gMultiCharArmTiltList[16];

extern s32 *otherScreen;

MenuCamPath *animseqWhichPathHasObject(Object *obj);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
void trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *unk18, u8 *r, u8 *g, u8 *b, s8 *unk33);
void trackSetFog(s32 fogIdx, s16 near, s16 far, s16 arg3, u8 red, u8 green, u8 blue, s8 arg7);
f32 camGetFOV(void);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);
void amSndSetVol(u16 index, ALSoundState *handle, u8 volume);
void amSndSetPitchDirect(ALSoundState *handle, f32 pitch);
s32 mainGetGameFlag(s32 flag);

// These two exported functions are also called through the import table.
extern s32 rl_menuCamSetFocus(Object *obj, s32 reverse);
extern Object *rl_menuCamGetObjPtr(void);

void multiCharArmSetPicture(Object *obj, s32 frame, s32 frameCount);

void menuCamFocusInit(Object *obj, void *entry) {
    MenuCamFocus *focus = (MenuCamFocus *) obj->racer;

    focus->obj = NULL;
}

void menuCamFocusControl(Object *obj, s32 updateRate) {
    MenuCamFocus *focus;
    f32 nearest;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    s32 first;
    s32 last;
    Object **objList;
    s32 i;
    Object *other;
    MenuCamFocusEntry *entry;
    MenuCamPath *path;

    focus = (MenuCamFocus *) obj->racer;
    entry = (MenuCamFocusEntry *) obj->segment.unk3C;
    if (focus->obj == NULL) {
        nearest = 1000000000.0f;
        objList = objGetObjList(&first, &last);
        for (i = first; i < last; i++) {
            other = objList[i];
            if (((u8 *) other->segment.header)[0x1B] == 8) {
                dx = obj->segment.trans.x_position - other->segment.trans.x_position;
                dy = obj->segment.trans.y_position - other->segment.trans.y_position;
                dz = obj->segment.trans.z_position - other->segment.trans.z_position;
                distance = (dx * dx) + (dy * dy) + (dz * dz);
                if (distance < nearest) {
                    focus->obj = other;
                    nearest = distance;
                }
            }
        }
        if (focus->obj != NULL) {
            path = animseqWhichPathHasObject(focus->obj);
            focus->path = path;
            objAnimSetMove(focus->obj, entry->idleAnim, 0.0f);
            path->speed = entry->idleSpeed / 255.0f;
        }
    }
}

void menuCamInit(Object *obj, void *entry) {
    MenuCam *menuCam = (MenuCam *) obj->racer;

    menuCam->yaw = 0;
    menuCam->initialised = FALSE;
    menuCam->idleDelay = 40;
    menuCam->idle = 0.0f;
}

void menuCamControl(Object *obj, s32 updateRate) {
    f32 fov;
    f32 targetFov;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 unused;
    f32 zoomX;
    f32 zoomY;
    f32 zoomZ;
    f32 x;
    f32 y;
    f32 z;
    f32 radius;
    s16 focusYaw;
    s16 yaw;
    s16 focusPitch;
    s16 pitch;
    s16 newYaw;
    s16 newPitch;
    s32 targetNear;
    s32 targetFar;
    s32 targetRed;
    s32 targetGreen;
    s32 targetBlue;
    s32 fogNear;
    s32 fogFar;
    s32 fogRed;
    s32 fogGreen;
    s32 fogBlue;
    s16 near;
    s16 far;
    u8 red;
    u8 green;
    u8 blue;
    s32 first;
    s32 last;
    Object **objList;
    s32 i;
    s32 index;
    f32 pitchScale;
    Object *other;
    s32 angle;
    s32 target;
    Object *animObj;
    MenuCamLinked *linked;
    MenuCam *menuCam;
    MenuCamEntry *entry;
    MenuCamFocusEntry *focusEntry;
    MenuCamFocus *focus;
    Camera *camera;
    LevelHeader *level;

    menuCam = (MenuCam *) obj->racer;
    entry = (MenuCamEntry *) obj->segment.unk3C;
    level = levelGetLevel();
    if (!menuCam->initialised) {
        objList = objGetObjList(&first, &last);
        for (index = first; index < last; index++) {
            other = objList[index];
            if (other->behaviorId == MENU_CAM_FOCUS_BEHAVIOR) {
                focusEntry = (MenuCamFocusEntry *) other->segment.unk3C;
                focus = (MenuCamFocus *) other->racer;
                menuCam->focus[focusEntry->index] = other;
                if (menuCam->last < focusEntry->index) {
                    menuCam->last = focusEntry->index;
                }
            }
        }
        menuCam->initialised = TRUE;
        rl_menuCamSetFocus(obj, 0);
        trackGetFog(0, &near, &far, &menuCam->fogUnk18, &red, &green, &blue, &menuCam->fogUnk33);
        menuCam->fogNear = near << 20;
        menuCam->fogFar = far << 20;
        menuCam->fogRed = red << 20;
        menuCam->fogGreen = green << 20;
        menuCam->fogBlue = blue << 20;
    }
    if (menuCam->inputDelay > 0) {
        menuCam->inputDelay -= updateRate;
    } else if (!(menuCam->flags & MENU_CAM_ZOOMED)) {
        if (joyGetStickX(0) < -32 || (joyGetPressed(0) & L_TRIG)) {
            if (rl_menuCamSetFocus(obj, 1)) {
                menuCam->inputDelay = 20;
                menuCam->idleDelay = 40;
            }
        } else if (joyGetStickX(0) > 32 || (joyGetPressed(0) & R_TRIG)) {
            if (rl_menuCamSetFocus(obj, 0)) {
                menuCam->inputDelay = 20;
                menuCam->idleDelay = 40;
            }
        } else if (joyGetStickX(0) > -8 && joyGetStickX(0) < 8) {
            menuCam->inputDelay = 0;
        }
    }
    if (menuCam->focus[menuCam->current] != NULL) {
        focus = (MenuCamFocus *) menuCam->focus[menuCam->current]->racer;
        focusEntry = (MenuCamFocusEntry *) menuCam->focus[menuCam->current]->segment.unk3C;
        animObj = focus->obj;
    } else {
        animObj = NULL;
    }
    if (focus->path != NULL) {
        if (joyGetPressed(0) & A_BUTTON) {
            if (menuCam->flags & MENU_CAM_ZOOMED) {
                if (!(menuCam->flags & MENU_CAM_CHOSEN)) {
                    menuCam->flags |= MENU_CAM_CHOSEN;
                    objAnimSetMove(animObj, focusEntry->chosenAnim, 0.0f);
                    focus->path->speed = focusEntry->chosenSpeed / 255.0f;
                    objList = objGetObjList(&first, &last);
                    for (index = first; index < last; index++) {
                        other = objList[index];
                        if (other->behaviorId == MENU_CAM_LINKED_BEHAVIOR) {
                            linked = (MenuCamLinked *) other->racer;
                            if (linked->linkId == entry->linkId) {
                                linked->unk4 = 0;
                                linked->unk6 = 0;
                            }
                        }
                    }
                }
            } else {
                menuCam->flags |= MENU_CAM_ZOOMED;
                if (animObj != NULL && focusEntry->selectAnim != ((s8 *) animObj)[0x3B]) {
                    objAnimSetMove(animObj, focusEntry->selectAnim, 0.0f);
                }
                focus->path->speed = focusEntry->selectSpeed / 255.0f;
            }
        } else if (joyGetPressed(0) & B_BUTTON) {
            if (!(menuCam->flags & MENU_CAM_CHOSEN)) {
                menuCam->flags &= ~MENU_CAM_ZOOMED;
                if (animObj != NULL && focusEntry->idleAnim != ((s8 *) animObj)[0x3B]) {
                    objAnimSetMove(animObj, focusEntry->idleAnim, 0.0f);
                }
                focus->path->speed = focusEntry->idleSpeed / 255.0f;
            }
        }
    }
    if (menuCam->flags & MENU_CAM_ZOOMED) {
        for (i = 0; i < updateRate; i++) {
            menuCam->zoom += (1.0f - menuCam->zoom) * 0.05f;
        }
    } else {
        for (i = 0; i < updateRate; i++) {
            menuCam->zoom += (0.0f - menuCam->zoom) * 0.05f;
        }
    }
    if (menuCam->flags & MENU_CAM_CHOSEN) {
        for (i = 0; i < updateRate; i++) {
            menuCam->chosen += (1.0f - menuCam->chosen) * 0.05f;
        }
    }
    camSetNo(0);
    camera = camGetPtr();
    if (menuCam->idleDelay > 0) {
        menuCam->idleDelay -= updateRate;
        for (i = 0; i < updateRate; i++) {
            menuCam->idle += (0.0f - menuCam->idle) * 0.05f;
        }
    } else {
        for (i = 0; i < updateRate; i++) {
            menuCam->idle += (1.0f - menuCam->idle) * 0.01f;
        }
    }
    radius = entry->radius + (entry->idleRadius - entry->radius) * menuCam->idle;
    x = Sinf(menuCam->yaw) * radius;
    y = entry->height + (entry->idleHeight - entry->height) * menuCam->idle;
    z = Cosf(menuCam->yaw) * radius;
    other = menuCam->focus[menuCam->current];
    focusEntry = (MenuCamFocusEntry *) other->segment.unk3C;
    zoomX = Sinf(menuCam->yaw + (1.0f - menuCam->chosen) * focusEntry->orbit) * entry->zoomRadius;
    zoomY = entry->zoomHeight;
    zoomZ = Cosf(menuCam->yaw + (1.0f - menuCam->chosen) * focusEntry->orbit) * entry->zoomRadius;
    camera->trans.x_position = menuCam->zoom * (zoomX - x) + x + obj->segment.trans.x_position;
    camera->trans.y_position = menuCam->zoom * (zoomY - y) + y + obj->segment.trans.y_position;
    camera->trans.z_position = menuCam->zoom * (zoomZ - z) + z + obj->segment.trans.z_position;
    fov = camGetFOV();
    if (!(menuCam->flags & MENU_CAM_ZOOMED)) {
        targetRed = level->fogR2 << 20;
        targetGreen = level->fogG2 << 20;
        targetBlue = level->fogB2 << 20;
        targetNear = level->fogNear2 << 20;
        targetFar = level->fogFar2 << 20;
        targetFov = level->camera_fov;
    } else {
        targetRed = entry->fogRed << 20;
        targetGreen = entry->fogGreen << 20;
        targetBlue = entry->fogBlue << 20;
        targetNear = entry->fogNear << 20;
        targetFar = entry->fogFar << 20;
        targetFov = 45.0f;
    }
    for (i = 0; i < updateRate; i++) {
        menuCam->fogNear += (targetNear - menuCam->fogNear) >> 5;
        menuCam->fogFar += (targetFar - menuCam->fogFar) >> 5;
        menuCam->fogRed += (targetRed - menuCam->fogRed) >> 5;
        menuCam->fogGreen += (targetGreen - menuCam->fogGreen) >> 5;
        fov += (targetFov - fov) * 0.125f;
        menuCam->fogBlue += (targetBlue - menuCam->fogBlue) >> 5;
    }
    fogNear = menuCam->fogNear >> 20;
    fogFar = menuCam->fogFar >> 20;
    fogRed = menuCam->fogRed >> 20;
    fogGreen = menuCam->fogGreen >> 20;
    fogBlue = menuCam->fogBlue >> 20;
    trackSetFog(0, fogNear, fogFar, menuCam->fogUnk18, fogRed, fogGreen, fogBlue, menuCam->fogUnk33);
    camSetFOV(fov, 1);
    focusYaw = focusEntry->yaw;
    focusPitch = focusEntry->pitch;
    focus = (MenuCamFocus *) other->racer;
    other = focus->obj;
    if (other == NULL) {
        other = menuCam->focus[menuCam->current];
    }
    dx = other->segment.trans.x_position - camera->trans.x_position;
    dy = other->segment.trans.y_position - camera->trans.y_position;
    dz = other->segment.trans.z_position - camera->trans.z_position;
    focusYaw -= Arctanf(dx, dz);
    focusPitch -= Arctanf(dy, sqrtf((dx * dx) + (dy * dy) + (dz * dz)));
    dx = obj->segment.trans.x_position - camera->trans.x_position;
    dy = obj->segment.trans.y_position + entry->targetHeight - camera->trans.y_position;
    dz = obj->segment.trans.z_position - camera->trans.z_position;
    yaw = -Arctanf(dx, dz);
    pitch = -Arctanf(dy, sqrtf((dx * dx) + (dy * dy) + (dz * dz)));
    newYaw = dAngle(yaw, focusYaw, menuCam->zoom);
    newPitch = dAngle(pitch, focusPitch, menuCam->zoom);
    camera->trans.rotation.y_rotation = dAngle(newYaw, yaw, menuCam->chosen);
    camera->trans.rotation.x_rotation = newPitch;
    angle = menuCam->yaw;
    target = menuCam->targetYaw;
    if (menuCam->flags & MENU_CAM_REVERSE) {
        // The second test is redundant for a one-bit flag, but the original has the compare.
        if ((menuCam->flags & MENU_CAM_REVERSE) == 1) {
            if (angle < target) {
                target -= 0x10000;
            }
        }
    } else {
        if (target < angle) {
            target += 0x10000;
        }
    }
    for (i = 0; i < updateRate; i++) {
        angle += (target - angle) >> 5;
    }
    menuCam->yaw = angle & 0xFFFF;
    i = target - angle;
    if ((target - angle) < 0) {
        i = -(target - angle);
    }
    if (i < 100) {
        if (menuCam->moving) {
            if (menuCam->sound != NULL) {
                amSndStop(menuCam->sound);
            }
            amSndPlay(0x21, NULL);
            menuCam->moving = FALSE;
        }
    } else {
        menuCam->moving = TRUE;
        if (menuCam->sound == NULL) {
            amSndPlay(0x23, &menuCam->sound);
        }
        if (menuCam->sound != NULL) {
            pitchScale = i / 5000.0f;
            if (pitchScale > 1.0f) {
                pitchScale = 1.0f;
            }
            pitchScale += 0.25f;
            amSndSetPitchDirect(menuCam->sound, pitchScale);
        }
    }
}

s32 menuCamSetFocus(Object *obj, s32 reverse) {
    s32 previous;
    f32 dx;
    f32 dy;
    f32 dz;
    MenuCam *menuCam;
    Object *focusObj;

    menuCam = (MenuCam *) obj->racer;
    mainGetGame();
    previous = menuCam->current;
    if (menuCam->last >= 0) {
        if (!reverse) {
            do {
                menuCam->current++;
                if (menuCam->current > menuCam->last) {
                    menuCam->current = 0;
                }
            } while (menuCam->focus[menuCam->current] == NULL ||
                     !mainGetGameFlag(gMenuCamCharacterFlags[menuCam->current]) ||
                     mainGetGameFlag(gMenuCamDisableFlags[menuCam->current]));
        } else {
            do {
                menuCam->current--;
                if (menuCam->current < 0) {
                    menuCam->current = menuCam->last;
                }
            } while (menuCam->focus[menuCam->current] == NULL ||
                     !mainGetGameFlag(gMenuCamCharacterFlags[menuCam->current]) ||
                     mainGetGameFlag(gMenuCamDisableFlags[menuCam->current]));
        }
    } else {
        menuCam->current = 0;
    }
    focusObj = menuCam->focus[menuCam->current];
    if (focusObj != NULL) {
        dx = focusObj->segment.trans.x_position - obj->segment.trans.x_position;
        dy = focusObj->segment.trans.y_position - obj->segment.trans.y_position;
        dz = focusObj->segment.trans.z_position - obj->segment.trans.z_position;
        menuCam->targetYaw = Arctanf(dx, dz);
        menuCam->targetPitch = -Arctanf(dy, sqrtf((dx * dx) + (dy * dy) + (dz * dz)));
        if (previous != menuCam->current) {
            menuCam->flags &= ~MENU_CAM_REVERSE;
            menuCam->flags |= reverse;
        }
    }
    return previous != menuCam->current;
}

void menuCamCleanup(Object *obj) {
    MenuCam *menuCam = (MenuCam *) obj->racer;

    if (menuCam->sound != NULL) {
        amSndStop(menuCam->sound);
    }
}

void menuCamFacingTVControl(Object *obj, s32 updateRate) {
    s32 x;
    s32 y;
    s32 swap;
    s32 count;
    s32 height;
    s32 volume;
    f32 stepX;
    f32 stepY;
    f32 sourceX;
    u16 *dst;
    u16 *src;
    TextureHeader *texture;
    ArmModelInstance *instance;
    MenuCamTV *tv;
    MenuCam *menuCam;
    MenuCamFocusEntry *entry;
    u16 red;

    tv = (MenuCamTV *) obj->racer;
    entry = NULL;
    if (tv->menuCam == NULL) {
        tv->menuCam = rl_menuCamGetObjPtr();
        tv->noiseDelay = mathRnd(60, 90);
    }
    if (tv->menuCam != NULL) {
        menuCam = (MenuCam *) tv->menuCam->racer;
        if (menuCam->idleDelay <= 0) {
            obj->segment.trans.rotation.y_rotation =
                dAngle(obj->segment.trans.rotation.y_rotation, menuCam->targetYaw + 0x8000, 1.0f - Powerf(0.98f, updateRate));
        }
        entry = (MenuCamFocusEntry *) menuCam->focus[menuCam->current]->segment.unk3C;
    }
    swap = 0;
    if (entry != NULL) {
        if (tv->screenWidth == 0) {
            tv->screenX = entry->screenX;
            tv->screenY = entry->screenY;
            tv->screenWidth = entry->screenWidth;
        } else {
            if (tv->screenX < entry->screenX) {
                tv->screenX += updateRate;
                if (tv->screenX > entry->screenX) {
                    tv->screenX = entry->screenX;
                }
            } else if (tv->screenX > entry->screenX) {
                tv->screenX -= updateRate;
                if (tv->screenX < entry->screenX) {
                    tv->screenX = entry->screenX;
                }
            }
            if (tv->screenY < entry->screenY) {
                tv->screenY += updateRate;
                if (tv->screenY > entry->screenY) {
                    tv->screenY = entry->screenY;
                }
            } else if (tv->screenY > entry->screenY) {
                tv->screenY -= updateRate;
                if (tv->screenY < entry->screenY) {
                    tv->screenY = entry->screenY;
                }
            }
            if (tv->screenWidth < entry->screenWidth) {
                tv->screenWidth += updateRate;
                if (tv->screenWidth > entry->screenWidth) {
                    tv->screenWidth = entry->screenWidth;
                }
            } else if (tv->screenWidth > entry->screenWidth) {
                tv->screenWidth -= updateRate;
                if (tv->screenWidth < entry->screenWidth) {
                    tv->screenWidth = entry->screenWidth;
                }
            }
        }
        instance = ((ArmModelInstance **) obj->sprites)[0];
        texture = instance->model->textures[0].texture;
        height = (tv->screenWidth * 3) / 4;
        stepX = tv->screenWidth / (f32) texture->width;
        stepY = height / (f32) texture->height;
        for (y = texture->height - 1; y >= 0; y--) {
            src = (s32) (y * stepY + tv->screenY) * 320 + (u16 *) otherScreen + tv->screenX;
            dst = (u16 *) (texture + 1) + texture->width * (texture->height - y - 1);
            sourceX = 0.0f;
            for (x = 0; x < texture->width; x++) {
                dst[x ^ swap] = src[(s32) sourceX];
                sourceX += stepX;
            }
            swap ^= 2;
        }
        if (tv->noise > 0) {
            count = (texture->width * texture->height * tv->noise) / 100;
            while (count != 0) {
                y = mathRnd(0, texture->height - 1);
                x = mathRnd(0, texture->width - 1);
                dst = (u16 *) (texture + 1) + texture->width * (texture->height - y - 1) + x;
                red = mathRnd(0, 128) * 2;
                *dst = red | (red << 5) | (red << 10) | 1;
                count--;
            }
            if (tv->noise < updateRate) {
                tv->noiseDelay = mathRnd(30, 90);
                tv->noise = 0;
            } else {
                tv->noise -= updateRate;
            }
            if (menuCam->flags & MENU_CAM_ZOOMED) {
                if (tv->sound != NULL) {
                    amSndStop(tv->sound);
                }
            } else {
                if (tv->sound == NULL) {
                    amSndPlay(0xCF, &tv->sound);
                }
                if (tv->sound != NULL) {
                    volume = tv->noise * 2;
                    if (volume > 127) {
                        volume = 127;
                    }
                    amSndSetVol(0xCF, tv->sound, volume);
                }
            }
        } else {
            if (tv->sound != NULL) {
                amSndStop(tv->sound);
            }
            if (tv->noiseDelay < updateRate) {
                tv->noise = mathRnd(20, 75);
            } else {
                tv->noiseDelay -= updateRate;
            }
        }
    }
}

void menuCamFacingTVCleanup(Object *obj) {
    MenuCamTV *tv = (MenuCamTV *) obj->racer;

    if (tv->sound != NULL) {
        amSndStop(tv->sound);
    }
}

Object *menuCamGetObjPtr(void) {
    Object **objList;
    s32 i;
    Object *other;
    s32 first;
    s32 last;

    objList = objGetObjList(&first, &last);
    for (i = first; i < last; i++) {
        other = objList[i];
        if (other->behaviorId == MENU_CAM_BEHAVIOR) {
            return other;
        }
    }
    return NULL;
}

void multiCharArmInit(Object *obj, MultiCharArmEntry *entry) {
    MultiCharArm *arm = (MultiCharArm *) obj->racer;

    arm->restYaw = entry->restYaw;
    arm->raisedYaw = entry->raisedYaw;
    arm->switchRoll = entry->switchRoll;
    arm->targetRoll = entry->roll;
    arm->roll = arm->targetRoll;
    arm->unk12 = entry->unkF;
    arm->modelIndex = entry->modelIndex;
    ((s8 *) obj)[0x3A] = entry->modelIndex;
    obj->segment.trans.rotation.y_rotation = arm->restYaw;
}

void multiCharArmControl(Object *obj, s32 updateRate) {
    MultiCharArm *arm;
    s32 roll;
    s32 update;
    s32 i;
    s32 frame;
    s32 delta;
    s32 previous;
    s32 modelIndex;
    f32 pitch;

    arm = (MultiCharArm *) obj->racer;
    previous = obj->segment.trans.rotation.y_rotation;
    switch (arm->status) {
        case 1:
        case 2:
            roll = arm->roll;
            if (arm->direction == -1 && roll < arm->targetRoll) {
                roll += 0x10000;
            } else if (arm->direction == 1 && roll > arm->targetRoll) {
                roll -= 0x10000;
            }
            for (i = 0; i < updateRate; i++) {
                obj->segment.trans.rotation.y_rotation +=
                    (arm->raisedYaw - obj->segment.trans.rotation.y_rotation) >> 3;
                roll += (arm->targetRoll - roll) >> 4;
            }
            arm->roll = roll;
            break;
        case 0:
            for (i = 0; i < updateRate; i++) {
                obj->segment.trans.rotation.y_rotation +=
                    (arm->restYaw - obj->segment.trans.rotation.y_rotation) >> 4;
                arm->roll -= arm->roll >> 1;
            }
            break;
    }
    delta = (obj->segment.trans.rotation.y_rotation - previous) / updateRate;
    if (delta < 0) {
        delta = -delta;
    }
    if (delta < 100) {
        if (arm->moving) {
            if (arm->sound != NULL) {
                amSndStop(arm->sound);
            }
            amSndPlay(0x21, NULL);
            arm->moving = FALSE;
        }
    } else {
        arm->moving = TRUE;
        if (arm->sound == NULL) {
            amSndPlay(0x23, &arm->sound);
        }
        if (arm->sound != NULL) {
            pitch = delta / 5000.0f;
            if (pitch > 1.0f) {
                pitch = 1.0f;
            }
            pitch += 0.25f;
            amSndSetPitchDirect(arm->sound, pitch);
        }
    }
    update = FALSE;
    roll = arm->roll;
    if (roll < 0) {
        roll += 0x8000;
    }
    previous = arm->previousRoll;
    if (previous < 0) {
        previous += 0x8000;
    }
    if ((arm->direction == 1 && arm->switchRoll >= previous && arm->switchRoll < roll) ||
        (arm->direction == -1 && arm->switchRoll < previous && arm->switchRoll >= roll) || arm->updatePicture) {
        update = TRUE;
    }
    if (arm->firstPicture == 1) {
        update = TRUE;
        arm->firstPicture = 2;
    }
    if (update) {
        if (arm->smallPicture) {
            frame = gMultiCharSmallFrames[arm->character & 7];
            modelIndex = 0;
        } else {
            modelIndex = gMultiCharPictures[arm->character].modelIndex;
            frame = gMultiCharPictures[arm->character].frame;
            if (arm->status == 2) {
                frame++;
            }
        }
        ((s8 *) obj)[0x3A] = (((s8 *) obj)[0x3A] & 3) + modelIndex;
        multiCharArmSetPicture(obj, frame << 8, 14);
    }
    arm->updatePicture = FALSE;
    arm->previousRoll = arm->roll;
}

void multiCharArmSetStatus(Object *obj, s32 status, s32 character, s32 direction, s32 smallPicture) {
    MultiCharArm *arm = (MultiCharArm *) obj->racer;

    if (direction == 1) {
        arm->direction = -1;
        arm->targetRoll -= 0x8000;
    } else if (direction == 2) {
        arm->direction = 1;
        arm->targetRoll += 0x8000;
    }
    if (arm->status == 1 && status == 0) {
        if (arm->roll < 0) {
            arm->roll += 0x8000;
        }
    }
    if (status == 2 && arm->status == 1) {
        arm->updatePicture = TRUE;
        amSndPlay(0xFD, NULL);
    } else if (status == 1 && arm->status == 2) {
        arm->updatePicture = TRUE;
        amSndPlay(0xFE, NULL);
    }
    arm->character = character;
    arm->status = status;
    arm->smallPicture = smallPicture;
    if (arm->firstPicture == 0) {
        arm->firstPicture = 1;
    }
}

void multiCharArmSetPicture(Object *obj, s32 frame, s32 frameCount) {
    ArmModelInstance *instance;
    ArmModel *model;
    ArmTextureAnim *anim;
    TextureHeader *texture;
    s16 *offset;
    s32 i;
    s32 index;

    instance = ((ArmModelInstance **) obj->sprites)[((s8 *) obj)[0x3A]];
    model = instance->model;
    anim = instance->textureAnims;
    frameCount <<= 8;
    if (anim != NULL) {
        offset = instance->offsets[instance->bufferIndex];
        for (i = 0; i < model->animatedCount; i++) {
            index = anim->flags & 0xFF;
            texture = model->textures[index].texture;
            if ((anim->flags & 0x10000) && frameCount == texture->numOfTextures) {
                anim->frame = frame;
                if (anim->nextFrame >= 0) {
                    frame += 0x100;
                    if (frame >= texture->numOfTextures) {
                        frame -= 0x100;
                    }
                    anim->nextFrame = frame;
                }
            }
            if (anim->nextFrame >= 0) {
                *offset++ = (anim->nextFrame >> 8) * texture->textureSize;
            }
            *offset++ = (anim->frame >> 8) * texture->textureSize;
            anim++;
        }
    }
}

s16 *multiCharArmGetTiltList(Object *obj) {
    MultiCharArm *arm = (MultiCharArm *) obj->racer;

    gMultiCharArmTiltList[0] = 0x2008;
    gMultiCharArmTiltList[1] = arm->roll;
    gMultiCharArmTiltList[2] = 0x2006;
    gMultiCharArmTiltList[3] = 0;
    gMultiCharArmTiltList[4] = 0x200A;
    gMultiCharArmTiltList[5] = 0;
    gMultiCharArmTiltList[6] = 0x1000;
    return gMultiCharArmTiltList;
}

void multiCharArmCleanup(Object *obj) {
    MultiCharArm *arm = (MultiCharArm *) obj->racer;

    if (arm->sound != NULL) {
        amSndStop(arm->sound);
    }
}
