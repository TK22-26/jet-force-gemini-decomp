// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define objAnimSetMove rl_objAnimSetMove
#define mathDiffAngle rl_mathDiffAngle
#define amSndPlayXYZ rl_amSndPlayXYZ
#define camDistance rl_camDistance
#define camStartShake rl_camStartShake
#define objSetupObject rl_objSetupObject
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define bloodSpurtAdd rl_bloodSpurtAdd
#define sparkAdd rl_sparkAdd
#define explosionStart rl_explosionStart
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define objGetPlayerNo rl_objGetPlayerNo
#define Arctanf rl_Arctanf
#define objAnimDframe rl_objAnimDframe
#define Sinf rl_Sinf
#define objMoveXYZ rl_objMoveXYZ
#define amTuneSetFade rl_amTuneSetFade
#define mainGetNextCharacter rl_mainGetNextCharacter
#define frontGetMode rl_frontGetMode
#define mainChangeLevel rl_mainChangeLevel
#define objEnsureNotTargetted rl_objEnsureNotTargetted
#define amSndPlay rl_amSndPlay
#define amTuneSetVolume rl_amTuneSetVolume
#define amTunePlay rl_amTunePlay
#define objFreeObject rl_objFreeObject
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define trackGetFog rl_trackGetFog
#define fxAllocateCone rl_fxAllocateCone
#define trackGetBlock rl_trackGetBlock
#define Powerf rl_Powerf
#define trackNearestIntersection rl_trackNearestIntersection
#define hitVectorCheck rl_hitVectorCheck
#define fxMakeConeTextureCoords rl_fxMakeConeTextureCoords
#define fxMakeConeLength rl_fxMakeConeLength
#define partUpdateTriggers rl_partUpdateTriggers
#define camPushModelMtx rl_camPushModelMtx
#define fxDrawCone rl_fxDrawCone
#define camRestoreModelMtx rl_camRestoreModelMtx
#define fxFreeCone rl_fxFreeCone
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define texDPTextureX rl_texDPTextureX
#define camPopModelMtx rl_camPopModelMtx
#define partAdjustScaling rl_partAdjustScaling

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "audio.h"
#include "camera.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "textures.h"
#include "track.h"

#define BEHAVIOR_MANTIS_SPOT 104

#define OBJECT_MANTIS_DUST 315
#define OBJECT_MANTIS_SHARD 312
#define OBJECT_MANTIS_MISSILE 726
#define OBJECT_MANTIS_BOLT 729
#define OBJECT_MANTIS_ROCK 743

#define MODULE_MANTIS_LIGHTING 39
#define LEVEL_MANTIS_END 393
#define TUNE_MANTIS_END 53

#define MANTIS_NUM_PARTS 6
#ifdef VERSION_pal
#define MANTIS_VALUE(ntsc, pal) (pal)
#define MANTIS_FPS 50
#define MISSILE_STEER(delta) ((delta) / 7)
#else
#define MANTIS_VALUE(ntsc, pal) (ntsc)
#define MANTIS_FPS 60
#define MISSILE_STEER(delta) ((delta) >> 3)
#endif

#define MANTIS_NUM_BONES 24 // Five aim bones, three for each hidden part, and the end.
#define MANTIS_HEALTH 0xF00
#define MANTIS_HEALTH_ROCKS 0x1E00
#define MANTIS_HEALTH_HEAD 0x3200

// Part that a hit sphere belongs to.
#define PART_NONE 254
#define PART_END 255
#define PART_CHEST 1
#define PART_BOLT_ARM 2
#define PART_ROCK_ARM 3
#define PART_HEAD 5

// Bits of Mantis.partFlags.
#define PARTFLAG_DESTROYED 0x01
#define PARTFLAG_OPEN 0x02
#define PARTFLAG_HIT 0x04
#define PARTFLAG_GREEN_TIME 0x10
#define PARTFLAG_GREEN_MASK 0x30
#define PARTFLAG_GLOW_TIME 0x40
#define PARTFLAG_GLOW_MASK 0xC0

// Negative script entries. The others are spots to jump to.
#define ACTION_LOOP -19 // Restarted scripts continue after this.
#define ACTION_WAIT -18 // Until the other mantis waits too.
#define ACTION_DIE -17
#define ACTION_ROAR -16
#define ACTION_HEAD_RIGHT -15
#define ACTION_HEAD_LEFT -14
#define ACTION_HURT_HEAD -13
#define ACTION_HURT_ROCK -12
#define ACTION_HURT_BOLT -11
#define ACTION_ROCK_FAN -10
#define ACTION_ROCK -9
#define ACTION_POSE_B -8
#define ACTION_POSE_A -7
#define ACTION_TAUNT -6
#define ACTION_BOLT_RIGHT -5
#define ACTION_BOLT_LEFT -4
#define ACTION_MISSILES -3
#define ACTION_IDLE -2
#define ACTION_RESTART -1

#define ENDLESS_WAIT -1

// Bones listed in Mantis.bones. The high bits select what the value replaces.
#define BONE_SCALE 0x4000
#define BONE_END 0x1000

enum MantisState {
    MANTIS_IDLE,
    MANTIS_MISSILES,
    MANTIS_JUMP,
    MANTIS_JUMP_BACK,
    MANTIS_CLIMB_A,
    MANTIS_DROP_A,
    MANTIS_CLIMB_B,
    MANTIS_DROP_B,
    MANTIS_CLIMB_C,
    MANTIS_DROP_C,
    MANTIS_BOLT_LEFT,
    MANTIS_BOLT_RIGHT,
    MANTIS_TAUNT,
    MANTIS_POSE_A,
    MANTIS_POSE_B,
    MANTIS_ROCK,
    MANTIS_ROCK_FAN,
    MANTIS_HURT_BOLT,
    MANTIS_HURT_ROCK,
    MANTIS_HURT_HEAD,
    MANTIS_HEAD_LEFT,
    MANTIS_HEAD_RIGHT,
    MANTIS_ROAR,
    MANTIS_DIE
};

enum MissileState {
    MISSILE_LAUNCH,
    MISSILE_IGNITE,
    MISSILE_HOMING,
    MISSILE_EXPLODE
};

typedef struct MantisMove {
    /* 0x00 */ s32 move;
    /* 0x04 */ f32 speed;
} MantisMove;

/* Size: 0x18 bytes. What happens at one hit sphere as the mantis is hurt. */
typedef struct MantisEffect {
    /* 0x00 */ s32 time; // Since the previous one. Zero ends the list.
    /* 0x04 */ u8 sphere;
    /* 0x05 */ s8 part;
    /* 0x06 */ u8 hiddenBones;
    /* 0x07 */ u8 numSpurts;
    /* 0x08 */ u8 numSparks;
    /* 0x09 */ u8 numDebris;
    /* 0x0A */ s16 explosion;
    /* 0x0C */ u32 startColour;
    /* 0x10 */ u32 endColour;
    /* 0x14 */ s16 debrisId;
    /* 0x16 */ s16 soundId;
} MantisEffect;

typedef struct MantisBone {
    /* 0x00 */ s16 bone;
    /* 0x02 */ s16 value;
} MantisBone;

/* Per-object data at Object 0x68. */
typedef struct Mantis {
    /* 0x00 */ s8 index;
    /* 0x01 */ s8 state;
    /* 0x02 */ s8 spot;
    /* 0x03 */ u8 attack; // State that fires on this update.
    /* 0x04 */ s8 *script;
    /* 0x08 */ u8 scriptPos;
    /* 0x09 */ u8 partFlags[MANTIS_NUM_PARTS];
    /* 0x0F */ s8 timer;
    /* 0x10 */ Vec3f start;
    /* 0x1C */ s16 startYaw;
    /* 0x1E */ s16 startPitch;
    /* 0x20 */ Vec3f move;
    /* 0x2C */ s16 moveYaw;
    /* 0x2E */ s16 movePitch;
    /* 0x30 */ s32 aimYaw;
    /* 0x34 */ MantisEffect *effect;
    /* 0x38 */ s32 effectTime;
    /* 0x3C */ u8 hiddenBones[MANTIS_NUM_PARTS];
    /* 0x42 */ MantisBone bones[MANTIS_NUM_BONES];
} Mantis;

typedef struct MantisMissile {
    /* 0x00 */ u8 state;
    /* 0x01 */ u8 life;
    /* 0x02 */ u8 flicker;
    /* 0x03 */ u8 textureAngle;
    /* 0x04 */ f32 thrust;
    /* 0x08 */ struct Cone *cone;
    /* 0x0C */ f32 speed; // From 0 to 1.
    /* 0x10 */ f32 maxSpeed;
    /* 0x14 */ s16 maxYawSpeed;
    /* 0x16 */ s16 maxPitchSpeed;
    /* 0x18 */ s16 maxRollSpeed;
    /* 0x1A */ s16 yawSpeed;
    /* 0x1C */ s16 pitchSpeed;
    /* 0x1E */ s16 rollSpeed;
    /* 0x20 */ struct MantisObject *target;
} MantisMissile;

/* Bolts and rocks. */
typedef struct MantisShot {
    /* 0x00 */ struct MantisObject *owner;
    /* 0x04 */ s16 life;
    /* 0x06 */ u8 damage;
    /* 0x07 */ u8 hit;
} MantisShot;

typedef struct MantisSpot {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ s16 index;
} MantisSpot;

/* Player fields used here. ControlPlayer in charControl.h is the same object. */
typedef struct MantisPlayer {
    /* 0x000 */ u8 pad0[0x5C8];
    /* 0x5C8 */ s16 unk5C8;
} MantisPlayer;

/* Size: 0x34 bytes. Same layout as ObjectHitSphere in structs.h. */
typedef struct MantisHitSphere {
    /* 0x00 */ u8 pad0[0x30];
    /* 0x30 */ u32 reset : 1;
    /*      */ u32 destroyed : 1;
    /*      */ u32 disabled : 1;
    /*      */ u32 unk30_0 : 29;
} MantisHitSphere;

/* Same layout as HitState in hit.c. */
typedef struct MantisHit {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 health;
    /* 0x08 */ u8 pad8[0x4];
    /* 0x0C */ Vec3f pos;
    /* 0x18 */ Vec3f prevPos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 height;
    /* 0x2C */ u8 pad2C[0x5];
    /* 0x31 */ u8 sphereHit;
    /* 0x32 */ u8 pad32[0xE];
    /* 0x40 */ MantisHitSphere *spheres;
} MantisHit;

typedef struct MantisHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0xB0];
    /* 0xB4 */ s16 hitX;
    /* 0xB6 */ s16 hitY;
    /* 0xB8 */ s16 hitZ;
    /* 0xBA */ u8 padBA[0x2];
    /* 0xBC */ f32 hitRadius;
    /* 0xC0 */ f32 hitHeight;
} MantisHeader;

typedef struct MantisLight {
    /* 0x00 */ u8 pad0[0x3B];
    /* 0x3B */ u8 alpha;
} MantisLight;

/* Object fields used by the mantis and its shots. */
typedef struct MantisObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x4];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 frame;
    /* 0x2C */ u8 pad2C[0x2];
    /* 0x2E */ s16 block;
    /* 0x30 */ u8 pad30[0xC];
    /* 0x3C */ void *entry;
    /* 0x40 */ MantisHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[0x2];
    /* 0x4C */ MantisHit *hit;
    /* 0x50 */ u8 pad50[0x4];
    /* 0x54 */ struct ObjectLighting *lighting;
    /* 0x58 */ u8 pad58[0x10];
    /* 0x68 */ union {
        Mantis *mantis;
        MantisMissile *missile;
        MantisShot *shot;
        MantisSpot *spot;
        MantisPlayer *player;
    };
    union {
        /* 0x6C */ ModelInstance_JFG **models;
        /* 0x6C */ TextureHeader **textures;
    };
    /* 0x70 */ u8 pad70[0x8];
    /* 0x78 */ MantisLight **lights;
    /* 0x7C */ u8 pad7C[0x8];
    /* 0x84 */ s32 triggers;
} MantisObject;

/* Creation records. All start like LevelObjectEntryCommon. */
typedef struct MantisEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s8 index;
    /* 0x0B */ s8 yaw;
} MantisEntry;

typedef struct MantisDustEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x2];
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 life;
    /* 0x10 */ f32 scale;
} MantisDustEntry;

typedef struct MantisShardEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x2];
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 life;
    /* 0x10 */ f32 scale;
    /* 0x14 */ f32 speed;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8 unk1C;
    /* 0x20 */ s32 unk20;
} MantisShardEntry;

typedef struct MantisDebrisEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x2];
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ u8 life;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 gravity;
} MantisDebrisEntry;

typedef struct MantisMissileEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x2];
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 roll;
    /* 0x10 */ u8 scale; // Scale and both speeds are in tenths.
    /* 0x11 */ s8 speedY;
    /* 0x12 */ u16 maxSpeed;
    /* 0x14 */ s16 maxYawSpeed;
    /* 0x16 */ s16 maxPitchSpeed;
    /* 0x18 */ s16 maxRollSpeed;
    /* 0x1A */ s16 life;
    /* 0x1C */ struct MantisObject *target;
} MantisMissileEntry;

typedef struct MantisShotEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 pad2[0x2];
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 life;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ f32 scale;
    /* 0x14 */ f32 speed;
    /* 0x18 */ struct MantisObject *owner;
} MantisShotEntry;

/* Parameters read by sparkAdd. Same layout as SparkParams in overlay_10.c. */
typedef struct SparkParams {
    /* 0x00 */ Vec2s rotation;
    /* 0x04 */ f32 speed;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ f32 length;
    /* 0x18 */ s16 textureId;
    /* 0x1A */ u8 duration;
    /* 0x1B */ u8 opacity;
    /* 0x1C */ u32 startColour;
    /* 0x20 */ u32 endColour;
} SparkParams;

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

struct Cone;

s32 objAnimSetMove(MantisObject *obj, s32 move, f32 frame);
s32 objAnimDframe(MantisObject *obj, f32 speed, f32 updateRate);
f32 camDistance(f32 x, f32 y, f32 z);
void camStartShake(s32 camNo, f32 attack, f32 sustain, f32 decay, s32 magnitude);
void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 arg7, f32 scale);
void *sparkAdd(SparkParams *params);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void hitInitObjectHit(MantisObject *obj, s32 health, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ,
                      f32 radius, f32 height, f32 arg9, f32 argA, u16 flags);
s32 runlinkIsModuleLoaded(s32 module);
MantisObject *objGetPlayerNo(s32 playerNo);
s32 objMoveXYZ(MantisObject *obj, f32 x, f32 y, f32 z);
void objFreeObject(MantisObject *obj);
void objEnsureNotTargetted(MantisObject *obj);
void amTuneSetFade(f32 fade, u8 volume);
void amTuneSetVolume(u8 volume);
void amTunePlay(u8 seqID);
s32 mainGetNextCharacter(void);
s32 frontGetMode(void);
void mainChangeLevel(s32 level, s32 character, s32 arg2, s32 frontMode, s32 arg4, s32 arg5);
void lightObject(MantisObject *obj, ModelInstance_JFG *modInst, struct ObjectLighting *lighting, f32 *joints);
void trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *unk18, u8 *r, u8 *g, u8 *b, s8 *unk33);
s32 trackGetBlock(f32 x, f32 y, f32 z);
s32 trackGetIntersect(MantisObject *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
s32 hitVectorCheck(MantisObject *obj, MantisHit *hit, s32 count, MantisObject **objects, void *results,
                   MantisObject *owner);
struct Cone *fxAllocateCone(s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length, s32 numSides,
                            s32 textureId, s32 outerTextureId);
void fxFreeCone(struct Cone *cone);
void fxMakeConeTextureCoords(struct Cone *cone, s16 angle);
void fxMakeConeLength(struct Cone *cone, s16 length, s32 intensity);
void fxDrawCone(Gfx **dList, struct Cone *cone, s32 flags, u8 alpha);
void partUpdateTriggers(MantisObject *obj, s32 updateRate);
void partAdjustScaling(f32 scale);
void texDPTextureX(Gfx **dList, TextureHeader *texhead, s32 flags, s32 texOffset);

// Exported functions that are also called through the import table.
extern void rl_mantisEditMenu(MantisObject *obj);
extern s32 rl_mantisJump(MantisObject *obj, Mantis *mantis, s32 spot);
extern void rl_mantisLand(MantisObject *obj, Mantis *mantis);
extern void rl_mantisLightingInit(void);

MantisMove gMantisMoves[] = {
    { 0, MANTIS_VALUE(0.005f, 0.006f) },
    { 15, MANTIS_VALUE(0.00375f, 0.0045f) },
    { 16, MANTIS_VALUE(0.0085f, 0.0102f) },
    { 17, MANTIS_VALUE(0.0085f, 0.0102f) },
    { 18, MANTIS_VALUE(0.0085f, 0.0102f) },
    { 19, MANTIS_VALUE(0.0085f, 0.0102f) },
    { 18, MANTIS_VALUE(0.0075f, 0.009f) },
    { 19, MANTIS_VALUE(0.0075f, 0.009f) },
    { 18, MANTIS_VALUE(0.0075f, 0.009f) },
    { 19, MANTIS_VALUE(0.0075f, 0.009f) },
    { 10, MANTIS_VALUE(0.007f, 0.0084f) },
    { 11, MANTIS_VALUE(0.005f, 0.006f) },
    { 2, MANTIS_VALUE(0.005f, 0.006f) },
    { 8, MANTIS_VALUE(0.01667f, 0.02f) },
    { 9, MANTIS_VALUE(0.01667f, 0.02f) },
    { 20, MANTIS_VALUE(0.00667f, 0.008f) },
    { 21, MANTIS_VALUE(0.00834f, 0.01f) },
    { 22, MANTIS_VALUE(0.00417f, 0.005f) },
    { 23, MANTIS_VALUE(0.00417f, 0.005f) },
    { 24, MANTIS_VALUE(0.00417f, 0.005f) },
    { 13, MANTIS_VALUE(0.008f, 0.0096f) },
    { 14, MANTIS_VALUE(0.008f, 0.0096f) },
    { 25, MANTIS_VALUE(0.00667f, 0.008f) },
    { 7, MANTIS_VALUE(0.00413f, 0.00496f) },
};

u8 gMantisSpheres[][2] = {
    { 0, 5 }, { 1, PART_NONE }, { 2, PART_NONE }, { 3, PART_NONE }, { 4, PART_NONE },
    { 5, PART_NONE }, { 6, PART_NONE }, { 7, PART_NONE }, { 8, 1 }, { 9, 1 },
    { 10, 2 }, { 11, 2 }, { 12, 3 }, { 13, 3 }, { 14, 1 },
    { 15, 1 }, { 16, 1 }, { 17, 1 }, { 18, 1 }, { 19, 1 },
    { 20, 2 }, { 21, 2 }, { 22, 2 }, { 23, 2 }, { 24, 3 },
    { 25, 3 }, { 26, 3 }, { 27, 3 }, { 28, 3 }, { 29, 3 },
    { 30, 3 }, { 31, PART_NONE }, { 32, PART_NONE }, { 33, PART_NONE }, { 34, PART_NONE },
    { 35, PART_NONE }, { 36, PART_NONE }, { 37, PART_NONE }, { 38, PART_NONE }, { 39, PART_NONE },
    { 40, 5 }, { 41, PART_NONE }, { 42, PART_NONE }, { 43, PART_NONE }, { 44, PART_NONE },
    { 45, PART_NONE }, { 46, PART_NONE }, { 47, PART_NONE }, { 48, PART_NONE }, { 49, PART_NONE },
    { 50, 5 }, { 51, PART_NONE }, { 52, PART_NONE }, { 53, PART_NONE }, { 54, 5 },
    { 55, 5 }, { 56, 5 }, { 57, 5 }, { 58, 5 }, { 59, 5 },
    { 255, PART_END },
};

s32 gMantisScriptIndex = 0;
s32 gMantisTunePlaying = FALSE;
MantisObject *gMantises[2] = { NULL, NULL };
s32 D_overlay_67_0000457C = 0; // Unreferenced.

s8 gMantisJumpStates[8][8] = {
    { 2, 6, -1, 2, -1, -1, -1, -1 },
    { 7, 2, 6, 2, 2, 2, -1, -1 },
    { -1, 7, 2, -1, -1, 2, -1, -1 },
    { 3, 3, -1, 2, 8, 4, 2, -1 },
    { -1, 3, -1, 9, 2, 8, 5, 4 },
    { -1, 3, 3, 5, 9, 2, -1, 2 },
    { -1, -1, -1, 3, 4, -1, 2, 4 },
    { -1, -1, -1, -1, 5, 3, 5, 2 },
};

s8 gMantisScript0[] = {
    ACTION_IDLE, 1, 4, ACTION_ROAR, ACTION_WAIT, ACTION_POSE_A, ACTION_LOOP, ACTION_BOLT_LEFT, ACTION_BOLT_RIGHT,
    ACTION_BOLT_LEFT, ACTION_BOLT_RIGHT, ACTION_RESTART,
};
s8 gMantisScript1[] = {
    1, 0, ACTION_WAIT, ACTION_LOOP, 1, ACTION_IDLE, 2, ACTION_ROAR, 1, ACTION_IDLE, 0, ACTION_ROAR,
    ACTION_RESTART,
};
s8 gMantisScript2[] = {
    ACTION_POSE_B, ACTION_WAIT, ACTION_LOOP, 6, ACTION_POSE_A, ACTION_ROCK, ACTION_POSE_B, 4, ACTION_POSE_A,
    ACTION_ROCK, ACTION_POSE_B, 7, ACTION_POSE_A, ACTION_ROCK, ACTION_POSE_B, 4, ACTION_POSE_A, ACTION_ROCK,
    ACTION_POSE_B, ACTION_RESTART,
};
s8 gMantisScript3[] = {
    1, ACTION_WAIT, ACTION_LOOP, 0, 1, 2, 1, ACTION_RESTART,
};
s8 gMantisScript4[] = {
    4, ACTION_WAIT, 1, 0, ACTION_WAIT, ACTION_LOOP, 1, ACTION_WAIT, 0, ACTION_MISSILES, ACTION_WAIT, 1,
    ACTION_WAIT, 2, ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript5[] = {
    1, ACTION_WAIT, 2, 1, ACTION_WAIT, ACTION_LOOP, 4, ACTION_POSE_A, ACTION_BOLT_LEFT, ACTION_POSE_B,
    ACTION_WAIT, 6, ACTION_WAIT, 4, ACTION_POSE_A, ACTION_BOLT_LEFT, ACTION_POSE_B, ACTION_WAIT, 7, ACTION_POSE_A,
    ACTION_BOLT_RIGHT, ACTION_POSE_B, ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript6[] = {
    ACTION_WAIT, ACTION_LOOP, 1, ACTION_WAIT, 0, ACTION_MISSILES, ACTION_WAIT, 1, ACTION_WAIT, 2, ACTION_MISSILES,
    ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript7[] = {
    ACTION_WAIT, ACTION_LOOP, 4, ACTION_POSE_A, ACTION_ROCK, ACTION_POSE_B, ACTION_WAIT, 6, ACTION_POSE_A,
    ACTION_ROCK, ACTION_POSE_B, ACTION_WAIT, 4, ACTION_POSE_A, ACTION_ROCK, ACTION_POSE_B, ACTION_WAIT, 7,
    ACTION_POSE_A, ACTION_ROCK, ACTION_POSE_B, ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript8[] = {
    1, ACTION_WAIT, 2, 1, ACTION_WAIT, ACTION_LOOP, 4, ACTION_POSE_A, ACTION_HEAD_LEFT, ACTION_HEAD_RIGHT,
    ACTION_POSE_B, ACTION_WAIT, 6, ACTION_POSE_A, ACTION_HEAD_LEFT, ACTION_POSE_B, ACTION_WAIT, 4, ACTION_POSE_A,
    ACTION_HEAD_RIGHT, ACTION_HEAD_LEFT, ACTION_POSE_B, ACTION_WAIT, 7, ACTION_POSE_A, ACTION_HEAD_RIGHT,
    ACTION_POSE_B, ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript9[] = {
    4, ACTION_WAIT, 1, 0, ACTION_WAIT, ACTION_LOOP, 1, ACTION_MISSILES, ACTION_WAIT, 4, ACTION_ROAR, ACTION_WAIT,
    1, ACTION_MISSILES, ACTION_WAIT, 4, ACTION_ROAR, ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript10[] = {
    4, ACTION_WAIT, 1, 0, ACTION_WAIT, 1, ACTION_LOOP, ACTION_IDLE, ACTION_RESTART,
};
s8 gMantisScript11[] = {
    1, ACTION_WAIT, 2, 1, ACTION_WAIT, ACTION_LOOP, 4, ACTION_POSE_A, ACTION_HEAD_RIGHT, ACTION_POSE_B, 6,
    ACTION_POSE_A, ACTION_HEAD_LEFT, ACTION_HEAD_RIGHT, ACTION_POSE_B, 4, ACTION_POSE_A, ACTION_HEAD_LEFT,
    ACTION_POSE_B, 7, ACTION_POSE_A, ACTION_HEAD_RIGHT, ACTION_HEAD_LEFT, ACTION_POSE_B, ACTION_RESTART,
};
s8 gMantisScript12[] = {
    1, ACTION_WAIT, ACTION_LOOP, 4, ACTION_ROCK_FAN, ACTION_WAIT, ACTION_WAIT, 7, ACTION_WAIT, ACTION_ROCK_FAN,
    ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript13[] = {
    4, ACTION_WAIT, ACTION_LOOP, 6, ACTION_WAIT, ACTION_ROCK_FAN, ACTION_WAIT, 4, ACTION_ROCK_FAN, ACTION_WAIT,
    ACTION_WAIT, ACTION_RESTART,
};
s8 gMantisScript14[] = {
    ACTION_LOOP, 4, ACTION_ROCK_FAN, ACTION_RESTART,
};

// One pair for each stage of the fight.
s8 *gMantisScripts[] = {
    gMantisScript0, gMantisScript1, gMantisScript2, gMantisScript3,
    gMantisScript4, gMantisScript5, gMantisScript6, gMantisScript7,
    gMantisScript8, gMantisScript9, gMantisScript10, gMantisScript11,
    gMantisScript12, gMantisScript13, gMantisScript14, gMantisScript14,
};

MantisEffect gMantisBoltEffects[] = {
    { 15, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFF0000FF, 569, -1 },
    { 15, 23, -1, 0, 2, 10, 4, 15, 0xFFFF00FF, 0xFF0000FF, 569, 442 },
    { 15, 22, -1, 0, 2, 10, 4, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 15, 10, 2, 9, 8, 0, 3, 15, 0xFFFFFFFF, 0xFF0000FF, 569, 442 },
    { 15, 21, -1, 0, 8, 0, 3, 15, 0xFFFFFFFF, 0xFF0000FF, 569, -1 },
    { 15, 20, -1, 0, 8, 0, 3, 15, 0xFFFFFFFF, 0xFF0000FF, 569, 442 },
    { 15, 11, 2, 8, 8, 0, 3, 15, 0xFFFFFFFF, 0xFF0000FF, 569, -1 },
    { 0, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFF0000FF, 569, -1 },
};

MantisEffect gMantisRockEffects[] = {
    { 15, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 30, -1, 0, 2, 0, 0, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 10, 29, -1, 0, 4, 0, 1, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 28, -1, 0, 6, 0, 2, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 12, 3, 12, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 10, 27, -1, 0, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 26, 3, 11, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 25, -1, 0, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 10, 24, -1, 0, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 13, 3, 10, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 0, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
};

MantisEffect gMantisHeadEffects[] = {
    { 10, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 10, 59, -1, 0, 0, 10, 4, 15, 0xFFFF00FF, 0xFF0000FF, 569, 442 },
    { 10, 58, -1, 0, 0, 12, 5, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 10, 0, 5, 37, 0, 10, 4, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 15, 57, 5, 36, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 15, 56, 5, 35, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 15, 55, 5, 34, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 15, 54, 5, 33, 8, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 0, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
};

MantisEffect gMantisDeathEffects[] = {
    { 10, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 17, -1, 0, 4, 0, 2, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 5, 18, -1, 0, 4, 0, 2, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 19, 1, 3, 4, 0, 2, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 14, 1, 2, 4, 0, 2, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 16, -1, 0, 5, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 5, 9, -1, 0, 5, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 8, -1, 0, 5, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 15, 1, 1, 5, 0, 3, 15, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 1, 49, 4, 32, 0, 4, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, 442 },
    { 4, 37, 0, 18, 0, 4, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 47, 4, 28, 0, 4, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 4, 39, 0, 22, 0, 4, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 48, 4, 30, 0, 4, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 4, 38, 0, 20, 0, 4, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 45, 4, 25, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 4, 35, 0, 15, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 43, -1, 0, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, 442 },
    { 4, 34, -1, 0, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 41, 4, 24, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 4, 2, 0, 14, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 6, -1, 0, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 4, 32, -1, 0, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 1, 5, 4, 23, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 4, 31, 0, 13, 0, 5, 2, 15, 0xFFFF00FF, 0xFF0000FF, 569, -1 },
    { 5, 50, -1, 0, 8, 0, 4, 1, 0xFFFFFFFF, 0xFFFFFFFF, 569, 442 },
    { 5, 51, -1, 0, 8, 0, 4, 1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 52, -1, 0, 8, 0, 4, 1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 5, 53, 0, 0, 8, 0, 4, 1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
    { 0, 0, -1, 0, 0, 0, 0, -1, 0xFFFFFFFF, 0xFFFFFFFF, 569, -1 },
};

f32 gMantisFanSpeeds[5] = {
    MANTIS_VALUE(0.9f, 1.08f), MANTIS_VALUE(0.95f, 1.14f), MANTIS_VALUE(1.0f, 1.2f),
    MANTIS_VALUE(0.95f, 1.14f), MANTIS_VALUE(0.9f, 1.08f),
};
s32 D_overlay_67_00004C84 = 0; // Unreferenced.

Triangle gMantisBoltTriangles[4] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { { { 1024, 1024 } } }, { { { 0, 2047 } } }, { { { 2047, 2047 } } } },
    { { { BACKFACE_DRAW, 0, 2, 3 } }, { { { 1024, 1024 } } }, { { { 2047, 2047 } } }, { { { 2047, 0 } } } },
    { { { BACKFACE_DRAW, 0, 3, 4 } }, { { { 1024, 1024 } } }, { { { 2047, 0 } } }, { { { 0, 0 } } } },
    { { { BACKFACE_DRAW, 0, 4, 1 } }, { { { 1024, 1024 } } }, { { { 0, 0 } } }, { { { 0, 2047 } } } },
};

// A shallow pyramid.
Vertex gMantisBoltVertices[5] = {
    { 0, 0, -25, 255, 255, 255, 255 },
    { -100, 100, 0, 255, 255, 255, 255 },
    { 100, 100, 0, 255, 255, 255, 255 },
    { 100, -100, 0, 255, 255, 255, 255 },
    { -100, -100, 0, 255, 255, 255, 255 },
};

void mantisEditMenu(MantisObject *obj) {
}

// Finds where a spot is, and the state that jumps there.
s32 mantisFindJumpTarget(s32 from, s32 to, f32 *x, f32 *y, f32 *z, s16 *yaw, s16 *pitch) {
    s32 first;
    s32 last;
    MantisObject **objects;
    MantisObject *obj;
    MantisSpot *spot;

    objects = (MantisObject **) objGetObjList(&first, &last);
    objects = &objects[first];
    last -= first;
    while (last--) {
        obj = *objects++;
        if (obj->behaviorId == BEHAVIOR_MANTIS_SPOT) {
            spot = obj->spot;
            if (spot->index == to) {
                *x = obj->trans.x_position;
                *y = obj->trans.y_position;
                *z = obj->trans.z_position;
                *yaw = obj->trans.rotation.y_rotation;
                *pitch = obj->trans.rotation.x_rotation;
            }
        }
    }
    if (from != -1) {
        return gMantisJumpStates[from][to];
    }
    return MANTIS_JUMP;
}

s32 mantisJump(MantisObject *obj, Mantis *mantis, s32 spot) {
    s32 state;

    state = mantisFindJumpTarget(mantis->spot, spot, &mantis->move.x, &mantis->move.y, &mantis->move.z,
                                             &mantis->moveYaw, &mantis->movePitch);
    if (state != -1) {
        mantis->state = state;
        mantis->spot = spot;
        objAnimSetMove(obj, gMantisMoves[mantis->state].move, 0.0f);
        mantis->start.x = obj->trans.x_position;
        mantis->move.x -= obj->trans.x_position;
        mantis->start.y = obj->trans.y_position;
        mantis->move.y -= obj->trans.y_position;
        mantis->start.z = obj->trans.z_position;
        mantis->move.z -= obj->trans.z_position;
        mantis->startYaw = obj->trans.rotation.y_rotation;
        mantis->moveYaw = mathDiffAngle(obj->trans.rotation.y_rotation, mantis->moveYaw);
        mantis->startPitch = obj->trans.rotation.x_rotation;
        mantis->movePitch = mathDiffAngle(obj->trans.rotation.x_rotation, mantis->movePitch);
        return TRUE;
    }
    return FALSE;
}

// Gives each mantis its script for the next stage.
void mantisAssignNextScripts(void) {
    Mantis *mantis;

    if (gMantises[0] != NULL) {
        mantis = gMantises[0]->mantis;
        mantis->script = gMantisScripts[gMantisScriptIndex];
        mantis->scriptPos = 0;
        if (mantis->timer == ENDLESS_WAIT) {
            mantis->timer = MANTIS_FPS / 5;
        }
    }
    if (gMantises[1] != NULL) {
        mantis = gMantises[1]->mantis;
        mantis->script = gMantisScripts[gMantisScriptIndex + 1];
        mantis->scriptPos = 0;
        if (mantis->timer == ENDLESS_WAIT) {
            mantis->timer = MANTIS_FPS / 5;
        }
    }
    gMantisScriptIndex += 2;
}

void mantisStartAction(MantisObject *obj, Mantis *mantis, s32 action) {
    switch (action) {
        case ACTION_IDLE:
            mantis->state = MANTIS_IDLE;
            mantis->timer = MANTIS_FPS * 2;
            objAnimSetMove(obj, 0, 0.0f);
            break;
        case ACTION_MISSILES:
            mantis->state = MANTIS_MISSILES;
            objAnimSetMove(obj, 15, 0.0f);
            break;
        case ACTION_BOLT_LEFT:
            mantis->partFlags[PART_BOLT_ARM] |= PARTFLAG_GLOW_MASK;
            mantis->state = MANTIS_BOLT_LEFT;
            objAnimSetMove(obj, 10, 0.0f);
            break;
        case ACTION_BOLT_RIGHT:
            mantis->partFlags[PART_BOLT_ARM] |= PARTFLAG_GLOW_MASK;
            mantis->state = MANTIS_BOLT_RIGHT;
            objAnimSetMove(obj, 11, 0.0f);
            break;
        case ACTION_TAUNT:
            mantis->state = MANTIS_TAUNT;
            mantis->timer = MANTIS_FPS * 2;
            objAnimSetMove(obj, 2, 0.0f);
            break;
        case ACTION_POSE_A:
            mantis->state = MANTIS_POSE_A;
            objAnimSetMove(obj, 8, 0.0f);
            break;
        case ACTION_POSE_B:
            mantis->state = MANTIS_POSE_B;
            objAnimSetMove(obj, 9, 0.0f);
            break;
        case ACTION_ROCK:
            mantis->partFlags[PART_ROCK_ARM] |= PARTFLAG_GLOW_MASK;
            mantis->state = MANTIS_ROCK;
            objAnimSetMove(obj, 20, 0.0f);
            break;
        case ACTION_ROCK_FAN:
            mantis->state = MANTIS_ROCK_FAN;
            objAnimSetMove(obj, 21, 0.0f);
            break;
        case ACTION_HURT_BOLT:
            amSndPlayXYZ(439, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            mantis->state = MANTIS_HURT_BOLT;
            objAnimSetMove(obj, 22, 0.0f);
            break;
        case ACTION_HURT_ROCK:
            amSndPlayXYZ(440, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            mantis->state = MANTIS_HURT_ROCK;
            objAnimSetMove(obj, 23, 0.0f);
            break;
        case ACTION_HURT_HEAD:
            amSndPlayXYZ(439, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            mantis->state = MANTIS_HURT_HEAD;
            objAnimSetMove(obj, 24, 0.0f);
            break;
        case ACTION_WAIT:
            mantis->state = MANTIS_IDLE;
            mantis->timer = ENDLESS_WAIT;
            objAnimSetMove(obj, 0, 0.0f);
            break;
        case ACTION_HEAD_LEFT:
            mantis->partFlags[PART_HEAD] |= PARTFLAG_GLOW_MASK;
            mantis->state = MANTIS_HEAD_LEFT;
            objAnimSetMove(obj, 13, 0.0f);
            break;
        case ACTION_HEAD_RIGHT:
            mantis->partFlags[PART_HEAD] |= PARTFLAG_GLOW_MASK;
            mantis->state = MANTIS_HEAD_RIGHT;
            objAnimSetMove(obj, 14, 0.0f);
            break;
        case ACTION_ROAR:
            mantis->state = MANTIS_ROAR;
            objAnimSetMove(obj, 25, 0.0f);
            break;
        case ACTION_DIE:
            amSndPlayXYZ(440, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            mantis->state = MANTIS_DIE;
            objAnimSetMove(obj, 7, 0.0f);
            break;
        default:
            rl_mantisJump(obj, mantis, action);
            break;
    }
}

// Starts the next action of the script.
void mantisStartNextAction(MantisObject *obj, Mantis *mantis) {
    if (mantis->script[mantis->scriptPos] == ACTION_RESTART) {
        mantis->scriptPos = 0;
        while (mantis->script[mantis->scriptPos] != ACTION_LOOP) {
            mantis->scriptPos++;
        }
    }
    if (mantis->script[mantis->scriptPos] == ACTION_LOOP) {
        mantis->scriptPos++;
    }
    if (mantis->script[mantis->scriptPos] == mantis->spot) {
        mantis->scriptPos++;
    }
    mantisStartAction(obj, mantis, mantis->script[mantis->scriptPos]);
    mantis->scriptPos++;
}

void mantisLand(MantisObject *obj, Mantis *mantis) {
    MantisObject *dust;
    f32 distance;
    MantisDustEntry entry;
    s32 magnitude;

    distance = camDistance(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
    if (distance < 2000.0f) {
        if (distance < 800.0f) {
            magnitude = 20;
        } else {
            magnitude = ((2000.0f - distance) * 20.0f) / 1200.0f;
        }
        camStartShake(0, 0.0f, 0.0f, 2.0f, magnitude);
    }
    amSndPlayXYZ(441, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
    entry.objectId = OBJECT_MANTIS_DUST;
    entry.x = obj->trans.x_position;
    entry.y = obj->trans.y_position;
    entry.z = obj->trans.z_position;
    entry.yaw = 0;
    entry.pitch = -0x4000;
    entry.life = 45;
    entry.scale = 1.0f;
    dust = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
    if (dust != NULL) {
        dust->entry = NULL;
    }
}

// Runs the effects that are due.
void mantisUpdateDamageEffects(MantisObject *obj, Mantis *mantis, s32 updateRate) {
    MantisEffect *effect;
    Vec3s rotation;
    f32 x;
    f32 y;
    f32 z;
    Vec3f direction;
    SparkParams spark;
    MantisDebrisEntry entry;
    s32 count;
    ModelInstance_JFG *modInst;
    MantisObject *debris;

    effect = mantis->effect;
    if (effect != NULL) {
        modInst = obj->models[0];
        mantis->effectTime += updateRate;
        while (mantis->effectTime >= effect->time) {
            mantis->effectTime -= effect->time;
            effect++;
            if (effect->time != 0) {
                x = modInst->unk70[effect->sphere].x;
                y = modInst->unk70[effect->sphere].y;
                z = modInst->unk70[effect->sphere].z;
                if (effect->part != -1) {
                    mantis->hiddenBones[effect->part] = effect->hiddenBones;
                }
                count = effect->numSpurts;
                if (count) {
                    while (count--) {
                        rotation.y_rotation = mathRnd(-0x8000, 0x7FFF);
                        rotation.x_rotation = mathRnd(0, 0x3000);
                        direction.z = mathRnd(450, 600) * -0.01f;
                        mathOneFloatPY(&rotation, &direction);
                        bloodSpurtAdd(x, y, z, direction.x, direction.y, direction.z, 255, 1, 1.0f);
                    }
                }
                count = effect->numSparks;
                if (count) {
                    spark.position.x = x;
                    spark.position.y = y;
                    spark.position.z = z;
                    spark.textureId = 20;
                    spark.duration = 10;
                    spark.opacity = 255;
                    spark.startColour = effect->startColour;
                    spark.endColour = effect->endColour;
                    while (count--) {
                        spark.rotation.y_rotation = mathRnd(-0x8000, 0x7FFF);
                        spark.rotation.x_rotation = mathRnd(0, 0x3000);
                        spark.speed = mathRnd(70, 90) * 0.1f;
                        spark.length = mathRnd(25, 50) * 0.1f;
                        sparkAdd(&spark);
                    }
                }
                count = effect->numDebris;
                if (count) {
                    entry.objectId = effect->debrisId;
                    entry.life = MANTIS_FPS;
                    entry.unkF = 1;
                    entry.gravity = -MANTIS_VALUE(0.3f, 0.36f);
                    entry.x = x;
                    entry.y = y;
                    entry.z = z;
                    while (count--) {
                        entry.yaw = mathRnd(-0x8000, 0x7FFF);
                        entry.pitch = mathRnd(0, 0x3000);
                        entry.speed = mathRnd(MANTIS_VALUE(750, 900), MANTIS_VALUE(900, 1080)) * 0.01f;
                        debris = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
                        if (debris != NULL) {
                            debris->entry = NULL;
                        }
                    }
                }
                if (effect->explosion != -1) {
                    explosionStart(effect->explosion, x, y, z, 100, NULL);
                }
                if (effect->soundId != -1) {
                    amSndPlayXYZ(effect->soundId, x, y, z, 4, NULL);
                }
            } else {
                effect = NULL;
                break;
            }
        }
        mantis->effect = effect;
    }
}

void mantisInit(MantisObject *obj, MantisEntry *entry) {
    MantisHeader *header;
    Mantis *mantis;

    mantis = obj->mantis;
    obj->trans.rotation.y_rotation = entry->yaw << 8;
    mantis->index = entry->index;
    gMantises[mantis->index & 1] = obj;
    mantis->state = MANTIS_IDLE;
    mantis->spot = -1;
    mantis->attack = 0;
    if (gMantises[0] != NULL && gMantises[1] != NULL) {
        gMantisScriptIndex = 0;
        mantisAssignNextScripts();
    }
    mantis->timer = MANTIS_FPS;
    mantis->partFlags[0] = 0;
    mantis->partFlags[1] = 0;
    mantis->partFlags[2] = 0;
    mantis->partFlags[3] = 0;
    mantis->partFlags[4] = 0;
    mantis->partFlags[5] = 0;
    objAnimSetMove(obj, gMantisMoves[mantis->state].move, 0.0f);
    mantis->effect = NULL;
    mantis->effectTime = 0;
    mantis->hiddenBones[0] = 255;
    mantis->hiddenBones[1] = 255;
    mantis->hiddenBones[2] = 255;
    mantis->hiddenBones[3] = 255;
    mantis->hiddenBones[4] = 255;
    mantis->hiddenBones[5] = 255;
    header = obj->header;
    hitInitObjectHit(obj, MANTIS_HEALTH, 1, 1, header->hitX, header->hitY, header->hitZ, header->hitRadius,
                     header->hitHeight, -1.0f, 1.0f, 1);
    obj->hit->sphereHit = 255;
    if (!runlinkIsModuleLoaded(MODULE_MANTIS_LIGHTING)) {
        rl_mantisLightingInit();
    }
}

void mantisControl(MantisObject *obj, s32 updateRate) {
    s32 i;
    s32 done;
    s32 angle;
    s32 flags;
    MantisBone *bone;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 blend;
    f32 lastFrame;
    MantisMissileEntry missileEntry;
    MantisShotEntry boltEntry;
    MantisShotEntry rockEntry;
    MantisHitSphere *sphere;
    u8 (*part)[2];
    ModelInstance_JFG *modInst;
    MantisPlayer *playerData;
    Mantis *mantis;
    MantisObject *other;
    MantisObject *missile;
    MantisObject *player;
    MantisObject *bolt;
    MantisObject *rock;

    mantis = obj->mantis;
    bone = mantis->bones;
    player = objGetPlayerNo(0);
    modInst = obj->models[0];
    if (player == NULL || modInst == NULL) {
        return;
    }
    playerData = player->player;
    dx = obj->trans.x_position - player->trans.x_position;
    dz = obj->trans.z_position - player->trans.z_position;
    angle = Arctanf(dx, dz) - obj->trans.rotation.y_rotation;
    i = updateRate;
    while (i--) {
        mantis->aimYaw += mathDiffAngle(mantis->aimYaw, angle) >> 3;
    }
    bone->bone = 8;
    bone->value = mantis->aimYaw;
    bone++;
    bone->bone = 200;
    bone->value = mantis->aimYaw >> 2;
    bone++;
    bone->bone = 206;
    bone->value = mantis->aimYaw >> 2;
    bone++;
    bone->bone = 212;
    bone->value = mantis->aimYaw >> 2;
    bone++;
    bone->bone = 218;
    bone->value = mantis->aimYaw >> 2;
    bone++;

    sphere = obj->hit->spheres;
    part = gMantisSpheres;
    while ((*part)[1] != PART_END) {
        sphere->disabled = TRUE;
        sphere->destroyed = FALSE;
        if ((*part)[1] != PART_NONE) {
            if (mantis->partFlags[(*part)[1]] & PARTFLAG_DESTROYED) {
                sphere->destroyed = TRUE;
            } else if (mantis->partFlags[(*part)[1]] & PARTFLAG_OPEN) {
                sphere->disabled = FALSE;
            }
        }
        sphere++;
        part++;
    }
    i = MANTIS_NUM_PARTS;
    while (i--) {
        flags = mantis->partFlags[i];
        if (flags & PARTFLAG_GREEN_MASK) {
            flags -= PARTFLAG_GREEN_TIME;
        }
        if (flags & PARTFLAG_GLOW_MASK) {
            flags -= PARTFLAG_GLOW_TIME;
        }
        flags &= ~PARTFLAG_HIT;
        mantis->partFlags[i] = flags;
    }
    if (obj->hit->sphereHit != 255) {
        i = gMantisSpheres[obj->hit->sphereHit][1];
        if (i != PART_NONE && (mantis->partFlags[i] & PARTFLAG_OPEN)) {
            mantis->partFlags[i] |= PARTFLAG_HIT;
        }
        obj->hit->sphereHit = 255;
    }
    i = MANTIS_NUM_PARTS;
    while (i--) {
        mantis->partFlags[i] &= ~PARTFLAG_OPEN;
    }
    mantisUpdateDamageEffects(obj, mantis, updateRate);
    i = MANTIS_NUM_PARTS;
    while (i--) {
        if (mantis->hiddenBones[i] != 255) {
            bone->bone = (mantis->hiddenBones[i] * 6) | BONE_SCALE;
            bone->value = 32;
            bone++;
            bone->bone = ((mantis->hiddenBones[i] * 6) + 2) | BONE_SCALE;
            bone->value = 32;
            bone++;
            bone->bone = ((mantis->hiddenBones[i] * 6) + 4) | BONE_SCALE;
            bone->value = 32;
            bone++;
        }
    }
    bone->bone = BONE_END;
    if (mantis->index == 0) {
        rl_mantisEditMenu(obj);
    }

    lastFrame = obj->frame;
    switch (mantis->state) {
        case MANTIS_IDLE:
        case MANTIS_TAUNT:
            objAnimDframe(obj, gMantisMoves[mantis->state].speed, updateRate);
            if (mantis->timer != ENDLESS_WAIT) {
                mantis->timer -= updateRate;
                if (mantis->timer <= 0) {
                    mantis->timer = 0;
                    mantisStartNextAction(obj, mantis);
                }
            } else {
                other = gMantises[(mantis->index ^ 1) & 1];
                if (other != NULL && other->mantis->timer == ENDLESS_WAIT) {
                    mantis->timer = MANTIS_FPS / 4;
                    other->mantis->timer = MANTIS_FPS / 4;
                }
            }
            break;
        case MANTIS_MISSILES:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00375f, 0.0045f), updateRate);
            if (lastFrame < 0.227f && obj->frame >= 0.227f) {
                mantis->attack = MANTIS_MISSILES;
            }
            if (lastFrame < 0.548f && obj->frame >= 0.548f) {
                mantis->attack = MANTIS_MISSILES;
            }
            if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_BOLT_LEFT:
        case MANTIS_BOLT_RIGHT:
            if (mantis->state == MANTIS_BOLT_LEFT) {
                done = objAnimDframe(obj, MANTIS_VALUE(0.007f, 0.0084f), updateRate);
                if (lastFrame < 0.518f) {
                    mantis->partFlags[PART_BOLT_ARM] |= PARTFLAG_OPEN;
                    if (obj->frame >= 0.518f) {
                        mantis->attack = MANTIS_BOLT_LEFT;
                    }
                }
            } else {
                done = objAnimDframe(obj, MANTIS_VALUE(0.005f, 0.006f), updateRate);
                if (lastFrame < 0.64f) {
                    mantis->partFlags[PART_BOLT_ARM] |= PARTFLAG_OPEN;
                    if (obj->frame >= 0.64f) {
                        mantis->attack = MANTIS_BOLT_RIGHT;
                    }
                }
            }
            if (obj->hit->health <= 0) {
                mantis->effect = gMantisBoltEffects;
                mantis->effectTime = 0;
                mantisStartAction(obj, mantis, ACTION_HURT_BOLT);
            } else if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_JUMP:
            done = objAnimDframe(obj, MANTIS_VALUE(0.0085f, 0.0102f), updateRate);
            if (done) {
                obj->frame = 1.0f;
            }
            blend = (obj->frame - 0.345f) / (0.72f - 0.345f);
            if (blend > 0.0f) {
                if (blend > 1.0f) {
                    blend = 1.0f;
                }
                dx = ((mantis->move.x * blend) + mantis->start.x) - obj->trans.x_position;
                dy = (Sinf(32768.0f * blend) * 400.0f) +
                     (((mantis->move.y * blend) + mantis->start.y) - obj->trans.y_position);
                dz = ((mantis->move.z * blend) + mantis->start.z) - obj->trans.z_position;
                obj->trans.rotation.y_rotation = (s32) (mantis->moveYaw * blend) + mantis->startYaw;
                obj->trans.rotation.x_rotation = (s32) (mantis->movePitch * blend) + mantis->startPitch;
                objMoveXYZ(obj, dx, dy, dz);
            }
            if (lastFrame < 0.72f && obj->frame >= 0.72f) {
                rl_mantisLand(obj, mantis);
            }
            if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_JUMP_BACK:
            done = objAnimDframe(obj, MANTIS_VALUE(0.0085f, 0.0102f), updateRate);
            if (done) {
                obj->frame = 1.0f;
            }
            blend = (obj->frame - 0.345f) / (0.72f - 0.345f);
            if (blend > 0.0f) {
                if (blend > 1.0f) {
                    blend = 1.0f;
                }
                dx = ((mantis->move.x * blend) + mantis->start.x) - obj->trans.x_position;
                dy = (Sinf(32768.0f * blend) * 400.0f) +
                     (((mantis->move.y * blend) + mantis->start.y) - obj->trans.y_position);
                dz = ((mantis->move.z * blend) + mantis->start.z) - obj->trans.z_position;
                obj->trans.rotation.y_rotation = (s32) (mantis->moveYaw * blend) + mantis->startYaw;
                obj->trans.rotation.x_rotation = (s32) (mantis->movePitch * blend) + mantis->startPitch;
                objMoveXYZ(obj, dx, dy, dz);
            }
            if (lastFrame < 0.72f && obj->frame >= 0.72f) {
                rl_mantisLand(obj, mantis);
            }
            if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_CLIMB_A:
        case MANTIS_CLIMB_B:
        case MANTIS_CLIMB_C:
            done = objAnimDframe(obj, MANTIS_VALUE(0.0085f, 0.0102f), updateRate);
            if (done) {
                obj->frame = 1.0f;
            }
            blend = (obj->frame - 0.42f) / (0.812f - 0.42f);
            if (blend > 0.0f) {
                if (blend > 1.0f) {
                    blend = 1.0f;
                }
                dx = ((mantis->move.x * blend) + mantis->start.x) - obj->trans.x_position;
                dy = (Sinf(32768.0f * blend) * 250.0f) +
                     (((mantis->move.y * blend) + mantis->start.y) - obj->trans.y_position);
                dz = ((mantis->move.z * blend) + mantis->start.z) - obj->trans.z_position;
                obj->trans.rotation.y_rotation = (s32) (mantis->moveYaw * blend) + mantis->startYaw;
                obj->trans.rotation.x_rotation = (s32) (mantis->movePitch * blend) + mantis->startPitch;
                objMoveXYZ(obj, dx, dy, dz);
            }
            if (lastFrame < 0.812f && obj->frame >= 0.812f) {
                rl_mantisLand(obj, mantis);
            }
            if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_DROP_A:
        case MANTIS_DROP_B:
        case MANTIS_DROP_C:
            done = objAnimDframe(obj, MANTIS_VALUE(0.0085f, 0.0102f), updateRate);
            if (done) {
                obj->frame = 1.0f;
            }
            blend = (obj->frame - 0.402f) / (0.777f - 0.402f);
            if (blend > 0.0f) {
                if (blend > 1.0f) {
                    blend = 1.0f;
                }
                dx = ((mantis->move.x * blend) + mantis->start.x) - obj->trans.x_position;
                dy = (Sinf(32768.0f * blend) * 250.0f) +
                     (((mantis->move.y * blend) + mantis->start.y) - obj->trans.y_position);
                dz = ((mantis->move.z * blend) + mantis->start.z) - obj->trans.z_position;
                obj->trans.rotation.y_rotation = (s32) (mantis->moveYaw * blend) + mantis->startYaw;
                obj->trans.rotation.x_rotation = (s32) (mantis->movePitch * blend) + mantis->startPitch;
                objMoveXYZ(obj, dx, dy, dz);
            }
            if (lastFrame < 0.777f && obj->frame >= 0.777f) {
                rl_mantisLand(obj, mantis);
            }
            if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_POSE_A:
        case MANTIS_POSE_B:
            done = objAnimDframe(obj, gMantisMoves[mantis->state].speed, updateRate);
            if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_ROCK:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00667f, 0.008f), updateRate);
            if (lastFrame < 0.63f) {
                mantis->partFlags[PART_ROCK_ARM] |= PARTFLAG_OPEN;
                if (obj->frame >= 0.63f) {
                    mantis->attack = MANTIS_ROCK;
                }
            }
            if (obj->hit->health <= 0) {
                mantis->effect = gMantisRockEffects;
                mantis->effectTime = 0;
                mantisStartAction(obj, mantis, ACTION_HURT_ROCK);
            } else if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_ROCK_FAN:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00834f, 0.01f), updateRate);
            if (lastFrame < 0.615f) {
                mantis->partFlags[PART_CHEST] |= PARTFLAG_OPEN;
                if (obj->frame >= 0.615f) {
                    mantis->attack = MANTIS_ROCK_FAN;
                }
            }
            if (obj->hit->health <= 0) {
                if (player->hit->health < 0x100) {
                    obj->hit->health = 0x100;
                } else if (gMantises[0] != NULL && gMantises[1] != NULL) {
                    mantis->effect = gMantisDeathEffects;
                    mantis->effectTime = 0;
                    mantisStartAction(obj, mantis, ACTION_DIE);
                } else {
                    playerData->unk5C8 = MANTIS_FPS;
                    amTuneSetFade(0.5f, 0);
                    mainChangeLevel(LEVEL_MANTIS_END, mainGetNextCharacter(), 0, frontGetMode(), 0, 0);
                }
            } else if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_HURT_BOLT:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00417f, 0.005f), updateRate);
            if (done) {
                mantisAssignNextScripts();
                mantis->partFlags[PART_BOLT_ARM] |= PARTFLAG_DESTROYED;
                objEnsureNotTargetted(obj);
                obj->hit->health = MANTIS_HEALTH;
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_HURT_ROCK:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00417f, 0.005f), updateRate);
            if (done) {
                mantisAssignNextScripts();
                mantis->partFlags[PART_ROCK_ARM] |= PARTFLAG_DESTROYED;
                objEnsureNotTargetted(obj);
                obj->hit->health = MANTIS_HEALTH_ROCKS;
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_HURT_HEAD:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00417f, 0.005f), updateRate);
            if (done) {
                mantisAssignNextScripts();
                mantis->partFlags[PART_HEAD] |= PARTFLAG_DESTROYED;
                objEnsureNotTargetted(obj);
                obj->hit->health = MANTIS_HEALTH_HEAD;
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_HEAD_LEFT:
        case MANTIS_HEAD_RIGHT:
            if (mantis->state == MANTIS_HEAD_LEFT) {
                done = objAnimDframe(obj, MANTIS_VALUE(0.008f, 0.0096f), updateRate);
                if (lastFrame < 0.586f) {
                    mantis->partFlags[PART_HEAD] |= PARTFLAG_OPEN;
                    if (obj->frame >= 0.586f) {
                        mantis->attack = MANTIS_HEAD_LEFT;
                    }
                }
            } else {
                done = objAnimDframe(obj, MANTIS_VALUE(0.008f, 0.0096f), updateRate);
                if (lastFrame < 0.586f) {
                    mantis->partFlags[PART_HEAD] |= PARTFLAG_OPEN;
                    if (obj->frame >= 0.586f) {
                        mantis->attack = MANTIS_HEAD_RIGHT;
                    }
                }
            }
            if (obj->hit->health <= 0) {
                mantis->effect = gMantisHeadEffects;
                mantis->effectTime = 0;
                mantisStartAction(obj, mantis, ACTION_HURT_HEAD);
            } else if (done) {
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_ROAR:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00667f, 0.008f), updateRate);
            if (lastFrame < 0.475f && obj->frame >= 0.475f) {
                amSndPlay(434, NULL);
            }
            if (done) {
                obj->frame = 1.0f;
                if (!gMantisTunePlaying) {
                    amTuneSetVolume(112);
                    amTunePlay(TUNE_MANTIS_END);
                    amTuneSetFade(10.0f, 80);
                    gMantisTunePlaying = TRUE;
                }
                mantisStartNextAction(obj, mantis);
            }
            break;
        case MANTIS_DIE:
            done = objAnimDframe(obj, MANTIS_VALUE(0.00413f, 0.00496f), updateRate);
            if (done) {
                gMantises[mantis->index] = NULL;
                if (gMantises[0] == NULL && gMantises[1] == NULL) {
                    mainChangeLevel(LEVEL_MANTIS_END, mainGetNextCharacter(), 0, frontGetMode(), 1, 0);
                } else {
                    mantisAssignNextScripts();
                }
                objFreeObject(obj);
                return;
            }
            break;
    }

    if (modInst != NULL && modInst->unkA) {
        modGenAnimMatrices(modInst, modInst->objModel, (Object *) obj, 1.0f, 0.0f);
        lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
        modInst->unkA = 0;
    }

    switch (mantis->attack) {
        case MANTIS_MISSILES:
            missileEntry.objectId = OBJECT_MANTIS_MISSILE;
            missileEntry.pitch = 0;
            missileEntry.roll = 0;
            missileEntry.scale = 5;
            missileEntry.speedY = -75;
            missileEntry.maxSpeed = 275;
            missileEntry.maxYawSpeed = 364;
            missileEntry.maxPitchSpeed = 364;
            missileEntry.maxRollSpeed = 2184;
            missileEntry.life = 40;
            missileEntry.target = objGetPlayerNo(0);
            if (missileEntry.target != NULL) {
                missileEntry.x = modInst->unk68[1].x;
                missileEntry.y = modInst->unk68[1].y;
                missileEntry.z = modInst->unk68[1].z;
                missileEntry.yaw = obj->trans.rotation.y_rotation + 0x4000;
                missile = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &missileEntry, OBJECT_SPAWN_UNK01);
                if (missile != NULL) {
                    missile->entry = NULL;
                }
                missileEntry.x = modInst->unk68[2].x;
                missileEntry.y = modInst->unk68[2].y;
                missileEntry.z = modInst->unk68[2].z;
                missileEntry.yaw = obj->trans.rotation.y_rotation - 0x4000;
                missile = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &missileEntry, OBJECT_SPAWN_UNK01);
                if (missile != NULL) {
                    missile->entry = NULL;
                }
            }
            amSndPlayXYZ(243, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            break;
        case MANTIS_BOLT_LEFT:
        case MANTIS_BOLT_RIGHT:
            dx = player->hit->pos.x - modInst->unk68[8].x;
            dy = player->hit->pos.y - modInst->unk68[8].y;
            dz = player->hit->pos.z - modInst->unk68[8].z;
            boltEntry.objectId = OBJECT_MANTIS_BOLT;
            boltEntry.x = modInst->unk68[8].x;
            boltEntry.y = modInst->unk68[8].y;
            boltEntry.z = modInst->unk68[8].z;
            boltEntry.damage = 2;
            boltEntry.life = 20;
            boltEntry.yaw = Arctanf(dx, dz) + 0x8000;
            boltEntry.pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            boltEntry.scale = 0.25f;
            boltEntry.speed = MANTIS_VALUE(16.0f, 19.2f);
            boltEntry.owner = obj;
            bolt = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &boltEntry, OBJECT_SPAWN_UNK01);
            if (bolt != NULL) {
                bolt->entry = NULL;
                amSndPlayXYZ(443, bolt->trans.x_position, bolt->trans.y_position, bolt->trans.z_position, 4, NULL);
            }
            break;
        case MANTIS_ROCK:
            dx = player->hit->pos.x - modInst->unk68[12].x;
            dy = player->hit->pos.y - modInst->unk68[12].y;
            dz = player->hit->pos.z - modInst->unk68[12].z;
            rockEntry.objectId = OBJECT_MANTIS_ROCK;
            rockEntry.x = modInst->unk68[12].x;
            rockEntry.y = modInst->unk68[12].y;
            rockEntry.z = modInst->unk68[12].z;
            rockEntry.damage = 3;
            rockEntry.life = 20;
            rockEntry.yaw = Arctanf(dx, dz) + 0x8000;
            rockEntry.pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            rockEntry.scale = 1.0f;
            rockEntry.speed = MANTIS_VALUE(20.0f, 24.0f);
            rockEntry.owner = obj;
            rock = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &rockEntry, OBJECT_SPAWN_UNK01);
            if (rock != NULL) {
                rock->entry = NULL;
                amSndPlayXYZ(444, rock->trans.x_position, rock->trans.y_position, rock->trans.z_position, 4, NULL);
            }
            break;
        case MANTIS_ROCK_FAN:
            dx = player->hit->pos.x - modInst->unk70[19].x;
            dy = player->hit->pos.y - modInst->unk70[19].y;
            dz = player->hit->pos.z - modInst->unk70[19].z;
            rockEntry.objectId = OBJECT_MANTIS_ROCK;
            rockEntry.x = modInst->unk70[19].x;
            rockEntry.y = modInst->unk70[19].y;
            rockEntry.z = modInst->unk70[19].z;
            rockEntry.damage = 2;
            rockEntry.life = 25;
            rockEntry.yaw = Arctanf(dx, dz) + 0x7800;
            rockEntry.pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            rockEntry.scale = 0.5f;
            rockEntry.owner = obj;
            i = 5;
            while (i--) {
                rockEntry.speed = gMantisFanSpeeds[i] * 16.0f;
                rock = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &rockEntry, OBJECT_SPAWN_UNK01);
                if (rock != NULL) {
                    rock->entry = NULL;
                }
                rockEntry.yaw += 0x400;
            }
            amSndPlayXYZ(196, rock->trans.x_position, rock->trans.y_position, rock->trans.z_position, 4, NULL);
            break;
        case MANTIS_HEAD_LEFT:
        case MANTIS_HEAD_RIGHT:
            dx = player->hit->pos.x - modInst->unk68[0].x;
            dy = player->hit->pos.y - modInst->unk68[0].y;
            dz = player->hit->pos.z - modInst->unk68[0].z;
            boltEntry.objectId = OBJECT_MANTIS_BOLT;
            boltEntry.x = modInst->unk68[0].x;
            boltEntry.y = modInst->unk68[0].y;
            boltEntry.z = modInst->unk68[0].z;
            boltEntry.damage = 4;
            boltEntry.life = 20;
            boltEntry.yaw = Arctanf(dx, dz) + 0x8000;
            boltEntry.pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            boltEntry.scale = 0.35f;
            boltEntry.speed = MANTIS_VALUE(20.0f, 24.0f);
            boltEntry.owner = obj;
            bolt = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &boltEntry, OBJECT_SPAWN_UNK01);
            if (bolt != NULL) {
                bolt->entry = NULL;
                amSndPlayXYZ(197, bolt->trans.x_position, bolt->trans.y_position, bolt->trans.z_position, 4, NULL);
            }
            break;
    }
    mantis->attack = 0;
}

// Tints one part of the model with fog. White while glowing, then green, then red when hit.
void mantisSplitGfx(Gfx **dList, MantisObject *obj, s32 part) {
    s16 near;
    s16 far;
    s16 unk62;
    u8 red;
    u8 green;
    u8 blue;
    s8 unk5E;
    Mantis *mantis;
    s32 flags;

    if (part >= 0 && part < MANTIS_NUM_PARTS) {
        mantis = obj->mantis;
        flags = mantis->partFlags[part];
        if (flags & PARTFLAG_GLOW_TIME) {
            gDPSetFogColor((*dList)++, 255, 255, 255, 255);
            gSPFogPosition((*dList)++, 0, 100);
        } else if (flags & PARTFLAG_GREEN_TIME) {
            gDPSetFogColor((*dList)++, 50, 255, 50, 255);
            gSPFogPosition((*dList)++, 0, 100);
        } else if (flags & PARTFLAG_HIT) {
            gDPSetFogColor((*dList)++, 255, 50, 50, 255);
            gSPFogPosition((*dList)++, 0, 100);
        } else {
            trackGetFog(0, &near, &far, &unk62, &red, &green, &blue, &unk5E);
            gDPSetFogColor((*dList)++, red, green, blue, 255);
            gSPFogPosition((*dList)++, near, far);
        }
    }
}

void mantismissileInit(MantisObject *obj, MantisMissileEntry *entry) {
    ObjectModel_JFG *model;
    ModelVertex *vertex;
    ModelInstance_JFG *modInst;
    MantisMissile *missile;

    missile = obj->missile;
    obj->trans.rotation.y_rotation = entry->yaw;
    obj->trans.rotation.x_rotation = entry->pitch;
    obj->trans.rotation.z_rotation = entry->roll;
    obj->trans.scale = entry->scale * 0.1f;
    obj->velocity.x = 0.0f;
    obj->velocity.y = entry->speedY * 0.1f;
    obj->velocity.z = 0.0f;
    missile->speed = 0.0f;
    missile->maxSpeed = entry->maxSpeed * 0.1f;
    missile->rollSpeed = 0;
    missile->maxYawSpeed = entry->maxYawSpeed;
    missile->maxPitchSpeed = entry->maxPitchSpeed;
    missile->maxRollSpeed = entry->maxRollSpeed;
    missile->yawSpeed = 0;
    missile->pitchSpeed = 0;
    missile->rollSpeed = 0;
    missile->target = entry->target;
    modInst = obj->models[0];
    model = modInst->objModel;
    vertex = &model->vertices[model->unk30[0].vertexIndex];
    missile->thrust = 0.0f;
    missile->flicker = 0;
    missile->textureAngle = 0;
    missile->cone = fxAllocateCone(vertex->x, vertex->y, vertex->z, -0x8000, 0, 20.0f, 200.0f, 8, 16, -1);
    missile->state = MISSILE_LAUNCH;
    missile->life = entry->life * (MANTIS_FPS / 10);
}

void mantismissileControl(MantisObject *obj, s32 updateRate) {
    MantisMissile *missile;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    s32 i;
    s32 yawError;
    f32 targetX;
    f32 targetY;
    f32 targetZ;
    s32 yawTurn;
    f32 damping;
    s32 alpha;
    MantisLight *light;
    MantisHit hit;
    TrackIntersection intersection;
    void *result;
    MantisHit *targetHit;
    MantisObject *target;
    s32 pitchError;
    s32 pitchTurn;

    missile = obj->missile;
    obj->triggers = 0;
    hit.prevPos.x = obj->trans.x_position;
    hit.prevPos.y = obj->trans.y_position;
    hit.prevPos.z = obj->trans.z_position;
    switch (missile->state) {
        case MISSILE_LAUNCH:
            i = updateRate;
            while (i--) {
                obj->trans.x_position += obj->velocity.x;
                obj->trans.y_position += obj->velocity.y;
                obj->trans.z_position += obj->velocity.z;
                obj->velocity.x *= MANTIS_VALUE(0.925f, 0.9107f);
                obj->velocity.y *= MANTIS_VALUE(0.925f, 0.9107f);
                obj->velocity.z *= MANTIS_VALUE(0.925f, 0.9107f);
            }
            obj->block = trackGetBlock(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
            if (obj->velocity.y > -MANTIS_VALUE(0.1f, 0.12f) && obj->velocity.y < MANTIS_VALUE(0.1f, 0.12f)) {
                missile->state = MISSILE_IGNITE;
                amSndPlayXYZ(186, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            }
            break;
        case MISSILE_IGNITE:
            obj->triggers |= 1;
            missile->thrust += updateRate * MANTIS_VALUE(0.2f, 0.24f);
            if (missile->thrust > 2.0f) {
                missile->state = MISSILE_HOMING;
                missile->thrust = 2.0f;
            }
            break;
        case MISSILE_HOMING:
            obj->triggers |= 6;
            targetHit = missile->target->hit;
            targetX = targetHit->pos.x;
            targetY = targetHit->pos.y;
            targetZ = targetHit->pos.z;
            i = updateRate;
            while (i--) {
                dx = obj->trans.x_position - targetX;
                dy = obj->trans.y_position - targetY;
                dz = obj->trans.z_position - targetZ;
                distance = sqrtf((dx * dx) + (dz * dz));
                yawError = mathDiffAngle(obj->trans.rotation.y_rotation, Arctanf(dx, dz));
                yawTurn = missile->maxYawSpeed * missile->speed;
                if (yawError < 0 && yawError > -0x6000) {
                    missile->yawSpeed += ((-yawTurn - missile->yawSpeed) * MANTIS_VALUE(5, 6)) >> 6;
                } else if (yawError > 0 && yawError < 0x6000) {
                    missile->yawSpeed += ((yawTurn - missile->yawSpeed) * MANTIS_VALUE(5, 6)) >> 6;
                } else {
                    missile->yawSpeed -= MISSILE_STEER(missile->yawSpeed);
                }
                obj->trans.rotation.y_rotation += missile->yawSpeed;
                pitchError = mathDiffAngle(obj->trans.rotation.x_rotation, -Arctanf(dy, distance));
                pitchTurn = missile->maxPitchSpeed * missile->speed;
                if (pitchError < 0 && pitchError > -0x6000) {
                    missile->pitchSpeed += MISSILE_STEER((-pitchTurn - missile->pitchSpeed));
                } else if (pitchError > 0 && pitchError < 0x6000) {
                    missile->pitchSpeed += MISSILE_STEER((pitchTurn - missile->pitchSpeed));
                } else {
                    missile->pitchSpeed -= MISSILE_STEER(missile->pitchSpeed);
                }
                obj->trans.rotation.x_rotation += missile->pitchSpeed;
#ifdef VERSION_pal
                missile->rollSpeed += (s32) ((missile->maxRollSpeed - missile->rollSpeed) * 0.0745f);
                missile->speed += (1.0f - missile->speed) * 0.1481f;
#else
                missile->speed += (1.0f - missile->speed) * 0.125f;
                missile->rollSpeed += (missile->maxRollSpeed - missile->rollSpeed) >> 4;
#endif
                obj->trans.rotation.z_rotation += missile->rollSpeed;
                obj->velocity.z = -missile->speed * missile->maxSpeed;
                mathOneFloatPY(&obj->trans.rotation, &obj->velocity);
                objMoveXYZ(obj, obj->velocity.x, obj->velocity.y, obj->velocity.z);
            }
            missile->flicker += updateRate * MANTIS_VALUE(16, 19);
            damping = Powerf(MANTIS_VALUE(0.9f, 0.8812f), updateRate);
            missile->thrust += ((1.0f + (0.25f * Sinf(missile->flicker << 8))) - missile->thrust) * (1.0f - damping);
            if (trackNearestIntersection((Object *) obj, &hit.prevPos, &obj->trans.position, &intersection, 0, 0)) {
                objMoveXYZ(obj, intersection.position.x - obj->trans.x_position,
                           intersection.position.y - obj->trans.y_position,
                           intersection.position.z - obj->trans.z_position);
                missile->state = MISSILE_EXPLODE;
            }
            hit.pos.x = obj->trans.x_position;
            hit.pos.y = obj->trans.y_position;
            hit.pos.z = obj->trans.z_position;
            hit.radius = obj->trans.scale * 32.0f;
            hit.height = obj->trans.scale * 32.0f;
            target = missile->target;
            if (hitVectorCheck(obj, &hit, 1, &target, &result, NULL)) {
                missile->target->hit->health -= 0x200;
                missile->state = MISSILE_EXPLODE;
            }
            if (updateRate < missile->life) {
                missile->life -= updateRate;
            } else {
                missile->state = MISSILE_EXPLODE;
            }
            break;
        case MISSILE_EXPLODE:
            amSndPlayXYZ(150, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            explosionStart(3, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 100, NULL);
            objFreeObject(obj);
            break;
    }
    if (missile->cone != NULL && missile->thrust > 0.0f) {
        if (missile->thrust > 1.25f) {
            alpha = (missile->thrust - 1.25f) * 128.0f;
        } else {
            alpha = 0;
        }
        if (obj->lights != NULL) {
            light = obj->lights[0];
            if (light != NULL) {
                light->alpha = alpha;
            }
        }
        missile->textureAngle += updateRate * MANTIS_VALUE(16, 19);
        fxMakeConeTextureCoords(missile->cone, missile->textureAngle << 8);
        fxMakeConeLength(missile->cone, missile->thrust * 200.0f, 255);
    }
    partUpdateTriggers(obj, updateRate);
}

void mantismissileDrawThruster(Gfx **dList, Mtx **mtx, MantisObject *obj) {
    MantisMissile *missile;

    missile = obj->missile;
    if (missile->cone != NULL && missile->thrust > 0.0f) {
        camPushModelMtx(dList, mtx, &obj->trans, 1.0f, 0.0f);
        fxDrawCone(dList, missile->cone, 6, 255);
        camRestoreModelMtx(dList);
    }
}

void mantismissileFree(MantisObject *obj) {
    MantisMissile *missile;

    missile = obj->missile;
    if (missile->cone != NULL) {
        fxFreeCone(missile->cone);
    }
}

void mantisboltInit(MantisObject *obj, MantisShotEntry *entry) {
    MantisShot *bolt;

    bolt = obj->shot;
    obj->trans.rotation.y_rotation = entry->yaw;
    obj->trans.rotation.x_rotation = entry->pitch;
    obj->velocity.z = -entry->speed;
    mathOneFloatPY(&obj->trans.rotation, &obj->velocity);
    obj->trans.scale = entry->scale;
    bolt->life = entry->life * (MANTIS_FPS / 10);
    bolt->owner = entry->owner;
    bolt->damage = entry->damage;
    bolt->hit = FALSE;
    hitInitObjectHit(obj, bolt->damage << 8, 1, 4, 0, 0, 0, 80.0f, 80.0f, 100.0f, 1.0f, 17);
}

void mantisboltControl(MantisObject *obj, s32 updateRate) {
    f32 rate;
    f32 radius;
    Vec3f previous;
    TrackIntersect result;
    MantisShot *bolt;

    bolt = obj->shot;
    rate = updateRate;
    if (obj->hit->health <= 0 || bolt->hit) {
        explosionStart(3, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 100, NULL);
        objFreeObject(obj);
        return;
    }
    bolt->life -= updateRate;
    if (bolt->life < 0) {
        objFreeObject(obj);
        return;
    }
    obj->trans.rotation.z_rotation += updateRate << 12;
    previous.x = obj->trans.x_position;
    previous.y = obj->trans.y_position;
    previous.z = obj->trans.z_position;
    objMoveXYZ(obj, obj->velocity.x * rate, obj->velocity.y * rate, obj->velocity.z * rate);
    radius = obj->hit->radius;
    trackMakePolylist(1, &previous, &obj->trans.position, &radius, 0xCE002000, 0, NULL);
    if (trackGetIntersect(obj, &previous, &obj->trans.position, radius, 1, &result)) {
        bolt->hit = TRUE;
    }
}

// Draws a trail of five pyramids that grow, turn and fade along the path.
void mantisboltDraw(Gfx **dList, Mtx **mtx, MantisObject *obj) {
    s32 i;
    s32 type;
    s32 fade;
    s32 rise;
    s32 alpha;
    s32 roll;
    f32 x;
    f32 y;
    f32 z;
    f32 scale;
    f32 size;
    MantisShot *bolt;

    bolt = obj->shot;
    if (bolt->damage == 2) {
        type = 0;
    } else {
        type = 1;
    }
    roll = obj->trans.rotation.z_rotation;
    x = obj->trans.x_position;
    y = obj->trans.y_position;
    z = obj->trans.z_position;
    scale = obj->trans.scale;
    obj->trans.x_position -= 4.0f * obj->velocity.x;
    obj->trans.y_position -= 4.0f * obj->velocity.y;
    obj->trans.z_position -= 4.0f * obj->velocity.z;
    size = 0.5f;
    fade = 255;
    rise = 0;
    alpha = 51;
    i = 5;
    texDPTextureX(dList, obj->textures[type], 0x207, 0);
    while (i--) {
        obj->trans.scale = size * scale;
        camPushModelMtx(dList, mtx, &obj->trans, 1.0f, 0.0f);
        if (type == 0) {
            gDPSetPrimColor((*dList)++, 0, 0, 255, 0, fade, alpha);
            gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        } else {
            gDPSetPrimColor((*dList)++, 0, 0, 0, fade, rise, alpha);
            gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        }
        gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(gMantisBoltVertices), 5, 0);
        gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gMantisBoltTriangles), 4, TRIN_ENABLE_TEXTURE);
        gDPPipeSync((*dList)++);
        camPopModelMtx(dList);
        obj->trans.x_position += obj->velocity.x;
        obj->trans.y_position += obj->velocity.y;
        obj->trans.z_position += obj->velocity.z;
        obj->trans.rotation.z_rotation += 0x800;
        size += 0.125f;
        fade -= 61;
        rise += 61;
        alpha += 51;
    }
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    obj->trans.rotation.z_rotation = roll;
    obj->trans.x_position = x;
    obj->trans.y_position = y;
    obj->trans.z_position = z;
    obj->trans.scale = scale;
}

void mantisrockInit(MantisObject *obj, MantisShotEntry *entry) {
    MantisShot *rock;

    rock = obj->shot;
    obj->trans.rotation.y_rotation = entry->yaw;
    obj->trans.rotation.x_rotation = entry->pitch;
    obj->trans.rotation.z_rotation = 0;
    obj->trans.scale *= entry->scale;
    obj->velocity.z = -entry->speed;
    mathOneFloatPY(&obj->trans.rotation, &obj->velocity);
    rock->owner = entry->owner;
    rock->life = entry->life * (MANTIS_FPS / 10);
    rock->damage = entry->damage;
    rock->hit = FALSE;
    hitInitObjectHit(obj, rock->damage << 8, 1, 4, 0, 0, 0, 10.0f, 10.0f, 100.0f, 1.0f, 17);
}

void mantisrockControl(MantisObject *obj, s32 updateRate) {
    s32 step;
    s32 count;
    f32 radius;
    f32 rate;
    Vec3f previous;
    TrackIntersect result;
    MantisShardEntry entry;
    MantisObject *shard;
    MantisShot *rock;

    rock = obj->shot;
    rate = updateRate;
    if (obj->hit->health <= 0) {
        explosionStart(3, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 100, NULL);
        amSndPlayXYZ(150, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        objFreeObject(obj);
        return;
    }
    count = obj->hit->health >> 8;
    if (rock->hit) {
        if (count > 0) {
            step = 0x10000 / count;
        }
        entry.objectId = OBJECT_MANTIS_SHARD;
        entry.x = obj->trans.x_position;
        entry.y = obj->trans.y_position;
        entry.z = obj->trans.z_position;
        entry.life = MANTIS_FPS;
        entry.unk18 = MANTIS_VALUE(0.25f, 0.3f);
        entry.unk1C = 100;
        entry.unk20 = 0;
        while (count--) {
            entry.yaw = mathRnd(-0x800, 0x800) + (step * count);
            entry.pitch = mathRnd(0x2800, 0x3800);
            entry.scale = mathRnd(50, 75) * 0.01f;
            entry.speed = mathRnd(MANTIS_VALUE(50, 60), MANTIS_VALUE(75, 90)) * 0.1f;
            shard = (MantisObject *) objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
            if (shard != NULL) {
                shard->entry = NULL;
            }
        }
        amSndPlayXYZ(405, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        objFreeObject(obj);
        return;
    }
    rock->life -= updateRate;
    if (rock->life < 0 || obj->hit->health <= 0) {
        objFreeObject(obj);
        return;
    }
    obj->trans.rotation.z_rotation += updateRate << 10;
    previous.x = obj->trans.x_position;
    previous.y = obj->trans.y_position;
    previous.z = obj->trans.z_position;
    objMoveXYZ(obj, obj->velocity.x * rate, obj->velocity.y * rate, obj->velocity.z * rate);
    radius = obj->hit->radius;
    trackMakePolylist(1, &previous, &obj->trans.position, &radius, 0xCE002000, 0, NULL);
    if (trackGetIntersect(obj, &previous, &obj->trans.position, radius, 1, &result)) {
        rock->hit = TRUE;
    }
    obj->triggers = 1;
    partAdjustScaling(obj->trans.scale / obj->header->scale);
    partUpdateTriggers(obj, updateRate);
}
