// RunLink resolves these imports on load. Keep the original header prototypes.
#define objSetupObject rl_objSetupObject
#define mathRnd rl_mathRnd
#define changeLightColour rl_changeLightColour
#define changeLightIntensity rl_changeLightIntensity
#define hitInitObjectHit rl_hitInitObjectHit
#define hitPlayer rl_hitPlayer
#define amSndPlayXYZ rl_amSndPlayXYZ
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define mathMtxXFMF rl_mathMtxXFMF
#define camGetProjZ rl_camGetProjZ
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride
#define camDoSprite rl_camDoSprite

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "lights.h"
#include "math/math.h"
#include "objects.h"
#include "textures.h"

#define PARTICLE_COUNT 20
#define MAX_HIT_PLAYERS 8

#define SOUND_REGIONID_ON 0x210
#define SOUND_REGIONID_OFF 0x211

#define OBJECT_REGIONID_GLOW 0xC3

// Lights attached to the object.
#define OBJ_LIGHTS(obj) ((UnkLight **) (obj)->unk74)
#define OBJ_HEADER(obj) ((RegionObjectHeader *) (obj)->segment.header)
#define OBJ_ENTRY(obj) ((LevelObjectEntryRegionId *) (obj)->segment.unk3C)

/* Size: 0x10 bytes. A sprite circling the region. */
typedef struct RegionParticle {
    /* 0x00 */ s16 angle;
    /* 0x02 */ s16 heightAngle;
    /* 0x04 */ s16 speed;
    /* 0x06 */ s16 heightSpeed;
    /* 0x08 */ f32 radius; // Fraction of the region's radius.
    /* 0x0C */ s8 scaleAngle;
    /* 0x0D */ s8 scaleSpeed;
    /* 0x0E */ s8 roll;
    /* 0x0F */ s8 rollSpeed;
} RegionParticle;

typedef struct Object_RegionId {
    /* 0x000 */ s16 topRadius;
    /* 0x002 */ s16 height;
    /* 0x004 */ s16 bottomRadius;
    /* 0x006 */ s16 unk6;
    /* 0x008 */ s16 unk8;
    /* 0x00A */ s16 hitRadius;
    /* 0x00C */ u8 red;
    /* 0x00D */ u8 green;
    /* 0x00E */ u8 blue;
    /* 0x00F */ u8 opacity;
    /* 0x010 */ Object *glow;
    /* 0x014 */ RegionParticle particles[PARTICLE_COUNT];
    /* 0x154 */ u8 active; // A player is inside the region.
} Object_RegionId;

typedef struct LevelObjectEntryRegionId {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 colour;
    /* 0x0B */ u8 topRadius;
    /* 0x0C */ u8 height;
    /* 0x0D */ u8 bottomRadius;
    /* 0x0E */ u8 yaw;
    /* 0x0F */ u8 pitch;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 hitRadius;
    /* 0x13 */ u8 particleSpeed;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 unk16;
    /* 0x17 */ u8 unk17;
} LevelObjectEntryRegionId;

typedef struct LevelObjectEntryGlow {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 red;
    /* 0x17 */ u8 green;
    /* 0x18 */ u8 blue;
    /* 0x19 */ u8 opacity;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ s16 rotationX;
    /* 0x22 */ s16 rotationY;
} LevelObjectEntryGlow;

typedef struct Object_Glow {
    /* 0x00 */ u8 pad0[0xB8];
    /* 0xB8 */ f32 unkB8;
    /* 0xBC */ f32 unkBC;
} Object_Glow;

typedef struct RegionObjectHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ Sprite **sprites;
} RegionObjectHeader;

typedef struct RegionColour {
    /* 0x00 */ u8 red;
    /* 0x01 */ u8 green;
    /* 0x02 */ u8 blue;
    /* 0x03 */ u8 pad3;
} RegionColour;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
f32 camGetProjZ(f32 x, f32 y, f32 z);

RegionColour gRegionColours[4] = {
    { 8, 255, 32, 0 },
    { 255, 32, 8, 0 },
    { 32, 8, 255, 0 },
    { 32, 32, 32, 0 },
};

void regionidCreateGlow(Object *obj) {
    Object_RegionId *region;
    LevelObjectEntryRegionId *entry;
    LevelObjectEntryGlow glow;
    Object *child;

    if (OBJ_ENTRY(obj) != NULL) {
        entry = OBJ_ENTRY(obj);
        region = (Object_RegionId *) obj->racer;
        glow.common.objectID = OBJECT_REGIONID_GLOW;
        glow.common.x = obj->segment.trans.x_position;
        glow.common.y = obj->segment.trans.y_position;
        glow.common.z = obj->segment.trans.z_position;
        glow.unkA = entry->unk14;
        glow.unkC = entry->unk15;
        glow.unkE = 0;
        glow.unk10 = 0;
        glow.unk12 = entry->unk17;
        glow.unk14 = 10;
        glow.unk15 = 50;
        glow.red = region->red;
        glow.green = region->green;
        glow.blue = region->blue;
        glow.opacity = 128;
        glow.unk1A = entry->unk16;
        glow.unk1C = 100;
        glow.unk1D = 100;
        glow.unk1E = 6;
        glow.unk1F = 0;
        glow.rotationX = obj->segment.trans.rotation.x_rotation + 0x4000;
        glow.rotationY = obj->segment.trans.rotation.y_rotation;
        child = objSetupObject(&glow.common, OBJECT_SPAWN_UNK01);
        region->glow = child;
        if (child != NULL) {
            child->segment.unk3C = 0;
        }
    }
}

void regionidInit(Object *obj, LevelObjectEntryRegionId *entry) {
    Object_RegionId *region;
    RegionParticle *particle;
    s32 i;
    s32 speed;

    region = (Object_RegionId *) obj->racer;
    obj->segment.trans.rotation.y_rotation = entry->yaw << 8;
    obj->segment.trans.rotation.x_rotation = entry->pitch << 8;
    region->topRadius = entry->topRadius * 10;
    region->height = entry->height * 10;
    region->bottomRadius = entry->bottomRadius * 10;
    region->unk6 = entry->unk10 << 5;
    region->unk8 = entry->unk11 << 5;
    region->hitRadius = entry->hitRadius << 4;
    region->red = gRegionColours[entry->colour & 3].red;
    region->green = gRegionColours[entry->colour & 3].green;
    region->blue = gRegionColours[entry->colour & 3].blue;
    region->opacity = 0;
    speed = entry->particleSpeed;
    particle = region->particles;
    i = PARTICLE_COUNT;
    while (i--) {
        particle->angle = mathRnd(0, 0x10000);
        particle->heightAngle = mathRnd(0, 0x10000);
        particle->speed = mathRnd(speed, speed * 2);
        particle->heightSpeed = mathRnd(182, 364);
        particle->radius = mathRnd(75, 100) * 0.01f;
        particle->scaleAngle = mathRnd(-128, 127);
        particle->scaleSpeed = mathRnd(4, 12);
        particle->roll = mathRnd(-128, 127);
        particle->rollSpeed = mathRnd(1, 8);
        particle++;
    }
    if (OBJ_LIGHTS(obj) != NULL && OBJ_LIGHTS(obj)[0] != NULL) {
        changeLightColour(OBJ_LIGHTS(obj)[0], region->red, region->green, region->blue);
    }
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, obj->segment.trans.scale * 96.0f,
                     obj->segment.trans.scale * 96.0f, -1.0f, 1.0f, 1);
}

void regionidControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 j;
    s32 count;
    s32 lastOpacity;
    s32 opacity;
    f32 topRadius;
    f32 bottomRadius;
    f32 radiusScale;
    f32 height;
    f32 radius;
    f32 distance;
    Object_RegionId *region;
    RegionParticle *particle;
    Object *players[MAX_HIT_PLAYERS];
    Object_Glow *glow;

    region = (Object_RegionId *) obj->racer;
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                  region->hitRadius, 0, players);
    lastOpacity = opacity = region->opacity;
    if (count != 0) {
        opacity += updateRate * 4;
        if (opacity > 255) {
            opacity = 255;
        }
        if (!region->active) {
            amSndPlayXYZ(SOUND_REGIONID_ON, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            region->active = TRUE;
        }
    } else {
        opacity -= updateRate * 8;
        if (opacity < 0) {
            opacity = 0;
        }
        if (region->active) {
            amSndPlayXYZ(SOUND_REGIONID_OFF, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            region->active = FALSE;
        }
    }
    region->opacity = opacity;
    if (opacity != 0) {
        topRadius = region->topRadius;
        bottomRadius = region->bottomRadius;
        radiusScale = (topRadius - bottomRadius) * 0.5f;
        particle = region->particles;
        i = PARTICLE_COUNT;
        while (i--) {
            j = updateRate;
            while (j--) {
                particle->heightAngle += particle->heightSpeed;
                height = Cosf(particle->heightAngle) + 1.0f;
                radius = (radiusScale * height + bottomRadius) * particle->radius;
                distance = (particle->speed << 16) * (3.0f - height);
                particle->angle += (s32) (distance / (6.283186f * radius));
                particle->scaleAngle += particle->scaleSpeed;
                particle->roll += particle->rollSpeed;
            }
            particle++;
        }
    }
    if (region->glow == NULL) {
        regionidCreateGlow(obj);
    }
    if (region->glow != NULL) {
        glow = (Object_Glow *) region->glow->racer;
        glow->unkBC = glow->unkB8 = opacity / 255.0f;
    }
    if (lastOpacity != opacity && OBJ_LIGHTS(obj) != NULL && OBJ_LIGHTS(obj)[0] != NULL) {
        changeLightIntensity(OBJ_LIGHTS(obj)[0], opacity);
    }
}

void regionidDraw(Gfx **gfx, Mtx **mtx, Vertex **vtx, Object *obj) {
    s32 i;
    s32 j;
    s32 swap;
    u8 order[PARTICLE_COUNT];
    f32 topRadius;
    f32 bottomRadius;
    f32 topHeight;
    f32 bottomHeight;
    f32 height;
    f32 radius;
    f32 depth;
    f32 scale;
    f32 y;
    f32 x;
    f32 radiusScale;
    f32 heightScale;
    Vec3f *position;
    Matrix matrix;
    f32 depths[PARTICLE_COUNT];
    ObjectSegment1 segment;
    Sprite *sprite;
    Object_RegionId *region;
    Vec3f positions[PARTICLE_COUNT];
    RegionParticle *particle;

    region = (Object_RegionId *) obj->racer;
    if (region->opacity != 0) {
        if (OBJ_HEADER(obj) != NULL && OBJ_HEADER(obj)->sprites != NULL) {
            sprite = OBJ_HEADER(obj)->sprites[0];
            y = obj->segment.trans.y_position;
            scale = obj->segment.trans.scale;
            obj->segment.trans.scale = 0.1f;
            obj->segment.trans.y_position += 8.0f;
            matrix_SCL_RPY_XYZ(&obj->segment.trans, matrix);
            obj->segment.trans.scale = scale;
            obj->segment.trans.y_position = y;
            i = 0;
            position = positions;
            particle = region->particles;
            topRadius = region->topRadius;
            bottomRadius = region->bottomRadius;
            topHeight = region->height * 2;
            bottomHeight = 0.0f;
            scale = region->opacity / 255.0f;
            heightScale = topHeight * 0.5f;
            radiusScale = (topRadius - bottomRadius) * 0.5f;
            while (i < PARTICLE_COUNT) {
                height = Cosf(particle->heightAngle) + 1.0f;
                radius = (radiusScale * height + bottomRadius) * particle->radius;
                x = Sinf(particle->angle) * radius * scale;
                mathMtxXFMF(matrix, x, (heightScale * height + bottomHeight) * scale,
                            Cosf(particle->angle) * radius * scale, &position->x, &position->y, &position->z);
                depths[i] = camGetProjZ(position->x, position->y, position->z);
                order[i] = i;
                i++;
                particle++;
                position++;
            }
            // Sort the draw order by projected depth.
            for (i = PARTICLE_COUNT - 1; i != 0; i--) {
                for (j = 0; j < i; j++) {
                    if (depths[j + 1] < depths[j]) {
                        depth = depths[j];
                        depths[j] = depths[j + 1];
                        depths[j + 1] = depth;
                        swap = order[j];
                        order[j] = order[j + 1];
                        order[j + 1] = swap;
                    }
                }
            }
            segment.trans.rotation.y_rotation = 0;
            segment.trans.rotation.x_rotation = 0;
            segment.unk28 = 0.0f;
            sprSetIA2ColOverride(255, 255, 255, region->red, region->green, region->blue);
            i = 0;
            while (i < PARTICLE_COUNT) {
                j = order[i++];
                position = &positions[j];
                particle = &region->particles[j];
                segment.trans.x_position = position->x;
                segment.trans.y_position = position->y;
                segment.trans.z_position = position->z;
                segment.trans.rotation.z_rotation = particle->roll << 8;
                segment.trans.scale = Sinf(particle->scaleAngle << 8) * 0.125f + 0.55f;
                camDoSprite(gfx, mtx, vtx, &segment, sprite, 7, region->opacity);
            }
            sprClearIA2ColOverride();
        }
    }
}
