// RunLink resolves these imports on load. Keep the original header prototypes.
#define objTvTimes rl_objTvTimes
#define objGetObjList rl_objGetObjList
#define objGetPlayerNo rl_objGetPlayerNo
#define joyDisable rl_joyDisable
#define joyEnable rl_joyEnable
#define mainPauseDisable rl_mainPauseDisable
#define amSetMuteMode rl_amSetMuteMode
#define frontSetInstrumentsHide rl_frontSetInstrumentsHide
#define camGetListPtr rl_camGetListPtr
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define rainResetCamera rl_rainResetCamera

#include "common.h"
#include "camera.h"
#include "joy.h"
#include "objects.h"
#include "runLink.h"

#define CUTCAMERA_BEHAVIOR 100
#define RAIN_MODULE 5

typedef struct CutCameraEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationZ;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 rotationY;
    /* 0x10 */ s16 duration;
    /* 0x12 */ u8 id;
} CutCameraEntry;

typedef struct CutCameraData {
    /* 0x00 */ Vec3f position; // Saved view, restored when the cut ends
    /* 0x0C */ s16 rotationZ;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ s16 rotationY;
    /* 0x12 */ s16 timer;
    /* 0x14 */ s16 duration;
    /* 0x16 */ u8 viewSaved;
    /* 0x17 */ u8 id;
} CutCameraData;

// Player fields used by this unit.
typedef struct CutCameraPlayer {
    /* 0x000 */ s8 playerNo;
    /* 0x001 */ u8 pad1[0x5BF];
    /* 0x5C0 */ Object *cutCamera;
} CutCameraPlayer;

Object *objGetPlayerNo(s32 playerNo);
void mainPauseDisable(s32 arg0);
void frontSetInstrumentsHide(s32 hide);
Camera *camGetListPtr(void);
void rainResetCamera(void);

void cutcameraInit(Object *obj, CutCameraEntry *entry) {
    CutCameraData *data;

    data = (CutCameraData *) obj->racer;
    data->duration = objTvTimes(entry->duration);
    data->id = entry->id;
    obj->segment.trans.rotation.z_rotation = entry->rotationZ;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
}

void cutcameraActivate(s32 id) {
    s32 i;
    Object *obj;
    Object **objList;
    Object *player;
    CutCameraData *data;
    s32 first;
    s32 last;
    CutCameraPlayer *playerData;

    objList = objGetObjList(&first, &last);
    for (i = first; i < last; i++) {
        obj = objList[i];
        if (obj->behaviorId == CUTCAMERA_BEHAVIOR) {
            data = (CutCameraData *) obj->racer;
            if (id == data->id) {
                player = objGetPlayerNo(0);
                playerData = (CutCameraPlayer *) player->racer;
                playerData->cutCamera = obj;
                joyDisable(0);
                mainPauseDisable(10);
                data->viewSaved = FALSE;
                data->timer = data->duration;
                amSetMuteMode(2);
                frontSetInstrumentsHide(TRUE);
                return;
            }
        }
    }
}

void cutcameraControl(Object *obj, s32 updateRate) {
    CutCameraData *data;
    Camera *camera;
    Object *player;
    CutCameraPlayer *playerData;

    data = (CutCameraData *) obj->racer;
    if (data->timer != 0) {
        if (updateRate < data->timer) {
            data->timer -= updateRate;
        } else {
            data->timer = 0;
            player = objGetPlayerNo(0);
            playerData = (CutCameraPlayer *) player->racer;
            playerData->cutCamera = NULL;
            camera = &camGetListPtr()[playerData->playerNo];
            camera->trans.x_position = data->position.x;
            camera->trans.y_position = data->position.y;
            camera->trans.z_position = data->position.z;
            camera->trans.rotation.y_rotation = data->rotationY;
            camera->trans.rotation.x_rotation = data->rotationX;
            camera->trans.rotation.z_rotation = data->rotationZ;
            amSetMuteMode(0);
            frontSetInstrumentsHide(FALSE);
            joyEnable(playerData->playerNo);
            if (runlinkIsModuleLoaded(RAIN_MODULE)) {
                rainResetCamera();
            }
        }
    }
}

void cutcameraUpdate(Camera *camera, Object *obj, s32 updateRate) {
    CutCameraData *data;

    data = (CutCameraData *) obj->racer;
    if (!data->viewSaved) {
        data->position.x = camera->trans.x_position;
        data->position.y = camera->trans.y_position;
        data->position.z = camera->trans.z_position;
        data->rotationY = camera->trans.rotation.y_rotation;
        data->rotationX = camera->trans.rotation.x_rotation;
        data->rotationZ = camera->trans.rotation.z_rotation;
        data->viewSaved = TRUE;
    }
    camera->trans.x_position = obj->segment.trans.x_position;
    camera->trans.y_position = obj->segment.trans.y_position;
    camera->trans.z_position = obj->segment.trans.z_position;
    camera->trans.rotation.y_rotation = 0x8000 - obj->segment.trans.rotation.y_rotation;
    camera->trans.rotation.x_rotation = -obj->segment.trans.rotation.x_rotation;
    camera->trans.rotation.z_rotation = obj->segment.trans.rotation.z_rotation;
    if (runlinkIsModuleLoaded(RAIN_MODULE)) {
        rainResetCamera();
    }
}
