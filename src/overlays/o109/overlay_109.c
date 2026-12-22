// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define trackLightAdd rl_trackLightAdd
#define trackLightDelete rl_trackLightDelete
#define objMoveXYZ rl_objMoveXYZ
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define objGetPlayerlist rl_objGetPlayerlist
#define mathRnd rl_mathRnd
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define trackNearestIntersection rl_trackNearestIntersection
#define Arctanf rl_Arctanf
#define sqrtf rl_sqrtf
#define objSetupObject rl_objSetupObject
#define levelGetLevel rl_levelGetLevel
#define partUpdateTriggers rl_partUpdateTriggers
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "audio.h"
#include "level.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#define OBJECT_LASERBOLT 0x50
#define SOUND_FLYBY_FIRST 0x219
#define SOUND_FLYBY_LAST 0x21B

#ifdef VERSION_pal
#define LASERBOLT_TICKS_PER_TENTH 5
#else
#define LASERBOLT_TICKS_PER_TENTH 6
#endif

#define LASERBOLT_MAX_SPLITS 4
#define LASERBOLT_FLYBY_DISTANCE 900.0f
#define LASERBOLT_FLYBY_RANGE_SQUARED 20000.0f

#define SURFACE_FLAG_2000 0x2000
#define SURFACE_FLAG_8000 0x8000
#define SURFACE_NONE 0xFF

typedef struct LaserboltEntry {
    /* 0x00 */ u16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime; // Tenths of a second.
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ u8 splits;
    /* 0x11 */ u8 bounces;
    /* 0x12 */ s8 unk12;
    /* 0x13 */ s8 colour; // Index into gLaserboltColours, or out of range to use the damage level.
    /* 0x14 */ f32 speed;
    /* 0x18 */ Object *owner;
    /* 0x1C */ s32 *triggers; // Particle triggers for each surface type.
    /* 0x20 */ u16 *sounds;   // Impact sounds for each surface type.
} LaserboltEntry;

typedef struct Laserbolt {
    /* 0x00 */ Triangle triangles[2];
    /* 0x20 */ u8 pad20[0x3C];
    /* 0x5C */ s32 surfaceFlags;
    /* 0x60 */ u8 hit;
    /* 0x61 */ u8 damage;
    /* 0x62 */ u8 splits;
    /* 0x63 */ u8 bounces;
    /* 0x64 */ f32 speed;
    /* 0x68 */ s16 unk68;
    /* 0x6A */ s16 lifetime;
    /* 0x6C */ f32 radius;
    /* 0x70 */ Object *owner;
    /* 0x74 */ s32 *triggers;
    /* 0x78 */ u16 *sounds;
    /* 0x7C */ s8 unk7C;
    /* 0x7D */ s8 flybyPlayed;
    /* 0x80 */ f32 distance;
} Laserbolt;

typedef struct LaserboltHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 modelCount;
} LaserboltHeader;

// Stored inside the object at 0x88.
typedef struct LaserboltObjectData {
    /* 0x00 */ void *light;
    /* 0x04 */ s32 colour; // RGBA.
} LaserboltObjectData;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec3f normal;
    /* 0x1C */ u8 pad1C[8];
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

typedef struct LaserboltLevel {
    /* 0x00 */ u8 pad0[0xE2];
    /* 0xE2 */ u8 unkE2;
} LaserboltLevel;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_LENGTH(obj) (*(f32 *) &(obj)->segment.pad2C[8])
#define LASERBOLT_OBJECT_DATA(obj) ((LaserboltObjectData *) &(obj)->unk88)

s32 __MODULE00109 = 109;
s32 gLaserboltColours[4] = { 0x0040FF00, 0x00FF4000, 0xFF400000, 0xFFE00000 };
s32 gLaserboltDamageColours[4] = { 0x0080FF00, 0xC040FF00, 0xFF401000, 0x40FF0000 };
f32 gLaserboltRadii[4] = { 4.0f, 5.5f, 7.0f, 8.5f };
// Four offsets for each number of splits. The lookup starts one row late.
s16 gLaserboltSplitYaws[16] = {
    0, 0, 0, 0, -0x1000, 0x1000, 0, 0, -0x1000, 0, 0x1000, 0, -0x1000, 0, 0x1000, 0,
};
s16 gLaserboltSplitPitches[16] = {
    0, 0, 0, 0, 0, 0, 0, 0, -0x1000, 0x1000, -0x1000, 0, 0, 0x1000, 0, -0x1000,
};
SoundMask *gLaserboltImpactSound = NULL;
SoundMask *gLaserboltFlybySound = NULL;
Object *gLaserboltFlybyObject = NULL;

extern s32 rl___MODULE00109; // The same word, reached through the import table.

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void *trackLightAdd(f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, s32 red, s32 green, s32 blue);
void trackLightDelete(void *light);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void squadsAddInterestingEvent(s32 arg0, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
Object **objGetPlayerlist(s32 *count);
void partUpdateTriggers(Object *obj, s32 updateRate);
void objFreeObject(Object *obj);

void laserboltInit(Object *obj, LaserboltEntry *entry) {
    s32 width;
    s32 height;
    s32 damage;
    TextureHeader *texture;
    Laserbolt *bolt;
    Triangle *triangle;

    bolt = (Laserbolt *) obj->racer;
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = -entry->speed;
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.rotation.z_rotation = 0;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    OBJ_MODEL_INDEX(obj) = entry->damage >> 2;
    if (OBJ_MODEL_INDEX(obj) >= ((LaserboltHeader *) obj->segment.header)->modelCount) {
        OBJ_MODEL_INDEX(obj) = ((LaserboltHeader *) obj->segment.header)->modelCount - 1;
    }
    texture = ((TextureHeader **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    width = texture->width - 1;
    height = texture->height - 1;
    triangle = bolt->triangles;
    triangle[0].flags = BACKFACE_DRAW;
    triangle[0].vi0 = 0;
    triangle[0].uv0.u = width << 5;
    triangle[0].uv0.v = 0;
    triangle[0].vi1 = 1;
    triangle[0].uv1.u = width << 5;
    triangle[0].uv1.v = height << 5;
    triangle[0].vi2 = 2;
    triangle[0].uv2.u = 0;
    triangle[0].uv2.v = 0;
    triangle[1].flags = BACKFACE_DRAW;
    triangle[1].vi0 = 1;
    triangle[1].uv0.u = width << 5;
    triangle[1].uv0.v = height << 5;
    triangle[1].vi1 = 2;
    triangle[1].uv1.u = 0;
    triangle[1].uv1.v = 0;
    triangle[1].vi2 = 3;
    triangle[1].uv2.u = 0;
    triangle[1].uv2.v = height << 5;
    bolt->hit = FALSE;
    bolt->damage = entry->damage;
    bolt->splits = entry->splits;
    bolt->bounces = entry->bounces;
    bolt->speed = entry->speed;
    bolt->lifetime = entry->lifetime * LASERBOLT_TICKS_PER_TENTH;
    bolt->owner = entry->owner;
    bolt->triggers = entry->triggers;
    bolt->sounds = entry->sounds;
    bolt->unk7C = entry->unk12;
    bolt->flybyPlayed = FALSE;
    if (bolt->splits > LASERBOLT_MAX_SPLITS) {
        bolt->splits = LASERBOLT_MAX_SPLITS;
    }
    if (!entry->damage) {
        bolt->radius = 2.5f;
        damage = 0x40;
        LASERBOLT_OBJECT_DATA(obj)->colour = 0xFFC01000;
    } else {
        bolt->radius = gLaserboltRadii[(entry->damage - 1) & 3];
        damage = entry->damage << 8;
        LASERBOLT_OBJECT_DATA(obj)->colour = gLaserboltDamageColours[(entry->damage - 1) & 3];
    }
    hitInitObjectHit(obj, damage, 1, 4, 0, 0, 0, 4.0f, 4.0f, 100.0f, 1.0f, 17);
    LASERBOLT_OBJECT_DATA(obj)->light = NULL;
    if (entry->colour >= 0 && entry->colour < 4) {
        LASERBOLT_OBJECT_DATA(obj)->colour = gLaserboltColours[entry->colour];
    }
}

void laserboltControl(Object *obj, s32 updateRate) {
    TrackIntersection hit;
    Laserbolt *bolt;
    s32 i;
    s32 count;
    s32 destroy;
    s32 yaw;
    s32 pitch;
    s32 offset;
    s32 playerCount;
    f32 rate;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dot;
    LaserboltEntry split;
    Object **players;
    Object *newObj;
    s32 surface;
    void *light;
    Object *player;

    runlinkSetDestructTimer(rl___MODULE00109, 500, 2);
    bolt = (Laserbolt *) obj->racer;
    rate = updateRate;
    destroy = TRUE;
    if (LASERBOLT_OBJECT_DATA(obj)->light != NULL) {
        light = LASERBOLT_OBJECT_DATA(obj)->light;
        trackLightDelete(light);
        LASERBOLT_OBJECT_DATA(obj)->light = NULL;
    }
    bolt->lifetime -= updateRate;
    if (bolt->lifetime > 0 && obj->unk4C->unk6 > 0) {
        if (bolt->hit == FALSE) {
            objMoveXYZ(obj, obj->segment.unk1C * rate, obj->segment.unk20 * rate, obj->segment.unk24 * rate);
            bolt->distance += bolt->speed * rate;
            if (bolt->owner->behaviorId == 1) {
                squadsAddInterestingEvent((s32) obj, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                          obj->segment.trans.z_position, 4, 1, 0);
            } else if (bolt->owner->behaviorId == 24) {
                if (!bolt->flybyPlayed && gLaserboltFlybySound == NULL && bolt->distance > LASERBOLT_FLYBY_DISTANCE) {
                    players = objGetPlayerlist(&playerCount);
                    for (i = 0; i < playerCount; i++) {
                        player = players[i];
                        dx = obj->segment.trans.x_position - player->segment.trans.x_position;
                        dy = obj->segment.trans.y_position - player->segment.trans.y_position;
                        dz = obj->segment.trans.z_position - player->segment.trans.z_position;
                        if ((dx * dx) + (dy * dy) + (dz * dz) < LASERBOLT_FLYBY_RANGE_SQUARED) {
                            amSndPlayXYZ(mathRnd(SOUND_FLYBY_FIRST, SOUND_FLYBY_LAST), obj->segment.trans.x_position,
                                         obj->segment.trans.y_position, obj->segment.trans.z_position, 4,
                                         &gLaserboltFlybySound);
                            bolt->flybyPlayed = TRUE;
                            gLaserboltFlybyObject = obj;
                        }
                    }
                }
            }
            bolt->hit = trackNearestIntersection(obj, (Vec3f *) &obj->unk4C->unkC, &obj->segment.trans.position,
                                                 &hit, 0, 0);
            if (bolt->hit) {
                bolt->surfaceFlags = hit.surfaceFlags;
                objMoveXYZ(obj, hit.position.x - obj->segment.trans.x_position,
                           hit.position.y - obj->segment.trans.y_position,
                           hit.position.z - obj->segment.trans.z_position);
                if (bolt->bounces) {
                    if (!(bolt->surfaceFlags & (SURFACE_FLAG_8000 | SURFACE_FLAG_2000))) {
                        // Reflect the velocity about the surface normal.
                        dot = ((hit.normal.f[0] * obj->segment.unk1C) + (hit.normal.f[1] * obj->segment.unk20) +
                               (hit.normal.f[2] * obj->segment.unk24)) *
                              -2.0f;
                        dx = (hit.normal.f[0] * dot) + obj->segment.unk1C;
                        dy = (hit.normal.f[1] * dot) + obj->segment.unk20;
                        dz = (hit.normal.f[2] * dot) + obj->segment.unk24;
                        obj->segment.trans.rotation.y_rotation = Arctanf(-dx, -dz);
                        obj->segment.trans.rotation.x_rotation = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
                        obj->segment.unk24 = -bolt->speed;
                        mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
                        bolt->hit = FALSE;
                    }
                } else if (bolt->splits) {
                    split.objectID = OBJECT_LASERBOLT;
                    split.size = sizeof(LaserboltEntry);
                    split.unk3 = 0;
                    split.x = obj->segment.trans.x_position;
                    split.y = obj->segment.trans.y_position;
                    split.z = obj->segment.trans.z_position;
                    split.damage = bolt->damage;
                    split.lifetime = bolt->lifetime / LASERBOLT_TICKS_PER_TENTH;
                    split.splits = bolt->splits;
                    split.bounces = bolt->bounces;
                    split.speed = bolt->speed;
                    split.owner = bolt->owner;
                    split.triggers = bolt->triggers;
                    split.sounds = bolt->sounds;
                    if (split.lifetime <= 0) {
                        split.lifetime = 1;
                    }
                    yaw = Arctanf(-hit.normal.x, -hit.normal.z);
                    pitch = Arctanf(hit.normal.y,
                                    sqrtf((hit.normal.z * hit.normal.z) + (hit.normal.x * hit.normal.x)));
                    count = bolt->splits;
                    if (split.damage >= 2) {
                        split.damage >>= 1;
                    }
                    split.splits--;
                    offset = count * 4;
                    while (count--) {
                        split.rotationY = gLaserboltSplitYaws[offset] + yaw;
                        split.rotationX = gLaserboltSplitPitches[offset] + pitch;
                        offset++;
                        newObj = objSetupObject((LevelObjectEntryCommon *) &split, OBJECT_SPAWN_UNK01);
                        if (newObj != NULL) {
                            newObj->segment.unk3C = 0;
                        }
                    }
                }
                LASERBOLT_OBJECT_DATA(obj)->light = trackLightAdd(
                    obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position, 200.0f,
                    100.0f, (LASERBOLT_OBJECT_DATA(obj)->colour >> 24) & 0xFF,
                    (LASERBOLT_OBJECT_DATA(obj)->colour >> 16) & 0xFF, (LASERBOLT_OBJECT_DATA(obj)->colour >> 8) & 0xFF);
            }
            dx = obj->segment.trans.x_position - obj->unk4C->unkC;
            dy = obj->segment.trans.y_position - obj->unk4C->unk10;
            dz = obj->segment.trans.z_position - obj->unk4C->unk14;
            OBJ_LENGTH(obj) = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            destroy = FALSE;
        } else {
            if (bolt->surfaceFlags & SURFACE_FLAG_2000) {
                surface = 2;
                obj->segment.trans.rotation.x_rotation = 0;
            } else {
                surface = ((LaserboltLevel *) levelGetLevel())->unkE2;
            }
            if (surface != SURFACE_NONE) {
                if (bolt->sounds != NULL) {
                    if (gLaserboltImpactSound != NULL) {
                        amSndStopXYZ(gLaserboltImpactSound);
                    }
                    amSndPlayXYZ(bolt->sounds[surface], obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, &gLaserboltImpactSound);
                    squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                              obj->segment.trans.z_position, 1, 1, bolt->sounds[surface]);
                }
                if (bolt->triggers != NULL && updateRate < 5) {
                    obj->segment.trans.rotation.x_rotation = 0;
                    obj->unk84 = bolt->triggers[surface];
                    partUpdateTriggers(obj, 2);
                }
            }
        }
    }
    if (destroy) {
        objFreeObject(obj);
    } else if (gLaserboltFlybySound != NULL && obj == gLaserboltFlybyObject) {
        amSndSetXYZ(gLaserboltFlybySound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                    obj->segment.trans.z_position);
    }
}

void _AutoExit00109(void) {
    if (gLaserboltImpactSound != NULL) {
        amSndStopXYZ(gLaserboltImpactSound);
    }
    if (gLaserboltFlybySound != NULL) {
        amSndStopXYZ(gLaserboltFlybySound);
    }
    gLaserboltFlybyObject = NULL;
}
