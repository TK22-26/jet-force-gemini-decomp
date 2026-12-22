// RunLink resolves these imports on load. Keep the original header prototypes.
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define staticcamAdd rl_staticcamAdd
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objAnimSetMove rl_objAnimSetMove
#define hitInitObjectHit rl_hitInitObjectHit
#define amSoundIsLooped rl_amSoundIsLooped
#define amCreateAudioPoint rl_amCreateAudioPoint
#define objFreeObject rl_objFreeObject
#define amAudioLineAddVertex rl_amAudioLineAddVertex
#define trackGetTrack rl_trackGetTrack
#define addRomdefLight rl_addRomdefLight
#define camlightAdd rl_camlightAdd
#define splinecamMakeSpline rl_splinecamMakeSpline
#define cameraAddOverrideObject rl_cameraAddOverrideObject
#define squadsGetSquadronList rl_squadsGetSquadronList
#define GetRangeSquared rl_GetRangeSquared
#define GetClosestPatrolNode rl_GetClosestPatrolNode
#define PatrolNodes rl_PatrolNodes
#define objGetObjList rl_objGetObjList

#include "common.h"
#include "camera.h"
#include "camlight.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "overlays/overlay154.h"
#include "runLink.h"
#include "staticcamera.h"

#define BEHAVIOR_AI_JUNCTION 27
#define MODEL_BOUNDS_COUNT 6
#define DOOR_NO_VALUE 255
#define DOOR_GROUP_FIRST_ID 3
#define DOOR_GROUP_END -1
#define SQUADRON_STATIC 4
#define SQUADRON_PATROL 6
#define SQUADRON_SEARCH_RANGE 5000000000.0f

typedef enum DoorType {
    DOOR_ROTATING = 4,
    DOOR_ANIMATED = 5,
    DOOR_ROTATING_LONG = 6 // Becomes DOOR_ROTATING with ten times the delay.
} DoorType;

typedef struct InitObjectHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x1B];
    /* 0x1F */ s8 modelCount;
    /* 0x20 */ u8 pad20[0x34];
    /* 0x54 */ f32 shadowScale;
} InitObjectHeader;

typedef struct InitModelInstance {
    /* 0x00 */ ObjectModel_JFG *objModel;
    /* 0x04 */ Vertex *vertices;
    /* 0x08 */ u8 pad8[0x84];
    /* 0x8C */ s16 bounds[MODEL_BOUNDS_COUNT]; // Minimum x, y, z, then maximum x, y, z.
} InitModelInstance;

typedef struct InitShadow {
    /* 0x00 */ f32 scale;
} InitShadow;

// Object layout seen by the init functions.
typedef struct InitObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x1C];
    /* 0x34 */ f32 radius;
    /* 0x38 */ u8 pad38[2];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[5];
    /* 0x40 */ InitObjectHeader *header;
    /* 0x44 */ u8 pad44[4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[6];
    /* 0x50 */ InitShadow *shadow;
    /* 0x54 */ u8 pad54[0x14];
    /* 0x68 */ void *data;
    /* 0x6C */ InitModelInstance **models;
    /* 0x70 */ u8 pad70[0x18];
    union {
        /* 0x88 */ s32 value;
        /* 0x88 */ f32 distance;
        /* 0x88 */ CamLight *light;
    } unk88;
    /* 0x8C */ s32 unk8C;
} InitObject;

typedef struct ExitEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 padA[8];
    /* 0x12 */ u8 radius;
    /* 0x13 */ u8 yaw;
    /* 0x14 */ u8 pad14;
    /* 0x15 */ s8 unk15;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ s8 unk18;
    /* 0x19 */ u8 pad19[2];
    /* 0x1B */ u8 pitch;
} ExitEntry;

typedef struct Exit {
    /* 0x00 */ Vec3f normal;
    /* 0x0C */ f32 distance;
    /* 0x10 */ s32 radius;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
} Exit;

typedef struct StaticcamEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 roll;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 yaw;
} StaticcamEntry;

typedef struct SetupEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 yaw;
} SetupEntry;

typedef struct DoorEntry {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x, y, z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 openAngle;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 modelIndex;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 type;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 scale;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 textureScale;
    /* 0x17 */ u8 unk17;
    /* 0x18 */ s16 pitch;
    /* 0x1A */ u8 openSpeed;
    /* 0x1B */ u8 closeSpeed;
    /* 0x1C */ u8 openIdleSpeed;
    /* 0x1D */ u8 closedIdleSpeed;
    /* 0x1E */ u8 openMove;
    /* 0x1F */ u8 closeMove;
    /* 0x20 */ u8 openIdleMove;
    /* 0x21 */ u8 closedIdleMove;
    /* 0x22 */ u8 unk22;
} DoorEntry;

typedef struct Door {
    /* 0x00 */ f32 homeY;
    /* 0x04 */ f32 textureScale;
    /* 0x08 */ u8 pad8[8];
    /* 0x10 */ s32 unk10;
    /* 0x14 */ f32 openSpeed;
    /* 0x18 */ f32 closeSpeed;
    /* 0x1C */ f32 openIdleSpeed;
    /* 0x20 */ f32 closedIdleSpeed;
    /* 0x24 */ f32 animSpeed;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s16 openAngle;
    /* 0x2E */ s16 yaw;
    /* 0x30 */ s16 pitch;
    /* 0x32 */ s16 turnSpeed;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ s16 unk36;
    /* 0x38 */ s16 sounds[3];
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ u16 unk40;
    /* 0x42 */ u8 type;
    /* 0x43 */ u8 unk43;
    /* 0x44 */ u8 unk44;
    /* 0x45 */ u8 unk45;
    /* 0x46 */ u8 openMove;
    /* 0x47 */ u8 closeMove;
    /* 0x48 */ u8 openIdleMove;
    /* 0x49 */ u8 closedIdleMove;
    /* 0x4A */ u8 unk4A;
    /* 0x4B */ u8 unk4B;
} Door;

typedef struct DoorSwitchEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 yaw;
    /* 0x0B */ u8 pitch;
    /* 0x0C */ u8 roll;
    /* 0x0D */ u8 scale;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
} DoorSwitchEntry;

typedef struct DoorSwitch {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
} DoorSwitch;

typedef struct FogEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 radius;
} FogEntry;

typedef struct SkyEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
} SkyEntry;

typedef struct AudioPointEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 soundId;
    /* 0x0C */ u16 range;
    /* 0x0E */ u8 volume;
    /* 0x0F */ u8 minVolume;
    /* 0x10 */ u8 pitch;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 priority;
} AudioPointEntry;

typedef struct AudioPoint {
    /* 0x00 */ u16 soundId;
    /* 0x02 */ u16 range;
    /* 0x04 */ u8 volume;
    /* 0x05 */ u8 minVolume;
    /* 0x06 */ u8 pitch;
    /* 0x08 */ SoundMask *soundMask;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 priority;
} AudioPoint;

typedef struct AudioLineEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 type;
    /* 0x0B */ u8 volume;
    /* 0x0C */ u16 soundId;
    /* 0x0E */ u8 lineId;
    /* 0x0F */ u8 vertexId;
    /* 0x10 */ u16 range;
    /* 0x12 */ u8 minVolume;
    /* 0x13 */ u8 pitch;
    /* 0x14 */ u8 falloff;
    /* 0x15 */ u8 priority;
} AudioLineEntry;

typedef struct AudioLineVertex {
    /* 0x00 */ u8 type;
    /* 0x02 */ u16 soundId;
    /* 0x04 */ u16 range;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ u8 lineId;
    /* 0x0D */ u8 vertexId;
    /* 0x0E */ u8 volume;
    /* 0x0F */ u8 minVolume;
    /* 0x10 */ u8 pitch;
    /* 0x11 */ u8 falloff;
    /* 0x12 */ u8 priority;
} AudioLineVertex;

typedef struct TexscrollEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 textureIndex;
    /* 0x0C */ s8 speedU;
    /* 0x0D */ s8 speedV;
} TexscrollEntry;

typedef struct Texscroll {
    /* 0x00 */ s16 textureIndex;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 speedU;
    /* 0x06 */ s16 speedV;
    /* 0x08 */ s16 offsetU;
    /* 0x0A */ s16 offsetV;
} Texscroll;

typedef struct InitTrack {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ s16 numberOfTextures;
} InitTrack;

typedef struct LensflareEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 red;
    /* 0x13 */ u8 green;
    /* 0x14 */ u8 blue;
    /* 0x15 */ u8 alpha;
} LensflareEntry;

typedef struct FlareswitchEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 radius;
} FlareswitchEntry;

typedef struct SplinecamNodeEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 spline;
    /* 0x0B */ u8 node;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 flagsD;
    /* 0x0E */ u8 flagsE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 pad10[2];
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 pad13[2];
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ s16 targetX, targetY, targetZ;
    /* 0x1E */ u16 unk1E;
    /* 0x20 */ u16 unk20;
    /* 0x22 */ u16 unk22;
    /* 0x24 */ u8 unk24;
} SplinecamNodeEntry;

typedef struct SplinecamNode {
    /* 0x00 */ u8 spline;
    /* 0x01 */ u8 node;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ Vec3f target;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 pad2F[9];
    /* 0x38 */ u8 unk38;
    /* 0x39 */ u8 unk39;
    /* 0x3A */ u8 unk3A;
    /* 0x3B */ u8 pad3B[9];
    /* 0x44 */ u8 unk44;
    /* 0x45 */ u8 unk45;
    /* 0x46 */ u8 unk46;
} SplinecamNode;

typedef struct HitstaticEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 modelIndex;
    /* 0x0B */ u8 scale;
    /* 0x0C */ u8 yaw;
} HitstaticEntry;

typedef struct OverrideCEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 innerRadius;
    /* 0x0C */ u16 outerRadius;
    /* 0x0E */ u16 unkE;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 offsetX, offsetY, offsetZ;
    /* 0x1A */ s16 innerHeight;
    /* 0x1C */ s16 outerHeight;
} OverrideCEntry;

typedef struct OverrideC {
    /* 0x00 */ f32 innerRadius;
    /* 0x04 */ f32 innerTop;
    /* 0x08 */ f32 innerBottom;
    /* 0x0C */ f32 outerRadius;
    /* 0x10 */ f32 outerTop;
    /* 0x14 */ f32 outerBottom;
    /* 0x18 */ u32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ Vec3f position;
} OverrideC;

typedef struct AIPointEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 unk12;
} AIPointEntry;

typedef struct AIPoint {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 unk2;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 unkA;
} AIPoint;

typedef struct SquadronEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 columns;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 unk16;
    /* 0x17 */ u8 unk17;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 spread;
    /* 0x1A */ s8 offsetX, offsetY, offsetZ;
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ s8 unk1F;
    /* 0x20 */ s8 unk20;
    /* 0x21 */ s8 unk21;
    /* 0x22 */ u8 unk22;
    /* 0x23 */ u8 unk23;
    /* 0x24 */ u8 formation;
    /* 0x25 */ s8 startYaw;
    /* 0x26 */ s8 unk26;
    /* 0x27 */ s8 unk27;
    /* 0x28 */ u8 unk28;
    /* 0x29 */ u8 kind;
    /* 0x2A */ u8 delayMin;
    /* 0x2B */ u8 delayMax;
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 id;
    /* 0x2E */ u8 sightRange;
    /* 0x2F */ u8 viewAngle;
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 door;
    /* 0x32 */ u8 unk32;
    /* 0x33 */ u8 unk33;
    /* 0x34 */ u8 unk34;
    /* 0x35 */ u8 unk35;
    /* 0x36 */ u16 objectId;
    /* 0x38 */ s8 maxSpeed;
    /* 0x39 */ s8 minSpeed;
    /* 0x3A */ u16 flags;
    /* 0x3C */ u8 acceleration;
    /* 0x3D */ u8 damage;
    /* 0x3E */ u8 bonus;
    /* 0x3F */ s8 region;
    /* 0x40 */ u16 unk40;
} SquadronEntry;

typedef struct Squadron {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 columns;
    /* 0x02 */ u8 unk2;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 spread;
    /* 0x10 */ s8 offsetX, offsetY, offsetZ;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ s8 unk15;
    /* 0x16 */ s8 unk16;
    /* 0x17 */ s8 unk17;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ u16 kind : 4;
    /* 0x1A */ u16 formation : 4;
    /* 0x1B */ s8 startYaw;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ u8 sightRange;
    /* 0x20 */ u8 viewAngle;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 unk22;
    /* 0x23 */ u8 unk23;
    /* 0x24 */ s8 maxSpeed;
    /* 0x25 */ s8 minSpeed;
    /* 0x26 */ u8 acceleration;
    /* 0x27 */ u8 damage;
    /* 0x28 */ u16 flags;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ u16 objectId;
    /* 0x2E */ s16 timer;
    /* 0x30 */ u8 state;
    /* 0x31 */ u8 mode;
    /* 0x32 */ u8 movement;
    /* 0x33 */ u8 unk33;
    /* 0x34 */ u8 unk34_2 : 6;
    /* 0x34 */ u8 unk34_0 : 2;
    /* 0x35 */ u8 unk35;
    /* 0x36 */ u8 unk36;
    /* 0x37 */ u8 unk37;
    /* 0x38 */ u8 unk38;
    /* 0x39 */ u8 unk39;
    /* 0x3A */ s16 unk3A;
    /* 0x3C */ s16 nodes;
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ s16 pointX, pointY, pointZ;
    /* 0x48 */ Vec3f position;
    /* 0x54 */ InitObject *target;
    /* 0x58 */ InitObject *leader;
    /* 0x5C */ InitObject *owner;
    /* 0x60 */ u8 delayMin;
    /* 0x61 */ u8 delayMax;
    /* 0x62 */ u8 unk62;
    /* 0x63 */ u8 unk63;
    /* 0x64 */ u8 id;
    /* 0x65 */ s8 pointIndex;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s16 unk68;
    /* 0x6A */ s16 unk6A;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ u8 unk74;
    /* 0x75 */ u8 door;
    /* 0x76 */ u8 unk76;
    /* 0x77 */ u8 path;
    /* 0x78 */ s8 unk78;
    /* 0x79 */ u8 pad79;
    /* 0x7A */ s8 region;
    /* 0x7B */ u8 bonus;
    /* 0x7C */ u8 pad7C[0x16];
    /* 0x92 */ u16 unk92;
} Squadron;

typedef struct AIJunctionEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 id;
} AIJunctionEntry;

typedef struct AIJunction {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u8 flags;
    /* 0x11 */ u8 id;
} AIJunction;

s32 __MODULE00136 = 136;

// Each group holds three sounds, then the doors that use them.
s16 gDoorGroup0[] = {
    9,    10,   11,   31,   201,  76,   171,  221,  202,  320, 203,
    204,  205,  218,  429,  249,  457,  413,  397,  543,  708, DOOR_GROUP_END,
};
s16 gDoorGroup1[] = { 448, 449, 450, 526, DOOR_GROUP_END };
s16 gDoorGroup2[] = { 508, 509, 510, 712, DOOR_GROUP_END };
s16 gDoorGroup3[] = { 508, 517, 518, 87, 297, 796, 635, DOOR_GROUP_END };
s16 gDoorGroup4[] = { 508, 509, 510, 331, 409, DOOR_GROUP_END };
s16 gDoorGroup5[] = { 0, 0, 0, 417, DOOR_GROUP_END };
s16 gDoorGroup6[] = { 0, 556, 0, 428, 704, DOOR_GROUP_END };
s16 gDoorGroup7[] = { 503, 0, 0, 703, DOOR_GROUP_END };
s16 gDoorGroup8[] = { 542, 0, 0, 117, DOOR_GROUP_END };
s16 gDoorGroup9[] = { 0, 480, 0, 427, 751, 26, 326, 621, 23, 47, 654, 820, 150, DOOR_GROUP_END };
s16 *gDoorGroups[] = {
    gDoorGroup0, gDoorGroup1, gDoorGroup2, gDoorGroup3, gDoorGroup4, gDoorGroup5,
    gDoorGroup6, gDoorGroup7, gDoorGroup8, gDoorGroup9, NULL,
};

extern s32 rl___MODULE00136; // The same word, reached through the import table.
extern PatrolNode *PatrolNodes;

s32 objAnimSetMove(InitObject *obj, s32 move, f32 frame);
void hitInitObjectHit(InitObject *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ,
                      f32 radius, f32 height, f32 arg9, f32 argA, u16 flags);
u8 amSoundIsLooped(u16 soundId);
void amCreateAudioPoint(u16 soundId, f32 x, f32 y, f32 z, u8 arg4, u8 minVolume, u8 volume, u16 range, u8 arg8,
                        u8 pitch, u8 priority, s32 argB, SoundMask **soundMask);
void objFreeObject(InitObject *obj);
void amAudioLineAddVertex(u8 type, u16 soundId, f32 x, f32 y, f32 z, u8 minVolume, u8 volume, u8 pitch, u8 priority,
                          u16 range, u8 falloff, u8 lineId, u8 vertexId);
InitTrack *trackGetTrack(void);
void *addRomdefLight(InitObject *obj, LevelObjectEntryCommon *entry);
void splinecamMakeSpline(s32 index);
void cameraAddOverrideObject(InitObject *obj);
InitObject **squadsGetSquadronList(s32 *count);

void exitInit(InitObject *obj, ExitEntry *entry) {
    Exit *exit;

    if (entry->radius < 5) {
        obj->trans.scale = 0.05f;
    } else {
        obj->trans.scale = entry->radius * 0.01f;
    }
    exit = (Exit *) obj->data;
    obj->trans.rotation.y_rotation = (entry->yaw & 0xFF) << 10;
    obj->trans.rotation.x_rotation = (entry->pitch & 0xFF) << 10;
    exit->normal.x = Sinf(obj->trans.rotation.y_rotation) * Cosf(obj->trans.rotation.x_rotation);
    exit->normal.y = -Sinf(obj->trans.rotation.x_rotation);
    exit->normal.z = Cosf(obj->trans.rotation.y_rotation) * Cosf(obj->trans.rotation.x_rotation);
    exit->distance = -((exit->normal.x * obj->trans.x_position) + (exit->normal.y * obj->trans.y_position) +
                       (exit->normal.z * obj->trans.z_position));
    exit->radius = entry->radius;
    exit->unk14 = entry->unk18;
    exit->unk16 = entry->unk15;
}

void staticcamInit(InitObject *obj, StaticcamEntry *entry) {
    obj->trans.rotation.y_rotation = entry->yaw;
    obj->trans.rotation.x_rotation = entry->pitch;
    obj->trans.rotation.z_rotation = entry->roll;
    staticcamAdd((Camera *) obj);
}

void setupInit(InitObject *obj, SetupEntry *entry) {
    runlinkSetDestructTimer(rl___MODULE00136, 2, 2);
    obj->unk88.value = entry->unkA;
    obj->unk8C = entry->unkB;
    obj->trans.rotation.y_rotation = (entry->yaw & 0xFF) << 10;
}

void doorInit(InitObject *obj, DoorEntry *entry) {
    Door *door;
    InitModelInstance *model;
    ObjectModel_JFG *objModel;
    Vertex *vertex;
    ModelVertex *source;
    s16 minY;
    s16 maxY;
    f32 scale;
    f32 radius;
    f32 bound;
    s16 *bounds;
    s32 i;
    s32 j;
    s32 found;
    s16 *group;
    s16 **groups;

    door = (Door *) obj->data;
    door->homeY = obj->trans.y_position;
    door->unk36 = entry->unkE << 1;
    door->unk40 = entry->unk10;
    door->type = entry->type;
    door->unk43 = entry->unk12;
    door->yaw = entry->yaw;
    door->pitch = entry->pitch;
    door->openAngle = entry->openAngle;
    door->unk44 = entry->unk14;
    door->unk45 = entry->unk15;
    door->textureScale = entry->textureScale * 0.015625f;
    door->unk4A = 0;
    if (entry->unk17) {
        door->unk28 = entry->unk17;
    } else {
        door->unk28 = 255;
    }
    if (door->type == DOOR_ROTATING_LONG) {
        door->unk40 *= 10;
        door->type = DOOR_ROTATING;
    }
    switch (door->type) {
        case DOOR_ROTATING:
            if (door->openAngle < 0) {
                door->turnSpeed = -0x80;
            } else {
                door->turnSpeed = 0x80;
            }
            break;
        case DOOR_ANIMATED:
            door->openMove = entry->openMove;
            door->openSpeed = entry->openSpeed * 0.01f;
            if (entry->openMove == DOOR_NO_VALUE) {
                door->openMove = entry->closeMove;
                door->openSpeed = -(f32) entry->openSpeed * 0.01f;
            } else {
                door->openMove = entry->openMove;
                door->openSpeed = entry->openSpeed * 0.01f;
            }
            if (entry->closeMove == DOOR_NO_VALUE) {
                door->closeMove = entry->openMove;
                door->closeSpeed = -(f32) entry->closeSpeed * 0.01f;
            } else {
                door->closeMove = entry->closeMove;
                door->closeSpeed = entry->closeSpeed * 0.01f;
            }
            door->openIdleMove = entry->openIdleMove;
            door->openIdleSpeed = entry->openIdleSpeed * 0.01f;
            door->closedIdleMove = entry->closedIdleMove;
            door->closedIdleSpeed = entry->closedIdleSpeed * 0.01f;
            if (door->closedIdleMove == DOOR_NO_VALUE) {
                objAnimSetMove(obj, door->closeMove, 0.0f);
                door->animSpeed = door->closeSpeed;
            } else {
                objAnimSetMove(obj, door->closedIdleMove, 0.0f);
                door->animSpeed = door->closedIdleSpeed;
            }
            if (door->openIdleMove != DOOR_NO_VALUE) {
                obj->modelIndex = 1;
            } else {
                obj->modelIndex = entry->modelIndex;
            }
            break;
        default:
            if (door->openAngle < 0) {
                door->turnSpeed = -0x100;
            } else {
                door->turnSpeed = 0x100;
            }
            break;
    }
    door->unk10 = 0;
    door->unk34 = 0;
    if (door->unk43 == 0) {
        door->unk3E = 0;
    } else {
        door->unk3E = 8;
    }
    door->unk4B = entry->unk22;
    obj->trans.rotation.y_rotation = door->yaw & 0xFFF0;
    obj->trans.rotation.x_rotation = door->pitch & 0xFFF0;
    radius = 0.0f;
    if (door->type != DOOR_ANIMATED) {
        obj->modelIndex = entry->modelIndex;
    }
    scale = entry->scale;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale *= 0.015625f;
    obj->trans.scale = obj->header->scale * scale;
    if (obj->modelIndex >= obj->header->modelCount) {
        obj->modelIndex = 0;
    }
    for (i = 0; i < obj->header->modelCount; i++) {
        model = obj->models[i];
        objModel = model->objModel;
        if (objModel->unk4E == 0) {
            minY = 32000;
            maxY = -32000;
            source = objModel->vertices;
            vertex = model->vertices;
            for (j = 0; j < objModel->numberOfVertices; j++) {
                scale = source->y * door->textureScale;
                vertex->y = scale;
                if (maxY < vertex->y) {
                    maxY = vertex->y;
                }
                if (vertex->y < minY) {
                    minY = vertex->y;
                }
                source++;
                vertex++;
            }
            model->bounds[1] = minY;
            model->bounds[4] = maxY;
            bounds = model->bounds;
            for (j = 0; j < MODEL_BOUNDS_COUNT; j++, bounds++) {
                bound = *bounds;
                if (bound < 0.0f) {
                    bound = -bound;
                }
                if (radius < bound) {
                    radius = bound;
                }
            }
            obj->radius = obj->trans.scale * radius;
        }
    }
    door->sounds[0] = 0;
    door->sounds[1] = 0;
    door->sounds[2] = 0;
    for (groups = gDoorGroups, found = FALSE; *groups != NULL && !found; groups++) {
        group = *groups;
        for (i = DOOR_GROUP_FIRST_ID; group[i] != DOOR_GROUP_END && !found; i++) {
            if (entry->objectId == group[i]) {
                found = TRUE;
                door->sounds[0] = group[0];
                door->sounds[1] = group[1];
                door->sounds[2] = group[2];
            }
        }
    }
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, obj->trans.scale * 32.0f, obj->trans.scale * 32.0f, -1.0f, 1.0f, 1);
}

void doorSwitchInit(InitObject *obj, DoorSwitchEntry *entry) {
    DoorSwitch *doorSwitch;
    f32 scale;

    doorSwitch = (DoorSwitch *) obj->data;
    doorSwitch->unk4 = 0;
    doorSwitch->unk8 = 0;
    doorSwitch->unk0 = 0.0f;
    doorSwitch->unk9 = entry->unkE;
    doorSwitch->unkA = 255;
    doorSwitch->unkB = 0;
    doorSwitch->unkC = entry->unkF;
    scale = entry->scale;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale /= 64;
    obj->trans.scale = obj->header->scale * scale;
    obj->trans.rotation.y_rotation = entry->yaw << 8;
    obj->trans.rotation.x_rotation = entry->pitch << 8;
    obj->trans.rotation.z_rotation = entry->roll << 8;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
}

void fogInit(InitObject *obj, FogEntry *entry) {
    f32 radius;

    radius = entry->radius * 8.0f;
    radius *= radius;
    obj->unk88.distance = radius;
}

void skyInit(InitObject *obj, SkyEntry *entry) {
    obj->unk88.value = entry->unkA;
    obj->unk8C = entry->unkB;
}

void audioPointInit(InitObject *obj, AudioPointEntry *entry) {
    AudioPoint *point;

    point = (AudioPoint *) obj->data;
    point->soundId = entry->soundId;
    point->range = entry->range;
    point->unkC = entry->unk11;
    point->pitch = entry->pitch;
    point->volume = entry->volume;
    point->minVolume = entry->minVolume;
    point->priority = entry->priority;
    point->soundMask = NULL;
    if (amSoundIsLooped(point->soundId)) {
        amCreateAudioPoint(point->soundId, entry->common.x, entry->common.y, entry->common.z, 9, point->minVolume,
                           point->volume, point->range, point->unkC, point->pitch, point->priority, 0,
                           &point->soundMask);
    } else {
        amCreateAudioPoint(point->soundId, entry->common.x, entry->common.y, entry->common.z, 10, point->minVolume,
                           point->volume, point->range, point->unkC, point->pitch, point->priority, 0,
                           &point->soundMask);
    }
    objFreeObject(obj);
}

void audioLineInit(InitObject *obj, AudioLineEntry *entry) {
    AudioLineVertex *line;

    line = (AudioLineVertex *) obj->data;
    line->type = entry->type;
    line->soundId = entry->soundId;
    line->lineId = entry->lineId;
    line->vertexId = entry->vertexId;
    line->unk8 = 0;
    line->range = entry->range;
    line->falloff = entry->falloff;
    line->pitch = entry->pitch;
    line->volume = entry->volume;
    line->minVolume = entry->minVolume;
    line->priority = entry->priority;
    amAudioLineAddVertex(line->type, line->soundId, entry->common.x, entry->common.y, entry->common.z,
                         line->minVolume, line->volume, line->pitch, line->priority, line->range, line->falloff,
                         line->lineId, line->vertexId);
    objFreeObject(obj);
}

void texscrollInit(InitObject *obj, TexscrollEntry *entry, s32 arg2) {
    Texscroll *scroll;
    InitTrack *track;

    scroll = (Texscroll *) obj->data;
    track = trackGetTrack();
    scroll->textureIndex = entry->textureIndex;
    if (scroll->textureIndex < 0) {
        scroll->textureIndex = 0;
    }
    if (scroll->textureIndex >= track->numberOfTextures) {
        scroll->textureIndex = track->numberOfTextures - 1;
    }
    scroll->speedU = entry->speedU;
    scroll->speedV = entry->speedV;
    if (arg2 == 0) {
        scroll->offsetU = 0;
        scroll->offsetV = 0;
    }
}

void rgbalightInit(InitObject *obj, LevelObjectEntryCommon *entry, UNUSED s32 arg2) {
    obj->data = addRomdefLight(obj, entry);
}

void lensflareInit(InitObject *obj, LensflareEntry *entry) {
    UnkStruct_Arg1 light;

    light.unk0 = 0x21;
    light.unk18 = -1;
    if (entry->unkE) {
        light.unk0 = 0x23;
    }
    if (entry->unkF) {
        light.unk0 |= 4;
    }
    if (entry->unk10) {
        light.unk18 = 97;
    }
    light.unk1 = 80;
    light.unk2 = entry->unkC;
    light.unk4 = entry->unkA;
    light.unk6 = 0;
    light.unk8 = 0.0f;
    light.unkC = 0.0f;
    light.unk10 = 0.0f;
    light.unk14 = entry->red;
    light.unk15 = entry->green;
    light.unk16 = entry->blue;
    light.unk17 = entry->alpha;
    light.unk1A = 100;
    light.unk1C = 100;
    light.unk1E = -1;
    light.unk1F = 1;
    obj->unk88.light = camlightAdd((CamLight_inner *) obj, &light);
}

void flareswitchInit(InitObject *obj, FlareswitchEntry *entry, UNUSED s32 arg2) {
    obj->trans.scale = entry->radius;
    obj->trans.scale /= 40.0f;
}

void waveswellInit(UNUSED InitObject *obj, UNUSED LevelObjectEntryCommon *entry, UNUSED s32 arg2) {
}

void splinecamnodeInit(InitObject *obj, SplinecamNodeEntry *entry, UNUSED s32 arg2) {
    SplinecamNode *node;

    node = (SplinecamNode *) obj->data;
    node->spline = entry->spline;
    node->node = entry->node;
    node->unk4 = entry->unk24;
    node->unk2 = entry->unkC << 2;
    node->unk2C = entry->unkF;
    node->unk2D = entry->flagsD & 1;
    node->unk2E = entry->flagsE & 1;
    node->unk38 = entry->unk12;
    node->unk39 = entry->flagsD & 2;
    node->unk3A = entry->flagsE & 2;
    node->unk44 = entry->unk15;
    node->unk45 = entry->flagsD & 4;
    node->unk46 = entry->flagsE & 4;
    node->position.x = entry->common.x;
    node->position.y = entry->common.y;
    node->position.z = entry->common.z;
    node->target.x = entry->targetX;
    node->target.y = entry->targetY;
    node->target.z = entry->targetZ;
    node->unk20 = entry->unk1E;
    node->unk24 = entry->unk20;
    node->unk28 = entry->unk22;
    splinecamMakeSpline(node->spline);
}

void hitstaticInit(InitObject *obj, HitstaticEntry *entry) {
    InitModelInstance *model;
    f32 scale;
    f32 radius;
    f32 bound;
    s16 *bounds;
    s32 i;

    scale = entry->scale & 0xFF;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale *= 0.015625f;
    obj->trans.scale = obj->header->scale * scale;
    if (obj->shadow != NULL) {
        obj->shadow->scale = obj->header->shadowScale * scale;
    }
    obj->modelIndex = entry->modelIndex;
    obj->trans.rotation.y_rotation = entry->yaw << 8;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    if (obj->modelIndex >= obj->header->modelCount) {
        obj->modelIndex = 0;
    }
    model = obj->models[obj->modelIndex];
    radius = 0.0f;
    bounds = model->bounds;
    for (i = 0; i < MODEL_BOUNDS_COUNT; i++, bounds++) {
        bound = *bounds;
        if (bound < 0.0f) {
            bound = -bound;
        }
        if (radius < bound) {
            radius = bound;
        }
    }
    obj->radius = obj->trans.scale * radius;
}

void overrideCInit(InitObject *obj, OverrideCEntry *entry, s32 arg2) {
    OverrideC *override;

    override = (OverrideC *) obj->data;
    override->innerRadius = entry->innerRadius;
    override->innerTop = entry->common.y + entry->innerHeight;
    override->innerBottom = entry->common.y - entry->innerHeight;
    override->outerRadius = entry->outerRadius;
    override->outerTop = entry->common.y + entry->outerHeight;
    override->outerBottom = entry->common.y - entry->outerHeight;
    override->unk18 = (f32) entry->unkE;
    override->unk1C = entry->unk10;
    override->unk20 = entry->unk12;
    override->position.x = obj->trans.x_position + entry->offsetX;
    override->position.y = obj->trans.y_position + entry->offsetY;
    override->position.z = obj->trans.z_position + entry->offsetZ;
    if (arg2 == 0) {
        cameraAddOverrideObject(obj);
    }
}

void AIPointInit(InitObject *obj, AIPointEntry *entry) {
    AIPoint *point;

    point = (AIPoint *) obj->data;
    point->unk0 = entry->unkA;
    point->unk1 = entry->unkB;
    point->unk2 = entry->unkC;
    point->unk3 = entry->unkD;
    point->unk4 = entry->unkE;
    point->unk6 = entry->unkF;
    point->unk5 = 0;
    point->unk8 = entry->unk10;
    point->unk9 = entry->unk11;
    point->unkA = entry->unk12;
}

// Finds the nearest squadron that can own a static one.
InitObject *squadronFindNearestOwner(InitObject *obj) {
    s32 count;
    InitObject **squadrons;
    InitObject *closest;
    InitObject *other;
    f32 closestDistance;
    f32 distance;

    squadrons = squadsGetSquadronList(&count);
    closest = NULL;
    closestDistance = SQUADRON_SEARCH_RANGE;
    while (count--) {
        other = squadrons[count];
        if (obj != other && ((Squadron *) other->data)->kind != SQUADRON_STATIC) {
            distance = GetRangeSquared(other->trans.x_position, other->trans.y_position, other->trans.z_position,
                                       obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
            if (distance < closestDistance) {
                closestDistance = distance;
                closest = other;
            }
        }
    }
    return closest;
}

void SquadronInit(InitObject *obj, SquadronEntry *entry) {
    PatrolNode *node;
    Squadron *squadron;

    squadron = (Squadron *) obj->data;
    squadron->id = entry->id;
    if (squadron->kind == SQUADRON_STATIC) {
        if (squadron->owner == NULL) {
            squadron->owner = squadronFindNearestOwner(obj);
        }
        entry->columns = 0;
    }
    squadron->objectId = entry->objectId;
    squadron->columns = entry->columns;
    squadron->unk3 = entry->unkC;
    squadron->unk4 = entry->unkD;
    squadron->unk5 = entry->unkE;
    squadron->unk6 = entry->unkF;
    squadron->unk7 = entry->unk10;
    squadron->unk8 = entry->unk11;
    squadron->unk9 = entry->unk12;
    squadron->unkA = entry->unk13;
    squadron->unkB = entry->unk14;
    squadron->unk2 = entry->unk15;
    squadron->unkC = entry->unk16;
    squadron->unkD = entry->unk17;
    squadron->unkE = entry->unk18;
    squadron->spread = entry->spread;
    squadron->offsetX = entry->offsetX;
    squadron->offsetY = entry->offsetY;
    squadron->offsetZ = entry->offsetZ;
    squadron->unk13 = entry->unk1D;
    squadron->unk14 = entry->unk1E;
    squadron->unk15 = entry->unk1F;
    squadron->unk16 = entry->unk20;
    squadron->unk17 = entry->unk21;
    squadron->unk18 = entry->unk22;
    squadron->unk19 = entry->unk23;
    squadron->kind = entry->kind;
    squadron->formation = entry->formation;
    squadron->startYaw = entry->startYaw;
    squadron->unk1C = entry->unk26;
    squadron->unk1D = entry->unk27;
    squadron->unk1E = entry->unk28;
    squadron->unk76 = entry->unk35;
    squadron->sightRange = entry->sightRange;
    squadron->viewAngle = entry->viewAngle;
    squadron->unk21 = entry->unk30;
    squadron->unk22 = entry->unk32;
    squadron->unk23 = entry->unk33;
    squadron->unk2A = entry->unk34 << 8;
    squadron->maxSpeed = entry->maxSpeed;
    squadron->minSpeed = entry->minSpeed;
    squadron->flags = entry->flags & ~8;
    squadron->acceleration = entry->acceleration;
    squadron->damage = entry->damage;
    squadron->unk34_0 = entry->unkA;
    squadron->delayMin = entry->delayMin;
    squadron->delayMax = entry->delayMax;
    squadron->unk33 = 0;
    squadron->unk34_2 = 0;
    squadron->unk35 = 0;
    squadron->timer = 1;
    squadron->unk37 = 0;
    squadron->unk38 = 1;
    squadron->unk39 = 1;
    squadron->unk3A = 0;
    squadron->nodes = 0;
    squadron->target = NULL;
    squadron->position.x = obj->trans.x_position;
    squadron->position.y = obj->trans.y_position;
    squadron->position.z = obj->trans.z_position;
    squadron->bonus = entry->bonus;
    squadron->unk66 = 0;
    squadron->unk68 = 0;
    squadron->unk6A = 0;
    squadron->unk6C = 1.0f;
    squadron->unk70 = 0.0f;
    squadron->unk62 = entry->unk2C;
    squadron->unk74 = 0;
    squadron->door = entry->door;
    squadron->path = 255;
    squadron->unk36 = 0;
    squadron->unk78 = -1;
    squadron->region = entry->region;
    squadron->pointX = obj->trans.x_position;
    squadron->pointY = obj->trans.y_position;
    squadron->pointZ = obj->trans.z_position;
    squadron->pointIndex = 0;
    squadron->unk92 = entry->unk40;
    if (squadron->leader == NULL) {
        squadron->unk63 = 0;
        squadron->count = 0;
    }
    obj->trans.rotation.y_rotation = 0xC000 - (squadron->startYaw << 8);
    if (squadron->formation == SQUADRON_PATROL) {
        node = &PatrolNodes[GetClosestPatrolNode(obj->trans.x_position, obj->trans.y_position,
                                                 obj->trans.z_position, 0)];
        if (node != NULL && node->f17hi) {
            squadron->unk33 = 31;
        }
    }
}

void AIJunctionInit(InitObject *obj, AIJunctionEntry *entry) {
    AIJunction *junction;
    u8 id;
    InitObject **objects;
    s32 first;
    s32 last;
    InitObject *other;
    s32 i;
    s32 found;

    id = 0;
    junction = (AIJunction *) obj->data;
    objects = (InitObject **) objGetObjList(&first, &last);
    if (junction != NULL && entry != NULL) {
        junction->flags &= ~1;
        if (entry->id) {
            junction->id = entry->id;
        } else {
            // Take the first number that no other junction uses.
            do {
                id++;
                found = FALSE;
                for (i = first; i < last; i++) {
                    other = objects[i];
                    if (other->behaviorId == BEHAVIOR_AI_JUNCTION) {
                        junction = (AIJunction *) other->data;
                        if (other != obj && junction->id == id) {
                            found = TRUE;
                            break;
                        }
                    }
                }
            } while (found);
            entry->id = id;
            junction->id = id;
        }
    }
}
