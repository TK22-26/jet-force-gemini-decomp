// RunLink resolves these imports on load. Keep the original header prototypes.
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objSetupObject rl_objSetupObject
#define objGetObjList rl_objGetObjList
#define squadsIsTribal rl_squadsIsTribal
#define trackGetHeights rl_trackGetHeights
#define hitGetHeights rl_hitGetHeights
#define objMoveXYZ rl_objMoveXYZ
#define mathRnd rl_mathRnd
#define amSndPlay rl_amSndPlay
#define partUpdateTriggers rl_partUpdateTriggers
#define explosionStart rl_explosionStart
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objFreeObject rl_objFreeObject
#define camGetListPtr rl_camGetListPtr
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define controlcam rl_controlcam
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define dAngle rl_dAngle

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"

#ifdef VERSION_pal
#define CUTSCENE_TICKS_PER_SECOND 50
#else
#define CUTSCENE_TICKS_PER_SECOND 60
#endif

#define OBJECT_MAGIC_BEAM 0x56
#define BEHAVIOR_SQUADDIE 24
#define OBJ_FLAG_HIDDEN 0x400

#define SOUND_MAGIC_START 0xF1
#define SOUND_MAGIC_HIT 0x22

#define MAGIC_RANGE 1000.0f

typedef enum MagicState {
    MAGIC_OFF,
    MAGIC_START,
    MAGIC_WAIT,
    MAGIC_FIND_TARGET,
    MAGIC_STRIKE,
    MAGIC_FINISH
} MagicState;

typedef struct MagicBeamEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
} MagicBeamEntry;

s32 __MODULE00029 = 29;
s32 gCutCameraTimer = 0;
f32 gFogBlend = 0.0f;
f32 gFogStart = 0.0f;
f32 gFogTarget = 0.0f;
s32 gFogDuration = 0;
s32 gFogTimer = 0;

s32 gStrikeTimer;
s32 gStateTimer;
Object *gMagicTarget;
Object *gMagicBeam;
f32 gBeamStartX;
f32 gBeamStartY;
f32 gBeamStartZ;
f32 gOrbitCentreX;
f32 gOrbitCentreY;
f32 gOrbitCentreZ;
f32 gOrbitRadius;
f32 gOrbitHeight;
s16 gOrbitAngle;
s16 gOrbitSpeed;
s16 gReturnYaw; // Read when a cut ends. Never written.
s16 gReturnPitch;
f32 gCutPositionX;
f32 gCutPositionY;
f32 gCutPositionZ;
s16 gCutYaw;
s16 gCutPitch;
s16 gSavedYaw; // Written when a cut starts. Never read.
s16 gSavedPitch;
s32 gMagicStartTimer;

extern s32 rl___MODULE00029; // The same word, reached through the import table.
extern Camera *controlcam;

Camera *camGetListPtr(void);
s32 squadsIsTribal(s32 objectId);
s32 trackGetHeights(f32 x, f32 z, s32 flags, f32 ***heights);
s32 hitGetHeights(f32 x, f32 z, s32 flags, f32 ***heights);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);
void explosionStart(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4, Object *owner);

// These exported functions are also called through the import table.
extern void rl_girlMagicCameraInit(Object *obj);
extern void rl_girlMagicCutCamera(f32 x, f32 y, f32 z, f32 distance, f32 height, s16 angle, f32 duration);
extern void rl_girlMagicFadeFog(f32 target, f32 duration);
extern void rl_girlMagicUpdateFog(s32 updateRate);

void girlUpdateMagic(Object *obj, ControlPlayer *player, s32 updateRate) {
    s32 i;
    s32 count;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 blend;
    f32 distance;
    MagicBeamEntry entry;
    f32 **trackHeights;
    f32 **hitHeights;
    Object **objects;

    runlinkSetDestructTimer(rl___MODULE00029, 2, 2);
    switch (player->unk19D) {
        case MAGIC_START:
            if (player->unk568) {
                player->unk19D = MAGIC_OFF;
            } else if (player->unk4 == 0.0f) {
                rl_girlMagicFadeFog(1.0f, 2.75f);
                rl_girlMagicCameraInit(obj);
                player->unk19D = MAGIC_WAIT;
                gMagicStartTimer = 3 * CUTSCENE_TICKS_PER_SECOND;
                entry.common.objectID = OBJECT_MAGIC_BEAM;
                entry.common.x = 0;
                entry.common.y = 0;
                entry.common.z = 0;
                entry.unkA = 0;
                entry.unkB = 0x40;
                entry.unkC = 0;
                entry.unkD = 0;
                gMagicBeam = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
                if (gMagicBeam != NULL) {
                    gMagicBeam->segment.unk3C = 0;
                    gMagicBeam->segment.trans.flags |= OBJ_FLAG_HIDDEN;
                }
            }
            break;
        case MAGIC_WAIT:
            gMagicStartTimer -= updateRate;
            if (gMagicStartTimer <= 0) {
                player->unk19D = MAGIC_FIND_TARGET;
            }
            break;
        case MAGIC_FIND_TARGET:
            objects = objGetObjList(&i, &count);
            gMagicTarget = NULL;
            while (i < count) {
                gMagicTarget = objects[i++];
                if (gMagicTarget->behaviorId == BEHAVIOR_SQUADDIE && gMagicTarget->unk4C != NULL &&
                    gMagicTarget->unk4C->unk6 > 0 && !squadsIsTribal(gMagicTarget->unk4A)) {
                    dx = obj->segment.trans.x_position - gMagicTarget->segment.trans.x_position;
                    dy = obj->segment.trans.y_position - gMagicTarget->segment.trans.y_position;
                    dz = obj->segment.trans.z_position - gMagicTarget->segment.trans.z_position;
                    if ((dx * dx) + (dy * dy) + (dz * dz) < MAGIC_RANGE * MAGIC_RANGE) {
                        // The beam comes from above, so the target must have nothing over it.
                        if (trackGetHeights(gMagicTarget->segment.trans.x_position,
                                            gMagicTarget->segment.trans.z_position, 0x800, &trackHeights) &&
                            gMagicTarget->segment.trans.y_position < *trackHeights[0]) {
                            gMagicTarget = NULL;
                            continue;
                        }
                        if (hitGetHeights(gMagicTarget->segment.trans.x_position,
                                          gMagicTarget->segment.trans.z_position, 0x800, &hitHeights) &&
                            gMagicTarget->segment.trans.y_position < *hitHeights[0]) {
                            gMagicTarget = NULL;
                            continue;
                        }
                        break;
                    }
                }
                gMagicTarget = NULL;
            }
            if (gMagicTarget == NULL) {
                player->unk19D = MAGIC_FINISH;
                gStateTimer = 3 * CUTSCENE_TICKS_PER_SECOND;
                rl_girlMagicFadeFog(0.0f, 2.75f);
            } else {
                gBeamStartX = gMagicTarget->segment.trans.x_position;
                gBeamStartY = gMagicTarget->segment.trans.y_position + 2000.0f;
                gBeamStartZ = gMagicTarget->segment.trans.z_position;
                if (gMagicBeam != NULL) {
                    objMoveXYZ(gMagicBeam, gBeamStartX - gMagicBeam->segment.trans.x_position,
                               gBeamStartY - gMagicBeam->segment.trans.y_position,
                               gBeamStartZ - gMagicBeam->segment.trans.z_position);
                    gMagicBeam->segment.trans.flags &= ~OBJ_FLAG_HIDDEN;
                }
                player->unk19D = MAGIC_STRIKE;
                gStrikeTimer = CUTSCENE_TICKS_PER_SECOND;
                rl_girlMagicCutCamera(gMagicTarget->segment.trans.x_position, gMagicTarget->segment.trans.y_position,
                                      gMagicTarget->segment.trans.z_position, 75.0f, 400.0f, mathRnd(0, 0x10000), 4.0f);
                amSndPlay(SOUND_MAGIC_START, NULL);
            }
            break;
        case MAGIC_STRIKE:
            if (gStrikeTimer) {
                gStrikeTimer -= updateRate;
                if (gStrikeTimer < 0) {
                    gStrikeTimer = 0;
                }
                if (gMagicBeam != NULL) {
                    blend = gStrikeTimer / (f32) CUTSCENE_TICKS_PER_SECOND;
                    dx = gMagicTarget->segment.trans.x_position +
                         ((gBeamStartX - gMagicTarget->segment.trans.x_position) * blend) -
                         gMagicBeam->segment.trans.x_position;
                    dy = gMagicTarget->segment.trans.y_position +
                         ((gBeamStartY - gMagicTarget->segment.trans.y_position) * blend) -
                         gMagicBeam->segment.trans.y_position;
                    dz = gMagicTarget->segment.trans.z_position +
                         ((gBeamStartZ - gMagicTarget->segment.trans.z_position) * blend) -
                         gMagicBeam->segment.trans.z_position;
                    objMoveXYZ(gMagicBeam, dx, dy, dz);
                    gMagicBeam->unk84 = 1;
                    partUpdateTriggers(gMagicBeam, updateRate);
                }
                if (gStrikeTimer == 0) {
                    gMagicTarget->unk4C->unk6 -= 0x5000;
                    gMagicTarget->unk4C->unk3C = 0;
                    explosionStart(12, gMagicTarget->segment.trans.x_position,
                                   gMagicTarget->segment.trans.y_position + 8.0f,
                                   gMagicTarget->segment.trans.z_position, 15, obj);
                    amSndPlayXYZ(SOUND_MAGIC_HIT, gMagicTarget->segment.trans.x_position,
                                 gMagicTarget->segment.trans.y_position, gMagicTarget->segment.trans.z_position, 4,
                                 NULL);
                    gStateTimer = 2 * CUTSCENE_TICKS_PER_SECOND;
                    if (gMagicBeam != NULL) {
                        gMagicBeam->segment.trans.flags |= OBJ_FLAG_HIDDEN;
                    }
                }
            } else {
                gStateTimer -= updateRate;
                if (gStateTimer <= 0) {
                    player->unk19D = MAGIC_FIND_TARGET;
                }
            }
            break;
        case MAGIC_FINISH:
            gStateTimer -= updateRate;
            if (gStateTimer <= 0) {
                player->unk19D = MAGIC_OFF;
                if (gMagicBeam != NULL) {
                    objFreeObject(gMagicBeam);
                }
            }
            break;
    }
    rl_girlMagicUpdateFog(updateRate);
}

void girlMagicCameraInit(Object *obj) {
    f32 dx;
    f32 dz;
    Camera *camera;

    camera = camGetListPtr();
    gOrbitCentreX = obj->segment.trans.x_position;
    gOrbitCentreY = obj->segment.trans.y_position + 45.0f;
    gOrbitCentreZ = obj->segment.trans.z_position;
    dx = camera->trans.x_position - gOrbitCentreX;
    dz = camera->trans.z_position - gOrbitCentreZ;
    gOrbitRadius = sqrtf((dx * dx) + (dz * dz));
    gOrbitHeight = 0.0f;
    gOrbitAngle = 0x8000 - Arctanf(dx, dz);
    gOrbitSpeed = 0;
    gCutCameraTimer = 0;
}

void girlMagicCamera(Camera *camera, ControlPlayer *player, s32 updateRate) {
    s16 yaw;
    s16 pitch;
    f32 blend;
    f32 dx;
    f32 dy;
    f32 dz;

    if (gCutCameraTimer > 0) {
        gCutCameraTimer -= updateRate;
        if (gCutCameraTimer <= 0) {
            camera->trans.rotation.x = gReturnYaw;
            camera->trans.rotation.y = gReturnPitch;
            gCutCameraTimer = 0;
        } else {
            camera->trans.x_position = gCutPositionX;
            camera->trans.y_position = gCutPositionY;
            camera->trans.z_position = gCutPositionZ;
            if (gMagicBeam != NULL) {
                dx = controlcam->trans.x_position - gMagicBeam->segment.trans.x_position;
                dy = controlcam->trans.y_position - gMagicBeam->segment.trans.y_position;
                dz = controlcam->trans.z_position - gMagicBeam->segment.trans.z_position;
                camera->trans.rotation.x = 0x8000 - Arctanf(dx, dz);
                camera->trans.rotation.y = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            } else {
                camera->trans.rotation.x = gCutYaw;
                camera->trans.rotation.y = gCutPitch;
            }
        }
    }
    if (gCutCameraTimer <= 0) {
        blend = 1.0f - Powerf(0.975f, updateRate);
        gOrbitRadius += (100.0f - gOrbitRadius) * blend;
        gOrbitHeight += (180.0f - gOrbitHeight) * blend;
        gOrbitSpeed += updateRate * 31;
        if (gOrbitSpeed > 0x10F) {
            gOrbitSpeed = 0x10F;
        }
        gOrbitAngle += gOrbitSpeed * updateRate;
        dx = Sinf(gOrbitAngle) * gOrbitRadius;
        dz = -Cosf(gOrbitAngle) * gOrbitRadius;
        camera->trans.x_position = gOrbitCentreX + dx;
        camera->trans.y_position = gOrbitCentreY + gOrbitHeight;
        camera->trans.z_position = gOrbitCentreZ + dz;
        yaw = 0x8000 - Arctanf(dx, dz);
        pitch = Arctanf(gOrbitHeight, gOrbitRadius);
        blend = 1.0f - Powerf(0.875f, updateRate);
        camera->trans.rotation.x = dAngle(camera->trans.rotation.x, yaw, blend);
        camera->trans.rotation.y = dAngle(camera->trans.rotation.y, pitch, blend);
    }
}

void girlMagicCutCamera(f32 x, f32 y, f32 z, f32 distance, f32 height, s16 angle, f32 duration) {
    f32 dx;
    f32 dz;
    Camera *camera;

    camera = camGetListPtr();
    dx = Sinf(angle) * distance;
    dz = -Cosf(angle) * distance;
    gCutPositionX = x + dx;
    gCutPositionY = y + height;
    gCutPositionZ = z + dz;
    gCutYaw = 0x8000 - Arctanf(dx, dz);
    gCutPitch = Arctanf(height, distance);
    gSavedYaw = camera->trans.rotation.x;
    gSavedPitch = camera->trans.rotation.y;
    gCutCameraTimer = duration * (f32) CUTSCENE_TICKS_PER_SECOND;
}

void girlMagicFadeFog(f32 target, f32 duration) {
    gFogStart = gFogBlend;
    gFogTarget = target;
    gFogTimer = gFogDuration = duration * (f32) CUTSCENE_TICKS_PER_SECOND;
}

void girlMagicUpdateFog(s32 updateRate) {
    gFogBlend = gFogTarget;
    if (updateRate < gFogTimer) {
        gFogTimer -= updateRate;
        gFogBlend += (gFogStart - gFogTarget) * ((f32) gFogTimer / (f32) gFogDuration);
    }
}

void girlMagicFog(u8 *red, u8 *green, u8 *blue, s16 *near, s16 *far, s8 *arg5) {
    f32 inverse;

    if (gFogBlend != 0.0f) {
        inverse = 1.0f - gFogBlend;
        *red = (s32) (*red * inverse);
        *green = (s32) (*green * inverse);
        *blue = (s32) (*blue * inverse);
        *near += (s32) ((985 - *near) * gFogBlend);
        *far += (s32) ((1020 - *far) * gFogBlend);
        *arg5 = (s32) (*arg5 * inverse);
    }
}

void girlMagicTrackFade(s32 *red, s32 *green, s32 *blue) {
    if (gFogBlend != 0.0f) {
        *red += (s32) ((64 - *red) * gFogBlend);
        *green += (s32) ((64 - *green) * gFogBlend);
        *blue += (s32) ((64 - *blue) * gFogBlend);
    }
}
