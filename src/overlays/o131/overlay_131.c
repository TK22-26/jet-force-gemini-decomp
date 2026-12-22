// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define objTvTimes rl_objTvTimes
#define hitInitObjectHit rl_hitInitObjectHit
#define trackLightAdd rl_trackLightAdd
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objMoveXYZ rl_objMoveXYZ
#define trackLightMove rl_trackLightMove
#define Sinf rl_Sinf
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define trackNearestIntersection rl_trackNearestIntersection
#define partUpdateTriggers rl_partUpdateTriggers
#define trackLightDelete rl_trackLightDelete
#define objFreeObject rl_objFreeObject
#define pointListRPY rl_pointListRPY
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define camDoSprite rl_camDoSprite
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride

#include "common.h"
#include "camera.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "textures.h"
#include "track.h"

#define TWISTER_LEVELS 4
#define TWISTER_SPRITES 2

#define BEHAVIOR_PLAYER 1

typedef struct TwisterEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime; // Tenths of a second.
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
} TwisterEntry;

typedef struct Twister {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ s32 surfaceFlags;
    /* 0x10 */ u8 hit;
    /* 0x11 */ u8 opacity;
    /* 0x12 */ s16 timer;
    /* 0x14 */ f32 radius; // Distance of each sprite from the centre.
    /* 0x18 */ Object *owner;
} Twister;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ u8 pad10[0x14];
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

// Particle emitters at Object + 0x70.
typedef struct TwisterEmitter {
    /* 0x00 */ u8 pad0[0x1A];
    /* 0x1A */ s16 offset;
    /* 0x1C */ u8 pad1C[0x8];
} TwisterEmitter;

#define OBJ_EMITTERS(obj) ((TwisterEmitter *) (obj)->unk70)
#define OBJ_LIGHT(obj) (*(void **) &(obj)->pad8C[0])

s32 __MODULE00131 = 131;
f32 gTwisterRadii[TWISTER_LEVELS] = { 8.0f, 12.0f, 16.0f, 20.0f };
f32 gTwisterHitRadii[TWISTER_LEVELS] = { 4.0f, 6.0f, 8.0f, 10.0f };
u8 gTwisterColours[TWISTER_SPRITES][6] = {
    { 255, 192, 192, 255, 32, 64 },
    { 224, 192, 192, 64, 32, 255 },
};

extern s32 rl___MODULE00131; // The same word, reached through the import table.

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void *trackLightAdd(f32 x, f32 y, f32 z, f32 radius, f32 innerRadius, s32 red, s32 green, s32 blue);
void trackLightMove(void *light, f32 x, f32 y, f32 z);
void trackLightDelete(void *light);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void squadsAddInterestingEvent(s32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6);
void partUpdateTriggers(Object *obj, s32 updateRate);
void objFreeObject(Object *obj);

void twisterInit(Object *obj, TwisterEntry *entry) {
    s32 level;
    Twister *twister;

    twister = (Twister *) obj->racer;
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
    level = entry->damage - 1;
    if (level < 0) {
        level = 0;
    }
    if (level >= TWISTER_LEVELS) {
        level = TWISTER_LEVELS - 1;
    }
    twister->hit = FALSE;
    twister->position.x = obj->segment.trans.x_position;
    twister->position.y = obj->segment.trans.y_position;
    twister->position.z = obj->segment.trans.z_position;
    twister->timer = objTvTimes(entry->lifetime * 6);
    twister->owner = entry->owner;
    twister->radius = gTwisterRadii[level];
    twister->opacity = 254 - level;
    hitInitObjectHit(obj, entry->damage << 8, 1, 4, 0, 0, 0, gTwisterHitRadii[level], gTwisterHitRadii[level], -1.0f,
                     1.0f, 17);
    obj->unk88 = 0;
    OBJ_LIGHT(obj) = trackLightAdd(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                   obj->segment.trans.z_position, 400.0f, 250.0f, 64, 32, 255);
}

void twisterControl(Object *obj, s32 updateRate) {
    TrackIntersection hit;
    s32 destroyed;
    f32 rate;
    Twister *twister;
    void *light;

    runlinkSetDestructTimer(rl___MODULE00131, 2, 2);
    twister = (Twister *) obj->racer;
    destroyed = FALSE;
    if (twister->timer > 0 && obj->unk4C->unk6 > 0) {
        obj->unk84 = 0;
        if (twister->opacity < 255) {
            obj->unk84 |= 4;
            twister->opacity++;
        }
        if (updateRate >= twister->timer) {
            rate = twister->timer;
        } else {
            rate = updateRate;
        }
        if (!twister->hit) {
            objMoveXYZ(obj, obj->segment.unk1C * rate, obj->segment.unk20 * rate, obj->segment.unk24 * rate);
            if (OBJ_LIGHT(obj) != NULL) {
                light = OBJ_LIGHT(obj);
                trackLightMove(light, obj->segment.trans.x_position, obj->segment.trans.y_position,
                               obj->segment.trans.z_position);
            }
            obj->unk88 += updateRate << 11;
            OBJ_EMITTERS(obj)[0].offset = Sinf(obj->unk88) * -twister->radius;
            OBJ_EMITTERS(obj)[1].offset = -OBJ_EMITTERS(obj)[0].offset;
            obj->unk84 |= 3;
            if (twister->owner->behaviorId == BEHAVIOR_PLAYER) {
                squadsAddInterestingEvent((s32) obj, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                          obj->segment.trans.z_position, 4, 1, 0);
            }
            twister->hit = trackNearestIntersection(obj, (Vec3f *) &obj->unk4C->unkC,
                                                    &obj->segment.trans.position, &hit, 0, 0);
            if (twister->hit) {
                twister->position.x = hit.position.x;
                twister->position.y = hit.position.y;
                twister->position.z = hit.position.z;
                twister->surfaceFlags = hit.surfaceFlags;
                objMoveXYZ(obj, twister->position.x - obj->segment.trans.x_position,
                           twister->position.y - obj->segment.trans.y_position,
                           twister->position.z - obj->segment.trans.z_position);
                if (!(twister->surfaceFlags & 0x2000) || (twister->surfaceFlags & 0x8000)) {
                    obj->unk84 |= 4;
                }
            } else {
                twister->position.x = obj->segment.trans.x_position;
                twister->position.y = obj->segment.trans.y_position;
                twister->position.z = obj->segment.trans.z_position;
            }
            twister->timer -= updateRate;
        } else {
            if (twister->surfaceFlags & 0x8000) {
                obj->unk84 |= 0xC;
            } else if (twister->surfaceFlags & 0x2000) {
                obj->unk84 |= 0x18;
                obj->segment.trans.rotation.x_rotation = 0;
                obj->segment.trans.rotation.z_rotation = 0;
            } else {
                obj->unk84 |= 0x24;
            }
            destroyed = TRUE;
        }
    } else {
        destroyed = TRUE;
    }
    partUpdateTriggers(obj, 2);
    if (destroyed) {
        if (OBJ_LIGHT(obj) != NULL) {
            light = OBJ_LIGHT(obj);
            trackLightDelete(light);
        }
        objFreeObject(obj);
    }
}

void twisterDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj) {
    s32 i;
    ObjectSegment1 segment;
    Sprite *sprite;
    Twister *twister;
    u8 *colour;

    runlinkSetDestructTimer(rl___MODULE00131, 2, 2);
    twister = (Twister *) obj->racer;
    segment.trans.rotation.y_rotation = 0;
    segment.trans.rotation.x_rotation = 0;
    segment.trans.rotation.z_rotation = 0;
    segment.trans.scale = twister->radius * 0.1f;
    segment.unk28 = 0.0f;
    sprite = (Sprite *) obj->sprites[0];
    colour = gTwisterColours[0];
    for (i = 0; i < TWISTER_SPRITES; i++) {
        segment.trans.x_position = Sinf(obj->unk88) * twister->radius;
        if (i == 0) {
            segment.trans.x_position = -segment.trans.x_position;
        }
        segment.trans.y_position = 0.0f;
        segment.trans.z_position = 0.0f;
        pointListRPY(1, &obj->segment.trans.rotation, segment.trans.position.f, segment.trans.position.f);
        segment.trans.x_position += obj->segment.trans.x_position;
        segment.trans.y_position += obj->segment.trans.y_position;
        segment.trans.z_position += obj->segment.trans.z_position;
        sprSetIA2ColOverride(colour[0], colour[1], colour[2], colour[3], colour[4], colour[5]);
        camDoSprite(dList, mtx, vtx, &segment, sprite, 14, 255);
        colour += 6;
    }
    sprClearIA2ColOverride();
    gDPPipeSync((*dList)++);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
}
