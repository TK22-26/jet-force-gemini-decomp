// RunLink resolves these imports on load. Keep the original header prototypes.
#define squadsGetClosestFood rl_squadsGetClosestFood
#define squadsIsObjectEdible rl_squadsIsObjectEdible
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define TryToSetMission rl_TryToSetMission
#define ClearMissionFields rl_ClearMissionFields
#define DoesSquaddieWantToFire rl_DoesSquaddieWantToFire
#define TryToSetAnim rl_TryToSetAnim
#define TryToUpdateAnim rl_TryToUpdateAnim
#define UpdateOrSetAnim rl_UpdateOrSetAnim
#define objRegisterDependancy rl_objRegisterDependancy
#define objRemoveDependancy rl_objRemoveDependancy
#define objFreeObject rl_objFreeObject
#define objTvTimes rl_objTvTimes
#define IsPointInRegionIdx rl_IsPointInRegionIdx
#define IsPointInSibling rl_IsPointInSibling
#define DoesLineCrossRegionIdx rl_DoesLineCrossRegionIdx
#define GetRangeSquared2D rl_GetRangeSquared2D
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define amSndPlayXYZ rl_amSndPlayXYZ
#define bloodSpurtAdd rl_bloodSpurtAdd
#define hitInitObjectHit rl_hitInitObjectHit
#define CpuTexSpaceA rl_CpuTexSpaceA
#define CpuTexSpaceB rl_CpuTexSpaceB

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"

#define MISSION_FIRE 5
#define MISSION_EAT 20

#define ANIM_SLOT_EAT 3

#define EAT_WALK 1
#define EAT_CHEW 4
#define EAT_FINISHED 5
#define EAT_LEAVE 9

#define SPIT_EXPIRED 2

#define MAX_SPIT_BLOBS 16

// Placement data of the object that owns the spider.
typedef struct SpiderSetup {
    /* 0x00 */ u8 pad0[0x7A];
    /* 0x7A */ s8 region;
} SpiderSetup;

typedef struct Squaddie {
    /* 0x00 */ u32 pad0_14 : 18;
    /*      */ u32 hasTarget : 1;
    /*      */ u32 pad0_0 : 13;
    /* 0x04 */ u8 pad4[0x16];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionState;
    /* 0x1C */ u8 pad1C[0x8];
    /* 0x24 */ Object *owner;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0x7];
    /* 0x4B */ u8 animSlot;
    /* 0x4C */ u8 pad4C[0x5];
    /* 0x51 */ u8 bites;
    /* 0x52 */ u8 pad52[0x12];
    /* 0x64 */ Object *food;
} Squaddie;

// Creation record passed to SpiderSpitInit.
typedef struct SpiderSpitEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime; // Tenths of a second.
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
} SpiderSpitEntry;

typedef struct SpiderSpit {
    /* 0x00 */ Object *owner;
    /* 0x04 */ s16 timer;
    /* 0x06 */ u8 damage;
} SpiderSpit;

// Collision results at Object + 0x7C.
typedef struct SpitCollision {
    /* 0x00 */ u8 flags;
} SpitCollision;

typedef struct SpiderShading {
    /* 0x00 */ f32 brightness;
} SpiderShading;

// Moving blob in the spit texture. Positions and speeds are 8.8 fixed point.
typedef struct SpitBlob {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 speedX;
    /* 0x06 */ s16 speedY;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 life;
} SpitBlob;

#define OBJ_COLLISION(obj) ((SpitCollision *) (obj)->unk7C)
#define OBJ_SHADING(obj) (*(SpiderShading **) &(obj)->pad4C[4])

s32 __MODULE00151 = 151;

SpitBlob gSpitBlobs[MAX_SPIT_BLOBS];
u8 gSpitTimer;
u8 gSpitBlobIndex;
u8 gSpitBuffer;

extern s32 rl___MODULE00151; // The same word, reached through the import table.
extern u8 *CpuTexSpaceA[];
extern u8 *CpuTexSpaceB[];

typedef struct {
    s16 x, z;
    u8 vertex, prev, next, region, atVertex;
} SquadRegionHit;

Object *squadsGetClosestFood(s16 x, s16 z, s32 radius, s32 region);
s32 squadsIsObjectEdible(Object *obj);
Object *squadsGetClosestPlayer(void);
s32 TryToSetMission(s32 priority, s32 mission, u8 arg2, u8 arg3, u8 arg4);
void ClearMissionFields(s32 priority, s32 arg1);
s32 DoesSquaddieWantToFire(f32 arg0, f32 arg1, s16 maxAngle);
s32 TryToSetAnim(s32 slot, s32 anim, s32 arg2, s32 arg3);
s32 TryToUpdateAnim(s32 slot, f32 speed);
s32 UpdateOrSetAnim(s32 anim, f32 speed, s32 arg2);
void objRegisterDependancy(Object *obj, Object *target);
void objRemoveDependancy(Object *obj);
void objFreeObject(Object *obj);
s32 IsPointInRegionIdx(f32 x, f32 z, s32 region);
s32 IsPointInSibling(f32 x, f32 z);
s32 DoesLineCrossRegionIdx(f32 x1, f32 z1, f32 x2, f32 z2, s32 region, SquadRegionHit *hit, s32 vertex, u8 source);
f32 GetRangeSquared2D(f32 x1, f32 z1, f32 x2, f32 z2);
void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 arg7, f32 scale);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);

void BTSBSpider(Object *obj) {
    Squaddie *squad;
    Object *owner;
    SpiderSetup *setup;
    Object *food;

    squad = (Squaddie *) obj->racer;
    owner = squad->owner;
    setup = (SpiderSetup *) owner->racer;
    food = squadsGetClosestFood(obj->segment.trans.x_position, obj->segment.trans.z_position, 800, setup->region);
    runlinkSetDestructTimer(rl___MODULE00151, 2, 2);
    if (food != NULL && TryToSetMission(4, MISSION_EAT, 0, 0, 0)) {
        squad->target.x = food->segment.trans.x_position;
        squad->target.z = food->segment.trans.z_position;
        squad->food = food;
        objRegisterDependancy(obj, food);
    }
    if (squad->mission != MISSION_EAT && DoesSquaddieWantToFire(0.0f, 400.0f, 6128)) {
        if (squad->mission != MISSION_FIRE && TryToSetMission(4, MISSION_FIRE, 0, 0, 0)) {
            UpdateOrSetAnim(6, 1.0f, 5);
        }
    }
}

void SpiderMover(Object *obj) {
    Squaddie *squad;
    Object *owner;
    SpiderSetup *setup;
    Object *player;
    s32 offset;
    s32 temp;
    s32 blocked;
    s32 i;
    s32 heading;
    s16 angle;
    f32 distance;
    f32 x;
    f32 z;

    squad = (Squaddie *) obj->racer;
    owner = squad->owner;
    setup = (SpiderSetup *) owner->racer;
    player = squadsGetClosestPlayer();
    blocked = FALSE;
    // Probe an arc in front of the spider for the edge of its region.
    i = 7;
    while (temp = i--, temp) {
        offset = i - 3;
        angle = obj->segment.trans.rotation.y_rotation + (offset << 12);
        temp = (offset > 0) ? offset : -offset;
        distance = (5.0f - temp) * obj->unk4C->unk24;
        x = obj->segment.trans.x_position - (Sinf(angle) * distance);
        z = obj->segment.trans.z_position - (Cosf(angle) * distance);
        if (!IsPointInRegionIdx(x, z, setup->region) || !IsPointInSibling(x, z)) {
            blocked = TRUE;
            break;
        }
    }
    if (GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position, squad->target.x,
                          squad->target.z) < 600.0f) {
        blocked = TRUE;
        squad->hasTarget = FALSE;
    }
    if (blocked) {
        if (!squad->hasTarget) {
            i = 5;
            while (temp = i--, temp) {
                if (i == 4 && IsPointInRegionIdx(player->segment.trans.x_position, player->segment.trans.z_position,
                                                 setup->region)) {
                    temp = Arctanf(obj->segment.trans.x_position - player->segment.trans.x_position,
                                      obj->segment.trans.z_position - player->segment.trans.z_position);
                    heading = mathRnd(-6000, 6000) + temp;
                } else {
                    heading = mathRnd(-0x8000, 0x7FFF);
                }
                distance = mathRnd(200, 400);
                x = obj->segment.trans.x_position - (Sinf(heading) * distance);
                z = obj->segment.trans.z_position - (Cosf(heading) * distance);
                if (!DoesLineCrossRegionIdx(obj->segment.trans.x_position, obj->segment.trans.z_position, x, z,
                                            setup->region, NULL, -1, 255)) {
                    squad->target.x = x;
                    squad->target.z = z;
                    squad->hasTarget = TRUE;
                    return;
                }
            }
            squad->target.x = obj->segment.trans.x_position;
            squad->target.z = obj->segment.trans.z_position;
        }
    } else {
        squad->hasTarget = FALSE;
    }
}

void SpiderEatStuffMover(Object *obj, f32 *x, f32 *y, f32 *z) {
    Squaddie *squad;
    Object *player;
    s32 brightness;

    squad = (Squaddie *) obj->racer;
    player = squadsGetClosestPlayer();
    *x = squad->target.x;
    *y = obj->segment.trans.y_position;
    *z = squad->target.z;
    if (!squadsIsObjectEdible(squad->food)) {
        squad->missionState = EAT_FINISHED;
    }
    switch (squad->missionState) {
        case EAT_WALK:
            if (GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position, squad->target.x,
                                  squad->target.z) < 600.0f) {
                TryToSetAnim(ANIM_SLOT_EAT, 54, 0, 0);
                squad->missionState = EAT_CHEW;
                amSndPlayXYZ(261, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
            }
            squad->bites = 1;
            break;
        case EAT_CHEW:
            if (squad->food->behaviorId != 77 && mathRnd(1, 7) == 1) {
                if (OBJ_SHADING(obj) != NULL) {
                    brightness = OBJ_SHADING(obj)->brightness * 255.0f;
                } else {
                    brightness = 255;
                }
                bloodSpurtAdd(obj->segment.trans.x_position, obj->segment.trans.y_position,
                              obj->segment.trans.z_position, mathRnd(-3, 3), mathRnd(1, 4), mathRnd(-3, 3), brightness,
                              1, 1.0f);
            }
            if (TryToUpdateAnim(ANIM_SLOT_EAT, 1.0f)) {
                squad->bites--;
                if (squad->bites == 0) {
                    objFreeObject(squad->food);
                    squad->missionState = EAT_FINISHED;
                }
            }
            break;
        case EAT_FINISHED:
            squad->food = player;
            squad->missionState = EAT_LEAVE;
            // fallthrough
        case EAT_LEAVE:
            if (TryToUpdateAnim(ANIM_SLOT_EAT, 1.0f) || squad->animSlot != ANIM_SLOT_EAT) {
                squad->animSlot = 0;
                objRemoveDependancy(obj);
                ClearMissionFields(1, 0);
            }
            break;
    }
}

void SpiderSpitInit(Object *obj, SpiderSpitEntry *entry) {
    SpiderSpit *spit;

    spit = (SpiderSpit *) obj->racer;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = -entry->speed;
    mathOneFloatPY((Vec3s *) &entry->rotationY, (Vec3f *) &obj->segment.unk1C);
    hitInitObjectHit(obj, (entry->damage + 1) << 8, 1, 1, 0, 0, 0, 16.0f, 16.0f, 1.0f, 0.75f, 17);
    spit->timer = objTvTimes(entry->lifetime * 6);
    spit->damage = entry->damage;
    spit->owner = entry->owner;
    OBJ_COLLISION(obj)->flags &= ~SPIT_EXPIRED;
}

void SpiderSpitControl(Object *obj, s32 updateRate) {
    SpiderSpit *spit;
    SpitCollision *collision;

    spit = (SpiderSpit *) obj->racer;
    collision = OBJ_COLLISION(obj);
    spit->timer -= updateRate;
    if (spit->timer < 0 || (collision->flags & SPIT_EXPIRED)) {
        objFreeObject(obj);
    }
}

// Start a blob at the centre of the texture. It fades out by the time it reaches the edge.
void spiderSpitStartBlob(s32 width, s32 height) {
    SpitBlob *blob;
    s16 angle;
    s16 speed;

    blob = &gSpitBlobs[gSpitBlobIndex++];
    angle = mathRnd(0, 0x10000);
    speed = mathRnd(150, 255);
    blob->x = width << 7;
    blob->y = height << 7;
    blob->speedX = Sinf(angle) * speed;
    blob->speedY = Cosf(angle) * speed;
    blob->life = (height << 7) / speed;
    if (gSpitBlobIndex >= MAX_SPIT_BLOBS) {
        gSpitBlobIndex = 0;
    }
}

void GenerateSpitTexture(s32 index, TextureHeader *tex, s32 reset) {
    s32 j;
    s32 i;
    s16 alpha;
    s16 intensity;
    s32 width;
    s32 height;
    u8 *source;
    u8 *src;
    u8 *dst;
    u16 *pixels;
    u16 *row;
    SpitBlob *blob;
    u8 *buffer;
    s16 value;
    s16 scale;

    width = tex->width;
    height = tex->height;
    if (gSpitBuffer) {
        buffer = CpuTexSpaceA[index];
    } else {
        buffer = CpuTexSpaceB[index];
    }

    if (reset) {
        gSpitBlobIndex = 0;
        i = 8;
        while (i--) {
            spiderSpitStartBlob(width, height);
        }
        gSpitTimer = 0;
        gSpitBuffer = 0;
    }
    if (++gSpitTimer >= 3) {
        spiderSpitStartBlob(width, height);
        gSpitTimer = 0;
    }

    blob = gSpitBlobs;
    i = MAX_SPIT_BLOBS;
    while (i--) {
        if (blob->life) {
            buffer[(blob->y >> 8) * width + (blob->x >> 8)] = blob->life << 3;
            blob->x += blob->speedX;
            blob->y += blob->speedY;
            blob->life--;
        }
        blob++;
    }

    // Blur the blobs into the other buffer.
    source = buffer;
    gSpitBuffer ^= 1;
    if (gSpitBuffer) {
        buffer = CpuTexSpaceA[index];
    } else {
        buffer = CpuTexSpaceB[index];
    }
    src = source + width;
    dst = buffer + width;
    src++;
    dst++;
    i = height - 2;
    while (i--) {
        j = width - 2;
        while (j--) {
            *dst++ = ((src[0] << 2) + src[-1] + src[1] + src[-width] + src[width]) >> 3;
            src++;
        }
        dst += 2;
        src += 2;
    }

    // Convert to intensity and alpha. Even rows swap pairs of texels for TMEM interleaving.
    src = buffer;
    pixels = (u16 *) (tex + 1);
    i = height;
    while (i--) {
        row = pixels;
        if (i & 1) {
            j = width;
            while (j--) {
                value = *src;
                intensity = value;
                alpha = intensity;
                scale = intensity >> 4;
                if (scale) {
                    alpha *= scale;
                }
                if (alpha > 255) {
                    alpha = 255;
                }
                *pixels++ = alpha | (intensity << 8);
                src++;
            }
        } else {
            for (j = 0; j < width; j++) {
                pixels = row + ((j & 2) ? -2 : 2) + j;
                value = *src;
                intensity = value;
                alpha = intensity;
                scale = intensity >> 4;
                if (scale) {
                    alpha *= scale;
                }
                if (alpha > 255) {
                    alpha = 255;
                }
                *pixels = alpha | (intensity << 8);
                src++;
            }
            pixels = row + width;
        }
    }
}
