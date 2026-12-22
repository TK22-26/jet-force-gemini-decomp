// RunLink resolves these imports on load. Keep the original header prototypes.
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define objGetObjList rl_objGetObjList
#define Arctanf rl_Arctanf
#define objEnsureNotTargetted rl_objEnsureNotTargetted
#define TryToSetAnimByIndex rl_TryToSetAnimByIndex
#define objTvTimes rl_objTvTimes
#define squadsChangeLevel rl_squadsChangeLevel
#define objSetFlashPartColour rl_objSetFlashPartColour
#define TryToSetMission rl_TryToSetMission
#define mathRnd rl_mathRnd
#define objSetupObject rl_objSetupObject
#define objGetPlayerNo rl_objGetPlayerNo
#define hitInitObjectHit rl_hitInitObjectHit
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define objFreeObject rl_objFreeObject
#define objMoveXYZ rl_objMoveXYZ
#define GetRange rl_GetRange
#define mathDiffAngle rl_mathDiffAngle
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define partUpdateTriggers rl_partUpdateTriggers
#define objAnimSetMove rl_objAnimSetMove
#define trackGetBlock rl_trackGetBlock
#define trackNearestIntersection rl_trackNearestIntersection
#define amSndPlayXYZ rl_amSndPlayXYZ
#define explosionAddBlast rl_explosionAddBlast
#define objAnimDframe rl_objAnimDframe

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "audio.h"
#include "math/math.h"
#include "objects.h"

#define BEHAVIOR_BOSS_FLOWER 97
#define OBJECT_FLOWER_BOLT 778
#define OBJECT_FIRE_EXPLOSION 316
#define LEVEL_BOSS_DEFEATED 370

#define MISSION_FIRE 5
#define SQUADRON_ACTIVE 3
#define MAX_TURN 3000
#define FLASH_TIME 100

// Hit spheres of the boss. The matching bits in Squaddie.lostParts follow.
#define SPHERE_LEFT_LOW 0
#define SPHERE_LEFT_HIGH 1
#define SPHERE_RIGHT_LOW 2
#define SPHERE_RIGHT_HIGH 3
#define SPHERE_ARM_A 4
#define SPHERE_ARM_B 5
#define SPHERE_SHELL 6
#define SPHERE_HEART 7
#define SPHERE_BODY 9

#define PART_BODY 0x4
#define PART_ARM_A 0x10
#define PART_ARM_B 0x20
#define PART_HEART 0x40
#define PART_RIGHT_HIGH 0x80
#define PART_LEFT_HIGH 0x100
#define PART_RIGHT_LOW 0x200
#define PART_LEFT_LOW 0x400

#define BOSS_ARMS 1
#define BOSS_BODY 2
#define BOSS_SIDES 3
#define BOSS_HEART 4
#define BOSS_DEFEATED 5
#define BOSS_WAITING 0x80

typedef struct HitSphere {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ s16 damageTaken;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 flashTimer;
    /* 0x30 */ u32 reset : 1;
    /*      */ u32 destroyed : 1;
    /*      */ u32 disabled : 1;
    /*      */ u32 unk30_0 : 29;
} HitSphere;

typedef struct HitState {
    /* 0x00 */ u8 pad0[6];
    /* 0x06 */ s16 damage;
    /* 0x08 */ u8 pad8[0x1C];
    /* 0x24 */ f32 radius;
    /* 0x28 */ u8 pad28[0xA];
    /* 0x32 */ s16 sphereCount;
    /* 0x34 */ u8 pad34[0xC];
    /* 0x40 */ HitSphere *spheres;
} HitState;

typedef struct BoltHit {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
} BoltHit;

typedef struct BossObjectHeader {
    /* 0x00 */ u8 pad0[0x50];
    /* 0x50 */ BoltHit *hit;
} BossObjectHeader;

// Object layout shared by the boss, its bolts and its bombs.
typedef struct BossObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ u8 pad28[6];
    /* 0x2E */ s16 block;
    /* 0x30 */ u8 pad30[0xC];
    /* 0x3C */ void *entry;
    /* 0x40 */ BossObjectHeader *header;
    /* 0x44 */ u8 pad44[4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[2];
    /* 0x4C */ HitState *hit;
    /* 0x50 */ u8 pad50[0x18];
    /* 0x68 */ void *data;
    /* 0x6C */ u8 pad6C[0x18];
    /* 0x84 */ s32 activeParts;
} BossObject;

typedef struct SlugBoss {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 phase;
    /* 0x02 */ u8 step;
    /* 0x04 */ Vec3f target;
    /* 0x10 */ Vec3f start;
    /* 0x1C */ s32 progress; // Reaches 0x8000 at the target.
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 speed;
    /* 0x24 */ s32 unk24[2];
} SlugBoss;

typedef struct BossSquadron {
    /* 0x00 */ u8 pad0[0x2A];
    /* 0x2A */ s16 damage;
    /* 0x2C */ u8 pad2C[4];
    /* 0x30 */ u8 state;
} BossSquadron;

typedef struct Squaddie {
    /* 0x00 */ u32 pad0_13 : 19;
    /*      */ u32 b2_4 : 1;
    /*      */ u32 pad0_0 : 12;
    /* 0x04 */ u8 pad4[6];
    /* 0x0A */ u8 state;
    /* 0x0B */ u8 missionOwner;
    /* 0x0C */ s16 turnOffset;
    /* 0x0E */ u8 padE[2];
    /* 0x10 */ s16 yawOffset;
    /* 0x12 */ u8 pad12[8];
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionMode;
    /* 0x1C */ u8 pad1C[8];
    /* 0x24 */ BossObject *squad;
    /* 0x28 */ u8 pad28[0x22];
    /* 0x4A */ u8 unk4A;
    /* 0x4B */ u8 unk4B;
    /* 0x4C */ u8 pad4C[0xE];
    /* 0x5A */ u16 lostParts;
    /* 0x5C */ u8 pad5C[8];
    /* 0x64 */ BossObject *target;
    /* 0x68 */ u8 pad68[0x38];
    /* 0xA0 */ u16 hitParts;
    /* 0xA2 */ u16 hitParts2;
    /* 0xA4 */ u16 flashParts;
    /* 0xA6 */ u8 padA6[2];
    /* 0xA8 */ SlugBoss *boss;
} Squaddie;

// Creation record passed to FlowerBoltInit.
typedef struct FlowerBoltEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 flags;
    /* 0x04 */ s16 x, y, z;
    /* 0x0C */ BossObject *target;
} FlowerBoltEntry;

typedef struct FlowerBolt {
    /* 0x00 */ BossObject *target;
    /* 0x04 */ u8 pad4[0xC];
    /* 0x10 */ s16 timer;
    /* 0x12 */ s16 targetX, targetY, targetZ;
    /* 0x18 */ Vec3f previous;
    /* 0x24 */ f32 turnX;
    /* 0x28 */ f32 turnZ;
    /* 0x2C */ f32 distance;
    /* 0x30 */ f32 height;
} FlowerBolt;

typedef struct MaggotBomb {
    /* 0x00 */ u16 landed;
    /* 0x02 */ u16 timer;
} MaggotBomb;

// Creation record read by fireExplosionInit in overlay 120.
typedef struct FireExplosionEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationY;
    /* 0x0C */ s16 rotationX;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s8 type;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ s8 smallFragments;
    /* 0x13 */ s8 directed;
    /* 0x14 */ BossObject *owner;
} FireExplosionEntry;

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ f32 unk4[7];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

// trackNearestIntersection fills this in when the path hits something.
typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec4f plane;
    /* 0x20 */ f32 distance;
    /* 0x24 */ s32 surfaceFlags;
    /* 0x28 */ s32 unk28;
} TrackIntersection;

s16 gSlugBossStep = 320;

SlugBoss gSlugBoss;
s32 gSlugBossSide;
BossObject *gSlugBossFlower;
s32 gFlowerBoltCount;
s32 gSlugBossCharged;

BossObject *squadsGetClosestPlayer(void);
void objEnsureNotTargetted(BossObject *obj);
s32 TryToSetAnimByIndex(s32 owner, s32 index);
void squadsChangeLevel(s32 level, s32 delay);
void objSetFlashPartColour(u8 red, u8 green, u8 blue, u8 timer);
s32 TryToSetMission(s32 owner, s32 mission, u8 arg2, u8 arg3, u8 arg4);
BossObject *objGetPlayerNo(s32 playerNo);
void hitInitObjectHit(BossObject *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ,
                      f32 radius, f32 height, f32 arg9, f32 argA, u16 flags);
s32 trackMakePolylist(s32 count, Vec3f *start, Vec3f *end, f32 *radius, u32 flags, s32 arg5, s32 arg6);
s32 trackGetIntersect(BossObject *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void objFreeObject(BossObject *obj);
s32 objMoveXYZ(BossObject *obj, f32 x, f32 y, f32 z);
void partUpdateTriggers(BossObject *obj, s32 updateRate);
s32 objAnimSetMove(BossObject *obj, s32 move, f32 frame);
s32 trackGetBlock(f32 x, f32 y, f32 z);
s32 trackNearestIntersection(BossObject *obj, Vec3f *start, Vec3f *end, void *result, s32 arg4, s32 arg5);
void explosionAddBlast(f32 x, f32 y, f32 z, f32 radius, f32 height, f32 arg5, s32 power, Object *owner);
s32 objAnimDframe(BossObject *obj, f32 speed, f32 updateRate);

void BTSBSlugBoss(BossObject *obj) {
    Squaddie *squaddie;
    BossObject *squad;
    BossSquadron *squadron;
    BossObject *player;
    BossObject **objects;
    SlugBoss *boss;
    HitSphere *sphere;
    s32 first;
    s32 last;
    s32 i;
    s32 anim;
    BossObject *other;

    squaddie = (Squaddie *) obj->data;
    squad = squaddie->squad;
    squadron = (BossSquadron *) squad->data;
    player = squadsGetClosestPlayer();
    boss = squaddie->boss;
    if (boss == NULL) {
        objects = (BossObject **) objGetObjList(&first, &last);
        gSlugBossCharged = FALSE;
        gFlowerBoltCount = 0;
        boss = squaddie->boss = &gSlugBoss;
        boss->phase = BOSS_ARMS | BOSS_WAITING;
        boss->step = 0;
        boss->speed = 320;
        i = obj->hit->sphereCount;
        while (i--) {
            sphere = &obj->hit->spheres[i];
            sphere->flashTimer = 0;
            sphere->disabled = TRUE;
        }
        for (i = first; i < last; i++) {
            other = objects[i];
            if (other->behaviorId == BEHAVIOR_BOSS_FLOWER) {
                gSlugBossFlower = other;
                break;
            }
        }
    }
    squaddie->target = player;
    squaddie->yawOffset = Arctanf(obj->trans.x_position - player->trans.x_position,
                                  obj->trans.z_position - player->trans.z_position) -
                          obj->trans.rotation.y_rotation;
    squaddie->turnOffset = squaddie->yawOffset;
    obj->trans.rotation.y_rotation = -0x8000;
    obj->hit->damage = squadron->damage;
    switch (boss->phase & 7) {
        case BOSS_ARMS:
            if (!(squaddie->lostParts & PART_ARM_B) && obj->hit->spheres[SPHERE_ARM_B].damageTaken > 2560) {
                squaddie->hitParts |= PART_ARM_B;
                obj->hit->spheres[SPHERE_ARM_B].destroyed = TRUE;
                objEnsureNotTargetted(obj);
            }
            if (!(squaddie->lostParts & PART_ARM_A) && obj->hit->spheres[SPHERE_ARM_A].damageTaken > 2560) {
                squaddie->hitParts |= PART_ARM_A;
                obj->hit->spheres[SPHERE_ARM_A].destroyed = TRUE;
                objEnsureNotTargetted(obj);
            }
            break;
        case BOSS_BODY:
            if (!(squaddie->lostParts & PART_BODY) && obj->hit->spheres[SPHERE_BODY].damageTaken > 6144) {
                objEnsureNotTargetted(obj);
                obj->hit->spheres[SPHERE_BODY].destroyed = TRUE;
                obj->hit->spheres[SPHERE_BODY].flashTimer = 0;
                squaddie->hitParts |= PART_BODY;
                squaddie->unk4B = 0;
                squaddie->b2_4 = TRUE;
                TryToSetAnimByIndex(0, 6);
            }
            break;
        case BOSS_SIDES:
            if (!(squaddie->lostParts & PART_RIGHT_HIGH) &&
                obj->hit->spheres[SPHERE_RIGHT_HIGH].damageTaken > 1024) {
                squaddie->hitParts |= PART_RIGHT_HIGH;
                obj->hit->spheres[SPHERE_RIGHT_HIGH].destroyed = TRUE;
            }
            if (!(squaddie->lostParts & PART_LEFT_HIGH) && obj->hit->spheres[SPHERE_LEFT_HIGH].damageTaken > 1024) {
                squaddie->hitParts |= PART_LEFT_HIGH;
                obj->hit->spheres[SPHERE_LEFT_HIGH].destroyed = TRUE;
            }
            if (!(squaddie->lostParts & PART_RIGHT_LOW) && obj->hit->spheres[SPHERE_RIGHT_LOW].damageTaken > 1024) {
                squaddie->hitParts |= PART_RIGHT_LOW;
                obj->hit->spheres[SPHERE_RIGHT_LOW].destroyed = TRUE;
            }
            if (!(squaddie->lostParts & PART_LEFT_LOW) && obj->hit->spheres[SPHERE_LEFT_LOW].damageTaken > 1024) {
                squaddie->hitParts |= PART_LEFT_LOW;
                obj->hit->spheres[SPHERE_LEFT_LOW].destroyed = TRUE;
            }
            break;
        case BOSS_HEART:
            if (!(squaddie->lostParts & PART_HEART) && obj->hit->spheres[SPHERE_HEART].damageTaken > 1792) {
                squaddie->hitParts |= PART_HEART;
                obj->hit->spheres[SPHERE_HEART].destroyed = TRUE;
                boss->phase = BOSS_DEFEATED;
                squadsChangeLevel(LEVEL_BOSS_DEFEATED, objTvTimes(30));
            }
            break;
    }
    if ((squaddie->lostParts & PART_RIGHT_HIGH) && (squaddie->lostParts & PART_LEFT_HIGH) &&
        (squaddie->lostParts & PART_RIGHT_LOW) && (squaddie->lostParts & PART_LEFT_LOW) &&
        obj->hit->spheres[SPHERE_SHELL].disabled) {
        obj->hit->spheres[SPHERE_SHELL].disabled = FALSE;
        obj->hit->spheres[SPHERE_SHELL].flashTimer = FLASH_TIME;
        obj->hit->spheres[SPHERE_HEART].disabled = FALSE;
        obj->hit->spheres[SPHERE_HEART].flashTimer = FLASH_TIME;
        squaddie->flashParts |= 2;
        objSetFlashPartColour(255, 255, 255, 1);
    }
    if ((obj->activeParts & 1) && (squaddie->lostParts & PART_ARM_A)) {
        obj->activeParts &= ~1;
    }
    if ((obj->activeParts & 2) && (squaddie->lostParts & PART_ARM_B)) {
        obj->activeParts &= ~2;
    }
    if (squadron->state == SQUADRON_ACTIVE && squaddie->unk4A == 0 && squaddie->mission != MISSION_FIRE &&
        boss->phase != BOSS_HEART && TryToSetMission(16, MISSION_FIRE, 0, 0, 0)) {
        anim = 6;
        if (boss->phase & BOSS_WAITING) {
            anim = 7;
        } else {
            boss->unk0 = 0;
            switch (boss->phase) {
                case BOSS_ARMS:
                    if ((squaddie->lostParts & PART_ARM_A) && (squaddie->lostParts & PART_ARM_B)) {
                        boss->phase = BOSS_BODY;
                    }
                    break;
                case BOSS_BODY:
                    if (squaddie->lostParts & PART_BODY) {
                        boss->phase = BOSS_SIDES;
                    }
                    break;
                case BOSS_SIDES:
                    if ((squaddie->lostParts & PART_LEFT_LOW) && (squaddie->lostParts & PART_RIGHT_LOW) &&
                        (squaddie->lostParts & PART_LEFT_HIGH) && (squaddie->lostParts & PART_RIGHT_HIGH)) {
                        boss->phase = BOSS_HEART;
                    }
                    break;
            }
            switch (boss->phase) {
                case BOSS_ARMS:
                    // step is unsigned, but the original still tests for a negative value.
                    if (boss->step < 0 || boss->step > 5) {
                        boss->step = 0;
                    }
                    switch (boss->step) {
                        case 2:
                            boss->unk0 = 1;
                        case 0:
                            if (!(squaddie->lostParts & PART_ARM_B)) {
                                anim = 2;
                            } else {
                                anim = 1;
                            }
                            break;
                        case 3:
                            boss->unk0 = 1;
                        case 1:
                            if (!(squaddie->lostParts & PART_ARM_A)) {
                                anim = 1;
                            } else {
                                anim = 2;
                            }
                            break;
                        case 5:
                            boss->unk0 = 1;
                        case 4:
                            if (squaddie->lostParts & PART_ARM_A) {
                                anim = 2;
                            } else if (squaddie->lostParts & PART_ARM_B) {
                                anim = 1;
                            } else {
                                anim = 3;
                            }
                            break;
                    }
                    break;
                case BOSS_BODY:
                case BOSS_SIDES:
                    if (gSlugBossSide) {
                        if (!(squaddie->lostParts & PART_RIGHT_HIGH) || !(squaddie->lostParts & PART_RIGHT_LOW)) {
                            anim = 5;
                        } else {
                            anim = 4;
                        }
                    } else {
                        if (!(squaddie->lostParts & PART_LEFT_HIGH) || !(squaddie->lostParts & PART_LEFT_LOW)) {
                            anim = 4;
                        } else {
                            anim = 5;
                        }
                    }
                    break;
                case BOSS_DEFEATED:
                    anim = 9;
                    break;
            }
        }
        TryToSetAnimByIndex(6, anim);
        squaddie->state = 5;
    }
}

void SlugBossPhaseChange(BossObject *obj, s32 event) {
    Squaddie *squaddie;
    SlugBoss *boss;
    FlowerBoltEntry entry;
    BossObject *bolt;
    s32 low;
    s32 high;
    s32 excess;
    s32 i;

    squaddie = (Squaddie *) obj->data;
    boss = squaddie->boss;
    entry.target = squadsGetClosestPlayer();
    switch (event) {
        case 3:
            i = 5;
            while (i--) {
                entry.objectId = OBJECT_FLOWER_BOLT;
                entry.size = 10;
                entry.flags = 0;
                low = entry.target->trans.x_position - 60.0f;
                high = entry.target->trans.x_position + 60.0f;
                excess = (gSlugBossFlower->trans.x_position - 205.0f) - low;
                if (excess > 0) {
                    low += excess;
                    high += excess;
                }
                excess = high - (gSlugBossFlower->trans.x_position + 205.0f);
                if (excess > 0) {
                    low -= excess;
                    high -= excess;
                }
                entry.x = mathRnd(low, high) + gSlugBossFlower->trans.x_position;
                entry.y = mathRnd(250, 290) + gSlugBossFlower->trans.y_position;
                entry.z = mathRnd(-120, 45) + gSlugBossFlower->trans.z_position;
                bolt = (BossObject *) objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
                if (bolt != NULL) {
                    bolt->entry = NULL;
                }
            }
            gSlugBossSide ^= 1;
            switch (boss->phase) {
                case BOSS_ARMS:
                    if ((squaddie->lostParts & PART_ARM_A) && (squaddie->lostParts & PART_ARM_B)) {
                        boss->phase = BOSS_BODY;
                    }
                    break;
                case BOSS_BODY:
                    if (squaddie->lostParts & PART_BODY) {
                        boss->phase = BOSS_SIDES;
                    }
                    break;
                case BOSS_SIDES:
                    if ((squaddie->lostParts & PART_LEFT_LOW) && (squaddie->lostParts & PART_RIGHT_LOW) &&
                        (squaddie->lostParts & PART_LEFT_HIGH) && (squaddie->lostParts & PART_RIGHT_HIGH)) {
                        boss->phase = BOSS_HEART;
                    }
                    break;
                case BOSS_HEART:
                    break;
            }
            break;
        case 4:
            boss->phase &= ~BOSS_WAITING;
            break;
        case 5:
            obj->activeParts |= 1;
            obj->hit->spheres[SPHERE_ARM_A].disabled = FALSE;
            obj->hit->spheres[SPHERE_ARM_A].flashTimer = FLASH_TIME;
            squaddie->flashParts |= 0x40;
            objSetFlashPartColour(255, 255, 255, 1);
            break;
        case 6:
            obj->hit->spheres[SPHERE_ARM_A].disabled = TRUE;
            obj->hit->spheres[SPHERE_ARM_A].flashTimer = 0;
            boss->phase |= BOSS_WAITING;
            boss->step++;
            break;
        case 7:
            obj->activeParts |= 2;
            obj->hit->spheres[SPHERE_ARM_B].disabled = FALSE;
            obj->hit->spheres[SPHERE_ARM_B].flashTimer = FLASH_TIME;
            squaddie->flashParts |= 0x80;
            objSetFlashPartColour(255, 255, 255, 1);
            break;
        case 8:
            obj->hit->spheres[SPHERE_ARM_B].disabled = TRUE;
            obj->hit->spheres[SPHERE_ARM_B].flashTimer = 0;
            boss->phase |= BOSS_WAITING;
            boss->step++;
            break;
        case 9:
            obj->activeParts |= 3;
            obj->hit->spheres[SPHERE_ARM_B].disabled = FALSE;
            obj->hit->spheres[SPHERE_ARM_B].flashTimer = FLASH_TIME;
            obj->hit->spheres[SPHERE_ARM_A].disabled = FALSE;
            obj->hit->spheres[SPHERE_ARM_A].flashTimer = FLASH_TIME;
            squaddie->flashParts |= 0xC0;
            objSetFlashPartColour(255, 255, 255, 2);
            break;
        case 10:
            obj->hit->spheres[SPHERE_ARM_B].disabled = TRUE;
            obj->hit->spheres[SPHERE_ARM_B].flashTimer = 0;
            obj->hit->spheres[SPHERE_ARM_A].disabled = TRUE;
            obj->hit->spheres[SPHERE_ARM_A].flashTimer = 0;
            boss->phase |= BOSS_WAITING;
            if (boss->step < 5) {
                boss->step++;
            }
            break;
        case 11:
            if (boss->phase == BOSS_BODY) {
                obj->hit->spheres[SPHERE_BODY].disabled = FALSE;
                obj->hit->spheres[SPHERE_BODY].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 0x100;
                objSetFlashPartColour(255, 255, 255, 1);
            } else if (obj->hit->spheres[SPHERE_LEFT_LOW].disabled) {
                obj->hit->spheres[SPHERE_LEFT_LOW].disabled = FALSE;
                obj->hit->spheres[SPHERE_LEFT_LOW].flashTimer = FLASH_TIME;
                obj->hit->spheres[SPHERE_LEFT_HIGH].disabled = FALSE;
                obj->hit->spheres[SPHERE_LEFT_HIGH].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 0xC;
                objSetFlashPartColour(255, 255, 255, 2);
            }
            break;
        case 13:
            if (boss->phase == BOSS_BODY) {
                obj->hit->spheres[SPHERE_BODY].disabled = FALSE;
                obj->hit->spheres[SPHERE_BODY].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 0x100;
                objSetFlashPartColour(255, 255, 255, 1);
            } else if (obj->hit->spheres[SPHERE_RIGHT_LOW].disabled) {
                obj->hit->spheres[SPHERE_RIGHT_LOW].disabled = FALSE;
                obj->hit->spheres[SPHERE_RIGHT_LOW].flashTimer = FLASH_TIME;
                obj->hit->spheres[SPHERE_RIGHT_HIGH].disabled = FALSE;
                obj->hit->spheres[SPHERE_RIGHT_HIGH].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 0x30;
                objSetFlashPartColour(255, 255, 255, 2);
            }
            break;
        case 12:
            if (boss->phase == BOSS_BODY) {
                obj->hit->spheres[SPHERE_BODY].disabled = TRUE;
                obj->hit->spheres[SPHERE_BODY].flashTimer = 0;
            }
            boss->phase |= BOSS_WAITING;
            break;
        case 14:
            if (boss->phase == BOSS_BODY) {
                obj->hit->spheres[SPHERE_BODY].disabled = TRUE;
                obj->hit->spheres[SPHERE_BODY].flashTimer = 0;
            }
            boss->phase |= BOSS_WAITING;
            break;
        case 15:
        case 16:
            break;
    }
}

void FlowerBoltInit(BossObject *obj, FlowerBoltEntry *entry) {
    FlowerBolt *bolt;
    BossObject *player;
    f32 dx;
    f32 dz;

    bolt = (FlowerBolt *) obj->data;
    player = objGetPlayerNo(0);
    entry->target->activeParts = 0;
    bolt->target = entry->target;
    bolt->targetX = mathRnd(-40, 40) + player->trans.x_position;
    bolt->targetY = player->trans.y_position;
    bolt->targetZ = player->trans.z_position;
    bolt->previous.x = obj->trans.x_position;
    bolt->previous.y = obj->trans.y_position;
    bolt->previous.z = obj->trans.z_position;
    bolt->timer = 0;
    dx = obj->trans.x_position - bolt->targetX;
    dz = obj->trans.z_position - bolt->targetZ;
    bolt->distance = sqrtf((dx * dx) + (dz * dz));
    bolt->height = obj->trans.y_position - bolt->targetY;
    gFlowerBoltCount++;
    if (gFlowerBoltCount == 1 || gFlowerBoltCount == 2 || gFlowerBoltCount == 7 || gFlowerBoltCount == 8) {
        obj->velocity.x = 0.0f;
    } else if (gFlowerBoltCount & 1) {
        obj->velocity.x = -8.0f;
    } else {
        obj->velocity.x = 8.0f;
    }
    obj->velocity.y = 0.0f;
    obj->velocity.z = 8.0f;
    hitInitObjectHit(obj, 10, 1, 1, 0, 0, 0, 16.0f, 16.0f, 1.0f, 0.75f, 17);
}

void FlowerBoltControl(BossObject *obj, s32 updateRate) {
    FlowerBolt *bolt;
    f32 distance;
    f32 offsetX;
    f32 scale; // Steering strength, then the final z offset.
    TrackIntersect result;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 stepX;
    f32 stepZ;
    s16 newAngle;
    s16 angle;
    s16 turn;
    f32 rate;
    s32 hit;

    bolt = (FlowerBolt *) obj->data;
    rate = updateRate;
    bolt->timer++;
    trackMakePolylist(1, &bolt->previous, &obj->trans.position, &obj->header->hit->radius, 0xCE000000, 0, 0);
    hit = trackGetIntersect(obj, &bolt->previous, &obj->trans.position, obj->header->hit->radius,
                            obj->header->hit->surface, &result);
    bolt->previous.x = obj->trans.x_position;
    bolt->previous.y = obj->trans.y_position;
    bolt->previous.z = obj->trans.z_position;
    if (hit) {
        objFreeObject(obj);
        return;
    }
    objMoveXYZ(obj, obj->velocity.x * rate, obj->velocity.y * rate, obj->velocity.z * rate);
    dx = bolt->targetX - obj->trans.x_position;
    dy = bolt->targetY - obj->trans.y_position;
    dz = bolt->targetZ - obj->trans.z_position;
    distance = GetRange(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, bolt->targetX,
                        bolt->targetY, bolt->targetZ);
    if (distance != 0.0f) {
        dx /= distance;
        dy /= distance;
        dz /= distance;
    }
    if (bolt->timer < 10 || (obj->velocity.x * dx) + (dy * obj->velocity.y) + (dz * obj->velocity.z) >= 0.0f) {
        scale = 200.0f / distance;
        if (scale < 0.3f) {
            scale = 0.3f;
        }
        if (scale > 1.0f) {
            scale = 1.0f;
        }
        dx *= 7.5f;
        dz *= 7.5f;
        stepX = (dx - obj->velocity.x) * scale;
        stepZ = (dz - obj->velocity.z) * scale;
        bolt->turnX += (stepX - bolt->turnX) * 0.11f;
        bolt->turnZ += (stepZ - bolt->turnZ) * 0.11f;
        angle = Arctanf(obj->velocity.x, obj->velocity.z);
        dx = obj->velocity.x + bolt->turnX;
        dz = obj->velocity.z + bolt->turnZ;
        newAngle = Arctanf(dx, dz);
        distance = sqrtf((dx * dx) + (dz * dz));
        turn = mathDiffAngle(angle, newAngle);
        if (turn > MAX_TURN) {
            turn = MAX_TURN;
        } else if (turn < -MAX_TURN) {
            turn = -MAX_TURN;
        }
        obj->velocity.x = Sinf((s16) (angle + turn)) * distance;
        obj->velocity.z = Cosf((s16) (angle + turn)) * distance;
    } else {
        objFreeObject(obj);
        return;
    }
    offsetX = obj->trans.x_position - bolt->targetX;
    scale = obj->trans.z_position - bolt->targetZ;
    distance = sqrtf((offsetX * offsetX) + (scale * scale));
    obj->velocity.y = ((bolt->targetY + (bolt->height * (distance / bolt->distance))) - obj->trans.y_position) / rate;
    obj->activeParts = 1;
    partUpdateTriggers(obj, updateRate);
}

void MaggotBombInit(BossObject *obj, LevelObjectEntryCommon *entry) {
    MaggotBomb *bomb;

    bomb = (MaggotBomb *) obj->data;
    bomb->landed = FALSE;
    bomb->timer = mathRnd(150, 250);
    obj->trans.scale = (Sinf(sqrtf(bomb->timer * 1600.0f) * 600.0f) * 0.03f) + 0.2f;
    obj->velocity.x = 0.0f;
    obj->velocity.y = 0.0f;
    obj->velocity.z = 0.0f;
    obj->trans.rotation.y_rotation = mathRnd(-0x8000, 0x7FFF);
    obj->trans.rotation.x_rotation = 0;
    obj->trans.rotation.z_rotation = 0;
    obj->entry = NULL;
    hitInitObjectHit(obj, 1, 1, 2, 0, 0, 0, obj->hit->radius, obj->hit->radius, -1.0f, 1.0f, 1);
    objAnimSetMove(obj, 1, 0.0f);
}

void MaggotBombControl(BossObject *obj, s32 updateRate) {
    MaggotBomb *bomb;
    TrackIntersection intersection;
    s32 i;
    Vec3f previous;
    FireExplosionEntry entry;
    BossObject *explosion;

    bomb = (MaggotBomb *) obj->data;
    if (!bomb->landed) {
        previous.x = obj->trans.x_position;
        previous.y = obj->trans.y_position;
        previous.z = obj->trans.z_position;
        i = updateRate;
        while (i--) {
            obj->velocity.y -= 0.14f;
            obj->trans.x_position += obj->velocity.x;
            obj->trans.y_position += obj->velocity.y;
            obj->trans.z_position += obj->velocity.z;
        }
        obj->block = trackGetBlock(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
        if (trackNearestIntersection(obj, &previous, &obj->trans.position, &intersection, 0x2000, 0)) {
            objMoveXYZ(obj, intersection.position.x - obj->trans.x_position,
                       intersection.position.y - obj->trans.y_position,
                       intersection.position.z - obj->trans.z_position);
            bomb->landed = TRUE;
            amSndPlayXYZ(mathRnd(170, 173), obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4,
                         NULL);
        }
    } else if (updateRate >= bomb->timer) {
        entry.common.objectID = OBJECT_FIRE_EXPLOSION;
        entry.common.x = obj->trans.x_position;
        entry.common.y = obj->trans.y_position;
        entry.common.z = obj->trans.z_position;
        entry.rotationY = obj->trans.rotation.y_rotation;
        entry.rotationX = obj->trans.rotation.x_rotation;
        entry.type = 2;
        entry.smallFragments = 0;
        entry.directed = 1;
        entry.unk11 = 100;
        entry.owner = NULL;
        explosion = (BossObject *) objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
        if (explosion != NULL) {
            explosion->entry = NULL;
        }
        explosionAddBlast(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 160.0f, 80.0f, 0.5f,
                          100, NULL);
        amSndPlayXYZ(34, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        objFreeObject(obj);
    } else {
        bomb->timer -= updateRate;
        obj->trans.scale = (Sinf(sqrtf(bomb->timer * 1600.0f) * 600.0f) * 0.03f) + 0.2f;
        objAnimDframe(obj, 0.0167f, updateRate);
    }
}

void SlugBossMover(BossObject *obj, f32 updateRate) {
    Squaddie *squaddie;
    SlugBoss *boss;
    f32 blend;
    f32 x;
    f32 y;
    f32 z;
    s32 variation;

    squaddie = (Squaddie *) obj->data;
    boss = squaddie->boss;
    if (boss != NULL && (squaddie->lostParts & PART_BODY)) {
        if (boss->phase == BOSS_DEFEATED) {
            obj->velocity.x *= 0.4f;
            obj->velocity.z *= 0.4f;
            obj->velocity.y *= 0.4f;
            objMoveXYZ(obj, obj->velocity.x * updateRate, obj->velocity.y * updateRate,
                       obj->velocity.z * updateRate);
        } else if (boss->progress == 0) {
            if (boss->speed < 0x400) {
                boss->speed += 2;
            }
            variation = mathRnd(-50, 50);
            gSlugBossStep = mathRnd(-20, 20) + boss->speed + variation;
            if (boss->phase == BOSS_HEART) {
                if (squaddie->target->trans.x_position > -142.009552 &&
                    squaddie->target->trans.x_position < 130.524169 &&
                    (gSlugBossCharged || mathRnd(1, 4) == 1)) {
                    boss->target.x = squaddie->target->trans.x_position;
                    boss->target.y = 165.84201f;
                    boss->target.z = 1306.6984f;
                    TryToSetAnimByIndex(6, 8);
                    gSlugBossStep = 397;
                    gSlugBossCharged ^= 1;
                } else {
                    boss->target.x = mathRnd(-764, 626);
                    boss->target.y = mathRnd(79, 375);
                    boss->target.z = mathRnd(-239, 1150);
                }
            } else if (mathRnd(1, 6) == 1) {
                boss->target.x = -66.0501f;
                boss->target.y = 296.058f;
                boss->target.z = 806.8733f;
            } else {
                boss->target.x = mathRnd(-764, 626);
                boss->target.y = mathRnd(79, 375);
                boss->target.z = mathRnd(-239, 1150);
            }
            boss->start.x = obj->trans.x_position;
            boss->start.y = obj->trans.y_position;
            boss->start.z = obj->trans.z_position;
            boss->progress = gSlugBossStep * updateRate;
        } else {
            blend = (Cosf(boss->progress + 0x8000) + 1.0f) * 0.5f;
            x = boss->start.x + ((boss->target.x - boss->start.x) * blend);
            y = boss->start.y + ((boss->target.y - boss->start.y) * blend);
            z = boss->start.z + ((boss->target.z - boss->start.z) * blend);
            obj->velocity.x = (x - obj->trans.x_position) / updateRate;
            obj->velocity.y = (y - obj->trans.y_position) / updateRate;
            obj->velocity.z = (z - obj->trans.z_position) / updateRate;
            boss->progress = boss->progress + (gSlugBossStep * updateRate);
            if (boss->progress > 0x8000) {
                boss->progress = 0;
            }
            objMoveXYZ(obj, obj->velocity.x * updateRate, obj->velocity.y * updateRate,
                       obj->velocity.z * updateRate);
        }
    }
}
