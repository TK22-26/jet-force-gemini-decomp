// RunLink resolves these imports on load. Keep the original header prototypes.
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define texAnimateSprite rl_texAnimateSprite
#define objFreeObject rl_objFreeObject
#define multiPlayerGame rl_multiPlayerGame
#define mathRnd rl_mathRnd
#define sparkAdd rl_sparkAdd
#define objSetupObject rl_objSetupObject
#define addObjectLight rl_addObjectLight
#define partUpdateTriggers rl_partUpdateTriggers
#define Powerf rl_Powerf
#define changeLightIntensity rl_changeLightIntensity
#define killLight rl_killLight

#include "common.h"
#include "camlight.h"
#include "lights.h"
#include "math/math.h"
#include "menu.h"
#include "objects.h"
#include "runLink.h"
#include "textures.h"

#define OBJECT_HIT_FRAGMENT_SMALL 0x138
#define OBJECT_HIT_FRAGMENT 0x139
#define OBJECT_FIRE_RING 0x13B
#define OBJECT_SMOKING_FIRE 0x13D
#define OBJECT_HIT_FRAGMENT_SPARK 0x14A

#define FIRE_RING_DELAY 20

typedef enum FireExplosionType {
    FIRE_EXPLOSION_PLAIN,
    FIRE_EXPLOSION_DIRECTED,
    FIRE_EXPLOSION_SPARKS
} FireExplosionType;

typedef struct FireExplosionEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s8 type;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ s8 smallFragments;
    /* 0x13 */ s8 directed;
    /* 0x14 */ s32 unk14;
} FireExplosionEntry;

typedef struct FireExplosion {
    /* 0x00 */ s8 burstsLeft;
    /* 0x01 */ u8 type;
    /* 0x02 */ s8 ringTimer; // -1 once both rings have been created.
    /* 0x03 */ u8 smallFragments;
    /* 0x04 */ s16 rotationY;
    /* 0x06 */ s16 rotationX;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s8 unkC;
    /* 0x0D */ s8 directed;
    /* 0x10 */ s32 unk10;
} FireExplosion;

// Spawn entry read by hitfragmentInit in overlay 97.
typedef struct HitFragmentEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 lifetime;
    /* 0x10 */ f32 scale;
    /* 0x14 */ f32 speed;
    /* 0x18 */ f32 gravity;
    /* 0x1C */ s8 unk1C;
    /* 0x20 */ s32 unk20;
} HitFragmentEntry;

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

typedef struct SmokingFireEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s8 scale;    // Tenths.
    /* 0x0B */ s8 lifetime; // Tenths of a second.
} SmokingFireEntry;

// Stored inside the object at 0x88.
typedef struct SmokingFire {
    /* 0x00 */ void *light;
    /* 0x04 */ s16 lifetime;
    /* 0x06 */ s16 opacity;
} SmokingFire;

typedef struct FireRingEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 lifetime;
    /* 0x10 */ f32 scale;
} FireRingEntry;

// Stored inside the object at 0x88.
typedef struct FireRing {
    /* 0x00 */ f32 growth;
    /* 0x04 */ s16 lifetime;
    /* 0x06 */ s16 opacity;
} FireRing;

// The object header stores its lens flares as padding.
#define OBJ_FLARES(obj) (*(CamLight ***) (obj)->pad78)
#define SMOKING_FIRE(obj) ((SmokingFire *) &(obj)->unk88)
#define FIRE_RING(obj) ((FireRing *) &(obj)->unk88)

s32 __MODULE00120 = 120;

extern s32 rl___MODULE00120; // The same word, reached through the import table.

s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void *sparkAdd(SparkParams *params);
void objFreeObject(Object *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);

void fireExplosionInit(Object *obj, FireExplosionEntry *entry) {
    FireExplosion *fire;

    fire = (FireExplosion *) obj->racer;
    fire->burstsLeft = 4;
    fire->type = entry->type;
    fire->ringTimer = 0;
    fire->smallFragments = entry->smallFragments;
    fire->unk8 = 0;
    fire->unkC = entry->unk11;
    fire->rotationY = entry->rotationY;
    fire->rotationX = entry->rotationX;
    fire->directed = entry->directed;
    fire->unk10 = entry->unk14;
}

void fireExplosionControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 minRotationX;
    s32 maxRotationX;
    s32 minScale;
    s32 maxScale;
    s32 minSpeed;
    s32 maxSpeed;
    s32 minRotationY;
    s32 maxRotationY;
    s32 animFlags;
    HitFragmentEntry fragment;
    FireExplosion *fire;
    Object *newObj;
    s32 opacity;
    SparkParams spark;
    SmokingFireEntry smoke;
    CamLight **flares;
    FireRingEntry ring;
    CamLight *flare;

    runlinkSetDestructTimer(rl___MODULE00120, 2, 2);
    fire = (FireExplosion *) obj->racer;
    animFlags = 1;
    if (texAnimateSprite(obj->sprites[0], &animFlags, 15, &obj->segment.unk28, updateRate)) {
        objFreeObject(obj);
        return;
    }
    flares = OBJ_FLARES(obj);
    if (flares != NULL) {
        flare = flares[0];
        if (flare != NULL) {
            i = flare->unk3B - (updateRate * 4);
            if (i < 0) {
                i = 0;
            }
            flare->unk3B = i;
        }
    }
    if (fire->burstsLeft) {
        fire->burstsLeft--;
        if (fire->type == FIRE_EXPLOSION_SPARKS) {
            spark.position.x = obj->segment.trans.x_position;
            spark.position.y = obj->segment.trans.y_position;
            spark.position.z = obj->segment.trans.z_position;
            spark.textureId = 20;
            spark.duration = 10;
            spark.opacity = 255;
            spark.startColour = 0xFFFF80FF;
            spark.endColour = 0xFF0000FF;
            i = 4;
            if (multiPlayerGame) {
                i = 2;
            }
            while (i--) {
                spark.rotationY = mathRnd(-0x8000, 0x7FFF);
                spark.rotationX = mathRnd(0x1000, 0x3000);
                spark.speed = mathRnd(70, 90) * 0.1f;
                spark.length = mathRnd(25, 50) * 0.1f;
                sparkAdd(&spark);
            }
        }
        if (fire->type == FIRE_EXPLOSION_SPARKS) {
            fragment.common.objectID = OBJECT_HIT_FRAGMENT_SPARK;
        } else if (fire->smallFragments == 0) {
            fragment.common.objectID = OBJECT_HIT_FRAGMENT;
        } else {
            fragment.common.objectID = OBJECT_HIT_FRAGMENT_SMALL;
        }
        fragment.common.x = obj->segment.trans.x_position;
        fragment.common.y = obj->segment.trans.y_position;
        fragment.common.z = obj->segment.trans.z_position;
        fragment.unk1C = fire->unkC;
        fragment.unk20 = fire->unk10;
        switch (fire->type) {
            case FIRE_EXPLOSION_PLAIN:
                minRotationY = -0x8000;
                maxRotationY = 0x7FFF;
                minRotationX = 0x3000;
                maxRotationX = 0x3C00;
                minScale = 50;
                maxScale = 75;
                minSpeed = 150;
                maxSpeed = 180;
                fragment.lifetime = 180;
                fragment.gravity = 0.45f;
                break;
            case FIRE_EXPLOSION_DIRECTED:
                minRotationY = fire->rotationY - 0x3000;
                maxRotationY = fire->rotationY + 0x3000;
                minRotationX = fire->rotationX - 0x2000;
                maxRotationX = fire->rotationX + 0x2000;
                minScale = 50;
                maxScale = 75;
                minSpeed = 150;
                maxSpeed = 180;
                fragment.lifetime = 180;
                fragment.gravity = 0.45f;
                break;
            case FIRE_EXPLOSION_SPARKS:
                if (fire->directed) {
                    minRotationY = fire->rotationY - 0x3000;
                    maxRotationY = fire->rotationY + 0x3000;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                    minRotationX = fire->rotationX - 0x3000;
                    maxRotationX = fire->rotationX + 0x3000;
#else
                    minRotationX = fire->rotationX - 0x2000;
                    maxRotationX = fire->rotationX + 0x2000;
#endif
                } else {
                    minRotationY = -0x8000;
                    maxRotationY = 0x7FFF;
                    minRotationX = 0x1000;
                    maxRotationX = 0x2000;
                }
                minScale = 15;
                maxScale = 25;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                minSpeed = 70;
                maxSpeed = 100;
                fragment.lifetime = 120;
                fragment.gravity = 0.3f;
#else
                minSpeed = 50;
                maxSpeed = 80;
                fragment.lifetime = 120;
                fragment.gravity = 0.15f;
#endif
                break;
        }
        if (fire->type != FIRE_EXPLOSION_PLAIN && !multiPlayerGame) {
            i = 3;
            if (updateRate >= 4) {
                i = 2;
            }
            if (updateRate >= 5) {
                i = 1;
            }
            while (i--) {
                fragment.rotationY = mathRnd(minRotationY, maxRotationY);
                fragment.rotationX = mathRnd(minRotationX, maxRotationX);
                fragment.scale = mathRnd(minScale, maxScale) * 0.01f;
                fragment.speed = mathRnd(minSpeed, maxSpeed) * 0.1f;
                newObj = objSetupObject(&fragment.common, OBJECT_SPAWN_UNK01);
                if (newObj != NULL) {
                    newObj->segment.unk3C = 0;
                }
            }
        }
        if (!multiPlayerGame && fire->type == FIRE_EXPLOSION_DIRECTED && fire->directed && fire->burstsLeft == 0 &&
            fire->rotationX > 0x3000 && fire->rotationX < 0x5000 && updateRate < 5) {
            smoke.common.objectID = OBJECT_SMOKING_FIRE;
            smoke.common.x = obj->segment.trans.x_position;
            smoke.common.y = obj->segment.trans.y_position;
            smoke.common.z = obj->segment.trans.z_position;
            smoke.scale = fragment.scale * 85.0f;
            smoke.lifetime = fragment.rotationX >> 7;
            newObj = objSetupObject(&smoke.common, OBJECT_SPAWN_UNK01);
            if (newObj != NULL) {
                newObj->segment.unk3C = 0;
            }
        }
    }
    if (fire->ringTimer == 0) {
        flares = OBJ_FLARES(obj);
        if (flares != NULL) {
            flare = flares[0];
            if (flare != NULL) {
                flare->unk3B = 128;
            }
        }
    }
    if (fire->ringTimer >= 0 && fire->type < FIRE_EXPLOSION_SPARKS) {
        if (fire->ringTimer == 0 || fire->ringTimer >= FIRE_RING_DELAY) {
            ring.common.objectID = OBJECT_FIRE_RING;
            ring.common.x = obj->segment.trans.x_position;
            ring.common.y = obj->segment.trans.y_position + 3.0f;
            ring.common.z = obj->segment.trans.z_position;
            ring.rotationY = 0;
            ring.rotationX = -0x4000;
            if (fire->ringTimer == 0) {
                ring.lifetime = 70;
                ring.scale = 0.5f;
            } else {
                ring.lifetime = 45;
                ring.scale = 0.7f;
            }
            newObj = objSetupObject(&ring.common, OBJECT_SPAWN_UNK01);
            if (newObj != NULL) {
                newObj->segment.unk3C = 0;
            }
        }
        if (fire->ringTimer >= FIRE_RING_DELAY) {
            fire->ringTimer = -1;
        } else {
            fire->ringTimer += updateRate;
        }
    }
}

void smokingfireInit(Object *obj, SmokingFireEntry *entry) {
    ObjectHeader48 light;
    SmokingFire *fire;

    fire = SMOKING_FIRE(obj);
    obj->segment.trans.scale = entry->scale * 0.1f;
#ifdef VERSION_pal
    fire->lifetime = entry->lifetime * 5;
#else
    fire->lifetime = entry->lifetime * 6;
#endif
    fire->opacity = 255;
    light.unk0 = 1;
    light.unk1 = 3;
    light.unk2 = 0x31;
    light.unk3 = -1;
    light.unk4 = 0;
    light.unk6 = 0;
    light.unk8 = 0;
    light.unkA = 0;
    light.unkC = 0x100;
    light.unkE = 0x100;
    light.unk13 = 255;
    light.unk14 = 18;
    light.unk16 = 0;
    light.unk17 = 0;
    fire->light = addObjectLight(obj, &light);
}

void smokingfireControl(Object *obj, s32 updateRate) {
    s32 animFlags;
    SmokingFire *fire;

    runlinkSetDestructTimer(rl___MODULE00120, 2, 2);
    fire = SMOKING_FIRE(obj);
    fire->lifetime -= updateRate;
    if (fire->lifetime > 0) {
        obj->unk84 = 1;
        partUpdateTriggers(obj, updateRate);
        animFlags = 9;
        texAnimateSprite(obj->sprites[0], &animFlags, 10, &obj->segment.unk28, updateRate);
        if (fire->lifetime < 64) {
            obj->segment.trans.scale *= Powerf(0.99f, updateRate);
            fire->opacity = fire->lifetime << 2;
            if (fire->light != NULL) {
                changeLightIntensity(fire->light, fire->lifetime << 2);
            }
        }
    } else {
        if (fire->light != NULL) {
            killLight(fire->light);
        }
        objFreeObject(obj);
    }
}

void fireringInit(Object *obj, FireRingEntry *entry) {
    obj->segment.trans.rotation.y_rotation = entry->rotationY;
    obj->segment.trans.rotation.x_rotation = entry->rotationX;
    obj->segment.trans.scale = 0.01f;
    FIRE_RING(obj)->growth = entry->scale / entry->lifetime;
    FIRE_RING(obj)->lifetime = entry->lifetime;
    FIRE_RING(obj)->opacity = 255;
}

void fireringControl(Object *obj, s32 updateRate) {
    FireRing *ring;

    runlinkSetDestructTimer(rl___MODULE00120, 2, 2);
    ring = FIRE_RING(obj);
    ring->lifetime -= updateRate;
    if (ring->lifetime > 0) {
        obj->segment.trans.scale += ring->growth * updateRate;
        if (ring->lifetime < 32) {
            ring->opacity = ring->lifetime << 3;
        }
    } else {
        objFreeObject(obj);
    }
}
