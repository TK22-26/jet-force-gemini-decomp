// RunLink resolves these imports on load. Keep the original header prototypes.
#define objTvTimes rl_objTvTimes
#define hitInitObjectHit rl_hitInitObjectHit
#define doorRegisterOpener rl_doorRegisterOpener
#define mainGetGameFlag rl_mainGetGameFlag
#define doorUnlock rl_doorUnlock
#define amSndPlay rl_amSndPlay
#define objAnimDframe rl_objAnimDframe
#define cutcameraActivate rl_cutcameraActivate
#define amDittyPlay rl_amDittyPlay
#define mainSetGameFlag rl_mainSetGameFlag

#include "common.h"
#include "audio.h"
#include "main.h"
#include "models.h"
#include "objects.h"

#define TARGET_STAGE_COUNT 4
#define TARGET_ANIM_SPEED 0.01f

#define SOUND_TARGET_STAGE 403
#define SOUND_TARGET_RESET 404
#define DITTY_TARGET_SWITCH 15

// Door flags used by spranim.c
#define DOOR_FLAG_REMOTE 0x10
#define DOOR_FLAG_40 0x40

typedef struct TargetSwitchEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 doorId;
    /* 0x0B */ u8 scale;
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ u8 camera;
    /* 0x11 */ u8 resetTime;
    /* 0x12 */ u8 health;
    /* 0x14 */ s16 gameFlag;
} TargetSwitchEntry;

typedef struct TargetSwitchData {
    /* 0x00 */ s16 timer;
    /* 0x02 */ s16 resetTime;
    /* 0x04 */ s16 gameFlag;
    /* 0x06 */ u16 health;
    /* 0x08 */ u8 doorId;
    /* 0x09 */ u8 camera;
    /* 0x0A */ u8 activated;
    /* 0x0B */ u8 stage;
    /* 0x0C */ u8 registered;
} TargetSwitchData;

// The object header stores this signed byte as padding.
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 doorRegisterOpener(s32 id, u16 flags);
void doorUnlock(s32 id, u16 flags);
s32 mainGetGameFlag(s32 flag);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void cutcameraActivate(s32 id);
void amDittyPlay(u8 seqID);

// Animation position for each stage of damage.
f32 D_overlay_125_00000590_1FCA6E0[TARGET_STAGE_COUNT + 1] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

void targetswitchInit(Object *obj, TargetSwitchEntry *entry) {
    TargetSwitchData *data;

    data = (TargetSwitchData *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.scale = (u32) entry->scale * 0.05f;
    data->resetTime = objTvTimes(entry->resetTime);
    data->timer = data->resetTime;
    data->health = entry->health << 8;
    data->camera = entry->camera;
    data->activated = FALSE;
    data->doorId = entry->doorId;
    data->stage = 0;
    data->registered = FALSE;
    data->gameFlag = entry->gameFlag;
    hitInitObjectHit(obj, data->health, 1, 24, 0, 5, -8, obj->segment.trans.scale * 10.0f,
                     obj->segment.trans.scale * 10.0f, -1.0f, 1.0f, 1);
}

void targetswitchControl(Object *obj, s32 updateRate) {
    TargetSwitchData *data;
    s32 i;
    s32 j;
    s16 *offset;
    ModelTextureState *state;
    s32 stage;
    s32 textureOffset;
    s32 textureIndex;
    s32 stageHealth;
    ModelInstance_JFG *instance;
    ObjectModel_JFG *model;
    TextureHeader *texture;
    f32 targetFrame;
    f32 rate;

    data = (TargetSwitchData *) obj->racer;
    if (!data->registered) {
        data->registered = doorRegisterOpener(data->doorId, DOOR_FLAG_40);
    }
    if (!data->activated && data->gameFlag != 0 && mainGetGameFlag(data->gameFlag)) {
        obj->segment.unk28 = 1.0f;
        obj->unk4C->unk6 = 0;
        data->stage = TARGET_STAGE_COUNT;
        data->activated = TRUE;
        doorUnlock(data->doorId, 0);
    }
    stageHealth = data->health >> 10;
    if (obj->unk4C->unk6 < 0) {
        obj->unk4C->unk6 = 0;
    }
    if (obj->unk4C->unk6 > 0 && obj->unk4C->unk6 < data->health) {
        if (updateRate < data->timer) {
            data->timer -= updateRate;
        } else {
            data->timer = data->resetTime;
            obj->unk4C->unk6 = data->health;
            amSndPlay(SOUND_TARGET_RESET, NULL);
        }
    }
    instance = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    model = instance->objModel;
    stage = TARGET_STAGE_COUNT - ((obj->unk4C->unk6 >> 8) / stageHealth);
    if ((obj->unk4C->unk6 >> 8) % stageHealth) {
        stage--;
    }
    if (stage != data->stage) {
        amSndPlay(SOUND_TARGET_STAGE, NULL);
        data->stage = stage;
    }
    rate = updateRate;
    targetFrame = D_overlay_125_00000590_1FCA6E0[stage];
    if (targetFrame < obj->segment.unk28) {
        objAnimDframe(obj, -TARGET_ANIM_SPEED, rate);
        if (obj->segment.unk28 < targetFrame) {
            obj->segment.unk28 = targetFrame;
        }
    } else {
        objAnimDframe(obj, TARGET_ANIM_SPEED, rate);
        if (targetFrame < obj->segment.unk28) {
            obj->segment.unk28 = targetFrame;
        }
    }
    if (stage == TARGET_STAGE_COUNT && !data->activated) {
        data->activated = TRUE;
        if (data->camera != 0) {
            cutcameraActivate(data->camera);
        }
        amDittyPlay(DITTY_TARGET_SWITCH);
        doorUnlock(data->doorId, DOOR_FLAG_REMOTE);
        if (data->gameFlag != 0) {
            mainSetGameFlag(data->gameFlag, TRUE);
        }
    }
    for (i = 0; i < TARGET_STAGE_COUNT; i++) {
        state = instance->unk74;
        offset = instance->unk78[instance->unkB];
        if (stage > 0) {
            textureOffset = 0x100;
            stage--;
        } else {
            textureOffset = 0;
        }
        for (j = 0; j < model->unk2C; j++) {
            textureIndex = state->unk4 & 0xFF;
            texture = model->textures[textureIndex].texture;
            if (textureIndex == i + 4) {
                state->unk0 = textureOffset;
            }
            *offset++ = (state->unk0 >> 8) * texture->textureSize;
            if (state->unk2 >= 0) {
                *offset++ = (state->unk2 >> 8) * texture->textureSize;
            }
            state++;
        }
    }
}
