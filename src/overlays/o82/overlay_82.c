// RunLink resolves these imports on load. Keep the original header prototypes.
#define camGetPtr rl_camGetPtr
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define Powerf rl_Powerf
#define mathDiffAngle rl_mathDiffAngle
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define dAngle rl_dAngle
#define objAnimSetMove rl_objAnimSetMove
#define hitInitObjectHit rl_hitInitObjectHit
#define objGetPlayerNo rl_objGetPlayerNo
#define joyGetPressed rl_joyGetPressed
#define mainPauseDisable rl_mainPauseDisable
#define controlPlayerOpenChest rl_controlPlayerOpenChest
#define controlPlayerOpeningChest rl_controlPlayerOpeningChest
#define amSndPlay rl_amSndPlay
#define objSetupObject rl_objSetupObject
#define objAnimDframe rl_objAnimDframe
#define amDittyPlay rl_amDittyPlay
#define objFreeObject rl_objFreeObject
#define hinttextStop rl_hinttextStop
#define hinttextStart rl_hinttextStart
#define hinttextFreeObject rl_hinttextFreeObject
#define modGenAnimMatrices rl_modGenAnimMatrices
#define turnLightOff rl_turnLightOff
#define turnLightOn rl_turnLightOn
#define mainGetGameCharacter rl_mainGetGameCharacter
#define mainGetNextCharacter rl_mainGetNextCharacter
#define controlGetWeaponDef rl_controlGetWeaponDef
#define mainPlayerHas rl_mainPlayerHas
#define mainPlayerCollected rl_mainPlayerCollected
#define mainAnyoneHas rl_mainAnyoneHas

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "joy.h"
#include "lights.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"

#ifdef VERSION_pal
s32 rl_hinttextTriedToEnd(void);
extern s8 rl_D_800FE70B;
extern u8 rl_D_800FE70C;
#define CHEST_CAMERA_DAMPING 0.9701f
#define CHEST_ANGLE_DAMPING 0.8812f
#define CHEST_TURN_LIMIT 614
#define CHEST_TICKS_PER_SECOND 50
#else
#define CHEST_CAMERA_DAMPING 0.975f
#define CHEST_ANGLE_DAMPING 0.9f
#define CHEST_TURN_LIMIT 0x200
#define CHEST_TICKS_PER_SECOND 60
#endif

#define CHEST_PAUSE_TIME 10
#define CHEST_GLOW_TIME 128
#define CHEST_FRONT_ANGLE 0x6000
#define CHEST_BLINK 0x20

#define OBJECT_CHEST_GLOW 195

#define DITTY_CHEST_ITEM 15
#define SOUND_CHEST_OPEN 0xF2
#define SOUND_CHEST_CLOSE 0xF4
#define SOUND_CHEST_LID1 0x200
#define SOUND_CHEST_LID2 0x201
#define SOUND_CHEST_LID3 0x202

#define HINT_CHEST_NOTHING_NEW 42

typedef enum ChestState {
    CHEST_CLOSED,
    CHEST_UNLOCKING,
    CHEST_OPENING,
    CHEST_SHOWING,
    CHEST_CLOSING,
    CHEST_EMPTY
} ChestState;

typedef struct ChestHeader {
    /* 0x00 */ f32 scale;
} ChestHeader;

typedef struct ChestEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 contents;
    /* 0x0B */ u8 scale;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 cameraHeight;
    /* 0x10 */ u16 cameraDistance;
    /* 0x12 */ s16 cameraYaw;
} ChestEntry;

typedef struct Chest {
    /* 0x00 */ s32 timer;
    /* 0x04 */ u8 state;
    /* 0x05 */ u8 contents;
    /* 0x06 */ s16 cameraYaw;
    /* 0x08 */ f32 cameraDistance;
    /* 0x0C */ f32 cameraHeight;
    /* 0x10 */ Vec3f offset; // Where the player has to stand
    /* 0x1C */ f32 radius;
    /* 0x20 */ f32 height;
} Chest;

// Where each character stands to open a chest.
typedef struct ChestReach {
    /* 0x00 */ f32 distance;
    /* 0x04 */ f32 radius;
    /* 0x08 */ f32 height;
} ChestReach;

typedef struct ChestGlowEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 unk16;
    /* 0x17 */ u8 unk17;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 yaw;
} ChestGlowEntry;

typedef struct ChestGlow {
    /* 0x00 */ u8 pad0[0xA8];
    /* 0xA8 */ f32 unkA8;
    /* 0xAC */ u8 padAC[0x8];
    /* 0xB4 */ f32 unkB4;
    /* 0xB8 */ u8 padB8[0x13];
    /* 0xCB */ s8 opacity;
} ChestGlow;

// Spawn entry for the item that rises out of the chest.
typedef struct ChestItemEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s8 unkA;
    /* 0x0B */ s8 unkB;
    /* 0x0C */ f32 unkC;
} ChestItemEntry;

typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[0x3];
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 pad4[0x20];
    /* 0x24 */ s16 maxAmmo;
    /* 0x26 */ s16 capacityStep;
    /* 0x28 */ s16 startAmmo;
} WeaponDef;

// The chest keeps its glow object and timer in these object fields.
#define OBJ_GLOW(obj) (*(Object **) &(obj)->unk88)
#define OBJ_GLOW_TIMER(obj) (*(s32 *) &(obj)->pad8C[0])
#define OBJ_LIGHTS(obj) ((UnkLight **) (obj)->unk74)
#define OBJ_MODEL_INSTANCES(obj) ((ModelInstance_JFG **) (obj)->sprites)
// The object header stores this signed byte as padding.
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])

s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
Object *objGetPlayerNo(s32 playerNo);
void objFreeObject(Object *obj);
void mainPauseDisable(s32 time);
void controlPlayerOpenChest(Object *obj, ControlPlayer *player);
s32 controlPlayerOpeningChest(Object *obj, ControlPlayer *player);
void amDittyPlay(u8 seqID);
void hinttextStart(s32 hintId, s32 arg1);
void hinttextStop(void);
void hinttextFreeObject(void);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainGetNextCharacter(void);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
void mainPlayerCollected(s32 playerIndex, s32 character, s32 item);
s32 mainAnyoneHas(s32 item);

// This exported function is also called through the import table.
extern void rl_chestcameraInit(Object *obj);

void chestUpdateTextures(ObjectModel_JFG *model, ModelInstance_JFG *instance, Chest *chest,
                                      s32 updateRate);
s32 chestGiveContents(s32 contents, f32 x, f32 y, f32 z, f32 height);
s32 chestContentsOwned(s32 contents);
void chestSpawnItem(s16 objectID, f32 x, f32 y, f32 z, f32 arg4, f32 arg5, f32 arg6);
void chestDismissDisplayedItem(void);

Object *gChestItem = NULL;
ChestReach gJunoReach = { -12.0f, 20.0f, 8.0f };
ChestReach gVelaReach = { -12.0f, 20.0f, 8.0f };
ChestReach gLupusReach = { -12.0f, 32.0f, 8.0f };
ChestReach gJunoReach2 = { -12.0f, 20.0f, 8.0f };
ChestReach gVelaReach2 = { -12.0f, 20.0f, 8.0f };
ChestReach gLupusReach2 = { -12.0f, 32.0f, 8.0f };

f32 gChestFocusX;
f32 gChestFocusY;
f32 gChestFocusZ;
f32 gChestCameraDistance;
f32 gChestCameraHeight;
s16 gChestCameraAngle;
f32 gChestGoalDistance;
f32 gChestGoalHeight;
s16 gChestGoalAngle;

void chestcameraInit(Object *obj) {
    f32 dx;
    f32 dz;
    Chest *chest;
    Camera *camera;

    chest = (Chest *) obj->racer;
    camera = camGetPtr();
    gChestFocusX = obj->segment.trans.x_position;
    gChestFocusY = obj->segment.trans.y_position + ((480.0f * obj->segment.trans.scale) + 8.0f);
    gChestFocusZ = obj->segment.trans.z_position;
    dx = camera->trans.x_position - obj->segment.trans.x_position;
    dz = camera->trans.z_position - obj->segment.trans.z_position;
    gChestCameraDistance = sqrtf((dx * dx) + (dz * dz));
    gChestCameraHeight = camera->trans.y_position - gChestFocusY;
    gChestCameraAngle = 0x8000 - Arctanf(dx, dz);
    gChestGoalDistance = chest->cameraDistance;
    gChestGoalHeight = chest->cameraHeight;
    gChestGoalAngle = chest->cameraYaw - obj->segment.trans.rotation.y_rotation;
}

void chestcameraUpdate(Camera *camera, s32 updateRate) {
    s16 yaw;
    s16 pitch;
    s32 i;
    s32 diff;
    f32 x;
    f32 z;
    f32 blend;

    blend = 1.0f - Powerf(CHEST_CAMERA_DAMPING, updateRate);
    gChestCameraDistance += (gChestGoalDistance - gChestCameraDistance) * blend;
    gChestCameraHeight += (gChestGoalHeight - gChestCameraHeight) * blend;
    i = updateRate;
    while (i--) {
#ifdef VERSION_pal
        diff = mathDiffAngle(gChestCameraAngle, gChestGoalAngle) * 0.0745f;
#else
        diff = mathDiffAngle(gChestCameraAngle, gChestGoalAngle) >> 4;
#endif
        if (diff < -CHEST_TURN_LIMIT) {
            gChestCameraAngle -= CHEST_TURN_LIMIT;
        } else if (diff > CHEST_TURN_LIMIT) {
            gChestCameraAngle += CHEST_TURN_LIMIT;
        } else {
            gChestCameraAngle += diff;
        }
    }
    x = Sinf(gChestCameraAngle) * gChestCameraDistance;
    z = -Cosf(gChestCameraAngle) * gChestCameraDistance;
    camera->trans.x_position = gChestFocusX + x;
    camera->trans.y_position = gChestFocusY + gChestCameraHeight;
    camera->trans.z_position = gChestFocusZ + z;
    yaw = 0x8000 - Arctanf(x, z);
    pitch = Arctanf(gChestCameraHeight, gChestCameraDistance);
    blend = 1.0f - Powerf(CHEST_ANGLE_DAMPING, updateRate);
    camera->trans.rotation.y_rotation = dAngle(camera->trans.rotation.y_rotation, yaw, blend);
    camera->trans.rotation.x_rotation = dAngle(camera->trans.rotation.x_rotation, pitch, blend);
}

void chestSetReach(Object *obj, Chest *chest, s32 character) {
    f32 distance;
    ChestReach *reach;

    switch (character) {
        case 0:
            reach = &gJunoReach;
            break;
        case 1:
            reach = &gVelaReach;
            break;
        case 2:
            reach = &gLupusReach;
            break;
        case 4:
            reach = &gJunoReach2;
            break;
        case 5:
            reach = &gVelaReach2;
            break;
        case 6:
            reach = &gLupusReach2;
            break;
        default:
            reach = NULL;
            break;
    }
    if (reach != NULL) {
        distance = reach->distance + (-210.0f * obj->segment.trans.scale);
        chest->radius = reach->radius;
        chest->height = reach->height;
        chest->offset.x = Sinf(obj->segment.trans.rotation.y_rotation) * distance;
        chest->offset.y = 0.0f;
        chest->offset.z = Cosf(obj->segment.trans.rotation.y_rotation) * distance;
    } else {
        chest->offset.x = 0.0f;
        chest->offset.y = 0.0f;
        chest->offset.z = 0.0f;
        chest->radius = 8.0f;
        chest->height = 4.0f;
    }
}

void chestInit(Object *obj, ChestEntry *entry) {
    Chest *chest;

    chest = (Chest *) obj->racer;
    chest->timer = 0;
    obj->segment.trans.scale = entry->scale * ((ChestHeader *) obj->segment.header)->scale * 0.01f;
    obj->segment.trans.rotation.y_rotation = entry->yaw;
    chestSetReach(obj, chest, 0);
    chest->contents = entry->contents;
    if (chestContentsOwned(chest->contents)) {
        chest->state = CHEST_EMPTY;
    } else {
        chest->state = CHEST_CLOSED;
    }
    chest->cameraHeight = entry->cameraHeight;
    chest->cameraDistance = entry->cameraDistance;
    chest->cameraYaw = entry->cameraYaw;
    objAnimSetMove(obj, 0, 0.0f);
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 4.0f, 4.0f, -1.0f, 1.0f, 1);
}

void chestControl(Object *obj, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    s16 angle;
    f32 prevFrame;
    ModelInstance_JFG *instance;
    Object *player;
    ControlPlayer *playerData;
    f32 fade;
    Chest *chest;
    UnkLight *light;
    Object *glow;
    ChestGlow *glowData;
    ChestGlowEntry entry;

    player = objGetPlayerNo(0);
    if (player == NULL) {
        return;
    }
    playerData = (ControlPlayer *) player->racer;
    chest = (Chest *) obj->racer;
    switch (chest->state) {
        case CHEST_CLOSED:
            if ((joyGetPressed(0) & A_BUTTON) && playerData->unk568 == 0 && player->unk4C->unk6 >= 0x100) {
                chestSetReach(obj, chest, playerData->character);
                dx = obj->segment.trans.x_position + chest->offset.x - player->segment.trans.x_position;
                dy = player->segment.trans.y_position - (obj->segment.trans.y_position + chest->offset.y);
                dz = obj->segment.trans.z_position + chest->offset.z - player->segment.trans.z_position;
                angle = player->segment.trans.rotation.y_rotation - obj->segment.trans.rotation.y_rotation;
                radius = chest->radius;
                if ((dx * dx) + (dz * dz) < radius * radius && dy >= -4.0f && dy <= chest->height &&
                    (angle < -CHEST_FRONT_ANGLE || angle > CHEST_FRONT_ANGLE)) {
                    chest->state = CHEST_UNLOCKING;
                    rl_chestcameraInit(obj);
                    mainPauseDisable(CHEST_PAUSE_TIME);
                    playerData->unk1FA = 1;
                    controlPlayerOpenChest(player, playerData);
                }
            }
            break;
        case CHEST_UNLOCKING:
            mainPauseDisable(CHEST_PAUSE_TIME);
            dx = player->segment.trans.x_position - obj->segment.trans.x_position;
            dz = player->segment.trans.z_position - obj->segment.trans.z_position;
            angle = mathDiffAngle(playerData->manualYaw, Arctanf(dx, dz));
            if (angle < -(updateRate << 6)) {
                angle = -(updateRate << 6);
            }
            if (angle > updateRate << 6) {
                angle = updateRate << 6;
            }
            playerData->manualYaw += angle;
            if (!controlPlayerOpeningChest(player, playerData)) {
                chest->state = CHEST_OPENING;
            }
            if (chest->state == CHEST_OPENING) {
                amSndPlay(SOUND_CHEST_OPEN, NULL);
                entry.common.objectID = OBJECT_CHEST_GLOW;
                entry.common.x = obj->segment.trans.x_position;
                entry.common.y = obj->segment.trans.y_position + (230.0f * obj->segment.trans.scale);
                entry.common.z = obj->segment.trans.z_position;
                entry.unkA = obj->segment.trans.scale * 400.0f;
                entry.unkC = obj->segment.trans.scale * 240.0f;
                entry.unkE = 0;
                entry.unk10 = 0;
                entry.unk12 = 32;
                entry.unk14 = 10;
                entry.unk15 = 50;
                entry.unk16 = 0;
                entry.unk17 = 85;
                entry.unk18 = 255;
                entry.unk19 = 0;
                entry.unk1A = 0;
                entry.unk1C = 100;
                entry.unk1D = 100;
                entry.unk1E = 6;
                entry.unk1F = 0;
                entry.unk20 = 0x4000;
                entry.yaw = obj->segment.trans.rotation.y_rotation;
                glow = objSetupObject(&entry.common, 1);
                if (glow != NULL) {
                    OBJ_GLOW(obj) = glow;
                    OBJ_GLOW_TIMER(obj) = 0;
                    glow->segment.unk3C = 0;
                }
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
        case CHEST_OPENING:
            mainPauseDisable(CHEST_PAUSE_TIME);
            prevFrame = obj->segment.unk28;
            if (objAnimDframe(obj, 1.0f / (2 * CHEST_TICKS_PER_SECOND), updateRate)) {
                chest->state = CHEST_SHOWING;
                if (chestGiveContents(chest->contents, obj->segment.trans.x_position,
                                                     obj->segment.trans.y_position +
                                                         (480.0f * obj->segment.trans.scale),
                                                     obj->segment.trans.z_position,
                                                     480.0f * obj->segment.trans.scale)) {
                    amDittyPlay(DITTY_CHEST_ITEM);
                } else {
                    OBJ_GLOW_TIMER(obj) = CHEST_GLOW_TIME;
                }
            }
            if (prevFrame < 0.42f && obj->segment.unk28 >= 0.42f) {
                amSndPlay(SOUND_CHEST_LID1, NULL);
            } else if (prevFrame < 0.56f && obj->segment.unk28 >= 0.56f) {
                amSndPlay(SOUND_CHEST_LID2, NULL);
            } else if (prevFrame < 0.8f && obj->segment.unk28 >= 0.8f) {
                amSndPlay(SOUND_CHEST_LID3, NULL);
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
        case CHEST_SHOWING:
            mainPauseDisable(CHEST_PAUSE_TIME);
            glow = OBJ_GLOW(obj);
            if (glow != NULL) {
                OBJ_GLOW_TIMER(obj) += updateRate;
                if (OBJ_GLOW_TIMER(obj) > CHEST_GLOW_TIME) {
                    objFreeObject(glow);
                    OBJ_GLOW(obj) = NULL;
                } else {
                    glowData = (ChestGlow *) glow->racer;
                    fade = Sinf(OBJ_GLOW_TIMER(obj) << 8);
                    glowData->opacity = 255.0f * fade;
                    glowData->unkB4 = obj->segment.trans.scale * 5000.0f * fade;
                    glowData->unkA8 = ((OBJ_GLOW_TIMER(obj) << 1) * 10) + 320;
                    glow->unk88 = 1;
                }
            }
#ifdef VERSION_pal
            if ((joyGetPressed(0) & START_BUTTON) || rl_hinttextTriedToEnd()) {
#else
            if (joyGetPressed(0) & (A_BUTTON | B_BUTTON | START_BUTTON)) {
#endif
                chest->state = CHEST_CLOSING;
                chestDismissDisplayedItem();
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                playerData->unk1FA = 2;
#endif
                hinttextStop();
                amSndPlay(SOUND_CHEST_CLOSE, NULL);
                if (glow != NULL && OBJ_GLOW(obj) != NULL) {
                    objFreeObject(glow);
                    OBJ_GLOW(obj) = NULL;
                }
            }
            break;
        case CHEST_CLOSING:
#if defined(VERSION_pal) || defined(VERSION_jpn)
            mainPauseDisable(CHEST_PAUSE_TIME);
#endif
            prevFrame = obj->segment.unk28;
            if (objAnimDframe(obj, -1.0f / CHEST_TICKS_PER_SECOND, updateRate)) {
                chest->state = CHEST_EMPTY;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                playerData->unk1FA = 2;
#endif
            }
#ifdef VERSION_pal
            if (rl_D_800FE70B > 0) {
                rl_D_800FE70B -= updateRate;
                if (rl_D_800FE70B < 0) {
                    rl_D_800FE70B = 0;
                }
                rl_D_800FE70C = TRUE;
            }
#endif
            if (obj->segment.unk28 <= 0.56f && prevFrame > 0.56f) {
                amSndPlay(SOUND_CHEST_LID1, NULL);
            }
            break;
        case CHEST_EMPTY:
            break;
    }
    if (chest->state == CHEST_UNLOCKING || chest->state == CHEST_OPENING || chest->state == CHEST_SHOWING) {
        if (playerData->unk5C8 < 10) {
            playerData->unk5C8 = 10;
        }
    }
    instance = OBJ_MODEL_INSTANCES(obj)[OBJ_MODEL_INDEX(obj)];
    if (instance != NULL && instance->unkA) {
        modGenAnimMatrices(instance, instance->objModel, obj, 1.0f, 0.0f);
        chestUpdateTextures(instance->objModel, instance, chest, updateRate);
        instance->unkA = FALSE;
    }
    if (obj->unk74 != NULL) {
        light = OBJ_LIGHTS(obj)[0];
        if (light != NULL) {
            chest->timer += updateRate;
            if (chest->state == CHEST_CLOSING || chest->state == CHEST_EMPTY || (chest->timer & CHEST_BLINK)) {
                turnLightOff(light);
            } else {
                turnLightOn(light);
            }
        }
    }
}

void chestUpdateTextures(ObjectModel_JFG *model, ModelInstance_JFG *instance, Chest *chest,
                                      s32 updateRate) {
    s32 i;
    s16 *offset;
    ModelTextureState *state;
    s32 textureIndex;
    TextureHeader *texture;

    state = instance->unk74;
    offset = instance->unk78[instance->unkB];
    for (i = 0; i < model->unk2C; i++) {
        textureIndex = state->unk4 & 0xFF;
        texture = model->textures[textureIndex].texture;
        if (textureIndex == 3 || textureIndex == 4 || textureIndex == 8) {
            if (chest->state == CHEST_CLOSING || chest->state == CHEST_EMPTY || (chest->timer & CHEST_BLINK)) {
                state->unk0 = 0;
            } else {
                state->unk0 = 0x100;
            }
        }
        *offset++ = (state->unk0 >> 8) * texture->textureSize;
        if (state->unk2 >= 0) {
            *offset++ = (state->unk2 >> 8) * texture->textureSize;
        }
        state++;
    }
}

// Gives the contents of the chest to the player. Returns FALSE when the player already had them.
s32 chestGiveContents(s32 contents, f32 x, f32 y, f32 z, f32 height) {
    s32 id;
    s32 objectID;
    s32 hint;
    s32 isWeapon;
    s32 isItem;
    Object *player;
    ControlPlayer *playerData;
    WeaponDef *def;
    MultiCharacter *character;

    player = objGetPlayerNo(0);
    if (player == NULL) {
        return FALSE;
    }
    playerData = (ControlPlayer *) player->racer;
    character = mainGetGameCharacter(0, playerData->character);
    isItem = FALSE;
    isWeapon = FALSE;
    switch (contents) {
        case 0:
            id = 3;
            objectID = 0x1A9;
            hint = 22;
            isWeapon = TRUE;
            break;
        case 1:
            id = 1;
            objectID = 0x1D3;
            hint = 23;
            isWeapon = TRUE;
            break;
        case 2:
        case 3:
            id = 2;
            objectID = 0x1E1;
            hint = 25;
            isWeapon = TRUE;
            break;
        case 4:
            id = 9;
            objectID = 0x24E;
            hint = 26;
            isWeapon = TRUE;
            break;
        case 5:
            id = 8;
            objectID = 0x272;
            hint = 27;
            isWeapon = TRUE;
            break;
        case 6:
            id = 3;
            objectID = 0x270;
            hint = 28;
            isItem = TRUE;
            break;
        case 7:
            id = 16;
            objectID = 0x18A;
            hint = 29;
            isItem = TRUE;
            break;
        case 8:
        case 10:
            id = 14;
            objectID = 0x2F4;
            hint = 30;
            isWeapon = TRUE;
            break;
        case 9:
            id = 13;
            objectID = 0x2F5;
            hint = 31;
            isWeapon = TRUE;
            break;
        case 11:
            id = 12;
            objectID = 0x2F6;
            hint = 32;
            isWeapon = TRUE;
            break;
        case 12:
            id = 11;
            objectID = 0x317;
            hint = 33;
            isWeapon = TRUE;
            break;
        case 13:
            id = 10;
            objectID = 0x316;
            hint = 34;
            isWeapon = TRUE;
            break;
        case 14:
            id = 7;
            objectID = 0x2F1;
            hint = 35;
            isWeapon = TRUE;
            break;
        case 15:
            id = 6;
            objectID = 0x2F2;
            hint = 36;
            isWeapon = TRUE;
            break;
        case 16:
            id = 4;
            objectID = 0x2F3;
            hint = 37;
            isWeapon = TRUE;
            break;
        case 17:
            id = 22;
            objectID = 0x2C1;
            hint = 38;
            isItem = TRUE;
            break;
        case 18:
            id = 9;
            objectID = 0x2F0;
            hint = 39;
            isItem = TRUE;
            break;
        case 19:
            id = 1;
            objectID = 0x17D;
            hint = 40;
            isItem = TRUE;
            break;
        case 20:
            id = 5;
            objectID = 0x271;
            hint = 41;
            isWeapon = TRUE;
            break;
    }
    if (isWeapon && !(character->unkA.half_unsigned & (1 << id))) {
        def = controlGetWeaponDef(id);
        character->unkA.half_unsigned |= 1 << id;
        character->unk6F++;
        character->unk34[id] = def->maxAmmo;
        character->unk14[id] = def->startAmmo;
        character->unk54[id] = def->unk3;
        chestSpawnItem(objectID, x, y, z, 8.0f, height, 1.0f);
        hinttextStart(hint, 0);
        return TRUE;
    }
    if (isItem && !mainPlayerHas(0, playerData->character, id)) {
        mainPlayerCollected(0, playerData->character, id);
        chestSpawnItem(objectID, x, y, z, 8.0f, height, 1.0f);
        hinttextStart(hint, 0);
        return TRUE;
    }
    hinttextStart(HINT_CHEST_NOTHING_NEW, 0);
    return FALSE;
}

// Checks if the player already has the contents of a chest.
s32 chestContentsOwned(s32 contents) {
    MultiCharacter *character;

    character = mainGetGameCharacter(0, mainGetNextCharacter());
    switch (contents) {
        case 0:
            if (character->unkA.half_unsigned & 0x8) {
                return TRUE;
            }
            break;
        case 1:
            if (character->unkA.half_unsigned & 0x2) {
                return TRUE;
            }
            break;
        case 2:
        case 3:
            if (character->unkA.half_unsigned & 0x4) {
                return TRUE;
            }
            break;
        case 4:
            if (character->unkA.half_unsigned & 0x200) {
                return TRUE;
            }
            break;
        case 5:
            if (character->unkA.half_unsigned & 0x100) {
                return TRUE;
            }
            break;
        case 6:
            if (mainPlayerHas(0, mainGetNextCharacter(), 3)) {
                return TRUE;
            }
            break;
        case 7:
            if (mainAnyoneHas(16) || mainAnyoneHas(17)) {
                return TRUE;
            }
            break;
        case 8:
        case 10:
            if (character->unkA.half_unsigned & 0x4000) {
                return TRUE;
            }
            break;
        case 9:
            if (character->unkA.half_unsigned & 0x2000) {
                return TRUE;
            }
            break;
        case 11:
            if (character->unkA.half_unsigned & 0x1000) {
                return TRUE;
            }
            break;
        case 12:
            if (character->unkA.half_unsigned & 0x800) {
                return TRUE;
            }
            break;
        case 13:
            if (character->unkA.half_unsigned & 0x400) {
                return TRUE;
            }
            break;
        case 14:
            if (character->unkA.half_unsigned & 0x80) {
                return TRUE;
            }
            break;
        case 15:
            if (character->unkA.half_unsigned & 0x40) {
                return TRUE;
            }
            break;
        case 16:
            if (character->unkA.half_unsigned & 0x10) {
                return TRUE;
            }
            break;
        case 17:
            if (mainAnyoneHas(22)) {
                return TRUE;
            }
            break;
        case 18:
            if (mainPlayerHas(0, mainGetNextCharacter(), 9)) {
                return TRUE;
            }
            break;
        case 19:
            if (mainPlayerHas(0, mainGetNextCharacter(), 1)) {
                return TRUE;
            }
            break;
        case 20:
            if (character->unkA.half_unsigned & 0x20) {
                return TRUE;
            }
            break;
    }
    return FALSE;
}

void chestSpawnItem(s16 objectID, f32 x, f32 y, f32 z, f32 arg4, f32 arg5, f32 arg6) {
    ChestItemEntry entry;

    hinttextFreeObject();
    entry.objectID = objectID;
    entry.size = sizeof(ChestItemEntry);
    entry.unk3 = 0;
    entry.x = x;
    entry.y = y;
    entry.z = z;
    entry.unkA = arg4;
    entry.unkB = arg5;
    entry.unkC = arg6;
    gChestItem = objSetupObject((LevelObjectEntryCommon *) &entry, 1);
    if (gChestItem != NULL) {
        gChestItem->segment.unk3C = 0;
    }
}

void chestDismissDisplayedItem(void) {
    if (gChestItem != NULL) {
        gChestItem->unk88 = 1;
        gChestItem = NULL;
    }
}
