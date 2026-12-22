// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathRnd rl_mathRnd
#define squadsGetChildPolyPosition rl_squadsGetChildPolyPosition
#define objTvTimes rl_objTvTimes
#define fxCpuTextureRequired rl_fxCpuTextureRequired
#define texDPTextureX rl_texDPTextureX
#define camPushModelMtx rl_camPushModelMtx
#define camPopModelMtx rl_camPopModelMtx
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define objFreeObject rl_objFreeObject
#define amSndPlay rl_amSndPlay
#define amSndSetVol rl_amSndSetVol
#define amSndStop rl_amSndStop
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objGetObjList rl_objGetObjList
#define squadsGetSquadronList rl_squadsGetSquadronList
#define damagecrateChangeHitsmin rl_damagecrateChangeHitsmin
#define damagecrateRepair rl_damagecrateRepair
#define explosionStart rl_explosionStart
#define objEnsureNotTargetted rl_objEnsureNotTargetted
#define iDeltaTime rl_iDeltaTime
#define CheckLineOfSight rl_CheckLineOfSight
#define TryToSetMission rl_TryToSetMission
#define ClearMissionFields rl_ClearMissionFields
#define UpdateOrSetAnim rl_UpdateOrSetAnim
#define objSetFlashPartColour rl_objSetFlashPartColour
#define objSetupObject rl_objSetupObject
#define CpuTexSpaceA rl_CpuTexSpaceA
#define CpuTexSpaceB rl_CpuTexSpaceB

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "audio.h"
#include "camera.h"
#include "math/math.h"
#include "objects.h"
#include "textures.h"

#define BEHAVIOR_DAMAGE_CRATE 91
#define OBJECT_LASER 219
#define OBJECT_FAT_BOB 324
#define OBJECT_SHOCKWAVE 714
#define OBJECT_DAMAGE_CRATE 716
#define OBJECT_FIREBALL 724

#define SOUND_FIREBALL 149
#define SOUND_SLAM 460
#define SOUND_BATS 483
#define SOUND_SHOCKWAVE 527

#define FIRE_TEXTURE_ID 2

#define MISSION_FIRE 5
#define SQUADRON_ACTIVE 3
#define FLASH_TIME 100

// Hit spheres of the boss. The matching bits in Squaddie.lostParts follow.
#define SPHERE_CHEST 15
#define SPHERE_LOWER_B 18
#define SPHERE_LOWER_A 20
#define SPHERE_UPPER_A 21
#define SPHERE_UPPER_B 22

#define PART_UPPER_A 0x2
#define PART_UPPER_B 0x4
#define PART_LOWER_A 0x8
#define PART_LOWER_B 0x10

#define BOB_UPPER 1
#define BOB_LOWER 2
#define BOB_LASERS 3
#define BOB_DEFEATED 4
#define BOB_BUSY 0x10

#define LASER_COUNT 8
#define TRAIL_LENGTH 41

#define SHOCKWAVE_POINTS 24
#define SHOCKWAVE_TRIANGLES 48
#define SHOCKWAVE_VERTICES 100

// Values of the point index beyond the boss's own polygons.
#define POINT_RIGHT_CORNER -1
#define POINT_LEFT_CORNER -2
#define POINT_RANDOM -3
#define POINT_RANDOM_9_16 -4
#define POINT_RANDOM_9_10 -5
#define POINT_RANDOM_13_14 -6
#define POINT_RANDOM_15_16 -7
#define POINT_PLAYER_TRAIL -8

typedef struct HitSphere {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ Vec3f position;
    /* 0x18 */ u8 pad18[0x14];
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
    /* 0x08 */ u8 pad8[4];
    /* 0x0C */ Vec3f position;
    /* 0x18 */ Vec3f centre;
    /* 0x24 */ u8 pad24[0xE];
    /* 0x32 */ s16 sphereCount;
    /* 0x34 */ u8 pad34[0xC];
    /* 0x40 */ HitSphere *spheres;
} HitState;

typedef struct BobTextures {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ TextureHeader **textures;
} BobTextures;

typedef struct BobObjectHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ BobTextures **unkAC;
} BobObjectHeader;

// Object layout shared by the boss, its targets and its lasers.
typedef struct BobObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x16];
    /* 0x2E */ s16 block;
    /* 0x30 */ u8 pad30[0xA];
    /* 0x3A */ s8 destroyed;
    /* 0x3C */ void *entry;
    /* 0x40 */ BobObjectHeader *header;
    /* 0x44 */ u8 pad44[4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[2];
    /* 0x4C */ HitState *hit;
    /* 0x50 */ u8 pad50[0x18];
    /* 0x68 */ void *data;
    /* 0x6C */ u8 pad6C[0x18];
    /* 0x84 */ s32 activeParts;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 length;
} BobObject;

typedef struct FatBob {
    /* 0x00 */ u8 firing;
    /* 0x01 */ u8 phase;
    /* 0x02 */ u8 step;
    /* 0x03 */ u8 timer;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ BobObject *lasers[LASER_COUNT];
    /* 0x28 */ s8 from[LASER_COUNT];
    /* 0x30 */ s8 to[LASER_COUNT];
} FatBob;

typedef struct LaserPath {
    s8 from;
    s8 to;
} LaserPath;

// Positions of the player over the last frames.
typedef struct TrailPoint {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ u8 time;
} TrailPoint;

typedef struct Squadron {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 columns;
    /* 0x02 */ u8 pad2[0x18];
    /* 0x1A */ u8 unk1A_4 : 4;
    /*      */ u8 unk1A_0 : 4;
    /* 0x1B */ u8 pad1B[0xF];
    /* 0x2A */ s16 damage;
    /* 0x2C */ u16 objectId;
    /* 0x2E */ s16 timer;
    /* 0x30 */ u8 state;
    /* 0x31 */ u8 pad31[0x27];
    /* 0x58 */ BobObject *leader;
    /* 0x5C */ u8 pad5C[7];
    /* 0x63 */ u8 unk63;
    /* 0x64 */ u8 pad64[0x20];
    /* 0x84 */ SoundMask *sound;
    /* 0x88 */ u8 pad88[9];
    /* 0x91 */ u8 reaction;
} Squadron;

typedef struct GalaxianBats {
    /* 0x00 */ u16 timer;
    /* 0x02 */ u16 attacking;
} GalaxianBats;

typedef struct Squaddie {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s16 yawOffset;
    /* 0x12 */ u8 pad12[6];
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 pad19;
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 pad1B[9];
    /* 0x24 */ BobObject *squad;
    /* 0x28 */ BobObject *next;
    /* 0x2C */ u8 pad2C[0xC];
    /* 0x38 */ Vec3f destination;
    /* 0x44 */ u8 pad44[6];
    /* 0x4A */ u8 unk4A;
    /* 0x4B */ u8 unk4B;
    /* 0x4C */ u8 pad4C[0xE];
    /* 0x5A */ u16 lostParts;
    /* 0x5C */ u8 pad5C[8];
    /* 0x64 */ BobObject *target;
    /* 0x68 */ u8 pad68[0x38];
    /* 0xA0 */ u16 hitParts;
    /* 0xA2 */ u16 hitParts2;
    /* 0xA4 */ u16 flashParts;
    /* 0xA6 */ s16 health;
    union {
        /* 0xA8 */ FatBob *bob;
        /* 0xA8 */ GalaxianBats bats;
    };
} Squaddie;

// Object that follows a laser, and its own data.
typedef struct LaserLink {
    /* 0x00 */ BobObject *beam;
} LaserLink;

typedef struct LaserBeam {
    /* 0x000 */ u8 pad0[0xA78];
    /* 0xA78 */ s16 length;
    /* 0xA7A */ s16 previousLength;
} LaserBeam;

typedef struct LaserEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x14 */ BobObject *owner;
} LaserEntry;

typedef struct FireballEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime;
    /* 0x0C */ s16 speedX;
    /* 0x0E */ s16 speedY;
    /* 0x10 */ s16 speedZ;
    /* 0x14 */ BobObject *owner;
} FireballEntry;

// Ring of points around the boss. Even vertices are the inner edge.
typedef struct ShockWave {
    /* 0x000 */ Triangle triangles[SHOCKWAVE_TRIANGLES];
    /* 0x300 */ Vertex vertices[SHOCKWAVE_VERTICES];
    /* 0x6E8 */ s32 unk6E8;
    /* 0x6EC */ s32 radius;
    /* 0x6F0 */ u8 pad6F0[8];
    /* 0x6F8 */ u8 buffer;
    /* 0x6F9 */ u8 hitPlayer;
} ShockWave;

// First image of the fire, 32 texels wide.
u8 gFireImage[896] = {
#include "jfg_pixels/fire.h"
};
LaserPath gLaserPaths0[] = {
    { 12, 11 }, { 9, 10 }, { -1, -4 }, { -1, -5 }, { 14, 13 }, { 15, 16 }, { -2, -6 }, { -2, -7 },
};
LaserPath gLaserPaths1[] = {
    { 12, 11 }, { 9, 10 }, { 14, 13 }, { 15, 16 },
};
LaserPath gLaserPaths2[] = {
    { 10, 18 }, { 12, 18 }, { 18, -8 }, { 16, 18 }, { 14, 18 },
};
LaserPath *gLaserPaths[] = { gLaserPaths0, gLaserPaths1, gLaserPaths2 };
u8 gLaserPathCounts[] = { 8, 4, 5 };
SoundHandle gShockWaveSound = NULL;

TrailPoint gPlayerTrail[TRAIL_LENGTH];
s32 gPlayerTrailIndex;
s32 gCratesRepaired;
FatBob gFatBob;
Squadron *gBatsA;
Squadron *gBatsB;
BobObject *gBatsObjectA;
BobObject *gBatsObjectB;
BobObject *gCrateA;
BobObject *gCrateB;
s32 gBatsHarmless;
s32 gBobSide;
TextureHeader *gFireTexture;

extern s32 iDeltaTime;
extern u8 *CpuTexSpaceA[];
extern u8 *CpuTexSpaceB[];

void squadsGetChildPolyPosition(s32 index, f32 *x, f32 *y, f32 *z);
void fxCpuTextureRequired(s32 id, TextureHeader *texture);
BobObject *squadsGetClosestPlayer(void);
void objFreeObject(BobObject *obj);
void amSndSetVol(u16 index, ALSoundState *handle, u8 volume);
BobObject **squadsGetSquadronList(s32 *count);
void damagecrateChangeHitsmin(s32 objectId, s16 hits);
void damagecrateRepair(BobObject *obj);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void objEnsureNotTargetted(BobObject *obj);
s32 CheckLineOfSight(BobObject *obj);
s32 TryToSetMission(s32 owner, s32 mission, u8 arg2, u8 arg3, u8 arg4);
void ClearMissionFields(s32 owner, s32 delay);
s32 UpdateOrSetAnim(s32 owner, f32 speed, s32 state);
void objSetFlashPartColour(u8 red, u8 green, u8 blue, u8 timer);

// Where the player was the given time ago.
void fatBobGetPlayerTrailPosition(s32 time, f32 *x, f32 *y, f32 *z) {
    s32 i;

    i = gPlayerTrailIndex;
    while (time > 0) {
        i--;
        if (i < 0) {
            i = TRAIL_LENGTH - 1;
        }
        if (i == gPlayerTrailIndex) {
            break;
        }
        time -= gPlayerTrail[i].time;
    }
    *x = gPlayerTrail[i].position.x;
    *y = gPlayerTrail[i].position.y;
    *z = gPlayerTrail[i].position.z;
}

void fatBobGetLaserPoint(BobObject *obj, s32 point, f32 *x, f32 *y, f32 *z) {
    static s32 lastPoint = 0;
    s32 random;

    switch (point) {
        case POINT_RIGHT_CORNER:
            *x = obj->trans.x_position + 332.0f;
            *y = obj->trans.y_position + 183.0f;
            *z = obj->trans.z_position - 388.0f;
            break;
        case POINT_LEFT_CORNER:
            *x = obj->trans.x_position - 332.0f;
            *y = obj->trans.y_position + 183.0f;
            *z = obj->trans.z_position - 388.0f;
            break;
        case POINT_RANDOM:
            do {
                point = mathRnd(9, 16);
            } while (point == lastPoint);
            lastPoint = point;
            squadsGetChildPolyPosition(point, x, y, z);
            break;
        case POINT_RANDOM_9_16:
            squadsGetChildPolyPosition(mathRnd(11, 12), x, y, z);
            break;
        case POINT_RANDOM_13_14:
            squadsGetChildPolyPosition(mathRnd(13, 14), x, y, z);
            break;
        case POINT_RANDOM_9_10:
            squadsGetChildPolyPosition(mathRnd(9, 10), x, y, z);
            break;
        case POINT_RANDOM_15_16:
            squadsGetChildPolyPosition(mathRnd(15, 16), x, y, z);
            break;
        case POINT_PLAYER_TRAIL:
            fatBobGetPlayerTrailPosition(objTvTimes(40), x, y, z);
            break;
        default:
            squadsGetChildPolyPosition(point, x, y, z);
            break;
    }
}

void FatBobDrawShockWave(Gfx **dList, Mtx **mtx, BobObject *obj) {
    ShockWave *wave;
    Gfx *gfx;
    Mtx *m;
    s32 first;

    wave = (ShockWave *) obj->data;
    gfx = *dList;
    m = *mtx;
    fxCpuTextureRequired(FIRE_TEXTURE_ID, gFireTexture);
    texDPTextureX(&gfx, gFireTexture, 0x20E, 0);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 0, 255);
    gDPSetEnvColor(gfx++, 229, 0, 0, 0);
    camPushModelMtx(&gfx, &m, &obj->trans, 1.0f, 0.0f);
    gDPPipeSync(gfx++);
    first = wave->buffer * 48;
    gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(&wave->vertices[first]), 24, 0);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&wave->triangles[0]), 12, TRIN_ENABLE_TEXTURE);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&wave->triangles[12]), 10, TRIN_ENABLE_TEXTURE);
    gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(&wave->vertices[first + 22]), 24, 0);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&wave->triangles[22]), 12, TRIN_ENABLE_TEXTURE);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&wave->triangles[34]), 10, TRIN_ENABLE_TEXTURE);
    gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(&wave->vertices[first + 44]), 6, 0);
    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(&wave->triangles[44]), 4, TRIN_ENABLE_TEXTURE);
    camPopModelMtx(&gfx);
    gDPPipeSync(gfx++);
    gDPSetEnvColor(gfx++, 255, 255, 255, 255);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    *dList = gfx;
    *mtx = m;
}

void FatBobShockWaveInit(BobObject *obj, LevelObjectEntryCommon *entry) {
    ShockWave *wave;
    Vertex *vtx;
    Triangle *tri;
    s32 i;
    s32 vertex;
    s16 u0;
    s16 u1;
    s16 v;
    s16 temp;
    s16 width;

    wave = (ShockWave *) obj->data;
    vtx = wave->vertices;
    i = SHOCKWAVE_VERTICES;
    while (i--) {
        vtx->x = 0;
        vtx->y = 0;
        vtx->z = 0;
        vtx->r = 255;
        vtx->g = 255;
        vtx->b = 255;
        vtx->a = 255;
        vtx++;
    }
    gFireTexture->flags &= ~0x100;
    wave->hitPlayer = FALSE;
    fxCpuTextureRequired(FIRE_TEXTURE_ID, gFireTexture);
    width = (gFireTexture->width - 1) << 5;
    v = (gFireTexture->height - 1) << 5;
    u0 = 0;
    u1 = width;
    vertex = 0;
    tri = wave->triangles;
    for (i = 0; i < SHOCKWAVE_TRIANGLES; i += 2) {
        tri->vi0 = vertex % SHOCKWAVE_POINTS;
        tri->vi1 = (vertex + 3) % SHOCKWAVE_POINTS;
        tri->vi2 = (vertex + 1) % SHOCKWAVE_POINTS;
        tri->uv0.u = u0;
        tri->uv0.v = 0;
        tri->uv1.u = u1;
        tri->uv1.v = v;
        tri->uv2.u = u0;
        tri->uv2.v = v;
        tri->flags = BACKFACE_DRAW;
        tri++;
        tri->vi0 = vertex % SHOCKWAVE_POINTS;
        tri->vi1 = (vertex + 2) % SHOCKWAVE_POINTS;
        tri->vi2 = (vertex + 3) % SHOCKWAVE_POINTS;
        tri->uv0.u = u0;
        tri->uv0.v = 0;
        tri->uv1.u = u1;
        tri->uv1.v = 0;
        tri->uv2.u = u1;
        tri->uv2.v = v;
        tri->flags = BACKFACE_DRAW;
        tri++;
        temp = u0;
        u0 = u1;
        u1 = temp;
        vertex += 2;
        if (vertex > 20) {
            vertex = 0;
        }
    }
}

void FatBobShockWaveControl(BobObject *obj, s32 updateRate) {
    ShockWave *wave;
    Vertex *inner;
    Vertex *outer;
    BobObject *player;
    s32 angle;
    f32 dx;
    f32 dz;
    f32 distance;
    s32 volume;

    wave = (ShockWave *) obj->data;
    inner = &wave->vertices[wave->buffer * 48];
    outer = inner + 1;
    player = squadsGetClosestPlayer();
    for (angle = 0; angle != 0xAAA * 25; angle += 0xAAA) {
        outer->x = Sinf((s16) angle) * (wave->radius + 10);
        outer->z = Cosf((s16) angle) * (wave->radius + 10);
        inner->x = Sinf((s16) angle) * (wave->radius - 10);
        inner->z = Cosf((s16) angle) * (wave->radius - 10);
        outer->y = 0;
        inner->y = 50;
        outer += 2;
        inner += 2;
    }
    if (!wave->hitPlayer) {
        dx = player->trans.x_position - obj->trans.x_position;
        dz = player->trans.z_position - obj->trans.z_position;
        distance = sqrtf((dx * dx) + (dz * dz)) - wave->radius;
        if (distance < 0.0f) {
            distance = -distance;
        }
        if (distance < 30.0f && player->trans.y_position - obj->trans.y_position < 50.0f) {
            player->hit->damage -= 0x500;
            wave->hitPlayer = TRUE;
        }
    }
    wave->buffer ^= 1;
    wave->radius += updateRate * 5;
    if (wave->radius > 1300) {
        objFreeObject(obj);
    }
    if (wave->radius > 433 && wave->radius <= 472 && gShockWaveSound == NULL) {
        amSndPlay(SOUND_SHOCKWAVE, &gShockWaveSound);
    }
    if (gShockWaveSound != NULL) {
        volume = ((wave->radius * 80) / 1300) + 47;
        if (volume > 127) {
            volume = 127;
        }
        if (volume < 0) {
            volume = 47;
        }
        amSndSetVol(SOUND_SHOCKWAVE, gShockWaveSound, volume);
    }
}

void BTSBFatBob(BobObject *obj) {
    Squaddie *squaddie;
    BobObject *squad;
    Squadron *squadron;
    BobObject *player;
    BobObject **objects;
    BobObject **squads;
    FatBob *bob;
    LaserPath *path;
    s32 i;
    s32 half;
    s32 count;
    s32 first;
    s32 last;
    BobObject *laser;
    BobObject *beam;
    LaserBeam *beamData;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 hitX;
    f32 hitY;
    f32 hitZ;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 flat;
    f32 length;
    HitSphere *sphere;
    BobObject *other;
    s32 anim;

    squaddie = (Squaddie *) obj->data;
    squad = squaddie->squad;
    squadron = (Squadron *) squad->data;
    player = squadsGetClosestPlayer();
    bob = squaddie->bob;
    if (bob == NULL) {
        objects = (BobObject **) objGetObjList(&first, &last);
        squads = squadsGetSquadronList(&i);
        bob = squaddie->bob = &gFatBob;
        bob->phase = BOB_UPPER;
        bob->step = 0;
        gBatsHarmless = FALSE;
        gFireTexture = obj->header->unkAC[0]->textures[0];
        while (i--) {
            if (gBatsB != NULL) {
                gBatsA = (Squadron *) squads[i]->data;
                if (gBatsA->objectId != OBJECT_FAT_BOB) {
                    gBatsObjectA = squads[i];
                    gBatsA->unk1A_4 = 3;
                    gBatsA->columns = 5;
                    gBatsA->state = 7;
                    break;
                }
            } else {
                gBatsB = (Squadron *) squads[i]->data;
                if (gBatsB->objectId != OBJECT_FAT_BOB) {
                    gBatsObjectB = squads[i];
                    gBatsB->unk1A_4 = 3;
                    gBatsB->columns = 5;
                    gBatsB->state = 7;
                }
            }
        }
        for (i = first; i < last; i++) {
            other = objects[i];
            if (other->behaviorId == BEHAVIOR_DAMAGE_CRATE) {
                if (gCrateA != NULL) {
                    gCrateB = other;
                    break;
                } else {
                    gCrateA = other;
                }
            }
        }
        damagecrateChangeHitsmin(OBJECT_DAMAGE_CRATE, 0x7FFF);
        gCratesRepaired = FALSE;
        i = obj->hit->sphereCount;
        while (i--) {
            sphere = &obj->hit->spheres[i];
            sphere->flashTimer = 0;
            sphere->disabled = TRUE;
        }
    }
    if ((bob->phase & 0xF) < BOB_LASERS) {
        obj->hit->damage = squadron->damage;
    }
    if (!gCratesRepaired) {
        damagecrateRepair(gCrateA);
        damagecrateRepair(gCrateB);
    }
    if (bob->timer != 0) {
        bob->timer--;
        if (bob->timer == 0) {
            obj->activeParts &= ~0x30;
        }
    }
    if (bob->lasers[0] != NULL) {
        for (i = 0; i < LASER_COUNT; i++) {
            laser = bob->lasers[i];
            beam = ((LaserLink *) laser->data)->beam;
            beamData = (LaserBeam *) beam->data;
            laser->trans.x_position = 0.0f;
            laser->trans.y_position = -1000.0f;
            laser->trans.z_position = 0.0f;
            laser->length = 0;
            laser->trans.flags |= 0x400;
            beamData->length = 0;
            beamData->previousLength = 0;
        }
    }
    if (bob->firing) {
        i = gLaserPathCounts[bob->step];
        half = i >> 1;
        path = gLaserPaths[bob->step];
        if (gCrateA->destroyed) {
            i -= half;
        }
        if (gCrateB->destroyed) {
            path += half;
            i -= half;
        }
        count = i;
        while (i--) {
            bob->from[i] = path->from;
            bob->to[i] = path->to;
            path++;
        }
        i = count;
        while (i--) {
            fatBobGetLaserPoint(obj, bob->from[i], &x1, &y1, &z1);
            fatBobGetLaserPoint(obj, bob->to[i], &x2, &y2, &z2);
            if (bob->to[i] == POINT_PLAYER_TRAIL) {
                hitX = x2;
                hitY = y2;
                hitZ = z2;
            }
            laser = bob->lasers[i];
            beam = ((LaserLink *) laser->data)->beam;
            beamData = (LaserBeam *) beam->data;
            beam->trans.x_position = x1;
            beam->trans.y_position = y1;
            beam->trans.z_position = z1;
            dx = x2 - x1;
            dy = y2 - y1;
            dz = z2 - z1;
            flat = (dx * dx) + (dz * dz);
            length = sqrtf((dy * dy) + flat);
            flat = sqrtf(flat);
            beam->trans.rotation.y_rotation = 0x4000 - Arctanf(dz, dx);
            beam->trans.rotation.x_rotation = Arctanf(flat, dy) + 0x4000;
            anim = length;
            beamData->length = anim;
            beamData->previousLength = anim;
            beam->block = player->block;
            laser->length = anim;
            laser->trans.flags &= ~0x400;
        }
        if (bob->step == 2) {
            bob->firing = FALSE;
            bob->phase += BOB_BUSY;
            explosionStart(16, hitX, hitY, hitZ, 100, NULL);
        }
    }
    if (gBatsA->state != 7 && gBatsA->state != 10) {
        gBatsObjectA->trans.x_position = obj->hit->spheres[SPHERE_UPPER_A].position.x;
        gBatsObjectA->trans.y_position = obj->hit->spheres[SPHERE_UPPER_A].position.y;
        gBatsObjectA->trans.z_position = obj->hit->spheres[SPHERE_UPPER_A].position.z;
    }
    if (gBatsB->state != 7 && gBatsB->state != 10) {
        gBatsObjectB->trans.x_position = obj->hit->spheres[SPHERE_UPPER_B].position.x;
        gBatsObjectB->trans.y_position = obj->hit->spheres[SPHERE_UPPER_B].position.y;
        gBatsObjectB->trans.z_position = obj->hit->spheres[SPHERE_UPPER_B].position.z;
    }
    gBatsA->reaction = 3;
    gBatsB->reaction = 3;
    squaddie->target = player;
    squaddie->yawOffset = Arctanf(obj->trans.x_position - player->trans.x_position,
                                  obj->trans.z_position - player->trans.z_position) -
                          obj->trans.rotation.y_rotation;
    switch (bob->phase & 0xF) {
        case BOB_UPPER:
            if (!(squaddie->lostParts & PART_UPPER_A) && obj->hit->spheres[SPHERE_UPPER_A].damageTaken > 0x700) {
                squaddie->hitParts |= PART_UPPER_A;
                obj->hit->spheres[SPHERE_UPPER_A].destroyed = TRUE;
                objEnsureNotTargetted(obj);
                if (gBatsA->state == 1) {
                    gBatsA->columns = gBatsA->unk63;
                    gBatsA->state = 3;
                    gBatsA->unk1A_4 = 4;
                } else {
                    gBatsA->state = 10;
                }
            }
            if (!(squaddie->lostParts & PART_UPPER_B) && obj->hit->spheres[SPHERE_UPPER_B].damageTaken > 0x700) {
                squaddie->hitParts |= PART_UPPER_B;
                obj->hit->spheres[SPHERE_UPPER_B].destroyed = TRUE;
                objEnsureNotTargetted(obj);
                if (gBatsB->state == 1) {
                    gBatsB->columns = gBatsB->unk63;
                    gBatsB->state = 3;
                    gBatsB->unk1A_4 = 4;
                } else {
                    gBatsB->state = 10;
                }
            }
            break;
        case BOB_LOWER:
            if (!(squaddie->lostParts & PART_LOWER_A) && obj->hit->spheres[SPHERE_LOWER_A].damageTaken > 0x700) {
                squaddie->hitParts |= PART_LOWER_A;
                obj->hit->spheres[SPHERE_LOWER_A].destroyed = TRUE;
                objEnsureNotTargetted(obj);
            }
            if (!(squaddie->lostParts & PART_LOWER_B) && obj->hit->spheres[SPHERE_LOWER_B].damageTaken > 0x700) {
                squaddie->hitParts |= PART_LOWER_B;
                obj->hit->spheres[SPHERE_LOWER_B].destroyed = TRUE;
                objEnsureNotTargetted(obj);
            }
            break;
        case BOB_LASERS:
            break;
    }
    if ((obj->activeParts & 1) && (squaddie->lostParts & PART_LOWER_B)) {
        obj->activeParts &= ~1;
    }
    if ((obj->activeParts & 2) && (squaddie->lostParts & PART_LOWER_A)) {
        obj->activeParts &= ~2;
    }
    if ((obj->activeParts & 4) && (squaddie->lostParts & PART_UPPER_A)) {
        obj->activeParts &= ~4;
    }
    if ((obj->activeParts & 8) && (squaddie->lostParts & PART_UPPER_B)) {
        obj->activeParts &= ~8;
    }
    gPlayerTrail[gPlayerTrailIndex].position.x = player->hit->position.x;
    gPlayerTrail[gPlayerTrailIndex].position.y = player->hit->position.y;
    gPlayerTrail[gPlayerTrailIndex].position.z = player->hit->position.z;
    gPlayerTrail[gPlayerTrailIndex].time = iDeltaTime;
    gPlayerTrailIndex++;
    if (gPlayerTrailIndex >= TRAIL_LENGTH) {
        gPlayerTrailIndex = 0;
    }
    if (squadron->state == SQUADRON_ACTIVE && squaddie->unk4A == 0 && squaddie->mission != MISSION_FIRE &&
        CheckLineOfSight(obj) && TryToSetMission(16, MISSION_FIRE, 0, 0, 0)) {
        if (bob->phase == BOB_DEFEATED ||
            (gCrateA->destroyed && gCrateB->destroyed && bob->phase == BOB_LASERS)) {
            bob->phase += BOB_BUSY;
        }
        switch (bob->phase) {
            case BOB_UPPER:
                anim = 5;
                break;
            case BOB_LOWER:
                anim = 6;
                break;
            case BOB_LASERS:
                anim = 7;
                break;
            default:
                anim = 34;
                break;
        }
        UpdateOrSetAnim(6, 1.0f, anim);
    }
}

void FatBobPhaseChange(BobObject *obj, s32 event) {
    Squaddie *squaddie;
    FatBob *bob;
    BobObject *player;
    FireballEntry fireball;
    BobObject *newObj;
    HitSphere *sphere;
    s32 unused;
    f32 x;
    f32 y;
    f32 z;
    LevelObjectEntryCommon entry;
    BobObject *shockWave;
    f32 pointX;
    f32 pointY;
    f32 pointZ;
    LaserEntry laser;
    s32 i;

    squaddie = (Squaddie *) obj->data;
    bob = squaddie->bob;
    player = squadsGetClosestPlayer();
    switch (event) {
        case 3:
            if (gBobSide) {
                if (squaddie->lostParts & PART_UPPER_A) {
                    gBobSide = 0;
                }
            } else {
                if (squaddie->lostParts & PART_UPPER_B) {
                    gBobSide = 1;
                }
            }
            if (gBobSide) {
                obj->activeParts |= 4;
                obj->hit->spheres[SPHERE_UPPER_A].disabled = FALSE;
                obj->hit->spheres[SPHERE_UPPER_A].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 2;
            } else {
                obj->activeParts |= 8;
                obj->hit->spheres[SPHERE_UPPER_B].disabled = FALSE;
                obj->hit->spheres[SPHERE_UPPER_B].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 4;
            }
            objSetFlashPartColour(255, 255, 255, 1);
            gBatsHarmless = TRUE;
            break;
        case 4:
            gBatsHarmless = FALSE;
            if (gBobSide) {
                if (gBatsA->state != 10) {
                    gBatsA->state = 0;
                    gBatsA->unk63 = 0;
                    gBatsA->count = 0;
                    gBatsA->reaction = 3;
                }
            } else {
                if (gBatsB->state != 10) {
                    gBatsB->state = 0;
                    gBatsB->unk63 = 0;
                    gBatsB->count = 0;
                    gBatsB->reaction = 3;
                }
            }
            break;
        case 5:
            obj->activeParts = 0;
            obj->hit->spheres[SPHERE_UPPER_A].disabled = TRUE;
            obj->hit->spheres[SPHERE_UPPER_A].flashTimer = 0;
            obj->hit->spheres[SPHERE_UPPER_B].disabled = TRUE;
            obj->hit->spheres[SPHERE_UPPER_B].flashTimer = 0;
            bob->phase += BOB_BUSY;
            break;
        case 1:
            if (gBobSide) {
                if (squaddie->lostParts & PART_LOWER_A) {
                    gBobSide = 0;
                }
            } else {
                if (squaddie->lostParts & PART_LOWER_B) {
                    gBobSide = 1;
                }
            }
            if (gBobSide) {
                obj->activeParts |= 2;
                obj->hit->spheres[SPHERE_LOWER_A].disabled = FALSE;
                obj->hit->spheres[SPHERE_LOWER_A].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 0x20;
            } else {
                obj->activeParts |= 1;
                obj->hit->spheres[SPHERE_LOWER_B].disabled = FALSE;
                obj->hit->spheres[SPHERE_LOWER_B].flashTimer = FLASH_TIME;
                squaddie->flashParts |= 0x10;
            }
            objSetFlashPartColour(255, 255, 255, 1);
            break;
        case 2:
            bob->phase += BOB_BUSY;
            obj->activeParts = 0;
            if (gBobSide) {
                if (squaddie->lostParts & PART_LOWER_A) {
                    break;
                }
                obj->hit->spheres[SPHERE_LOWER_A].disabled = TRUE;
                obj->hit->spheres[SPHERE_LOWER_A].flashTimer = 0;
                x = obj->hit->spheres[SPHERE_LOWER_A].position.x;
                y = obj->hit->spheres[SPHERE_LOWER_A].position.y;
                z = obj->hit->spheres[SPHERE_LOWER_A].position.z;
            } else {
                if (squaddie->lostParts & PART_LOWER_B) {
                    break;
                }
                obj->hit->spheres[SPHERE_LOWER_B].disabled = TRUE;
                obj->hit->spheres[SPHERE_LOWER_B].flashTimer = 0;
                x = obj->hit->spheres[SPHERE_LOWER_B].position.x;
                y = obj->hit->spheres[SPHERE_LOWER_B].position.y;
                z = obj->hit->spheres[SPHERE_LOWER_B].position.z;
            }
            fireball.common.objectID = OBJECT_FIREBALL;
            fireball.common.size = sizeof(FireballEntry);
            fireball.common.flags = 0;
            fireball.common.x = x;
            fireball.common.y = y;
            fireball.common.z = z;
            fireball.speedX = (player->trans.x_position - x) / 10.0f;
            fireball.speedY = (player->trans.y_position - y) / 10.0f;
            fireball.speedZ = (player->trans.z_position - z) / 10.0f;
            fireball.damage = 0;
            fireball.lifetime = 100;
            fireball.owner = obj;
            amSndPlayXYZ(SOUND_FIREBALL, fireball.common.x, fireball.common.y, fireball.common.z, 4, NULL);
            newObj = (BobObject *) objSetupObject(&fireball.common, OBJECT_SPAWN_UNK01);
            if (newObj != NULL) {
                newObj->entry = NULL;
            }
            break;
        case 6:
            if (obj->hit->spheres[SPHERE_CHEST].disabled) {
                i = obj->hit->sphereCount;
                while (i--) {
                    sphere = &obj->hit->spheres[i];
                    if (!sphere->destroyed) {
                        sphere->flashTimer = FLASH_TIME;
                        sphere->disabled = FALSE;
                    }
                }
                squaddie->flashParts = 0xFFFF;
                objSetFlashPartColour(255, 255, 255, 11);
            }
            damagecrateChangeHitsmin(OBJECT_DAMAGE_CRATE, 1);
            gCratesRepaired = TRUE;
            if (!gCrateA->destroyed || !gCrateB->destroyed) {
                bob->firing = TRUE;
                bob->step = 0;
            } else {
                ClearMissionFields(1, 0);
                squaddie->unk4B = 0;
                bob->phase += BOB_BUSY;
            }
            break;
        case 7:
            bob->step = 1;
            break;
        case 8:
            bob->step = 2;
            break;
        case 9:
            break;
        case 10:
            entry.objectID = OBJECT_SHOCKWAVE;
            entry.size = sizeof(LevelObjectEntryCommon);
            squadsGetChildPolyPosition(14, &pointX, &pointY, &pointZ);
            entry.x = pointX;
            entry.y = obj->trans.y_position;
            entry.z = pointZ;
            newObj = (BobObject *) objSetupObject(&entry, OBJECT_SPAWN_UNK01);
            if (newObj != NULL) {
                newObj->entry = NULL;
            }
            squadsGetChildPolyPosition(12, &pointX, &pointY, &pointZ);
            entry.x = pointX;
            entry.y = obj->trans.y_position;
            entry.z = pointZ;
            newObj = (BobObject *) objSetupObject(&entry, OBJECT_SPAWN_UNK01);
            if (newObj != NULL) {
                newObj->entry = NULL;
            }
            amSndPlay(SOUND_SLAM, NULL);
            obj->activeParts |= 0x30;
            bob->timer = 2;
            bob->phase &= 0xF;
            gBobSide ^= 1;
            switch (bob->phase) {
                case BOB_UPPER:
                    if ((squaddie->lostParts & (PART_UPPER_A | PART_UPPER_B)) == (PART_UPPER_A | PART_UPPER_B)) {
                        bob->phase = BOB_LOWER;
                    }
                    break;
                case BOB_LOWER:
                    if ((squaddie->lostParts & (PART_LOWER_A | PART_LOWER_B)) == (PART_LOWER_A | PART_LOWER_B)) {
                        bob->phase = BOB_LASERS;
                        laser.common.objectID = OBJECT_LASER;
                        laser.common.size = sizeof(LaserEntry);
                        laser.common.x = 0;
                        laser.common.y = 0;
                        laser.common.z = 0;
                        laser.unkA = 0;
                        laser.unkC = 0;
                        laser.unkE = 0;
                        laser.unk10 = 40;
                        laser.unk11 = 2;
                        laser.owner = obj;
                        i = LASER_COUNT;
                        while (i--) {
                            bob->lasers[i] = (BobObject *) objSetupObject(&laser.common, OBJECT_SPAWN_UNK01);
                            bob->lasers[i]->length = 100;
                        }
                    }
                    break;
                case BOB_LASERS:
                    if (gCrateA->destroyed && gCrateB->destroyed) {
                        bob->phase = BOB_DEFEATED;
                    }
                    break;
            }
            break;
    }
}

void GalaxianBatsMover(BobObject *obj) {
    Squaddie *squaddie;
    BobObject *target;
    GalaxianBats *bats;

    squaddie = (Squaddie *) obj->data;
    bats = &squaddie->bats;
    target = squaddie->target;
    if (gBatsHarmless) {
        obj->hit->damage = -0x400;
    }
    bats->timer += iDeltaTime;
#ifdef VERSION_pal
    if (bats->timer > 150) {
#else
    if (bats->timer > 180) {
#endif
        bats->attacking = TRUE;
    }
    if (squaddie->unk18 || bats->attacking) {
        obj->hit->damage = -0x400;
        return;
    }
    squaddie->destination.x = target->hit->centre.x;
    squaddie->destination.y = target->hit->centre.y;
    squaddie->destination.z = target->hit->centre.z;
}

void GalaxianBatsSoundsHandler(Squadron *squadron) {
    BobObject *bat;
    BobObject *chosen;
    Squaddie *squaddie;
    s32 i;
    s32 index;

    if (squadron->sound == NULL && mathRnd(0, 100) > 95) {
        bat = squadron->leader;
        chosen = bat;
        index = mathRnd(0, squadron->count);
        i = 0;
        while (bat != NULL) {
            if (i == index) {
                chosen = bat;
            }
            squaddie = (Squaddie *) bat->data;
            i++;
            bat = squaddie->next;
        }
        if (chosen != NULL) {
            squaddie = (Squaddie *) chosen->data;
            if (squaddie->health > 0) {
                amSndPlayXYZ(SOUND_BATS, chosen->trans.x_position, chosen->trans.y_position,
                             chosen->trans.z_position, 4, &squadron->sound);
            }
        }
    }
}

void GenerateFireTexture(s32 index, TextureHeader *tex, s32 init) {
    static u8 bufferIndex = 0;
    static s32 reset = TRUE;
    s32 i;
    s32 j;
    s32 width;
    s32 height;
    u8 *above;
    u8 *src;
    s16 alpha;
    s16 intensity;
    u8 *dst;
    u16 *pixels;
    u16 *row;
    u8 *buffer;
    s16 value;
    s16 scale;

    height = tex->height;
    width = tex->width;
    if (bufferIndex) {
        buffer = CpuTexSpaceA[index];
    } else {
        buffer = CpuTexSpaceB[index];
    }

    // Seed the bottom row.
    dst = buffer + ((height - 1) * width);
    i = width;
    while (i--) {
        *dst++ = mathRnd(0, 255);
    }

    // Blur upwards into the other buffer. The edges wrap around.
    above = buffer;
    bufferIndex ^= 1;
    if (bufferIndex) {
        buffer = CpuTexSpaceA[index];
    } else {
        buffer = CpuTexSpaceB[index];
    }
    dst = buffer;
    src = above;
    i = height - 1;
    while (i--) {
        *dst++ = (src[0] + (src + width)[width - 1] + (src + width)[1] + (src + width)[0]) >> 2;
        src++;
        j = width - 2;
        while (j--) {
            *dst++ = (src[0] + (src + width)[-1] + (src + width)[1] + (src + width)[0]) >> 2;
            src++;
        }
        *dst++ = (src[0] + (src + width)[-1] + src[1] + (src + width)[0]) >> 2;
        src++;
    }

    // Cool down.
    dst = buffer;
    i = height * width;
    while (i--) {
        scale = *dst - 3;
        if (scale < 0) {
            scale = 0;
        }
        *dst++ = scale;
    }

    if (reset) {
        src = gFireImage;
        dst = buffer;
        i = height * width;
        while (i--) {
            *dst++ = *src++;
        }
        reset = FALSE;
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

void _AutoExit00143(void) {
    if (gShockWaveSound != NULL) {
        amSndStop(gShockWaveSound);
    }
}
