// RunLink resolves these imports on load. Keep the original header prototypes.
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define trackLightMove rl_trackLightMove
#define trackLightAdd rl_trackLightAdd
#define trackLightColour rl_trackLightColour
#define mainGetGameFlag rl_mainGetGameFlag
#define mainSetGameFlag rl_mainSetGameFlag
#define addObjectLight rl_addObjectLight
#define changeLightIntensity rl_changeLightIntensity
#define hitInitObjectHit rl_hitInitObjectHit
#define amSndPlayXYZ rl_amSndPlayXYZ
#define mathRnd rl_mathRnd
#define sparkAdd rl_sparkAdd

#include "common.h"
#include "audio.h"
#include "lights.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"

// The object header stores this signed byte as padding.
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_MODELS(obj) ((SpotlightModelInstance **) (obj)->sprites)

#define SOUND_SPOTLIGHT_ON 0xD2
#define SOUND_SPOTLIGHT_BROKEN 0xD3

#define LIGHT_SPOT 3
#define LIGHT_NO_TRACK_LIGHT 0x40

typedef enum SpotlightType {
    SPOTLIGHT_NORMAL,
    SPOTLIGHT_FLAG_ON,      // Lit while its game flag is set.
    SPOTLIGHT_FLAG_OFF,     // Lit until its game flag is set. Breaking it sets the flag.
    SPOTLIGHT_INDESTRUCTIBLE
} SpotlightType;

enum SpotlightTurnFlags {
    SPOTLIGHT_TURN_YAW = 1,
    SPOTLIGHT_TURN_PITCH = 2
};

typedef struct Object_Spotlight {
    /* 0x00 */ u8 type;
    /* 0x01 */ u8 turnFlags;
    /* 0x02 */ u8 gameFlag;
    /* 0x03 */ u8 sparkCount;
    /* 0x04 */ u8 red;
    /* 0x05 */ u8 green;
    /* 0x06 */ u8 blue;
    /* 0x07 */ u8 intensity;
    /* 0x08 */ u8 lit;
    /* 0x0A */ s16 flickerTimer;
    /* 0x0C */ f32 rangeSquared;
    /* 0x10 */ s16 yawSpeed;
    /* 0x12 */ s16 pitchSpeed;
    /* 0x14 */ s16 minYaw;
    /* 0x16 */ s16 maxYaw;
    /* 0x18 */ s16 minPitch;
    /* 0x1A */ s16 maxPitch;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ UnkLight *objectLight;
    /* 0x24 */ f32 trackLightDistance;
    /* 0x28 */ f32 trackLightRadius;
    /* 0x2C */ void *trackLight;
} Object_Spotlight;

typedef struct LevelObjectEntrySpotlight {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 yaw;
    /* 0x0B */ u8 pitch;
    /* 0x0C */ s8 yawSpeed;
    /* 0x0D */ s8 pitchSpeed;
    /* 0x0E */ u8 yawRange;
    /* 0x0F */ u8 pitchRange;
    /* 0x10 */ u8 type;
    /* 0x11 */ u8 gameFlag;
    /* 0x12 */ u8 turnFlags;
    /* 0x13 */ u8 sparkCount;
    /* 0x14 */ u8 red;
    /* 0x15 */ u8 green;
    /* 0x16 */ u8 blue;
    /* 0x17 */ u8 intensity;
    /* 0x18 */ u8 lightRadius;
    /* 0x19 */ u8 lightFlags;
    /* 0x1A */ u8 lightType;
    /* 0x1B */ u8 pad1B;
    /* 0x1C */ u16 range;
    /* 0x1E */ u8 health;
    /* 0x1F */ u8 scale;
    /* 0x20 */ u8 trackLightDistance;
    /* 0x21 */ u8 trackLightRadius;
} LevelObjectEntrySpotlight;

typedef struct SpotlightModel {
    /* 0x00 */ u8 pad0[0x12];
    /* 0x12 */ s16 numberOfVertices;
    /* 0x14 */ u8 pad14[0x1C - 0x14];
    /* 0x1C */ Vertex *vertices;
} SpotlightModel;

typedef struct SpotlightModelInstance {
    /* 0x00 */ SpotlightModel *model;
    /* 0x04 */ Vertex *vertices;
} SpotlightModelInstance;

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

void trackLightMove(void *trackLight, f32 x, f32 y, f32 z);
void *trackLightAdd(f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, s32 red, s32 green, s32 blue);
void trackLightColour(void *trackLight, s32 red, s32 green, s32 blue, s32 intensity);
s32 mainGetGameFlag(s32 flag);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void *sparkAdd(SparkParams *params);

// Keep the light cast on the track in front of the spotlight.
void spotlightPlaceTrackLight(Object *obj, Object_Spotlight *spotlight) {
    f32 x;
    f32 y;
    f32 z;
    f32 sinYaw;
    f32 cosYaw;
    f32 sinPitch;
    f32 cosPitch;
    f32 distance;
    f32 radius;
    f32 innerRadius;
    UnkLight *objectLight;

    objectLight = spotlight->objectLight;
    if (objectLight != NULL) {
        sinYaw = Sinf(obj->segment.trans.rotation.y_rotation);
        cosYaw = Cosf(obj->segment.trans.rotation.y_rotation);
        sinPitch = Sinf(obj->segment.trans.rotation.x_rotation);
        cosPitch = Cosf(obj->segment.trans.rotation.x_rotation);
        innerRadius = spotlight->trackLightRadius * 0.4f;
        radius = spotlight->trackLightRadius;
        distance = spotlight->trackLightDistance;
        x = obj->segment.trans.x_position - distance * cosPitch * sinYaw;
        y = obj->segment.trans.y_position + distance * sinPitch;
        z = obj->segment.trans.z_position - distance * cosPitch * cosYaw;
        if (spotlight->trackLight != NULL) {
            trackLightMove(spotlight->trackLight, x, y, z);
        } else {
            spotlight->trackLight = trackLightAdd(x, y, z, radius, innerRadius,
                                                  (spotlight->red * spotlight->intensity) >> 8,
                                                  (spotlight->green * spotlight->intensity) >> 8,
                                                  (spotlight->blue * spotlight->intensity) >> 8);
        }
    }
}

s32 spotlightShouldBeLit(Object_Spotlight *spotlight) {
    switch (spotlight->type) {
        case SPOTLIGHT_NORMAL:
            return spotlight->lit;
        case SPOTLIGHT_FLAG_ON:
            return mainGetGameFlag(spotlight->gameFlag);
        case SPOTLIGHT_FLAG_OFF:
            return !mainGetGameFlag(spotlight->gameFlag);
    }
    return TRUE;
}

// Turn the spotlight. It slows to a stop once it is no longer lit.
void spotlightUpdateRotation(Object *obj, Object_Spotlight *spotlight, s32 updateRate) {
    if (spotlight->turnFlags & SPOTLIGHT_TURN_YAW) {
        if (!spotlight->lit) {
            spotlight->yawSpeed -= spotlight->yawSpeed >> 5;
            if (spotlight->yawSpeed >= -32 && spotlight->yawSpeed <= 32) {
                spotlight->yawSpeed = 0;
            }
        }
        obj->segment.trans.rotation.y_rotation += spotlight->yawSpeed * updateRate;
    }
    if (spotlight->turnFlags & SPOTLIGHT_TURN_PITCH) {
        if (!spotlight->lit) {
            spotlight->pitchSpeed -= spotlight->pitchSpeed >> 5;
            if (spotlight->pitchSpeed >= -32 && spotlight->pitchSpeed <= 32) {
                spotlight->pitchSpeed = 0;
            }
        }
        obj->segment.trans.rotation.x_rotation += spotlight->pitchSpeed * updateRate;
    }
}

void spotlightInit(Object *obj, LevelObjectEntrySpotlight *entry) {
    s32 i;
    ObjectHeader48 light;
    Object_Spotlight *spotlight;
    SpotlightModelInstance *instance;
    SpotlightModel *model;
    Vertex *source;
    Vertex *vertex;
    f32 range;

    spotlight = (Object_Spotlight *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->yaw << 8;
    obj->segment.trans.rotation.x_rotation = entry->pitch << 8;
    obj->segment.trans.scale = entry->scale * 0.01f;
    spotlight->type = entry->type;
    spotlight->turnFlags = entry->turnFlags;
    spotlight->gameFlag = entry->gameFlag;
    spotlight->sparkCount = entry->sparkCount;
    spotlight->red = entry->red;
    spotlight->green = entry->green;
    spotlight->blue = entry->blue;
    spotlight->intensity = entry->intensity;
    spotlight->lit = TRUE;
    spotlight->flickerTimer = 0;
    range = entry->range;
    spotlight->rangeSquared = range * range;
    spotlight->yawSpeed = entry->yawSpeed << 6;
    spotlight->pitchSpeed = entry->pitchSpeed << 6;
    spotlight->minYaw = obj->segment.trans.rotation.y_rotation - (entry->yawRange << 7);
    spotlight->maxYaw = obj->segment.trans.rotation.y_rotation + (entry->yawRange << 7);
    spotlight->minPitch = obj->segment.trans.rotation.x_rotation - (entry->pitchRange << 7);
    spotlight->maxPitch = obj->segment.trans.rotation.x_rotation + (entry->pitchRange << 7);
    spotlight->unk1C = 0;
    spotlight->lit = spotlightShouldBeLit(spotlight);
    spotlight->objectLight = NULL;
    spotlight->trackLight = NULL;
    light.unk0 = entry->lightType;
    light.unk1 = 3;
    light.unk2 = ~entry->lightFlags & 0x61;
    light.unk3 = -1;
    light.unk4 = 0;
    light.unk6 = 0;
    light.unk8 = 0;
    light.unkA = 0;
    light.unkC = entry->lightRadius << 3;
    light.unkE = entry->lightRadius << 3;
    light.unk10 = entry->red;
    light.unk11 = entry->green;
    light.unk12 = entry->blue;
    if (spotlight->lit) {
        light.unk13 = entry->intensity;
    } else {
        light.unk13 = 0;
    }
    light.unk14 = -1;
    light.unk16 = 0;
    light.unk17 = 0;
    if (entry->lightType == LIGHT_SPOT) {
        light.unk2 |= 0x40;
    }
    spotlight->objectLight = (UnkLight *) addObjectLight(obj, &light);
    spotlight->trackLightRadius = entry->trackLightRadius << 3;
    spotlight->trackLightDistance = entry->trackLightDistance << 3;
    if (entry->lightType == LIGHT_SPOT && !(entry->lightFlags & LIGHT_NO_TRACK_LIGHT)) {
        spotlightPlaceTrackLight(obj, spotlight);
    }
    OBJ_MODEL_INDEX(obj) = 0;
    hitInitObjectHit(obj, entry->health << 8, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    instance = OBJ_MODELS(obj)[0];
    if (instance != NULL) {
        // Black vertices take the colour of the light.
        model = instance->model;
        vertex = instance->vertices;
        source = model->vertices;
        i = model->numberOfVertices;
        while (i--) {
            if (source->r == 0 && source->g == 0 && source->b == 0) {
                vertex->r = spotlight->red;
                vertex->g = spotlight->green;
                vertex->b = spotlight->blue;
            }
            source++;
            vertex++;
        }
    }
}

void spotlightControl(Object *obj, s32 updateRate) {
    s32 i;
    SparkParams spark;
    void *trackLight;
    UnkLight *objectLight;
    Object_Spotlight *spotlight;

    spotlight = (Object_Spotlight *) obj->racer;
    objectLight = spotlight->objectLight;
    trackLight = spotlight->trackLight;
    if (spotlight->lit && spotlight->type != SPOTLIGHT_INDESTRUCTIBLE && obj->unk4C->unk6 > 0) {
        obj->unk4C->unk6 = obj->unk4C->unk6 - obj->unk5C->unk130 - obj->unk88;
        if (obj->unk4C->unk6 <= 0) {
            amSndPlayXYZ(SOUND_SPOTLIGHT_BROKEN, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            OBJ_MODEL_INDEX(obj) = 1;
            spotlight->lit = FALSE;
            if (objectLight != NULL) {
                changeLightIntensity(objectLight, 0);
            }
            if (trackLight != NULL) {
                trackLightColour(trackLight, spotlight->red, spotlight->green, spotlight->blue, 0);
            }
            if (spotlight->type == SPOTLIGHT_FLAG_OFF) {
                mainSetGameFlag(spotlight->gameFlag, 1);
            }
        }
    }
    spotlightUpdateRotation(obj, spotlight, updateRate);
    if (!spotlight->lit) {
        if (spotlight->flickerTimer != 0) {
            spotlight->flickerTimer -= updateRate;
            if (spotlight->flickerTimer <= 0) {
                spotlight->flickerTimer = 0;
                OBJ_MODEL_INDEX(obj) = 0;
                if (objectLight != NULL) {
                    changeLightIntensity(objectLight, spotlight->intensity);
                }
                if (trackLight != NULL) {
                    trackLightColour(trackLight, spotlight->red, spotlight->green, spotlight->blue,
                                     spotlight->intensity);
                }
                amSndPlayXYZ(SOUND_SPOTLIGHT_ON, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
                if (spotlight->sparkCount != 0) {
                    i = spotlight->sparkCount;
                    spark.position.x = obj->segment.trans.x_position;
                    spark.position.y = obj->segment.trans.y_position;
                    spark.position.z = obj->segment.trans.z_position;
                    spark.textureId = 20;
                    spark.duration = 10;
                    spark.opacity = 255;
                    spark.startColour = 0xFFFF80FF;
                    spark.endColour = 0xFF0000FF;
                    while (i--) {
                        spark.rotationY = mathRnd(-0x2000, 0x2000) + obj->segment.trans.rotation.y_rotation;
                        spark.rotationX = mathRnd(-0x2000, 0x2000) + obj->segment.trans.rotation.x_rotation;
                        spark.speed = mathRnd(10, 20) * 0.1f;
                        spark.length = mathRnd(12, 25) * 0.1f;
                        sparkAdd(&spark);
                    }
                }
            }
        } else {
            OBJ_MODEL_INDEX(obj) = 1;
#ifdef VERSION_pal
            spotlight->flickerTimer = mathRnd(25, 400);
#else
            spotlight->flickerTimer = mathRnd(30, 480);
#endif
            if (objectLight != NULL) {
                changeLightIntensity(objectLight, 0);
            }
            if (trackLight != NULL) {
                trackLightColour(trackLight, spotlight->red, spotlight->green, spotlight->blue, 0);
            }
        }
    }
    if (trackLight != NULL) {
        spotlightPlaceTrackLight(obj, spotlight);
    }
    obj->unk88 = 0;
}
