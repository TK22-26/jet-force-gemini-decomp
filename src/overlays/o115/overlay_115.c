// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitInitObjectHit rl_hitInitObjectHit
#define objGetPlayerNo rl_objGetPlayerNo
#define fxNightVision rl_fxNightVision
#define fxInitNightVision rl_fxInitNightVision
#define fxFreeNightVision rl_fxFreeNightVision
#define trackFade rl_trackFade
#define trackFadeEnd rl_trackFadeEnd
#define joyGetPressed rl_joyGetPressed
#define mainPlayerHas rl_mainPlayerHas
#define cutcameraActivate rl_cutcameraActivate
#define cutcameraUpdate rl_cutcameraUpdate
#define blastdoorStatus rl_blastdoorStatus
#define camGetListPtr rl_camGetListPtr
#define amSndPlay rl_amSndPlay

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "fx.h"
#include "joy.h"
#include "objects.h"

#ifdef VERSION_pal
#define NIGHTVISION_PAD_DELAY 50
#else
#define NIGHTVISION_PAD_DELAY 60
#endif

typedef enum NightVisionPadState {
    NIGHTVISIONPAD_IDLE,
    NIGHTVISIONPAD_TURNING_ON,
    NIGHTVISIONPAD_TURNING_OFF,
    NIGHTVISIONPAD_DONE
} NightVisionPadState;

typedef struct Object_NightVisionPad {
    /* 0x00 */ f32 radiusSquared;
    /* 0x04 */ f32 minY;
    /* 0x08 */ f32 maxY;
    /* 0x0C */ u8 onId;  // Door that opens when night vision turns on and closes when it turns off.
    /* 0x0D */ u8 offId; // Door that opens when night vision turns off and closes when it turns on.
    /* 0x0E */ u8 state;
    /* 0x0F */ u8 timer;
} Object_NightVisionPad;

typedef struct LevelObjectEntryNightVisionPad {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 radius;
    /* 0x0C */ s8 minY;
    /* 0x0D */ s8 maxY;
    /* 0x0E */ u8 onId;
    /* 0x0F */ u8 offId;
} LevelObjectEntryNightVisionPad;

typedef struct NightVisionPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x5C0 - 0x2];
    /* 0x5C0 */ Object *cutCamera; // Set by cutcameraActivate.
} NightVisionPlayer;

extern s16 trackFade;
extern s16 trackFadeEnd;

Object *objGetPlayerNo(s32);
s32 fxNightVision(void);
s32 mainPlayerHas(s32, s32, s32);
Camera *camGetListPtr(void);
void hitInitObjectHit(Object *obj, s32 arg1, s32 arg2, s32 arg3, s16 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8,
                      f32 arg9, f32 argA, u16 argB);
void cutcameraActivate(s32 id);
void cutcameraUpdate(Camera *camera, Object *cutCamera, s32 updateRate);
void blastdoorStatus(s32 id, s32 open);

void nightvisionpadInit(Object *obj, LevelObjectEntryNightVisionPad *entry) {
    Object_NightVisionPad *pad;
    f32 radius;

    pad = (Object_NightVisionPad *) obj->racer;
    radius = entry->radius;
    pad->radiusSquared = radius * radius;
    pad->minY = obj->segment.trans.y_position + entry->minY;
    pad->maxY = obj->segment.trans.y_position + entry->maxY;
    pad->onId = entry->onId;
    pad->offId = entry->offId;
    pad->state = NIGHTVISIONPAD_IDLE;
    pad->timer = 0;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
}

void nightvisionpadControl(Object *obj, s32 updateRate) {
    s32 nightVision;
    f32 y;
    f32 dx;
    f32 dz;
    Object_NightVisionPad *pad;
    NightVisionPlayer *player;
    Object *playerObj;

    playerObj = objGetPlayerNo(0);
    if (playerObj != NULL) {
        player = (NightVisionPlayer *) playerObj->racer;
        pad = (Object_NightVisionPad *) obj->racer;
        nightVision = fxNightVision();
        trackFade = nightVision * 6 + 64;
        if (trackFade >= 256) {
            trackFade = 255;
        }
        trackFadeEnd = trackFade;
        switch (pad->state) {
            case NIGHTVISIONPAD_IDLE:
                if (joyGetPressed(0) & A_BUTTON) {
                    if (mainPlayerHas(player->playerIndex, player->character, 0x16)) {
                        dx = playerObj->segment.trans.x_position - obj->segment.trans.x_position;
                        dz = playerObj->segment.trans.z_position - obj->segment.trans.z_position;
                        y = playerObj->segment.trans.y_position;
                        if (dx * dx + dz * dz < pad->radiusSquared && pad->minY < y && y < pad->maxY) {
                            if (nightVision) {
                                pad->state = NIGHTVISIONPAD_TURNING_OFF;
                                pad->timer = NIGHTVISION_PAD_DELAY;
                                cutcameraActivate(pad->onId);
                                blastdoorStatus(pad->onId, 0);
                            } else {
                                pad->state = NIGHTVISIONPAD_TURNING_ON;
                                pad->timer = NIGHTVISION_PAD_DELAY;
                                cutcameraActivate(pad->offId);
                                blastdoorStatus(pad->offId, 0);
                            }
                        }
                    }
                }
                break;
            case NIGHTVISIONPAD_TURNING_ON:
                if (player->cutCamera == NULL) {
                    pad->state = NIGHTVISIONPAD_DONE;
                    cutcameraActivate(pad->onId);
                    if (player->cutCamera != NULL) {
                        cutcameraUpdate(camGetListPtr(), player->cutCamera, updateRate);
                    }
                    blastdoorStatus(pad->onId, 1);
                    fxInitNightVision(0);
                    amSndPlay(0x1EF, NULL);
                }
                break;
            case NIGHTVISIONPAD_TURNING_OFF:
                if (player->cutCamera == NULL) {
                    pad->state = NIGHTVISIONPAD_DONE;
                    cutcameraActivate(pad->offId);
                    if (player->cutCamera != NULL) {
                        cutcameraUpdate(camGetListPtr(), player->cutCamera, updateRate);
                    }
                    blastdoorStatus(pad->offId, 1);
                    fxFreeNightVision(0);
                    amSndPlay(0x1EF, NULL);
                }
                break;
            case NIGHTVISIONPAD_DONE:
                if (player->cutCamera == NULL) {
                    pad->state = NIGHTVISIONPAD_IDLE;
                }
                break;
        }
    }
}
