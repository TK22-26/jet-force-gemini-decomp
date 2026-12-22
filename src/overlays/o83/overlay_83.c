// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define Powerf rl_Powerf
#define objMoveXYZ rl_objMoveXYZ
#define trackPolyHeight rl_trackPolyHeight
#define objSetupObject rl_objSetupObject
#define partUpdateTriggers rl_partUpdateTriggers
#define amSndPlayXYZ rl_amSndPlayXYZ
#define explosionStart rl_explosionStart
#define mathRnd rl_mathRnd
#define Arctanf rl_Arctanf
#define sqrtf rl_sqrtf
#define objFreeObject rl_objFreeObject
#define objAnimDframe rl_objAnimDframe
#define mathSin rl_mathSin
#define multiPlayerGame rl_multiPlayerGame

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "menu.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#define MAINCLUSTER_HEALTH 0x1800
#define SMALLCLUSTER_HEALTH 0x800
#define MAINCLUSTER_CHILDREN 3
#define SMALLCLUSTER_CHILDREN 4

#define OBJECT_SPLASH 192
#define OBJECT_SMALLCLUSTER 310
#define OBJECT_CLUSTER_BOMBLET 313

#define SOUND_MAINCLUSTER_SPLASH 13
#define SOUND_SMALLCLUSTER_SPLASH 158
#define SOUND_CLUSTER_EXPLODE 150

#define EXPLOSION_UNDERWATER 6
#define EXPLOSION_MAINCLUSTER 7
#define EXPLOSION_SMALLCLUSTER 8
#define CLUSTER_EXPLOSION_POWER 14

#define SURFACE_WATER 0x2000
#define CLUSTER_POLY_FLAGS 0xCE002000

// The cosine of 30 degrees, used to tell floors and ceilings from walls.
#define CLUSTER_FLOOR_NORMAL 0.866f

#define CLUSTER_IN_WATER 1
#define SMALLCLUSTER_FALLING 2

#ifdef VERSION_pal
#define CLUSTER_STEP(v) ((v) * 1.2f)
#define CLUSTER_GRAVITY_STEP(v) ((v) * 1.44f)
#else
#define CLUSTER_STEP(v) (v)
#define CLUSTER_GRAVITY_STEP(v) (v)
#endif

typedef enum MainClusterHit {
    MAINCLUSTER_FLYING,
    MAINCLUSTER_EXPIRED,
    MAINCLUSTER_HIT_SURFACE
} MainClusterHit;

typedef struct ClusterEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 lifetime;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
} ClusterEntry;

// Stored inside the object at 0x88.
typedef struct MainCluster {
    /* 0x00 */ s16 flags;
    /* 0x02 */ s16 lifetime;
    /* 0x04 */ Object *owner;
} MainCluster;

// Stored inside the object at 0x88.
typedef struct SmallCluster {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 wobble;
    /* 0x02 */ s16 lifetime;
    /* 0x04 */ Object *owner;
} SmallCluster;

// Spawn entry for the splash object.
typedef struct SplashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ f32 unkC;
} SplashEntry;

typedef struct BombletEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 lifetime;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 speed;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8 power;
    /* 0x20 */ Object *owner;
} BombletEntry;

typedef struct TrackIntersect {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 unk10[4];
    /* 0x20 */ s32 flags;
    /* 0x24 */ u8 surface;
    /* 0x25 */ u8 pad25[0x3];
} TrackIntersect;

s32 __MODULE00083 = 83;

extern s32 rl___MODULE00083; // The same word, reached through the import table.

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void partUpdateTriggers(Object *obj, s32 updateRate);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 power, Object *owner);
void objFreeObject(Object *obj);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
s32 mathSin(s16 angle);

void mainclusterInit(Object *obj, ClusterEntry *entry) {
    MainCluster *cluster;
    TrackIntersect hit;
    Vec3f start;
    Vec3f end;
    f32 radius;

    cluster = (MainCluster *) &obj->unk88;
    obj->segment.unk24 = -1.0f;
    obj->segment.trans.rotation.y_rotation = entry->yaw;
    obj->segment.trans.rotation.x_rotation = entry->pitch;
    obj->segment.trans.rotation.z_rotation = 0;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    radius = 16.0f;
    start.x = obj->segment.trans.x_position - (obj->segment.unk1C * radius);
    start.y = obj->segment.trans.y_position - (obj->segment.unk20 * radius);
    start.z = obj->segment.trans.z_position - (obj->segment.unk24 * radius);
    end.x = obj->segment.trans.x_position + (obj->segment.unk1C * radius);
    end.y = obj->segment.trans.y_position + (obj->segment.unk20 * radius);
    end.z = obj->segment.trans.z_position + (obj->segment.unk24 * radius);
    radius = 8.0f;
    trackMakePolylist(1, &start, &end, &radius, 0, 0, 0);
    if (trackGetIntersect(NULL, &start, &end, radius, 1, &hit)) {
        obj->segment.trans.x_position = end.x;
        obj->segment.trans.y_position = end.y;
        obj->segment.trans.z_position = end.z;
    }
    obj->segment.unk1C *= entry->speed;
    obj->segment.unk20 *= entry->speed;
    obj->segment.unk24 *= entry->speed;
    cluster->flags = 0;
    cluster->lifetime = entry->lifetime;
    cluster->owner = entry->owner;
    hitInitObjectHit(obj, MAINCLUSTER_HEALTH, 1, 4, 0, 0, 0, 8.0f, 8.0f, -1.0f, 1.0f, 17);
}

void mainclusterControl(Object *obj, s32 updateRate) {
    MainCluster *cluster;
    s32 i;
    s32 steps;
    Object *owner;
    s32 state;
    f32 x;
    f32 y;
    f32 z;
    f32 height;
    f32 radius;
    Vec3f start;
    Vec3f *hitPosition;
    f32 rate;
    f32 friction;
    TrackIntersect hit;
    Object *child;
    s16 angle;
    SplashEntry splash;
    s16 pitch;
    ClusterEntry entry;
    s16 yaw;
    f32 height2;

    runlinkSetDestructTimer(rl___MODULE00083, 2, 2);
    cluster = (MainCluster *) &obj->unk88;
    state = MAINCLUSTER_FLYING;
    obj->unk84 = 0;
    radius = 8.0f;
    steps = updateRate;
    start.x = obj->segment.trans.x_position;
    start.y = obj->segment.trans.y_position;
    start.z = obj->segment.trans.z_position;
    if (cluster->lifetime < steps) {
        steps = cluster->lifetime;
    }
    rate = steps;
    if (cluster->flags & CLUSTER_IN_WATER) {
        friction = Powerf(0.875f, steps);
        obj->segment.unk1C *= friction;
        obj->segment.unk20 = (Powerf(0.7f, steps) * (-0.4f - obj->segment.unk20)) + obj->segment.unk20;
        obj->segment.unk24 *= friction;
        y = CLUSTER_STEP(obj->segment.unk20 * rate);
    } else {
        y = (CLUSTER_STEP(obj->segment.unk20 * rate)) + (CLUSTER_GRAVITY_STEP(-0.075f * rate * rate));
        obj->segment.unk20 += CLUSTER_STEP(-0.15f * rate);
    }
    x = CLUSTER_STEP(obj->segment.unk1C * rate);
    z = CLUSTER_STEP(obj->segment.unk24 * rate);
    objMoveXYZ(obj, x, y, z);
    if ((trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &height, SURFACE_WATER) &
         SURFACE_WATER) &&
        obj->segment.trans.y_position < height) {
        if (!(cluster->flags & CLUSTER_IN_WATER)) {
            splash.common.objectID = OBJECT_SPLASH;
            splash.common.x = obj->segment.trans.x_position;
            splash.common.y = height;
            splash.common.z = obj->segment.trans.z_position;
            splash.unkA = 0x100;
            splash.unkC = 7.5f;
            child = objSetupObject(&splash.common, 1);
            if (child != NULL) {
                child->segment.unk3C = 0;
            }
            pitch = obj->segment.trans.rotation.x_rotation;
            y = obj->segment.trans.y_position;
            obj->segment.trans.rotation.x_rotation = 0;
            obj->segment.trans.y_position = height;
            obj->unk84 |= 1;
            partUpdateTriggers(obj, 2);
            obj->segment.trans.y_position = y;
            obj->segment.trans.rotation.x_rotation = pitch;
            amSndPlayXYZ(SOUND_MAINCLUSTER_SPLASH, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            cluster->flags |= CLUSTER_IN_WATER;
        } else if (height - obj->segment.trans.y_position > 16.0f) {
            obj->unk84 |= 2;
            partUpdateTriggers(obj, 2);
        }
    }
    trackMakePolylist(1, &start, &obj->segment.trans.position, &radius, CLUSTER_POLY_FLAGS, 0, 0);
    if (trackGetIntersect(obj, &start, &obj->segment.trans.position, radius, 1, &hit)) {
        state = MAINCLUSTER_HIT_SURFACE;
        hitPosition = &obj->segment.trans.position;
    } else if (obj->unk4C->unk6 != MAINCLUSTER_HEALTH) {
        hitPosition = &start;
        state = MAINCLUSTER_EXPIRED;
    } else {
        cluster->lifetime -= updateRate;
        if (cluster->lifetime <= 0) {
            hitPosition = &obj->segment.trans.position;
            state = MAINCLUSTER_EXPIRED;
        }
    }
    if (state != MAINCLUSTER_FLYING) {
        owner = cluster->owner;
        if (owner != NULL && owner->behaviorId != 1) {
            owner = NULL;
        }
        if (cluster->flags & CLUSTER_IN_WATER) {
            explosionStart(EXPLOSION_UNDERWATER, hitPosition->x, hitPosition->y, hitPosition->z,
                           CLUSTER_EXPLOSION_POWER, owner);
        } else {
            explosionStart(EXPLOSION_MAINCLUSTER, hitPosition->x, hitPosition->y, hitPosition->z,
                           CLUSTER_EXPLOSION_POWER, owner);
            entry.common.objectID = OBJECT_SMALLCLUSTER;
            entry.common.x = hitPosition->x;
            entry.common.y = hitPosition->y;
            entry.common.z = hitPosition->z;
#ifdef VERSION_pal
            entry.lifetime = 250;
#else
            entry.lifetime = 300;
#endif
            entry.owner = cluster->owner;
            for (i = 0; i < MAINCLUSTER_CHILDREN; i++) {
                if (state == MAINCLUSTER_HIT_SURFACE) {
                    if (hit.normal.y >= CLUSTER_FLOOR_NORMAL) {
                        entry.yaw = i * 0x5555;
                        entry.pitch = mathRnd(0x3400, 0x3800);
                        entry.speed = mathRnd(65, 75) * 0.1f;
                    } else if (hit.normal.y <= -CLUSTER_FLOOR_NORMAL) {
                        entry.yaw = i * 0x5555;
                        entry.pitch = mathRnd(-0x3800, -0x3400);
                        entry.speed = mathRnd(20, 30) * 0.1f;
                    } else {
                        angle = Arctanf(hit.normal.x, hit.normal.z) + 0x8000;
                        entry.yaw = mathRnd(-0x2000, 0x2000) + angle;
                        angle = Arctanf(hit.normal.y,
                                        sqrtf((hit.normal.z * hit.normal.z) + (hit.normal.x * hit.normal.x)));
                        entry.pitch = mathRnd(-0x2000, 0x2000) + angle;
                        entry.speed = mathRnd(30, 50) * 0.1f;
                    }
                } else {
                    entry.yaw = i * 0x5555;
                    entry.pitch = mathRnd(0x3400, 0x3800);
                    entry.speed = mathRnd(65, 75) * 0.1f;
                }
                child = objSetupObject(&entry.common, 1);
                if (child != NULL) {
                    child->segment.unk3C = 0;
                }
            }
        }
        amSndPlayXYZ(SOUND_CLUSTER_EXPLODE, hitPosition->x, hitPosition->y, hitPosition->z, 4, NULL);
        objFreeObject(obj);
    }
}

void smallclusterInit(Object *obj, ClusterEntry *entry) {
    SmallCluster *cluster;

    cluster = (SmallCluster *) &obj->unk88;
    obj->segment.unk24 = -entry->speed;
    obj->segment.trans.rotation.y_rotation = entry->yaw;
    obj->segment.trans.rotation.x_rotation = entry->pitch;
    obj->segment.trans.rotation.z_rotation = 0;
    mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
    obj->segment.trans.rotation.x_rotation = 0;
    cluster->flags = 0;
    cluster->wobble = 0;
    cluster->lifetime = entry->lifetime;
    cluster->owner = entry->owner;
    hitInitObjectHit(obj, SMALLCLUSTER_HEALTH, 1, 4, 0, 0, 0, 8.0f, 8.0f, -1.0f, 1.0f, 17);
}

void smallclusterControl(Object *obj, s32 updateRate) {
    SmallCluster *cluster;
    s32 i;
    s32 steps;
    Object *child;
    s32 state;
    f32 x;
    f32 y;
    f32 z;
    f32 height;
    f32 radius;
    Vec3f start;
    Vec3f *hitPosition;
    f32 rate;
    f32 friction;
    TrackIntersect hit;
    Object *owner;
    s16 pitch;
    BombletEntry entry;
    s16 yaw;

    runlinkSetDestructTimer(rl___MODULE00083, 200, 10);
    cluster = (SmallCluster *) &obj->unk88;
    steps = updateRate;
    state = FALSE;
    obj->unk84 = 0;
    radius = 8.0f;
    obj->segment.trans.rotation.y_rotation += steps << 8;
    start.x = obj->segment.trans.x_position;
    start.y = obj->segment.trans.y_position;
    start.z = obj->segment.trans.z_position;
    if (cluster->lifetime < steps) {
        steps = cluster->lifetime;
    }
    rate = steps;
    if (cluster->flags & CLUSTER_IN_WATER) {
        friction = Powerf(0.875f, steps);
        obj->segment.unk1C *= friction;
        obj->segment.unk20 = (Powerf(0.7f, steps) * (-0.4f - obj->segment.unk20)) + obj->segment.unk20;
        obj->segment.unk24 *= friction;
        y = obj->segment.unk20 * rate;
    } else if (cluster->flags & SMALLCLUSTER_FALLING) {
        friction = Powerf(0.95f, steps);
        obj->segment.unk1C *= friction;
        obj->segment.unk20 = (Powerf(0.8f, steps) * (-0.75f - obj->segment.unk20)) + obj->segment.unk20;
        obj->segment.unk24 *= friction;
        y = CLUSTER_STEP(obj->segment.unk20 * rate);
    } else {
        y = (CLUSTER_STEP(obj->segment.unk20 * rate)) + (CLUSTER_GRAVITY_STEP(-0.075f * rate * rate));
        obj->segment.unk20 += CLUSTER_STEP(-0.15f * rate);
    }
    x = CLUSTER_STEP(obj->segment.unk1C * rate);
    z = CLUSTER_STEP(obj->segment.unk24 * rate);
    objMoveXYZ(obj, x, y, z);
    if (obj->segment.unk20 < -3.0f) {
        cluster->flags |= SMALLCLUSTER_FALLING;
    }
    if ((trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &height, SURFACE_WATER) &
         SURFACE_WATER) &&
        obj->segment.trans.y_position < height) {
        if (!(cluster->flags & CLUSTER_IN_WATER)) {
            pitch = obj->segment.trans.rotation.x_rotation;
            y = obj->segment.trans.y_position;
            obj->segment.trans.y_position = height;
            obj->segment.trans.rotation.x_rotation = 0;
            obj->unk84 |= 5;
            partUpdateTriggers(obj, 2);
            obj->segment.trans.rotation.x_rotation = pitch;
            obj->segment.trans.y_position = y;
            amSndPlayXYZ(SOUND_SMALLCLUSTER_SPLASH, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            cluster->flags |= CLUSTER_IN_WATER;
        } else if (height - obj->segment.trans.y_position > 16.0f) {
            obj->unk84 |= 2;
            partUpdateTriggers(obj, 2);
        }
    }
    if (cluster->flags & CLUSTER_IN_WATER) {
        objAnimDframe(obj, -0.0167f, rate);
    } else if (cluster->flags & SMALLCLUSTER_FALLING) {
        objAnimDframe(obj, 0.0334f, rate);
        cluster->wobble += updateRate << 1;
        obj->segment.trans.rotation.z_rotation = mathSin(cluster->wobble << 8) >> 4;
    }
    trackMakePolylist(1, &start, &obj->segment.trans.position, &radius, CLUSTER_POLY_FLAGS, 0, 0);
    if (trackGetIntersect(obj, &start, &obj->segment.trans.position, radius, 1, &hit)) {
        state = TRUE;
        hitPosition = &obj->segment.trans.position;
    } else if (obj->unk4C->unk6 != SMALLCLUSTER_HEALTH) {
        hitPosition = &start;
        state = TRUE;
    } else {
        cluster->lifetime -= updateRate;
        if (cluster->lifetime <= 0) {
            hitPosition = &obj->segment.trans.position;
            state = TRUE;
        }
    }
    if (state) {
        owner = cluster->owner;
        if (owner != NULL && owner->behaviorId != 1) {
            owner = NULL;
        }
        if (cluster->flags & CLUSTER_IN_WATER) {
            explosionStart(EXPLOSION_UNDERWATER, hitPosition->x, hitPosition->y, hitPosition->z,
                           CLUSTER_EXPLOSION_POWER, owner);
        } else {
            explosionStart(EXPLOSION_SMALLCLUSTER, hitPosition->x, hitPosition->y, hitPosition->z,
                           CLUSTER_EXPLOSION_POWER, owner);
            if (!multiPlayerGame) {
                entry.common.objectID = OBJECT_CLUSTER_BOMBLET;
                entry.common.x = hitPosition->x;
                entry.common.y = hitPosition->y;
                entry.common.z = hitPosition->z;
                entry.lifetime = 120;
                entry.unk18 = 0.15f;
                entry.power = CLUSTER_EXPLOSION_POWER;
                entry.owner = owner;
                for (i = 0; i < SMALLCLUSTER_CHILDREN; i++) {
                    entry.yaw = obj->segment.trans.rotation.y_rotation + (i << 14);
                    entry.pitch = mathRnd(0x1000, 0x2000);
                    entry.speed = mathRnd(50, 80) * 0.1f;
                    entry.unk10 = mathRnd(15, 25) * 0.01f;
                    child = objSetupObject(&entry.common, 1);
                    if (child != NULL) {
                        child->segment.unk3C = 0;
                    }
                }
            }
        }
        amSndPlayXYZ(SOUND_CLUSTER_EXPLODE, hitPosition->x, hitPosition->y, hitPosition->z, 4, NULL);
        objFreeObject(obj);
    }
}
