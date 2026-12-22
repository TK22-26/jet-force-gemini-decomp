#include "lights.h"
#include "camlight.h"
#include "camera.h"
#include "common.h"
#include "level.h"
#include "math/math.h"
#include "memory.h"
#include "objects.h"
#include "textures.h"

#define LIGHT_ENTRIES 4

/* Light types */
#define LIGHT_DIRECTIONAL 0
#define LIGHT_CYLINDER 2
#define LIGHT_SPOT 3

/* Size: 0x20 bytes */
typedef struct ObjectLightEntry {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u8 shift;
    /* 0x15 */ u8 max;
    /* 0x16 */ u8 range;
    /* 0x17 */ u8 min;
    /* 0x18 */ ObjectLightUnk70 *table;
    /* 0x1C */ s16 yaw;
    /* 0x1E */ s16 pitch;
} ObjectLightEntry;

/* Size: 0x90 bytes */
typedef struct ObjectLighting {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 max;
    /* 0x0D */ u8 min;
    /* 0x0E */ s16 numLights;
    /* 0x10 */ ObjectLightEntry lights[LIGHT_ENTRIES];
} ObjectLighting;

typedef struct LightObjectHeader {
    /* 0x00 */ u8 pad0[0x1E];
    /* 0x1E */ s8 lightingMode;
    /* 0x1F */ u8 pad1F[0x6];
    /* 0x25 */ s8 numLights;
    /* 0x26 */ u8 numFlares;
    /* 0x27 */ u8 pad27[0x21];
    /* 0x48 */ ObjectHeader48 *lights;
    /* 0x4C */ UnkStruct_Arg1 *flares;
    /* 0x50 */ u8 pad50[0x40];
    /* 0x90 */ f32 lightMax;
    /* 0x94 */ f32 lightMin;
    /* 0x98 */ u8 pad98[0x4];
    /* 0x9C */ s16 lightPitch;
    /* 0x9E */ s16 lightYaw;
    /* 0xA0 */ s16 lightShift;
} LightObjectHeader;

typedef struct LightModelInfo {
    /* 0x00 */ u8 pad0[0x2D];
    /* 0x2D */ u8 numJoints;
} LightModelInfo;

typedef struct LightModelInstance {
    /* 0x00 */ LightModelInfo *info;
    /* 0x04 */ u8 pad4[0x64];
    /* 0x68 */ Vec3f *joints;
} LightModelInstance;

/* View of Object with the fields used by the lighting code */
typedef struct LightObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x22];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[0x1];
    /* 0x3C */ void *entry;
    /* 0x40 */ LightObjectHeader *header;
    /* 0x44 */ u8 pad44[0x10];
    /* 0x54 */ ObjectLighting *lighting;
    /* 0x58 */ u8 pad58[0x10];
    /* 0x68 */ CamLight *glow;
    /* 0x6C */ LightModelInstance **models;
    /* 0x70 */ u8 pad70[0x8];
    /* 0x78 */ CamLight **flares;
    /* 0x7C */ u8 pad7C[0x24];
    /* 0xA0 */ u8 unkA0;
    /* 0xA1 */ u8 unkA1;
} LightObject;

typedef struct LightLevelHeader {
    /* 0x00 */ u8 pad0[0x6B];
    /* 0x6B */ s8 unk6B;
    /* 0x6C */ u8 pad6C[0x26];
    /* 0x92 */ s16 colourCycles[7];
    /* 0xA0 */ u8 padA0[0x34];
    /* 0xD4 */ s16 lightYaw;
    /* 0xD6 */ s16 lightPitch;
    /* 0xD8 */ u8 padD8[0x3];
    /* 0xDB */ u8 lightMax;
    /* 0xDC */ u8 lightMin;
    /* 0xDD */ u8 padDD[0x2];
    /* 0xDF */ u8 lightOverride;
} LightLevelHeader;

/* Size: 0x20 bytes */
typedef struct RomdefLight {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 type;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 red;
    /* 0x0D */ u8 green;
    /* 0x0E */ u8 blue;
    /* 0x0F */ u8 intensity;
    /* 0x10 */ s16 radius;
    /* 0x12 */ s16 height;
    /* 0x14 */ u8 pad14[2];
    /* 0x16 */ s16 yaw;
    /* 0x18 */ s16 pitch;
    /* 0x1A */ s16 yawSpeed;
    /* 0x1C */ s16 pitchSpeed;
    /* 0x1E */ u8 colourCycle;
    /* 0x1F */ u8 flags;
} RomdefLight;

typedef struct GlowingLightEntry {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 red;
    /* 0x0B */ u8 green;
    /* 0x0C */ u8 blue;
    /* 0x0D */ u8 alpha;
    /* 0x0E */ u16 distance;
    /* 0x10 */ u8 fadePercent;
    /* 0x11 */ u8 pad11[2];
    /* 0x13 */ u8 scale;
} GlowingLightEntry;

typedef struct LightModel {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ void *unk20;
    /* 0x24 */ u8 pad24[0x2B];
    /* 0x4F */ s8 numJoints;
    /* 0x50 */ u8 pad50[0x18];
    /* 0x68 */ void *unk68;
    /* 0x6C */ void *unk6C;
    /* 0x70 */ void *unk70;
} LightModel;

typedef struct LightModelRef {
    /* 0x00 */ LightModel *model;
    /* 0x04 */ void *vertices;
} LightModelRef;

extern void *D_800A1010_A1C10;
extern ObjectLightUnk70 *D_800F5B20_F6720;
extern ObjectLightEntry D_800F5B28_F6728;

void trackLightMove(void *trackLight, f32 x, f32 y, f32 z);
void trackLightColour(void *trackLight, s32 red, s32 green, s32 blue, s32 intensity);
void trackLightDelete(void *trackLight);
void mizarLightUp(LightObject *obj, ObjectLighting *lighting);
void lightMakeJointPositions(s32 count, void *lights, s32 numJoints, Matrix *joints, void *out);
void lightSingleLight(void *vertices, void *normals, ObjectLightEntry *light, void *positions, void *arg4);
void lightTwoLights(void *vertices, void *normals, void *positions, s32 numJoints, ObjectLightEntry *light1,
                    ObjectLightEntry *light2, void *arg6);
void lightMultiLight(void *vertices, void *normals, ObjectLightEntry *lights, void *arg3, void *positions,
                     s32 numJoints, s32 numLights);
void lightEnviroMap(void *arg0, void *arg1, void *arg2, void *positions);
void lightAttachTrackLight(LightSource *arg0);
void lightSelectObjectLights(LightObject *obj, ObjectLighting *lighting);
void lightSetObjectLight(ObjectLightEntry *light, s32 min, s32 max, s16 pitch, s16 yaw, s32 shift);

void freeLights(void) {
    if (D_800A1008_A1C08 != NULL) {
        mmFree(D_800A1008_A1C08);
        D_800A1008_A1C08 = NULL;
        D_800A100C_A1C0C = 0;
    }
    if (D_800F5B20_F6720 != NULL) {
        mmFree(D_800F5B20_F6720);
        D_800F5B20_F6720 = NULL;
    }
    if (D_800A1010_A1C10 != NULL) {
        mmFree(D_800A1010_A1C10);
        D_800A1010_A1C10 = NULL;
    }
    D_800A1004_A1C04 = 0;
    D_800A1000_A1C00 = 0;
}

void setupLights(s32 count, UNUSED s32 arg1, UNUSED s32 arg2) {
    s32 i;
    LightSource **buffer;

    freeLights();
    D_800A1000_A1C00 = count;
    buffer = (LightSource **) mmAlloc(D_800A1000_A1C00 * (sizeof(LightSource *) + sizeof(LightSource)), COLOUR_TAG_MAGENTA);
    D_800F5B20_F6720 = (ObjectLightUnk70 *) mmAlloc(
        (D_800A1000_A1C00 * sizeof(ObjectLightUnk70)) + sizeof(ObjectLightUnk70), COLOUR_TAG_MAGENTA);
    D_800A1010_A1C10 = mmAlloc(sizeof(ObjectLightUnk70) + sizeof(Matrix), COLOUR_TAG_MAGENTA);
    D_800A1008_A1C08 = buffer;
    D_800A100C_A1C0C = (LightSource *) ((u8 *) buffer + (D_800A1000_A1C00 * sizeof(LightSource *)));
    for (i = 0; i < D_800A1000_A1C00; i++) {
        D_800A1008_A1C08[i] = &D_800A100C_A1C0C[i];
        // The first table is the shared white one.
        D_800A100C_A1C0C[i].table = (ObjectLightUnk70 *) ((u8 *) D_800F5B20_F6720 + (i * sizeof(ObjectLightUnk70)) +
                                                          sizeof(ObjectLightUnk70));
    }
    lightCreateLightTable(0xFF, 0xFF, 0xFF, (s32 *) D_800F5B20_F6720);
}

extern f32 D_800AC360; // = 0.3000000119f
void *trackLightAdd(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s32 arg7);
void lightAttachTrackLight(LightSource *arg0) {
    if (!(arg0->flags & 0x40)) {
        arg0->trackLight = trackLightAdd(arg0->pos.x, arg0->pos.y, arg0->pos.z, arg0->radius * 1.25f,
                                         arg0->radius * 0.3000000119f, (s32) (arg0->red * arg0->intensity) >> 8,
                                         (s32) (arg0->green * arg0->intensity) >> 8,
                                         (s32) (arg0->blue * arg0->intensity) >> 8);
    } else {
        arg0->trackLight = NULL;
    }
}

LightSource *addRomdefLight(UNUSED Object *obj, RomdefLight *entry) {
    LightSource *light;
    LightLevelHeader *level;

    light = NULL;
    if (D_800A1004_A1C04 < D_800A1000_A1C00) {
        light = D_800A1008_A1C08[D_800A1004_A1C04];
        D_800A1004_A1C04++;
        light->type = (entry->type >> 4) & 0xF;
        light->falloff = entry->type & 0xF;
        if ((entry->unkB & 0xE0) == 0x40) {
            light->type = LIGHT_SPOT;
        }
        light->dirty = 7;
        light->flags = ~entry->flags & 0x61;
        light->unk4 = 0;
        light->joint = -1;
        light->home.x = 0.0f;
        light->home.y = 0.0f;
        light->home.z = 0.0f;
        light->owner = NULL;
        light->pos.x = entry->x;
        light->pos.y = entry->y;
        light->pos.z = entry->z;
        light->radius = entry->radius;
        light->height = light->radius;
        light->unk2C = light->radius;
        if (light->type == LIGHT_CYLINDER) {
            light->height = entry->height;
        }
        light->radiusSquare = light->radius * light->radius;
        light->radiusInverse = 1.0f / light->radius;
        light->red = entry->red;
        light->green = entry->green;
        light->blue = entry->blue;
        light->intensity = entry->intensity;
        light->intensityF = entry->intensity;
        light->colourCycle.unkC = NULL;
        if (entry->colourCycle < 7) {
            level = (LightLevelHeader *) levelGetLevel();
            if (level->colourCycles[entry->colourCycle] != -1) {
                initColourCycle(&light->colourCycle, level->colourCycles[entry->colourCycle]);
            }
        }
        light->yaw = entry->yaw;
        light->yawSpeed = entry->yawSpeed;
        light->pitch = entry->pitch;
        light->pitchSpeed = entry->pitchSpeed;
        lightAttachTrackLight(light);
        lightUpdateLightSource(light, 0);
    }
    return light;
}

ObjectLight *addObjectLight(Object *obj, ObjectHeader48 *entry) {
    LightSource *light;

    light = NULL;
    if (D_800A1004_A1C04 < D_800A1000_A1C00) {
        light = D_800A1008_A1C08[D_800A1004_A1C04];
        D_800A1004_A1C04++;
        light->type = entry->unk0;
        light->falloff = entry->unk1;
        light->dirty = 7;
        light->flags = entry->unk2;
        light->unk4 = entry->unk4;
        light->joint = entry->unk3;
        light->home.x = entry->unk6;
        light->home.y = entry->unk8;
        light->home.z = entry->unkA;
        light->owner = obj;
        light->pos.x = light->home.x;
        light->pos.y = light->home.y;
        light->pos.z = light->home.z;
        light->radius = entry->unkC;
        light->height = light->radius;
        light->unk2C = light->radius;
        if (light->type == LIGHT_CYLINDER) {
            light->height = entry->unkE;
        }
        light->radiusSquare = light->radius * light->radius;
        light->radiusInverse = 1.0f / light->radius;
        light->red = entry->unk10;
        light->green = entry->unk11;
        light->blue = entry->unk12;
        light->intensity = entry->unk13;
        light->intensityF = entry->unk13;
        if (entry->unk14 != -1) {
            initColourCycle(&light->colourCycle, entry->unk14);
        } else {
            light->colourCycle.unkC = NULL;
        }
        light->yaw = entry->unk16 << 8;
        light->yawSpeed = 0;
        light->pitch = entry->unk17 << 8;
        light->pitchSpeed = 0;
        lightAttachTrackLight(light);
        lightUpdateLightSource(light, 0);
    }
    return light;
}

void turnLightOff(UnkLight *light) {
    light->unk3 &= ~1;
}

void turnLightOn(UnkLight *light) {
    light->unk3 |= 1;
}

void toggleLight(UnkLight *light) {
    light->unk3 ^= 1;
}

void changeLightColour(UnkLight *light, u8 red, u8 green, u8 blue) {
    light->red = red;
    light->green = green;
    light->blue = blue;
    light->unk2 |= 2;
    light->unk54 = 0;
}

void changeLightColourCycle(LightSource *light, s32 cycle) {
    initColourCycle(&light->colourCycle, cycle);
}

void changeLightIntensity(UnkLight *light, u8 intensity) {
    light->unk43 = intensity;
    light->unk44 = intensity;
    if (light->unk6C != 0) {
        light->unk2 |= 2;
    }
}

void lightUpdateLights(s32 arg0) {
    s32 i;
    for (i = 0; i < D_800A1004_A1C04; i++) {
        lightUpdateLightSource(D_800A1008_A1C08[i], arg0);
    }
}

// Same as func_80032424 in DKR
void lightUpdateLightSource(LightSource *light, s32 updateRate) {
    Vec3s angle;
    LightObject *owner;
    LightModelInstance *model;
    LightModelInfo *info;

    owner = (LightObject *) light->owner;
    if (owner != NULL && owner->unkA0 == 0) {
        if (light->joint >= 0) {
            model = owner->models[owner->modelIndex];
            if (model != NULL) {
                info = model->info;
                if (light->joint < info->numJoints) {
                    light->pos.x = model->joints[light->joint].x;
                    light->pos.y = model->joints[light->joint].y;
                    light->pos.z = model->joints[light->joint].z;
                    light->dirty |= 1;
                }
            }
        } else {
            pointListRPY(1, &owner->trans.rotation, light->home.f, light->pos.f);
            light->pos.x += owner->trans.position.x;
            light->pos.y += owner->trans.position.y;
            light->pos.z += owner->trans.position.z;
            light->dirty |= 1;
        }
        light->dirty |= 4;
        if (light->trackLight != NULL) {
            trackLightMove(light->trackLight, light->pos.x, light->pos.y, light->pos.z);
        }
    }
    if (light->colourCycle.unkC != NULL) {
        updateColourCycle(&light->colourCycle, updateRate);
        light->red = light->colourCycle.unk8;
        light->green = light->colourCycle.unk9;
        light->blue = light->colourCycle.unkA;
        if (!(light->flags & 0x10)) {
            light->intensity = light->colourCycle.unkB;
            light->intensityF = light->intensity;
        }
        light->dirty |= 2;
    }
    if (light->yawSpeed != 0) {
        light->yaw += light->yawSpeed * updateRate;
        light->dirty |= 4;
    }
    if (light->pitchSpeed != 0) {
        light->pitch += light->pitchSpeed * updateRate;
        light->dirty |= 4;
    }
    if ((light->dirty & 1) || (owner != NULL && owner->unkA0 == 0)) {
        light->minY = light->pos.y - light->height;
        light->maxY = light->pos.y + light->height;
    }
    if (light->dirty & 2) {
        lightCreateLightTable(light->red, light->green, light->blue, (s32 *) light->table);
        if (light->trackLight != NULL) {
            trackLightColour(light->trackLight, light->red, light->green, light->blue, light->intensity);
        }
    }
    if (light->dirty & 4) {
        if (light->type == LIGHT_SPOT || light->type == LIGHT_DIRECTIONAL) {
            light->direction.z = -1.0f;
            angle.x = light->yaw;
            angle.y = light->pitch;
            angle.z = 0;
            mathOneFloatPY(&angle, &light->direction);
            if (owner != NULL && owner->unkA0 == 0) {
                pointListRPY(1, &owner->trans.rotation, light->direction.f, light->direction.f);
            }
            light->direction.x = -light->direction.x;
            light->direction.y = -light->direction.y;
            light->direction.z = -light->direction.z;
        }
    }
    light->dirty = 0;
}

void killLight(void *light) {
    s32 i;
    LightSource *found;
    UNUSED s32 pad;
    void *trackLight;

    found = NULL;
    for (i = 0; i < D_800A1004_A1C04 && found == NULL; i++) {
        if (light == D_800A1008_A1C08[i]) {
            found = D_800A1008_A1C08[i];
        }
    }
    if (found != NULL) {
        trackLight = ((LightSource *) light)->trackLight;
        if (trackLight != NULL) {
            trackLightDelete(trackLight);
        }
        D_800A1004_A1C04--;
        for (i--; i < D_800A1004_A1C04; i++) {
            D_800A1008_A1C08[i] = D_800A1008_A1C08[i + 1];
        }
        D_800A1008_A1C08[D_800A1004_A1C04] = found;
    }
}

UNUSED LightSource **lightGetLights(s32 *arg0) {
    *arg0 = D_800A1004_A1C04;
    return D_800A1008_A1C08;
}

LightSource *lightGetStrongestEffect(f32 x, f32 y, f32 z) {
    LightSource *strongest;
    LightSource *light;
    f32 best;
    f32 strength;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    s32 i;

    strongest = NULL;
    best = 0.0f;
    i = D_800A1004_A1C04;
    while (i--) {
        light = D_800A1008_A1C08[i];
        if (light != NULL) {
            dx = x - light->pos.x;
            dy = y - light->pos.y;
            dz = z - light->pos.z;
            distance = (dx * dx) + (dy * dy) + (dz * dz);
            if (distance < light->radiusSquare) {
                strength = (1.0f - (sqrtf(distance) * light->radiusInverse)) * light->intensityF;
                if (best < strength) {
                    best = strength;
                    strongest = light;
                }
            }
        }
    }
    return strongest;
}

void lightUpdateObjects(void) {
    LightObject *obj;
    LightObject **objects;
    LightLevelHeader *level;
    ObjectLighting *lighting;
    s32 first;
    s32 last;

    objects = (LightObject **) objGetObjList(&first, &last);
    level = (LightLevelHeader *) levelGetLevel();
    if (level->unk6B != 0) {
        while (first < last) {
            obj = objects[first++];
            lighting = obj->lighting;
            if (lighting != NULL && obj->header->lightingMode == 0 && obj->unkA1 == 0) {
                mizarLightUp(obj, lighting);
            }
        }
    } else {
        while (first < last) {
            obj = objects[first++];
            lighting = obj->lighting;
            if (lighting != NULL && obj->header->lightingMode == 0 && obj->unkA1 == 0) {
                lightSelectObjectLights(obj, lighting);
            }
        }
    }
}

void lightSelectObjectLights(LightObject *obj, ObjectLighting *lighting) {
    s32 i;
    s32 j;
    s32 intensity;
    s32 strongest;
    LightSource *light;
    ObjectLightEntry *entry;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 cone;
    s32 min;
    s32 scale;
    LightLevelHeader *level;
    s32 weakest;

    lighting->numLights = 1;
    strongest = 0;
    level = (LightLevelHeader *) levelGetLevel();
    for (i = 0; i < D_800A1004_A1C04; i++) {
        light = D_800A1008_A1C08[i];
        if ((light->flags & 1) && light->intensity != 0) {
            if (light->type != LIGHT_DIRECTIONAL) {
                dx = light->pos.x - obj->trans.position.x;
                dy = light->pos.y - obj->trans.position.y;
                dz = light->pos.z - obj->trans.position.z;
                intensity = 0;
                distance = (dx * dx) + (dz * dz);
                switch (light->type) {
                    case LIGHT_CYLINDER:
                        if (distance < light->radiusSquare && light->minY < obj->trans.position.y &&
                            obj->trans.position.y <= light->maxY) {
                            intensity = lightDistanceCalc(light->intensityF, sqrtf(distance), light->radiusInverse,
                                                          light->falloff);
                        }
                        break;
                    case LIGHT_SPOT:
                        distance += dy * dy;
                        if (distance < light->radiusSquare) {
                            distance = sqrtf(distance);
                            cone = lightDirectionCalc(light->direction.x, light->direction.y, light->direction.z, dx,
                                                      dy, dz, distance);
                            if (cone > 0.0f) {
                                intensity = lightDistanceCalc(light->intensityF, distance, light->radiusInverse,
                                                              light->falloff) *
                                            cone;
                            }
                        }
                        break;
                    default:
                        distance += dy * dy;
                        if (distance < light->radiusSquare) {
                            intensity = lightDistanceCalc(light->intensityF, sqrtf(distance), light->radiusInverse,
                                                          light->falloff);
                        }
                        break;
                }
            } else {
                dx = light->direction.x;
                dy = light->direction.y;
                dz = light->direction.z;
                intensity = light->intensity;
            }
            if (intensity != 0) {
                if ((light->flags & 0x20) && strongest < intensity) {
                    strongest = intensity;
                }
                if (lighting->numLights < LIGHT_ENTRIES) {
                    entry = &lighting->lights[lighting->numLights];
                    lighting->numLights++;
                } else {
                    entry = &lighting->lights[1];
                    weakest = entry->max;
                    for (j = 2; j < LIGHT_ENTRIES; j++) {
                        if (lighting->lights[j].max < weakest) {
                            entry = &lighting->lights[j];
                            weakest = entry->max;
                        }
                    }
                    if (entry->max >= intensity) {
                        entry = NULL;
                    }
                }
                if (entry != NULL) {
                    entry->x = dx;
                    entry->y = dy;
                    entry->z = dz;
                    entry->shift = 0;
                    entry->unkC = (1 << (8 - lighting->lights[0].shift)) << 6;
                    entry->max = intensity;
                    entry->min = 0;
                    entry->range = intensity;
                    entry->unk10 = intensity << lighting->lights[0].shift;
                    entry->table = light->table;
                }
            }
        }
    }
    if (level->lightOverride != 0) {
        min = level->lightMin;
        intensity = level->lightMax - min;
    } else {
        min = lighting->min;
        intensity = lighting->max - min;
    }
    if (strongest >= 64) {
        scale = 319 - strongest;
        min = (scale * min) >> 8;
        intensity = (scale * intensity) >> 8;
    }
    lighting->lights[0].max = min + intensity;
    lighting->lights[0].range = intensity;
    lighting->lights[0].min = min;
    lighting->lights[0].unk10 = intensity << lighting->lights[0].shift;
}

f32 lightDistanceCalc(f32 arg0, f32 arg1, f32 arg2, s32 arg3) {
    f32 temp;

    temp = arg1 * arg2;
    switch (arg3) {
        case 1:
            temp = 1.0f - temp;
            break;
        case 2:
            temp = 1.0f - sqrtf(temp);
            break;
        case 3:
            temp = Cosf(temp * 16384.0f);
            break;
        case 4:
            temp = Cosf(temp * 16384.0f);
            temp *= temp;
            break;
        case 5:
            temp = 1.0f - temp;
            temp *= temp;
            break;
    }
    return arg0 * temp;
}

f32 lightDirectionCalc(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6) {
    f32 temp_f0;
    f32 var_f2;

    if (arg6 > 0.0f) {
        temp_f0 = 1.0f / arg6;
        var_f2 = (arg3 * temp_f0 * arg0) + (arg4 * temp_f0 * arg1) + (arg5 * temp_f0 * arg2);
        if (var_f2 < 0.0f) {
            var_f2 = 0.0f;
        }
    } else {
        var_f2 = 1.0f;
    }
    return var_f2;
}

void lightObject(LightObject *obj, LightModelRef *modelRef, ObjectLighting *lighting, Matrix *joints) {
    s32 numJoints;
    s32 max;
    s32 min;
    s32 range;
    s32 unk10;
    Matrix mtx;
    LightModel *model;
    UNUSED s32 pad[4];
    Vec3f pos;
    ObjectLightEntry *light;
    Camera *camera;

    model = modelRef->model;
    if (lighting == NULL && model->unk70 == NULL) {
        return;
    }
    numJoints = model->numJoints;
    if (numJoints <= 0) {
        if (joints == NULL) {
            matrix_SCL_RPY_XYZ(&obj->trans, mtx);
            joints = &mtx;
        }
        numJoints = 1;
    }
    if (lighting != NULL) {
        light = lighting->lights;
        if (1.0f != lighting->scale) {
            max = light->max;
            min = light->min;
            range = light->range;
            unk10 = light->unk10;
            light->max = (s32) (max * lighting->scale);
            light->min = (s32) (min * lighting->scale);
            light->range = light->max - light->min;
            light->unk10 = light->range << light->shift;
        }
        light = lighting->lights;
        if (lighting->numLights > 0) {
            lightMakeJointPositions(lighting->numLights, light, numJoints, joints, D_800A1010_A1C10);
            if (lighting->numLights == 1) {
                lightSingleLight(modelRef->vertices, model->unk6C, light, D_800A1010_A1C10, model->unk68);
            } else if (lighting->numLights == 2) {
                lightTwoLights(modelRef->vertices, model->unk6C, D_800A1010_A1C10, numJoints, light,
                               &lighting->lights[1], model->unk68);
            } else {
                lightMultiLight(modelRef->vertices, model->unk6C, light, model->unk68, D_800A1010_A1C10, numJoints,
                                lighting->numLights);
            }
        }
        light = lighting->lights;
        if (1.0f != lighting->scale) {
            light->max = max;
            light->min = min;
            light->range = range;
            light->unk10 = unk10;
        }
    }
    if (model->unk70 != NULL) {
        camera = camGetPtr();
        pos.x = camera->trans.position.x - obj->trans.position.x;
        pos.y = camera->trans.position.y - obj->trans.position.y;
        pos.z = camera->trans.position.z - obj->trans.position.z;
        lightMakeJointPositions(1, &pos, numJoints, joints, D_800A1010_A1C10);
        lightEnviroMap(model->unk20, model->unk70, model->unk68, D_800A1010_A1C10);
    }
}

void lightDefaultObjectLight(s32 min, s32 max, s16 pitch, s16 yaw, s32 shift) {
    lightSetObjectLight(&D_800F5B28_F6728, min, max, pitch, yaw, shift);
}

void lightSetObjectLight(ObjectLightEntry *light, s32 min, s32 max, s16 pitch, s16 yaw, s32 shift) {
    Vec3s angle;
    Vec3f direction;

    min &= 0xFF;
    max &= 0xFF;
    shift &= 7;
    if (max < min) {
        min = max;
    }
    light->min = min;
    light->max = max;
    light->shift = shift;
    light->range = light->max - light->min;
    light->unk10 = light->range << light->shift;
    light->unkC = (1 << (8 - shift)) << 6;
    light->pitch = pitch;
    light->yaw = yaw;
    angle.y = pitch;
    angle.x = yaw;
    angle.z = 0;
    direction.x = 0.0f;
    direction.y = 0.0f;
    direction.z = 1.0f;
    mathOneFloatRPY(&angle, &direction);
    light->x = direction.x;
    light->y = direction.y;
    light->z = direction.z;
    light->table = D_800F5B20_F6720;
}

void lightSetupLightSources(Object *obj) {
    s32 i;
    for (i = 0; i < obj->segment.header->unk25; i++) {
        obj->unk74[i] = addObjectLight(obj, &obj->segment.header->unk48[i]);
    }
}

void lightSetupFlareSources(LightObject *obj) {
    s32 i;

    for (i = 0; i < obj->header->numFlares; i++) {
        obj->flares[i] = camlightAdd((CamLight_inner *) obj, &obj->header->flares[i]);
    }
}

s32 lightInitObjectLighting(LightObject *obj, ObjectLighting *lighting) {
    s32 size;
    LightLevelHeader *level;
    LightObjectHeader *header;

    level = (LightLevelHeader *) levelGetLevel();
    size = 0;
    header = obj->header;
    obj->lighting = lighting;
    if (header->lightingMode == 0) {
        size = sizeof(ObjectLighting);
        lighting->numLights = 1;
        if (level->lightOverride != 0) {
            lightSetObjectLight(&lighting->lights[0], level->lightMin, level->lightMax, level->lightPitch,
                                level->lightYaw + 0x8000, 0);
        } else {
            lightSetObjectLight(&lighting->lights[0], header->lightMin * 255.0f, header->lightMax * 255.0f,
                                header->lightPitch, header->lightYaw, header->lightShift);
        }
        lighting->unk4 = 255;
        lighting->unk5 = 255;
        lighting->unk6 = 255;
        lighting->unk7 = 255;
        lighting->unk8 = 255;
        lighting->unk9 = 255;
        lighting->unkA = 255;
        lighting->scale = 1.0f;
    } else if (header->lightingMode == 1) {
        lighting->unk4 = 255;
        lighting->unk5 = 255;
        lighting->unk6 = 255;
        lighting->unk7 = 0;
        lighting->scale = 1.0f;
        size = 8;
    }
    return (size & ~3) + 4;
}

void lightAdjustGlowingLight(LightObject *obj) {
    UnkStruct_Arg1 glow;
    GlowingLightEntry *entry;

    entry = obj->entry;
    glow.unk0 = 0x41;
    glow.unk1 = entry->scale;
    glow.unk8 = entry->x;
    glow.unkC = entry->y;
    glow.unk10 = entry->z;
    glow.unk14 = entry->red;
    glow.unk15 = entry->green;
    glow.unk16 = entry->blue;
    glow.unk17 = entry->alpha;
    glow.unk18 = 0x61;
    glow.unk1A = entry->distance;
    glow.unk1C = (entry->distance * entry->fadePercent) / 100;
    glow.unk1E = -1;
    glow.unk1F = 0;
    obj->glow = camlightAdd(NULL, &glow);
}

s32 lightKillGlowingLight(void *arg0) {
    camlightDelete(arg0);
    return 1;
}
