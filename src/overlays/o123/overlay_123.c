// RunLink resolves these imports on load. Keep the original header prototypes.
#define addObjectLight rl_addObjectLight
#define camlightAdd rl_camlightAdd
#define Sinf rl_Sinf

#include "common.h"
#include "camlight.h"
#include "lights.h"
#include "math/math.h"
#include "objects.h"

typedef enum SpinlightMode {
    SPINLIGHT_ROTATE,
    SPINLIGHT_YAW_WIDE,
    SPINLIGHT_YAW_NARROW,
    SPINLIGHT_PITCH_WIDE,
    SPINLIGHT_PITCH_NARROW
} SpinlightMode;

typedef struct Object_Spinlight {
    /* 0x00 */ ObjectLight *light;
    /* 0x04 */ CamLight *camLight;
    /* 0x08 */ u8 mode;
    /* 0x09 */ u8 yaw;
    /* 0x0A */ u8 pitch;
    /* 0x0B */ u8 roll;
    /* 0x0C */ s16 timer;
    /* 0x0E */ s16 period;
} Object_Spinlight;

typedef struct LevelObjectEntrySpinlight {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 modelIndex;
    /* 0x0B */ u8 yaw;
    /* 0x0C */ u8 pitch;
    /* 0x0D */ u8 red;
    /* 0x0E */ u8 green;
    /* 0x0F */ u8 blue;
    /* 0x10 */ u8 lightIntensity;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 lightRadius;
    /* 0x13 */ u8 camLightIntensity;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 camLightRadius;
    /* 0x16 */ u8 lightYaw;
    /* 0x17 */ u8 lightPitch;
    /* 0x18 */ u8 mode;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ s16 period;
} LevelObjectEntrySpinlight;

/* ObjectHeader keeps this byte in padding. */
typedef struct SpinlightHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 numberOfModels;
} SpinlightHeader;

void spinlightInit(Object *obj, LevelObjectEntrySpinlight *entry) {
    ObjectHeader48 light;
    UnkStruct_Arg1 camLight;
    Object_Spinlight *spinlight;

    spinlight = (Object_Spinlight *) obj->racer;
    if (entry->modelIndex < ((SpinlightHeader *) obj->segment.header)->numberOfModels) {
        ((CamLight_inner *) obj)->unk3A = entry->modelIndex;
    } else {
        ((CamLight_inner *) obj)->unk3A = ((SpinlightHeader *) obj->segment.header)->numberOfModels - 1;
    }
    obj->segment.trans.rotation.y_rotation = entry->yaw << 8;
    obj->segment.trans.rotation.x_rotation = entry->pitch << 8;
    spinlight->yaw = obj->segment.trans.rotation.y_rotation >> 8;
    spinlight->pitch = obj->segment.trans.rotation.x_rotation >> 8;
    spinlight->roll = obj->segment.trans.rotation.z_rotation >> 8;
    spinlight->light = NULL;
    spinlight->camLight = NULL;
    if (entry->lightRadius != 0) {
        light.unk0 = 3;
        light.unk1 = entry->unk11;
        light.unk2 = 0x61;
        light.unk3 = -1;
        light.unk4 = 0;
        light.unk6 = 0;
        light.unk8 = 0;
        light.unkA = 0;
        light.unkE = light.unkC = entry->lightRadius << 2;
        light.unk10 = entry->red;
        light.unk11 = entry->green;
        light.unk12 = entry->blue;
        light.unk13 = entry->lightIntensity;
        light.unk14 = -1;
        light.unk16 = entry->lightYaw;
        light.unk17 = entry->lightPitch;
        spinlight->light = addObjectLight(obj, &light);
    }
    if (entry->camLightRadius != 0) {
        camLight.unk0 = 0xC4;
        camLight.unk18 = 0x61;
        camLight.unk1 = 0x50;
        camLight.unk2 = entry->lightYaw << 8;
        camLight.unk4 = entry->lightPitch << 8;
        camLight.unk6 = 0;
        camLight.unk8 = 0.0f;
        camLight.unkC = 0.0f;
        camLight.unk10 = 0.0f;
        camLight.unk14 = entry->red;
        camLight.unk15 = entry->green;
        camLight.unk16 = entry->blue;
        camLight.unk17 = entry->camLightIntensity;
        camLight.unk1A = entry->camLightRadius << 2;
        camLight.unk1C = entry->camLightRadius << 2;
        camLight.unk1E = -1;
        spinlight->camLight = camlightAdd((CamLight_inner *) obj, &camLight);
    }
    spinlight->mode = entry->mode;
    spinlight->timer = 0;
    spinlight->period = entry->period;
}

void spinlightControl(Object *obj, s32 updateRate) {
    Object_Spinlight *spinlight;
    s32 angle;

    spinlight = (Object_Spinlight *) obj->racer;
    spinlight->timer += updateRate;
    while (spinlight->timer >= spinlight->period) {
        spinlight->timer -= spinlight->period;
    }
    obj->segment.trans.rotation.y_rotation = spinlight->yaw << 8;
    obj->segment.trans.rotation.x_rotation = spinlight->pitch << 8;
    angle = (spinlight->timer << 16) / spinlight->period;
    switch (spinlight->mode) {
        default:
            obj->segment.trans.rotation.y_rotation += angle;
            break;
        case SPINLIGHT_YAW_WIDE:
            obj->segment.trans.rotation.y_rotation += (s16) (16384.0f * Sinf(angle));
            break;
        case SPINLIGHT_YAW_NARROW:
            obj->segment.trans.rotation.y_rotation += (s16) (8192.0f * Sinf(angle));
            break;
        case SPINLIGHT_PITCH_WIDE:
            obj->segment.trans.rotation.x_rotation += (s16) (16384.0f * Sinf(angle));
            break;
        case SPINLIGHT_PITCH_NARROW:
            obj->segment.trans.rotation.x_rotation += (s16) (8192.0f * Sinf(angle));
            break;
    }
}
