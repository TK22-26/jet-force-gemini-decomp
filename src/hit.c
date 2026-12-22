#include "common.h"
#include "audio.h"
#include "hit.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "memory.h"
#include "menu.h"
#include "objects.h"
#include "track.h"

/* One collision sphere attached to a model vertex. Size: 0x34 bytes. */
typedef struct HitSphere {
    /* 0x00 */ s16 offsetX;
    /* 0x02 */ s16 offsetY;
    /* 0x04 */ s16 offsetZ;
    /* 0x06 */ s16 damage;
    /* 0x08 */ u8 pad8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u16 flags;
    /* 0x0C */ Vec3f pos;
    /* 0x18 */ Vec3f prevPos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 height;
    /* 0x2C */ s16 damageTaken;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ u32 reset : 1;
    /*      */ u32 unk30_30 : 1;
    /*      */ u32 unk30_29 : 1;
    /*      */ u32 unk30_0 : 29;
} HitSphere;

/* Whole object collision state, Object + 0x4C. Size: 0x44 bytes. */
typedef struct HitState {
    /* 0x00 */ s16 offsetX;
    /* 0x02 */ s16 offsetY;
    /* 0x04 */ s16 offsetZ;
    /* 0x06 */ s16 damage;
    /* 0x08 */ u32 unk8_31 : 1;
    /*      */ u32 unk8_30 : 1;
    /*      */ u32 unk8_29 : 1;
    /*      */ u32 unk8_28 : 1;
    /*      */ u32 weapon : 4;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u16 flags;
    /* 0x0C */ Vec3f pos;
    /* 0x18 */ Vec3f prevPos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 height;
    /* 0x2C */ s16 damageTaken;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ u8 shape;
    /* 0x31 */ s8 sphereHit;
    /* 0x32 */ s16 sphereCount;
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ HitSphere *spheres;
} HitState;

/* Model data that places each sphere. Size: 0xC bytes. */
typedef struct HitSphereInfo {
    /* 0x00 */ u16 vertex;
    /* 0x02 */ u8 pad2[6];
    /* 0x08 */ f32 radius;
} HitSphereInfo;

/* Faces that share a material. The next entry gives the end of the face range. Size: 0x10 bytes. */
typedef struct HitBatch {
    /* 0x00 */ u8 pad0[6];
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ s32 flags;
} HitBatch;

/* Indices into HitCollision.planes. The top bit of an edge plane means that its normal is inverted.
   Size: 0xE bytes. */
typedef struct HitFacet {
    /* 0x00 */ u16 basePlane;
    /* 0x02 */ u16 edgePlanes[3];
    /* 0x08 */ u8 pad8[6];
} HitFacet;

/* Collision data of a model, one entry for each face. */
typedef struct HitCollision {
    /* 0x00 */ HitFacet *facets;
    /* 0x04 */ s32 *masks;   /* see hitGetModCompareMask */
    /* 0x08 */ u8 *edgeBits; /* bits 0-2 are the edges to collide with, bits 3-5 are the ledges */
    /* 0x0C */ Vec4f *planes;
} HitCollision;

typedef struct HitModel {
    /* 0x00 */ u8 pad0[0x16];
    /* 0x16 */ s16 batchCount;
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ Triangle *triangles;
    /* 0x24 */ HitBatch *batches;
    /* 0x28 */ u8 pad28[7];
    /* 0x2F */ u8 sphereCount;
    /* 0x30 */ u8 pad30[0x8];
    /* 0x38 */ HitSphereInfo *spheres;
    /* 0x3C */ u8 pad3C[0x12];
    /* 0x4E */ s8 animated;
    /* 0x4F */ u8 pad4F[0x11];
    /* 0x60 */ HitCollision *collision;
} HitModel;

/* Model space bounds. Size: 0xC bytes. */
typedef struct HitModelBounds {
    /* 0x00 */ s16 minX;
    /* 0x02 */ s16 minY;
    /* 0x04 */ s16 minZ;
    /* 0x06 */ s16 maxX;
    /* 0x08 */ s16 maxY;
    /* 0x0A */ s16 maxZ;
} HitModelBounds;

typedef struct HitModelInstance {
    /* 0x00 */ HitModel *model;
    /* 0x04 */ Vertex *vertices;
    /* 0x08 */ u8 pad8[4];
    /* 0x0C */ HitCollision *collision; /* replaces the collision data of the model */
    /* 0x10 */ u8 pad10[0x60];
    /* 0x70 */ Vec3f *spherePositions;
    /* 0x74 */ u8 pad74[0x18];
    /* 0x8C */ HitModelBounds bounds;
} HitModelInstance;

/* Entry returned by hitVectorCheck. Size: 0x1C bytes. */
typedef struct HitResult {
    /* 0x00 */ Object *obj;
    /* 0x04 */ HitState *hit;
    /* 0x08 */ HitSphere *sphere;
    /* 0x0C */ f32 distance; /* squared, from the start of the vector */
    /* 0x10 */ Vec3f pos;
} HitResult;

/* LevelHeader counts used to size the collision buffers. Names are provisional. */
typedef struct LevelHitCounts {
    /* 0x00 */ u8 pad0[0xEE];
    /* 0xEE */ s16 polyCount;
    /* 0xF0 */ s16 edgeCount;
} LevelHitCounts;

/* Edge of a face in the polygon list. Size: 0x30 bytes. */
typedef struct HitEdge {
    /* 0x00 */ Vec3f start;
    /* 0x0C */ Vec3f end;
    /* 0x18 */ Vec3f dir;
    /* 0x24 */ f32 length;
    /* 0x28 */ Object *obj;
    /* 0x2C */ s16 batchIndex;
    /* 0x2E */ s16 unk2E;
} HitEdge;

/* Result of hitPolyPlaneTest and hitPolyEdgeTest. Size: 0x28 bytes. */
typedef struct HitIntersect {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ Vec3f edgeNormal;
    /* 0x1C */ f32 distanceSquared;
    /* 0x20 */ s32 batchFlags;
    /* 0x24 */ u8 surfaceType;
    /* 0x25 */ u8 hitFlags; /* 0x10 = floor, 0x20 = wall, 0x40 = ceiling */
    /* 0x26 */ s8 unk26;
    /* 0x27 */ s8 objectCount;
} HitIntersect;

/* Result of hitNearestIntersection. Size: 0x2C bytes. */
typedef struct HitNearestResult {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ Vec4f plane;
    /* 0x20 */ f32 distance;
    /* 0x24 */ s32 batchFlags;
    /* 0x28 */ s32 surfaceType;
} HitNearestResult;

/* Entry returned by hitGetHeights. Size: 0x14 bytes. */
typedef struct HitHeight {
    /* 0x00 */ f32 y;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ Object *obj;
} HitHeight;

/* Ledge found by hitGetLedgeCrossed. */
typedef struct HitLedge {
    /* 0x00 */ Vec3f start;
    /* 0x0C */ Vec3f end;
    /* 0x18 */ f32 position; /* 0 at start, 1 at end */
    /* 0x1C */ Vec4f *plane;
} HitLedge;

#define OBJ_HIT(obj) ((HitState *) (obj)->unk4C)
#define OBJ_MODELS(obj) ((HitModelInstance **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])

#define HIT_RESULT_COUNT 40

extern s32 D_801047E0_B1750;
extern Object **D_801047E4_B1754;
extern Object **D_801047E8_B1758;
extern Object **D_801047EC_B175C;
/* Polygon list. A positive entry of D_801047F4 is an object address without its top bit, and applies to the
   entries after it. Other entries are the address of a HitFacet. */
extern s32 D_801047F0_B1760; /* Number of entries */
extern s32 *D_801047F4_B1764;
extern s16 *D_801047F8_B1768; /* Batch index */
extern s16 *D_801047FC_B176C; /* Face index */
extern HitEdge *D_80104800_B1770;
extern s32 D_80104804_B1774; /* Number of edges in D_80104800 */
extern HitHeight D_80104C68_B1BD8[20];
extern HitHeight *D_80104DF8_B1D68[20];
extern HitResult D_80104808_B1778[HIT_RESULT_COUNT];

s32 hitVectorCheck(Object *obj, HitState *hit, s32 count, Object **objects, HitResult **results, Object *owner);
void hitFitPlayerVolume(Object *obj, HitState *hit);

/* Partial views of the per-behaviour state at Object + 0x68. */
typedef struct HitSquaddie {
    /* 0x00 */ u32 pad0_4 : 28;
    /*      */ s32 friendly : 1;
    /*      */ u32 pad0_0 : 3;
    /* 0x04 */ u8 pad4[0x20];
    /* 0x24 */ Object *leader;
    /* 0x28 */ u16 unk28;
    /* 0x2A */ u8 pad2A[0x2B];
    /* 0x55 */ u8 unk55;
    /* 0x56 */ u8 pad56[0xE];
    /* 0x64 */ Object *target;
    /* 0x68 */ u8 pad68[0x3E];
    /* 0xA6 */ s16 unkA6;
} HitSquaddie;

typedef struct HitElectric {
    /* 0x000 */ u8 pad0[0xA38];
    /* 0xA38 */ Object *owner;
    /* 0xA3C */ u8 padA3C[0xC];
    /* 0xA48 */ Vec3f end;
    /* 0xA54 */ u8 padA54[0x24];
    /* 0xA78 */ s16 active;
} HitElectric;

typedef struct HitBeam {
    /* 0x000 */ u8 pad0[0x6C4];
    /* 0x6C4 */ Object *owner;
    /* 0x6C8 */ Vec3f end;
} HitBeam;

typedef struct HitShot {
    /* 0x00 */ u8 pad0[0x5C];
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s8 stopped;
    /* 0x61 */ u8 pad61[0xF];
    /* 0x70 */ Object *owner;
    /* 0x74 */ u8 pad74[8];
    /* 0x7C */ s8 weapon;
} HitShot;

typedef struct HitPlayerState {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x11];
    /* 0x013 */ u8 knockback : 4;
    /*       */ u8 unk13_0 : 4;
    /* 0x014 */ u8 pad14[0x58];
    /* 0x06C */ f32 pushX;
    /* 0x070 */ f32 pushZ;
    /* 0x074 */ u8 pad74[0x50];
    /* 0x0C4 */ SoundHandle lockSound;
    /* 0x0C8 */ u8 padC8[0x81];
    /* 0x149 */ s8 pushTimer;
    /* 0x14A */ u8 pad14A[0x46];
    /* 0x190 */ u8 unk190;
    /* 0x191 */ u8 pad191[0x17];
    /* 0x1A8 */ Object *lockTargets[6];
    /* 0x1C0 */ u8 lockSpheres[6];
    /* 0x1C6 */ s16 aimYaw;
    /* 0x1C8 */ s16 aimPitch;
    /* 0x1CA */ u8 pad1CA[0x2F];
    /* 0x1F9 */ u8 unk1F9;
    /* 0x1FA */ u8 pad1FA[0x15A];
    /* 0x354 */ f32 slideX;
    /* 0x358 */ f32 unk358;
    /* 0x35C */ f32 slideZ;
    /* 0x360 */ u8 pad360[0x1AC];
    /* 0x50C */ Object *unk50C;
} HitPlayerState;

/* Floor contact on an object, in model space. Size: 0x1C bytes. */
typedef struct HitContact {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f velocity;
    /* 0x18 */ u8 surface;
    /* 0x19 */ u8 pad19[3];
} HitContact;

/* Object + 0x5C. The matrices are for the current and the previous transform. */
typedef struct HitObject5C {
    /* 0x000 */ Matrix worldToModel[2];
    /* 0x080 */ Matrix modelToWorld[2];
    /* 0x100 */ Vec3f min; /* world space bounds */
    /* 0x10C */ Vec3f max;
    /* 0x118 */ Vec3f pos;
    /* 0x124 */ s16 rotZ;
    /* 0x126 */ s16 rotX;
    /* 0x128 */ s16 rotY;
    /* 0x12A */ s8 touched;
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ s16 moved;
    /* 0x12E */ s16 saved;
    /* 0x130 */ s16 damage;
    /* 0x132 */ u8 contactCount;
    /* 0x133 */ u8 modelIndex;
    /* 0x134 */ HitContact *contacts;
} HitObject5C;

/* Fields of the object behaviorId 118, which counts hits by two teams. */
typedef struct HitCounter {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ u16 unk4;
    /* 0x06 */ u16 unk6;
    /* 0x08 */ s32 unk8;
} HitCounter;

typedef struct HitDebris {
    /* 0x00 */ u8 unk0_2 : 6;
    /*      */ u8 resting : 1;
    /*      */ u8 unk0_0 : 1;
} HitDebris;

/* Thrown shuriken, behaviorId 0x99. */
typedef struct HitShuriken {
    /* 0x00 */ Object *owner;
    /* 0x04 */ Object *target;
    /* 0x08 */ u8 pad8[0x7A];
    /* 0x82 */ u8 flags;
} HitShuriken;

/* State of behaviorId 2, which tracks its own current and previous position. */
typedef struct HitMover {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f prevPos;
} HitMover;

/* Squaddie type data returned by GetBaddyData. */
typedef struct HitBaddyData {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ u32 pad24_4 : 28;
    /*      */ s32 canDecapitate : 1;
    /*      */ u32 pad24_0 : 3;
} HitBaddyData;

/* Weapon fields of MultiCharacter. */
typedef struct HitCharacter {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ u16 ammo[16];
    /* 0x34 */ u16 maxAmmo[16];
    /* 0x54 */ u8 pad54[0x1C];
    /* 0x70 */ u8 weapon;
} HitCharacter;

/* Score fields of MultiPlayer. Size: 0xA0 bytes. */
typedef struct HitMultiPlayer {
    /* 0x00 */ u16 kills[4];
    /* 0x08 */ u16 deaths[4];
    /* 0x10 */ s16 score;
    /* 0x12 */ u8 playerCharacter;
    /* 0x13 */ s8 lives;
    /* 0x14 */ u8 pad14[0x8C];
} HitMultiPlayer;

/* Bounds of one track block. Size: 0xC bytes. */
typedef struct HitBlockDim {
    /* 0x00 */ s16 minX;
    /* 0x02 */ s16 minY;
    /* 0x04 */ s16 minZ;
    /* 0x06 */ s16 maxX;
    /* 0x08 */ s16 maxY;
    /* 0x0A */ s16 maxZ;
} HitBlockDim;

#define STATE(obj, type, offset) (*(type *) ((u8 *) (obj)->racer + (offset)))
#define OBJ_FIELD(obj, type, offset) (*(type *) ((u8 *) (obj) + (offset)))
#define OBJ_5C(obj) ((HitObject5C *) (obj)->unk5C)
#define OBJ_HIT_MODEL_INDEX(obj) (((s8 *) (obj)->segment.header)[0x71])

/* Per-player target marker state, four players each. */
#define OBJ_LOCK_TYPE(obj, player) ((obj)->pad8C[0x93 - 0x8C + (player)])
#define OBJ_LOCK_SPHERE(obj, player) ((obj)->pad8C[0x97 - 0x8C + (player)])
#define OBJ_LOCK_ACTIVE(obj, player) ((obj)->pad8C[0x9B - 0x8C + (player)])

s32 DoSquaddiesCollide(Object *obj, Object *other);
void squadsElectrocuteSquaddie(Object *obj);
void squadsPlayerShootsSquaddie(Object *obj, Object *player);
void bloodHitSpriteAdd(f32 x, f32 y, f32 z, s32 opacity, s32 type);
void rockstormHitCallBack(Object *target, Object *obj, HitResult *result);
void mizarHitCallBack(Object *target, Object *obj, HitResult *result);
void hitHandleObjectCollision(Object *obj, HitState *hit, Object *other, HitState *otherHit);
void hitMoveCollidedObject(Object *obj, HitState *hit, f32 prevX, f32 prevY, f32 prevZ, f32 x, f32 y, f32 z);
void mainIncreaseWeaponHits(s32 weapon);
void controlAlterMood(Object *player, s32 mood);
Object *objGetPlayerNo(s32 playerNo);
void matrix_XYZ_YPR_SCL(ObjectTransform *trans, Matrix dest);
void matrixTransposeVectorMultiply(Matrix m, Vec4f *in, Vec4f *out);
void hitBridgeMoveY(Object *obj, f32 *x, f32 *y, f32 *z);
s32 trackClip3D(f32 *x1, f32 *y1, f32 *z1, f32 *x2, f32 *y2, f32 *z2, Vec3f *min, Vec3f *max, f32 *tNear, f32 *tFar);
void hitUpdateModelMatrices(Object *obj, s32 force);
void hitUpdateModelBounds(Object *obj);
void hitTransformBox(Matrix m, f32 *min, f32 *max);
s32 hitGetModCompareMask(HitModelBounds *bounds, s32 minX, s32 minY, s32 minZ, s32 maxX, s32 maxY, s32 maxZ);

HitCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void controlGetGunBarrelPos(Object *obj, HitPlayerState *player, f32 *x, f32 *y, f32 *z);
void controlDecapitatePlayer(s32 arg0);
Object **objGetPlayerlist(s32 *count);
void objFreeObject(Object *obj);
s32 trackGetBlock(f32 x, f32 y, f32 z);
HitBlockDim *trackBlockDim(s32 block);
s32 trackCylinderIntersect(Vec3f *start, Vec3f *dir, Vec3f *base, Vec3f *axis, f32 radius, f32 *t0, f32 *t1);
s32 trackSphereIntersect(Vec3f *start, Vec3f *dir, Vec3f *center, f32 radius, f32 *t0, f32 *t1);
void explosionStart(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4, Object *owner);
void amDittyPlay(u8 seqID);
void sprintShipCollision(Object *obj, Object *other);
void squadsSaveTribal(Object *obj);
HitBaddyData *GetBaddyData(Object *obj);
void squadsDecapitateSquaddie(Object *obj, Object *shuriken);
void ShirukenBounce(Object *obj, HitShuriken *shuriken);
void instQueueMsg(HitPlayerState *player, s32 message);

#ifdef VERSION_kiosk
const char D_800AFDB0[] = "fragment killed squaddie\n";
#endif

void hitInit(void) {
    D_801047E4_B1754 = (Object **) mmAlloc(80 * sizeof(Object *), COLOUR_TAG_BLUE);
    D_801047E8_B1758 = (Object **) mmAlloc(256 * sizeof(Object *), COLOUR_TAG_BLUE);
    D_801047EC_B175C = (Object **) mmAlloc(256 * sizeof(Object *), COLOUR_TAG_BLUE);
}

void hitReset(void) {
    LevelHitCounts *level;

    D_801047E0_B1750 = 0;
    level = (LevelHitCounts *) levelGetLevel();
    D_80104800_B1770 = (HitEdge *) mmAlloc(level->edgeCount * sizeof(HitEdge), COLOUR_TAG_BLUE);
    D_801047F4_B1764 = (s32 *) mmAlloc(level->polyCount * sizeof(s32), COLOUR_TAG_BLUE);
    D_801047F8_B1768 = (s16 *) mmAlloc(level->polyCount * sizeof(s16), COLOUR_TAG_BLUE);
    D_801047FC_B176C = (s16 *) mmAlloc(level->polyCount * sizeof(s16), COLOUR_TAG_BLUE);
}

void hitFree(void) {
    mmFree(D_80104800_B1770);
    mmFree(D_801047F4_B1764);
    mmFree(D_801047F8_B1768);
    mmFree(D_801047FC_B176C);
}

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags) {
    Vec3f offset;
    HitState *hit;
    HitModelInstance *instance;
    HitModel *model;
    HitSphereInfo *info;
    Vec3f *spherePos;
    Vertex *vertex;
    HitSphere *sphere;
    s32 count;

    hit = OBJ_HIT(obj);
    if (hit != NULL) {
        hit->offsetX = offsetX;
        hit->offsetY = offsetY;
        hit->offsetZ = offsetZ;
        hit->damage = damage;
        hit->shape = shape;
        hit->sphereHit = 0;
        hit->unk9 = arg3;
        hit->prevPos.x = obj->segment.trans.x_position;
        hit->prevPos.y = obj->segment.trans.y_position;
        hit->prevPos.z = obj->segment.trans.z_position;
        if (offsetX | offsetY | offsetZ) {
            offset.x = offsetX;
            offset.y = offsetY;
            offset.z = offsetZ;
            mathOneFloatRPY(&obj->segment.trans.rotation, &offset);
            hit->prevPos.x += offset.x * obj->segment.trans.scale;
            hit->prevPos.y += offset.y * obj->segment.trans.scale;
            hit->prevPos.z += offset.z * obj->segment.trans.scale;
        }
        hit->pos.x = hit->prevPos.x;
        hit->pos.y = hit->prevPos.y;
        hit->pos.z = hit->prevPos.z;
        hit->radius = obj->segment.trans.scale * radius;
        hit->height = obj->segment.trans.scale * height;
        hit->unk34 = arg9;
        hit->unk38 = argA;
        hit->unk2E = 100;
        hit->unk2F = 100;
        hit->damageTaken = 0;
        hit->unk8_31 = 1;
        hit->unk8_30 = 0;
        hit->flags = flags;
        if (hit->sphereCount != 0 && obj->unk4A != 230) {
            count = hit->sphereCount;
            instance = OBJ_MODELS(obj)[0];
            sphere = hit->spheres;
            model = instance->model;
            spherePos = instance->spherePositions;
            info = model->spheres;
            do {
                if (model->animated) {
                    sphere->prevPos.x = spherePos->x;
                    sphere->prevPos.y = spherePos->y;
                    sphere->prevPos.z = spherePos->z;
                    spherePos++;
                } else {
                    vertex = &instance->vertices[info->vertex];
                    offset.x = vertex->x;
                    offset.y = vertex->y;
                    offset.z = vertex->z;
                    mathOneFloatRPY(&obj->segment.trans.rotation, &offset);
                    sphere->prevPos.x = offset.f[0] + obj->segment.trans.x_position;
                    sphere->prevPos.y = offset.f[1] + obj->segment.trans.y_position;
                    sphere->prevPos.z = offset.f[2] + obj->segment.trans.z_position;
                }
                sphere->height = sphere->radius = info->radius * obj->segment.trans.scale;
                sphere++;
                info++;
                count--;
            } while (count > 0);
        }
    }
}

void hitFitPlayerVolume(Object *obj, HitState *hit) {
    f32 dist;
    f32 minX;
    f32 minY;
    f32 minZ;
    f32 maxX;
    f32 maxY;
    f32 maxZ;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 centerX;
    f32 centerY;
    f32 centerZ;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 i;
    Vec3f *spherePos;
    HitSphere *sphere;

    spherePos = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)]->spherePositions;
    sphere = hit->spheres;
    minX = spherePos->x - sphere->radius;
    minY = spherePos->y - sphere->height;
    minZ = spherePos->z - sphere->radius;
    maxX = spherePos->x + sphere->radius;
    maxY = spherePos->y + sphere->height;
    maxZ = spherePos->z + sphere->radius;
    spherePos++;
    sphere++;
    for (i = 1; i < hit->sphereCount; i++) {
        x0 = spherePos->x - sphere->radius;
        y0 = spherePos->y - sphere->height;
        z0 = spherePos->z - sphere->radius;
        x1 = spherePos->x + sphere->radius;
        y1 = spherePos->y + sphere->height;
        z1 = spherePos->z + sphere->radius;
        if (x0 < minX) {
            minX = x0;
        }
        if (y0 < minY) {
            minY = y0;
        }
        if (z0 < minZ) {
            minZ = z0;
        }
        if (maxX < x1) {
            maxX = x1;
        }
        if (maxY < y1) {
            maxY = y1;
        }
        if (maxZ < z1) {
            maxZ = z1;
        }
        spherePos++;
        sphere++;
    }
    centerX = (minX + maxX) * 0.5f;
    centerZ = (minZ + maxZ) * 0.5f;
    dx = maxX - centerX;
    dz = maxZ - centerZ;
    dist = (dx * dx) + (dz * dz);
    if (hit->shape == 1) {
        centerY = (minY + maxY) * 0.5f;
        dy = maxY - centerY;
        hit->radius = hit->height = sqrtf((dy * dy) + dist);
    } else {
        hit->radius = sqrtf(dist);
        centerY = (minY + maxY) * 0.5f;
        hit->height = maxY - centerY;
    }
    hit->pos.x = centerX;
    hit->pos.y = centerY;
    hit->pos.z = centerZ;
    hit->offsetX = centerX - obj->segment.trans.x_position;
    hit->offsetY = centerY - obj->segment.trans.y_position;
    hit->offsetZ = centerZ - obj->segment.trans.z_position;
}

void hitUpdateSpheres(Object *obj, HitState *hit) {
    s32 count;
    HitModelInstance *instance;
    Vec3f offset;
    HitModel *model;
    HitSphereInfo *info;
    Vec3f *spherePos;
    Vertex *vertex;
    HitSphere *sphere;

    if (hit->sphereCount == 0 || obj->unk4A == 230) {
        return;
    }
    count = hit->sphereCount;
    sphere = hit->spheres;
    instance = OBJ_MODELS(obj)[0];
    model = instance->model;
    info = model->spheres;
    spherePos = instance->spherePositions;
    do {
        sphere->flags &= ~0x60;
        sphere->prevPos.x = sphere->pos.x;
        sphere->prevPos.y = sphere->pos.y;
        sphere->prevPos.z = sphere->pos.z;
        if (model->animated) {
            sphere->pos.x = spherePos->x;
            sphere->pos.y = spherePos->y;
            sphere->pos.z = spherePos->z;
            spherePos++;
        } else {
            vertex = &instance->vertices[info->vertex];
            offset.x = vertex->x;
            offset.y = vertex->y;
            offset.z = vertex->z;
            mathOneFloatRPY(&obj->segment.trans.rotation, &offset);
            sphere->pos.x = offset.f[0] + obj->segment.trans.x_position;
            sphere->pos.y = offset.f[1] + obj->segment.trans.y_position;
            sphere->pos.z = offset.f[2] + obj->segment.trans.z_position;
        }
        if (sphere->reset) {
            sphere->height = sphere->radius = info->radius * obj->segment.trans.scale;
            sphere->reset = 0;
            sphere->prevPos.x = sphere->pos.x;
            sphere->prevPos.y = sphere->pos.y;
            sphere->prevPos.z = sphere->pos.z;
        }
        sphere++;
        info++;
        count--;
    } while (count > 0);
    if (obj->behaviorId == 1) {
        hitFitPlayerVolume(obj, hit);
    }
}

void hitUpdate(void) {
    s32 i;
    s32 j;
    Object **objects;
    Object *obj;
    s32 first;
    s32 last;
    s32 numHittable;
    s32 numAttackers;
    s32 oldDamage;
    HitState *hit;
    HitState *otherHit;
    Object *target;
    Object *owner;
    HitSphere *sphere;
    s32 unused0; /* unreferenced slot in the original frame */
    Vec3f offset;
    HitShot *shot;
    f32 dx;
    f32 dz;
    f32 radius;
    HitElectric *electric;
    HitBeam *beam;
    Object **hittable;
    Object **attackers;
    s32 weapon;
    s32 amount;
    s32 killed;
    s32 opacity;
    s16 angle;
    s32 k;
    void *extra;
    s32 bloodType;
    HitResult *results;
    HitSquaddie *squaddie;
    HitSquaddie *ownerState;
    HitSquaddie *leaderState;
    HitPlayerState *player;
    HitSquaddie *targetState;
    Object **state;
    Vec3f *start;
    f32 *fade;
    s32 unused1[3]; /* unreferenced slots in the original frame */

    objects = objGetObjList(&first, &last);
    hittable = D_801047E8_B1758;
    attackers = D_801047EC_B175C;
    numHittable = 0;
    numAttackers = 0;
    D_801047E0_B1750 = 0;
    for (i = first; i < last; i++) {
        obj = objects[i];
        if (obj->behaviorId == 24) {
            squaddie = (HitSquaddie *) obj->racer;
            if (squaddie->unkA6 <= 0 || squaddie->unk55 != 0) {
                continue;
            }
        }
        hit = OBJ_HIT(obj);
        if (hit != NULL) {
            if (obj->behaviorId == 0x98) {
                electric = (HitElectric *) obj->racer;
                hit->prevPos.x = obj->segment.trans.x_position;
                hit->prevPos.y = obj->segment.trans.y_position;
                hit->prevPos.z = obj->segment.trans.z_position;
                hit->pos.x = electric->end.x;
                hit->pos.y = electric->end.y;
                hit->pos.z = electric->end.z;
            } else if (obj->behaviorId == 0xAE) {
                beam = (HitBeam *) obj->racer;
                hit->prevPos.x = obj->segment.trans.x_position;
                hit->prevPos.y = obj->segment.trans.y_position;
                hit->prevPos.z = obj->segment.trans.z_position;
                hit->pos.x = beam->end.x;
                hit->pos.y = beam->end.y;
                hit->pos.z = beam->end.z;
            } else {
                hit->prevPos.x = hit->pos.x;
                hit->prevPos.y = hit->pos.y;
                hit->prevPos.z = hit->pos.z;
                if (obj->behaviorId == 2) {
                    start = (Vec3f *) obj->racer;
                    hit->pos.x = start->x;
                    hit->pos.y = start->y;
                    hit->pos.z = start->z;
                } else {
                    hit->pos.x = obj->segment.trans.x_position;
                    hit->pos.y = obj->segment.trans.y_position;
                    hit->pos.z = obj->segment.trans.z_position;
                }
            }
            if (hit->offsetX | hit->offsetY | hit->offsetZ) {
                offset.x = hit->offsetX;
                offset.y = hit->offsetY;
                offset.z = hit->offsetZ;
                pointListRPY(1, &obj->segment.trans.rotation, offset.f, offset.f);
                hit->pos.x += offset.f[0] * obj->segment.trans.scale;
                hit->pos.y += offset.f[1] * obj->segment.trans.scale;
                hit->pos.z += offset.f[2] * obj->segment.trans.scale;
            }
            if ((hit->unk9 & 8) && D_801047E0_B1750 < 80) {
                extra = obj->unk5C;
                if (((HitObject5C *) extra)->saved == 0) {
                    ((HitObject5C *) extra)->pos.x = obj->segment.trans.x_position;
                    ((HitObject5C *) extra)->pos.y = obj->segment.trans.y_position;
                    ((HitObject5C *) extra)->pos.z = obj->segment.trans.z_position;
                    ((HitObject5C *) extra)->rotY = obj->segment.trans.rotation.y_rotation;
                    ((HitObject5C *) extra)->rotX = obj->segment.trans.rotation.x_rotation;
                    ((HitObject5C *) extra)->rotZ = obj->segment.trans.rotation.z_rotation;
                    ((HitObject5C *) extra)->saved = 1;
                }
                D_801047E4_B1754[D_801047E0_B1750] = obj;
                D_801047E0_B1750++;
            }
            if ((hit->flags & 1) && (hit->unk9 & 4) && numAttackers < 256) {
                *attackers = obj;
                numAttackers++;
                attackers++;
            }
            if ((hit->flags & 1) && (hit->unk9 & 0x13) && numHittable < 256) {
                *hittable = obj;
                numHittable++;
                hittable++;
                hit->flags &= ~0x60;
                hit->unk3C = 0;
                hitUpdateSpheres(obj, hit);
            }
        }
    }

    for (i = 0; i < numHittable; i++) {
        obj = D_801047E8_B1758[i];
        hit = OBJ_HIT(obj);
        if (hit->unk9 & 2) {
            for (j = 0; j < numHittable; j++) {
                if (i != j) {
                    owner = D_801047E8_B1758[j];
                    if (obj->behaviorId != 24 || owner->behaviorId != 24 || DoSquaddiesCollide(obj, owner)) {
                        otherHit = OBJ_HIT(owner);
                        dx = hit->pos.x - otherHit->pos.x;
                        dz = hit->pos.z - otherHit->pos.z;
                        radius = hit->radius + otherHit->radius;
                        radius *= radius;
                        if ((dx * dx) + (dz * dz) < radius) {
                            if (hit->pos.y - hit->height <= otherHit->pos.y + otherHit->height &&
                                otherHit->pos.y - otherHit->height <= hit->pos.y + hit->height) {
                                hitHandleObjectCollision(obj, hit, owner, otherHit);
                            }
                        }
                    }
                }
            }
        }
    }

    for (i = 0; i < numAttackers; i++) {
        obj = D_801047EC_B175C[i];
        hit = OBJ_HIT(obj);
        switch (obj->behaviorId) {
            case 0xA3:
                owner = STATE(obj, Object *, 0x18);
                break;
            case 0xA2:
                shot = (HitShot *) obj->racer;
                owner = shot->owner;
                break;
            case 0x9E:
                state = (Object **) obj->racer;
                owner = state[8];
                break;
            case 0x9F:
                state = (Object **) obj->racer;
                owner = state[4];
                break;
            case 0xA0:
                state = (Object **) obj->racer;
                owner = state[4];
                break;
            case 0x98:
                electric = (HitElectric *) obj->racer;
                owner = electric->owner;
                break;
            case 0x2C:
                owner = STATE(obj, Object *, 0);
                break;
            case 0x99:
                owner = STATE(obj, Object *, 0);
                break;
            case 0xA4:
                owner = OBJ_FIELD(obj, Object *, 0x8C);
                break;
            case 0xA5:
                owner = OBJ_FIELD(obj, Object *, 0x8C);
                break;
            case 0x97:
                owner = obj;
                break;
            case 0xAC:
                owner = STATE(obj, Object *, 0);
                break;
            case 0xAA:
                owner = STATE(obj, Object *, 0);
                break;
            case 0xAB:
                owner = STATE(obj, Object *, 0x10);
                break;
            case 0xAD:
                owner = STATE(obj, Object *, 0);
                break;
            case 0xAE:
                beam = (HitBeam *) obj->racer;
                owner = beam->owner;
                break;
            case 0xA8:
                owner = STATE(obj, Object *, 0xC);
                break;
            default:
                owner = NULL;
                break;
        }
        if (obj->behaviorId == 0x98 && electric->active == 0) {
            continue;
        }
        j = hitVectorCheck(obj, hit, numHittable, D_801047E8_B1758, &results, owner);
        if (j > 0 && hit->damage > 0) {
            k = 0;
            do {
                target = results[k].obj;
                otherHit = results[k].hit;
                sphere = results[k].sphere;
                oldDamage = otherHit->damage;
                if (target->behaviorId == 24 && obj->behaviorId == 0x98) {
                    squadsElectrocuteSquaddie(target);
                }
                if (sphere->unk30_30 || sphere->unk2F == 0 || otherHit->damage < 0) {
                    if (obj->behaviorId == 0xA2) {
                        if (otherHit->damage >= 0) {
                            shot->stopped = 1;
                            shot->unk5C = 0;
                            obj->segment.trans.x_position = results[k].pos.x;
                            obj->segment.trans.y_position = results[k].pos.y;
                            obj->segment.trans.z_position = results[k].pos.z;
                            break;
                        }
                        continue;
                    }
                    if (obj->behaviorId == 0xA3) {
                        if (otherHit->damage >= 0) {
                            STATE(obj, s8, 0x10) = 1;
                            STATE(obj, s32, 0xC) = 0;
                            obj->segment.trans.x_position = results[k].pos.x;
                            obj->segment.trans.y_position = results[k].pos.y;
                            obj->segment.trans.z_position = results[k].pos.z;
                            break;
                        }
                        continue;
                    }
                }
                otherHit->sphereHit = sphere - otherHit->spheres;
                otherHit->unk8_28 = 0;
                weapon = 15;
                if (target->unk7C != NULL && obj->behaviorId != 0x98) {
                    target->segment.unk1C += obj->segment.unk1C * 0.2f;
                    target->segment.unk20 += obj->segment.unk20 * 0.2f;
                    target->segment.unk24 += obj->segment.unk24 * 0.2f;
                    if (target->behaviorId == 0x40) {
                        STATE(target, s16, 0x18) = mathRnd(-5000, 5000);
                        STATE(target, s16, 0x1A) = mathRnd(-5000, 5000);
                        STATE(target, s16, 0x1C) = mathRnd(-5000, 5000);
                    } else if (target->behaviorId == 0x99) {
                        STATE(target, s16, 0x7A) = mathRnd(-5000, 5000);
                        STATE(target, s16, 0x7C) = mathRnd(-5000, 5000);
                        STATE(target, s16, 0x7E) = mathRnd(-5000, 5000);
                        STATE(target, s32, 0x30) = 0;
                    }
                    ((HitDebris *) target->unk7C)->resting = 0;
                }
                dx = obj->segment.trans.x_position - OBJ_HIT(obj)->prevPos.x;
                dz = obj->segment.trans.z_position - OBJ_HIT(obj)->prevPos.z;
                angle = mathDiffAngle(target->segment.trans.rotation.y_rotation, Arctanf(dx, dz));
                otherHit->unk8_29 = angle >= 0x4000 || angle <= -0x4000;
                switch (obj->behaviorId) {
                    case 0xA3:
                        weapon = 3;
                        break;
                    case 0xA2:
                        weapon = STATE(obj, s8, 0x7C);
                        break;
                    case 0xA4:
                        weapon = 14;
                        break;
                    case 0x9E:
                        weapon = STATE(obj, s8, 0x39);
                        break;
                    case 0x98:
                        weapon = 4;
                        break;
                    case 0xA8:
                        weapon = STATE(obj, s8, 8);
                        break;
                }
                otherHit->weapon = weapon;
                if (target != NULL && target->behaviorId == 24) {
                    squaddie = (HitSquaddie *) target->racer;
                    if (owner != NULL) {
                        targetState = (HitSquaddie *) target->racer;
                        ownerState = (HitSquaddie *) owner->racer;
                        leaderState = (HitSquaddie *) targetState->leader->racer;
                        if (owner->behaviorId == 24) {
                            if (targetState->leader == ownerState->leader && !(leaderState->unk28 & 0x2000)) {
                                continue;
                            }
                            if (mathRnd(1, 10) < 4) {
                                targetState->target = owner;
                            }
                        }
                        if (owner->behaviorId == 1) {
                            squadsPlayerShootsSquaddie(target, owner);
                            otherHit->unk8_28 = 1;
                        }
                    }
                    if (obj->behaviorId == 0xA3 || obj->behaviorId == 0xA2 || obj->behaviorId == 0x99) {
                        amSndPlayXYZ(0x98, target->segment.trans.x_position, target->segment.trans.y_position,
                                     target->segment.trans.z_position, 4, NULL);
                    }
                    if (otherHit->damage > 0 && !squaddie->friendly) {
                        switch (obj->behaviorId) {
                            case 0xA3:
                                mainIncreaseWeaponHits(3);
                                break;
                            case 0xA2:
                                if (owner != NULL && owner->behaviorId == 1) {
                                    mainIncreaseWeaponHits(STATE(obj, s8, 0x7C));
                                }
                                break;
                            case 0x99:
                                mainIncreaseWeaponHits(9);
                                break;
                            case 0x9E:
                                mainIncreaseWeaponHits(STATE(obj, s8, 0x39));
                                break;
                        }
                    }
                }
                killed = otherHit->damage;
                if (target->behaviorId == 0x9B && otherHit->damage > 0) {
                    STATE(target, s16, 8) = 0;
                } else if ((HitState *) sphere != otherHit && sphere->unk30_29) {
                    hit->damage = 0;
                } else {
                    amount = sphere->unk2F;
                    if (amount == 100) {
                        amount = hit->damage;
                    } else if (amount == 255) {
                        amount = otherHit->damage;
                    } else {
                        amount = hit->damage * 0.01f * sphere->unk2F;
                    }
                    sphere->damageTaken += amount;
                    if (otherHit->damage >= hit->damage) {
                        hit->damage = 0;
                    } else if (otherHit->damage > 0) {
                        hit->damage -= otherHit->damage;
                    }
                    otherHit->damage -= amount;
                }
                if (hit->damage <= 0) {
                    if (obj->behaviorId == 0x98) {
                        electric->end.x = results[k].pos.x;
                        electric->end.y = results[k].pos.y;
                        electric->end.z = results[k].pos.z;
                    } else if (obj->behaviorId == 0xAE) {
                        beam->end.x = results[k].pos.x;
                        beam->end.y = results[k].pos.y;
                        beam->end.z = results[k].pos.z;
                    } else {
                        obj->segment.trans.x_position = results[k].pos.x;
                        obj->segment.trans.y_position = results[k].pos.y;
                        obj->segment.trans.z_position = results[k].pos.z;
                    }
                }
                if (target->behaviorId == 1 && killed >= 0x100 && otherHit->damage < 0x100) {
                    killed = TRUE;
                } else if (target->behaviorId != 1 && killed > 0 && otherHit->damage <= 0) {
                    killed = TRUE;
                } else {
                    killed = FALSE;
                }
                if (killed) {
                    if (multiPlayerGame) {
                        if (owner != NULL) {
                            hitPlayerKilledPlayer(owner, target);
                        }
                    } else if (target->behaviorId == 24 && !squaddie->friendly) {
                        switch (obj->behaviorId) {
                            case 0xA3:
                                mainIncreaseWeaponKills(3);
                                break;
                            case 0xA2:
                                if (owner != NULL && owner->behaviorId == 1) {
                                    mainIncreaseWeaponKills(STATE(obj, s8, 0x7C));
                                }
                                break;
                            case 0xA4:
                                mainIncreaseWeaponKills(14);
                                break;
                            case 0x9E:
                                mainIncreaseWeaponKills(STATE(obj, s8, 0x39));
                                break;
                            case 0x98:
                                mainIncreaseWeaponKills(4);
                                break;
                            case 0xA8:
                                mainIncreaseWeaponKills(STATE(obj, s8, 8));
                                break;
                        }
                    }
                }
                if (target->behaviorId == 1 && obj->behaviorId == 0x2C) {
                    extra = owner->racer;
                    if (((HitPlayerState *) extra)->knockback == 0) {
                        ((HitPlayerState *) extra)->knockback = 15;
                        angle = Arctanf(hit->pos.x - hit->prevPos.x, hit->pos.z - hit->prevPos.z);
                        player = (HitPlayerState *) objGetPlayerNo(0)->racer;
                        player->pushTimer = 40;
                        player->pushX = Sinf(angle) * 10.0f;
                        player->pushZ = Cosf(angle) * 10.0f;
                    }
                }
                if (target->behaviorId == 24 && oldDamage != otherHit->damage && obj->behaviorId != 0x98) {
                    bloodType = ((u8 *) target->segment.header)[0x2F];
                    fade = OBJ_FIELD(target, f32 *, 0x54);
                    if (fade != NULL) {
                        opacity = *fade * 255.0f;
                    } else {
                        opacity = 255;
                    }
                    bloodHitSpriteAdd(results[k].pos.x, results[k].pos.y, results[k].pos.z, opacity, bloodType);
                }
                if (owner != NULL && target->unk4C != NULL && (obj->behaviorId == 0xA2 || obj->behaviorId == 0x9E) &&
                    target->behaviorId == 24 && owner->behaviorId == 1) {
                    if (OBJ_FIELD(target, s16, 0x2C) == 0xB7) {
                        if (!killed) {
                            controlAlterMood(owner, 10);
                        } else {
                            controlAlterMood(owner, 11);
                        }
                    } else {
                        if (!killed) {
                            controlAlterMood(owner, 6);
                        } else {
                            controlAlterMood(owner, 8);
                        }
                    }
                }
                if (obj->behaviorId == 0x97) {
                    rockstormHitCallBack(target, obj, &results[k]);
                }
                if (target->behaviorId == 0x6C) {
                    mizarHitCallBack(target, obj, &results[k]);
                }
            } while (++k < j && hit->damage > 0);
        }
    }
}

s32 hitsCheckLineOfSight(Object *source, Object *target, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1) {
    f32 intersection[11];
    s32 first;
    s32 last;
    s32 count;
    HitState hit;
    HitResult *results;
    Object *obj;
    Object **objects;
    Object **list;

    hit.radius = 1.0f;
    hit.height = 1.0f;
    hit.prevPos.x = x0;
    hit.prevPos.y = y0;
    hit.prevPos.z = z0;
    hit.pos.x = x1;
    hit.pos.y = y1;
    hit.pos.z = z1;
    count = 0;
    if (trackNearestIntersection(0, &hit.prevPos, &hit.pos, intersection, 0x2000, 0)) {
        return 1;
    }
    objects = objGetObjList(&first, &last);
    list = D_801047EC_B175C;
    while (first < last) {
        obj = objects[first++];
        if (obj != source && obj != target && obj->unk4C != NULL && (obj->segment.header->unk14 & 0x40)) {
            list[count++] = obj;
        }
    }
    if (count > 0) {
        count = hitVectorCheck(NULL, &hit, count, list, &results, source);
    }
    return count;
}

s32 hitVectorHitCheck(Object *source, Vec3f *from, Vec3f *to, f32 *distance, s32 ignoreId0, s32 ignoreId1) {
    s32 first;
    s32 last;
    Object **objects;
    Object *obj;
    HitState *objHit;
    s32 count;
    HitState hit;
    Object **list;
    HitResult *results;
    f32 dx;
    f32 dy;
    f32 dz;

    hit.prevPos.x = from->x;
    hit.prevPos.y = from->y;
    hit.prevPos.z = from->z;
    hit.pos.x = to->x;
    hit.pos.y = to->y;
    hit.pos.z = to->z;
    hit.radius = 1.0f;
    hit.height = 1.0f;
    count = 0;
    objects = objGetObjList(&first, &last);
    list = D_801047EC_B175C;
    while (first < last) {
        obj = objects[first++];
        objHit = OBJ_HIT(obj);
        if (objHit != NULL && (obj->segment.header->unk14 & 0x40) && (objHit->shape == 1 || objHit->shape == 2) &&
            obj->behaviorId != ignoreId0 && obj->behaviorId != ignoreId1) {
            list[count++] = obj;
        }
    }
    if (count > 0) {
        count = hitVectorCheck(NULL, &hit, count, list, &results, source);
        if (count > 0 && distance != NULL) {
            dx = hit.prevPos.x - results->pos.x;
            dy = hit.prevPos.y - results->pos.y;
            dz = hit.prevPos.z - results->pos.z;
            *distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        }
    }
    return count;
}

s32 hitPlayerAimCheck(Object *obj, f32 range, f32 *distance) {
    s32 first;
    s32 last;
    s32 count;
    Object **objects;
    s32 i;
    Vec3s rotation;
    Vec3f offset;
    HitState hit;
    HitResult *results;
    Object *target;
    HitPlayerState *player;
    Object **list;
    u8 part;
    u8 vulnerable;
    u8 solid;
    u8 ignored;
    s32 pad;
    HitCharacter *character;
    HitModelInstance *instance;

    player = (HitPlayerState *) obj->racer;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    count = 0;
    controlGetGunBarrelPos(obj, player, &hit.prevPos.x, &hit.prevPos.y, &hit.prevPos.z);
    rotation.y_rotation = player->aimYaw;
    rotation.x_rotation = player->aimPitch;
    rotation.z_rotation = 0;
    offset.z = -range;
    mathOneFloatPY(&rotation, &offset);
    hit.pos.x = offset.x + hit.prevPos.x;
    hit.pos.y = offset.y + hit.prevPos.y;
    hit.pos.z = offset.z + hit.prevPos.z;
    hit.radius = 1.0f;
    hit.height = 1.0f;
    objects = objGetObjList(&first, &last);
    list = D_801047EC_B175C;
    while (first < last) {
        target = objects[first++];
        if (target->unk4C != NULL && (target->segment.header->unk14 & 0x40)) {
            list[count++] = target;
        }
    }
    if (count > 0) {
        count = hitVectorCheck(NULL, &hit, count, list, &results, obj);
        if (count > 0 && distance != NULL) {
            offset.x = hit.prevPos.x - results->pos.x;
            offset.y = hit.prevPos.y - results->pos.y;
            offset.z = hit.prevPos.z - results->pos.z;
            *distance = sqrtf((offset.z * offset.z) + ((offset.x * offset.x) + (offset.y * offset.y)));
        }
    }
    if (count != 0) {
        target = results->obj;
        if (character->weapon == 9 && target->behaviorId != 1 && target->behaviorId != 0x5A &&
            target->behaviorId != 24) {
            return FALSE;
        }
#if defined(VERSION_pal) || defined(VERSION_jpn)
        if ((character->weapon == 11 || character->weapon == 12 || character->weapon == 8) &&
            (target->behaviorId == 0xA6 || target->behaviorId == 0xA7 || target->behaviorId == 0x9B)) {
            return FALSE;
        }
#endif
        if (target->behaviorId == 24 && target->unk4A == 230) {
            return FALSE;
        }
        if (target->behaviorId == 1 && target->unk4C != NULL && OBJ_HIT(target)->damage < 0x100) {
            return FALSE;
        }
        part = 0xFF;
        instance = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
        if ((HitSphere *) results->hit == results->sphere || instance->model == NULL ||
            instance->model->sphereCount == 0) {
            solid = results->hit->unk8_30;
            vulnerable = results->hit->unk2F;
            ignored = FALSE;
        } else {
            part = results->sphere - results->hit->spheres;
            solid = results->sphere->unk30_30;
            vulnerable = results->sphere->unk2F;
            ignored = results->sphere->unk30_29;
        }
        if (ignored) {
            count = 0;
        }
        if (!ignored && vulnerable) {
            if (!solid && (character->weapon == 1 || character->weapon == 9) && (joyGetButtons(0) & 0x10)) {
                i = 6;
                while (i--) {
                    if (player->lockTargets[i] == NULL ||
                        ((target->segment.header->unk14 & 0x4000) && target == player->lockTargets[i] &&
                         part != player->lockSpheres[i])) {
                        if (player->lockSound == NULL) {
                            amSndPlay(0x1D, &player->lockSound);
                        }
                        player->lockTargets[i] = target;
                        player->lockSpheres[i] = part;
                        if (character->weapon == 9) {
                            OBJ_LOCK_TYPE(target, player->playerIndex) = 3;
                            OBJ_LOCK_ACTIVE(target, player->playerIndex) = 1;
                            OBJ_LOCK_SPHERE(target, player->playerIndex) = 0xFF;
                        } else {
                            OBJ_LOCK_TYPE(target, player->playerIndex) = 4;
                            OBJ_LOCK_ACTIVE(target, player->playerIndex) = 1;
                            OBJ_LOCK_SPHERE(target, player->playerIndex) = part;
                        }
                        break;
                    }
                    if (target == player->lockTargets[i]) {
                        break;
                    }
                }
            } else if (target != player->lockTargets[5]) {
                if (player->lockTargets[5] != NULL) {
                    OBJ_LOCK_TYPE(player->lockTargets[5], player->playerIndex) = 0;
                }
                if (player->lockSound == NULL) {
                    amSndPlay(0x1D, &player->lockSound);
                }
                player->lockTargets[5] = target;
                player->lockSpheres[5] = part;
                switch (character->weapon) {
                    case 0:
                    case 2:
                    case 3:
                    case 5:
                    case 7:
                    case 8:
                        OBJ_LOCK_TYPE(target, player->playerIndex) = 2;
                        break;
                    case 4:
                    case 6:
                    case 11:
                    case 12:
                    case 14:
                        OBJ_LOCK_TYPE(target, player->playerIndex) = 1;
                        break;
                    case 1:
                        OBJ_LOCK_TYPE(target, player->playerIndex) = 4;
                        break;
                    case 9:
                        OBJ_LOCK_TYPE(target, player->playerIndex) = 3;
                        break;
                    case 10:
                    case 13:
                        OBJ_LOCK_TYPE(target, player->playerIndex) = 5;
                        break;
                }
                OBJ_LOCK_SPHERE(target, player->playerIndex) = 0xFF;
                OBJ_LOCK_ACTIVE(target, player->playerIndex) = 1;
                if (target->behaviorId == 0x6C || target->behaviorId == 0x82) {
                    OBJ_LOCK_SPHERE(target, player->playerIndex) = part;
                    player->lockSpheres[5] = part;
                }
            }
        }
    }
    return count != 0;
}

s32 hitVectorCheck(Object *obj, HitState *hit, s32 count, Object **objects, HitResult **results, Object *owner) {
    s32 numHits;
    s32 overlap;
    s32 i;
    s32 crosses;
    Vec3f dir;
    f32 temp;
    Vec3f min;
    Vec3f max;
    Vec3f base;
    Vec3f axis;
    Vec3f otherMin;
    Vec3f otherMax;
    f32 planeSign;
    f32 planeDist;
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dz;
    f32 radius;
    f32 length;
    f32 top;
    f32 t;
    f32 t2;
    f32 start;
    f32 end;
    f32 distance;
    HitState *otherHit;
    HitSphere *sphere;
    Object *other;
    s32 j;
    HitResult *current;
    s32 k;
    s32 ignoreId;

    if (count <= 0) {
        return 0;
    }
    dir.f[0] = hit->pos.x - hit->prevPos.x;
    dir.f[1] = hit->pos.y - hit->prevPos.y;
    dir.f[2] = hit->pos.z - hit->prevPos.z;
    length = ((dir.f[0] * dir.f[0]) + (dir.f[1] * dir.f[1])) + (dir.f[2] * dir.f[2]);
    if (length > 0.0f) {
        length = sqrtf(length);
        dir.f[0] /= length;
        dir.f[1] /= length;
        dir.f[2] /= length;
    } else {
        return 0;
    }
    min.x = hit->prevPos.x;
    min.y = hit->prevPos.y;
    min.z = hit->prevPos.z;
    max.x = hit->pos.x;
    max.y = hit->pos.y;
    max.z = hit->pos.z;
    if (max.x < min.x) {
        temp = min.x;
        min.x = max.x;
        max.x = temp;
    }
    if (max.y < min.y) {
        temp = min.y;
        min.y = max.y;
        max.y = temp;
    }
    if (max.z < min.z) {
        temp = min.z;
        min.z = max.z;
        max.z = temp;
    }
    min.x -= hit->radius;
    min.y -= hit->height;
    min.z -= hit->radius;
    max.x += hit->radius;
    max.y += hit->height;
    max.z += hit->radius;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    ignoreId = -1;
    if (owner != NULL && owner->behaviorId == 2) {
        ignoreId = 1;
    }
    *results = D_80104808_B1778;
    numHits = 0;
    do {
        other = *objects++;
        otherHit = OBJ_HIT(other);
        if (other != owner && other->behaviorId != ignoreId) {
            otherMin.x = otherHit->pos.x - otherHit->radius;
            otherMin.y = otherHit->pos.y - otherHit->height;
            otherMin.z = otherHit->pos.z - otherHit->radius;
            otherMax.x = otherHit->pos.x + otherHit->radius;
            otherMax.y = otherHit->pos.y + otherHit->height;
            otherMax.z = otherHit->pos.z + otherHit->radius;
            i = 0;
            overlap = TRUE;
            do {
                if (min.f[i] < otherMin.f[i] && max.f[i] < otherMin.f[i]) {
                    overlap = FALSE;
                } else if (otherMax.f[i] < min.f[i] && otherMax.f[i] < max.f[i]) {
                    overlap = FALSE;
                }
                if (++i >= 3) {
                    break;
                }
            } while (overlap);
            if (overlap) {
                overlap = FALSE;
                radius = hit->radius + otherHit->radius;
                if (otherHit->shape == 2) {
                    base.x = otherHit->pos.x;
                    base.y = otherHit->pos.y - otherHit->height - hit->height;
                    base.z = otherHit->pos.z;
                    top = otherHit->pos.y + otherHit->height + hit->height;
                    if (base.y <= hit->prevPos.y && hit->prevPos.y <= top) {
                        dx = hit->prevPos.x - base.x;
                        dz = hit->prevPos.z - base.z;
                        if ((dx * dx) + (dz * dz) <= radius * radius) {
                            x = hit->prevPos.x;
                            y = hit->prevPos.y;
                            z = hit->prevPos.z;
                            t = 0.0f;
                            overlap = TRUE;
                        }
                    } else {
                        crosses = FALSE;
                        if (hit->prevPos.y <= base.y && base.y < hit->pos.y) {
                            planeSign = -1.0f;
                            planeDist = base.y;
                            crosses = TRUE;
                        } else if (top <= hit->prevPos.y && hit->pos.y < top) {
                            planeSign = 1.0f;
                            planeDist = -top;
                            crosses = TRUE;
                        }
                        if (crosses) {
                            start = (hit->prevPos.y * planeSign) + planeDist;
                            end = (hit->pos.y * planeSign) + planeDist;
                            t = start / (start - end) * length;
                            x = (dir.f[0] * t) + hit->prevPos.x;
                            y = (dir.f[1] * t) + hit->prevPos.y;
                            z = (dir.f[2] * t) + hit->prevPos.z;
                            dx = x - otherHit->pos.x;
                            dz = z - otherHit->pos.z;
                            if ((dx * dx) + (dz * dz) <= radius * radius) {
                                overlap = TRUE;
                            }
                        }
                    }
                    if (!overlap && trackCylinderIntersect(&hit->prevPos, &dir, &base, &axis, radius, &t, &t2)) {
                        x = (dir.f[0] * t) + hit->prevPos.x;
                        y = (dir.f[1] * t) + hit->prevPos.y;
                        z = (dir.f[2] * t) + hit->prevPos.z;
                        if (base.y <= y && y <= top && t >= 0.0f && t <= length) {
                            overlap = TRUE;
                        }
                    }
                } else if (otherHit->shape == 1) {
                    if (trackSphereIntersect(&hit->prevPos, &dir, &otherHit->pos, radius, &t, &t2)) {
                        x = (dir.f[0] * t) + hit->prevPos.x;
                        y = (dir.f[1] * t) + hit->prevPos.y;
                        z = (dir.f[2] * t) + hit->prevPos.z;
                        if ((t >= 0.0f && t <= length) || (t < 0.0f && t2 > 0.0f)) {
                            overlap = TRUE;
                        }
                    }
                }
                if (overlap && otherHit->sphereCount == 0) {
                    D_80104808_B1778[numHits].obj = other;
                    D_80104808_B1778[numHits].hit = otherHit;
                    D_80104808_B1778[numHits].sphere = (HitSphere *) otherHit;
                    D_80104808_B1778[numHits].distance = t * t;
                    D_80104808_B1778[numHits].pos.x = x;
                    D_80104808_B1778[numHits].pos.y = y;
                    D_80104808_B1778[numHits].pos.z = z;
                    numHits++;
                    if (obj != NULL) {
                        otherHit->flags |= 0x40;
                        otherHit->unk3C = (s32) obj;
                    }
                } else if (overlap && otherHit->sphereCount != 0) {
                    sphere = otherHit->spheres;
                    j = 0;
                    do {
                        if (!sphere->unk30_30) {
                            radius = hit->radius + sphere->radius;
                            if (trackSphereIntersect(&hit->prevPos, &dir, &sphere->pos, radius, &t, &t2)) {
                                if ((t >= 0.0f && t <= length) || (t < 0.0f && t2 > 0.0f)) {
                                    x = (dir.f[0] * t) + hit->prevPos.x;
                                    y = (dir.f[1] * t) + hit->prevPos.y;
                                    z = (dir.f[2] * t) + hit->prevPos.z;
                                    D_80104808_B1778[numHits].obj = other;
                                    D_80104808_B1778[numHits].hit = otherHit;
                                    D_80104808_B1778[numHits].sphere = sphere;
                                    D_80104808_B1778[numHits].distance = t * t;
                                    D_80104808_B1778[numHits].pos.x = x;
                                    D_80104808_B1778[numHits].pos.y = y;
                                    D_80104808_B1778[numHits].pos.z = z;
                                    numHits++;
                                    if (obj != NULL) {
                                        sphere->flags |= 0x40;
                                        otherHit->flags |= 0x20;
                                        otherHit->unk3C = (s32) obj;
                                    }
                                }
                            }
                        }
                        j++;
                        sphere++;
                    } while (j < otherHit->sphereCount && numHits < HIT_RESULT_COUNT);
                }
            }
        }
    } while (--count > 0 && numHits < HIT_RESULT_COUNT);

    /* Sort the hits from nearest to farthest along the vector. */
    do {
        for (k = 0, j = TRUE; k < numHits - 1; k++) {
            current = &D_80104808_B1778[k];
            distance = D_80104808_B1778[k].distance;
            if (D_80104808_B1778[k + 1].distance < distance) {
                j = FALSE;
                other = current->obj;
                otherHit = current->hit;
                sphere = current->sphere;
                x = current->pos.x;
                y = current->pos.y;
                z = current->pos.z;
                current->obj = D_80104808_B1778[k + 1].obj;
                current->hit = D_80104808_B1778[k + 1].hit;
                current->sphere = D_80104808_B1778[k + 1].sphere;
                current->distance = D_80104808_B1778[k + 1].distance;
                current->pos.x = D_80104808_B1778[k + 1].pos.x;
                current->pos.y = D_80104808_B1778[k + 1].pos.y;
                current->pos.z = D_80104808_B1778[k + 1].pos.z;
                D_80104808_B1778[k + 1].obj = other;
                D_80104808_B1778[k + 1].hit = otherHit;
                D_80104808_B1778[k + 1].sphere = sphere;
                D_80104808_B1778[k + 1].distance = distance;
                D_80104808_B1778[k + 1].pos.x = x;
                D_80104808_B1778[k + 1].pos.y = y;
                D_80104808_B1778[k + 1].pos.z = z;
            }
        }
    } while (!j);
    return numHits;
}

void hitAccumulatePlayerSlide(Object *obj, HitState *hit, Object *other, HitState *otherHit) {
    HitPlayerState *player;
    u8 *otherState;
    HitSphere *sphere;
    HitSphere *otherSphere;
    s32 i;
    s32 j;
    s32 flags;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    f32 dist;
    f32 scale;

    player = (HitPlayerState *) obj->racer;
    flags = 0;
    if (other->behaviorId == 24) {
        otherState = (u8 *) other->racer;
        if (!(otherState[2] & 1)) {
            flags = 0x80;
        }
    } else if (other->behaviorId == 0x5A) {
        if (player->unk1F9) {
            return;
        }
    }
    sphere = hit->spheres;
    for (i = 0; i < hit->sphereCount; i++) {
        otherSphere = otherHit->spheres;
        for (j = 0; j < otherHit->sphereCount; j++) {
            dx = sphere->pos.x + player->slideX - otherSphere->pos.x;
            dy = sphere->pos.y - otherSphere->pos.y;
            dz = sphere->pos.z + player->slideZ - otherSphere->pos.z;
            radius = sphere->radius + otherSphere->radius;
            dist = sqrtf((dx * dx) + (dz * dz));
            if (-radius < dy && dy < radius && dist < radius) {
                if (dist != 0.0f) {
                    scale = (radius - dist) / dist;
                    player->slideX += dx * scale;
                    player->slideZ += dz * scale;
                } else {
                    player->slideZ -= dist;
                }
                player->unk190 |= flags;
            }
            otherSphere++;
        }
        sphere++;
    }
}

void hitPushPointFromSpheres(f32 *x, f32 *y, f32 *z, f32 radius, HitState *hit) {
    s32 count;
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 totalRadius;
    f32 dist;
    f32 scale;
    HitSphere *sphere;

    posX = *x;
    posY = *y;
    posZ = *z;
    count = hit->sphereCount;
    sphere = hit->spheres;
    while (count--) {
        dx = posX - sphere->pos.x;
        dy = posY - sphere->pos.y;
        dz = posZ - sphere->pos.z;
        totalRadius = sphere->radius + radius;
        dist = (dx * dx) + (dy * dy) + (dz * dz);
        if (dist < totalRadius * totalRadius && dist != 0.0f) {
            dist = sqrtf(dist);
            scale = (totalRadius - dist) / dist;
            posX += dx * scale;
            posY += dy * scale;
            posZ += dz * scale;
        }
        sphere++;
    }
    *x = posX;
    *y = posY;
    *z = posZ;
}

s32 hitCheckVolumeSpheres(HitState *hit, HitState *otherHit) {
    f32 x;
    f32 y;
    f32 z;
    f32 radius;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    s32 count;
    HitSphere *sphere;

    count = otherHit->sphereCount;
    sphere = otherHit->spheres;
    x = hit->pos.x;
    y = hit->pos.y;
    z = hit->pos.z;
    radius = hit->radius;
    while (count--) {
        dx = sphere->pos.x - x;
        dy = sphere->pos.y - y;
        dz = sphere->pos.z - z;
        dist = sphere->radius + radius;
        dist *= dist;
        sphere++;
        if ((dx * dx) + (dy * dy) + (dz * dz) < dist) {
            return TRUE;
        }
    }
    return FALSE;
}

void hitHandleObjectCollision(Object *obj, HitState *hit, Object *other, HitState *otherHit) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 radius;
    f32 scale;
    f32 ratio;
    f32 otherRatio;
    Object *low;
    Object *high;
    Object *owner;
    HitPlayerState *player;
    HitPlayerState *otherPlayer;
    HitCharacter *character;
    s32 pad0;
    s32 pad1;
    s32 pad2;
    HitMover *mover;
    f32 x;
    f32 y;
    f32 z;
    HitShuriken *shuriken;
    HitSquaddie *squaddie;
    HitBaddyData *baddy;

    if (obj->behaviorId == 1 && other->behaviorId == 1) {
        player = (HitPlayerState *) obj->racer;
        otherPlayer = (HitPlayerState *) other->racer;
        if ((player->character & 3) == 3 && (otherPlayer->character & 3) == 3) {
            sprintShipCollision(obj, other);
        }
        return;
    }
    if (obj->behaviorId < other->behaviorId) {
        low = obj;
        high = other;
    } else {
        high = obj;
        low = other;
    }
    if (high->unkA0 || low->unkA0) {
        return;
    }
    switch (high->behaviorId) {
        case 0x9B:
            owner = STATE(high, Object *, 0);
            if (owner != NULL && (owner == low || (owner->behaviorId == 1 && ((HitPlayerState *) owner->racer)->unk50C == low))) {
                return;
            }
            break;
        case 0x40:
        case 0x9A:
        case 0x9C:
        case 0xA1:
            if (low == STATE(high, Object *, 0)) {
                return;
            }
            break;
        case 0xA6:
        case 0xA7:
            owner = STATE(high, Object *, 0xA0);
            if (owner != NULL && (owner == low || (owner->behaviorId == 1 && ((HitPlayerState *) owner->racer)->unk50C == low))) {
                return;
            }
            break;
        case 0x99:
            shuriken = (HitShuriken *) high->racer;
            if (low != shuriken->owner && (shuriken->flags & 0x20)) {
                return;
            }
            break;
    }
    if (low->behaviorId == 1 && high->behaviorId == 0x99) {
        player = (HitPlayerState *) low->racer;
        character = mainGetGameCharacter(player->playerIndex, player->character);
        shuriken = (HitShuriken *) high->racer;
        if (low == shuriken->owner) {
            if (shuriken->flags & 0x25) {
                character->ammo[9]++;
                if (character->ammo[9] > character->maxAmmo[9]) {
                    character->ammo[9] = character->maxAmmo[9];
                }
                amDittyPlay(13);
                objFreeObject(high);
            }
            return;
        }
        if (shuriken->flags & 0x21) {
            character->ammo[9]++;
            if (character->ammo[9] > character->maxAmmo[9]) {
                character->ammo[9] = character->maxAmmo[9];
            }
            amDittyPlay(13);
            objFreeObject(high);
            return;
        }
    }
    if (OBJ_HIT(high)->spheres == NULL && OBJ_HIT(low)->spheres != NULL &&
        !hitCheckVolumeSpheres(OBJ_HIT(high), OBJ_HIT(low))) {
        return;
    }
    if (low->behaviorId == 1) {
        switch (high->behaviorId) {
            case 24:
                squaddie = (HitSquaddie *) high->racer;
                if (squaddie->friendly) {
                    controlAlterMood(low, 9);
                    squadsSaveTribal(high);
                    return;
                }
                if (high->unk4A == 718) {
                    OBJ_HIT(high)->damage = -0x400;
                    return;
                }
                if (OBJ_HIT(high)->spheres == NULL) {
                    if (!(STATE(high, u8, 2) & 1)) {
                        ((HitPlayerState *) low->racer)->unk190 |= 0x80;
                    }
                    return;
                }
                break;
            case 2:
                mover = (HitMover *) high->racer;
                x = mover->pos.x;
                y = mover->pos.y;
                z = mover->pos.z;
                hitPushPointFromSpheres(&mover->pos.x, &mover->pos.y, &mover->pos.z, 12.0f, OBJ_HIT(low));
                x = mover->pos.x - x;
                y = mover->pos.y - y;
                z = mover->pos.z - z;
                high->segment.trans.x_position += x;
                high->segment.trans.y_position += y;
                high->segment.trans.z_position += z;
                OBJ_HIT(high)->pos.x += x;
                OBJ_HIT(high)->pos.y += y;
                OBJ_HIT(high)->pos.z += z;
                return;
            case 0x3D:
                return;
            case 0x86:
                return;
        }
    }
    if (low->behaviorId == 24 && high->behaviorId == 0x3D) {
        return;
    }
    switch (high->behaviorId) {
        case 0x97:
            break;
        case 0x99:
            shuriken = (HitShuriken *) high->racer;
            if (low->segment.header->unk14 & 0x8000) {
                ShirukenBounce(high, shuriken);
            } else if (low->behaviorId == 0x57) {
                OBJ_HIT(low)->damage = 0;
                shuriken->target = shuriken->owner;
                shuriken->flags |= 4;
            } else if (low->behaviorId == 24) {
                squaddie = (HitSquaddie *) low->racer;
                baddy = GetBaddyData(low);
                if (!(shuriken->flags & 4)) {
                    amSndPlayXYZ(0x9A, high->segment.trans.x_position, high->segment.trans.y_position,
                                 high->segment.trans.z_position, 4, NULL);
                }
                if (baddy != NULL && baddy->canDecapitate) {
                    squadsDecapitateSquaddie(low, high);
                    shuriken->target = shuriken->owner;
                    shuriken->flags |= 4;
                    if (!squaddie->friendly) {
                        mainIncreaseWeaponKills(9);
                        mainIncreaseWeaponHits(9);
                    }
                } else {
                    ShirukenBounce(high, shuriken);
                    if (!squaddie->friendly) {
                        mainIncreaseWeaponHits(9);
                    }
                }
            } else if (low->behaviorId == 1) {
                amSndPlayXYZ(0x9A, high->segment.trans.x_position, high->segment.trans.y_position,
                             high->segment.trans.z_position, 4, NULL);
                shuriken->target = shuriken->owner;
                shuriken->flags |= 4;
                OBJ_HIT(low)->unk3C = (s32) high;
                controlDecapitatePlayer((s32) low);
                mainIncreaseWeaponKills(9);
                mainIncreaseWeaponHits(9);
            }
            break;
        case 0x9A:
            amSndPlayXYZ(0x22, high->segment.trans.x_position, high->segment.trans.y_position,
                         high->segment.trans.z_position, 4, NULL);
            explosionStart(16, high->segment.trans.x_position, high->segment.trans.y_position,
                           high->segment.trans.z_position, 100, NULL);
            objFreeObject(high);
            break;
        case 0x9B:
            STATE(high, s16, 8) = 0;
            break;
        case 0xA1:
            if (low->behaviorId == 24 || low->behaviorId == 1) {
                bloodHitSpriteAdd(high->segment.trans.x_position, high->segment.trans.y_position,
                                  high->segment.trans.z_position, *OBJ_FIELD(high, f32 *, 0x54) * 255.0f,
                                  ((u8 *) low->segment.header)[0x2F]);
            }
            explosionStart(14, high->segment.trans.x_position, high->segment.trans.y_position,
                           high->segment.trans.z_position, 100, NULL);
            STATE(high, s16, 8) = 0;
            high->segment.opacity = 0;
            break;
        case 0xA6:
        case 0xA7:
            STATE(high, s8, 1) = 5;
            break;
        default:
            if (hit->unk34 < 0.0f) {
                if (obj->behaviorId == 1 && otherHit->unk34 < 0.0f) {
                    ratio = 1.0f;
                    otherRatio = 0.0f;
                } else {
                    ratio = 0.0f;
                    otherRatio = 1.0f;
                }
            } else if (otherHit->unk34 < 0.0f) {
                if (other->behaviorId == 1 && hit->unk34 < 0.0f) {
                    ratio = 0.0f;
                    otherRatio = 1.0f;
                } else {
                    ratio = 1.0f;
                    otherRatio = 0.0f;
                }
            } else {
                dist = hit->unk34 + otherHit->unk34;
                ratio = hit->unk34 / dist;
                otherRatio = otherHit->unk34 / dist;
            }
            dx = otherHit->pos.x - hit->pos.x;
            dy = otherHit->pos.y - hit->pos.y;
            dz = otherHit->pos.z - hit->pos.z;
            radius = hit->radius + otherHit->radius;
            if (obj->behaviorId == 1 && otherHit->spheres != NULL) {
                hitAccumulatePlayerSlide(obj, hit, other, otherHit);
            } else if (other->behaviorId == 1 && hit->spheres != NULL) {
                hitAccumulatePlayerSlide(other, otherHit, obj, hit);
            } else if (hit->shape == 2 || otherHit->shape == 2) {
                dist = sqrtf((dx * dx) + (dz * dz));
                if (dist != 0.0f) {
                    scale = (radius / dist) - 1.0f;
                    dx *= scale;
                    dz *= scale;
                }
                if (ratio > 0.0f) {
                    hitMoveCollidedObject(obj, hit, hit->pos.x, hit->prevPos.y, hit->pos.z, hit->pos.x - (dx * ratio),
                                        hit->pos.y, hit->pos.z - (dz * ratio));
                }
                if (otherRatio > 0.0f) {
                    hitMoveCollidedObject(other, otherHit, otherHit->pos.x, otherHit->prevPos.y, otherHit->pos.z,
                                        otherHit->pos.x + (dx * otherRatio), otherHit->pos.y,
                                        otherHit->pos.z + (dz * otherRatio));
                }
            } else {
                dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                if (dist != 0.0f) {
                    scale = (radius / dist) - 1.0f;
                    dx *= scale;
                    dy *= scale;
                    dz *= scale;
                }
                if (ratio > 0.0f) {
                    hitMoveCollidedObject(obj, hit, hit->pos.x, hit->pos.y, hit->pos.z, hit->pos.x - (dx * ratio),
                                        hit->pos.y - (dy * ratio), hit->pos.z - (dz * ratio));
                }
                if (otherRatio > 0.0f) {
                    hitMoveCollidedObject(other, otherHit, otherHit->pos.x, otherHit->pos.y, otherHit->pos.z,
                                        otherHit->pos.x + (dx * otherRatio), otherHit->pos.y + (dy * otherRatio),
                                        otherHit->pos.z + (dz * otherRatio));
                }
            }
            hit->flags |= 0x20;
            hit->unk3C = (s32) other;
            otherHit->flags |= 0x20;
            otherHit->unk3C = (s32) obj;
            break;
    }
}

void hitMoveCollidedObject(Object *obj, HitState *hit, f32 prevX, f32 prevY, f32 prevZ, f32 x, f32 y, f32 z) {
    s32 blockX;
    s32 blockY;
    s32 blockZ;
    f32 prevDx;
    f32 prevDy;
    f32 prevDz;
    f32 dx;
    f32 dy;
    f32 dz;
    HitMover *mover;
    HitBlockDim *dim;

    prevDx = prevX - hit->prevPos.x;
    prevDy = prevY - hit->prevPos.y;
    prevDz = prevZ - hit->prevPos.z;
    dx = x - hit->pos.x;
    dy = y - hit->pos.y;
    dz = z - hit->pos.z;
    hit->prevPos.x += prevDx;
    hit->prevPos.y += prevDy;
    hit->prevPos.z += prevDz;
    hit->pos.x += dx;
    hit->pos.y += dy;
    hit->pos.z += dz;
    if (obj->behaviorId == 2) {
        mover = (HitMover *) obj->racer;
        mover->pos.x += dx;
        mover->pos.y += dy;
        mover->pos.z += dz;
        mover->prevPos.x += prevDx;
        mover->prevPos.y += prevDy;
        mover->prevPos.z += prevDz;
    }
    /* The original adds dx to all three coordinates. */
    obj->segment.trans.x_position += dx;
    obj->segment.trans.y_position += dx;
    obj->segment.trans.z_position += dx;
    if (OBJ_FIELD(obj, s16, 0x2E) == -1) {
        OBJ_FIELD(obj, s16, 0x2E) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                                  obj->segment.trans.z_position);
    } else {
        blockX = obj->segment.trans.x_position;
        blockY = obj->segment.trans.y_position;
        blockZ = obj->segment.trans.z_position;
        dim = trackBlockDim(OBJ_FIELD(obj, s16, 0x2E));
        if (blockX > dim->maxX || blockX < dim->minX || blockY > dim->maxY || blockY < dim->minY ||
            blockZ > dim->maxZ || blockZ < dim->minZ) {
            OBJ_FIELD(obj, s16, 0x2E) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                                      obj->segment.trans.z_position);
        }
    }
}

s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY, Object **players) {
    f32 distances[8];
    Object **list;
    Object *obj;
    HitPlayerState *player;
    s32 numHits;
    s32 i;
    s32 j;
    f32 delta;
    f32 dist;
    s32 count;
    f32 dz;
    f32 distSq;
    f32 dy;
    f32 temp;

    numHits = 0;
    radius *= radius;
    list = objGetPlayerlist(&count);
    if (count > 0) {
        do {
            obj = *list++;
            player = (HitPlayerState *) obj->racer;
            if (player->playerIndex >= 0 && player->playerIndex < 4) {
                delta = obj->segment.trans.x_position - x;
                dz = obj->segment.trans.z_position - z;
                distSq = (delta * delta) + (dz * dz);
                dist = distSq;
                if (!ignoreY) {
                    dy = obj->segment.trans.y_position - y;
                    dist += dy * dy;
                }
                if (dist < radius) {
                    distances[numHits] = sqrtf(dist);
                    players[numHits] = obj;
                    numHits++;
                }
            }
            count--;
        } while (count > 0);
        for (i = numHits - 1; i > 0; i--) {
            j = 0;
            do {
                if (distances[j + 1] < distances[j]) {
                    temp = distances[j];
                    obj = players[j];
                    distances[j] = distances[j + 1];
                    players[j] = players[j + 1];
                    distances[j + 1] = temp;
                    players[j + 1] = obj;
                }
                j++;
            } while (j < i);
        }
    }
    return numHits;
}

s32 hitPlayerKilledPlayer(Object *killer, Object *victim) {
    HitPlayerState *killerState;
    HitPlayerState *victimState;
    HitMultiPlayer *scores;

    if (multiPlayerGame && killer->behaviorId == 1 && victim->behaviorId == 1) {
        scores = (HitMultiPlayer *) multiPlayer;
        killerState = (HitPlayerState *) killer->racer;
        victimState = (HitPlayerState *) victim->racer;
        scores[killerState->playerIndex].kills[victimState->playerIndex]++;
        scores[victimState->playerIndex].deaths[killerState->playerIndex]++;
        if ((multiGameType & 0x30) == 0x30) {
            scores[victimState->playerIndex].lives--;
        }
        if (killer != victim) {
            scores[killerState->playerIndex].score++;
        } else {
            scores[killerState->playerIndex].score--;
        }
        instQueueMsg(killerState, 0x9F);
        return TRUE;
    }
    return FALSE;
}

Object **hitGetHitModels(s32 *count) {
    *count = D_801047E0_B1750;
    return D_801047E4_B1754;
}

void hitModelInit(Object *obj) {
    HitObject5C *state;

    state = OBJ_5C(obj);
    if (OBJ_HIT_MODEL_INDEX(obj) >= 0) {
        state->modelIndex = OBJ_HIT_MODEL_INDEX(obj);
    } else {
        state->modelIndex = OBJ_MODEL_INDEX(obj);
    }
    hitUpdateModelMatrices(obj, TRUE);
    hitUpdateModelMatrices(obj, TRUE);
    hitUpdateModelBounds(obj);
}

void hitModelsTick(void) {
    s32 i;
    Object *obj;
    HitObject5C *state;

    for (i = 0; i < D_801047E0_B1750; i++) {
        obj = D_801047E4_B1754[i];
        state = OBJ_5C(obj);
        if (OBJ_HIT_MODEL_INDEX(obj) >= 0) {
            state->modelIndex = OBJ_HIT_MODEL_INDEX(obj);
        } else {
            state->modelIndex = OBJ_MODEL_INDEX(obj);
        }
        hitUpdateModelMatrices(obj, FALSE);
        if (state->moved) {
            hitUpdateModelBounds(obj);
        }
        state->saved = 0;
        state->contactCount = 0;
        state->damage = 0;
        state->touched = 0;
    }
}

void hitUpdateModelMatrices(Object *obj, s32 force) {
    HitObject5C *state;
    ObjectTransform trans;

    state = OBJ_5C(obj);
    if (obj->segment.trans.x_position != state->pos.x || obj->segment.trans.y_position != state->pos.y ||
        obj->segment.trans.z_position != state->pos.z || obj->segment.trans.rotation.y_rotation != state->rotY ||
        obj->segment.trans.rotation.x_rotation != state->rotX ||
        obj->segment.trans.rotation.z_rotation != state->rotZ) {
        state->moved = TRUE;
    } else {
        state->moved = FALSE;
    }
    if (state->moved || force) {
        state->matrixIndex ^= 1;
        obj->segment.trans.rotation.y_rotation &= ~0xF;
        obj->segment.trans.rotation.x_rotation &= ~0xF;
        obj->segment.trans.rotation.z_rotation &= ~0xF;
        trans.x_position = -obj->segment.trans.x_position;
        trans.y_position = -obj->segment.trans.y_position;
        trans.z_position = -obj->segment.trans.z_position;
        trans.scale = 1.0f / obj->segment.trans.scale;
        trans.rotation.z_rotation = -obj->segment.trans.rotation.z_rotation;
        trans.rotation.x_rotation = -obj->segment.trans.rotation.x_rotation;
        trans.rotation.y_rotation = -obj->segment.trans.rotation.y_rotation;
        matrix_XYZ_YPR_SCL(&trans, state->worldToModel[state->matrixIndex]);
        matrix_SCL_RPY_XYZ(&obj->segment.trans, state->modelToWorld[state->matrixIndex]);
    }
}

void hitUpdateModelBounds(Object *obj) {
    HitObject5C *state;
    HitModelInstance *instance;
    f32 *mtx;
    s32 i;
    s32 j;
    s32 k;
    f32 *min;
    f32 *max;
    f32 a;
    f32 b;
    s16 modelMin[3];
    s16 modelMax[3];

    state = OBJ_5C(obj);
    instance = OBJ_MODELS(obj)[state->modelIndex];
    mtx = &state->modelToWorld[state->matrixIndex][0][0];
    min = state->min.f;
    max = state->max.f;
    min[0] = mtx[12];
    min[1] = mtx[13];
    min[2] = mtx[14];
    max[0] = min[0];
    max[1] = min[1];
    max[2] = min[2];
    modelMin[0] = (f32) instance->bounds.minX;
    modelMin[1] = (f32) instance->bounds.minY;
    modelMin[2] = (f32) instance->bounds.minZ;
    modelMax[0] = (f32) instance->bounds.maxX;
    modelMax[1] = (f32) instance->bounds.maxY;
    modelMax[2] = (f32) instance->bounds.maxZ;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            k = j * 4 + i;
            a = mtx[k] * modelMin[j];
            b = mtx[k] * modelMax[j];
            if (a < b) {
                min[i] += a;
                max[i] += b;
            } else {
                min[i] += b;
                max[i] += a;
            }
        }
    }
}

void hitTransformBox(Matrix m, f32 *min, f32 *max) {
    f32 newMin[4];
    s32 i;
    f32 newMax[4];
    s32 j;
    s32 k;
    f32 a;
    f32 b;

    newMin[0] = 0.0f;
    newMin[1] = 0.0f;
    newMin[2] = 0.0f;
    newMin[3] = 1.0f;
    newMax[0] = 0.0f;
    newMax[1] = 0.0f;
    newMax[2] = 0.0f;
    newMax[3] = 1.0f;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            k = j * 4 + i;
            a = m[0][k] * min[j];
            b = m[0][k] * max[j];
            if (a < b) {
                newMin[i] += a;
                newMax[i] += b;
            } else {
                newMin[i] += b;
                newMax[i] += a;
            }
        }
    }
    min[0] = newMin[0];
    min[1] = newMin[1];
    min[2] = newMin[2];
    max[0] = newMax[0];
    max[1] = newMax[1];
    max[2] = newMax[2];
}

void hitMakePolylist(Vec3f *min, Vec3f *max, s32 ignoreFlags, s32 forceFlags, Object *ignore) {
    s32 i;
    Object *objects[16];
    s32 minX;
    s32 minY;
    s32 minZ;
    s32 maxX;
    s32 maxY;
    f32 distances[16];
    s32 maxZ;
    s32 k;
    s32 first;
    s32 last;
    f32 boxMin[4];
    f32 boxMax[4];
    s32 j;
    s32 slot;
    s32 n;
    s32 count;
    s32 polyMask;
    s32 ledges;
    s32 inside;
    s32 mask;
    Object *obj;
    HitObject5C *state;
    HitModelInstance *instance;
    HitModel *model;
    HitCollision *collision;
    LevelHitCounts *level;
    HitBatch *batch;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 masks[16];

    level = (LevelHitCounts *) levelGetLevel();
    count = 0;
    for (n = 0; n < D_801047E0_B1750; n++) {
        obj = D_801047E4_B1754[n];
        if (obj != ignore && (OBJ_HIT(obj)->flags & 1)) {
            state = OBJ_5C(obj);
            for (i = 0, inside = TRUE; i < 3 && inside; i++) {
                if (min->f[i] < state->min.f[i] && max->f[i] < state->min.f[i]) {
                    inside = FALSE;
                } else if (min->f[i] > state->max.f[i] && max->f[i] > state->max.f[i]) {
                    inside = FALSE;
                }
            }
            if (inside && count < 16) {
                dx = state->min.x - min->x;
                dy = state->min.y - min->y;
                dz = state->min.z - min->z;
                objects[count] = obj;
                distances[count] = (dx * dx) + (dy * dy) + (dz * dz);
                slot = count;
                while (slot > 0 && distances[slot] < distances[slot - 1]) {
                    dx = distances[slot];
                    distances[slot] = distances[slot - 1];
                    distances[slot - 1] = dx;
                    obj = objects[slot];
                    objects[slot] = objects[slot - 1];
                    objects[slot - 1] = obj;
                    slot--;
                }
                count++;
                if (count >= 16) {
                    n = D_801047E0_B1750;
                }
            }
        }
    }
    for (i = 0; i < count; i++) {
        obj = objects[i];
        state = OBJ_5C(obj);
        instance = OBJ_MODELS(obj)[state->modelIndex];
        boxMin[0] = min->x;
        boxMin[1] = min->y;
        boxMin[2] = min->z;
        boxMin[3] = 1.0f;
        boxMax[0] = max->x;
        boxMax[1] = max->y;
        boxMax[2] = max->z;
        boxMax[3] = 1.0f;
        hitTransformBox(state->worldToModel[state->matrixIndex], boxMin, boxMax);
        minX = boxMin[0];
        minY = boxMin[1];
        minZ = boxMin[2];
        maxX = boxMax[0];
        maxY = boxMax[1];
        maxZ = boxMax[2];
        masks[i] = hitGetModCompareMask(&instance->bounds, minX, minY, minZ, maxX, maxY, maxZ);
    }
    if (ignoreFlags == -1) {
        ledges = TRUE;
    } else {
        ledges = FALSE;
    }
    D_801047F0_B1760 = 0;
    for (i = 0; i < count; i++) {
        obj = objects[i];
        state = OBJ_5C(obj);
        instance = OBJ_MODELS(obj)[state->modelIndex];
        model = instance->model;
        if (instance->collision != NULL) {
            collision = instance->collision;
        } else {
            collision = model->collision;
        }
        mask = masks[i];
        D_801047F4_B1764[D_801047F0_B1760] = (s32) obj & 0x7FFFFFFF;
        D_801047F0_B1760++;
        for (j = 0; j < model->batchCount; j++) {
            batch = &model->batches[j];
            first = batch[0].facesOffset;
            last = batch[1].facesOffset;
            if (!(batch->flags & forceFlags) && !ledges && (batch->flags & ignoreFlags)) {
                first = last;
            }
            for (k = first; k < last; k++) {
                polyMask = collision->masks[k] & mask;
                if (ledges) {
                    if ((collision->edgeBits[k] & 0x38) && (polyMask & 0xFF) && (polyMask & 0xFF00)) {
                        D_801047F4_B1764[D_801047F0_B1760] = (s32) &collision->facets[k];
                        D_801047F8_B1768[D_801047F0_B1760] = j;
                        D_801047FC_B176C[D_801047F0_B1760] = k;
                        D_801047F0_B1760++;
                    }
                } else if (obj->behaviorId == 55) {
                    if ((polyMask & 0xFF) && (polyMask & 0xFF00)) {
                        D_801047F4_B1764[D_801047F0_B1760] = (s32) &collision->facets[k];
                        D_801047F8_B1768[D_801047F0_B1760] = j;
                        D_801047FC_B176C[D_801047F0_B1760] = k;
                        D_801047F0_B1760++;
                    }
                } else if ((polyMask & 0xFF) && (polyMask & 0xFF00) && (polyMask & 0xFF0000)) {
                    D_801047F4_B1764[D_801047F0_B1760] = (s32) &collision->facets[k];
                    D_801047F8_B1768[D_801047F0_B1760] = j;
                    D_801047FC_B176C[D_801047F0_B1760] = k;
                    D_801047F0_B1760++;
                }
                if (D_801047F0_B1760 >= level->polyCount) {
                    j = model->batchCount;
                    k = last;
                    i = count;
                }
            }
        }
    }
}

s32 hitPolyPlaneTest(Object *obj, Vec3f *start, Vec3f *end, HitIntersect *result, f32 radius, u16 surface, f32 margin) {
    Object *hitObj;
    HitObject5C *state;
    s32 i;
    s32 j;
    HitModel *model;
    HitCollision *collision;
    HitModelInstance *instance;
    HitFacet *facet;
    Matrix *mtx;
    f32 plane[4];
    f32 pos[3];
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
    f32 endDist;
    f32 startDist;
    f32 edgeDist;
    f32 *coeffs;
    s32 inside;
    s32 index;
    s32 entry; /* also the inverted normal bit of an edge plane */
    f32 t; /* position along the path, also an edge plane's X coefficient and a length */
    f32 x;
    f32 y;
    f32 z;
    f32 localX;
    f32 localY;
    f32 localZ;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 scale;
    u8 matrixIndex;
    u8 previousIndex;
    HitContact *contact;
    s32 found;
    f32 b;
    f32 c;
    f32 e;
    s16 angle;

    found = FALSE;
    for (i = 0; i < D_801047F0_B1760; i++) {
        entry = D_801047F4_B1764[i];
        if (entry > 0) {
            /* An object. The facets after it belong to this object. */
            hitObj = (Object *) (entry | 0x80000000);
            state = OBJ_5C(hitObj);
            instance = OBJ_MODELS(hitObj)[state->modelIndex];
            model = instance->model;
            if (instance->collision != NULL) {
                collision = instance->collision;
            } else {
                collision = model->collision;
            }
            previousIndex = state->matrixIndex ^ 1;
            mtx = &state->worldToModel[state->matrixIndex];
            matrixIndex = state->matrixIndex;
            scale = hitObj->segment.trans.scale;
            margin /= scale;
            if (hitObj->behaviorId == 55) {
                pos[0] = start->x;
                pos[1] = start->y;
                pos[2] = start->z;
                hitBridgeMoveY(hitObj, &pos[0], &pos[1], &pos[2]);
            } else if (state->moved) {
                mathMtxXFMF(state->worldToModel[previousIndex], start->x, start->y, start->z, &dx, &dy, &dz);
                mathMtxXFMF(state->modelToWorld[matrixIndex], dx, dy, dz, &pos[0], &pos[1], &pos[2]);
            } else {
                pos[0] = start->x;
                pos[1] = start->y;
                pos[2] = start->z;
            }
        } else if (hitObj != obj) {
            facet = (HitFacet *) entry;
            index = facet->basePlane * 4;
            coeffs = (f32 *) collision->planes;
            matrixTransposeVectorMultiply(*mtx, (Vec4f *) &coeffs[index], (Vec4f *) plane);
            nx = plane[0];
            ny = plane[1];
            nz = plane[2];
            d = plane[3];
            nx *= scale;
            ny *= scale;
            nz *= scale;
            d *= scale;
            d -= radius;
            endDist = (nz * end->z) + ((nx * end->x) + (ny * end->y)) + d;
            if (endDist < 0.0f) {
                startDist = (nx * pos[0]) + (ny * pos[1]) + (nz * pos[2]) + d;
                if (startDist >= 0.0f) {
                    x = end->x - pos[0];
                    y = end->y - pos[1];
                    z = end->z - pos[2];
                    t = startDist / (startDist - endDist);
                    dx = x * t;
                    dy = y * t;
                    dz = z * t;
                    x = pos[0] + dx - (radius * nx);
                    y = pos[1] + dy - (radius * ny);
                    z = pos[2] + dz - (radius * nz);
                    mathMtxXFMF(*mtx, x, y, z, &localX, &localY, &localZ);
                    for (inside = TRUE, j = 0; j < 3 && inside; j++) {
                        index = facet->edgePlanes[j];
                        entry = index & 0x8000;
                        index ^= entry;
                        index *= 4;
                        coeffs = &((f32 *) collision->planes)[index];
                        t = coeffs[0];
                        b = coeffs[1];
                        c = coeffs[2];
                        e = coeffs[3];
                        edgeDist = (t * localX) + (b * localY) + (c * localZ) + e;
                        if (entry) {
                            edgeDist = -edgeDist;
                        }
                        if (margin < edgeDist) {
                            inside = FALSE;
                        }
                    }
                    if (inside) {
                        result->distanceSquared = (dx * dx) + (dy * dy) + (dz * dz);
                        found = TRUE;
                        if (surface & 0x81) {
                            if (surface & 1) {
                                radius += 0.1f;
                                end->x = (radius * nx) + x;
                                end->y = (radius * ny) + y;
                                end->z = (radius * nz) + z;
                            } else {
                                endDist = 0.1f - endDist;
                                end->x += endDist * nx;
                                end->y += endDist * ny;
                                end->z += endDist * nz;
                            }
                            result->normal.x = nx;
                            result->normal.y = ny;
                            result->normal.z = nz;
                            if (ny >= 0.707f) {
                                result->hitFlags |= 0x10;
                            } else if (ny <= -0.866f) {
                                result->hitFlags |= 0x40;
                            } else {
                                result->hitFlags |= 0x20;
                            }
                        } else if (ny >= 0.707f) {
                            end->y = (-((nz * end->z) + (nx * end->x) + d) / ny) + 0.1f;
                            result->normal.x = nx;
                            result->normal.y = ny;
                            result->normal.z = nz;
                            result->hitFlags |= 0x10;
                        } else if (ny <= -0.866f) {
                            endDist = 0.1f - endDist;
                            end->x += endDist * nx;
                            end->y += endDist * ny;
                            end->z += endDist * nz;
                            result->hitFlags |= 0x40;
                        } else {
                            d = -endDist;
                            x = end->x + (d * nx);
                            y = end->y + (d * ny);
                            z = end->z + (d * nz);
                            dx = end->x - x;
                            dy = end->y - y;
                            dz = end->z - z;
                            angle = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
                            dx = Cosf(angle);
                            if (dx != 0.0f) {
                                endDist = (d + 0.1f) / dx;
                                t = sqrtf((nx * nx) + (nz * nz));
                                end->x += endDist * (nx / t);
                                end->z += endDist * (nz / t);
                            } else {
                                end->x = x;
                                end->y = y;
                                end->z = z;
                            }
                            result->hitFlags |= 0x20;
                        }
                        result->edgeNormal.x = nx;
                        result->edgeNormal.y = ny;
                        result->edgeNormal.z = nz;
                        result->surfaceType = 0;
                        result->batchFlags = model->batches[D_801047F8_B1768[i]].flags;
                        if (result->obj != hitObj) {
                            result->obj = hitObj;
                            result->objectCount++;
                        }
                        if (obj != NULL) {
                            if (state->contacts != NULL && (result->hitFlags & 0x10) && state->contactCount < 10) {
                                contact = &state->contacts[state->contactCount];
                                mathMtxXFMF(*mtx, end->x, end->y, end->z, &contact->pos.x, &contact->pos.y, &contact->pos.z);
                                contact->velocity.x = obj->segment.unk1C;
                                contact->velocity.y = obj->segment.unk20;
                                contact->velocity.z = obj->segment.unk24;
                                contact->surface = surface;
                                state->contactCount++;
                            }
                            if (obj->behaviorId == 0xA4) {
                                state->damage += 0x2D00;
                            } else if (obj->behaviorId == 0xA5) {
                                state->damage += 0xF00;
                            } else if (obj->behaviorId == 0xAC || obj->behaviorId == 0xAA) {
                                state->damage += OBJ_HIT(obj)->damage;
                            }
                            state->touched = 1;
                        }
                        i = D_801047F0_B1760;
                    }
                }
            }
        }
    }
    return found;
}

s32 hitPolyEdgeTest(Vec3f *start, Vec3f *end, HitIntersect *result, f32 radius, u16 surface) {
    Object *obj;
    HitObject5C *state;
    HitModelInstance *instance;
    HitModel *model;
    HitEdge *edge;
    f32 tNear;
    f32 tFar;
    Vec3f pos;
    Vec3f dir;
    f32 length;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
    f32 dist;
    f32 t;
    f32 px;
    f32 py;
    f32 pz;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 x;
    f32 y;
    f32 z;
    s32 i;
    s32 found;
    s16 angle;
    u8 previousIndex;
    u8 matrixIndex;

    obj = NULL;
    found = FALSE;
    for (i = 0; i < D_80104804_B1774; i++) {
        if (obj != D_80104800_B1770[i].obj) {
            obj = D_80104800_B1770[i].obj;
            state = OBJ_5C(obj);
            instance = OBJ_MODELS(obj)[state->modelIndex];
            model = instance->model;
            previousIndex = state->matrixIndex ^ 1;
            matrixIndex = state->matrixIndex;
            if (obj->behaviorId == 55) {
                pos.x = start->x;
                pos.y = start->y;
                pos.z = start->z;
                hitBridgeMoveY(obj, &pos.x, &pos.y, &pos.z);
            } else if (state->moved) {
                mathMtxXFMF(state->worldToModel[previousIndex], start->x, start->y, start->z, &dx, &dy, &dz);
                mathMtxXFMF(state->modelToWorld[matrixIndex], dx, dy, dz, &pos.x, &pos.y, &pos.z);
            } else {
                pos.x = start->x;
                pos.y = start->y;
                pos.z = start->z;
            }
            dx = end->x - pos.x;
            dy = end->y - pos.y;
            dz = end->z - pos.z;
            length = (dx * dx) + (dy * dy) + (dz * dz);
            if (length > 0.0f) {
                length = sqrtf(length);
                dir.f[0] = dx / length;
                dir.f[1] = dy / length;
                dir.f[2] = dz / length;
            }
        }
        if (length > 0.0f) {
            edge = &D_80104800_B1770[i];
            if (trackCylinderIntersect(&pos, &dir, &edge->start, &edge->dir, radius, &tNear, &tFar) && tNear >= 0.0f &&
                tNear <= length) {
                x = (dir.f[0] * tNear) + pos.x;
                y = (dir.f[1] * tNear) + pos.y;
                z = (dir.f[2] * tNear) + pos.z;
                dx = x - edge->start.x;
                dy = y - edge->start.y;
                dz = z - edge->start.z;
                t = ((dx * edge->dir.f[0]) + (dy * edge->dir.f[1]) + (dz * edge->dir.f[2])) /
                    ((edge->dir.f[0] * edge->dir.f[0]) + (edge->dir.f[1] * edge->dir.f[1]) + (edge->dir.f[2] * edge->dir.f[2]));
                if (t >= 0.0f && t <= edge->length) {
                    dx = (edge->dir.f[0] * t) + edge->start.x;
                    dy = (edge->dir.f[1] * t) + edge->start.y;
                    dz = (edge->dir.f[2] * t) + edge->start.z;
                    nx = x - dx;
                    ny = y - dy;
                    nz = z - dz;
                    found = TRUE;
                }
            }
            if (!found && trackSphereIntersect(&pos, &dir, &edge->start, radius, &tNear, &tFar) && tNear >= 0.0f &&
                tNear <= length) {
                x = (dir.f[0] * tNear) + pos.x;
                y = (dir.f[1] * tNear) + pos.y;
                z = (dir.f[2] * tNear) + pos.z;
                nx = x - edge->start.x;
                ny = y - edge->start.y;
                nz = z - edge->start.z;
                found = TRUE;
            }
            if (!found && trackSphereIntersect(&pos, &dir, &edge->end, radius, &tNear, &tFar) && tNear >= 0.0f &&
                tNear <= length) {
                x = (dir.f[0] * tNear) + pos.x;
                y = (dir.f[1] * tNear) + pos.y;
                z = (dir.f[2] * tNear) + pos.z;
                nx = x - edge->end.x;
                ny = y - edge->end.y;
                nz = z - edge->end.z;
                found = TRUE;
            }
            if (found) {
                nx /= radius;
                ny /= radius;
                nz /= radius;
                d = -((x * nx) + (y * ny) + (z * nz));
                dist = (nx * end->f[0]) + (ny * end->f[1]) + (nz * end->f[2]) + d;
                if (surface & 0x81) {
                    if (surface & 1) {
                        end->x = x;
                        end->y = y;
                        end->z = z;
                    } else {
                        dist = 0.1f - dist;
                        end->x += dist * nx;
                        end->y += dist * ny;
                        end->z += dist * nz;
                    }
                    result->normal.x = nx;
                    result->normal.y = ny;
                    result->normal.z = nz;
                    if (ny >= 0.707f) {
                        result->hitFlags |= 0x10;
                    } else if (ny <= -0.866f) {
                        result->hitFlags |= 0x40;
                    } else {
                        result->hitFlags |= 0x20;
                    }
                } else if (ny >= 0.707f) {
                    end->y = (-((nx * end->f[0]) + (nz * end->f[2]) + d) / ny) + 0.1f;
                    result->normal.x = nx;
                    result->normal.y = ny;
                    result->normal.z = nz;
                    result->hitFlags |= 0x10;
                } else if (ny <= -0.866f) {
                    dist = 0.1f - dist;
                    end->x += dist * nx;
                    end->y += dist * ny;
                    end->z += dist * nz;
                    result->hitFlags |= 0x40;
                } else {
                    t = -dist;
                    px = end->x + (t * nx);
                    py = end->y + (t * ny);
                    pz = end->z + (t * nz);
                    dx = end->x - px;
                    dy = end->y - py;
                    dz = end->z - pz;
                    angle = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
                    dx = Cosf(angle);
                    if (dx != 0.0f) {
                        dist = (t + 0.1f) / dx;
                        d = sqrtf((nx * nx) + (nz * nz));
                        x = nx / d;
                        z = nz / d;
                        end->x += dist * x;
                        end->z += dist * z;
                    } else {
                        end->x = px;
                        end->y = py;
                        end->z = pz;
                    }
                    result->hitFlags |= 0x20;
                }
                result->distanceSquared = tNear * tNear;
                result->edgeNormal.x = nx;
                result->edgeNormal.y = ny;
                result->edgeNormal.z = nz;
                result->surfaceType = 0;
                result->batchFlags = model->batches[edge->batchIndex].flags;
                result->unk26 = edge->unk2E;
                if (result->obj != obj) {
                    result->obj = obj;
                    result->objectCount++;
                }
                i = D_80104804_B1774;
            }
        }
    }
    return found;
}

void hitPolyEdgeBuffer(void) {
    Object *obj;
    HitObject5C *state;
    Vertex *v0;
    Vertex *v1;
    HitModelInstance *instance;
    HitModel *model;
    HitCollision *collision;
    Triangle *triangle;
    Vertex *vertices;
    HitEdge *edge;
    LevelHitCounts *level;
    Matrix *mtx;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 i;
    s32 j;
    s32 k;
    s32 mask;
    s32 polyIndex;
    s32 batchIndex;
    Object *hitObj;

    level = (LevelHitCounts *) levelGetLevel();
    D_80104804_B1774 = 0;
    for (i = 0; i < D_801047F0_B1760; i++) {
        if (D_801047F4_B1764[i] > 0) {
            hitObj = (Object *) (D_801047F4_B1764[i] | 0x80000000);
            obj = hitObj;
            state = OBJ_5C(obj);
            instance = OBJ_MODELS(obj)[state->modelIndex];
            model = instance->model;
            if (instance->collision != NULL) {
                collision = instance->collision;
            } else {
                collision = model->collision;
            }
            mtx = &state->modelToWorld[state->matrixIndex];
        } else {
            batchIndex = D_801047F8_B1768[i];
            polyIndex = D_801047FC_B176C[i];
            triangle = &model->triangles[polyIndex];
            vertices = &instance->vertices[model->batches[batchIndex].verticesOffset];
            for (j = 0; j < 3; j++) {
                mask = 1 << j;
                if (collision->edgeBits[polyIndex] & mask) {
                    edge = &D_80104800_B1770[D_80104804_B1774];
                    k = j + 1;
                    if (k >= 3) {
                        k = 0;
                    }
                    v0 = &vertices[triangle->verticesArray[j + 1]];
                    v1 = &vertices[triangle->verticesArray[k + 1]];
                    mathMtxXFMF(*mtx, v0->x, v0->y, v0->z, &edge->start.x, &edge->start.y, &edge->start.z);
                    mathMtxXFMF(*mtx, v1->x, v1->y, v1->z, &edge->end.x, &edge->end.y, &edge->end.z);
                    dx = edge->end.x - edge->start.x;
                    dy = edge->end.y - edge->start.y;
                    dz = edge->end.z - edge->start.z;
                    edge->length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                    if (edge->length > 0.0f) {
                        edge->dir.x = dx / edge->length;
                        edge->dir.y = dy / edge->length;
                        edge->dir.z = dz / edge->length;
                        edge->obj = obj;
                        edge->batchIndex = D_801047F8_B1768[i];
                        edge->unk2E = 0;
                        if (model->triangles[polyIndex].flags & (mask << 2)) {
                            edge->unk2E = 1;
                        }
                        D_80104804_B1774++;
                        if (D_80104804_B1774 >= level->edgeCount) {
                            i = D_801047F0_B1760;
                            j = 3;
                        }
                    }
                }
            }
        }
    }
}

s32 hitNearestIntersection(Object *obj, Vec3f *start, Vec3f *end, HitNearestResult *result, s32 ignoreFlags) {
    Object *objects[16];
    Object *hitObj;
    HitObject5C *state;
    HitModelInstance *instance;
    HitModel *model;
    HitCollision *collision;
    HitFacet *facet;
    Vec4f *planes;
    Matrix *mtx;
    Vec4f *hitPlane;
    Vec3f *position;
    Vec3f *swap;
    Vec3f positions[16];
    Vec3f *starts[16];
    f32 nearT[16];
    Vec3f hitPos;
    Vec3f pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 edgeA;
    f32 edgeB;
    f32 edgeC;
    f32 edgeD;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 tNear;
    f32 tFar;
    f32 localX1;
    f32 localY1;
    f32 localZ1;
    f32 localX2;
    f32 localY2;
    f32 localZ2;
    f32 t;
    f32 distance;
    f32 endDistance;
    f32 startDistance;
    s32 minX;
    s32 minY;
    s32 minZ;
    s32 maxX;
    s32 maxY;
    s32 maxZ;
    Vec4f *plane;
    s32 i;
    s32 count;
    s32 j;
    s32 k;
    s32 found;
    s32 temp;
    s32 lastTri;
    s32 firstTri;
    s32 batchNumber;
    s32 inside;
    s32 masks[16];
    s32 mask;
    s32 polyMask;
    s32 batchFlags;
    HitShot *shot;
    s32 health;
    Object *owner;
    HitCounter *counter;

    count = 0;
    position = positions;
    for (i = 0; i < D_801047E0_B1750; i++) {
        hitObj = D_801047E4_B1754[i];
        if (OBJ_HIT(hitObj)->flags & 1) {
            state = OBJ_5C(hitObj);
            if (hitObj->behaviorId == 55) {
                pos.x = start->x;
                pos.y = start->y;
                pos.z = start->z;
                hitBridgeMoveY(hitObj, &pos.x, &pos.y, &pos.z);
            } else if (state->moved) {
                mathMtxXFMF(state->worldToModel[state->matrixIndex ^ 1], start->x, start->y, start->z, &dx, &dy, &dz);
                mathMtxXFMF(state->modelToWorld[state->matrixIndex], dx, dy, dz, &pos.x, &pos.y, &pos.z);
            } else {
                pos.x = start->x;
                pos.y = start->y;
                pos.z = start->z;
            }
            x1 = pos.x;
            y1 = pos.y;
            z1 = pos.z;
            x2 = end->x;
            y2 = end->y;
            z2 = end->z;
            if (trackClip3D(&x1, &y1, &z1, &x2, &y2, &z2, &state->min, &state->max, &tNear, &tFar)) {
                instance = OBJ_MODELS(hitObj)[state->modelIndex];
                mtx = &state->worldToModel[state->matrixIndex];
                mathMtxXFMF(*mtx, x1, y1, z1, &localX1, &localY1, &localZ1);
                mathMtxXFMF(*mtx, x2, y2, z2, &localX2, &localY2, &localZ2);
                minX = localX1;
                minY = localY1;
                minZ = localZ1;
                maxX = localX2;
                maxY = localY2;
                maxZ = localZ2;
                if (maxX < minX) {
                    inside = maxX;
                    maxX = minX;
                    minX = inside;
                }
                if (maxY < minY) {
                    inside = maxY;
                    maxY = minY;
                    minY = inside;
                }
                if (maxZ < minZ) {
                    inside = maxZ;
                    maxZ = minZ;
                    minZ = inside;
                }
                masks[count] = hitGetModCompareMask(&instance->bounds, minX, minY, minZ, maxX, maxY, maxZ);
                nearT[count] = tNear;
                objects[count] = hitObj;
                starts[count] = position;
                position->x = pos.x;
                position->y = pos.y;
                position->z = pos.z;
                position++;
                inside = count;
                while (inside > 0 && nearT[inside] < nearT[inside - 1]) {
                    tNear = nearT[inside];
                    nearT[inside] = nearT[inside - 1];
                    nearT[inside - 1] = tNear;
                    hitObj = objects[inside];
                    objects[inside] = objects[inside - 1];
                    objects[inside - 1] = hitObj;
                    mask = masks[inside];
                    masks[inside] = masks[inside - 1];
                    masks[inside - 1] = mask;
                    swap = starts[inside];
                    starts[inside] = starts[inside - 1];
                    starts[inside - 1] = swap;
                    inside--;
                }
                count++;
                if (count >= 16) {
                    i = D_801047E0_B1750;
                }
            }
        }
    }
    if (count == 0) {
        return FALSE;
    }
    found = FALSE;
    for (i = 0; i < count && !found; i++) {
        hitObj = objects[i];
        mask = masks[i];
        position = starts[i];
        state = OBJ_5C(hitObj);
        instance = OBJ_MODELS(hitObj)[state->modelIndex];
        model = instance->model;
        if (instance->collision != NULL) {
            collision = instance->collision;
        } else {
            collision = model->collision;
        }
        planes = collision->planes;
        mtx = &state->worldToModel[state->matrixIndex];
        mathMtxXFMF(*mtx, position->x, position->y, position->z, &localX1, &localY1, &localZ1);
        mathMtxXFMF(*mtx, end->x, end->y, end->z, &localX2, &localY2, &localZ2);
        dx = localX2 - localX1;
        dy = localY2 - localY1;
        dz = localZ2 - localZ1;
        tFar = 1.0f;
        for (batchNumber = 0; batchNumber < model->batchCount; batchNumber++) {
            temp = model->batches[batchNumber].facesOffset;
            firstTri = temp;
            lastTri = model->batches[batchNumber + 1].facesOffset;
            if (model->batches[batchNumber].flags & ignoreFlags) {
                firstTri = lastTri;
            }
            for (k = firstTri; k < lastTri; k++) {
                polyMask = collision->masks[k] & mask;
                facet = &collision->facets[k];
                inside = FALSE;
                if (hitObj->behaviorId == 55 && (polyMask & 0xFF) && (polyMask & 0xFF00)) {
                    inside = TRUE;
                } else if ((polyMask & 0xFF) && (polyMask & 0xFF00) && (polyMask & 0xFF0000)) {
                    inside = TRUE;
                }
                if (inside) {
                    plane = planes;
                    plane += facet->basePlane;
                    a = plane->x;
                    b = plane->y;
                    c = plane->z;
                    d = plane->w;
                    endDistance = (a * localX2) + (b * localY2) + (c * localZ2) + d;
                    if (endDistance < 0.0f) {
                        startDistance = (a * localX1) + (b * localY1) + (c * localZ1) + d;
                        if (startDistance >= 0.0f) {
                            t = startDistance / (startDistance - endDistance);
                            x1 = localX1 + (dx * t);
                            y1 = localY1 + (dy * t);
                            z1 = localZ1 + (dz * t);
                            inside = TRUE;
                            for (j = 0; j < 3 && inside; j++) {
                                /* The top bit means that the plane normal is inverted */
                                temp = facet->edgePlanes[j];
                                plane = planes;
                                plane += temp ^ (facet->edgePlanes[j] & 0x8000);
                                edgeA = plane->x;
                                edgeB = plane->y;
                                edgeC = plane->z;
                                edgeD = plane->w;
                                distance = (edgeA * x1) + (edgeB * y1) + (edgeC * z1) + edgeD;
                                distance = (temp & 0x8000) ? -distance : distance;
                                if (distance > 0.0f) {
                                    inside = FALSE;
                                }
                            }
                            if (inside && t < tFar) {
                                tFar = t;
                                hitPos.f[0] = x1;
                                hitPos.f[1] = y1;
                                hitPos.f[2] = z1;
                                batchFlags = model->batches[batchNumber].flags;
                                hitPlane = &planes[facet->basePlane & 0xFFFF];
                                found = TRUE;
                            }
                        }
                    }
                }
            }
        }
    }
    if (found) {
        result->obj = hitObj;
        mathMtxXFMF(state->modelToWorld[state->matrixIndex], hitPos.f[0], hitPos.f[1], hitPos.f[2], &result->pos.x,
                    &result->pos.y, &result->pos.z);
        matrixTransposeVectorMultiply(state->worldToModel[state->matrixIndex], hitPlane, &result->plane);
        result->plane.x *= hitObj->segment.trans.scale;
        result->plane.y *= hitObj->segment.trans.scale;
        result->plane.z *= hitObj->segment.trans.scale;
        result->plane.w *= hitObj->segment.trans.scale;
        dx = result->pos.x - start->x;
        dy = result->pos.y - start->y;
        dz = result->pos.z - start->z;
        result->distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        result->batchFlags = batchFlags;
        result->surfaceType = 0xFF;
        if (obj != NULL) {
            state->touched = TRUE;
            if (obj->behaviorId == 162 || obj->behaviorId == 158 || obj->behaviorId == 163 || obj->behaviorId == 168) {
                if (multiPlayerGame && obj->behaviorId == 162 && hitObj->behaviorId == 120) {
                    shot = (HitShot *) obj->racer;
                    owner = shot->owner;
                    if (owner != NULL && owner->behaviorId == 118) {
                        counter = (HitCounter *) owner->racer;
                        health = OBJ_HIT(hitObj)->damage - state->damage;
                        if (health > 0 && OBJ_HIT(obj)->damage >= health) {
                            if (hitObj->unk4A == 581) {
                                counter->unk4++;
                            } else {
                                counter->unk6++;
                            }
                            counter->unk8 = counter->unk6 - counter->unk4;
                        }
                    }
                }
                state->damage += OBJ_HIT(obj)->damage;
            }
        }
    }
    return found;
}

s32 hitGetLedgeCrossed(Vec3f *start, Vec3f *end, HitLedge *ledge, Object **ledgeObj) {
    s32 side;
    s32 crossed;
    HitObject5C *state;
    s32 j;
    HitModel *model;
    HitModelInstance *instance;
    HitCollision *collision;
    Object *obj;
    Matrix *mtx;
    s32 k;
    Vec3f from;
    Vec3f to;
    f32 dir[3];
    f32 normal[3];
    f32 temp[3];
    f32 p0[3];
    f32 p1[3];
    f32 edge[3];
    f32 divisor;
    f32 t;
    s32 entry;
    s32 polyIndex;
    s32 i;
    s32 batchIndex;
    u8 bits;
    Triangle *triangle;
    Vertex *vertices;
    Vertex *v0;
    Vertex *v1;

    crossed = 0;
    for (i = 0; i < D_801047F0_B1760 && crossed == 0; i++) {
        entry = D_801047F4_B1764[i];
        if (entry > 0) {
            obj = (Object *) (entry | 0x80000000);
            state = OBJ_5C(obj);
            instance = OBJ_MODELS(obj)[state->modelIndex];
            model = instance->model;
            if (instance->collision != NULL) {
                collision = instance->collision;
            } else {
                collision = model->collision;
            }
            mtx = &state->worldToModel[state->matrixIndex];
            mathMtxXFMF(*mtx, start->x, start->y, start->z, &from.x, &from.y, &from.z);
            mathMtxXFMF(*mtx, end->x, end->y, end->z, &to.x, &to.y, &to.z);
            dir[0] = to.x - from.x;
            dir[1] = to.y - from.y;
            dir[2] = to.z - from.z;
        } else {
            batchIndex = D_801047F8_B1768[i];
            polyIndex = D_801047FC_B176C[i];
            triangle = &model->triangles[polyIndex];
            vertices = &instance->vertices[model->batches[batchIndex].verticesOffset];
            bits = collision->edgeBits[polyIndex];
            bits >>= 3;
            if (bits & 7) {
                for (j = 0; j < 3; j++) {
                    if (bits & (1 << j)) {
                        k = j + 1;
                        if (k >= 3) {
                            k = 0;
                        }
                        v0 = &vertices[triangle->verticesArray[j + 1]];
                        v1 = &vertices[triangle->verticesArray[k + 1]];
                        p0[0] = v0->x;
                        p0[1] = v0->y;
                        p0[2] = v0->z;
                        p1[0] = v1->x;
                        p1[1] = v1->y;
                        p1[2] = v1->z;
                        edge[0] = p1[0] - p0[0];
                        edge[1] = p1[1] - p0[1];
                        edge[2] = p1[2] - p0[2];
                        temp[0] = 0.0f;
                        temp[1] = 10.0f;
                        temp[2] = 0.0f;
                        normal[0] = (temp[1] * edge[2]) - (temp[2] * edge[1]);
                        normal[1] = (temp[2] * edge[0]) - (temp[0] * edge[2]);
                        normal[2] = (temp[0] * edge[1]) - (temp[1] * edge[0]);
                        divisor = (dir[0] * normal[0]) + (dir[1] * normal[1]) + (dir[2] * normal[2]);
                        if (divisor != 0.0f) {
                            if (divisor < 0.0f) {
                                side = -1;
                            } else {
                                side = 1;
                            }
                            temp[0] = (p0[0] - from.x) * normal[0];
                            temp[1] = (p0[1] - from.y) * normal[1];
                            temp[2] = (p0[2] - from.z) * normal[2];
                            t = (temp[0] + temp[1] + temp[2]) / divisor;
                            if (t >= 0.0f && t <= 1.0f) {
                                temp[0] = (dir[0] * t) + from.x;
                                temp[1] = (dir[1] * t) + from.y;
                                temp[2] = (dir[2] * t) + from.z;
                                divisor = (edge[0] * edge[0]) + (edge[1] * edge[1]) + (edge[2] * edge[2]);
                                temp[0] = (temp[0] - p0[0]) * edge[0];
                                temp[1] = (temp[1] - p0[1]) * edge[1];
                                temp[2] = (temp[2] - p0[2]) * edge[2];
                                t = (temp[0] + temp[1] + temp[2]) / divisor;
                                if (t >= 0.0f && t <= 1.0f) {
                                    ledge->start.x = p0[0];
                                    ledge->start.y = p0[1];
                                    ledge->start.z = p0[2];
                                    ledge->end.x = p1[0];
                                    ledge->end.y = p1[1];
                                    ledge->end.z = p1[2];
                                    ledge->plane = (Vec4f *) &((f32 *) collision->planes)[collision->facets[polyIndex].basePlane * 4];
                                    ledge->position = t;
                                    *ledgeObj = obj;
                                    crossed = side;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return crossed;
}

s32 hitGetAdjacentLedge(HitLedge *ledge, HitLedge *result) {
    Object *obj;
    HitObject5C *state;
    s32 found;
    s32 i;
    HitModel *model;
    HitModelInstance *instance;
    HitCollision *collision;
    s32 j;
    s32 k;
    s32 start[3];
    s32 end[3];
    s32 polyIndex;
    s32 batchIndex;
    u8 bits;
    Triangle *triangle;
    Vertex *vertices;
    s16 *v0;
    s16 *v1;

    start[0] = ledge->start.x;
    start[1] = ledge->start.y;
    start[2] = ledge->start.z;
    end[0] = ledge->end.x;
    end[1] = ledge->end.y;
    end[2] = ledge->end.z;
    found = FALSE;
    for (i = 0; i < D_801047F0_B1760 && !found; i++) {
        if (D_801047F4_B1764[i] > 0) {
            obj = (Object *) (D_801047F4_B1764[i] | 0x80000000);
            state = OBJ_5C(obj);
            instance = OBJ_MODELS(obj)[state->modelIndex];
            model = instance->model;
            if (instance->collision != NULL) {
                collision = instance->collision;
            } else {
                collision = model->collision;
            }
        } else {
            batchIndex = D_801047F8_B1768[i];
            polyIndex = D_801047FC_B176C[i];
            triangle = &model->triangles[polyIndex];
            vertices = &instance->vertices[model->batches[batchIndex].verticesOffset];
            bits = collision->edgeBits[polyIndex];
            bits >>= 3;
            if (bits & 7) {
                for (j = 0; j < 3; j++) {
                    if (bits & (1 << j)) {
                        k = j + 1;
                        if (k >= 3) {
                            k = 0;
                        }
                        v0 = (s16 *) &vertices[triangle->verticesArray[j + 1]];
                        v1 = (s16 *) &vertices[triangle->verticesArray[k + 1]];
                        if (ledge->position < 0.5f) {
                            if (start[0] == v1[0] && start[1] == v1[1] && start[2] == v1[2]) {
                                result->start.x = v0[0];
                                result->start.y = v0[1];
                                result->start.z = v0[2];
                                result->end.x = v1[0];
                                result->end.y = v1[1];
                                result->end.z = v1[2];
                                found = TRUE;
                            }
                        } else if (end[0] == v0[0] && end[1] == v0[1] && end[2] == v0[2]) {
                            result->start.x = v0[0];
                            result->start.y = v0[1];
                            result->start.z = v0[2];
                            result->end.x = v1[0];
                            result->end.y = v1[1];
                            result->end.z = v1[2];
                            found = TRUE;
                        }
                    }
                }
            }
        }
    }
    return found;
}

void hitCrateCheck(Vec3f *min, Vec3f *max, Object *ignore) {
    s32 i;
    s32 j;
    s32 inside;
    f32 dy;
    Object *obj;
    HitObject5C *state;
    struct { s16 unk0; u8 pad2[0x1A]; s32 unk1C; } *crate;

    for (i = 0; i < D_801047E0_B1750; i++) {
        obj = D_801047E4_B1754[i];
        state = OBJ_5C(obj);
        if (obj->behaviorId == 91 && obj != ignore && state->moved && (OBJ_HIT(obj)->flags & 1)) {
            dy = obj->segment.trans.y_position - state->pos.y;
            if (dy < 0.0f) {
                j = 0;
                inside = TRUE;
                do {
                    if (min->f[j] < state->min.f[j] && max->f[j] < state->min.f[j]) {
                        inside = FALSE;
                    } else if (min->f[j] > state->max.f[j] && max->f[j] > state->max.f[j]) {
                        inside = FALSE;
                    }
                    j++;
                } while (j < 3 && inside);
                if (inside) {
                    crate = (void *) obj->racer;
                    crate->unk1C = 1;
                    crate->unk0 = -32000;
                    OBJ_HIT(obj)->flags &= ~1;
                }
            }
        }
    }
}

Object *hitSquashCheck(Vec3f *pos, f32 radius, Object *ignore, f32 *height) {
    s32 inside;
    s32 polyMask;
    s32 overlap;
    s32 axisOrFlip;
    s32 next;
    Object *result;
    HitObject5C *state;
    HitModelInstance *instance;
    HitModel *model;
    HitCollision *collision;
    HitFacet *facet;
    Matrix *mtx;
    Vec4f *planes;
    Vec3f min;
    Vec3f max;
    f32 plane[4];
    f32 p0[3];
    f32 p1[3];
    f32 edge[3];
    f32 x;
    f32 y;
    f32 z;
    f32 localX;
    f32 localY;
    f32 localZ;
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 lengthSquared;
    f32 t;
    f32 edgeDist;
    f32 localRadius;
    f32 radiusSquared;
    f32 scale;
    s16 intX;
    s16 intY;
    s16 intZ;
    s16 intRadius;
    Vertex *v0;
    Vertex *v1;
    s32 i;
    Triangle *triangle;
    Vertex *vertices;
    s32 j;
    s32 k;
    s32 m;
    s32 offset; /* First face in a batch, then the float offset of an edge plane. */
    s32 last;
    s32 found;
    Object *obj;
    f32 planeD;
    s32 mask;
    f32 *edgePlane;

    min.x = pos->x - radius;
    min.y = pos->y - radius;
    min.z = pos->z - radius;
    max.x = pos->x + radius;
    max.y = pos->y + radius;
    max.z = pos->z + radius;
    found = FALSE;
    result = NULL;
    *height = pos->y + radius;
    for (i = 0; i < D_801047E0_B1750 && !found; i++) {
        obj = D_801047E4_B1754[i];
        state = OBJ_5C(obj);
        if (obj != ignore && (OBJ_HIT(obj)->flags & 1) && (obj->behaviorId == 55 || state->moved)) {
            axisOrFlip = 0;
            overlap = TRUE;
            do {
                if (min.f[axisOrFlip] < state->min.f[axisOrFlip] && max.f[axisOrFlip] < state->min.f[axisOrFlip]) {
                    overlap = FALSE;
                } else if (min.f[axisOrFlip] > state->max.f[axisOrFlip] && max.f[axisOrFlip] > state->max.f[axisOrFlip]) {
                    overlap = FALSE;
                }
                axisOrFlip++;
            } while (axisOrFlip < 3 && overlap);
            if (overlap) {
                instance = OBJ_MODELS(obj)[state->modelIndex];
                model = instance->model;
                if (instance->collision != NULL) {
                    collision = instance->collision;
                } else {
                    collision = model->collision;
                }
                planes = collision->planes;
                mtx = &state->worldToModel[state->matrixIndex];
                scale = obj->segment.trans.scale;
                mathMtxXFMF(*mtx, pos->x, pos->y, pos->z, &posX, &posY, &posZ);
                localRadius = obj->segment.trans.scale * radius;
                radiusSquared = localRadius * localRadius;
                intX = posX;
                intRadius = localRadius;
                intY = posY;
                intZ = posZ;
                mask = hitGetModCompareMask(&instance->bounds, intX - intRadius, intY - intRadius, intZ - intRadius,
                                            intX + intRadius, intY + intRadius, intZ + intRadius);
                for (j = 0; j < model->batchCount; j++) {
                    offset = model->batches[j].facesOffset;
                    last = model->batches[j + 1].facesOffset;
                    if (model->batches[j].flags & 0x880) {
                        offset = last;
                    }
                    if (offset < last) {
                        k = offset;
                        do {
                            polyMask = collision->masks[k] & mask;
                            facet = &collision->facets[k];
                            inside = FALSE;
                            if (obj->behaviorId == 55 && (polyMask & 0xFF) && (polyMask & 0xFF00)) {
                                inside = TRUE;
                            } else if ((polyMask & 0xFF) && (polyMask & 0xFF00) && (polyMask & 0xFF0000)) {
                                inside = TRUE;
                            }
                            if (inside) {
                                matrixTransposeVectorMultiply(*mtx, &planes[facet->basePlane], (Vec4f *) plane);
                                nx = plane[0];
                                ny = plane[1];
                                nz = plane[2];
                                d = plane[3];
                                nx *= scale;
                                ny *= scale;
                                nz *= scale;
                                d *= scale;
                                if (ny < -0.707f) {
                                    x = pos->x;
                                    y = pos->y;
                                    z = pos->z;
                                    dist = (nx * x) + (ny * y) + (nz * z) + d;
                                    if (dist > -radius && dist < radius) {
                                        x -= dist * nx;
                                        y -= dist * ny;
                                        z -= dist * nz;
                                        mathMtxXFMF(*mtx, x, y, z, &localX, &localY, &localZ);
                                        for (m = 0, inside = TRUE; m < 3 && inside; m++) {
                                            /* Edge indices store the sign in bit 15. Each plane occupies four floats. */
                                            offset = facet->edgePlanes[m];
                                            axisOrFlip = offset & 0x8000;
                                            offset ^= axisOrFlip;
                                            offset *= 4;
                                            edgePlane = (f32 *) planes;
                                            edgePlane += offset;
                                            dx = edgePlane[0];
                                            dy = edgePlane[1];
                                            dz = edgePlane[2];
                                            planeD = edgePlane[3];
                                            edgeDist = (dx * localX) + (dy * localY) + (dz * localZ) + planeD;
                                            if (axisOrFlip) {
                                                edgeDist = -edgeDist;
                                            }
                                            if (edgeDist > 0.0f) {
                                                inside = FALSE;
                                            }
                                        }
                                        if (inside && y < *height) {
                                            *height = y;
                                            result = obj;
                                            found = TRUE;
                                        }
                                    }
                                    vertices = &instance->vertices[model->batches[j].verticesOffset];
                                    triangle = &model->triangles[k];
                                    for (m = 0; m < 3; m++) {
                                        next = m + 1;
                                        if (next >= 3) {
                                            next = 0;
                                        }
                                        v0 = &vertices[triangle->verticesArray[m + 1]];
                                        v1 = &vertices[triangle->verticesArray[next + 1]];
                                        p0[0] = v0->x;
                                        p0[1] = v0->y;
                                        p0[2] = v0->z;
                                        p1[0] = v1->x;
                                        p1[1] = v1->y;
                                        p1[2] = v1->z;
                                        edge[0] = p1[0] - p0[0];
                                        edge[1] = p1[1] - p0[1];
                                        edge[2] = p1[2] - p0[2];
                                        lengthSquared = (edge[0] * edge[0]) + (edge[1] * edge[1]) + (edge[2] * edge[2]);
                                        x = (posX - p0[0]) * edge[0];
                                        y = (posY - p0[1]) * edge[1];
                                        z = (posZ - p0[2]) * edge[2];
                                        t = (x + y + z) / lengthSquared;
                                        if (t >= 0.0f && t <= 1.0f) {
                                            x = p0[0] + (edge[0] * t);
                                            y = p0[1] + (edge[1] * t);
                                            z = p0[2] + (edge[2] * t);
                                            localX = posX - x;
                                            localY = posY - y;
                                            localZ = posZ - z;
                                            if ((localX * localX) + (localY * localY) + (localZ * localZ) <
                                                radiusSquared) {
                                                mathMtxXFMF(state->modelToWorld[state->matrixIndex], x, y, z, &localX, &localY,
                                                            &localZ);
                                                if (localY < *height) {
                                                    *height = localY;
                                                    result = obj;
                                                    found = TRUE;
                                                }
                                            }
                                        } else {
                                            localX = posX - p0[0];
                                            localY = posY - p0[1];
                                            localZ = posZ - p0[2];
                                            if ((localX * localX) + (localY * localY) + (localZ * localZ) <
                                                radiusSquared) {
                                                mathMtxXFMF(state->modelToWorld[state->matrixIndex], p0[0], p0[1], p0[2], &localX,
                                                            &localY, &localZ);
                                                if (localY < *height) {
                                                    *height = localY;
                                                    result = obj;
                                                    found = TRUE;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            k++;
                        } while (k != last);
                    }
                }
            }
        }
    }
    return result;
}

s32 hitGetHeights(f32 x, f32 z, s32 flags, HitHeight ***result) {
    Object *objects[16];
    Object *obj;
    HitObject5C *state;
    HitModel *model;
    HitModelInstance *instance;
    HitCollision *collision;
    HitBatch *batch;
    HitHeight **list;
    HitHeight *height;
    Vec4f *planes;
    s32 k;
    Matrix *mtx;
    Matrix *modelToWorld;
    f32 scale;
    s32 last;
    f32 plane[4];
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
    s32 first;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    s32 verticesOffset;
    HitHeight *entries;
    s32 inside;
    s32 i;
    s32 count;
    Vertex *v0;
    Vertex *v1;
    Vertex *v2;
    s32 numHeights;
    f32 slope;
    s32 j;
    Vec4f *hitPlane;

    *result = NULL;
    count = 0;
    for (j = 0; j < D_801047E0_B1750; j++) {
        obj = D_801047E4_B1754[j];
        if (OBJ_HIT(obj)->flags & 1) {
            state = OBJ_5C(obj);
            inside = FALSE;
            if (state->min.x <= x && x <= state->max.x && state->min.z <= z && z <= state->max.z) {
                inside = TRUE;
            }
            if (inside) {
                objects[count] = obj;
                count++;
            }
            if (count >= 16) {
                j = D_801047E0_B1750;
            }
        }
    }
    if (count == 0) {
        return 0;
    }
    flags |= 0x880;
    numHeights = 0;
    for (i = 0; i < count; i++) {
        obj = objects[i];
        state = OBJ_5C(obj);
        instance = OBJ_MODELS(obj)[state->modelIndex];
        model = instance->model;
        if (instance->collision != NULL) {
            collision = instance->collision;
        } else {
            collision = model->collision;
        }
        planes = collision->planes;
        mtx = &state->worldToModel[state->matrixIndex];
        modelToWorld = &state->modelToWorld[state->matrixIndex];
        scale = obj->segment.trans.scale;
        for (j = 0; j < model->batchCount; j++) {
            batch = &model->batches[j];
            first = batch[0].facesOffset;
            verticesOffset = batch->verticesOffset;
            last = batch[1].facesOffset;
            if (batch->flags & flags) {
                first = last;
            }
            for (k = first; k < last; k++) {
                hitPlane = &planes[collision->facets[k].basePlane];
                matrixTransposeVectorMultiply(*mtx, hitPlane, (Vec4f *) plane);
                slope = plane[1];
                if (slope > 0.0f) {
                    inside = FALSE;
                    ny = plane[1];
                    nx = plane[0];
                    nz = plane[2];
                    d = plane[3];
                    v0 = &(*(Vertex (*)[]) instance->vertices)[model->triangles[k].vi0 + verticesOffset];
                    v1 = &(*(Vertex (*)[]) instance->vertices)[model->triangles[k].vi1 + verticesOffset];
                    v2 = &(*(Vertex (*)[]) instance->vertices)[model->triangles[k].vi2 + verticesOffset];
                    nx *= scale;
                    ny *= scale;
                    nz *= scale;
                    d *= scale;
                    mathMtxXFMF(*modelToWorld, v0->x, v0->y, v0->z, &x0, &y0, &z0);
                    mathMtxXFMF(*modelToWorld, v1->x, v1->y, v1->z, &x1, &y1, &z1);
                    mathMtxXFMF(*modelToWorld, v2->x, v2->y, v2->z, &x2, &y2, &z2);
                    if ((((x2 - x1) * (z - z1)) <= ((z2 - z1) * (x - x1))) == (((x1 - x0) * (z - z0)) <= ((z1 - z0) * (x - x0))) &&
                        (((x0 - x2) * (z - z2)) <= ((z0 - z2) * (x - x2))) == (((x2 - x1) * (z - z1)) <= ((z2 - z1) * (x - x1)))) {
                        inside = TRUE;
                    }
                    if (inside) {
                        height = &D_80104C68_B1BD8[numHeights];
                        height->y = -(((nx * x) + (nz * z) + d) / ny);
                        height->normal.x = nx;
                        height->normal.y = ny;
                        height->normal.z = nz;
                        height->obj = obj;
                        numHeights++;
                    }
                    if (numHeights >= 20) {
                        k = last;
                        j = model->batchCount;
                        i = count;
                    }
                }
            }
        }
    }
    list = D_80104DF8_B1D68;
    entries = D_80104C68_B1BD8;
    for (i = 0; i < numHeights; i++) {
        list[i] = &entries[i];
    }
    do {
        for (i = 0, inside = TRUE; i < numHeights - 1; i++) {
            if (list[i]->y < list[i + 1]->y) {
                height = list[i];
                list[i] = list[i + 1];
                list[i + 1] = height;
                inside = FALSE;
            }
        }
    } while (!inside);
    *result = list;
    return numHeights;
}

s32 hitGetModCompareMask(HitModelBounds *bounds, s32 minX, s32 minY, s32 minZ, s32 maxX, s32 maxY, s32 maxZ) {
    s16 step;
    s16 high;
    s16 low;
    u32 i;
    s32 bit;
    s32 mask;

    if (bounds == NULL) {
        return 0;
    }
    if (maxX < bounds->minX) {
        maxX = bounds->minX;
    }
    if (minX < bounds->minX) {
        minX = bounds->minX;
    }
    if (maxY < bounds->minY) {
        maxY = bounds->minY;
    }
    if (minY < bounds->minY) {
        minY = bounds->minY;
    }
    if (maxZ < bounds->minZ) {
        maxZ = bounds->minZ;
    }
    if (minZ < bounds->minZ) {
        minZ = bounds->minZ;
    }
    if (maxX > bounds->maxX) {
        maxX = bounds->maxX;
    }
    if (minX > bounds->maxX) {
        minX = bounds->maxX;
    }
    if (maxY > bounds->maxY) {
        maxY = bounds->maxY;
    }
    if (minY > bounds->maxY) {
        minY = bounds->maxY;
    }
    if (maxZ > bounds->maxZ) {
        maxZ = bounds->maxZ;
    }
    if (minZ > bounds->maxZ) {
        minZ = bounds->maxZ;
    }
    mask = 0;
    bit = 1;
    step = ((bounds->maxX - bounds->minX) >> 3) + 1;
    high = step + bounds->minX;
    low = bounds->minX;
    for (i = 0; i < 8; i++) {
        if (high >= minX && low <= maxX) {
            mask |= bit;
        }
        high += step;
        low += step;
        bit <<= 1;
    }
    step = ((bounds->maxZ - bounds->minZ) >> 3) + 1;
    high = step + bounds->minZ;
    low = bounds->minZ;
    for (i = 0; i < 8; i++) {
        if (high >= minZ && low <= maxZ) {
            mask |= bit;
        }
        high += step;
        low += step;
        bit <<= 1;
    }
    step = ((bounds->maxY - bounds->minY) >> 3) + 1;
    high = step + bounds->minY;
    low = bounds->minY;
    for (i = 0; i < 8; i++) {
        if (high >= minY && low <= maxY) {
            mask |= bit;
        }
        high += step;
        low += step;
        bit <<= 1;
    }
    return mask;
}

void hitGetInelasticVelocity(Object *obj, Object *other, f32 *vx, f32 *vy, f32 *vz) {
    f32 scale;
    f32 otherScale;
    f32 mass;
    f32 otherMass;
    f32 total;

    if (obj != NULL && other != NULL) {
        mass = OBJ_HIT(obj)->unk34;
        otherMass = OBJ_HIT(other)->unk34;
        if (mass <= 0.0f) {
            if (otherMass <= 0.0f) {
                scale = 0.5f;
                otherScale = 0.5f;
            } else {
                scale = 1.0f;
                otherScale = 0.0f;
            }
        } else if (otherMass <= 0.0f) {
            scale = 0.0f;
            otherScale = 1.0f;
        } else {
            total = mass + otherMass;
            scale = mass / total;
            otherScale = otherMass / total;
        }
        *vx = (obj->segment.unk1C * scale) + (other->segment.unk1C * otherScale);
        *vy = (obj->segment.unk20 * scale) + (other->segment.unk20 * otherScale);
        *vz = (obj->segment.unk24 * scale) + (other->segment.unk24 * otherScale);
    } else if (obj == NULL && other == NULL) {
        *vx = 0.0f;
        *vy = 0.0f;
        *vz = 0.0f;
    } else if (obj == NULL) {
        *vx = other->segment.unk1C;
        *vy = other->segment.unk20;
        *vz = other->segment.unk24;
    } else {
        *vx = obj->segment.unk1C;
        *vy = obj->segment.unk20;
        *vz = obj->segment.unk24;
    }
}
