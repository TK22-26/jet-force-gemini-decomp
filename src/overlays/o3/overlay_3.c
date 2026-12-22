// RunLink resolves these imports at load time.
#define mathSin rl_mathSin
#define mathCos rl_mathCos
#define GetFormationInfo rl_GetFormationInfo
#define SpiderMover rl_SpiderMover
#define DragonflyMover rl_DragonflyMover
#define FlopsyDogMover rl_FlopsyDogMover
#define AntShipMover rl_AntShipMover
#define GalaxianBatsMover rl_GalaxianBatsMover
#define FloaterMover rl_FloaterMover
#define SmartMover rl_SmartMover
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define objGetClosestClass rl_objGetClosestClass
#define GetSquaddieFromIdentifiers rl_GetSquaddieFromIdentifiers
#define GetRange rl_GetRange
#define mathRnd rl_mathRnd
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndPlayXYZ rl_amSndPlayXYZ
#define objSetupObject rl_objSetupObject
#define mathOneFloatPY rl_mathOneFloatPY
#define objFreeObject rl_objFreeObject
#define hitInitObjectHit rl_hitInitObjectHit
#define objRegisterDependancy rl_objRegisterDependancy
#define refractInit rl_refractInit
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define amSndSetVolXYZ rl_amSndSetVolXYZ

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "math/math.h"
#define Arctanf rl_Arctanf
s32 rl_Arctanf(f32, f32);
#include "objects.h"
#include "audio.h"
#include "models.h"

typedef struct FormationSquadron {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 columns;
    /* 0x02 */ u8 scale;
    /* 0x03 */ u8 initialMode;
    /* 0x04 */ u8 pad4[8];
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 padE;
    /* 0x0F */ u8 spread;
    /* 0x10 */ s8 offsetX, offsetY, offsetZ;
    /* 0x13 */ u8 radius;
    /* 0x14 */ u8 verticalRange;
    /* 0x15 */ s8 triggerX, triggerY, triggerZ;
    /* 0x18 */ u8 triggerRadius;
    /* 0x19 */ u8 triggerHeight;
    /* 0x1A */ u16 f1Ahi : 4;
    /* 0x1A */ u16 f1Alo : 4;
    /* 0x1B */ s8 startYaw;
    /* 0x1C */ s8 startPitch;
    /* 0x1D */ s8 startSpeed;
    /* 0x1E */ u8 pathSpacing;
    /* 0x1F */ u8 sightRange;
    /* 0x20 */ u8 viewAngle;
    /* 0x21 */ u8 hearing;
    /* 0x22 */ u8 unk22, unk23;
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
    union {
        /* 0x34 */ u8 unk34;
        struct {
            /* 0x34 */ u8 savedBehaviour : 6;
            /* 0x34 */ u8 f34lo : 2;
        };
    };
    /* 0x35 */ u8 commandActive;
    /* 0x36 */ u8 sampleIndex;
    /* 0x37 */ u8 pad37[5];
    /* 0x3C */ s16 nodes;
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ s16 pointX, pointY, pointZ;
    /* 0x46 */ u8 pad46[2];
    /* 0x48 */ Vec3f position;
    /* 0x54 */ struct Object *target;
    /* 0x58 */ struct Object *leader;
    /* 0x5C */ u8 pad5C[4];
    /* 0x60 */ u8 delayMin;
    /* 0x61 */ u8 delayMax;
    /* 0x62 */ u8 modelIndex;
    /* 0x63 */ u8 unk63;
    /* 0x64 */ u8 id;
    /* 0x65 */ s8 pointIndex;
    /* 0x66 */ s16 startX, startY, startZ;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ u8 sniperNode;
    /* 0x75 */ u8 door;
    /* 0x76 */ u8 spreadSpeed;
    /* 0x77 */ u8 path;
    /* 0x78 */ s8 pathSlot;
    /* 0x79 */ u8 pathCursor;
    /* 0x7A */ s8 region;
    /* 0x7B */ u8 bonus;
    /* 0x7C */ f32 soundDistance;
    /* 0x80 */ f32 soundPitch;
    /* 0x84 */ SoundMask *sound;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 objectFlag;
    /* 0x90 */ u8 disguise;
    /* 0x91 */ u8 reaction;
    /* 0x92 */ u32 range : 16;
} FormationSquadron;

typedef struct {
    u32 pad : 29;
    u32 b3_2 : 1;
} SquadFireFlags;

typedef struct FormationSquaddie {
    /* 0x00 */ u32 b0_31 : 1;
    /* 0x00 */ u32 b0_30 : 1;
    /* 0x00 */ u32 b0_29 : 1;
    /* 0x00 */ u32 b0_28 : 1;
    /* 0x00 */ u32 b0_27 : 1;
    /* 0x00 */ u32 b0_26 : 1;
    /* 0x00 */ u32 b0_25 : 1;
    /* 0x00 */ u32 b0_24 : 1;
    /* 0x01 */ u32 b1_7 : 1;
    /* 0x01 */ u32 b1_6 : 1;
    /* 0x01 */ u32 b1_5 : 1;
    /* 0x01 */ u32 raised : 1;
    /* 0x01 */ u32 b1_3 : 1;
    /* 0x01 */ u32 b1_2 : 1;
    /* 0x01 */ u32 b1_1 : 1;
    /* 0x01 */ u32 b1_0 : 1;
    /* 0x02 */ u32 b2_7 : 1;
    /* 0x02 */ u32 detached : 1;
    /* 0x02 */ u32 b2_5 : 1;
    /* 0x02 */ u32 b2_4 : 1;
    /* 0x02 */ u32 b2_3 : 1;
    /* 0x02 */ u32 b2_2 : 1;
    /* 0x02 */ u32 tracking : 1;
    /* 0x02 */ u32 b2_0 : 1;
    /* 0x03 */ u32 b3_7 : 1;
    /* 0x03 */ u32 b3_6 : 1;
    u32 b3_5 : 1;
    /* 0x03 */ u32 b3_4 : 1;
    /* 0x03 */ u32 b3_3 : 1;
    /* 0x03 */ u32 b3_2 : 1;
    /* 0x03 */ u32 sightChecked : 1;
    /* 0x03 */ u32 visible : 1;
    /* 0x04 */ u32 slot0 : 3;
    /* 0x04 */ u32 slot1 : 3;
    /* 0x04 */ u32 slot2 : 3;
    /* 0x05 */ u32 slot3 : 3;
    /* 0x05 */ u32 bounceTimer : 3;
    /* 0x05 */ u32 alerted : 1;
    /* 0x06 */ u32 b6_7 : 1;
    u32 b6_6 : 1;
    u32 b6_5 : 1;
    u32 b6_4 : 1;
    u32 b6_3 : 1;
    u32 b6_2 : 1;
    u32 jointFrames : 2;
    /* 0x07 */ u32 removed : 1;
    /* 0x07 */ u32 b7_6 : 1;
    u32 b7_5 : 1;
    u32 b7_4 : 1;
    u32 b7_3 : 1;
    u32 b7_2 : 1;
    u32 b7_1 : 1;
    u32 b7_0 : 1;
    /* 0x08 */ u8 b8_7 : 4;
    /* 0x08 */ u32 b8_3 : 1;
    u32 electrified : 1;
    u32 b8_1 : 2;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 state;
    /* 0x0B */ u8 missionOwner;
    /* 0x0C */ s16 turnOffset;
    /* 0x0E */ s16 turnRate;
    /* 0x10 */ s16 yawOffset;
    /* 0x12 */ u8 pad12;
    /* 0x13 */ u8 b13_4 : 4;
    u8 b13_0 : 4;
    /* 0x14 */ u8 squadId;
    /* 0x15 */ u8 index;
    /* 0x16 */ u8 pad16;
    /* 0x17 */ u8 unk17;
    /* 0x18 */ u8 surface;
    /* 0x19 */ u8 animIndex;
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 missionMode;
    /* 0x1C */ s16 heading;
    /* 0x1E */ s16 pitch;
    /* 0x20 */ f32 speed;
    /* 0x24 */ struct Object *squad;
    /* 0x28 */ struct Object *next;
    /* 0x2C */ Vec3f previous;
    /* 0x38 */ Vec3f target;
    /* 0x44 */ s16 spin[3];
    /* 0x4A */ u8 unk4A;
    /* 0x4B */ u8 unk4B;
    /* 0x4C */ s16 turnSpeed;
    /* 0x4E */ u16 unk4E;
    /* 0x50 */ u8 missionArgs[3];
    /* 0x53 */ s8 pointTimer;
    /* 0x54 */ s8 pointIndex;
    /* 0x55 */ u8 unk55;
    /* 0x56 */ s8 animLoops;
    /* 0x57 */ u8 objectFlag;
    /* 0x58 */ u16 unk58;
    /* 0x5A */ u16 disabled;
    /* 0x5C */ u8 pad5C[4];
    /* 0x60 */ f32 previousFrame;
    /* 0x64 */ struct Object *targetObj;
    /* 0x68 */ Vec3f origin;
    /* 0x74 */ Vec3f joint1;
    /* 0x80 */ Vec3f joint2;
    /* 0x8C */ s16 yaw1, yawSpeed1, pitch1, pitchSpeed1;
    /* 0x94 */ s16 yaw2, yawSpeed2, pitch2, pitchSpeed2;
    /* 0x9C */ s16 sightAngle;
    /* 0x9E */ u8 pad9E[2];
    /* 0xA0 */ u16 hitParts;
    /* 0xA2 */ u16 hitParts2;
    /* 0xA4 */ u16 hitParts3;
    /* 0xA6 */ s16 unkA6;
    union {
        /* 0xA8 */ Object *projectile;
        /* 0xA8 */ s16 tilt;
    };
    /* 0xAC */ Object *effect;
    /* 0xB0 */ SquadFireFlags *fireFlags;
    /* 0xB4 */ Object *flash;
    /* 0xB8 */ SoundMask *bounceSound;
    /* 0xBC */ SoundMask *sound;
    /* 0xC0 */ void *trackLight;
    /* 0xC4 */ void *light;
    /* 0xC8 */ Object *electricEffect;
} FormationSquaddie;

typedef struct {
    u16 objectID;
    u8 size, flags;
    s16 x, y, z;
} SquadSpawn;

typedef struct {
    SquadSpawn spawn;
    u8 yaw, pitch, speed;
    u8 rotation[3];
    u8 modelIndex;
    u8 squadId;
    s16 x, y, z;
    u8 flag;
} SquadSpawnEntry;

typedef struct {
    u16 unk0, matrixIndex;
} SquadModelPoint;

typedef struct {
    /* 0x00 */ u8 pad0[0x2D];
    /* 0x2D */ u8 pointCount;
    /* 0x2E */ u8 pad2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ SquadModelPoint *points;
    /* 0x34 */ u8 pad34[0x1A];
    /* 0x4E */ s8 worldSpace;
} SquadModel;

typedef struct {
    /* 0x00 */ SquadModel *model;
    /* 0x04 */ u8 pad4[6];
    /* 0x0A */ s8 needsUpdate;
    /* 0x0B */ s8 matrixBuffer;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ f32 *matrices[2]; // Flat 4x4 matrices
    /* 0x18 */ u8 pad18[0x50];
    /* 0x68 */ Vec3f *points;
} SquadModelInstance;

typedef struct {
    SquadSpawn base;
    u8 damage, lifetime;
    s16 yaw, pitch;
    f32 speed;
    Object *owner;
} SquadThrown;

typedef struct {
    SquadThrown info;
    u8 mode, index;
} SquadThrownExtra;

typedef struct {
    SquadSpawn base;
    u8 damage, lifetime;
    s16 yaw, pitch;
    u8 unk10, unk11, unk12;
    s8 unk13;
    f32 speed;
    Object *owner;
    s32 unk1C, unk20;
} SquadShot;

typedef struct {
    SquadSpawn base;
    u8 index, unkB;
} SquadFlash;

typedef struct {
    SquadSpawn base;
    Object *owner;
} SquadBlast;

typedef struct {
    SquadSpawn base;
    Vec3f target;
    u8 damage;
    Object *owner;
    s32 unk20, unk24;
} SquadBeam;

typedef struct {
    SquadSpawn base;
    u8 damage, lifetime;
    f32 speed;
    Object *owner, *target;
    u8 unk18[6];
    s16 yaw, pitch;
    u8 unk22[2];
    u8 unk24, unk25, unk26;
} SquadHoming;

typedef struct {
    SquadSpawn base;
    u8 damage, lifetime;
    s16 dx, dy, dz;
    Object *owner;
} SquadDirect;

typedef struct {
    u8 bit, unk1, unk2, unk3, unk4, unk5, unk6, unk7;
} SquadPiece;

typedef struct {
    u8 unk0[0x10];
    f32 minRange;
    f32 faceRange;
    f32 tilt;
    f32 maxTilt;
    f32 tiltScale;
    s16 height;
    u32 flags : 4;
    u32 b26_3 : 1;
    u32 gravity : 1;
    u32 b26_1 : 1;
    u32 pad26 : 1;
    u32 b27_7 : 1;
    u32 b27_6 : 1;
    u32 b27_5 : 1;
    u32 b27_4 : 1;
    u32 pad27 : 4;
    u8 turnStep;
    u8 count;
    u8 unk2A;
    u8 unk2B;
    u8 unk2C;
    u8 headPart;
    u8 pad2E;
    u8 firePart;
    u8 pad30[4];
    u8 unk34, unk35, unk36;
    u8 unk37, unk38, unk39;
    u8 unk3A, unk3B, unk3C;
    u8 unk3D, unk3E, unk3F;
    SquadPiece parts[1];
} SquadPieces;

typedef struct {
    SquadSpawn base;
    Object *owner;
    u8 unk10, unk11, unk12;
} SquadDebris;

s32 gSquadsRegionPointCount;
s32 gSquadsRegionCount;
u8 gSquadsBss008[2];
u8 gSquadsPanicTimer;
u8 gSquadsOverrideReaction;
u8 gSquadsReaction;
u8 gSquadsBss00D;
u8 gSquadsBss00E[2];
f32 gSquadsAcceleration;
f32 gSquadsPointX;
f32 gSquadsPointY;
f32 gSquadsPointZ;
s32 gSquadsHitPart;
s32 gSquadsHitCount;
s16 gSquadsTiltList[64];
f32 gSquadsSpeedScale;
Object *gSquadsObjectAC;
FormationSquaddie *gCurrentSquaddie;
Object *gSquadsSquadObject;
FormationSquadron *gCurrentSquadron;
s16 gSquadsBaddyIndex;
u8 gSquadsBss0BE[2];
SquadPieces *gSquadsPieces;
Object *gSquadsObjectC4;
Object *gSquadsFallbackTarget;
f32 gSquadsSpeedDelta;
f32 gSquadsTargetRange;
s16 gSquadsMoveAngle;
s16 gSquadsTargetYaw;
typedef struct {
    s16 x, y, z;
    u8 unk6, unk7, lifetime, unk9;
    u8 padA[2];
    u32 source;
} SquadPointPosition;

SquadPointPosition gSquadsPositions[16];
s32 gSquadsLevelArg;
s32 gSquadsLevel;
s32 gSquadsLevelPending;
u8 gSquadsBss1E4[4];
typedef struct {
    s16 x, z;
} SquadRegionPoint;

typedef struct {
    f32 x1, z1, x2, z2;
    u8 vertex, region;
    u8 pad12[2];
} SquadRegionEdge;

typedef struct SquadRegionNode {
    union {
        struct {
            struct SquadRegionNode *below;
            struct SquadRegionNode *above;
        };
        struct {
            u16 start, count;
        };
    };
    f32 slope, intercept;
    u8 leaf;
} SquadRegionNode;

typedef struct SquadRegion {
    SquadRegionPoint *points;
    s32 count;
    s16 minY, maxY;
    struct SquadRegion *prev, *next;
    u32 flags;
    SquadRegionNode *root;
    SquadRegionEdge *edges;
    union {
        struct {
            s16 x, y, z;
        };
        Object *attachment;
    };
    u8 unk28, unk29, unk2A, pad2B;
} SquadRegion;

typedef struct {
    s16 x, z;
    u8 vertex, prev, next, region, atVertex;
} SquadRegionHit;

Object *gSquadsTargets[32];
s32 gSquadsTargetCount;
u8 gSquadsBss26C[4];
typedef struct AnimNode {
    /* 0x00 */ s16 rotation[3];
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 x;
    /* 0x10 */ f32 y;
    /* 0x14 */ f32 z;
    /* 0x18 */ s16 unk18[3];
    /* 0x1E */ u8 unk1E;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ struct AnimNode *prev;
    /* 0x28 */ struct AnimNode *next;
} AnimNode;
typedef struct AnimSeqPath {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 objectId;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ Object *obj;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 flags;
    /* 0x17 */ u8 nodeCount;
    /* 0x18 */ AnimNode *curNode;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ AnimNode *nodes;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
    /* 0x28 */ u8 unk28;
    /* 0x29 */ u8 unk29;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30;
} AnimSeqPath;

AnimNode gSquadsPathNodes[64];
AnimNode *gSquadsNextNode[16];
SquadRegionNode *gSquadsRegionRoot;
SquadRegionEdge *gSquadsRegionEdges;
s32 gSquadsLineX1;
s32 gSquadsLineZ1;
s32 gSquadsLineX2;
s32 gSquadsLineZ2;
s32 gSquadsBelow1;
s32 gSquadsBelow2;
f32 gSquadsSplitX;
f32 gSquadsSplitZ;
f32 gSquadsSlope;
f32 gSquadsIntercept;
SquadRegionHit *gSquadsLineHit;
s32 gSquadsHitX;
s32 gSquadsHitZ;
u32 gSquadsHitDistance;
u8 gSquadsHitVertex;
u8 gSquadsHitRegion;
u8 gSquadsBssDF2[2];
u8 gSquadsBssDF4[4];
u8 gSquadsBssDF8[8];

const char D_overlay_3_00000000_1EEECF0[] = "undecided";
const char D_overlay_3_0000000C_1EEECFC[] = "scary";
const char D_overlay_3_00000014_1EEED04[] = "friendly";
const char D_overlay_3_00000020_1EEED10[] = "scary (sure)";
const char D_overlay_3_00000030_1EEED20[] = "ERROR: asked for SP %d but model only has %d\n";
const char D_overlay_3_00000060_1EEED50[] = "ERROR: Squadron %d can't form up as it's behaviour precludes a formation.\n";
const char D_overlay_3_000000AC_1EEED9C[] = "(Create place changed to 'red dot')\n";
const char D_overlay_3_000000D4_1EEEDC4[] = "CRITICAL ERROR: objSetupObject() returned NULL\n";
const char D_overlay_3_00000104_1EEEDF4[] = "ERROR:%s health increased from %d to %d\n";
const char D_overlay_3_00000130_1EEEE20[] = "ERROR: Blood emitted from SP %d but model only has %d\n";
const char D_overlay_3_00000168_1EEEE58[] = "SI:shouldn't be here\n";
const char D_overlay_3_00000180_1EEEE70[] = "Squadron %d:Squaddie killed previously\n";
const char D_overlay_3_000001A8_1EEEE98[] = "WARNING: region %d seems to be its own child\n";

extern PatrolNode *rl_PatrolNodes;

void RecceNodeMover(Object *obj, f32 *x, f32 *y, f32 *z) {
    PatrolNode *node = &rl_PatrolNodes[gCurrentSquaddie->missionArgs[0]];

    if (gCurrentSquaddie->missionMode < 5) {
        *x = node->x;
        *y = node->y;
        *z = node->z;
    } else {
        *x = ((FormationSquadron *)gCurrentSquaddie->squad->racer)->position.x;
        *y = ((FormationSquadron *)gCurrentSquaddie->squad->racer)->position.y;
        *z = ((FormationSquadron *)gCurrentSquaddie->squad->racer)->position.z;
    }
}

void rl_ClearMissionFields(s32, s32);
f32 rl_GetRangeSquared2D(f32, f32, f32, f32);

s32 squaddieRecceLookAround(Object *obj, s16 *heading, f32 x, f32 z) {
    FormationSquadron *squadron;
    f32 distance;

    if (gCurrentSquaddie->missionMode == 4) {
        gCurrentSquaddie->missionArgs[1]--;
        if (!gCurrentSquaddie->missionArgs[1]) {
            gCurrentSquaddie->missionMode = 7;
        }
        squadron = (FormationSquadron *) gSquadsSquadObject->racer;
        *heading = Arctanf(squadron->position.x - obj->segment.trans.x_position,
                           squadron->position.z - obj->segment.trans.z_position);
        *heading += ((gCurrentSquaddie->missionArgs[1] / 50) & 1) ? 16000 : -16000;
        return 1;
    }
    distance = rl_GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position, x, z);
    if (gCurrentSquaddie->missionMode == 3 && distance < 500.0f) {
        gCurrentSquaddie->missionMode = 4;
        gCurrentSquaddie->missionArgs[1] = 150;
    } else if (gCurrentSquaddie->missionMode == 7 && distance < 2000.0f) {
        rl_ClearMissionFields(1, 0);
        ((FormationSquadron *) gSquadsSquadObject->racer)->unk33 = 0;
    }
    return 0;
}

void rl_squadsGetFormationPosition(Object *, s32, f32 *, f32 *, f32 *);
void rl_animseqGetPathNumbers(f32, f32, f32, s16 *, s16 *);
f32 rl_GetRange2D(f32, f32, f32, f32);
void squaddieSyncMotionFromVelocity(Object *);

typedef struct {
    s16 paths[4];
    u8 links[4];
    u8 numbers[4];
    u8 flags;
    u8 id;
} SquadJunction;

void squaddieHoldPosition(Object *obj, f32 *x, f32 *y, f32 *z) {
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
}

s32 rl_TryToSetAnim(s32, s32, s32, s32);
s32 rl_TryToUpdateAnim(s32, f32);
void *rl_GetSquadronFromIdentifier(s16);
s32 rl_levelObjectFlagSet(s32);
Object *rl_objGetPlayerNo(s32);

s32 squaddiePlayMissionAnim(Object *obj, s16 *heading, f32 x, f32 z) {
    if (gCurrentSquaddie->missionMode == 1) {
        gCurrentSquaddie->missionMode = 4;
        gCurrentSquaddie->unk4B = 2;
        rl_TryToSetAnim(2, gCurrentSquaddie->missionArgs[0], gCurrentSquaddie->missionArgs[1],
                        gCurrentSquaddie->missionArgs[2]);
    } else if (rl_TryToUpdateAnim(2, 1.0f)) {
        rl_ClearMissionFields(1, 0);
        gCurrentSquaddie->unk4B = 0;
    }
    return obj->segment.trans.rotation.x;
}

void squaddieHoldWhileFiring(Object *obj, f32 *x, f32 *y, f32 *z) {
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    if (gCurrentSquaddie->state != 5) {
        rl_ClearMissionFields(1, 0);
    }
}

typedef struct {
    s16 unk0;
    u8 unk2, unk3;
    u32 weight : 5;
    u32 b4_2 : 1;
    u32 b4_1 : 1;
    u32 action : 3;
    u32 weaponIndex : 7;
    u32 loops : 4;
    u32 aim : 2;
    u32 rest : 9;
} SquadAnimData;

extern SquadAnimData gSquadsAnimations[];
extern u16 gSquadsAnimSets[];
s32 rl_TryToSetAnimByIndex(s32, s32);
s32 rl_trackPolyHeight(f32, f32, f32 *, s32);
void *rl_trackGetNearestPoly(f32, f32, f32, f32 *, void *, s32);
void rl_killLight(void *);
void rl_trackLightDelete(void *);

void squaddieSeekWaterWhenBurning(Object *obj, f32 *x, f32 *y, f32 *z) {
    s16 angle;
    f32 waterY = 0.0f;
    f32 floorY = 0.0f;
    f32 newX;
    f32 newZ;
    s32 i;
    s32 start;
    s32 count;
    SquadAnimData *anim;

    gCurrentSquaddie->b3_7 = 0;
    gCurrentSquaddie->b0_25 = 0;
    gCurrentSquaddie->b1_2 = 1;
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    if (gCurrentSquaddie->missionMode == 4) {
        gCurrentSquaddie->missionArgs[0]--;
        if (!gCurrentSquaddie->missionArgs[0]) {
            gCurrentSquaddie->unk4B = 0;
            obj->unk84 = 0;
            ((u8 *) obj)[0x9F] = 0;
            rl_ClearMissionFields(1, 10);
        }
        return;
    }
    rl_trackPolyHeight(obj->unk4C->unkC, obj->unk4C->unk14, &waterY, 0x2000);
    if (waterY > obj->unk4C->unk10 || (gCurrentSquaddie->unk4B == 9 && rl_TryToUpdateAnim(9, 1.0f))) {
        gCurrentSquaddie->b0_30 = 0;
        obj->unk84 = 0;
        if (gCurrentSquaddie->trackLight != NULL) {
            rl_trackLightDelete(gCurrentSquaddie->trackLight);
            gCurrentSquaddie->trackLight = NULL;
        }
        if (gCurrentSquaddie->light != NULL) {
            rl_killLight(gCurrentSquaddie->light);
            gCurrentSquaddie->light = NULL;
        }
        if (gCurrentSquaddie->unk4B == 9) {
            gCurrentSquaddie->missionMode = 4;
            gCurrentSquaddie->missionArgs[0] = 25;
            obj->unk84 = 2;
        } else {
            gCurrentSquaddie->unk4B = 0;
            rl_ClearMissionFields(1, 10);
        }
        return;
    }
    if (gCurrentSquaddie->state != 51 &&
        obj->unk4C->unk10 - obj->unk4C->unk28 * 0.8f < waterY &&
        gCurrentSquaddie->target.y < obj->unk4C->unk28) {
        start = gSquadsAnimSets[gSquadsBaddyIndex * 2];
        count = gSquadsAnimSets[gSquadsBaddyIndex * 2 + 1];
        anim = gSquadsAnimations + start;
        for (i = 0; i < count; i++, anim++) {
            if (anim->b4_2) {
                if (rl_TryToSetAnimByIndex(9, i)) {
                    gCurrentSquaddie->state = 51;
                }
                break;
            }
        }
    }
    if (gCurrentSquaddie->b6_4) {
        newX = mathRnd(-80, 80) + gCurrentSquaddie->target.x;
        newZ = mathRnd(-80, 80) + gCurrentSquaddie->target.z;
        rl_trackPolyHeight(newX, newZ, &waterY, 0x2000);
        rl_trackGetNearestPoly(newX, obj->unk4C->unk10, newZ, &floorY, NULL, 0x2000);
        if (gCurrentSquaddie->target.y < waterY - floorY) {
            gCurrentSquaddie->target.x = newX;
            gCurrentSquaddie->target.y = waterY - floorY;
            gCurrentSquaddie->target.z = newZ;
        }
        *x = gCurrentSquaddie->target.x;
        *y = floorY;
        *z = gCurrentSquaddie->target.z;
        return;
    }
    newX = mathRnd(-400, 400) + obj->segment.trans.x_position;
    newZ = mathRnd(-400, 400) + obj->segment.trans.z_position;
    rl_trackPolyHeight(newX, newZ, &waterY, 0x2000);
    rl_trackGetNearestPoly(newX, obj->unk4C->unk10, newZ, &floorY, NULL, 0x2000);
    if (floorY < waterY) {
        gCurrentSquaddie->target.x = newX;
        gCurrentSquaddie->target.y = waterY - floorY;
        gCurrentSquaddie->target.z = newZ;
        gCurrentSquaddie->b6_4 = 1;
    } else {
        if (gCurrentSquaddie->missionArgs[0]) {
            gCurrentSquaddie->missionArgs[0]--;
        } else {
            gCurrentSquaddie->missionArgs[0] = mathRnd(10, 50);
            gCurrentSquaddie->missionArgs[2] = mathRnd(100, 200);
            gCurrentSquaddie->pointTimer = mathRnd(-128, 127);
        }
        angle = obj->segment.trans.rotation.x + (gCurrentSquaddie->pointTimer << 5) - 0x8000;
        gCurrentSquaddie->target.x = (u32) gCurrentSquaddie->missionArgs[2] * Sinf(angle) + obj->segment.trans.x_position;
        gCurrentSquaddie->target.y = floorY;
        gCurrentSquaddie->target.z = (u32) gCurrentSquaddie->missionArgs[2] * Cosf(angle) + obj->segment.trans.z_position;
    }
    *x = gCurrentSquaddie->target.x;
    *y = gCurrentSquaddie->target.y;
    *z = gCurrentSquaddie->target.z;
}

void rl_SquaddiePassesAway(Object *);

void squaddieSlowUntilDeath(Object *obj, f32 *x, f32 *y, f32 *z) {
    f32 scale = 0.96f;

    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    obj->segment.unk1C *= scale;
    obj->segment.unk24 *= scale;
    if (--gCurrentSquaddie->missionArgs[0] == 0) {
        rl_SquaddiePassesAway(obj);
    }
}

void squaddieMoveToStoredTarget(Object *obj, f32 *x, f32 *y, f32 *z) {
    *x = gCurrentSquaddie->target.x;
    *y = gCurrentSquaddie->target.y;
    *z = gCurrentSquaddie->target.z;
}

s32 squaddieFaceStoredTarget(Object *obj, s16 *heading, f32 x, f32 z) {
    *heading = Arctanf(obj->segment.trans.x_position - gCurrentSquaddie->target.x,
                       obj->segment.trans.z_position - gCurrentSquaddie->target.z);
    return 1;
}

extern s32 rl_iDeltaTime;
void rl_instShowBearBar(void);
void rl_mainSetTribalStatus(s32, s32);
void rl_squadsKillSquaddie(Object *);

void squaddieFinishTribalRescue(Object *obj, f32 *x, f32 *y, f32 *z) {

    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    obj->unk84 = 8;
    rl_TryToSetAnim(3, 36, 0, 0);
    if (!gCurrentSquaddie->raised) {
        amSndPlayXYZ(0xDB, obj->segment.trans.x_position, obj->segment.trans.y_position,
                     obj->segment.trans.z_position, 4, NULL);
        rl_instShowBearBar();
        gCurrentSquaddie->raised = 1;
    }
    rl_TryToUpdateAnim(3, 1.0f);
    if (gCurrentSquaddie->unk55 > 255 - (rl_iDeltaTime * 4)) {
        rl_mainSetTribalStatus(gCurrentSquadron->id, 1);
        rl_squadsKillSquaddie(obj);
    } else {
        gCurrentSquaddie->unk55 += (rl_iDeltaTime * 4);
    }
}

void squaddieMoveToFormation(Object *obj, f32 *x, f32 *y, f32 *z) {
    rl_squadsGetFormationPosition(gSquadsSquadObject, gCurrentSquaddie->index, x, y, z);
}

void squaddieReactToNearTarget(Object *obj, f32 *x, f32 *y, f32 *z) {
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    switch (gCurrentSquaddie->missionMode) {
        case 1:
            rl_TryToSetAnim(3, 32, 0, 0);
            gCurrentSquaddie->missionMode = 4;
            gCurrentSquaddie->b0_29 = 0;
            break;
        case 4:
            if (gCurrentSquaddie->unk4B == 0) {
                rl_TryToSetAnim(3, 32, 0, 0);
            } else {
                rl_TryToUpdateAnim(3, 1.0f);
            }
            break;
    }
}

s32 rl_objTvTimes(s32);
s32 rl_UpdateOrSetAnim(s32, f32, s32);

s32 squaddieLookAtEvent(Object *obj, s16 *heading, f32 x, f32 z) {
    /* The point index can be -1 until the mission check below. */
    SquadPointPosition *point = (SquadPointPosition *) ((u32) gSquadsPositions +
        gCurrentSquaddie->pointIndex * sizeof(SquadPointPosition));

    if (gCurrentSquadron->movement != 10) {
        rl_UpdateOrSetAnim(3, 1.0f, 59);
    }
    if (gCurrentSquaddie->unk4B != 3) {
        rl_TryToUpdateAnim(gCurrentSquaddie->unk4B, 1.0f);
    }
    if (gCurrentSquaddie->missionMode == 1) {
        gCurrentSquaddie->pointTimer = rl_objTvTimes(mathRnd(50, 65));
        gCurrentSquaddie->missionMode = 4;
    } else {
        gCurrentSquaddie->pointTimer -= rl_iDeltaTime;
    }
    if (gCurrentSquaddie->pointIndex == -1 || !point->lifetime || gCurrentSquaddie->pointTimer < 0 ||
        (gCurrentSquadron->movement == 17 && (gCurrentSquadron->state == 3 || gCurrentSquadron->state == 4))) {
        rl_ClearMissionFields(1, 0);
        gCurrentSquaddie->yawOffset = 0;
        gCurrentSquaddie->unk4B = 0;
        return 0;
    }
    if (!gSquadsPieces->unk34 && !gSquadsPieces->unk35 && !gSquadsPieces->unk36) {
        *heading = Arctanf(obj->segment.trans.x_position - point->x, obj->segment.trans.z_position - point->z);
        return 1;
    }
    *heading = obj->segment.trans.rotation.x;
    gCurrentSquaddie->yawOffset = Arctanf(obj->segment.trans.x_position - point->x,
                                          obj->segment.trans.z_position - point->z) -
                                  obj->segment.trans.rotation.x;
    gCurrentSquaddie->b6_6 = 1;
    return 1;
}

s32 squaddieLookThenChangeState(Object *obj, s16 *heading, f32 x, f32 z) {
    /* The point index can be -1 until the mission check below. */
    SquadPointPosition *point = (SquadPointPosition *) ((u32) gSquadsPositions +
        gCurrentSquaddie->pointIndex * sizeof(SquadPointPosition));

    rl_TryToUpdateAnim(gCurrentSquaddie->unk4B, 1.0f);
    if (gCurrentSquaddie->pointIndex == -1) {
        rl_ClearMissionFields(1, 0);
        gCurrentSquaddie->unk4B = 0;
        gCurrentSquaddie->yawOffset = 0;
        return 0;
    }
    switch (gCurrentSquaddie->missionMode) {
        case 1:
            gCurrentSquaddie->pointTimer = rl_objTvTimes(mathRnd(30, 40));
            gCurrentSquaddie->missionMode = 4;
            break;
        case 4:
            gCurrentSquaddie->pointTimer -= rl_iDeltaTime;
            if (gCurrentSquaddie->pointTimer < 0) {
                rl_ClearMissionFields(1, 0);
                gCurrentSquaddie->unk4B = 0;
                if (gCurrentSquadron->state == 2 || gCurrentSquadron->state == 3) {
                    gCurrentSquadron->state = 4;
                }
            }
            break;
    }
    *heading = obj->segment.trans.rotation.x;
    gCurrentSquaddie->yawOffset = Arctanf(obj->segment.trans.x_position - point->x,
                                          obj->segment.trans.z_position - point->z) -
                                  obj->segment.trans.rotation.x;
    gCurrentSquaddie->b6_6 = 1;
    return 1;
}

void squaddiePlaySightingAnim(Object *obj, f32 *x, f32 *y, f32 *z) {
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    switch (gCurrentSquaddie->missionMode) {
        case 1:
            if (gCurrentSquadron->state == 2 && !(obj->segment.header->unk14 & 0x80)) {
                gCurrentSquadron->state = 3;
            }
            if (gCurrentSquadron->count < 2) {
                gCurrentSquaddie->b0_29 = 0;
                gCurrentSquaddie->unk4B = 0;
                rl_ClearMissionFields(1, 0);
            } else {
                gCurrentSquaddie->missionMode = 4;
                rl_TryToSetAnim(3, 2, 0, 0);
            }
            break;
        case 4:
            if (gCurrentSquaddie->unk4B != 3 || rl_TryToUpdateAnim(3, 1.0f)) {
                gCurrentSquaddie->b0_29 = 0;
                gCurrentSquaddie->unk4B = 0;
                rl_ClearMissionFields(1, 0);
                rl_TryToSetAnim(0, 5, 6, 1);
            }
            break;
    }
}

s32 squaddieTwistTowardPlayer(Object *obj, s16 *heading, f32 x, f32 z) {
    *heading = obj->segment.trans.rotation.x;
    gCurrentSquaddie->yawOffset = Arctanf(obj->segment.trans.x_position - gSquadsFallbackTarget->segment.trans.x_position,
                                          obj->segment.trans.z_position - gSquadsFallbackTarget->segment.trans.z_position) -
                                  obj->segment.trans.rotation.x;
    gCurrentSquaddie->b6_6 = 1;
    return 1;
}

void squaddieUpdateJump(Object *obj, f32 *x, f32 *y, f32 *z) {
    f32 pitchCos;

    obj->segment.trans.rotation.x = 0xC000 - (gCurrentSquaddie->missionArgs[0] << 8);
    pitchCos = Cosf(gCurrentSquaddie->missionArgs[1] << 8);
    obj->segment.unk1C = gCurrentSquaddie->missionArgs[2] * (Cosf(gCurrentSquaddie->missionArgs[0] << 8) * pitchCos);
    pitchCos = Cosf(gCurrentSquaddie->missionArgs[1] << 8);
    obj->segment.unk24 = gCurrentSquaddie->missionArgs[2] * (Sinf(gCurrentSquaddie->missionArgs[0] << 8) * pitchCos);
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    switch (gCurrentSquaddie->missionMode) {
        case 1:
            obj->segment.unk20 = gCurrentSquaddie->missionArgs[2] * Sinf(gCurrentSquaddie->missionArgs[1] << 8);
            gCurrentSquaddie->b2_3 = 0;
            gCurrentSquaddie->missionMode = 4;
            gCurrentSquaddie->previous.y += 1.0f;
            obj->segment.trans.y_position += 1.0f;
            *(f32 *) &obj->unk4C->pad18[4] += 1.0f;
            obj->unk4C->unk10 += 1.0f;
            rl_TryToSetAnim(3, 20, 0, 0);
            break;
        case 4:
            gCurrentSquadron->commandActive = 0;
            if (obj->segment.unk28 < 0.5f) {
                rl_TryToUpdateAnim(3, 1.0f);
            }
            break;
    }
    squaddieSyncMotionFromVelocity(obj);
}

void squaddieUpdateDoubleTake(Object *obj, f32 *x, f32 *y, f32 *z) {
    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    switch (gCurrentSquaddie->missionMode) {
        case 1:
            gCurrentSquaddie->unk9 = 0;
            if (rl_iDeltaTime >= gCurrentSquaddie->missionArgs[0]) {
                gCurrentSquaddie->missionMode = 4;
                gCurrentSquaddie->missionArgs[0] = 45;
            } else {
                gCurrentSquaddie->missionArgs[0] -= rl_iDeltaTime;
            }
            rl_UpdateOrSetAnim(3, 1.0f, 59);
            break;
        case 4:
            if (rl_iDeltaTime >= gCurrentSquaddie->missionArgs[0]) {
                gCurrentSquaddie->missionMode = 5;
                gCurrentSquaddie->missionArgs[0] = 30;
            } else {
                gCurrentSquaddie->missionArgs[0] -= rl_iDeltaTime;
            }
            rl_TryToUpdateAnim(3, 1.0f);
            break;
        case 5:
            gCurrentSquaddie->unk9 = 3;
            if (rl_iDeltaTime >= gCurrentSquaddie->missionArgs[0]) {
                gCurrentSquaddie->mission = 16;
                gCurrentSquaddie->missionMode = 1;
                gCurrentSquaddie->unk9 = 1;
            } else {
                gCurrentSquaddie->missionArgs[0] -= rl_iDeltaTime;
            }
            rl_TryToUpdateAnim(3, 1.0f);
            break;
    }
}

void objFreeObject(Object *);
s32 rl_NewFlopsyFunction(Object *, s32);
void rl_killLight(void *);
void rl_trackLightDelete(void *);

void squaddieUpdateElectrocution(Object *obj, f32 *x, f32 *y, f32 *z) {
    f32 damage;
    int alive;
    f32 minimum = 0.2f;

    *x = obj->segment.trans.x_position;
    *y = obj->segment.trans.y_position;
    *z = obj->segment.trans.z_position;
    damage = gCurrentSquadron->unk2A * 0.002f;
    if (damage < minimum) {
        damage = minimum;
    }
    alive = obj->unk4C->unk6 > 0;
    obj->unk4C->unk6 -= damage * gSquadsSpeedScale;
    if (obj->unk4C->unk6 <= 0 && alive) {
        ((u8 *) obj->unk4C)[8] = (((u8 *) obj->unk4C)[8] & ~0xF) | 4;
        rl_SquaddiePassesAway(obj);
    }
    if (gCurrentSquaddie->missionArgs[0] < rl_iDeltaTime) {
        rl_ClearMissionFields(1, 0);
        if (gCurrentSquadron->objectId == 0x112) {
            gCurrentSquaddie->unk4B = 3;
            rl_NewFlopsyFunction(obj, 1);
        } else {
            gCurrentSquaddie->unk4B = 0;
        }
        gCurrentSquaddie->electrified = 0;
        if (gCurrentSquaddie->electricEffect != NULL) {
            objFreeObject(gCurrentSquaddie->electricEffect);
            gCurrentSquaddie->electricEffect = NULL;
            if (gCurrentSquaddie->light != NULL) {
                rl_killLight(gCurrentSquaddie->light);
                gCurrentSquaddie->light = NULL;
            }
            if (gCurrentSquaddie->trackLight != NULL) {
                rl_trackLightDelete(gCurrentSquaddie->trackLight);
                gCurrentSquaddie->trackLight = NULL;
            }
        }
    } else {
        gCurrentSquaddie->missionArgs[0] -= rl_iDeltaTime;
    }
}

s32 rl_mathDiffAngle(s32, s32);

s32 squaddieLookDoubleTake(Object *obj, s16 *heading, f32 x, f32 z) {
    s16 angle;

    if (gSquadsObjectC4 == NULL) {
        rl_ClearMissionFields(1, 0);
        return 0;
    }
    angle = Arctanf(obj->segment.trans.x_position - gSquadsObjectC4->segment.trans.x_position,
                    obj->segment.trans.z_position - gSquadsObjectC4->segment.trans.z_position);
    *heading = obj->segment.trans.rotation.x;
    if (gCurrentSquaddie->missionMode != 4) {
        gCurrentSquaddie->yawOffset = rl_mathDiffAngle(obj->segment.trans.rotation.x, angle);
    } else {
        gCurrentSquaddie->yawOffset = 0;
    }
    gCurrentSquaddie->b6_6 = 1;
    return 1;
}

void rl_squadsFireWeapon(s32, s32, s16);

s32 squaddieUseDefaultFacing(Object *obj, s16 *heading, f32 x, f32 z) {
    return 0;
}

s32 squaddieFaceCurrentTarget(Object *obj, s16 *heading, f32 x, f32 z) {
    if (gSquadsObjectC4 != NULL) {
        *heading = Arctanf(obj->segment.trans.x_position - gSquadsObjectC4->segment.trans.x_position,
                           obj->segment.trans.z_position - gSquadsObjectC4->segment.trans.z_position);
    } else {
        *heading = obj->segment.trans.rotation.x;
    }
    return 1;
}

s32 squaddieGetMovementHeading(Object *obj, s16 *heading, f32 x, f32 z) {
    *heading = gCurrentSquaddie->heading;
    return 1;
}

s32 squaddieFaceNearestPlayer(Object *obj, s16 *heading, f32 x, f32 z) {
    *heading = Arctanf(obj->segment.trans.x_position - gSquadsFallbackTarget->segment.trans.x_position,
                       obj->segment.trans.z_position - gSquadsFallbackTarget->segment.trans.z_position);
    return 1;
}

s32 squaddieFireWhenAligned(Object *obj, s16 *heading, f32 x, f32 z) {
    s16 delta;

    if (gSquadsObjectC4 == NULL) {
        rl_ClearMissionFields(1, mathRnd(gCurrentSquadron->delayMin, gCurrentSquadron->delayMax));
        return 0;
    }
    *heading = Arctanf(obj->segment.trans.x_position - gSquadsObjectC4->segment.trans.x_position,
                       obj->segment.trans.z_position - gSquadsObjectC4->segment.trans.z_position);
    delta = rl_mathDiffAngle(*heading, obj->segment.trans.rotation.x);
    if (delta < 0) {
        delta = -delta;
    }
    if (delta < 11) {
        rl_squadsFireWeapon(0, 0, 0);
        rl_ClearMissionFields(1, mathRnd(gCurrentSquadron->delayMin, gCurrentSquadron->delayMax));
    }
    return 1;
}

void rl_PerformNodeCommand(Object *, PatrolNode *);

int squadRunPatrolNodeCommand(PatrolNode *node, s32 active) {
    s32 type = node->type;

    if ((1 << type) & 0x208) {
        if (active) {
            return 0;
        }
    } else if (!active) {
        return 0;
    }
    if (type != 1 && !gCurrentSquadron->commandActive) {
        gCurrentSquadron->unk33 = 23;
        gCurrentSquadron->commandActive = 1;
        gCurrentSquadron->timer = node->pad1A[2];
        rl_PerformNodeCommand(gSquadsSquadObject, node);
        type = node->type;
        return type != 3 && type != 9;
    } else {
        gCurrentSquadron->commandActive = 0;
        return 0;
    }
}

extern AnimSeqPath **rl_animpath;
Object **rl_objGetObjList(s32 *, s32 *);

/*
 * A marked path requires an active AI junction. If no ID matches, retail
 * uses the last active junction checked. Without one the pointer is unset.
 */
AnimNode *squadChooseNextPathNode(AnimNode *node) {
    s32 first;
    s32 end;
    Object **objects;
    Object *obj;
    s32 total;
    SquadJunction *junction;
    AnimNode *next = node->next;
    s32 i;
    s32 link;
    s32 pathId;
    AnimSeqPath *path;

    objects = rl_objGetObjList(&first, &end);
    total = 0;
    if (!next->unk1E) {
        return next;
    }
    for (i = first; i < end; i++) {
        obj = objects[i];
        if (!obj->unkA0 && obj->behaviorId == 27) {
            junction = (SquadJunction *) obj->racer;
            if (junction->id == next->unk1E) {
                break;
            }
        }
    }
    i = 4;
    while (i--) {
        total += junction->links[i];
    }
    if (total <= 0) {
        link = 0;
    } else {
        i = mathRnd(1, total);
        link = 0;
        while (TRUE) {
            i -= junction->links[link];
            if (i <= 0) {
                break;
            }
            link++;
        }
    }
    pathId = junction->paths[link];
    path = rl_animpath[pathId];
    next = path->nodes;
    i = junction->numbers[link];
    while (i--) {
        next = next->next;
    }
    return next;
}

extern s32 rl_AnimPathNumbers[];
s32 rl_animseqGetFirstFreeIndex(void);
AnimSeqPath *rl_animseqWhichPathHasObject(Object *);
void rl_animseqInitPath(u8);
void rl_animseqStartPath(u8);
void *rl_mmAlloc(s32, u32);
s32 squadFindFreePathSlot(void);

void squadCreateLoopingPath(void) {
    s32 id = rl_animseqGetFirstFreeIndex();
    AnimSeqPath *source;
    AnimSeqPath *path;
    s32 slot;
    AnimNode *dst;
    AnimNode *src;
    s32 i;

    gCurrentSquadron->pathSlot = squadFindFreePathSlot();
    if (gCurrentSquadron->pathSlot != -1 && id != -1) {
        rl_animpath[id] = rl_mmAlloc(sizeof(AnimSeqPath), 0xFFFF00FF);
        rl_AnimPathNumbers[gCurrentSquadron->pathSlot] = id;
        source = rl_animseqWhichPathHasObject(gCurrentSquadron->target);
        if (source != NULL) {
            path = rl_animpath[id];
            slot = gCurrentSquadron->pathSlot * 4;
            dst = &gSquadsPathNodes[slot];
            path->unk0 = source->unk0;
            path->unk1 = source->unk1;
            path->objectId = 0x53;
            path->unk4 = source->unk4;
            path->unk6 = source->unk6;
            path->unk7 = source->unk7;
            path->obj = NULL;
            path->unkC = source->unkC;
            path->unk10 = source->unk10;
            path->unk14 = source->unk14;
            path->unk15 = source->unk15;
            path->flags = 0x80;
            path->nodeCount = 4;
            path->curNode = dst;
            path->unk1C = 0.0f;
            path->nodes = dst;
            rl_animseqInitPath(id);
            src = source->curNode;
            i = 4;
            while (i--) {
                dst->rotation[0] = src->rotation[0];
                dst->rotation[1] = src->rotation[1];
                dst->rotation[2] = src->rotation[2];
                dst->unk6 = id;
                dst->unk7 = src->unk7;
                dst->unk8 = src->unk8;
                dst->x = src->x;
                dst->y = src->y;
                dst->z = src->z;
                dst->unk18[0] = src->unk18[0];
                dst->unk18[1] = src->unk18[1];
                dst->unk18[2] = src->unk18[2];
                dst->unk1E = src->unk1E;
                dst->unk20 = src->unk20;
                dst->prev = i == 3 ? &gSquadsPathNodes[slot + 3] : dst - 1;
                dst->next = i == 0 ? &gSquadsPathNodes[slot] : dst + 1;
                src = squadChooseNextPathNode(src);
                dst++;
            }
            path->obj->segment.trans.flags |= 0x400;
            gSquadsNextNode[gCurrentSquadron->pathSlot] = src;
            rl_animseqStartPath(id);
            gCurrentSquadron->target = path->obj;
            gCurrentSquadron->pathCursor = 1;
            path->curNode = path->nodes->next;
        }
    }
}

void squadRefillLoopingPath(void) {
    s32 id = rl_AnimPathNumbers[gCurrentSquadron->pathSlot];
    AnimSeqPath *path = rl_animpath[id];
    AnimNode *src;
    AnimNode *dst;
    s32 i;

    src = path->nodes;
    i = 0;
    while (src != path->curNode) {
        src = src->next;
        i++;
    }
    if (i != gCurrentSquadron->pathCursor) {
        src = gSquadsNextNode[gCurrentSquadron->pathSlot];
        dst = path->curNode->prev->prev;
        gSquadsNextNode[gCurrentSquadron->pathSlot] = squadChooseNextPathNode(src);
        dst->rotation[0] = src->rotation[0];
        dst->rotation[1] = src->rotation[1];
        dst->rotation[2] = src->rotation[2];
        dst->unk7 = src->unk7;
        dst->unk8 = src->unk8;
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        dst->unk18[0] = src->unk18[0];
        dst->unk18[1] = src->unk18[1];
        dst->unk18[2] = src->unk18[2];
        dst->unk1E = src->unk1E;
        dst->unk20 = src->unk20;
        gCurrentSquadron->pathCursor++;
        if (gCurrentSquadron->pathCursor >= 4) {
            gCurrentSquadron->pathCursor = 0;
        }
    }
    path->obj->segment.trans.flags |= 0x400;
}

typedef struct {
    Vec3f position;
    Vec3s rotation;
} SquadTrailSample;

extern SquadTrailSample *rl_PathLists[];

void squadFollowTargetTrail(void) {
    s32 length;
    s32 sampleIndex;
    s32 i;
    SquadTrailSample *sample;

    if (gCurrentSquadron->target != NULL) {
        if (gCurrentSquadron->mode != 1) {
            gCurrentSquadron->pointX = gCurrentSquadron->target->segment.trans.x_position;
            gCurrentSquadron->pointY = gCurrentSquadron->target->segment.trans.y_position;
            gCurrentSquadron->pointZ = gCurrentSquadron->target->segment.trans.z_position;
        } else {
            length = gCurrentSquadron->pathSpacing * 2 * gCurrentSquadron->columns;
            if (gCurrentSquadron->pathSlot == -1) {
                squadCreateLoopingPath();
            } else {
                squadRefillLoopingPath();
            }
            if (gCurrentSquadron->path == 0xFF) {
                i = 16;
                while (i--) {
                    if (!rl_PathLists[i]) {
                        break;
                    }
                }
                gCurrentSquadron->path = i;
                gCurrentSquadron->sampleIndex = 0;
                rl_PathLists[i] = rl_mmAlloc(length * sizeof(SquadTrailSample), 0xFFFF00FF);
            }
            sample = &rl_PathLists[gCurrentSquadron->path][gCurrentSquadron->sampleIndex];
            sample->position.x = gCurrentSquadron->target->segment.trans.x_position;
            sample->position.y = gCurrentSquadron->target->segment.trans.y_position;
            sample->position.z = gCurrentSquadron->target->segment.trans.z_position;
            sample->rotation.x = gCurrentSquadron->target->segment.trans.rotation.x;
            sample->rotation.y = gCurrentSquadron->target->segment.trans.rotation.y;
            sample->rotation.z = gCurrentSquadron->target->segment.trans.rotation.z;
            gSquadsObjectAC = gCurrentSquadron->leader;
            while (gSquadsObjectAC != NULL) {
                gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
                if (gCurrentSquaddie->unkA6 > 0) {
                    sampleIndex = gCurrentSquadron->sampleIndex - gCurrentSquaddie->index * (gCurrentSquadron->pathSpacing << 1);
                    if (sampleIndex < 0) {
                        sampleIndex += length;
                    }
                    sample = &rl_PathLists[gCurrentSquadron->path][sampleIndex];
                    gSquadsObjectAC->segment.unk1C = 0.0f;
                    gSquadsObjectAC->segment.unk20 = 0.0f;
                    gSquadsObjectAC->segment.unk24 = 0.0f;
                    squaddieSyncMotionFromVelocity(gSquadsObjectAC);
                    gSquadsObjectAC->segment.trans.x_position = sample->position.x;
                    gSquadsObjectAC->segment.trans.y_position = sample->position.y;
                    gSquadsObjectAC->segment.trans.z_position = sample->position.z;
                    gSquadsObjectAC->segment.trans.rotation.x = sample->rotation.x;
                    gSquadsObjectAC->segment.trans.rotation.y = sample->rotation.y;
                    gSquadsObjectAC->segment.trans.rotation.z = sample->rotation.z;
                }
                gSquadsObjectAC = gCurrentSquaddie->next;
            }
            gCurrentSquadron->sampleIndex++;
            if (gCurrentSquadron->sampleIndex >= length) {
                gCurrentSquadron->sampleIndex = 0;
            }
        }
    }
}

s32 squadGetNodeArrivalDistance(PatrolNode *node) {
    if (gCurrentSquadron->unk6C == 1.0f) {
        return node->pad30[1] + 40;
    }
    return node->pad30[1];
}

u8 rl_GetNextNodeNumber(u8, u8, u8);
s32 rl_ProcessNodeChange(u8);
s32 rl_EnsureValidNode(void);

void squadAdvancePatrol(void) {
    Object *leader;
    PatrolNode *node;
    s32 next;
    f32 distance;

    if (rl_EnsureValidNode()) {
        leader = gCurrentSquadron->leader;
        node = &rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF];
        if (!gCurrentSquaddie->b2_3 && gCurrentSquadron->unk6C == 1.0f) {
            distance = GetRange(leader->segment.trans.x_position, leader->segment.trans.y_position,
                                leader->segment.trans.z_position, node->x, node->y, node->z);
            if (distance < squadGetNodeArrivalDistance(node) && !squadRunPatrolNodeCommand(node, 1)) {
                next = rl_GetNextNodeNumber(gCurrentSquadron->state, gCurrentSquadron->nodes & 0xFF, (u16)gCurrentSquadron->nodes >> 8);
                if (rl_ProcessNodeChange(next)) {
                    squadRunPatrolNodeCommand(node, 0);
                }
            }
        }
    }
}

s32 rl_squadsPrepareToProcessSquaddie(Object *);
s32 mathSin(s16 angle);
s32 mathCos(s16 angle);
u8 rl_GetClosestPatrolNode(f32, f32, f32, s32);
extern u8 rl_squadsBehaviour;
void rl_partUpdateTriggers(Object *, s32);

void squadPickRoamingPoint(void) {
    s32 x, y, z;
    s32 range;

    if (--gCurrentSquadron->timer == 0) {
        gCurrentSquadron->nodes += 0x8C40;
        x = Sinf(gCurrentSquadron->nodes) * (gCurrentSquadron->radius * 16);
        z = Cosf(gCurrentSquadron->nodes) * (gCurrentSquadron->radius * 16);
        range = gCurrentSquadron->verticalRange * 8;
        y = mathRnd(-range, range);
        gCurrentSquadron->pointX = gCurrentSquadron->offsetX * 16 + x;
        gCurrentSquadron->pointY = gCurrentSquadron->offsetY * 16 + y;
        gCurrentSquadron->pointZ = gCurrentSquadron->offsetZ * 16 + z;
        gSquadsSquadObject->segment.unk1C = 0.0f;
        gSquadsSquadObject->segment.unk20 = 0.0f;
        gSquadsSquadObject->segment.unk24 = 0.0f;
        gCurrentSquadron->unk33 = 20;
        rl_squadsBehaviour = 20;
    }
}

void squadSetPointAheadOfPlayer(void) {
    gCurrentSquadron->pointX = gSquadsFallbackTarget->segment.trans.x_position -
                               (mathSin(gSquadsFallbackTarget->segment.trans.rotation.x) >> 7);
    gCurrentSquadron->pointY = gSquadsFallbackTarget->segment.trans.y_position + gSquadsPieces->height;
    gCurrentSquadron->pointZ = gSquadsFallbackTarget->segment.trans.z_position -
                               (mathCos(gSquadsFallbackTarget->segment.trans.rotation.x) >> 7);
}

void squadSetPointFromOffset(void) {
    gCurrentSquadron->pointX = gSquadsSquadObject->segment.trans.x_position + gCurrentSquadron->offsetX * 16;
    gCurrentSquadron->pointY = gSquadsSquadObject->segment.trans.y_position + gCurrentSquadron->offsetY * 16;
    gCurrentSquadron->pointZ = gSquadsSquadObject->segment.trans.z_position + gCurrentSquadron->offsetZ * 16;
}

void squadSetPointAtPlayer(void) {
    gCurrentSquadron->pointX = gSquadsFallbackTarget->segment.trans.x_position;
    gCurrentSquadron->pointY = gSquadsFallbackTarget->segment.trans.y_position + gSquadsPieces->height;
    gCurrentSquadron->pointZ = gSquadsFallbackTarget->segment.trans.z_position;
}

void squadUpdateTimedHold(void) {
    if (gCurrentSquadron->timer != 0) {
        if (--gCurrentSquadron->timer == 0) {
            gCurrentSquadron->unk33 = 0;
        }
    }
}

void squadTurnThenTravelToWaypoint(void) {
    s16 yaw = Arctanf(gCurrentSquadron->pointX - gCurrentSquadron->position.x,
                      gCurrentSquadron->pointZ - gCurrentSquadron->position.z);
    s16 delta = rl_mathDiffAngle(gSquadsSquadObject->segment.trans.rotation.x, yaw);
    f32 time;

    if (delta > 400) {
        delta = 400;
    } else if (delta < -400) {
        delta = -400;
    }
    gSquadsSquadObject->segment.trans.rotation.x += delta;
    if (yaw == gSquadsSquadObject->segment.trans.rotation.x) {
        time = GetRange(gCurrentSquadron->pointX, gCurrentSquadron->pointY, gCurrentSquadron->pointZ,
                        gCurrentSquadron->position.x, gCurrentSquadron->position.y, gCurrentSquadron->position.z) /
               (gCurrentSquadron->maxSpeed >> 1);
        gCurrentSquadron->timer = time;
        time = 1.0f / time;
        if (gCurrentSquadron->pointX != gCurrentSquadron->position.x) {
            gSquadsSquadObject->segment.unk1C = (gCurrentSquadron->pointX - gCurrentSquadron->position.x) * time;
        } else {
            gSquadsSquadObject->segment.unk1C = 0.0f;
        }
        if (gCurrentSquadron->pointY != gCurrentSquadron->position.y) {
            gSquadsSquadObject->segment.unk20 = (gCurrentSquadron->pointY - gCurrentSquadron->position.y) * time;
        } else {
            gSquadsSquadObject->segment.unk20 = 0.0f;
        }
        if (gCurrentSquadron->pointZ != gCurrentSquadron->position.z) {
            gSquadsSquadObject->segment.unk24 = (gCurrentSquadron->pointZ - gCurrentSquadron->position.z) * time;
        } else {
            gSquadsSquadObject->segment.unk24 = 0.0f;
        }
        gCurrentSquadron->unk33 = 0;
    }
}

void squadTurnToStoredHeading(void) {
    s16 delta = rl_mathDiffAngle(gSquadsSquadObject->segment.trans.rotation.x, gCurrentSquadron->unk3E);

    if (delta > 400) {
        delta = 400;
    } else if (delta < -400) {
        delta = -400;
    }
    gSquadsSquadObject->segment.trans.rotation.x += delta;
    if (gSquadsSquadObject->segment.trans.rotation.x == gCurrentSquadron->unk3E) {
        gCurrentSquadron->unk33 = 22;
    }
}

void squadUpdateTurnPause(void) {
    if (gCurrentSquadron->count == 1) {
        gCurrentSquadron->unk33 = 0;
    }
    if (--gCurrentSquadron->timer == 0) {
        gCurrentSquadron->unk33 = 0;
    }
}

void squadExpireTimedBehavior(void) {
    if (--gCurrentSquadron->timer == 0) {
        gCurrentSquadron->unk33 = 0;
    }
}

void squadWaitForMembersThenHold(void) {
    Object *obj = gCurrentSquadron->leader;
    FormationSquaddie *squaddie;
    s32 ready = 1;

    gCurrentSquadron->flags &= ~0x1000;
    do {
        squaddie = (FormationSquaddie *)obj->racer;
        if (squaddie->b2_4 || squaddie->mission == 10) {
            ready = 0;
            break;
        }
        obj = squaddie->next;
    } while (obj != NULL);
    if (ready) {
        gCurrentSquadron->unk33 = 9;
        gCurrentSquadron->timer = rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF].pad1A[2];
    }
}

void squadStartLeaderNodeApproach(void) {
    PatrolNode *node = &rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF];
    Object *obj = gCurrentSquadron->leader;
    f32 dx, dy, dz, scale;

    if (rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position, node->x, node->z) < node->chance) {
        scale = 0.1f;
        gCurrentSquadron->unk33 = 30;
        gCurrentSquadron->unk3E = 10;
        dx = node->x - obj->segment.trans.x_position;
        dy = node->y - obj->segment.trans.y_position;
        dz = node->z - obj->segment.trans.z_position;
        obj->segment.unk1C = dx * scale;
        obj->segment.unk20 = dy * scale;
        obj->segment.unk24 = dz * scale;
        squaddieSyncMotionFromVelocity(obj);
    }
}

void squadUpdateLeaderNodeApproach(void) {
    if (--gCurrentSquadron->unk3E <= 0) {
        gCurrentSquadron->unk33 = 31;
        rl_ProcessNodeChange(rl_GetNextNodeNumber(gCurrentSquadron->state, gCurrentSquadron->nodes & 0xFF,
                                                  (u16)gCurrentSquadron->nodes >> 8));
    }
}

void squadsSetupFirstNodes(Object *obj) {
    PatrolNode *node;
    Object *saved = gSquadsObjectAC;

    if (rl_squadsPrepareToProcessSquaddie(obj)) {
        node = &rl_PatrolNodes[rl_GetClosestPatrolNode(gSquadsSquadObject->segment.trans.x_position,
                                                       gSquadsSquadObject->segment.trans.y_position,
                                                       gSquadsSquadObject->segment.trans.z_position, 0)];
        gCurrentSquadron->nodes = node->unk16;
        rl_ProcessNodeChange(rl_GetNextNodeNumber(gCurrentSquadron->state, gCurrentSquadron->nodes & 0xFF, 0));
        gCurrentSquadron->unk33 = 31;
    }
    rl_squadsPrepareToProcessSquaddie(saved);
}

Object *rl_GetLockObject(f32, f32, f32, s32, u8, u8);
void rl_mathOneFloatRPY(Vec3s *, Vec3f *);
void rl_squadsSetupFirstNodes(Object *);

void squadsPlaceOnAnimObject(Object *obj) {
    PatrolNode *node;
    Object *lock;
    f32 pos[3];
    FormationSquaddie *member = (FormationSquaddie *)obj->racer;
    Object *squad = member->squad;
    FormationSquadron *squadron;
    s32 index;

    if (squad != NULL) {
        squadron = (FormationSquadron *)squad->racer;
        if (!(squadron->nodes & 0xFF)) {
            rl_squadsSetupFirstNodes(obj);
        }
        index = (u16)squadron->nodes >> 8;
        if (!index) {
            obj->segment.trans.x_position = squad->segment.trans.x_position + member->index * 100;
            obj->segment.trans.y_position = squad->segment.trans.y_position;
            obj->segment.trans.z_position = squad->segment.trans.z_position;
        } else {
            node = &rl_PatrolNodes[index];
            lock = node->object;
            if (lock == NULL) {
                lock = rl_GetLockObject(node->x, node->y, node->z, node->f17hi, node->pad30[2], node->pad30[3]);
                if (lock == NULL) {
                    return;
                }
                node->object = lock;
            }
            pos[0] = member->target.x;
            pos[1] = member->target.y;
            pos[2] = member->target.z;
            rl_mathOneFloatRPY(&lock->segment.trans.rotation, (Vec3f *)pos);
            obj->segment.trans.x_position = lock->segment.trans.x_position + pos[0];
            obj->segment.trans.y_position = lock->segment.trans.y_position + pos[1];
            obj->segment.trans.z_position = lock->segment.trans.z_position + pos[2];
            obj->segment.trans.rotation.x = lock->segment.trans.rotation.x;
        }
    }
}

s32 rl_TryToSetMission(s32, s32, u8, u8, u8);
void rl_squadsPlaceOnAnimObject(Object *);

void squadMoveWithNodeObject(void) {
    s32 count = gCurrentSquadron->count;
    Object *obj = gCurrentSquadron->leader;
    s32 index = (u16) gCurrentSquadron->nodes >> 8;
    PatrolNode *node;
    Object *lock;
    FormationSquaddie *member;

    if (index == 0) {
        rl_squadsSetupFirstNodes(gSquadsObjectAC);
        index = (u16) gCurrentSquadron->nodes >> 8;
    }
    node = &rl_PatrolNodes[index];
    if (index != 0) {
        if (!node->object) {
            lock = rl_GetLockObject(node->x, node->y, node->z, node->f17hi, node->pad30[2], node->pad30[3]);
            if (lock != NULL) {
                node->object = lock;
            }
        }
        lock = node->object;
        if (lock != NULL) {
            gCurrentSquadron->target = node->object;
            while (count--) {
                member = (FormationSquaddie *) obj->racer;
                if (!member->b3_4) {
                    member->tracking = 1;
                    if (node->type == 4 && rl_TryToSetMission(2, 2, node->chance, node->pad1A[0], node->pad1A[1])) {
                        member->unk4A = node->pad1A[2];
                    }
                    rl_squadsPlaceOnAnimObject(obj);
                    obj->segment.unk1C = lock->segment.unk1C;
                    obj->segment.unk20 = lock->segment.unk20;
                    obj->segment.unk24 = lock->segment.unk24;
                    squaddieSyncMotionFromVelocity(obj);
                }
                obj = ((FormationSquaddie *) obj->racer)->next;
            }
            node = &rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF];
            if (rl_GetRange2D(gCurrentSquadron->leader->segment.trans.x_position,
                              gCurrentSquadron->leader->segment.trans.z_position, node->x, node->z) <= node->chance) {
                gCurrentSquadron->unk33 = 0;
                count = gCurrentSquadron->count;
                obj = gCurrentSquadron->leader;
                while (count--) {
                    member = (FormationSquaddie *) obj->racer;
                    member->tracking = 0;
                    if (member->missionOwner == 2) {
                        rl_ClearMissionFields(2, 0);
                        member->unk4B = 0;
                    }
                    obj = ((FormationSquaddie *) obj->racer)->next;
                }
            }
        }
    }
}

void squadPlaceLeaderAtPreviousNode(void) {
    Object *obj;
    PatrolNode *node;
    f32 dx, dy, dz, scale;

    if ((u16)gCurrentSquadron->nodes >> 8) {
        node = &rl_PatrolNodes[(u16)gCurrentSquadron->nodes >> 8];
        obj = gCurrentSquadron->leader;
        rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position, node->x, node->z);
        obj->segment.trans.x_position = node->x;
        obj->segment.trans.y_position = node->y;
        obj->segment.trans.z_position = node->z;
        obj->segment.unk1C = 0.0f;
        obj->segment.unk20 = 0.0f;
        obj->segment.unk24 = 0.0f;
        squaddieSyncMotionFromVelocity(obj);

        node = &rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF];
        if (rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position, node->x, node->z) <= node->chance) {
            gCurrentSquadron->unk33 = 0;
        }
        if (rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position, node->x, node->z) < node->chance) {
            scale = 0.1f;
            gCurrentSquadron->unk33 = 30;
            gCurrentSquadron->unk3E = 10;
            dx = node->x - obj->segment.trans.x_position;
            dy = node->y - obj->segment.trans.y_position;
            dz = node->z - obj->segment.trans.z_position;
            obj->segment.unk1C = dx * scale;
            obj->segment.unk20 = dy * scale;
            obj->segment.unk24 = dz * scale;
            squaddieSyncMotionFromVelocity(obj);
        }
    }
}

u8 rl_FallBackToSniperPoint(u8);

void squadUpdateSniperPatrol(void) {
    Object *leader;
    PatrolNode *node;
    s32 next;
    s32 index;
    f32 distance;

    if (rl_EnsureValidNode()) {
        leader = gCurrentSquadron->leader;
        index = gCurrentSquadron->nodes & 0xFF;
        node = &rl_PatrolNodes[index];
        if ((u8) (node->flags & 2)) {
            gCurrentSquadron->sniperNode = index & 0xFF;
        }
        if (gCurrentSquadron->unk6C == 1.0f) {
            distance = GetRange(leader->segment.trans.x_position, leader->segment.trans.y_position,
                                leader->segment.trans.z_position, node->x, node->y, node->z);
            if (distance < squadGetNodeArrivalDistance(node) && !squadRunPatrolNodeCommand(node, 1)) {
                if (GetRange(leader->segment.trans.x_position, leader->segment.trans.y_position,
                             leader->segment.trans.z_position, gSquadsFallbackTarget->segment.trans.x_position,
                             gSquadsFallbackTarget->segment.trans.y_position,
                             gSquadsFallbackTarget->segment.trans.z_position) < 700.0f || !(node->flags & 2)) {
                    next = rl_FallBackToSniperPoint(gCurrentSquadron->nodes & 0xFF);
                    if (next != (gCurrentSquadron->nodes & 0xFF)) {
                        rl_ProcessNodeChange(next);
                        gCurrentSquaddie->b1_5 = 1;
                        return;
                    }
                } else {
                    gCurrentSquaddie->b1_5 = 0;
                }
                squadRunPatrolNodeCommand(node, 0);
            }
        }
    }
}

extern SquadRegion *gSquadsRegions;
SquadPieces *rl_GetBaddyData(Object *);
void rl_BTSBBlackAnt(Object *);
void rl_CopyStaticsToKernel(Object *, Object *);
void rl_CopyStaticsToPatrolNodes(Object *);
s32 rl_IsPointInRegion(f32, f32, SquadRegion *);

void rl_SquadronControlSmart(Object *);

void squadRunSmartControl(void) {
    rl_SquadronControlSmart(gSquadsSquadObject);
}

void squaddieSyncMotionFromVelocity(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    f32 horizontalSq = obj->segment.unk1C * obj->segment.unk1C + obj->segment.unk24 * obj->segment.unk24;

    squaddie->heading = Arctanf(obj->segment.unk1C, obj->segment.unk24);
    squaddie->pitch = Arctanf(obj->segment.unk20, sqrtf(horizontalSq));
    squaddie->speed = sqrtf(obj->segment.unk20 * obj->segment.unk20 + horizontalSq);
}

void squaddieAccelerateAlongAngle(s16 angle, f32 acceleration) {
    gSquadsObjectAC->segment.unk1C -= Sinf(angle) * acceleration;
    gSquadsObjectAC->segment.unk24 -= Cosf(angle) * acceleration;
    gCurrentSquaddie->heading = Arctanf(gSquadsObjectAC->segment.unk1C, gSquadsObjectAC->segment.unk24);
    gCurrentSquaddie->speed = sqrtf(gSquadsObjectAC->segment.unk1C * gSquadsObjectAC->segment.unk1C +
                                   gSquadsObjectAC->segment.unk24 * gSquadsObjectAC->segment.unk24);
}

f32 GetRange2D(f32 x, f32 z, f32 x2, f32 z2) {
    return sqrtf((x - x2) * (x - x2) + (z - z2) * (z - z2));
}

f32 GetRangeSquared2D(f32 x, f32 z, f32 x2, f32 z2) {
    return (x - x2) * (x - x2) + (z - z2) * (z - z2);
}

s32 DoLinesIntersect(s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, s32 x4, s32 y4, s16 *x, s16 *y) {
    s32 a1, b1, c1;
    s32 a2, b2, c2;
    s32 r1, r2, r3, r4;
    s32 denominator, offset, numerator;

    a1 = y2 - y1;
    b1 = x1 - x2;
    c1 = x2 * y1 - x1 * y2;
    r3 = a1 * x3 + b1 * y3 + c1;
    r4 = a1 * x4 + b1 * y4 + c1;
    if (r3 != 0 && r4 != 0 && (r3 ^ r4) >= 0) {
        return 0;
    }
    a2 = y4 - y3;
    b2 = x3 - x4;
    c2 = x4 * y3 - x3 * y4;
    r1 = a2 * x1 + b2 * y1 + c2;
    r2 = a2 * x2 + b2 * y2 + c2;
    if (r1 != 0 && r2 != 0 && (r1 ^ r2) >= 0) {
        return 0;
    }
    denominator = a1 * b2 - a2 * b1;
    if (denominator == 0) {
        return 2;
    }
    if (x != NULL) {
        offset = denominator < 0 ? -denominator / 2 : denominator / 2;
        numerator = b1 * c2 - b2 * c1;
        *x = (numerator < 0 ? numerator - offset : numerator + offset) / denominator;
        numerator = a2 * c1 - a1 * c2;
        *y = (numerator < 0 ? numerator - offset : numerator + offset) / denominator;
    }
    return 1;
}

void squadScaleUpShortShotVector(s16 *x, s16 *y, s16 *z, f32 scale) {
    f32 length = sqrtf(*x * *x + *y * *y + *z * *z);
    f32 dx, dy, dz;

    if (length != 0.0f && length < scale) {
        dx = (*x / length) * scale;
        dy = (*y / length) * scale;
        dz = (*z / length) * scale;
        *x = dx;
        *y = dy;
        *z = dz;
    }
}

extern u32 gSquadsMissionMasks[];
extern u16 gSquadsAnimMasks[];
extern s32 rl_FreeRAM;
s32 rl_BaddyTypeToIndex(s32);
s32 rl_FlopsyDogCheckPriority(s32);
void rl_SquaddieLightAndAnimate(Object *);
SquadAnimData *rl_GetAnimData(Object *);
Object **rl_objGetPlayerlist(s32 *);
f32 rl_GetRangeSquared(f32, f32, f32, f32, f32, f32);

s32 TryToSetMission(s32 owner, s32 mission, u8 arg0, u8 arg1, u8 arg2) {
    u32 mask = gSquadsMissionMasks[mission];

    if (((1 << mission) & 0x18000) && gSquadsPieces->unk2B >= 5) {
        return 0;
    }
    if (gSquadsBaddyIndex == 0x31 && !rl_FlopsyDogCheckPriority(mission)) {
        return 0;
    }
    if (mission != gCurrentSquaddie->mission) {
        if ((1 << gCurrentSquaddie->mission) & mask) {
            gCurrentSquaddie->missionOwner = owner;
            gCurrentSquaddie->mission = mission;
            gCurrentSquaddie->missionMode = 1;
            gCurrentSquaddie->missionArgs[0] = arg0;
            gCurrentSquaddie->missionArgs[1] = arg1;
            gCurrentSquaddie->missionArgs[2] = arg2;
            return 1;
        }
        return 0;
    }
    return 0;
}

void ClearMissionFields(s32 owner, s32 delay) {
    if (owner == 1 || owner == gCurrentSquaddie->missionOwner) {
        gCurrentSquaddie->mission = 0;
        gCurrentSquaddie->missionMode = 0;
        gCurrentSquaddie->missionOwner = 0;
        gCurrentSquaddie->unk4A = delay;
    }
}

s32 squaddieCanReplaceAnim(s32 index) {
    s32 mask = gSquadsAnimMasks[index];

    return (1 << gCurrentSquaddie->unk4B) & mask;
}

SquadAnimData *GetAnimData(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    Object *squad;
    FormationSquadron *squadron;
    s32 index;

    if (squaddie == NULL) {
        return NULL;
    }
    squad = squaddie->squad;
    if (squad != NULL) {
        squadron = (FormationSquadron *) squad->racer;
        index = rl_BaddyTypeToIndex(squadron->objectId);
        return gSquadsAnimations + gSquadsAnimSets[index * 2] + squaddie->animIndex;
    } else {
        return gSquadsAnimations;
    }
}

f32 squaddieGetAnimRate(void) {
    return rl_GetAnimData(gSquadsObjectAC)->unk0 * 0.0001f;
}

void squaddieDetachConfiguredPart(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    SquadPiece *part = &gSquadsPieces->parts[gSquadsPieces->firePart];
    u16 mask = 1 << part->bit;
    SquadDebris debris;
    Object *piece;
    f32 vx = 0.0f;
    f32 vy = 0.0f;
    f32 vz = 0.0f;

    if (gSquadsPieces->firePart != 7 && !(squaddie->disabled & mask) && squaddie->unk55 == 0) {
        squaddie->disabled |= mask;
        squaddie->b6_3 = 1;
        rl_SquaddieLightAndAnimate(obj);
        if (rl_FreeRAM > 0xC000) {
            debris.base.objectID = 0x89;
            debris.base.size = sizeof(debris);
            debris.base.flags = 0;
            debris.base.x = 0;
            debris.base.y = 0;
            debris.base.z = 0;
            debris.unk10 = part->unk4;
            debris.unk11 = part->unk5;
            debris.owner = gSquadsObjectAC;
            debris.unk12 = part->unk2;
            piece = objSetupObject((LevelObjectEntryCommon *) &debris, 1);
            if (piece != NULL) {
                piece->segment.unk1C += vx;
                piece->segment.unk20 += vy;
                piece->segment.unk24 += vz;
            }
        }
    }
}

s32 squaddieChooseAnimForState(s32 state, s32 checkOnly) {
    s32 start = gSquadsAnimSets[gSquadsBaddyIndex * 2];
    s32 count = gSquadsAnimSets[(gSquadsBaddyIndex * 2) + 1];
    SquadAnimData *anim = &gSquadsAnimations[start];
    s32 i = 0;
    u8 candidates[8];
    s32 found = 0;
    s32 weight = 0;
    s32 exact = 0;
    if (gCurrentSquadron == NULL) {
        return -1;
    }
    if (state == 5 || state == 6) {
        if ((gCurrentSquadron->flags & 2) && (gCurrentSquadron->flags & 0x8000)) {
            return -1;
        }
        if (gCurrentSquadron->flags & 2) {
            state = 6;
            exact = 1;
        }
        if (gCurrentSquadron->flags & 0x8000) {
            state = 5;
            exact = 1;
        }
    }
    if (state == 5 && !checkOnly) {
        if (gCurrentSquaddie->b7_6 == 1 && !gCurrentSquaddie->b7_5) {
            state = 12;
        } else if (!gCurrentSquaddie->b7_6 && gCurrentSquaddie->b7_5 == 1) {
            state = 52;
        }
    }
    for (; i < count; i++, anim++) {
        if ((state == anim->unk2 || (!exact && state == anim->unk3)) &&
            ((!gCurrentSquaddie->b6_3 && anim->action != 2) || (gCurrentSquaddie->b6_3 && anim->action != 1)) &&
            (anim->unk3 != 60 || !gSquadsObjectAC->unk4C->unk8_29) &&
            (anim->unk3 != 61 || gSquadsObjectAC->unk4C->unk8_29)) {
            candidates[found++] = i;
            weight += anim->weight;
        }
    }
    switch (found) {
        case 0:
            return -1;
        case 1:
            if (!checkOnly) {
                gCurrentSquaddie->state = state;
            }
            return candidates[0];
        default:
            if (!checkOnly) {
                gCurrentSquaddie->state = state;
            }
            weight = mathRnd(1, weight);
            i = found;
            while (i--) {
                weight -= gSquadsAnimations[(count = candidates[i]) + start].weight;
                if (weight <= 0) {
                    return count;
                }
            }
            return candidates[mathRnd(0, found - 1)];
    }
}

s32 rl_objAnimDframe(Object *, f32, f32);
s32 rl_objAnimSetMove(Object *, s32, f32);

s32 squaddieStartAnim(s32 index, s32 state, s32 adjust) {
    SquadAnimData *anim;
    s32 alternative;

    if (gSquadsBaddyIndex == 19) {
        return index;
    }
    if (adjust) {
        if ((state == 33 || state == 37) && (gSquadsBaddyIndex == 1 || gSquadsBaddyIndex == 5 ||
            gSquadsBaddyIndex == 13 || gSquadsBaddyIndex == 14 || gSquadsBaddyIndex == 15 || gSquadsBaddyIndex == 22)) {
            if (gSquadsObjectAC->unk4C->unk8_29 || (u8) gSquadsObjectAC->unk4C->unk31 == 0) {
                index = 8;
            } else {
                index = (u8) gSquadsObjectAC->unk4C->unk31 - 1;
                index *= 2;
            }
        } else if ((state == 22 || state == 25) && (gSquadsBaddyIndex == 1 || gSquadsBaddyIndex == 5 ||
                   gSquadsBaddyIndex == 13 || gSquadsBaddyIndex == 22)) {
            index = gSquadsObjectAC->unk4C->unk8_29 ? 23 : 26;
        } else if (gSquadsBaddyIndex == 6) {
            if (state == 33) {
                index = 2;
                if ((gCurrentSquadron->unk34 & 3) == 2 ||
                    ((gCurrentSquadron->unk34 & 3) == 3 && !gSquadsObjectAC->unk4C->unk8_29)) {
                    index = 0;
                }
            } else if (state == 22 || state == 25) {
                if (gSquadsObjectAC->unk4C->unk8_29) {
                    index = 15;
                } else {
                    index = 18;
                }
            }
        }
    }
    if (state == 1 && gCurrentSquadron->state == 3) {
        alternative = squaddieChooseAnimForState(59, 1);
        if (alternative != -1) {
            index = alternative;
        }
    }
    anim = gSquadsAnimations + gSquadsAnimSets[gSquadsBaddyIndex * 2] + index;
    gCurrentSquaddie->animLoops = anim->loops;
    if (gSquadsBaddyIndex == 32 && gCurrentSquaddie->effect != NULL) {
        objFreeObject(gCurrentSquaddie->effect);
        gCurrentSquaddie->effect = NULL;
    }
    gSquadsObjectAC->unk84 = 0;
    if (anim->action == 3) {
        squaddieDetachConfiguredPart(gSquadsObjectAC);
    }
    if (!(gCurrentSquadron->flags & 0x8000) && anim->action == 4 && mathRnd(1, 3) == 1) {
        squaddieDetachConfiguredPart(gSquadsObjectAC);
    }
    if (index == -1) {
        return -1;
    }
    rl_objAnimSetMove(gSquadsObjectAC, index, 0.0f);
    gCurrentSquaddie->previousFrame = 0.0f;
    gCurrentSquaddie->animIndex = index;
    return index;
}

/*
 * The first choice must be nonzero. Mission 2 forwards the first animation
 * from the patrol node without validating it. A zero there skips the loop
 * and leaves state uninitialized in the retail code.
 */
s32 TryToSetAnim(s32 owner, s32 first, s32 second, s32 third) {
    s32 choices[3];
    s32 i;
    s32 index;
    s32 state;

    if (!squaddieCanReplaceAnim(owner)) {
        return -1;
    }
    index = -1;
    choices[0] = third;
    choices[1] = second;
    choices[2] = first;
    i = 3;
    while (i-- && index == -1 && choices[i]) {
        state = choices[i];
        if (gSquadsPieces->b27_5 && state >= 22 && state < 32 &&
            gCurrentSquaddie->state >= 22 && gCurrentSquaddie->state < 32) {
            return -1;
        }
        if (state == gCurrentSquaddie->state) {
            return -1;
        }
        if (gCurrentSquaddie->state == 33 || gCurrentSquaddie->state == 37) {
            return -1;
        }
        index = squaddieChooseAnimForState(choices[i], 0);
    }
    index = squaddieStartAnim(index, state, 1);
    if (index != -1) {
        gCurrentSquaddie->unk4B = owner;
    }
    return index;
}

extern s32 gSquadsAnimOverride;
extern s32 rl_SquadsModuleFlags;
extern RomDefHeader *rl_GlobalStartOfRomdefList;
extern s32 rl_GlobalSizeOfRomdefList;
void rl_SquaddieInitFromRomdef(Object *, RomDefHeader *);
s32 rl_DoesLineCrossRegion(f32, f32, f32, f32, SquadRegion *, SquadRegionHit *, s32, u8);
void rl_squadsInitAIArrays(RomDefHeader *, s32);

s32 TryToSetAnimByIndex(s32 owner, s32 index) {
    s32 state = (gSquadsAnimations + gSquadsAnimSets[gSquadsBaddyIndex * 2] + index)->unk2;
    s32 result;

    if (!squaddieCanReplaceAnim(owner)) {
        return -1;
    }
    if (gCurrentSquaddie->state == 33 || gCurrentSquaddie->state == 37) {
        return -1;
    }
    result = squaddieStartAnim(index, state, 0);
    if (result != -1) {
        gCurrentSquaddie->unk4B = owner;
    }
    return result;
}

s32 TryToUpdateAnim(s32 owner, f32 speed) {
    s32 result = 0;
    SquadAnimData *anim;
    Object **projectile;

    if (owner == gCurrentSquaddie->unk4B) {
        anim = rl_GetAnimData(gSquadsObjectAC);
        gCurrentSquaddie->previousFrame = gSquadsObjectAC->segment.unk28;
        if ((result = rl_objAnimDframe(gSquadsObjectAC, squaddieGetAnimRate() * speed, gSquadsSpeedScale)) != 0) {
            if (gCurrentSquadron->objectId == 0xBD) {
                projectile = &gCurrentSquaddie->projectile;
                gSquadsObjectAC->unk84 = 0;
                if (*projectile != NULL) {
                    objFreeObject(*projectile);
                    *projectile = NULL;
                }
            }
            if (gCurrentSquaddie->unkA6 > 0) {
                if (anim->loops && gCurrentSquaddie->animLoops) {
                    if (gCurrentSquaddie->animLoops != 15) {
                        gCurrentSquaddie->animLoops--;
                    }
                    return 0;
                }
                if (anim[1].unk2 == 53 && gCurrentSquaddie->unk4B != 9) {
                    gCurrentSquaddie->animIndex++;
                    squaddieStartAnim(gCurrentSquaddie->animIndex, 53, 1);
                    return 0;
                }
            } else if (!gCurrentSquaddie->unk55) {
                gCurrentSquaddie->unk55 = 1;
            }
        }
    }
    return result;
}

s32 UpdateOrSetAnim(s32 owner, f32 speed, s32 state) {
    s32 index;
    s32 result;
    SquadAnimData *anim;

    if (!squaddieCanReplaceAnim(owner)) {
        return 0;
    }
    if (owner == gCurrentSquaddie->unk4B && state == gCurrentSquaddie->state) {
        result = rl_TryToUpdateAnim(gCurrentSquaddie->unk4B, speed);
        if (!result) {
            return result;
        }
    }
    if (gSquadsAnimOverride != -1) {
        gCurrentSquaddie->state = state;
        index = gSquadsAnimOverride;
    } else {
        index = squaddieChooseAnimForState(state, 0);
    }
    if (index == -1) {
        return 0;
    }
    anim = &gSquadsAnimations[index];
    if (anim->loops) {
        gCurrentSquaddie->animLoops = anim->unk3 & 0x7F;
    }
    if (index != gCurrentSquaddie->animIndex) {
        squaddieStartAnim(index, state, 1);
    }
    gCurrentSquaddie->unk4B = owner;
    return 0;
}

Object *squadFindNearestPlayerTarget(f32 x, f32 y, f32 z) {
    f32 closest = 5.0e9f;
    f32 distance;
    Object *target = NULL;
    s32 count;
    Object *player;
    Object_Racer *state;
    Object **players;

    players = rl_objGetPlayerlist(&count);
    while (count--) {
        player = *players++;
        state = player->racer;
        distance = rl_GetRangeSquared(player->segment.trans.x_position, player->segment.trans.y_position,
                                      player->segment.trans.z_position, x, y, z);
        if (distance < closest) {
            closest = distance;
            target = player;
        }
        if (((u8 *) state)[0x10D]) {
            player = *(Object **) ((u8 *) state + 0x50C);
            distance = rl_GetRangeSquared(player->segment.trans.x_position, player->segment.trans.y_position,
                                          player->segment.trans.z_position, x, y, z);
            if (distance < closest) {
                closest = distance;
                target = player;
            }
        }
    }
    return target;
}

Object *squadsGetClosestPlayer(void) {
    return gSquadsFallbackTarget;
}

void squaddieAssignDefaultTarget(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;

    if (squaddie->targetObj == NULL) {
        if (obj->unk4A == 0x8D) {
            rl_BTSBBlackAnt(obj);
        } else if (gCurrentSquadron->reaction & 1) {
            squaddie->targetObj = gSquadsFallbackTarget;
        } else {
            squaddie->targetObj = NULL;
        }
    }
}

s32 squadsPrepareToProcessSquaddie(Object *obj) {
    gCurrentSquaddie = NULL;
    gSquadsSquadObject = NULL;
    gCurrentSquadron = NULL;
    gSquadsObjectAC = obj;
    if (gSquadsObjectAC == NULL) {
        return 0;
    }
    gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
    if (gCurrentSquaddie->removed) {
        return 0;
    }
    gSquadsSquadObject = gCurrentSquaddie->squad;
    if (gSquadsSquadObject == NULL) {
        return 0;
    }
    gCurrentSquadron = (FormationSquadron *) gSquadsSquadObject->racer;
    gSquadsFallbackTarget = squadFindNearestPlayerTarget(gSquadsObjectAC->segment.trans.x_position,
                                                         gSquadsObjectAC->segment.trans.y_position,
                                                         gSquadsObjectAC->segment.trans.z_position);
    squaddieAssignDefaultTarget(gSquadsObjectAC);
    gSquadsObjectC4 = gCurrentSquaddie->targetObj;
    rl_CopyStaticsToKernel(gSquadsObjectAC, gSquadsSquadObject);
    rl_CopyStaticsToPatrolNodes(gSquadsSquadObject);
    return rl_GetBaddyData(gSquadsObjectAC) != NULL;
}

void squadSetupCurrentSquadron(Object *obj) {
    gSquadsSquadObject = obj;
    gCurrentSquadron = (FormationSquadron *) obj->racer;
    gSquadsObjectAC = gCurrentSquadron->leader;
    if (gSquadsObjectAC != NULL) {
        gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
        gSquadsObjectC4 = gCurrentSquaddie->targetObj;
        gSquadsFallbackTarget = squadFindNearestPlayerTarget(gSquadsObjectAC->segment.trans.x_position,
                                                             gSquadsObjectAC->segment.trans.y_position,
                                                             gSquadsObjectAC->segment.trans.z_position);
    } else {
        gCurrentSquaddie = NULL;
        gSquadsObjectC4 = NULL;
        gSquadsFallbackTarget = squadFindNearestPlayerTarget(gSquadsSquadObject->segment.trans.x_position,
                                                             gSquadsSquadObject->segment.trans.y_position,
                                                             gSquadsSquadObject->segment.trans.z_position);
    }
    rl_CopyStaticsToKernel(gSquadsObjectAC, gSquadsSquadObject);
    rl_CopyStaticsToPatrolNodes(gSquadsSquadObject);
}

void squadGetAdjacentRegionVertices(SquadRegion *region, u8 index, u8 *prev, u8 *next) {
    *prev = index - 1;
    *next = index + 1;
    if (index == 0) {
        *prev = region->count - 1;
    } else if (index == region->count - 1) {
        *next = 0;
    }
}

SquadRegion *GetRegion(s32 index) {
    return gSquadsRegions != NULL ? &gSquadsRegions[index] : NULL;
}

s32 GetRegionIndex(SquadRegion *region) {
    return region - gSquadsRegions;
}

s32 WhichRegionIsPointIn(s16 x, s16 z) {
    SquadRegion *region = gSquadsRegions + 1;
    s32 count = gSquadsRegionCount - 1;

    while (count-- > 0) {
        if (region->root != NULL && rl_IsPointInRegion(x, z, region)) {
            return region - gSquadsRegions;
        }
        region++;
    }
    return 0;
}

s32 IsPointInSibling(f32 x, f32 z) {
    Object *member = gCurrentSquadron->leader;
    FormationSquaddie *squaddie;
    f32 radius = gSquadsObjectAC->unk4C->unk24 * gSquadsObjectAC->unk4C->unk24;

    while (member != NULL) {
        squaddie = (FormationSquaddie *) member->racer;
        if (member != gSquadsObjectAC &&
            rl_GetRangeSquared2D(member->segment.trans.x_position, member->segment.trans.z_position, x, z) <= radius) {
            return 1;
        }
        member = squaddie->next;
    }
    return 0;
}

typedef struct {
    SquadSpawn base;
    u8 unkA, unkB, unkC;
} SquadGlow;

extern s32 gSquadsTickParity;
void objFreeObject(Object *);
void rl_modGenAnimMatrices(ModelInstance_JFG *, ObjectModel_JFG *, Object *, f32, f32);
void rl_lightObject(Object *, ModelInstance_JFG *, void *, f32 *);
void rl_objAnimTextures(Object *, ObjectModel_JFG *, ModelInstance_JFG *, s32);
void rl_trackLightMove(void *, f32, f32, f32);
void *rl_trackLightAdd(f32, f32, f32, f32, f32, s32, s32, s32);
void rl_trackLightDelete(void *);
ObjectLight *rl_addObjectLight(Object *, ObjectHeader48 *);
void rl_killLight(void *);
void rl_turnLightOn(void *);
void rl_turnLightOff(void *);

void SquaddieLightAndAnimate(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    ModelInstance_JFG *instance;
    ObjectModel_JFG *model;
    f32 x;
    f32 y;
    f32 z;
    Object *squad;
    FormationSquadron *squadron;
    SquadGlow spawn;
    ObjectHeader48 beamLight;
    ObjectHeader48 burnLight;
    ObjectHeader48 shockLight;
    Object *glow;

    if ((s8) obj->segment.header->pad16[8] == 4) {
        return;
    }
    instance = (ModelInstance_JFG *) obj->sprites[(s8) obj->segment.pad3A[0]];
    if (instance->unkA) {
        model = instance->objModel;
        if (model->unk4E) {
            rl_modGenAnimMatrices(instance, model, obj, 1.0f, 0.0f);
            rl_lightObject(obj, instance, *(void **) &obj->pad4C[4], instance->unk10[instance->unkB]);
        } else {
            if (model->unk11) {
                instance->unkB = 1 - instance->unkB;
            }
            rl_lightObject(obj, instance, *(void **) &obj->pad4C[4], instance->unk10[instance->unkB]);
        }
        if (model->unk11 > 0) {
            rl_objAnimTextures(obj, model, instance, instance->unkA);
        }
        instance->unkA = 0;
    }
    squad = squaddie->squad;
    if (squad != NULL) {
        squadron = (FormationSquadron *) squad->racer;
        if (squadron->objectId == 0x70) {
            glow = squaddie->projectile;
            x = instance->unk68[0].x;
            y = instance->unk68[0].y;
            z = instance->unk68[0].z;
            if (squaddie->b6_3) {
                if (glow != NULL) {
                    objFreeObject(glow);
                    squaddie->projectile = NULL;
                }
                if (squaddie->trackLight != NULL && !squaddie->b6_2) {
                    rl_trackLightDelete(squaddie->trackLight);
                    squaddie->trackLight = NULL;
                }
                if (squaddie->light != NULL && !squaddie->b6_2) {
                    rl_killLight(squaddie->light);
                    squaddie->light = NULL;
                }
            } else {
                if (glow != NULL) {
                    glow->segment.trans.x_position = x;
                    glow->segment.trans.y_position = y;
                    glow->segment.trans.z_position = z;
                } else {
                    spawn.base.objectID = 0x76;
                    spawn.base.size = sizeof(spawn);
                    spawn.base.flags = 0;
                    spawn.base.x = x;
                    spawn.base.y = y;
                    spawn.base.z = z;
                    spawn.unkC = 0;
                    spawn.unkA = 40;
                    spawn.unkB = 8;
                    glow = objSetupObject((LevelObjectEntryCommon *) &spawn, 1);
                    if (glow != NULL) {
                        glow->segment.unk3C = 0;
                        squaddie->projectile = glow;
                    }
                }
                if (squaddie->trackLight != NULL) {
                    rl_trackLightMove(squaddie->trackLight, x, y, z);
                } else {
                    squaddie->trackLight = rl_trackLightAdd(x, y, z, 150.0f, 100.0f, 255, 224, 0);
                    if (squaddie->trackLight != NULL) {
                        rl_trackLightMove(squaddie->trackLight, x, y, z);
                    }
                }
                if (squaddie->light == NULL) {
                    beamLight.unk0 = 1;
                    beamLight.unk1 = 3;
                    beamLight.unk2 = 0x71;
                    beamLight.unk3 = 0;
                    beamLight.unk4 = 0;
                    beamLight.unk6 = x;
                    beamLight.unk8 = y;
                    beamLight.unkA = z;
                    beamLight.unkC = 160;
                    beamLight.unkE = 160;
                    beamLight.unk10 = 255;
                    beamLight.unk11 = 255;
                    beamLight.unk12 = 0;
                    beamLight.unk13 = 255;
                    beamLight.unk14 = -1;
                    beamLight.unk16 = 0;
                    beamLight.unk17 = 0;
                    squaddie->light = rl_addObjectLight(obj, &beamLight);
                }
            }
        }
    }
    if (squaddie->b0_30) {
        /* The hit sphere's x value is used for all three coordinates. */
        x = obj->unk4C->unkC;
        y = obj->unk4C->unkC;
        z = obj->unk4C->unkC;
        if (squaddie->trackLight != NULL) {
            rl_trackLightMove(squaddie->trackLight, x, y, z);
        } else {
            squaddie->trackLight = rl_trackLightAdd(x, y, z, 250.0f, 125.0f, 255, 192, 0);
            if (squaddie->trackLight != NULL) {
                rl_trackLightMove(squaddie->trackLight, x, y, z);
            }
        }
        if (squaddie->light == NULL) {
            burnLight.unk0 = 1;
            burnLight.unk1 = 3;
            burnLight.unk2 = 0x71;
            burnLight.unk3 = 0;
            burnLight.unk4 = 0;
            burnLight.unk6 = x;
            burnLight.unk8 = y;
            burnLight.unkA = z;
            burnLight.unkC = 160;
            burnLight.unkE = 160;
            burnLight.unk10 = 255;
            burnLight.unk11 = 210;
            burnLight.unk12 = 150;
            burnLight.unk13 = 255;
            burnLight.unk14 = -1;
            burnLight.unk16 = 0;
            burnLight.unk17 = 0;
            squaddie->light = rl_addObjectLight(obj, &burnLight);
        }
        squaddie->b6_2 = 1;
    } else if (squaddie->electrified) {
        x = obj->unk4C->unkC;
        y = obj->unk4C->unkC;
        z = obj->unk4C->unkC;
        squaddie->b8_1 = 3;
        if (gSquadsTickParity) {
            if (squaddie->trackLight != NULL) {
                rl_trackLightMove(squaddie->trackLight, x, y, z);
            } else {
                squaddie->trackLight = rl_trackLightAdd(x, y, z, 250.0f, 125.0f, 0, 212, 255);
                if (squaddie->trackLight != NULL) {
                    rl_trackLightMove(squaddie->trackLight, x, y, z);
                }
            }
        } else {
            if (squaddie->trackLight != NULL) {
                rl_trackLightDelete(squaddie->trackLight);
            }
            squaddie->trackLight = NULL;
        }
        if (squaddie->light == NULL) {
            shockLight.unk0 = 1;
            shockLight.unk1 = 3;
            shockLight.unk2 = 0x71;
            shockLight.unk3 = 0;
            shockLight.unk4 = 0;
            shockLight.unk6 = x;
            shockLight.unk8 = y;
            shockLight.unkA = z;
            shockLight.unkC = 160;
            shockLight.unkE = 160;
            shockLight.unk10 = 0;
            shockLight.unk11 = 212;
            shockLight.unk12 = 255;
            shockLight.unk13 = 255;
            shockLight.unk14 = -1;
            shockLight.unk16 = 0;
            shockLight.unk17 = 0;
            squaddie->light = rl_addObjectLight(obj, &shockLight);
        }
        if (gSquadsTickParity) {
            if (squaddie->light != NULL) {
                rl_turnLightOn(squaddie->light);
            }
        } else if (squaddie->light != NULL) {
            rl_turnLightOff(squaddie->light);
        }
        squaddie->b6_2 = 1;
    }
}

void squadsGetChildPolyPosition(s32 index, f32 *x, f32 *y, f32 *z) {
    SquadModelInstance *instance = (SquadModelInstance *) gSquadsObjectAC->sprites[(s8) gSquadsObjectAC->segment.pad3A[0]];
    SquadModel *model;

    if (instance != NULL) {
        if (instance->needsUpdate) {
            rl_SquaddieLightAndAnimate(gSquadsObjectAC);
        }
        model = instance->model;
        if (index >= model->pointCount) {
            goto fallback;
        }
        if (instance->points != NULL) {
            *x = instance->points[index].x;
            *y = instance->points[index].y;
            *z = instance->points[index].z;
        }
        return;
    }
fallback:
    *x = gSquadsObjectAC->unk4C->unkC;
    *y = gSquadsObjectAC->unk4C->unk10;
    *z = gSquadsObjectAC->unk4C->unk14;
}

Object **rl_squadsGetSquadronList(s32 *);

/*
 * The search resumes from count, which is -1 once the list has been scanned.
 * An unassigned squadron has pathSlot -1 and sets bit 31 of used. The first
 * test also shifts by -1, so slots 0 and up are only searched if at least one
 * squadron is unassigned. This relies on MIPS using the low five bits of a
 * shift count. A negative shift count is undefined in ISO C.
 */
s32 squadFindFreePathSlot(void) {
    s32 count;
    u32 used;
    Object **squads = rl_squadsGetSquadronList(&count);

    used = 0;
    while (count--) {
        used |= 1U << ((FormationSquadron *) squads[count]->racer)->pathSlot;
    }
    for (; count < 32; count++) {
        if (!(used & (1U << count))) {
            return count;
        }
    }
    return -1;
}

s32 rl_amSndGetXYZVolume(u16, Vec3f *, Vec3f *);

SquadPointPosition *squaddieSelectDetectedEvent(void) {
    s32 i;
    SquadPointPosition *event = gSquadsPositions;
    u32 best = -1;
    u32 distance;
    s32 detected;
    SquadPointPosition *nearest = NULL;
    s16 angle;
    s32 priority = -1;
    Object *source;
    Object *last = NULL;
    s32 volume;
    Vec3f pos;
    Vec3f listener;
    s32 delta;

    i = 16;
    while (i--) {
        if (event->lifetime) {
            source = (Object *) (event->source & ~3);
            if (source != NULL && source->unkA0) {
                event->lifetime = 0;
                event++;
                continue;
            }
            if ((gCurrentSquadron->state == 4 && event->unk7 == 9) ||
                ((event->unk7 == 9 || event->unk7 == 8) && !gCurrentSquaddie->b3_3) ||
                (gCurrentSquadron->movement == 17 && event->unk7 == 1)) {
                event++;
                continue;
            }
            detected = 0;
            distance = rl_GetRangeSquared2D(gCurrentSquaddie->origin.x, gCurrentSquaddie->origin.z, event->x, event->z);
            delta = rl_mathDiffAngle((s16) Arctanf(gCurrentSquaddie->origin.x - event->x,
                                                   gCurrentSquaddie->origin.z - event->z), gCurrentSquaddie->sightAngle);
            angle = delta;
            if ((s16) delta < 0) {
                angle = -(s16) delta;
            }
            if (event->unk6 & 1) {
                pos.x = event->x;
                pos.y = event->y;
                pos.z = event->z;
                listener.x = gCurrentSquaddie->origin.x;
                listener.y = gCurrentSquaddie->origin.y;
                listener.z = gCurrentSquaddie->origin.z;
                if (event->unk9) {
                    volume = rl_amSndGetXYZVolume(event->unk9, &pos, &listener);
                } else {
                    volume = 64;
                }
                detected = volume >= gCurrentSquadron->hearing;
            }
            if (!detected && (event->unk6 & 4)) {
                delta = gCurrentSquadron->sightRange << 6;
                detected = distance < delta * delta && angle < gCurrentSquadron->viewAngle * 91;
            }
            if (!detected && (event->unk6 & 2)) {
                delta = gCurrentSquadron->unk22 * 16;
                detected = distance < delta * delta && angle < gCurrentSquadron->unk23 * 91;
            }
            if (event->unk7 == 8 || event->unk7 == 2 || event->unk7 == 9) {
                distance >>= 2;
            }
            if (detected && best >= distance) {
                if (source != NULL) {
                    if (source == last) {
                        if (priority < event->unk7) {
                            best = distance;
                            nearest = event;
                            priority = event->unk7;
                        }
                    } else {
                        best = distance;
                        nearest = event;
                        priority = event->unk7;
                        last = source;
                    }
                } else {
                    best = distance;
                    nearest = event;
                    priority = event->unk7;
                    last = NULL;
                }
            }
        }
        event++;
    }
    return nearest;
}

SquadPointPosition *squadsGetLoudestEvent(Object *obj, f32 *volume) {
    FormationSquaddie *member = (FormationSquaddie *) obj->racer;
    SquadPointPosition *event = gSquadsPositions;
    Object *source;
    u32 best = -1;
    u32 distance;
    s32 i;
    SquadPointPosition *nearest = NULL;
    Vec3f pos;
    Vec3f listener;
    s32 level;

    *volume = 0.0f;
    i = 16;
    while (i--) {
        if (event->lifetime) {
            source = (Object *) (event->source & ~3);
            if (source != NULL && source->unkA0) {
                event->lifetime = 0;
                event++;
                continue;
            }
            if (event->unk6 & 1) {
                pos.x = event->x;
                pos.y = event->y;
                pos.z = event->z;
                listener.x = member->origin.x;
                listener.y = member->origin.y;
                listener.z = member->origin.z;
                level = rl_amSndGetXYZVolume(event->unk9, &pos, &listener);
                if (level >= gCurrentSquadron->hearing) {
                    distance = rl_GetRangeSquared2D(member->origin.x, member->origin.z, event->x, event->z);
                    if (best >= distance) {
                        nearest = event;
                        best = distance;
                        *volume = level;
                    }
                }
            }
        }
        event++;
    }
    return nearest;
}

SquadRegion *rl_GetRegion(s32);
s32 rl_IsPointInSibling(f32, f32);

void squaddieChooseWanderTarget(Object *obj) {
    Object *saved = gSquadsObjectAC;
    s32 found = 0;
    SquadRegion *region;
    s32 i;
    s32 offset;
    s16 yaw;
    s32 direction;
    f32 distance;
    f32 x;
    f32 z;

    if (rl_squadsPrepareToProcessSquaddie(obj)) {
        region = rl_GetRegion(gCurrentSquadron->region);
        i = 7;
        while (i--) {
            offset = i - 3;
            yaw = gSquadsObjectAC->segment.trans.rotation.x + ((u32) offset << 12);
            distance = (5.0f - (offset > 0 ? offset : -offset)) * gSquadsObjectAC->unk4C->unk24;
            x = gSquadsObjectAC->segment.trans.x_position - Sinf(yaw) * distance;
            z = gSquadsObjectAC->segment.trans.z_position - Cosf(yaw) * distance;
            if (rl_IsPointInRegion(x, z, region) && !rl_IsPointInSibling(x, z)) {
                found = 1;
                break;
            }
        }
        if (rl_GetRangeSquared2D(gSquadsObjectAC->segment.trans.x_position, gSquadsObjectAC->segment.trans.z_position,
                                 gCurrentSquaddie->target.x, gCurrentSquaddie->target.z) < 600.0f) {
            found = 1;
            gCurrentSquaddie->b2_5 = 0;
        }
        if (found) {
            if (!gCurrentSquaddie->b2_5) {
                i = 5;
                while (i--) {
                    if (i == 4 && rl_IsPointInRegion(gSquadsFallbackTarget->segment.trans.x_position,
                                                    gSquadsFallbackTarget->segment.trans.z_position, region)) {
                        direction = Arctanf(
                            gSquadsObjectAC->segment.trans.x_position - gSquadsFallbackTarget->segment.trans.x_position,
                            gSquadsObjectAC->segment.trans.z_position - gSquadsFallbackTarget->segment.trans.z_position) +
                            mathRnd(-6000, 6000);
                    } else {
                        direction = mathRnd(-32768, 32767);
                    }
                    distance = mathRnd(200, 1000);
                    x = gSquadsObjectAC->segment.trans.x_position - Sinf(direction) * distance;
                    z = gSquadsObjectAC->segment.trans.z_position - Cosf(direction) * distance;
                    if (!rl_DoesLineCrossRegion(gSquadsObjectAC->segment.trans.x_position,
                                                gSquadsObjectAC->segment.trans.z_position, x, z, region, NULL, -1, 255)) {
                        gCurrentSquaddie->target.x = x;
                        gCurrentSquaddie->target.z = z;
                        gCurrentSquaddie->b2_5 = 1;
                        rl_squadsPrepareToProcessSquaddie(saved);
                        return;
                    }
                }
                gCurrentSquaddie->target.x = gSquadsObjectAC->segment.trans.x_position;
                gCurrentSquaddie->target.z = gSquadsObjectAC->segment.trans.z_position;
            }
        } else {
            gCurrentSquaddie->b2_5 = 0;
        }
        rl_squadsPrepareToProcessSquaddie(saved);
    }
}

void GetFormationInfo(Object *arg0, u8 *arg1, u8 *arg2, u8 *arg3);
void SpiderMover(Object *obj);
void DragonflyMover(Object *obj);
void FlopsyDogMover(Object *obj);
void AntShipMover(Object *obj);
void GalaxianBatsMover(Object *obj);
void FloaterMover(Object *obj);
void SmartMover(Object *obj, s32 arg1);

void squadsGetFormationPosition(Object *arg0, s32 index, f32 *x, f32 *y, f32 *z) {
    FormationSquadron *squadron;
    Object *obj;
    FormationSquaddie *squaddie;
    s32 sinYaw;
    s32 cosYaw;
    u8 type;
    u8 spacing;
    u8 mode;
    s32 row;
    s32 n;
    f32 radius;

    squadron = (FormationSquadron *) arg0->racer;
    obj = squadron->leader;
    sinYaw = mathSin(arg0->segment.trans.rotation.x) >> 8;
    cosYaw = mathCos(arg0->segment.trans.rotation.x) >> 8;
    GetFormationInfo(arg0, &type, &spacing, &mode);

    if (obj != NULL) {
        squaddie = (FormationSquaddie *) obj->racer;
        if (!squaddie->b0_28) {
            n = squadron->count - 1;
            while (n--) {
                if (index == squaddie->index) {
                    break;
                }
                obj = squaddie->next;
                if (obj == NULL) {
                    return;
                }
                squaddie = (FormationSquaddie *) obj->racer;
            }

            squaddie->b3_7 = 0;
            if (squaddie->unk4B > 8) {
                *x = obj->segment.trans.x_position;
                *y = obj->segment.trans.y_position;
                *z = obj->segment.trans.z_position;
                squaddie->b3_7 = 1;
                gSquadsObjectAC->segment.unk1C = 0.0f;
                gSquadsObjectAC->segment.unk24 = 0.0f;
                return;
            }

            switch (mode) {
                case 9:
                case 10:
                case 11:
                case 14:
                case 15:
                case 33:
                    *x = obj->segment.trans.x_position;
                    *y = obj->segment.trans.y_position;
                    *z = obj->segment.trans.z_position;
                    squaddie->b3_7 = 1;
                    return;
                case 6:
                case 7:
                    *x = gSquadsObjectC4->segment.trans.x_position;
                    *y = gSquadsObjectC4->segment.trans.y_position;
                    *z = gSquadsObjectC4->segment.trans.z_position;
                    return;
                case 8:
                    *x = obj->segment.trans.x_position -
                         (gSquadsObjectC4->segment.trans.x_position - obj->segment.trans.x_position);
                    *y = obj->segment.trans.y_position -
                         (gSquadsObjectC4->segment.trans.y_position - obj->segment.trans.y_position);
                    *z = obj->segment.trans.z_position -
                         (gSquadsObjectC4->segment.trans.z_position - obj->segment.trans.z_position);
                    if (!squaddie->b1_7) {
                        squaddie->b1_2 = 1;
                        squaddie->b1_7 = 1;
                        squaddie->unk17 = 0;
                    }
                    return;
                case 13:
                    squaddieChooseWanderTarget(obj);
                    *x = squaddie->target.x;
                    *y = squaddie->target.y;
                    *z = squaddie->target.z;
                    return;
                case 16:
                    switch (squadron->objectId) {
                        case 0xE1:
                            SpiderMover(obj);
                            break;
                        case 0xF2:
                            DragonflyMover(obj);
                            break;
                        case 0x112:
                            FlopsyDogMover(obj);
                            break;
                        case 0x6D:
                            AntShipMover(obj);
                            break;
                        case 0x2CE:
                            GalaxianBatsMover(obj);
                            break;
                    }
                    *x = squaddie->target.x;
                    *y = squaddie->target.y;
                    *z = squaddie->target.z;
                    return;
                case 18:
                    FloaterMover(obj);
                    *x = squaddie->target.x;
                    *y = squaddie->target.y;
                    *z = squaddie->target.z;
                    return;
                case 17:
                    SmartMover(obj, 0);
                    *x = squaddie->target.x;
                    *y = squaddie->target.y;
                    *z = squaddie->target.z;
                    return;
            }
        }
    }

    *x = 0.0f;
    *y = 0.0f;
    *z = 0.0f;
    switch (type) {
        case 0:
            break;
        case 1:
            *x = (spacing * sinYaw * index) >> 8;
            *z = (spacing * cosYaw * index) >> 8;
            break;
        case 2:
            n = sqrtf(squadron->columns);
            if (n == 0) {
                break;
            }
            row = index / n;
            row = ((row & 1) ? 1 : -1) * ((row + 1) >> 1);
            n = index % n;
            *x = ((spacing * cosYaw * row) >> 8) + ((sinYaw * spacing * n) >> 7);
            *z = ((-sinYaw * spacing * row) >> 8) + ((cosYaw * spacing * n) >> 7);
            break;
        case 3:
            n = ((index & 1) ? 1 : -1) * ((index + 1) >> 1);
            *x = (spacing * cosYaw * n) >> 8;
            *z = (-sinYaw * spacing * n) >> 8;
            break;
        case 4:
            n = ((index & 1) ? 1 : -1) * ((index + 1) >> 1);
            *x = ((spacing * cosYaw * n) >> 8) + ((sinYaw * spacing * index) >> 10);
            *z = ((-sinYaw * spacing * n) >> 8) + ((cosYaw * spacing * index) >> 10);
            break;
        case 5:
            row = (0xFFFF / squadron->columns) * index;
            *x = Sinf(row) * (spacing * 4);
            *z = Cosf(row) * (spacing * 4);
            break;
        case 6:
        case 7:
            radius = (squadron->count * spacing) / 6.2831855f;
            if (radius < 80.0f) {
                radius = 80.0f;
            }
            n = (0x10000 / squadron->count) * index;
            *x = Sinf(n) * radius;
            *z = Cosf(n) * radius;
            break;
        case 10:
            radius = ((squadron->count - 1) * spacing) / 6.2831855f;
            if (radius < 80.0f) {
                radius = 80.0f;
            }
            n = (0x10000 / (squadron->count - 1)) * index;
            *x = Sinf(n) * radius;
            *z = Cosf(n) * radius;
            break;
        case 8:
            n = sqrtf(squadron->columns);
            if (n == 0) {
                break;
            }
            row = index / n;
            row = ((row & 1) ? 1 : -1) * ((row + 1) >> 1);
            n = index % n;
            *x = (spacing * cosYaw * row) >> 8;
            *y = spacing * n;
            *z = (-sinYaw * spacing * row) >> 8;
            break;
        case 9:
            *y = spacing * index;
            break;
    }

    *x += squadron->position.x;
    *y += squadron->position.y;
    *z += squadron->position.z;
}

f32 squadCalcLimitedAcceleration(f32 current, f32 target, f32 velocity, f32 limit) {
    f32 acceleration = (target - current) * 0.2f - velocity;

    if (acceleration > limit) {
        acceleration = limit;
    }
    if (acceleration < -limit) {
        acceleration = -limit;
    }
    return acceleration;
}

f32 GetSmoothAcceleration(s32 distance, f32 speed, f32 step) {
    f32 total = 0.0f;
    f32 endSpeed = 0.0f;
    f32 desired = 0.0f;
    f32 slower;
    f32 threshold;
    s32 reverse = distance < 0;

    if (reverse) {
        distance = -distance;
        speed = -speed;
    }
    if (speed < 0.0f) {
        return reverse ? -step : step;
    }
    do {
        endSpeed += step;
        total += endSpeed;
    } while (total + endSpeed < distance);
    threshold = endSpeed - step;
    slower = speed - step;
    if (distance <= step && speed <= step &&
        ((distance >= 0 && speed >= 0.0f) || (distance <= 0 && speed <= 0.0f))) {
        desired = 0.0f;
    } else if (speed + step <= threshold) {
        desired = speed + step;
    } else if (slower < endSpeed) {
        desired = threshold;
        if (endSpeed == step) {
            desired = step;
        }
    } else {
        desired = slower;
        if (slower == 0.0f) {
            desired = step;
        }
    }
    if (reverse) {
        desired = -desired;
        speed = -speed;
    }
    return desired - speed;
}

Object *squadGetLastMember(Object *obj) {
    FormationSquadron *squadron = (FormationSquadron *) obj->racer;
    FormationSquaddie *squaddie;
    s32 remaining = squadron->count;
    Object *member;

    member = squadron->leader;
    if (member == NULL) {
        return NULL;
    }
    while (remaining--) {
        squaddie = (FormationSquaddie *) member->racer;
        if (squaddie->index == squadron->count) {
            return member;
        }
        if (squaddie->next == NULL) {
            break;
        }
        member = squaddie->next;
    }
    return member;
}

Object *objGetClosestClass(f32 x, f32 y, f32 z, u8 classId);
void *GetSquaddieFromIdentifiers(s16 squadID, s16 index);

Object *GetLockObject(f32 x, f32 y, f32 z, s32 mode, u8 squad, u8 index) {
    switch (mode) {
        case 1:
            return objGetClosestClass(x, y, z, 8);
        case 2:
            return GetSquaddieFromIdentifiers(squad + 1, index);
        default:
            return NULL;
    }
}

s16 GetThrowElevation(f32 x, f32 y, f32 z, f32 targetX, f32 targetY, f32 targetZ, f32 speed, f32 gravity, s32 high) {
    f32 range;
    f32 height;
    f32 discriminant;
    f32 root;
    f32 energy;
    f32 horizontal;
    f32 horizontalSq;
    f32 vertical;
    s32 count = 0;
    s32 i = 2;
    s16 angles[2];

    range = sqrtf((x - targetX) * (x - targetX) + (z - targetZ) * (z - targetZ));
#if defined(VERSION_pal) || defined(VERSION_jpn)
    height = targetY - y;
#else
    height = targetY - y - 50.0f;
#endif
    energy = height * gravity + speed * speed;
    discriminant = energy * energy - gravity * gravity * (range * range + height * height);
    if (energy * energy >= gravity * gravity * (range * range + height * height)) {
        root = sqrtf(discriminant);
        while (i--) {
            horizontal = 2.0f * (height * height / (range * range) + 1.0f);
            horizontalSq = ((i ? root : -root) + energy) / horizontal;
            if (horizontalSq >= 0.0f) {
                horizontal = sqrtf(horizontalSq);
                if (range < 0.0f) {
                    horizontal = -horizontal;
                }
                vertical = (height / range) * horizontal - gravity * range / (2.0f * horizontal);
                angles[count++] = Arctanf(vertical, horizontal);
            }
        }
    }
    if (count != 1) {
        if (count == 2) {
            if (angles[0] < angles[1]) {
                return high ? angles[1] : angles[0];
            }
            return high ? angles[0] : angles[1];
        }
    } else {
        return angles[0];
    }
    return 0x2000;
}

typedef void (*SquadMissionMover)(Object *, f32 *, f32 *, f32 *);
typedef s32 (*SquadMissionFacer)(Object *, s16 *, f32, f32);
typedef void (*SquadBehaviourHandler)(void);

typedef struct {
    f32 timing[4];
    u8 child[4];
    u8 weapon[4];
} SquadWeaponSet;

/* data 0x1A50, indexed by baddy type. */
typedef struct {
    u16 hurt, death;
    u8 hurtCount, deathCount;
    u16 movingSound;
} SquadVoice;

typedef void (*SquadUpdate)(Object *);

void rl_BTSBDragonfly(Object *);
void rl_BTSBFatBob(Object *);
void rl_BTSBFloater(Object *);
void rl_BTSBGalaxianCorkScrew(Object *);
void rl_BTSBGunTurret(Object *);
void rl_BTSBSlugBoss(Object *);
void rl_BTSBSpannerHand(Object *);
void rl_BTSBSpider(Object *);
void rl_BTSBStandardFire(Object *);
void rl_BTSBWaterBoss(Object *);
void squaddieCheckFallbackTargetSight(Object *obj);

SquadWeaponSet gSquadsData[39] = {
    { { 0.705f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.666f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.0f, 0.63f, -9.0f, -9.0f }, { 4, 4, 0, 0 }, { 18, 1, 0, 0 } },
    { { 0.091f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.109f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.312f, 0.5f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.312f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.428f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.4f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.0f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.0f, 0.534f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.349f, 0.76f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 19, 16, 0, 0 } },
    { { 0.0f, -9.0f, -9.0f, -9.0f }, { 1, 0, 0, 0 }, { 15, 0, 0, 0 } },
    { { 0.0f, -9.0f, -9.0f, -9.0f }, { 1, 0, 0, 0 }, { 15, 0, 0, 0 } },
    { { 0.34f, 0.5f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 2, 3, 0, 0 } },
    { { 0.34f, 0.5f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 2, 3, 0, 0 } },
    { { 0.464f, 0.643f, -9.0f, -9.0f }, { 1, 1, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.308f, 0.423f, 0.538f, 0.653f }, { 1, 1, 1, 1 }, { 0, 0, 0, 0 } },
    { { 0.47f, -9.0f, -9.0f, -9.0f }, { 1, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.36f, 0.398f, 0.44f, 0.478f }, { 1, 0, 1, 0 }, { 0, 0, 0, 0 } },
    { { 0.6f, 0.629f, -9.0f, -9.0f }, { 1, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.393f, 0.5f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.394f, 0.42f, -9.0f, -9.0f }, { 1, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.3f, 0.32f, 3.6e+02f, 0.4f }, { 1, 0, 1, 0 }, { 0, 0, 0, 0 } },
    { { 0.0f, 0.336f, -9.0f, -9.0f }, { 1, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0.684f, 0.684f, -9.0f, -9.0f }, { 5, 5, 0, 0 }, { 4, 5, 0, 0 } },
    { { 0.709f, 0.71f, -9.0f, -9.0f }, { 6, 6, 0, 0 }, { 4, 5, 0, 0 } },
    { { 0.682f, 0.71f, 0.682f, 0.71f }, { 5, 6, 5, 6 }, { 4, 4, 5, 5 } },
    { { 0.333f, 0.462f, 0.589f, -9.0f }, { 1, 0, 1, 0 }, { 0, 0, 0, 0 } },
    { { 0.462f, 0.59f, 0.718f, -9.0f }, { 3, 2, 3, 0 }, { 0, 0, 0, 0 } },
    { { 0.734f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 6, 0, 0, 0 } },
    { { 0.364f, 0.819f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 6, 6, 0, 0 } },
    { { 0.0f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 10, 0, 0, 0 } },
    { { 0.0f, 0.333f, 0.666f, -9.0f }, { 0, 1, 2, 0 }, { 0, 0, 0, 0 } },
    { { 0.0f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 12, 0, 0, 0 } },
    { { 0.381f, 0.381f, -9.0f, -9.0f }, { 0, 5, 0, 0 }, { 14, 14, 0, 0 } },
    { { 0.5f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 17, 0, 0, 0 } },
    { { 0.441f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 17, 0, 0, 0 } },
    { { 0.45f, -9.0f, -9.0f, -9.0f }, { 0, 0, 0, 0 }, { 17, 0, 0, 0 } },
};

/* Animation, timing, weight, action, weapon selection and loop flags. */
SquadAnimData gSquadsAnimations[664] = {
    { 340, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 65, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 370, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 140, 33, 37, 1, 1, 1, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 230, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 110, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 270, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 300, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 100, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 0, 3, 0, 1, 0, 127, 0, 0, 0 }, { 35, 1, 0, 3, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 0, 3, 0, 1, 0, 127, 0, 0, 0 }, { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 59, 14, 0, 1, 0, 127, 0, 0, 0 }, { 94, 2, 62, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 105, 2, 62, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 13, 14, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 121, 32, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 136, 15, 0, 1, 0, 0, 4, 127, 0, 0, 0 },
    { 180, 20, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 111, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 111, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 111, 24, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 111, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 111, 27, 0, 1, 0, 1, 4, 127, 0, 0, 0 },
    { 111, 28, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 213, 5, 0, 4, 0, 1, 1, 0, 0, 0, 0 },
    { 213, 5, 0, 4, 0, 1, 1, 1, 0, 0, 0 }, { 137, 6, 5, 1, 0, 1, 0, 2, 0, 0, 0 },
    { 35, 11, 55, 1, 0, 0, 0, 127, 0, 0, 0 }, { 213, 5, 0, 4, 0, 1, 1, 3, 0, 0, 0 },
    { 213, 5, 0, 4, 0, 1, 1, 4, 0, 0, 0 }, { -227, 42, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 39, 34, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 65, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 90, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 90, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 110, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 100, 17, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 100, 17, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 100, 16, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 100, 16, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 100, 18, 0, 1, 0, 0, 1, 127, 0, 0, 0 },
    { 100, 19, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 23, 28, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 24, 27, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 25, 26, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 18, 0, 1, 0, 0, 1, 127, 0, 0, 0 }, { 70, 53, 0, 1, 0, 0, 0, 127, 4, 0, 0 },
    { 70, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 340, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 65, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 370, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 140, 33, 37, 1, 1, 1, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 230, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 110, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 270, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 75, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 75, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 75, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 75, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 55, 1, 59, 1, 0, 1, 0, 127, 0, 0, 0 }, { 55, 6, 5, 1, 0, 1, 0, 11, 0, 0, 0 },
    { 50, 6, 5, 1, 0, 1, 0, 11, 0, 0, 0 }, { 175, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 175, 24, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 190, 25, 26, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 170, 27, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 170, 28, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 340, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 65, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 370, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 140, 33, 37, 1, 1, 1, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 230, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 110, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 270, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 300, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 }, { 100, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 59, 10, 0, 1, 0, 127, 0, 0, 0 }, { 75, 2, 62, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 75, 2, 62, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 32, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 20, 15, 0, 1, 0, 0, 4, 127, 0, 0, 0 }, { 60, 20, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 90, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 35, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 35, 42, 0, 1, 0, 1, 1, 127, 0, 0, 0 }, { 35, 41, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 137, 5, 0, 1, 0, 1, 1, 9, 0, 0, 0 }, { 137, 5, 0, 1, 0, 1, 1, 10, 0, 0, 0 },
    { 137, 27, 25, 1, 0, 1, 0, 127, 0, 0, 0 }, { 137, 33, 37, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 340, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 65, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 370, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 140, 33, 37, 1, 1, 1, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 230, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 110, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 270, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 300, 33, 37, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 100, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 1, 59, 10, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 32, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 20, 15, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 60, 20, 0, 1, 0, 0, 4, 127, 0, 0, 0 }, { 90, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 35, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 137, 5, 0, 1, 0, 1, 1, 5, 0, 0, 0 },
    { 137, 5, 0, 1, 0, 1, 1, 6, 0, 0, 0 }, { 137, 5, 0, 1, 0, 1, 1, 7, 0, 0, 0 },
    { 137, 5, 0, 1, 0, 1, 1, 8, 0, 0, 0 }, { 137, 27, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 137, 25, 26, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 104, 33, 37, 1, 0, 0, 3, 127, 0, 0, 0 }, { 78, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 166, 33, 37, 1, 1, 0, 3, 127, 0, 0, 0 }, { 78, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 59, 10, 0, 1, 0, 127, 0, 0, 0 }, { 75, 2, 62, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 75, 2, 62, 1, 0, 1, 0, 127, 0, 0, 0 }, { 35, 13, 14, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 35, 32, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 20, 15, 0, 1, 0, 0, 4, 127, 0, 0, 0 },
    { 180, 20, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 70, 24, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 70, 27, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 28, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 213, 5, 0, 4, 0, 1, 1, 0, 0, 0, 0 },
    { 213, 5, 0, 4, 0, 1, 1, 1, 0, 0, 0 }, { 137, 6, 5, 1, 0, 1, 0, 2, 0, 0, 0 },
    { 35, 11, 55, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 600, 16, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 35, 17, 1, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 85, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 }, { 70, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 },
    { 70, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 }, { 45, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 },
    { 50, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 }, { 65, 1, 59, 10, 0, 1, 0, 127, 0, 1, 0 },
    { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 65, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 25, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 110, 5, 0, 1, 0, 1, 0, 12, 0, 1, 0 }, { 105, 5, 0, 1, 0, 1, 0, 13, 0, 1, 0 },
    { 70, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 55, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 }, { 70, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 },
    { 50, 1, 0, 1, 0, 1, 0, 127, 0, 1, 0 }, { 65, 1, 59, 10, 0, 1, 0, 127, 0, 1, 0 },
    { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 65, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 25, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 110, 5, 0, 1, 0, 1, 0, 12, 0, 1, 0 }, { 70, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 85, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 55, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 70, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 45, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 50, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 65, 1, 59, 10, 0, 1, 0, 127, 0, 3, 0 }, { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 65, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 25, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 11, 0, 1, 0, 0, 0, 127, 0, 3, 0 },
    { 70, 13, 0, 1, 0, 0, 0, 127, 0, 3, 0 }, { 135, 14, 0, 1, 0, 0, 0, 14, 0, 3, 0 },
    { 135, 14, 0, 1, 0, 0, 0, 15, 0, 3, 0 }, { 120, 5, 12, 1, 0, 1, 0, 16, 0, 3, 0 },
    { 90, 5, 12, 1, 0, 1, 0, 17, 0, 3, 0 }, { 140, 5, 12, 1, 0, 1, 0, 18, 0, 3, 0 },
    { 85, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 55, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 70, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 45, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 50, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 65, 1, 59, 10, 0, 1, 0, 127, 0, 3, 0 },
    { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 65, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 11, 0, 1, 0, 0, 0, 127, 0, 3, 0 }, { 70, 13, 0, 1, 0, 0, 0, 127, 0, 3, 0 },
    { 135, 14, 0, 1, 0, 0, 0, 14, 0, 3, 0 }, { 135, 14, 0, 1, 0, 0, 0, 15, 0, 3, 0 },
    { 120, 5, 12, 1, 0, 1, 0, 16, 0, 3, 0 }, { 90, 5, 12, 1, 0, 1, 0, 17, 0, 3, 0 },
    { 140, 5, 12, 1, 0, 1, 0, 18, 0, 3, 0 }, { 55, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 70, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 70, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 65, 1, 59, 10, 0, 1, 0, 127, 0, 3, 0 }, { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 65, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 25, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 12, 0, 1, 0, 1, 0, 19, 0, 3, 0 },
    { 105, 52, 0, 1, 0, 1, 0, 20, 0, 3, 0 }, { 90, 5, 0, 1, 0, 1, 0, 21, 0, 3, 0 },
    { 190, 5, 0, 1, 0, 1, 0, 22, 0, 3, 0 }, { 80, 5, 0, 1, 0, 1, 0, 23, 0, 3, 0 },
    { 200, 5, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 420, 53, 0, 1, 0, 1, 0, 24, 7, 3, 0 },
    { 290, 53, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 70, 11, 0, 1, 0, 0, 0, 127, 0, 3, 0 },
    { 70, 13, 0, 1, 0, 0, 0, 127, 0, 3, 0 }, { 119, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 119, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 130, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 120, 1, 0, 1, 0, 1, 1, 127, 0, 0, 0 },
    { 120, 1, 0, 1, 0, 1, 1, 127, 0, 0, 0 }, { 117, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 392, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 272, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 122, 1, 59, 31, 0, 1, 1, 127, 0, 0, 0 }, { 117, 1, 59, 31, 0, 1, 2, 127, 0, 0, 0 },
    { 60, 11, 13, 1, 0, 0, 0, 127, 0, 0, 0 }, { 87, 1, 0, 4, 0, 1, 1, 127, 0, 0, 0 },
    { 87, 1, 0, 4, 0, 1, 1, 127, 0, 0, 0 }, { 139, 1, 0, 3, 0, 1, 1, 127, 2, 0, 0 },
    { 94, 1, 0, 2, 0, 1, 1, 127, 3, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 206, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 206, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 210, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 210, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 46, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 46, 13, 15, 1, 0, 0, 3, 127, 0, 0, 0 }, { 117, 1, 59, 12, 0, 1, 0, 127, 0, 0, 0 },
    { 120, 1, 39, 1, 0, 1, 0, 127, 0, 0, 0 }, { 96, 1, 39, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 96, 1, 39, 1, 0, 1, 0, 127, 0, 0, 0 }, { 117, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 392, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 191, 39, 0, 3, 0, 1, 1, 127, 2, 0, 0 },
    { 191, 39, 0, 3, 0, 1, 1, 127, 2, 0, 0 }, { 191, 40, 0, 7, 0, 1, 1, 127, 0, 0, 0 },
    { 149, 40, 0, 1, 0, 1, 1, 127, 0, 0, 0 }, { 272, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 82, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 100, 34, 0, 1, 0, 0, 1, 127, 0, 0, 0 },
    { 119, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 119, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 }, { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 46, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 46, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 129, 1, 59, 12, 0, 1, 0, 127, 0, 0, 0 }, { 117, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 117, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 96, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 96, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 117, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 392, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 273, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 830, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 119, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 119, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 130, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 160, 11, 13, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 149, 1, 59, 12, 0, 1, 0, 127, 0, 0, 0 }, { 117, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 96, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 117, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 392, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 273, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 830, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 13, 11, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 5, 0, 1, 0, 1, 0, 25, 0, 0, 0 }, { 35, 5, 0, 1, 0, 1, 0, 26, 0, 0, 0 },
    { 35, 5, 0, 1, 0, 1, 0, 27, 0, 0, 0 }, { 70, 6, 0, 1, 0, 1, 0, 28, 0, 0, 0 },
    { 70, 6, 0, 1, 0, 1, 0, 29, 0, 0, 0 }, { 70, 17, 1, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 34, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 70, 18, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 33, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 200, 23, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 200, 24, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 200, 25, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 200, 26, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 200, 27, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 200, 28, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 90, 19, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 100, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 100, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 100, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 100, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 100, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 130, 11, 1, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 130, 11, 1, 1, 0, 0, 0, 127, 0, 0, 0 }, { 130, 11, 13, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 110, 5, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 130, 5, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 115, 5, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 160, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 180, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 130, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 130, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 130, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 130, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 120, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 100, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 90, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 90, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 90, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 130, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 200, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 100, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 140, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 190, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 120, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 190, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 190, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 80, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 130, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 1, 59, 10, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 0, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 0, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 160, 54, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 70, 54, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 180, 5, 0, 1, 0, 1, 0, 30, 0, 0, 0 }, { 100, 5, 0, 1, 0, 1, 0, 31, 0, 0, 0 },
    { 250, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 250, 24, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 250, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 53, 0, 1, 0, 0, 0, 127, 3, 0, 0 },
    { 250, 33, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 17, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 16, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 5, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 5, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 19, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 20, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 23, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 24, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 25, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 65, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 25, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 }, { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 }, { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 70, 1, 59, 8, 0, 1, 0, 127, 0, 0, 0 }, { 75, 11, 13, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 110, 5, 0, 1, 0, 1, 0, 36, 0, 0, 0 }, { 110, 5, 0, 1, 0, 1, 0, 37, 0, 0, 0 },
    { 130, 5, 0, 1, 0, 1, 0, 38, 0, 0, 0 }, { 70, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 120, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 135, 14, 0, 1, 0, 0, 0, 14, 0, 0, 0 }, { 135, 14, 0, 1, 0, 0, 0, 15, 0, 0, 0 },
    { 145, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 155, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 145, 24, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 155, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 145, 26, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 70, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 13, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 37, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 30, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 60, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 90, 5, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 75, 53, 63, 1, 0, 1, 0, 32, 0, 0, 0 }, { 90, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 75, 1, 59, 5, 0, 0, 0, 127, 0, 0, 0 }, { 75, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 75, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 250, 5, 0, 1, 0, 0, 0, 33, 2, 0, 0 },
    { 231, 22, 60, 1, 0, 0, 0, 127, 0, 0, 0 }, { 231, 22, 61, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 231, 22, 61, 1, 0, 0, 0, 127, 0, 0, 0 }, { 75, 1, 59, 5, 0, 0, 0, 127, 0, 0, 0 },
    { 75, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 75, 1, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 250, 5, 0, 1, 0, 0, 0, 34, 0, 0, 0 }, { 231, 22, 60, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 231, 22, 61, 1, 0, 0, 0, 127, 0, 0, 0 }, { 231, 22, 61, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 85, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 70, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 },
    { 40, 1, 0, 1, 0, 1, 0, 127, 0, 3, 0 }, { 65, 1, 59, 10, 0, 1, 0, 127, 0, 3, 0 },
    { 160, 30, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 31, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 160, 23, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 160, 25, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 150, 22, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 70, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 30, 33, 0, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 100, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 120, 33, 0, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 90, 53, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 11, 0, 1, 0, 0, 0, 127, 0, 3, 0 }, { 70, 13, 0, 1, 0, 0, 0, 127, 0, 3, 0 },
    { 80, 5, 12, 1, 0, 1, 0, 35, 0, 3, 0 }, { 100, 1, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 100, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 95, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 25, 6, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 49, 34, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 35, 5, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 65, 0, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 100, 53, 0, 1, 0, 1, 0, 127, 1, 0, 0 }, { 85, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 65, 7, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 85, 53, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 85, 0, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 119, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 119, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 130, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 }, { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 46, 11, 13, 1, 0, 0, 0, 127, 0, 0, 0 }, { 140, 1, 59, 3, 0, 1, 1, 127, 0, 0, 0 },
    { 117, 1, 59, 3, 0, 1, 2, 127, 0, 0, 0 }, { 41, 1, 0, 1, 0, 1, 1, 127, 0, 0, 0 },
    { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 119, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 119, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 }, { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 46, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 46, 13, 15, 1, 0, 0, 3, 127, 0, 0, 0 },
    { 117, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 392, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 95, 39, 1, 5, 0, 1, 1, 127, 0, 0, 0 }, { 126, 53, 0, 1, 0, 1, 1, 127, 14, 0, 0 },
    { 106, 53, 0, 1, 0, 1, 1, 127, 0, 0, 0 }, { 181, 53, 0, 1, 0, 1, 1, 127, 4, 0, 0 },
    { 117, 1, 59, 1, 0, 1, 2, 127, 0, 0, 0 }, { 272, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 82, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 119, 23, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 149, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 119, 24, 0, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 }, { 130, 25, 22, 1, 0, 1, 3, 127, 0, 0, 0 },
    { 130, 26, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 130, 27, 0, 1, 0, 1, 3, 127, 0, 0, 0 }, { 130, 53, 0, 1, 0, 1, 3, 127, 2, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 }, { 162, 32, 0, 1, 0, 1, 3, 127, 15, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 177, 33, 61, 1, 1, 0, 3, 127, 0, 0, 0 },
    { 177, 33, 60, 1, 0, 0, 3, 127, 0, 0, 0 }, { 46, 11, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 46, 13, 15, 1, 0, 0, 3, 127, 0, 0, 0 }, { 120, 1, 39, 1, 0, 1, 1, 127, 0, 0, 0 },
    { 96, 1, 39, 1, 0, 1, 1, 127, 0, 0, 0 }, { 117, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 392, 2, 8, 1, 0, 0, 0, 127, 0, 0, 0 }, { 113, 39, 1, 6, 0, 1, 1, 127, 2, 0, 0 },
    { 117, 1, 59, 6, 0, 1, 2, 127, 0, 0, 0 }, { 272, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 82, 2, 8, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 150, 36, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 246, 38, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 223, 14, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 286, 34, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 286, 54, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 142, 42, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 239, 41, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 80, 13, 11, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 217, 35, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 231, 36, 0, 1, 0, 1, 0, 127, 0, 0, 0 },
    { 165, 38, 0, 1, 0, 1, 0, 127, 0, 0, 0 }, { 150, 21, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 70, 17, 0, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 1, 59, 1, 0, 0, 0, 127, 0, 0, 0 },
    { 333, 1, 13, 1, 0, 0, 0, 127, 0, 0, 0 }, { 70, 0, 0, 1, 0, 0, 0, 127, 0, 0, 0 },
};

/* First animation and number of animations for each baddy type. */
u16 gSquadsAnimSets[54 * 2] = {
    158, 1, 0, 38, 168, 24, 213, 27, 409, 10, 0, 37, 132, 26, 38, 17, 158, 1, 158, 1,
    158, 1, 158, 1, 0, 0, 0, 37, 78, 29, 107, 25, 419, 18, 437, 23, 460, 18, 0, 0,
    192, 21, 263, 28, 0, 37, 478, 9, 487, 20, 291, 30, 321, 33, 354, 29, 321, 33, 354, 29,
    383, 26, 55, 23, 507, 21, 528, 7, 535, 7, 213, 27, 542, 19, 561, 12, 159, 2, 161, 2,
    158, 1, 158, 1, 158, 1, 163, 5, 573, 19, 592, 29, 621, 28, 321, 33, 321, 33, 649, 11,
    660, 2, 321, 33, 240, 23, 662, 1,
};

SquadUpdate gSquadsUpdates[54] = {
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBSlugBoss,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBGalaxianCorkScrew,
    NULL,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    NULL,
    rl_BTSBBlackAnt,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBSpider,
    rl_BTSBWaterBoss,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBDragonfly,
    rl_BTSBStandardFire,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    rl_BTSBStandardFire,
    rl_BTSBSpannerHand,
    rl_BTSBGunTurret,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBFatBob,
    rl_BTSBFloater,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    squaddieCheckFallbackTargetSight,
    NULL,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    rl_BTSBStandardFire,
    NULL,
};

SquadRegionPoint *gSquadsRegionStorage = NULL;
SquadRegion *gSquadsRegions = NULL;
u8 gSquadsSightDisabled = 4;
s32 gSquadsAnimOverride = -1;
SoundMask *gSquadsShotSounds[4] = { NULL, NULL, NULL, NULL };
s8 gSquadsShotPlayed[4] = { 0, 0, 0, 0 };
s32 gSquadsTickParity = 0;

const char *gSquadsDispositionNames[4] = {
    D_overlay_3_00000000_1EEECF0,
    D_overlay_3_0000000C_1EEECFC,
    D_overlay_3_00000014_1EEED04,
    D_overlay_3_00000020_1EEED10,
};

extern SquadMissionMover gSquadsMissionMovers[26];
extern SquadMissionFacer gSquadsMissionFacers[26];
extern SquadBehaviourHandler gSquadsBehaviourHandlers[35];
extern u8 gSquadsChildBits[];

void rl_squadsGetChildPolyPosition(s32 index, f32 *x, f32 *y, f32 *z);
s16 rl_GetThrowElevation(f32, f32, f32, f32, f32, f32, f32, f32, s32);
void objRegisterDependancy(Object *, Object *);
void hitInitObjectHit(Object *, s32, s32, s32, s16, s16, s16, f32, f32, f32, f32, u16);

#define PLAY_SHOT(e, sound) amSndPlayXYZ(sound, (e).base.x, (e).base.y, (e).base.z, 4, NULL)
#define SETUP(e) objSetupObject((LevelObjectEntryCommon *) (e), 1)

/* PAL scales the launch speed and gravity for the 50 Hz update. */
#ifdef VERSION_pal
#define SQUAD_THROW_GRAVITY (-0.12f * 1.2f)
#define SQUAD_BOMB_GRAVITY (-0.06f * 1.2f)
#else
#define SQUAD_THROW_GRAVITY -0.12f
#define SQUAD_BOMB_GRAVITY -0.06f
#endif

void squadsFireWeapon(s32 child, s32 weapon, s16 offset) {
    SquadSpawn *entry;
    Object *obj;
    s16 spread = gCurrentSquadron->spread * 16;
    s16 yaw;
    s16 pitch;
    f32 x, y, z;
    f32 dx, dy, dz;
    s32 group;
    u16 sound;
    f32 tx, ty, tz;
    f32 speed;
    f32 range;
    f32 lead;
    u8 *bits = NULL;
    SquadShot shot;
    SquadFlash flash;
    SquadThrownExtra grenade;
    Object *held;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 grenadeGravity = SQUAD_THROW_GRAVITY;
#else
#define grenadeGravity SQUAD_THROW_GRAVITY
#endif
    u8 *data;
    SquadSpawn link;
    Object **slot;
    Object **linked;
    u8 *state;
    SquadBlast blast;
    SquadThrown bomb;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 bombGravity = SQUAD_BOMB_GRAVITY;
#else
#define bombGravity SQUAD_BOMB_GRAVITY
#endif
    SquadBeam beam;
    SquadHoming missile;
    SquadDirect dart;
    SquadDirect bolt;
    SquadThrownExtra mine;
    Object *projectile;
    u8 *projectileData;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 mineGravity = SQUAD_THROW_GRAVITY;
#else
#define mineGravity SQUAD_THROW_GRAVITY
#endif
    SquadThrownExtra shell;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 shellGravity = SQUAD_THROW_GRAVITY;
#else
#define shellGravity SQUAD_THROW_GRAVITY
#endif

    if (gSquadsObjectC4 == NULL) {
        return;
    }
    if (gCurrentSquadron->objectId == 0x8D && gSquadsObjectC4->behaviorId == 0x18) {
        tx = *(f32 *) ((u8 *) gSquadsObjectC4->racer + 0x68);
        ty = *(f32 *) ((u8 *) gSquadsObjectC4->racer + 0x6C);
        tz = *(f32 *) ((u8 *) gSquadsObjectC4->racer + 0x70);
    } else {
        tx = *(f32 *) &gSquadsObjectC4->unk4C->pad18[0];
        ty = *(f32 *) &gSquadsObjectC4->unk4C->pad18[4];
        tz = *(f32 *) &gSquadsObjectC4->unk4C->pad18[8];
    }
    if (gCurrentSquadron->objectId == 0x67) {
        bits = gSquadsChildBits;
    }
    if (bits != NULL && ((1 << bits[child]) & gCurrentSquaddie->disabled)) {
        return;
    }
    rl_squadsGetChildPolyPosition(child, &x, &y, &z);
    range = GetRange(x, y, z, tx, ty, tz);
    switch (weapon) {
        case 0:
            speed = 35.0f;
            break;
        case 13:
            speed = 70.0f;
            break;
        case 1:
            speed = range / 60.0f;
            if (speed < 4.0f) {
                speed = 4.0f;
            }
            if (speed > 12.0f) {
                speed = 12.0f;
            }
            break;
        case 6:
            speed = range / 90.0f;
            if (speed < 3.0f) {
                speed = 3.0f;
            }
            if (speed > 5.0f) {
                speed = 5.0f;
            }
            break;
        case 12:
            speed = 10.0f;
            break;
        case 14:
            speed = 60.0f;
            break;
        case 15:
            speed = 40.0f;
            break;
        case 16:
            speed = range / 60.0f;
            if (speed < 9.0f) {
                speed = 9.0f;
            }
            if (speed > 12.0f) {
                speed = 12.0f;
            }
            break;
        case 17:
            speed = range / 60.0f;
            if (speed < 9.0f) {
                speed = 9.0f;
            }
            if (speed > 12.0f) {
                speed = 12.0f;
            }
            break;
        default:
            speed = 0.0f;
            break;
    }
    if (speed != 0.0f) {
        lead = range / (speed * gSquadsSpeedScale);
        tx += lead * gSquadsObjectC4->segment.unk1C;
        ty += lead * gSquadsObjectC4->segment.unk20;
        tz += lead * gSquadsObjectC4->segment.unk24;
    }
    dx = tx - x;
    dy = ty - y + offset;
    dz = tz - z;
    yaw = Arctanf(dx, dz) + 0x8000;
    yaw += mathRnd(-spread, spread);
    pitch = mathRnd(-spread >> 1, spread >> 1);
    switch (weapon) {
        case 0:
        case 13: {
            entry = &shot.base;
            shot.base.objectID = 0x50;
            shot.base.size = sizeof(shot);
            shot.base.flags = 0;
            shot.base.x = x;
            shot.base.y = y;
            shot.base.z = z;
            shot.yaw = yaw;
            shot.pitch = Arctanf(dy, sqrtf(dx * dx + dz * dz)) + pitch;
            shot.speed = speed;
            shot.damage = gCurrentSquadron->damage + 1;
            shot.lifetime = 60;
            shot.unk10 = 0;
            shot.unk11 = 0;
            shot.unk1C = 0;
            shot.unk20 = 0;
            shot.owner = gSquadsObjectAC;
            shot.unk12 = 100;
            shot.unk13 = -1;
            switch (gCurrentSquadron->objectId) {
                case 0x29: case 0x2A: case 0x83: case 0x8D: case 0xBE: case 0xDF: case 0xF2:
                case 0x153: case 0x166: case 0x2CE:
                    sound = 0xC4;
                    group = 0;
                    break;
                case 0x2D: case 0x12F: case 0x150: case 0x151: case 0x152: case 0x1E5:
                    sound = 0xC5;
                    group = 1;
                    break;
                case 0x99: case 0x9C: case 0xBD: case 0xEE: case 0xEF: case 0xF5: case 0xF6:
                case 0x122: case 0x269:
                    sound = 0x115;
                    group = 2;
                    break;
                case 0x54: case 0x5F: case 0x6D: case 0x8C:
                    sound = 0x1D7;
                    group = 2;
                    break;
                default:
                    sound = 12;
                    group = 3;
                    break;
            }
            if (!gSquadsShotPlayed[group]) {
                if (gSquadsShotSounds[group] != NULL) {
                    amSndStopXYZ(gSquadsShotSounds[group]);
                }
                amSndPlayXYZ(sound, shot.base.x, shot.base.y, shot.base.z, 4, &gSquadsShotSounds[group]);
                gSquadsShotPlayed[group] = 1;
            }
            if (gCurrentSquaddie->flash == NULL) {
                flash.base.objectID = 0xAC;
                flash.base.x = 0;
                flash.base.y = 0;
                flash.base.z = 0;
                flash.base.size = sizeof(flash);
                flash.unkB = 0;
                flash.index = child;
                gCurrentSquaddie->flash = SETUP(&flash);
                gCurrentSquaddie->flash->unk88 = (s32) gSquadsObjectAC;
                gCurrentSquaddie->flash->segment.unk3C = 0;
                gCurrentSquaddie->flash->segment.trans.x_position = gSquadsObjectAC->segment.trans.x_position;
                gCurrentSquaddie->flash->segment.trans.y_position = gSquadsObjectAC->segment.trans.y_position;
                gCurrentSquaddie->flash->segment.trans.z_position = gSquadsObjectAC->segment.trans.z_position;
                *(s16 *) &gCurrentSquaddie->flash->segment.pad2C[2] = *(s16 *) &gSquadsObjectAC->segment.pad2C[2];
            }
            break;
        }
        case 18: {
            if (rl_FreeRAM < 0xC000) {
                return;
            }
            entry = &grenade.info.base;
            grenade.info.base.objectID = 0x72;
            grenade.info.base.size = sizeof(grenade);
            grenade.info.base.flags = 0;
            grenade.info.base.x = x;
            grenade.info.base.y = y;
            grenade.info.base.z = z;
            grenade.info.yaw = 0;
            grenade.info.pitch = 0;
            grenade.info.speed = 0.0f;
            grenade.info.damage = gCurrentSquadron->damage + 10;
            grenade.info.lifetime = 30;
            grenade.info.owner = gSquadsObjectAC;
            grenade.mode = 1;
            grenade.index = child;
            break;
        }
        case 1: {
            held = gCurrentSquaddie->projectile;
            if (held != NULL) {
#ifdef VERSION_pal
                speed *= 1.2f;
#endif
                data = (u8 *) held->racer;
                data[0xD] = 0;
                held->segment.unk1C = 0.0f;
                held->segment.unk20 = 0.0f;
                held->segment.unk24 = -speed;
                held->segment.trans.rotation.x = yaw;
                held->segment.trans.rotation.y = rl_GetThrowElevation(x, y, z, tx, ty, tz, speed, grenadeGravity, 0);
                held->segment.trans.rotation.z = mathRnd(0, 0xFFFF);
                mathOneFloatPY(&held->segment.trans.rotation, (Vec3f *) &held->segment.unk1C);
                amSndPlayXYZ(0x2F, held->segment.trans.x_position, held->segment.trans.y_position, held->segment.trans.z_position, 4, NULL);
            }
            return;
        }
        case 2: {
            slot = &gCurrentSquaddie->projectile;
            gSquadsObjectAC->unk84 |= child + 4;
            link.objectID = 0x15;
            link.size = sizeof(link);
            link.x = x;
            link.flags = 0;
            link.y = y;
            link.z = z;
            obj = SETUP(&link);
            if (obj != NULL) {
                obj->segment.unk3C = 0;
                obj->segment.trans.flags |= 0x400;
                *(Object **) obj->racer = gSquadsObjectAC;
                if (*slot != NULL) {
                    objFreeObject(*slot);
                }
                *slot = obj;
                hitInitObjectHit(obj, 4, 1, 4, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 0x11);
            }
            return;
        }
        case 3: {
            linked = &gCurrentSquaddie->projectile;
            if (*linked != NULL) {
                objFreeObject(*linked);
                *linked = NULL;
            }
            gSquadsObjectAC->unk84 &= ~(child + 4);
            return;
        }
        case 5: {
            state = (u8 *) gCurrentSquaddie->projectile;
            if (*state == 0) {
                return;
            }
        }
        // Fall through.
        case 4: {
            entry = &blast.base;
            blast.base.objectID = 0x38;
            blast.base.size = sizeof(blast);
            blast.base.flags = 0;
            blast.base.x = x;
            blast.base.y = y;
            blast.base.z = z;
            blast.owner = gSquadsObjectAC;
            PLAY_SHOT(blast, 0x20F);
            break;
        }
        case 6: {
#ifdef VERSION_pal
            speed *= 1.2f;
#endif
            entry = &bomb.base;
            bomb.base.objectID = 0xE2;
            bomb.base.size = sizeof(bomb);
            bomb.base.flags = 0;
            bomb.base.x = x;
            bomb.base.y = y;
            bomb.base.z = z;
            bomb.yaw = yaw;
            bomb.pitch = rl_GetThrowElevation(x, y, z, tx, ty, tz, speed, bombGravity, 0);
            bomb.speed = speed;
            bomb.damage = gCurrentSquadron->damage + 1;
            bomb.lifetime = 30;
            bomb.owner = gSquadsObjectAC;
            PLAY_SHOT(bomb, 0x2F);
            break;
        }
        case 10: {
            if (rl_FreeRAM < 0xC000 || gCurrentSquaddie->effect != NULL) {
                return;
            }
            beam.base.objectID = 0xF4;
            beam.base.size = sizeof(beam);
            beam.base.x = x;
            beam.base.y = y;
            beam.base.z = z;
            beam.target.x = tx;
            beam.target.y = ty;
            beam.target.z = tz;
            beam.damage = gCurrentSquadron->damage + 1;
            beam.unk20 = 0;
            beam.unk24 = 0;
            beam.owner = gSquadsObjectAC;
            obj = SETUP(&beam);
            if (obj != NULL) {
                obj->segment.unk3C = 0;
                gCurrentSquaddie->effect = obj;
            }
            return;
        }
        case 12: {
            if (rl_FreeRAM < 0xC000) {
                return;
            }
            entry = &missile.base;
            missile.base.objectID = 0xA4;
            missile.base.size = sizeof(missile);
            missile.base.flags = 0;
            missile.base.x = x;
            missile.base.y = y;
            missile.base.z = z;
            missile.damage = gCurrentSquadron->damage + 1;
            missile.lifetime = 100;
            missile.speed = speed;
            missile.owner = gSquadsObjectAC;
            missile.target = gSquadsObjectC4;
            missile.yaw = gSquadsObjectAC->segment.trans.rotation.x;
            missile.pitch = 0;
            missile.unk24 = 1;
            missile.unk25 = 0xFF;
            missile.unk26 = 1;
            // The retail code reads the owner yaw a second time here.
            missile.yaw = gSquadsObjectAC->segment.trans.rotation.x;
            PLAY_SHOT(missile, 0x95);
            break;
        }
        case 14: {
            if (rl_FreeRAM < 0xC000) {
                return;
            }
            entry = &dart.base;
            dart.base.objectID = 0x233;
            dart.base.size = sizeof(dart);
            dart.base.flags = 0;
            dart.base.x = x;
            dart.base.y = y;
            dart.base.z = z;
            dart.dx = (tx - x) / 10;
            dart.dy = (ty - y) / 10;
            dart.dz = (tz - z) / 10;
            dart.damage = gCurrentSquadron->damage + 1;
            dart.lifetime = 100;
            dart.owner = gSquadsObjectAC;
            PLAY_SHOT(dart, 0x95);
            squadScaleUpShortShotVector(&dart.dx, &dart.dy, &dart.dz, 60.0f);
            break;
        }
        case 15: {
            if (rl_FreeRAM < 0xC000) {
                return;
            }
            entry = &bolt.base;
            bolt.base.objectID = 0x234;
            bolt.base.size = sizeof(bolt);
            bolt.base.flags = 0;
            bolt.base.x = x;
            bolt.base.y = y;
            bolt.base.z = z;
            bolt.dx = (tx - x) / 10;
            bolt.dy = (ty - y) / 10;
            bolt.dz = (tz - z) / 10;
            bolt.damage = gCurrentSquadron->damage + 1;
            bolt.lifetime = 100;
            bolt.owner = gSquadsObjectAC;
            PLAY_SHOT(bolt, 0x95);
            squadScaleUpShortShotVector(&bolt.dx, &bolt.dy, &bolt.dz, 40.0f);
            break;
        }
        case 19: {
            if (rl_FreeRAM < 0xC000) {
                return;
            }
            entry = &mine.info.base;
            mine.info.base.objectID = 0x235;
            mine.info.base.size = sizeof(mine);
            mine.info.base.flags = 0;
            mine.info.base.x = x;
            mine.info.base.y = y;
            mine.info.base.z = z;
            mine.info.yaw = 0;
            mine.info.pitch = 0;
            mine.info.speed = 0.0f;
            mine.info.damage = gCurrentSquadron->damage + 10;
            mine.info.lifetime = 30;
            mine.info.owner = gSquadsObjectAC;
            mine.mode = child;
            break;
        }
        case 16: {
            projectile = gCurrentSquaddie->projectile;
            if (projectile != NULL) {
#ifdef VERSION_pal
                speed *= 1.2f;
#endif
                projectileData = (u8 *) projectile->racer;
                projectileData[0xC] = 0;
                projectile->segment.unk1C = 0.0f;
                projectile->segment.unk20 = 0.0f;
                projectile->segment.unk24 = -speed;
                projectile->segment.trans.rotation.x = yaw;
                projectile->segment.trans.rotation.y = rl_GetThrowElevation(x, y, z, tx, ty, tz, speed, mineGravity, 0);
                projectile->segment.trans.rotation.z = mathRnd(0, 0xFFFF);
                mathOneFloatPY(&projectile->segment.trans.rotation, (Vec3f *) &projectile->segment.unk1C);
                amSndPlayXYZ(0x2F, projectile->segment.trans.x_position, projectile->segment.trans.y_position, projectile->segment.trans.z_position, 4, NULL);
            }
            return;
        }
        case 17: {
            if (rl_FreeRAM < 0xC000) {
                return;
            }
#ifdef VERSION_pal
            speed *= 1.2f;
#endif
            if (weapon == 16) shell.info.base.objectID = 0x235;
            else shell.info.base.objectID = 0x236;
            shell.info.base.size = sizeof(shell);
            shell.info.base.flags = 0;
            shell.info.base.x = x;
            shell.info.base.y = y;
            shell.info.base.z = z;
            shell.info.damage = gCurrentSquadron->damage + 1;
            shell.info.lifetime = 30;
            shell.info.yaw = yaw;
            shell.info.pitch = rl_GetThrowElevation(x, y, z, tx, ty + 20.0f, tz, speed, shellGravity, 0);
            shell.info.speed = speed;
            shell.info.owner = gSquadsObjectAC;
            shell.mode = child;
            PLAY_SHOT(shell.info, 0x2F);
            obj = SETUP(&shell);
            if (obj != NULL) {
                obj->segment.unk3C = 0;
                {
                    u8 *shellData = (u8 *) obj->racer;
                    shellData[0xC] = 0;
                }
                obj->segment.unk1C = 0.0f;
                obj->segment.unk20 = 0.0f;
                obj->segment.unk24 = -speed;
                obj->segment.trans.rotation.x = yaw;
                obj->segment.trans.rotation.y = rl_GetThrowElevation(x, y, z, tx, ty, tz, speed, shellGravity, 0);
                obj->segment.trans.rotation.z = mathRnd(0, 0xFFFF);
                mathOneFloatPY(&obj->segment.trans.rotation, (Vec3f *) &obj->segment.unk1C);
            }
            return;
        }
    }
    obj = SETUP(entry);
    if (obj != NULL) {
        obj->segment.unk3C = 0;
        if (obj->behaviorId == 0x9B || obj->behaviorId == 0xA1) {
            gCurrentSquaddie->projectile = obj;
            objRegisterDependancy(obj, gSquadsObjectAC);
        }
    }
}

#if !defined(VERSION_pal) && !defined(VERSION_jpn)
#undef grenadeGravity
#undef bombGravity
#undef mineGravity
#undef shellGravity
#endif

void rl_doorUnlock(s32, u16);
void rl_mmFree(void *);
void rl_amSndUnlinkHandleXYZ(SoundMask *);

void squaddieFireQueuedWeapons(void) {
    SquadAnimData *anim = rl_GetAnimData(gSquadsObjectAC);
    s16 offset = 0;
    s32 i;
    s32 slot;
    SquadWeaponSet *set;

    if (!gCurrentSquaddie->raised && (gCurrentSquadron->flags & 0x80)) {
        offset = 40;
        gCurrentSquaddie->raised = 1;
    }
    i = 4;
    if (anim->weaponIndex != 0x7F) {
        set = &gSquadsData[anim->weaponIndex];
        while (i--) {
            switch (i) {
                case 0:
                    slot = gCurrentSquaddie->slot0;
                    break;
                case 1:
                    slot = gCurrentSquaddie->slot1;
                    break;
                case 2:
                    slot = gCurrentSquaddie->slot2;
                    break;
                case 3:
                    slot = gCurrentSquaddie->slot3;
                    break;
            }
            if (slot != 7) {
                rl_squadsFireWeapon(set->child[slot], set->weapon[slot], offset);
            }
        }
    }
}

void squadFinishAndUnlockDoor(FormationSquadron *squadron, s32 flags) {
    squadron->state = 7;
    if (squadron->door && !(squadron->flags & 8)) {
        rl_doorUnlock(squadron->door, flags);
        squadron->flags |= 8;
    }
}

void TidyLinkedList(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    Object *leader;
    Object *current;
    Object *squad;
    s32 i;
    FormationSquaddie *member;
    FormationSquadron *squadron;

    if (!squaddie->detached) {
        squad = squaddie->squad;
        if (squad == NULL) {
            return;
        }
        squadron = (FormationSquadron *) squad->racer;
        --squadron->count;
        if (squadron->count == 0 && squadron->unk63 == squadron->columns) {
            if ((squadron->flags & 4) || squadron->state == 9) {
                squadron->state = 5;
                squadron->timer = 60;
                squadron->unk63 = 0;
            } else {
                squadFinishAndUnlockDoor(squadron, 0x10);
            }
        }
        if (squadron->flags & 1) {
            leader = squadGetLastMember(squad);
            ((FormationSquaddie *) leader->racer)->index = ((FormationSquaddie *) obj->racer)->index;
        }
        current = squadron->leader;
        if (current == obj) {
            squadron->leader = ((FormationSquaddie *) current->racer)->next;
        } else {
            i = squadron->count;
            while (i--) {
                member = (FormationSquaddie *) current->racer;
                current = member->next;
                if (current == obj) {
                    squaddie = (FormationSquaddie *) current->racer;
                    member->next = squaddie->next;
                    break;
                }
            }
        }
    }
}

void RemoveSquaddie(Object *obj) {
    s32 first;
    s32 end;
    s32 i;
    Object **objects = rl_objGetObjList(&first, &end);
    s32 count;
    Object **squads = rl_squadsGetSquadronList(&count);
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    Object *squad = squaddie->squad;
    FormationSquadron *squadron;
    Object *current;
    FormationSquaddie *other;

    squaddie->removed = 1;
    if (squad != NULL) {
        squadron = (FormationSquadron *) squad->racer;
        if (squadron->count == 1 && squadron->unk63 == squadron->columns) {
            if (squadron->path != 0xFF) {
                rl_mmFree(rl_PathLists[squadron->path]);
                rl_PathLists[squadron->path] = NULL;
            }
            squadron->path = 0xFF;
        }
    }
    if (squaddie->sound != NULL) {
        rl_amSndUnlinkHandleXYZ(squaddie->sound);
    }
    for (i = first; i < end; i++) {
        current = objects[i];
        if (current->behaviorId == 0x18) {
            other = (FormationSquaddie *) current->racer;
            if (obj == other->targetObj) {
                other->targetObj = NULL;
            }
        }
    }
    i = count;
    while (i--) {
        squad = squads[i];
        squadron = (FormationSquadron *) squad->racer;
        if (obj == squadron->target) {
            squadron->target = NULL;
            squadron->unk33 = 0;
            current = squadron->leader;
            while (current != NULL) {
                squaddie = (FormationSquaddie *) current->racer;
                squaddie->tracking = 0;
                current = squaddie->next;
            }
        }
    }
    objFreeObject(obj);
}

void rl_hitGetInelasticVelocity(Object *, Object *, f32 *, f32 *, f32 *);
void rl_bloodSpurtAdd(f32, f32, f32, f32, f32, f32, s32, s32, f32);

void squaddieBurstIntoPieces(Object *obj) {
    FormationSquaddie *state = (FormationSquaddie *) obj->racer;
    s32 alpha;
    s32 i;
    SquadPiece *part;
    u16 mask;

    SquadDebris debris;
    Object *piece;
    f32 vx, vy, vz;
    rl_hitGetInelasticVelocity(obj, (Object *) obj->unk4C->unk3C, &vx, &vy, &vz);
    if (state->unk55 == 0) {
        f32 *opacity = *(f32 **) &obj->pad4C[4];
        if (opacity != NULL) {
            alpha = *opacity * 255.0f;
        } else {
            alpha = 255;
        }
        i = 32;
        while (i--) {
            rl_bloodSpurtAdd(mathRnd(-20, 20) + obj->segment.trans.x_position,
                             mathRnd(-20, 20) + obj->segment.trans.y_position,
                             mathRnd(-20, 20) + obj->segment.trans.z_position,
                             mathRnd(-500, 500) * 0.01f, mathRnd(0, 500) * 0.01f,
                             mathRnd(-500, 500) * 0.01f, alpha, ((u8 *) obj->segment.header)[0x2F], 1.0f);
        }
        for (i = 0; i < gSquadsPieces->count; i++) {
            part = &gSquadsPieces->parts[i];
            mask = 1 << part->bit;
            if (!(state->disabled & mask)) {
                state->disabled |= mask;
                if (rl_FreeRAM > 0xC000) {
                    debris.base.objectID = 0x89;
                    debris.base.size = sizeof(debris);
                    debris.base.flags = 0;
                    debris.base.x = 0;
                    debris.base.y = 0;
                    debris.base.z = 0;
                    debris.unk10 = part->unk4;
                    debris.unk11 = part->unk5;
                    debris.owner = gSquadsObjectAC;
                    debris.unk12 = part->unk2;
                    piece = SETUP(&debris);
                    if (piece != NULL) {
                        piece->segment.unk1C += vx;
                        piece->segment.unk20 += vy;
                        piece->segment.unk24 += vz;
                    }
                }
            }
        }
    }
}

#undef SETUP
#undef PLAY_SHOT

typedef struct {
    u8 command;
    u8 squad;
    u8 unk2;
    u8 radius;
    u8 height;
    u8 unk5[3];
    u8 arg0, arg1, arg2;
} SquadPoint;

void rl_objCreateBonusItem(f32, f32, f32, u8);
void rl_explosionStart(s16, s16, s16, s16, s32, Object *);
void rl_RemoveSquaddie(Object *);
f32 rl_GetSmoothAcceleration(s32, f32, f32);

void squadsKillSquaddie(Object *obj) {
    if (gCurrentSquadron->count == 1 && gCurrentSquadron->unk63 == gCurrentSquadron->columns) {
        rl_objCreateBonusItem(obj->segment.trans.x_position, obj->segment.trans.y_position + 10.0f,
                              obj->segment.trans.z_position, gCurrentSquadron->bonus);
    }
    if (gCurrentSquadron->objectId == 0x2CE) {
        rl_explosionStart(16, *(f32 *) &gSquadsObjectAC->unk4C->pad18[0], *(f32 *) &gSquadsObjectAC->unk4C->pad18[4],
                          *(f32 *) &gSquadsObjectAC->unk4C->pad18[8], 100, NULL);
    }
    rl_RemoveSquaddie(obj);
}

void AIPointControl(Object *obj, s32 updateRate) {
    SquadPoint *point = (SquadPoint *) obj->racer;
    s32 count;
    Object **squads = rl_squadsGetSquadronList(&count);
    Object *squad;
    FormationSquadron *squadron;
    Object *member;
    FormationSquaddie *squaddie;
    f32 range, height;

    while (count--) {
        squad = squads[count];
        squadron = (FormationSquadron *) squad->racer;
        if (point->squad == 0xFF || point->squad == squadron->id) {
            switch (point->command) {
                case 3:
                    member = squadron->leader;
                    while (member != NULL) {
                        squaddie = (FormationSquaddie *) member->racer;
                        range = rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position,
                                              member->segment.trans.x_position, member->segment.trans.z_position);
                        height = obj->segment.trans.y_position - member->segment.trans.y_position;
                        if (height < 0.0f) {
                            height = -height;
                        }
                        if (range < point->radius * 8 && height < point->height * 4) {
                            if (rl_squadsPrepareToProcessSquaddie(member)) {
                                if (!gCurrentSquaddie->b0_26 &&
                                    (gCurrentSquaddie->mission != 13 ||
                                     gCurrentSquaddie->target.x != obj->segment.trans.x_position ||
                                     gCurrentSquaddie->target.y != obj->segment.trans.y_position ||
                                     gCurrentSquaddie->target.z != obj->segment.trans.z_position)) {
                                    if (rl_TryToSetMission(11, 13, 0, 0, 0)) {
                                        gCurrentSquaddie->target.x = obj->segment.trans.x_position;
                                        gCurrentSquaddie->target.y = obj->segment.trans.y_position;
                                        gCurrentSquaddie->target.z = obj->segment.trans.z_position;
                                    }
                                }
                            }
                        }
                        member = squaddie->next;
                    }
                    break;
                case 4:
                    member = squadron->leader;
                    while (member != NULL) {
                        squaddie = (FormationSquaddie *) member->racer;
                        range = rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position,
                                              member->segment.trans.x_position, member->segment.trans.z_position);
                        height = obj->segment.trans.y_position - member->segment.trans.y_position;
                        if (height < 0.0f) {
                            height = -height;
                        }
                        if (range < point->radius * 8 && height < point->height * 4) {
                            if (rl_squadsPrepareToProcessSquaddie(member)) {
                                if (gCurrentSquaddie->mission != 19) {
                                    rl_TryToSetMission(2, 19, point->arg0, point->arg1, point->arg2);
                                }
                            }
                        }
                        member = squaddie->next;
                    }
                    break;
                case 2:
                    member = squadron->leader;
                    while (member != NULL) {
                        squaddie = (FormationSquaddie *) member->racer;
                        range = rl_GetRange2D(obj->segment.trans.x_position, obj->segment.trans.z_position,
                                              member->segment.trans.x_position, member->segment.trans.z_position);
                        height = obj->segment.trans.y_position - member->segment.trans.y_position;
                        if (height < 0.0f) {
                            height = -height;
                        }
                        if (range < point->radius * 8 && height < point->height * 4) {
                            if (rl_squadsPrepareToProcessSquaddie(member)) {
                                rl_RemoveSquaddie(member);
                            }
                        }
                        member = squaddie->next;
                    }
                    break;
            }
        }
    }
}

void squaddieTurnToYawLimited(void) {
    s16 delta = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x, gSquadsTargetYaw);
    if (delta < -1000) {
        delta = -1000;
    } else if (delta > 1000) {
        delta = 1000;
    }
    gSquadsObjectAC->segment.trans.rotation.x += delta;
}

void squaddieTurnToYawSmoothly(void) {
    s16 delta = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x, gSquadsTargetYaw);
    s32 threshold;
    s16 total = 0;
    s16 endSpeed = 0;
    s16 step = gSquadsPieces->turnStep;

    if (rl_GetAnimData(gSquadsObjectAC)->b4_1 && gSquadsSpeedDelta == 0.0f) {
        gCurrentSquaddie->turnSpeed = 0;
        gSquadsTargetYaw = gSquadsObjectAC->segment.trans.rotation.x;
        return;
    }
    if (delta >= 0) {
        do {
            endSpeed += step;
            total += endSpeed;
        } while (total + endSpeed < delta);
    } else {
        do {
            endSpeed -= step;
            total += endSpeed;
        } while (total + endSpeed > delta);
    }
    if (delta <= step && delta >= -step && gCurrentSquaddie->turnSpeed <= step && gCurrentSquaddie->turnSpeed >= -step &&
        ((delta >= 0 && gCurrentSquaddie->turnSpeed >= 0) || (delta <= 0 && gCurrentSquaddie->turnSpeed <= 0))) {
        gCurrentSquaddie->turnSpeed = gSquadsTargetYaw - gSquadsObjectAC->segment.trans.rotation.x;
    } else {
        threshold = endSpeed - step;
        if (gCurrentSquaddie->turnSpeed + step <= threshold) {
            gCurrentSquaddie->turnSpeed += step;
        } else if (gCurrentSquaddie->turnSpeed - step < endSpeed) {
            gCurrentSquaddie->turnSpeed = threshold;
        } else {
            gCurrentSquaddie->turnSpeed -= step;
        }
    }
    if (gCurrentSquaddie->turnSpeed == 0) {
        if (delta > step) {
            gCurrentSquaddie->turnSpeed = step;
        } else if (delta < -step) {
            gCurrentSquaddie->turnSpeed = -step;
        }
    }
    gSquadsObjectAC->segment.trans.rotation.x += gCurrentSquaddie->turnSpeed;
}

void squaddieSetDistanceAcceleration(void) {
    f32 acceleration;
    f32 limit;
    if (gCurrentSquaddie->state == 20) {
        gSquadsAcceleration = 0.0f;
        return;
    }
    acceleration = gSquadsSpeedDelta * gSquadsSpeedDelta * 0.0001f;
    limit = gCurrentSquadron->acceleration * 0.1f;
    if (limit < acceleration) {
        gSquadsAcceleration = limit;
    } else {
        gSquadsAcceleration = acceleration;
    }
    if (gCurrentSquaddie->b2_4) {
        gSquadsAcceleration *= 2.0f;
    } else if (gCurrentSquaddie->b1_1 || gCurrentSquaddie->b0_30) {
        gSquadsAcceleration *= 5.0f;
    }
}

void squaddieSetSmoothAcceleration(void) {
    gSquadsAcceleration = rl_GetSmoothAcceleration(gSquadsSpeedDelta * 10.0f, gCurrentSquaddie->speed * 10.0f,
                                                  gCurrentSquadron->acceleration) * 0.1f;
}

void squaddieSmoothVerticalSpeed(s32 offset) {
    gSquadsObjectAC->segment.unk20 += rl_GetSmoothAcceleration(
        (offset + gSquadsPointY - gSquadsObjectAC->segment.trans.y_position) * 10.0f,
        gSquadsObjectAC->segment.unk20 * 10.0f, gCurrentSquadron->acceleration) * 0.1f;
}

void squaddieScaleLocalVelocity(f32 side, f32 forward) {
    s16 angle = gCurrentSquaddie->heading - gSquadsObjectAC->segment.trans.rotation.x;
    f32 x = Sinf(angle) * gCurrentSquaddie->speed * side;
    f32 z = Cosf(angle) * gCurrentSquaddie->speed * forward;
    angle = Arctanf(x, z);
    gCurrentSquaddie->heading = angle + gSquadsObjectAC->segment.trans.rotation.x;
    gCurrentSquaddie->speed = sqrtf(x * x + z * z);
    gSquadsObjectAC->segment.unk1C = Sinf(gCurrentSquaddie->heading) * gCurrentSquaddie->speed;
    gSquadsObjectAC->segment.unk24 = Cosf(gCurrentSquaddie->heading) * gCurrentSquaddie->speed;
}

void squaddieSlowWhenFacingAway(void) {
    s16 delta = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x, gSquadsMoveAngle);
    f32 scale;
    delta = (delta < 0 ? -delta : delta) - 0x1000;
    if (delta < 0) {
        delta = 0;
    }
    scale = (0x2000 - delta) * (1.0f / 8192.0f);
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    if (scale < 0.0f) {
        scale = 0.0f;
    }
    gCurrentSquaddie->speed *= scale;
    gSquadsObjectAC->segment.unk1C = Sinf(gCurrentSquaddie->heading) * gCurrentSquaddie->speed;
    gSquadsObjectAC->segment.unk24 = Cosf(gCurrentSquaddie->heading) * gCurrentSquaddie->speed;
}

s16 rl_SmartFacer(Object *, s16);
s16 rl_FlopsyDogFacer(Object *, f32, f32);
f32 squadCalcLimitedAcceleration(f32 current, f32 target, f32 velocity, f32 limit);

void squaddieDampAndLimitSpeed(void) {
    f32 maxSpeed = gCurrentSquadron->maxSpeed;
    f32 minSpeed = gCurrentSquadron->minSpeed;

    if (gSquadsPieces->minRange > 0.0f || gSquadsSpeedDelta > 20.0f) {
        gCurrentSquaddie->speed *= 0.98f;
    }
    if (gCurrentSquaddie->speed > maxSpeed) {
        gCurrentSquaddie->speed = maxSpeed;
    }
    if (gCurrentSquaddie->speed < minSpeed) {
        gCurrentSquaddie->speed = minSpeed;
    }
    gSquadsObjectAC->segment.unk1C = Sinf(gCurrentSquaddie->heading) * gCurrentSquaddie->speed;
    gSquadsObjectAC->segment.unk24 = Cosf(gCurrentSquaddie->heading) * gCurrentSquaddie->speed;
}

void squaddieScaleHorizontalVelocity(f32 factor) {
    gSquadsObjectAC->segment.unk1C *= factor;
    gSquadsObjectAC->segment.unk24 *= factor;
    gCurrentSquaddie->heading = Arctanf(gSquadsObjectAC->segment.unk1C, gSquadsObjectAC->segment.unk24);
    gCurrentSquaddie->speed = sqrtf(gSquadsObjectAC->segment.unk1C * gSquadsObjectAC->segment.unk1C +
                                   gSquadsObjectAC->segment.unk24 * gSquadsObjectAC->segment.unk24);
}

void squaddieAccelerateForwardOrBrake(void) {

    if (gSquadsSpeedDelta < (gSquadsObjectAC == gCurrentSquadron->leader ? 0.0f : gSquadsPieces->minRange)) {
        squaddieScaleHorizontalVelocity(0.8f);
    } else {
        squaddieAccelerateAlongAngle(gSquadsObjectAC->segment.trans.rotation.x, gSquadsAcceleration);
    }
}

void squaddieAccelerateToDestination(void) {
    if (gSquadsSpeedDelta > (gSquadsObjectAC == gCurrentSquadron->leader ? 0.0f : gSquadsPieces->minRange)) {
        squaddieAccelerateAlongAngle(gSquadsMoveAngle, gSquadsAcceleration);
    }
}

s16 squaddieChooseFacingAngle(f32 range, f32 targetX, f32 targetZ) {
    s16 heading;
    s32 result;
    Object *target;
    SquadPointPosition *point;
    PatrolNode *node;
    s32 index;

    if (gCurrentSquaddie->unk4B >= 9) {
        return gSquadsObjectAC->segment.trans.rotation.x;
    }
    if (gCurrentSquaddie->mission &&
        (result = gSquadsMissionFacers[gCurrentSquaddie->mission](gSquadsObjectAC, &heading, targetX, targetZ))) {
        if (result == 1) {
            return heading;
        }
        goto faceTarget;
    }
    if (gCurrentSquadron->unk33 == 25 || gCurrentSquaddie->b1_6 || gCurrentSquadron->movement == 11 ||
        gCurrentSquadron->movement == 18 ||
        (gCurrentSquadron->movement == 12 && !gCurrentSquaddie->b1_5 && !(gCurrentSquadron->flags & 0x1000))) {
        goto faceTarget;
    }
    if (gCurrentSquadron->unk33 == 33) {
        point = &gSquadsPositions[gCurrentSquadron->pointIndex];
        return Arctanf(gSquadsObjectAC->segment.trans.x_position - point->x,
                       gSquadsObjectAC->segment.trans.z_position - point->z);
    }
    if (gCurrentSquaddie->b0_28 && gCurrentSquaddie->unk17 != 0) {
        if (!gCurrentSquaddie->b1_3) {
            gSquadsObjectAC->segment.trans.rotation.x = gCurrentSquaddie->heading = 0xC000 - (gCurrentSquadron->startYaw << 8);
        }
        return gSquadsObjectAC->segment.trans.rotation.x;
    }
    if ((gCurrentSquadron->flags & 0x400) || (gCurrentSquadron->state == 3 && gCurrentSquaddie->b3_7)) {
        goto faceTarget;
    }
    if (gCurrentSquadron->movement == 17) {
        return rl_SmartFacer(gSquadsObjectAC, gSquadsTargetYaw);
    }
    if (gCurrentSquaddie->b3_2) {
        goto faceTarget;
    }
    if (gCurrentSquadron->objectId == 0x112) {
        return rl_FlopsyDogFacer(gSquadsObjectAC, gSquadsPointX, gSquadsPointZ);
    }
    if (range < gSquadsPieces->faceRange && !(gCurrentSquadron->flags & 0x1000)) {
        if (gCurrentSquadron->movement == 9 && gCurrentSquadron->state != 3 && gCurrentSquadron->state != 4) {
            if (gCurrentSquaddie->b1_3 && gSquadsObjectAC->segment.unk3C) {
                return ((u8 *) gSquadsObjectAC->segment.unk3C)[0xD] << 8;
            }
            return 0xC000 - (gCurrentSquadron->startYaw << 8);
        }
        if (gCurrentSquadron->mode == 5) {
            goto faceTarget;
        }
        if (gCurrentSquadron->mode == 7 || gCurrentSquadron->mode == 10) {
            return Arctanf(gSquadsObjectAC->segment.trans.x_position - gCurrentSquadron->position.x,
                           gSquadsObjectAC->segment.trans.z_position - gCurrentSquadron->position.z) - 0x8000;
        }
        return gSquadsSquadObject->segment.trans.rotation.x;
    }
    if (gCurrentSquadron->unk33 == 29) {
        index = gCurrentSquadron->nodes & 0xFF;
        if (index != 0) {
            node = &rl_PatrolNodes[index];
            return Arctanf(gSquadsObjectAC->segment.trans.x_position - node->x,
                           gSquadsObjectAC->segment.trans.z_position - node->z);
        }
        return 0;
    }
    return gSquadsMoveAngle;

faceTarget:
    target = gCurrentSquaddie->targetObj;
    if (target != NULL) {
        return Arctanf(gSquadsObjectAC->segment.trans.x_position - target->segment.trans.x_position,
                       gSquadsObjectAC->segment.trans.z_position - target->segment.trans.z_position);
    }
    return gSquadsObjectAC->segment.trans.rotation.x;
}

void squaddieAdjustVerticalVelocity(void) {
    f32 limit = gCurrentSquadron->acceleration * 0.2f;
    if (gCurrentSquaddie->b2_4) {
        limit *= 2.0f;
    }
    gSquadsObjectAC->segment.unk20 += squadCalcLimitedAcceleration(
        gSquadsObjectAC->segment.trans.y_position, gSquadsPointY, gSquadsObjectAC->segment.unk20, limit);
}

f32 squaddieGetFloorHeight(void) {
    PatrolNode *next;
    PatrolNode *current;
    s32 last;
    f32 dx, dz, x, z;
    f32 length, projection, distance;
    s32 angle;

    if (gCurrentSquadron->movement == 2 || gCurrentSquadron->movement == 19 || gCurrentSquadron->movement == 12) {
        if ((gCurrentSquadron->nodes & 0xFF) != 0) {
            if (rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF].type == 8 ||
                (gCurrentSquaddie->mission == 19 && gCurrentSquaddie->missionMode == 4)) {
                return rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF].y;
            }

            last = (gCurrentSquadron->nodes & 0xFFFF) >> 8;
            if (last != 0) {
                next = &rl_PatrolNodes[last];
            } else {
                next = NULL;
            }
            current = &rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF];
            if (next == NULL) {
                return current->y;
            }
            if (next->y == current->y) {
                return current->y;
            }
            dx = next->x - current->x;
            dz = next->z - current->z;
            x = gSquadsObjectAC->segment.trans.x_position - next->x;
            z = gSquadsObjectAC->segment.trans.z_position - next->z;
            length = sqrtf(dx * dx + dz * dz);
            angle = Arctanf(x, z);
            projection = Cosf(angle - Arctanf(dx, dz));
            distance = sqrtf(x * x + z * z) * projection;
            return -(distance / (distance + length - distance)) * (current->y - next->y) + next->y;
        }
        return gCurrentSquadron->position.y;
    }
    return gCurrentSquadron->position.y;
}

void squaddieApplyGravityAndLand(void) {
    f32 height;
    f32 y;

    if (!(gCurrentSquadron->flags & 0x30)) {
        if (!gCurrentSquaddie->b1_2 && gSquadsPieces->gravity) {
            height = squaddieGetFloorHeight();
            if (gCurrentSquaddie->b2_3 && gSquadsObjectAC->segment.unk20 > 0.0f) {
                gSquadsObjectAC->segment.unk20 -= 1.0f;
            } else {
                if (height < gSquadsObjectAC->segment.trans.y_position) {
                    gSquadsObjectAC->segment.unk20 -= 1.0f;
                    gCurrentSquaddie->b0_26 = 1;
                } else {
                    gSquadsObjectAC->segment.unk20 = 0.0f;
                    gCurrentSquaddie->pitch = 0;
                    gCurrentSquaddie->b0_26 = 0;
                    gCurrentSquaddie->b2_3 = 0;
                    if (gCurrentSquaddie->mission == 19 && gCurrentSquaddie->missionMode == 4) {
                        gCurrentSquaddie->unk4B = 0;
                        rl_ClearMissionFields(2, 0);
                    }
                }
                y = gSquadsObjectAC->segment.trans.y_position + gSquadsObjectAC->segment.unk20;
                if (y < height) {
                    if (height - 12.0f < y) {
                        gSquadsObjectAC->segment.unk20 = 0.0f;
                        gCurrentSquaddie->pitch = 0;
                    } else {
                        gSquadsObjectAC->segment.unk20 *= -0.3f;
                    }
                    gSquadsObjectAC->segment.trans.y_position = height;
                    gCurrentSquaddie->b0_26 = 0;
                    gCurrentSquaddie->b2_3 = 0;
                    if (gCurrentSquaddie->mission == 19 && gCurrentSquaddie->missionMode == 4) {
                        gCurrentSquaddie->unk4B = 0;
                        rl_ClearMissionFields(2, 0);
                    }
                }
            }
        }
    }
}

extern u8 rl_trackVisibleBlocks[];
extern s32 rl_PlayersDisguise;
void rl_mainIncreaseWeaponKills(s32);
s32 rl_hitsCheckLineOfSight(Object *, Object *, f32, f32, f32, f32, f32, f32);
void rl_smartPlayerSeen(s16, s16);
void rl_FlopsyDogSpotPlayer(Object *);

void squaddieMoveWithCappedTurn(void) {
    squaddieTurnToYawLimited();
    squaddieSetDistanceAcceleration();
    squaddieAccelerateToDestination();
    squaddieAdjustVerticalVelocity();
    squaddieDampAndLimitSpeed();
}

void squaddieMoveWithGradualTurn(void) {
    squaddieTurnToYawSmoothly();
    squaddieSetDistanceAcceleration();
    squaddieAccelerateToDestination();
    squaddieAdjustVerticalVelocity();
    squaddieDampAndLimitSpeed();
}

void squaddieMoveForwardStrongAccel(void) {
    squaddieTurnToYawLimited();
    gSquadsAcceleration = gCurrentSquadron->acceleration * 5;
    squaddieAccelerateForwardOrBrake();
    squaddieAdjustVerticalVelocity();
    squaddieScaleLocalVelocity(0.0f, 1.0f);
    squaddieDampAndLimitSpeed();
}

void squaddieMoveWithSmoothAccel(void) {
    squaddieTurnToYawLimited();
    squaddieSetSmoothAcceleration();
    squaddieAccelerateToDestination();
    squaddieSmoothVerticalSpeed(0);
    squaddieDampAndLimitSpeed();
}

void squaddieMoveForwardGradualTurn(void) {
    squaddieTurnToYawSmoothly();
    gSquadsAcceleration = gCurrentSquadron->acceleration;
    squaddieAccelerateForwardOrBrake();
    squaddieSmoothVerticalSpeed(0);
    squaddieScaleLocalVelocity(0.0f, 1.0f);
    squaddieDampAndLimitSpeed();
}

void squaddieMoveFloater(void) {
    squaddieTurnToYawSmoothly();
    squaddieSetSmoothAcceleration();
    squaddieAccelerateToDestination();
    squaddieSmoothVerticalSpeed(0);
    if (gSquadsObjectAC->segment.unk20 < 0.0f) {
        gSquadsObjectAC->segment.unk20 *= 0.73f;
    }
    squaddieDampAndLimitSpeed();
}

void squaddieMoveOnGround(void) {
    f32 speed;
    SquadAnimData *anim = rl_GetAnimData(gSquadsObjectAC);

    if (gCurrentSquadron->movement == 17 &&
        (gCurrentSquaddie->mission == 0 || gCurrentSquaddie->mission == 13 || gCurrentSquaddie->mission == 5)) {
        if ((anim->b4_1 && gSquadsSpeedDelta == 0.0f) || gCurrentSquaddie->state == 5 ||
            gCurrentSquaddie->state == 6 || gCurrentSquaddie->state == 7 || gCurrentSquaddie->b3_7) {
            gSquadsTargetYaw = gSquadsObjectAC->segment.trans.rotation.x;
            gSquadsObjectAC->segment.unk1C = 0.0f;
            gSquadsObjectAC->segment.unk24 = 0.0f;
            squaddieSyncMotionFromVelocity(gSquadsObjectAC);
            return;
        }
        if (gSquadsPieces->b27_4) {
            squaddieTurnToYawSmoothly();
            squaddieSetDistanceAcceleration();
            squaddieAccelerateForwardOrBrake();
            squaddieSlowWhenFacingAway();
            squaddieScaleLocalVelocity(0.5f, 1.0f);
            squaddieApplyGravityAndLand();
            squaddieDampAndLimitSpeed();
            return;
        }
        gCurrentSquaddie->turnOffset -= rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x, gSquadsTargetYaw);
        if (gCurrentSquaddie->turnOffset > 27000) {
            gCurrentSquaddie->turnOffset = 27000;
        } else if (gCurrentSquaddie->turnOffset < -27000) {
            gCurrentSquaddie->turnOffset = -27000;
        }
        gSquadsObjectAC->segment.trans.rotation.x = gSquadsTargetYaw;
        if (gSquadsSpeedDelta < gCurrentSquadron->maxSpeed) {
            speed = -gSquadsSpeedDelta;
        } else {
            speed = -gCurrentSquadron->maxSpeed;
        }
        gSquadsObjectAC->segment.unk1C = Sinf(gSquadsObjectAC->segment.trans.rotation.x) * speed;
        gSquadsObjectAC->segment.unk24 = Cosf(gSquadsObjectAC->segment.trans.rotation.x) * speed;
        gCurrentSquaddie->heading = Arctanf(gSquadsObjectAC->segment.unk1C, gSquadsObjectAC->segment.unk24);
        gCurrentSquaddie->speed = sqrtf(gSquadsObjectAC->segment.unk1C * gSquadsObjectAC->segment.unk1C +
                                       gSquadsObjectAC->segment.unk24 * gSquadsObjectAC->segment.unk24);
        gCurrentSquaddie->turnSpeed = 0;
        squaddieSlowWhenFacingAway();
        squaddieScaleLocalVelocity(0.7f, 1.0f);
        squaddieApplyGravityAndLand();
        return;
    }
    if ((anim->b4_1 && gSquadsSpeedDelta == 0.0f) || gCurrentSquaddie->state == 5 ||
        gCurrentSquaddie->state == 6 || gCurrentSquaddie->state == 7) {
        gSquadsTargetYaw = gSquadsObjectAC->segment.trans.rotation.x;
        gSquadsObjectAC->segment.unk1C = 0.0f;
        gSquadsObjectAC->segment.unk24 = 0.0f;
        squaddieSyncMotionFromVelocity(gSquadsObjectAC);
        return;
    }
    squaddieTurnToYawSmoothly();
    squaddieSetDistanceAcceleration();
    squaddieAccelerateForwardOrBrake();
    squaddieSlowWhenFacingAway();
    squaddieScaleLocalVelocity(0.5f, 1.0f);
    squaddieApplyGravityAndLand();
    squaddieDampAndLimitSpeed();
}

void squaddieMoveDragonfly(void) {
    squaddieTurnToYawSmoothly();
    squaddieSetSmoothAcceleration();
    squaddieAccelerateToDestination();
    squaddieSmoothVerticalSpeed(0);
    if (gSquadsObjectAC->segment.unk20 < 0.0f) {
        gSquadsObjectAC->segment.unk20 *= 0.73f;
    }
    squaddieDampAndLimitSpeed();
}

typedef struct {
    u32 pad : 3;
    u32 flag : 1;
    u32 weapon : 4;
} SquadHitFlags;

void SquaddiePassesAway(Object *obj) {
    if (obj->unk4C->unk6 > 0) {
        obj->unk4C->unk6 = 0;
    }
    /* Retail compares the single bit at position 28 with 15, then reads the weapon nibble. */
#ifdef VERSION_jpn
    if (((SquadHitFlags *) ((u8 *) obj->unk4C + 8))->flag) {
#else
    if (((SquadHitFlags *) ((u8 *) obj->unk4C + 8))->flag != 15) {
#endif
        rl_mainIncreaseWeaponKills(((SquadHitFlags *) ((u8 *) obj->unk4C + 8))->weapon);
    }
}

void SquaddieBodyPartHit(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    SquadPiece *part = NULL;
    ObjectHit *hit = obj->unk4C;
    s32 i;
    u16 mask;

    if (hit != NULL) {
        for (i = 0; i < gSquadsPieces->count; i++) {
            if ((u8) hit->unk31 == gSquadsPieces->parts[i].unk1) {
                part = &gSquadsPieces->parts[i];
                break;
            }
        }
        if (part != NULL) {
            mask = 1 << part->bit;
            if (!(squaddie->disabled & mask)) {
                if (part->unk6 == 15) {
                    squaddie->hitParts |= mask;
                } else {
                    squaddie->hitParts2 |= mask;
                }
            }
            if (part->unk2 == 2 && obj->unk4C->unk6 > 0) {
                rl_SquaddiePassesAway(obj);
            }
        }
    }
}

s32 squaddieGetTargetYawAndRange(Object *obj, Object *target, s16 *yaw, s16 *pitch, f32 *range,
                                    f32 *targetX, f32 *targetY, f32 *targetZ) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    f32 x = squaddie->origin.x;
    f32 y = squaddie->origin.y;
    f32 z = squaddie->origin.z;
    f32 tx, ty, tz;

    if (yaw != NULL) {
        *yaw = obj->segment.trans.rotation.x;
    }
    if (pitch != NULL) {
        *pitch = 0;
    }
    if (range != NULL) {
        *range = 0.0f;
    }
    if (target == NULL) {
        return 0;
    }
    if (*(s8 *) &target->segment.header->pad16[8] != 0) {
        tx = target->segment.trans.x_position;
        ty = target->segment.trans.y_position;
        tz = target->segment.trans.z_position;
    } else {
        tx = target->unk4C->unkC;
        ty = target->unk4C->unk10;
        tz = target->unk4C->unk14;
    }
    if (yaw != NULL) {
        *yaw = Arctanf(x - tx, z - tz);
    }
    if (range != NULL) {
        *range = GetRange(x, y, z, tx, ty, tz);
    }
    if (targetX != NULL) {
        *targetX = tx;
        *targetY = ty;
        *targetZ = tz;
    }
    return 1;
}

s32 CheckLineOfSight(Object *obj) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;
    Object *squad = squaddie->squad;
    FormationSquadron *squadron = (FormationSquadron *) squad->racer;
    Object *target = squaddie->targetObj;
    Object *member;
    f32 x = squaddie->origin.x;
    f32 y = squaddie->origin.y;
    f32 z = squaddie->origin.z;
    f32 tx, ty, tz;
    f32 range;
    s16 yaw;
    s32 roll;

    if (gSquadsSightDisabled) {
        return 0;
    }
    if (squaddie->sightChecked) {
        return squaddie->visible;
    }
    squaddie->visible = 0;
    squaddie->sightChecked = 1;
    if (!rl_trackVisibleBlocks[*(s16 *) &obj->segment.pad2C[2] + 1]) {
        return 0;
    }
    if (target == NULL) {
        target = squadFindNearestPlayerTarget(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                                obj->segment.trans.z_position);
    }
    if (target == NULL) {
        return 0;
    }
    if (!squaddieGetTargetYawAndRange(obj, target, &yaw, NULL, &range, &tx, &ty, &tz)) {
        return 0;
    }
    yaw -= squaddie->sightAngle;
    if (yaw < 0) {
        yaw = -yaw;
    }
    if (range > (squadron->sightRange << 6) || yaw > squadron->viewAngle * 91) {
        return 0;
    }
    if (rl_hitsCheckLineOfSight(obj, target, tx, ty, tz, x, y, z)) {
        return 0;
    }
    if (!rl_PlayersDisguise) {
        squadron->disguise = 1;
        if (!(squadron->reaction & 1)) {
            squadron->reaction = squaddie->b3_3 ? 2 : 3;
        }
    } else if (squadron->disguise == 0) {
        if (rl_PlayersDisguise == 1) {
            squadron->disguise = 2;
            squadron->reaction = squaddie->b3_3 ? 1 : 2;
        } else {
            squadron->disguise = 3;
            squadron->reaction = 2;
        }
    }
    if (gSquadsOverrideReaction && squadron->reaction != 3) {
        if (squaddie->b3_3) {
            if (gSquadsReaction == 1) {
                squaddie->targetObj = target;
                squadron->reaction = 3;
            } else if (gSquadsReaction == 2) {
                squaddie->targetObj = target;
                squadron->reaction = 2;
            }
        } else if (gSquadsReaction == 2 || gSquadsReaction == 3) {
            squaddie->targetObj = target;
            squadron->reaction = 3;
        }
    }
    if (squaddie->targetObj == NULL) {
        return 0;
    }
    squaddie->visible = 1;
    if (gSquadsPieces->unk2B == 5 && squadron->state == 2) {
        squadron->state = 3;
    }
    if (squaddie->targetObj->behaviorId == 1 || squaddie->targetObj->behaviorId == 2) {
        if (squadron->state == 1 && !(squadron->flags & 0x40)) {
            squadron->flags |= 0x40;
        }
        rl_smartPlayerSeen(squaddie->targetObj->segment.trans.x_position, squaddie->targetObj->segment.trans.z_position);
        if (!squaddie->alerted && gSquadsPieces->unk2B != 5) {
            if (squaddie->b3_3 && squadron->state == 2) {
                squadron->state = 3;
            }
            if (squadron->objectId == 0x112) {
                rl_FlopsyDogSpotPlayer(obj);
            } else if (gSquadsTargetRange < 300.0f && (roll = mathRnd(0, 50), roll + mathRnd(0, 50) > squadron->unkD - 10) &&
                       (squadron->reaction & 1) && squaddieChooseAnimForState(32, 1) != -1) {
                rl_TryToSetMission(17, 23, 0, 0, 0);
                squaddie->b0_29 = 1;
            } else {
                if (gSquadsTargetRange > 650.0f && !squaddie->b8_7 && (roll = mathRnd(0, 50), roll + mathRnd(0, 50) > squadron->unkC) &&
                    obj->segment.unk1C == 0.0f && obj->segment.unk24 == 0.0f) {
                    rl_TryToSetMission(17, 21, 45, 0, 0);
                    squaddie->b0_29 = 1;
                } else if (gSquadsTargetRange > 1200.0f) {
                    rl_TryToSetMission(17, 16, 0, 0, 0);
                    squaddie->b0_29 = 1;
                }
            }
            if (squadron->state == 2) {
                squadron->state = 3;
            }
            squaddie->alerted = 1;
            member = squadron->leader;
            while (member != NULL) {
                if (member != obj) {
                    ((FormationSquaddie *) member->racer)->alerted = 1;
                }
                member = ((FormationSquaddie *) member->racer)->next;
            }
            if ((obj->segment.header->unk14 & 0x80) && squadron->state == 4) {
                squadron->state = 3;
            }
        }
    } else {
        squadron->state = 3;
    }
    return 1;
}

int rl_squadsIsTribal(s32);
s32 rl_CheckLineOfSight(Object *);

int DoesSquaddieWantToFire(f32 minRange, f32 maxRange, s16 tolerance) {
    Object *target = gCurrentSquaddie->targetObj;
    s16 angle;

    if (target == NULL) {
        return 0;
    }
    angle = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x,
                             Arctanf(gSquadsObjectAC->segment.trans.x_position - target->segment.trans.x_position,
                                     gSquadsObjectAC->segment.trans.z_position - target->segment.trans.z_position));
    if (angle < 0) {
        angle = -angle;
    }
    if (gSquadsPieces->b26_3 && gCurrentSquaddie->b7_2 && !gCurrentSquaddie->b8_3) {
        if (!gCurrentSquaddie->b7_6 && !gCurrentSquaddie->b7_5) {
            return 0;
        }
    } else if (angle > tolerance) {
        return 0;
    }
    if (!rl_CheckLineOfSight(gSquadsObjectAC) || gCurrentSquadron->state == 2 ||
        gSquadsTargetRange <= minRange || (maxRange > 0.0f && gSquadsTargetRange > maxRange) ||
        gCurrentSquaddie->unk4A || (gCurrentSquadron->flags & 0x1000) || gCurrentSquaddie->b0_30 ||
        gCurrentSquaddie->b1_5 || (gCurrentSquaddie->fireFlags != NULL && !gCurrentSquaddie->fireFlags->b3_2 &&
                                  !rl_squadsIsTribal(gCurrentSquaddie->targetObj->unk4A)) || gCurrentSquaddie->b0_29) {
        return 0;
    }
    return gCurrentSquadron->state == 3 || rl_squadsBehaviour == 7 || rl_squadsBehaviour == 12 || rl_squadsBehaviour == 9;
}

s32 rl_DoesSquaddieWantToFire(f32, f32, s16);

void BTSBStandardFire(Object *obj) {
    s32 index = squaddieChooseAnimForState(5, 1);
    f32 minRange;
    f32 maxRange;
    s32 i = 4;
    s32 special = 0;
    SquadAnimData *anim;
    SquadWeaponSet *set;
    Object *target;

    if (!gCurrentSquaddie->alerted) {
        target = gCurrentSquaddie->targetObj;
        gCurrentSquaddie->targetObj = gSquadsFallbackTarget;
        rl_CheckLineOfSight(obj);
        if (gCurrentSquaddie->targetObj == NULL ||
            (gCurrentSquaddie->targetObj->behaviorId == 1 && !(gCurrentSquadron->reaction & 1))) {
            gCurrentSquaddie->targetObj = target;
        }
    }
    if (index != -1) {
        anim = &gSquadsAnimations[gSquadsAnimSets[gSquadsBaddyIndex * 2] + index];
        set = &gSquadsData[anim->weaponIndex];
        while (i--) {
            if (set->weapon[i] == 1) {
                special = 1;
                break;
            }
        }
    }
    if (special) {
        minRange = 275.0f;
        maxRange = 1200.0f;
    } else {
        maxRange = minRange = 0.0f;
    }
    if (rl_DoesSquaddieWantToFire(minRange, maxRange, 0x2000)) {
        if (index == -1) {
            rl_TryToSetMission(4, 17, 0, 0, 0);
        } else if (gCurrentSquaddie->mission != 5 && rl_TryToSetMission(4, 5, 0, 0, 0)) {
            gSquadsAnimOverride = index;
            rl_UpdateOrSetAnim(6, 1.0f, 5);
            gSquadsAnimOverride = -1;
        }
    }
}

extern u32 *rl_BaddyDataArray;

void rl_SlugBossMover(Object *, f32);
s32 rl_objMoveXYZ(Object *, f32, f32, f32);
void squaddieMoveWithBounce(void);
void rl_squadsPlayerShootsSquaddie(Object *, Object *);
void rl_SquaddieBodyPartHit(Object *);

void squaddieCheckFallbackTargetSight(Object *obj) {
    Object *target = gCurrentSquaddie->targetObj;

    if (!gCurrentSquaddie->alerted) {
        gCurrentSquaddie->targetObj = gSquadsFallbackTarget;
        rl_CheckLineOfSight(obj);
        if (gCurrentSquaddie->targetObj == NULL) {
            gCurrentSquaddie->targetObj = target;
        }
    }
}

void SetSquaddieOnFire(Object *obj) {
    if (rl_squadsPrepareToProcessSquaddie(obj) && gCurrentSquadron->objectId != 0x112
#ifdef VERSION_jpn
        && !gCurrentSquaddie->b3_3
#endif
    ) {
        if (gSquadsPieces->unk2B == 5 || gSquadsPieces->b27_4) {
            ((SquadHitFlags *) ((u8 *) obj->unk4C + 8))->weapon = 6;
            rl_SquaddiePassesAway(obj);
        } else {
            if (!gCurrentSquaddie->b3_3 && !gCurrentSquaddie->b0_30) {
                if (gCurrentSquaddie->sound != NULL) {
                    amSndStopXYZ(gCurrentSquaddie->sound);
                }
                amSndPlayXYZ(mathRnd(0, 1) + 401, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, &gCurrentSquaddie->sound);
            }
            squaddieDetachConfiguredPart(obj);
            rl_TryToSetAnim(8, 15, 13, 0);
            rl_TryToSetMission(9, 11, 0, 0, 0);
        }
        gCurrentSquaddie->b0_30 = 1;
        gCurrentSquaddie->b6_4 = 0;
        gCurrentSquaddie->target.y = 0.0f;
    }
}

typedef struct {
    SquadSpawn base;
    Object *owner;
} SquadElectricEffect;

void squadsElectrocuteSquaddie(Object *obj) {
    SquadElectricEffect effect;
    Object *spawn;

    if (rl_squadsPrepareToProcessSquaddie(obj) && !gCurrentSquaddie->electrified && gCurrentSquadron->objectId != 0xE6) {
        if (rl_TryToSetMission(18, 25, (u8) rl_objTvTimes(mathRnd(120, 140)), 0, 0)) {
            rl_TryToSetAnim(11, 21, 0, 0);
        }
        gCurrentSquaddie->electrified = 1;
        gCurrentSquaddie->b8_1 = 3;
        effect.base.objectID = 0x29A;
        effect.base.size = sizeof(effect);
        effect.base.flags = 0;
        effect.base.x = obj->segment.trans.x_position;
        effect.base.y = obj->segment.trans.y_position;
        effect.base.z = obj->segment.trans.z_position;
        effect.owner = obj;
        spawn = objSetupObject((LevelObjectEntryCommon *) &effect, 1);
        gCurrentSquaddie->electricEffect = spawn;
        if (spawn != NULL) {
            gCurrentSquaddie->electricEffect->segment.unk3C = 0;
        }
    }
}

SquadPieces *GetBaddyData(Object *obj) {
    Object *squad = ((FormationSquaddie *) obj->racer)->squad;

    if (obj->behaviorId != 24 || squad == NULL) {
        return NULL;
    }
    gSquadsBaddyIndex = rl_BaddyTypeToIndex(((FormationSquadron *) squad->racer)->objectId);
    if (gSquadsBaddyIndex != -1) {
        gSquadsPieces = (SquadPieces *) ((gSquadsBaddyIndex << 7) + (u8 *) rl_BaddyDataArray);
    } else {
        gSquadsPieces = NULL;
    }
    return gSquadsPieces;
}

typedef struct {
    /* 0x00 */ Object *object;
    /* 0x04 */ f32 normal[3];
    /* 0x10 */ u8 pad10[0x14];
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 surface;
    /* 0x26 */ u8 pad26[2];
} SquadIntersect;

typedef struct {
    /* 0x00 */ Vec3f offset;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
} SquadCollision;

typedef struct {
    /* 0x00 */ u8 pad0[0x50];
    /* 0x50 */ SquadCollision *collision;
    /* 0x54 */ u8 pad54[0x60];
    /* 0xB4 */ s16 hitX, hitY, hitZ;
    /* 0xBA */ u8 hitShape;
    /* 0xBB */ u8 padBB;
    /* 0xBC */ f32 hitRadius, hitHeight;
} SquadObjectHeader;

#define SQUAD_HEADER(obj) ((SquadObjectHeader *) (obj)->segment.header)

void refractInit(void);
s32 trackMakePolylist(s32 count, Vec3f *start, Vec3f *end, f32 *radius, u32 ignoreFlags, u32 forceFlags,
                      Object *ignore);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, SquadIntersect *result);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ,
                      f32 radius, f32 height, f32 arg9, f32 argA, u16 flags);
void amSndSetVolXYZ(SoundMask *soundMask, u8 volume);
s32 rl_objMoveXYZ(Object *, f32, f32, f32);
int rl_squadsIsTribal(s32);
SquadPieces *rl_GetBaddyData(Object *);
void rl_ClearMissionFields(s32, s32);
s32 rl_TryToSetAnim(s32, s32, s32, s32);
void objFreeObject(Object *);

void squaddieJoinSquadron(Object *squad) {
    Object *leader;
    FormationSquaddie *squaddie;
    s32 index;

    if (gCurrentSquaddie->b0_24) {
        return;
    }
    gCurrentSquaddie->pointIndex = -1;
    gCurrentSquaddie->origin.x = gSquadsObjectAC->segment.trans.x_position;
    gCurrentSquaddie->origin.y = gSquadsObjectAC->segment.trans.y_position;
    gCurrentSquaddie->origin.z = gSquadsObjectAC->segment.trans.z_position;
    gCurrentSquaddie->sightAngle = gSquadsObjectAC->segment.trans.rotation.x;
    gCurrentSquaddie->previous.x = gSquadsObjectAC->segment.trans.x_position;
    gCurrentSquaddie->previous.y = gSquadsObjectAC->segment.trans.y_position;
    gCurrentSquaddie->previous.z = gSquadsObjectAC->segment.trans.z_position;
    index = 0;
    gCurrentSquaddie->b3_3 = rl_squadsIsTribal(gCurrentSquadron->objectId);
    if (squad == NULL) {
        return;
    }
    gCurrentSquaddie->projectile = NULL;
    if (gCurrentSquadron->objectId == 0xE6) {
        refractInit();
    }
    if (gCurrentSquadron->leader != NULL) {
        leader = gCurrentSquadron->leader;
        squaddie = (FormationSquaddie *) leader->racer;
        index = 1;
        while (squaddie->next != NULL) {
            if (squaddie->index >= index) {
                index = squaddie->index + 1;
            }
            leader = squaddie->next;
            squaddie = (FormationSquaddie *) leader->racer;
        }
        if (squaddie->index >= index) {
            index = squaddie->index + 1;
        }
        squaddie->next = gSquadsObjectAC;
        gCurrentSquaddie->next = NULL;
    } else {
        gCurrentSquadron->leader = gSquadsObjectAC;
    }
    gCurrentSquaddie->index = index;
    gCurrentSquadron->count++;
    gCurrentSquadron->unk63++;
    gCurrentSquaddie->unkA6 = gCurrentSquadron->unk2A;
    gCurrentSquaddie->squad = squad;
    gCurrentSquaddie->squadId = gCurrentSquadron->id;
    if (gCurrentSquadron->f1Alo == 4 || gCurrentSquadron->f1Alo == 5) {
        gSquadsObjectAC->segment.trans.rotation.x = gCurrentSquaddie->heading;
        gCurrentSquaddie->spin[1] = mathRnd(-3000, 3000);
    }
    if (gCurrentSquadron->startSpeed) {
        gCurrentSquaddie->unk17 = 10;
        gCurrentSquaddie->b0_28 = 1;
    }
    gCurrentSquaddie->unk4E = mathRnd(0, 0x7FFF);
    if (gCurrentSquaddie->b1_3) {
        gSquadsObjectAC->segment.pad3A[0] = gCurrentSquadron->modelIndex;
    }
    rl_GetBaddyData(gSquadsObjectAC);
    if (gSquadsPieces != NULL) {
        rl_TryToSetAnim(0, 59, 1, 3);
    }
    if (gSquadsPieces->unk2B == 5) {
        gCurrentSquaddie->b7_0 = 1;
    }
    if (gCurrentSquadron->scale) {
        gSquadsObjectAC->segment.trans.scale = gCurrentSquadron->scale * 0.01f;
    } else {
        gSquadsObjectAC->segment.trans.scale = 1.0f;
    }
    hitInitObjectHit(gSquadsObjectAC, gCurrentSquadron->unk2A, SQUAD_HEADER(gSquadsObjectAC)->hitShape, 16,
                     SQUAD_HEADER(gSquadsObjectAC)->hitX, SQUAD_HEADER(gSquadsObjectAC)->hitY,
                     SQUAD_HEADER(gSquadsObjectAC)->hitZ, SQUAD_HEADER(gSquadsObjectAC)->hitRadius,
                     SQUAD_HEADER(gSquadsObjectAC)->hitHeight, -1.0f, 1.0f, 17);
    *(f32 *) &gSquadsObjectAC->segment.pad2C[8] =
        SQUAD_HEADER(gSquadsObjectAC)->hitRadius * gSquadsObjectAC->segment.trans.scale;
    gCurrentSquaddie->b0_24 = 1;
}

Object *squadCreateMember(void) {
    StaticInstanceSpawn entry;
    f32 savedX;
    f32 savedY;
    f32 savedZ;
    f32 x;
    f32 y;
    f32 z;
    s16 savedYaw;
    PatrolNode *node;
    u8 unused;
    u8 mode;
    f32 pitchCos;

    GetFormationInfo(gSquadsSquadObject, &unused, &unused, &mode);
    if (gCurrentSquadron->f1Alo == 1 && (mode == 9 || mode == 8)) {
        gCurrentSquadron->f1Alo = 2;
        ((u8 *) gSquadsSquadObject->segment.unk3C)[0x24] = 2;
        GetFormationInfo(gSquadsSquadObject, &unused, &unused, &mode);
    }
    gCurrentSquadron = (FormationSquadron *) gSquadsSquadObject->racer;
    entry.objectId = gCurrentSquadron->objectId;
    entry.unk2 = sizeof(StaticInstanceSpawn);
    entry.unk4 = 0;
    entry.unk6 = 0;
    entry.unk8 = 0;
    entry.unkA = 0;
    entry.unkC = 0;
    entry.unkE = gSquadsSquadObject->segment.trans.rotation.x;
    entry.unk10 = 0;
    gSquadsObjectAC = objSetupObject((LevelObjectEntryCommon *) &entry, 1);
    if (gSquadsObjectAC != NULL) {
        gSquadsObjectAC->segment.unk3C = 0;
        gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
    } else {
        return NULL;
    }
    if (gCurrentSquadron->startSpeed) {
        pitchCos = Cosf(gCurrentSquadron->startPitch * 256);
        gSquadsObjectAC->segment.unk1C = gCurrentSquadron->startSpeed * (Cosf(gCurrentSquadron->startYaw * 256) * pitchCos);
        gSquadsObjectAC->segment.unk20 = gCurrentSquadron->startSpeed * Sinf(gCurrentSquadron->startPitch * 256);
        pitchCos = Cosf(gCurrentSquadron->startPitch * 256);
        gSquadsObjectAC->segment.unk24 = gCurrentSquadron->startSpeed * (Sinf(gCurrentSquadron->startYaw * 256) * pitchCos);
        if (gCurrentSquadron->spreadSpeed) {
            gSquadsObjectAC->segment.unk1C += mathRnd(-gCurrentSquadron->spreadSpeed, gCurrentSquadron->spreadSpeed);
            gSquadsObjectAC->segment.unk20 += mathRnd(-gCurrentSquadron->spreadSpeed, gCurrentSquadron->spreadSpeed);
            gSquadsObjectAC->segment.unk24 += mathRnd(-gCurrentSquadron->spreadSpeed, gCurrentSquadron->spreadSpeed);
        }
        gCurrentSquaddie->heading = Arctanf(gSquadsObjectAC->segment.unk1C, gSquadsObjectAC->segment.unk24) - 0x8000;
    } else {
        gSquadsObjectAC->segment.unk1C = 0.0f;
        gSquadsObjectAC->segment.unk20 = 0.0f;
        gSquadsObjectAC->segment.unk24 = 0.0f;
        gCurrentSquaddie->heading = 0xC000 - gCurrentSquadron->startYaw * 256;
    }
    savedX = gSquadsObjectAC->segment.unk1C * gSquadsObjectAC->segment.unk1C;
    if (gCurrentSquadron->f1Ahi == 2 || gSquadsPieces->unk2C == 1) {
        gCurrentSquaddie->pitch = 0;
    } else {
        gCurrentSquaddie->pitch = Arctanf(sqrtf(savedX), gSquadsObjectAC->segment.unk20) - 0x8000;
    }
    gCurrentSquaddie->speed = sqrtf(gSquadsObjectAC->segment.unk20 * gSquadsObjectAC->segment.unk20 + savedX);
    gSquadsObjectAC->segment.trans.rotation.x = gCurrentSquaddie->heading;
    gSquadsObjectAC->segment.trans.rotation.y = gCurrentSquaddie->pitch;
    gSquadsObjectAC->segment.trans.rotation.z = 0;
    switch (gCurrentSquadron->f1Alo) {
        case 1:
            savedX = gCurrentSquadron->position.x;
            savedY = gCurrentSquadron->position.y;
            savedZ = gCurrentSquadron->position.z;
            savedYaw = gSquadsSquadObject->segment.trans.rotation.x;
            GetFormationInfo(gSquadsSquadObject, &unused, &unused, &mode);
            if (mode == 5) {
                gCurrentSquadron->position.x = gSquadsSquadObject->segment.trans.x_position + gCurrentSquadron->offsetX * 16;
                gCurrentSquadron->position.y = gSquadsSquadObject->segment.trans.y_position + gCurrentSquadron->offsetY * 16;
                gCurrentSquadron->position.z = gSquadsSquadObject->segment.trans.z_position + gCurrentSquadron->offsetZ * 16;
                gSquadsSquadObject->segment.trans.rotation.x =
                    Arctanf(gCurrentSquadron->position.x - gSquadsFallbackTarget->segment.trans.x_position,
                            gCurrentSquadron->position.z - gSquadsFallbackTarget->segment.trans.z_position);
                gSquadsObjectAC->segment.unk1C = 0.0f;
                gSquadsObjectAC->segment.unk20 = 0.0f;
                gSquadsObjectAC->segment.unk24 = 0.0f;
                gSquadsObjectAC->segment.trans.rotation.x = gSquadsSquadObject->segment.trans.rotation.x;
            } else {
                gCurrentSquadron->position.x = gSquadsSquadObject->segment.trans.x_position;
                gCurrentSquadron->position.y = gSquadsSquadObject->segment.trans.y_position;
                gCurrentSquadron->position.z = gSquadsSquadObject->segment.trans.z_position;
            }
            rl_squadsGetFormationPosition(gSquadsSquadObject, gCurrentSquaddie->index, &x, &y, &z);
            gCurrentSquadron->position.x = savedX;
            gCurrentSquadron->position.y = savedY;
            gCurrentSquadron->position.z = savedZ;
            gSquadsSquadObject->segment.trans.rotation.x = savedYaw;
            gSquadsObjectAC->segment.trans.x_position = x;
            gSquadsObjectAC->segment.trans.y_position = y;
            gSquadsObjectAC->segment.trans.z_position = z;
            break;
        case 6:
            node = &rl_PatrolNodes[rl_GetClosestPatrolNode(gSquadsSquadObject->segment.trans.x_position,
                                                         gSquadsSquadObject->segment.trans.y_position,
                                                         gSquadsSquadObject->segment.trans.z_position, 0)];
            if (node != NULL) {
                gSquadsObjectAC->segment.trans.x_position = node->x;
                gSquadsObjectAC->segment.trans.y_position = node->y;
                gSquadsObjectAC->segment.trans.z_position = node->z;
            } else {
                gSquadsObjectAC->segment.trans.x_position = gSquadsSquadObject->segment.trans.x_position;
                gSquadsObjectAC->segment.trans.y_position = gSquadsSquadObject->segment.trans.y_position;
                gSquadsObjectAC->segment.trans.z_position = gSquadsSquadObject->segment.trans.z_position;
            }
            break;
        default:
            gSquadsObjectAC->segment.trans.x_position = gSquadsSquadObject->segment.trans.x_position;
            gSquadsObjectAC->segment.trans.y_position = gSquadsSquadObject->segment.trans.y_position;
            gSquadsObjectAC->segment.trans.z_position = gSquadsSquadObject->segment.trans.z_position;
    }
    gCurrentSquaddie->previous.x = gSquadsObjectAC->segment.trans.x_position;
    gCurrentSquaddie->previous.y = gSquadsObjectAC->segment.trans.y_position;
    gCurrentSquaddie->previous.z = gSquadsObjectAC->segment.trans.z_position;
    return gSquadsObjectAC;
}

Object *rl_objGetClosestControlType(f32, f32, f32, u8);
void squaddieJoinSquadron(Object *);

void SquaddieInitFromRomdef(Object *obj, RomDefHeader *romdef) {
    f32 pitchCos;
    SquadSpawnEntry *entry = (SquadSpawnEntry *) romdef;

    gSquadsObjectAC = obj;
    gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
    if (entry->spawn.x || entry->spawn.y || entry->spawn.z) {
        gCurrentSquaddie->b1_3 = 1;
        if (entry->squadId) {
            gSquadsSquadObject = rl_GetSquadronFromIdentifier(entry->squadId);
            gCurrentSquaddie->target.x = entry->x;
            gCurrentSquaddie->target.y = entry->y;
            gCurrentSquaddie->target.z = entry->z;
        } else {
            gSquadsSquadObject = rl_objGetClosestControlType(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                                            obj->segment.trans.z_position, 0x17);
            if (gSquadsSquadObject != NULL) {
                gCurrentSquadron = (FormationSquadron *) gSquadsSquadObject->racer;
                gCurrentSquaddie->squadId = gCurrentSquadron->id;
                entry->squadId = gCurrentSquadron->id;
            }
        }
        if (gSquadsSquadObject != NULL) {
            gCurrentSquaddie->squad = gSquadsSquadObject;
            gCurrentSquadron = (FormationSquadron *) gSquadsSquadObject->racer;
            gSquadsObjectAC->segment.pad3A[0] = entry->modelIndex;
        }
    } else {
        gCurrentSquaddie->b1_3 = 0;
    }
    if (gSquadsSquadObject != NULL && gCurrentSquadron->unk33 == 31 && !gCurrentSquaddie->b3_4) {
        gSquadsObjectAC->segment.unk1C = 0.0f;
        gSquadsObjectAC->segment.unk20 = 0.0f;
        gSquadsObjectAC->segment.unk24 = 0.0f;
        rl_squadsPlaceOnAnimObject(gSquadsObjectAC);
    } else {
        gSquadsObjectAC->segment.trans.x_position = entry->spawn.x;
        gSquadsObjectAC->segment.trans.y_position = entry->spawn.y;
        gSquadsObjectAC->segment.trans.z_position = entry->spawn.z;
        pitchCos = Cosf(entry->pitch << 8);
        gSquadsObjectAC->segment.unk1C = entry->speed * (Cosf(entry->yaw << 8) * pitchCos);
        gSquadsObjectAC->segment.unk20 = entry->speed * Sinf(entry->pitch << 8);
        pitchCos = Cosf(entry->pitch << 8);
        gSquadsObjectAC->segment.unk24 = entry->speed * (Sinf(entry->yaw << 8) * pitchCos);
        squaddieSyncMotionFromVelocity(gSquadsObjectAC);
        gSquadsObjectAC->segment.trans.rotation.x = entry->rotation[0] << 8;
        gSquadsObjectAC->segment.trans.rotation.y = entry->rotation[1] << 8;
        gSquadsObjectAC->segment.trans.rotation.z = entry->rotation[2] << 8;
    }
    if (gCurrentSquaddie->b1_3) {
        gCurrentSquaddie->objectFlag = entry->flag;
    } else {
        gCurrentSquaddie->objectFlag = gCurrentSquadron->objectFlag;
        gCurrentSquadron->objectFlag++;
    }
    squaddieJoinSquadron(gSquadsSquadObject);
}

void squaddieMoveWithBounce(void) {
    SquadIntersect result;
    s32 hit;
    f32 speed;
    f32 scale;

    if (gCurrentSquaddie->b0_25) {
        return;
    }
    gCurrentSquaddie->previous.y += SQUAD_HEADER(gSquadsObjectAC)->collision->radius;
    gSquadsObjectAC->segment.trans.y_position += SQUAD_HEADER(gSquadsObjectAC)->collision->radius;
    trackMakePolylist(1, &gCurrentSquaddie->previous, &gSquadsObjectAC->segment.trans.position,
                      &SQUAD_HEADER(gSquadsObjectAC)->collision->radius, 0xCE002000, 0, NULL);
    hit = trackGetIntersect(gSquadsObjectAC, &gCurrentSquaddie->previous, &gSquadsObjectAC->segment.trans.position,
                            SQUAD_HEADER(gSquadsObjectAC)->collision->radius,
                            SQUAD_HEADER(gSquadsObjectAC)->collision->surface, &result);
    gCurrentSquaddie->previous.y -= SQUAD_HEADER(gSquadsObjectAC)->collision->radius;
    gSquadsObjectAC->segment.trans.y_position -= SQUAD_HEADER(gSquadsObjectAC)->collision->radius;
    gCurrentSquaddie->surface = result.surface;
    if (hit) {
        if (gCurrentSquaddie->mission == 19) {
            if (gCurrentSquaddie->b2_3) {
                gCurrentSquaddie->unk4B = 0;
                rl_ClearMissionFields(2, 0);
                gCurrentSquaddie->b0_26 = 0;
                gCurrentSquaddie->b2_3 = 0;
            }
        } else {
            gCurrentSquaddie->b0_26 = 0;
        }
    } else {
        gCurrentSquaddie->b0_26 = 1;
        if (gCurrentSquaddie->mission == 19) {
            gCurrentSquaddie->b2_3 = 1;
        }
    }
    gCurrentSquaddie->previous.x = gSquadsObjectAC->segment.trans.x_position;
    gCurrentSquaddie->previous.y = gSquadsObjectAC->segment.trans.y_position;
    gCurrentSquaddie->previous.z = gSquadsObjectAC->segment.trans.z_position;
    if (hit) {
        speed = sqrtf(gSquadsObjectAC->segment.unk1C * gSquadsObjectAC->segment.unk1C +
                      gSquadsObjectAC->segment.unk20 * gSquadsObjectAC->segment.unk20 +
                      gSquadsObjectAC->segment.unk24 * gSquadsObjectAC->segment.unk24);
        if (gSquadsPieces->b27_7) {
            if (speed != 0.0f) {
                gSquadsObjectAC->segment.unk1C /= -speed;
                gSquadsObjectAC->segment.unk20 /= -speed;
                gSquadsObjectAC->segment.unk24 /= -speed;
            }
            scale = 2.0f * (result.normal[0] * gSquadsObjectAC->segment.unk1C +
                            result.normal[1] * gSquadsObjectAC->segment.unk20 +
                            result.normal[2] * gSquadsObjectAC->segment.unk24);
            speed *= 0.7f;
            gSquadsObjectAC->segment.unk1C = (result.normal[0] * scale - gSquadsObjectAC->segment.unk1C) * speed;
            gSquadsObjectAC->segment.unk20 = (result.normal[1] * scale - gSquadsObjectAC->segment.unk20) * speed;
            gSquadsObjectAC->segment.unk24 = (result.normal[2] * scale - gSquadsObjectAC->segment.unk24) * speed;
        } else {
            if (gCurrentSquaddie->surface & 0x12) {
                gSquadsObjectAC->segment.unk20 = 0.0f;
            } else {
                gSquadsObjectAC->segment.unk20 = -gSquadsObjectAC->segment.unk20 * 0.5f;
            }
            gCurrentSquaddie->b0_26 = 0;
        }
        if (!gCurrentSquaddie->bounceTimer) {
            amSndPlayXYZ(0x47, gSquadsObjectAC->segment.trans.x_position, gSquadsObjectAC->segment.trans.y_position,
                         gSquadsObjectAC->segment.trans.z_position, 4, &gCurrentSquaddie->bounceSound);
            if (gCurrentSquaddie->bounceSound != NULL) {
                scale = speed * (1.0f / 7.0f);
                if (scale > 1.0f) {
                    scale = 1.0f;
                }
                amSndSetVolXYZ(gCurrentSquaddie->bounceSound, 127.0f * scale);
            }
        }
        gCurrentSquaddie->bounceTimer = 7;
    }
    if (gSquadsPieces->gravity && !gCurrentSquaddie->b2_4) {
        gSquadsObjectAC->segment.unk20 -= 1.0f;
    }
    gSquadsObjectAC->segment.unk1C *= 0.97f;
    gSquadsObjectAC->segment.unk20 *= 0.97f;
    gSquadsObjectAC->segment.unk24 *= 0.97f;
    rl_objMoveXYZ(gSquadsObjectAC, gSquadsObjectAC->segment.unk1C, gSquadsObjectAC->segment.unk20,
                  gSquadsObjectAC->segment.unk24);
}

void squaddieApplyMovement(Object *obj) {
    if (gCurrentSquaddie->tracking && !gCurrentSquaddie->b3_4) {
        return;
    }
    if (gCurrentSquadron->objectId == 0x67) {
        rl_SlugBossMover(obj, gSquadsSpeedScale);
    } else {
        if ((gCurrentSquadron->flags & 0x30) || gCurrentSquaddie->b1_2) {
            squaddieMoveWithBounce();
            squaddieSyncMotionFromVelocity(obj);
        } else {
            gCurrentSquaddie->previous.x = obj->segment.trans.x_position;
            gCurrentSquaddie->previous.y = obj->segment.trans.y_position;
            gCurrentSquaddie->previous.z = obj->segment.trans.z_position;
            rl_objMoveXYZ(obj, obj->segment.unk1C, obj->segment.unk20, obj->segment.unk24);
        }
        if (gCurrentSquaddie->flash != NULL) {
            gCurrentSquaddie->flash->segment.trans.x_position = obj->segment.trans.x_position;
            gCurrentSquaddie->flash->segment.trans.y_position = obj->segment.trans.y_position;
            gCurrentSquaddie->flash->segment.trans.z_position = obj->segment.trans.z_position;
            *(s16 *) &gCurrentSquaddie->flash->segment.pad2C[2] = *(s16 *) &obj->segment.pad2C[2];
        }
    }
}

void rl_DragonflyTilt(Object *, s16 **);

s16 *SquaddieGetTiltList(Object *obj) {
    s32 i;
    s32 j;
    s32 part;
    s16 *tilt;
    s32 total;
    f32 amount;
    f32 scale;
    f32 weight1;
    f32 weight2;
    f32 weight3;
    f32 headWeight;
    s32 aiming;
    SquadAnimData *anim;
    f32 step;
    s16 *dragonfly;
    s32 offset;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    s16 diff;
    s16 pitch;
    s16 yaw;
    s16 base;
    s16 max;
    s16 min;

    tilt = gSquadsTiltList;
    gSquadsObjectAC = obj;
    amount = 0.0f;
    scale = 0.0f;
    weight1 = 0.0f;
    weight2 = 0.0f;
    weight3 = 0.0f;
    headWeight = 0.0f;
    gCurrentSquaddie = (FormationSquaddie *) obj->racer;
    if (gCurrentSquaddie->jointFrames < 2 || !rl_GetBaddyData(obj) || !(anim = rl_GetAnimData(obj))) {
        *tilt = 0x1000;
        return gSquadsTiltList;
    }
    step = gSquadsPieces->turnStep << gCurrentSquaddie->unk9;
    switch (gSquadsBaddyIndex) {
        case 0x21:
            dragonfly = &gCurrentSquaddie->tilt;
            *tilt++ = 0x22;
            *tilt++ = *dragonfly;
        case 0x22:
            *tilt++ = 2;
            *tilt++ = -obj->segment.trans.rotation.x;
            *tilt++ = 8;
            *tilt++ = obj->segment.trans.rotation.x;
            break;
        case 0x17:
            rl_DragonflyTilt(obj, &tilt);
            break;
    }
    aiming = anim->unk3 == 0x3E || gCurrentSquaddie->animIndex == 5;
    if (anim->unk3 == 0x3F) {
        gCurrentSquaddie->yawOffset = 0;
    }
    total = (gSquadsPieces->unk37 + gSquadsPieces->unk38 + gSquadsPieces->unk39) << 7;
    if (total && gCurrentSquaddie->turnOffset) {
        amount = gCurrentSquaddie->turnOffset;
        if (aiming) {
            total += 95 << 7;
        }
        if (amount > total) {
            amount = total;
        } else if (amount < -total) {
            amount = -total;
        }
        scale = 1.0f / (total >> 7);
        weight1 = gSquadsPieces->unk37 * scale;
        weight2 = gSquadsPieces->unk38 * scale;
        weight3 = gSquadsPieces->unk39 * scale;
        if (aiming) {
            headWeight = 95.0f * scale;
        }
        *tilt++ = gSquadsPieces->unk34 * 6 + 2;
        *tilt++ = amount * weight1;
        *tilt++ = gSquadsPieces->unk35 * 6 + 2;
        *tilt++ = amount * weight2;
        *tilt++ = gSquadsPieces->unk36 * 6 + 2;
        *tilt++ = amount * weight3;
        if (aiming) {
            *tilt++ = 0x2074;
            *tilt++ = amount * headWeight;
        }
    }
    if (gSquadsPieces->b26_3) {
        gCurrentSquaddie->b7_6 = 0;
        gCurrentSquaddie->b7_5 = 0;
        gCurrentSquaddie->b7_4 = 0;
        gCurrentSquaddie->b7_3 = 0;
        if (!anim->aim) {
            gCurrentSquaddie->b7_2 = 0;
        } else {
            gCurrentSquaddie->b7_2 = 1;
        }
    }
    if (gSquadsPieces->b26_3 && gCurrentSquaddie->targetObj && gCurrentSquaddie->alerted && anim->aim) {
        if ((anim->aim & 1) && gSquadsPieces->unk3A) {
            dx = gCurrentSquaddie->joint1.x - gCurrentSquaddie->targetObj->unk4C->unkC;
            dz = gCurrentSquaddie->joint1.z - gCurrentSquaddie->targetObj->unk4C->unk14;
            distance = sqrtf(dx * dx + dz * dz);
            base = amount * weight1 + gSquadsObjectAC->segment.trans.rotation.x - 0x4000;
            yaw = rl_mathDiffAngle(base, (s16) -Arctanf(dz, dx));
            max = gSquadsPieces->unk3B << 7;
            min = -gSquadsPieces->unk3C << 7;
            diff = yaw;
            if (diff < max && diff > min) {
                gCurrentSquaddie->b7_4 = 1;
            }
            diff = rl_mathDiffAngle(gCurrentSquaddie->yaw1, yaw);
            if (diff < 0x200 && diff > -0x200) {
                gCurrentSquaddie->b7_6 = 1;
            }
            if (yaw > max) {
                yaw = max;
            }
            if (yaw < min) {
                yaw = min;
            }
            diff = rl_mathDiffAngle(gCurrentSquaddie->yaw1, yaw);
            gCurrentSquaddie->yawSpeed1 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->yawSpeed1, step);
            gCurrentSquaddie->yaw1 += gCurrentSquaddie->yawSpeed1 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3A * 6 + 2;
            *tilt++ = gCurrentSquaddie->yaw1;
            dy = gCurrentSquaddie->joint1.y - gCurrentSquaddie->targetObj->unk4C->unk10;
            pitch = -Arctanf(dy, distance);
            diff = rl_mathDiffAngle(gCurrentSquaddie->pitch1, pitch);
            if (diff >= 0x200 || diff <= -0x200) {
                gCurrentSquaddie->b7_6 = 0;
            }
            if (pitch > 0x2000) {
                pitch = 0x2000;
            }
            if (pitch < -0x1000) {
                pitch = -0x1000;
            }
            diff = rl_mathDiffAngle(gCurrentSquaddie->pitch1, pitch);
            gCurrentSquaddie->pitchSpeed1 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->pitchSpeed1, step);
            gCurrentSquaddie->pitch1 += gCurrentSquaddie->pitchSpeed1 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3A * 6;
            *tilt++ = gCurrentSquaddie->pitch1;
        }
        if ((anim->aim & 2) && gSquadsPieces->unk3D) {
            dx = gCurrentSquaddie->joint2.x - gCurrentSquaddie->targetObj->unk4C->unkC;
            dz = gCurrentSquaddie->joint2.z - gCurrentSquaddie->targetObj->unk4C->unk14;
            distance = sqrtf(dx * dx + dz * dz);
            base = amount * weight1 + gSquadsObjectAC->segment.trans.rotation.x - 0x4000;
            yaw = rl_mathDiffAngle(base, (s16) -Arctanf(dz, dx));
            max = gSquadsPieces->unk3E << 7;
            min = -gSquadsPieces->unk3F << 7;
            diff = yaw;
            if (diff < max && diff > min) {
                gCurrentSquaddie->b7_3 = 1;
            }
            diff = rl_mathDiffAngle(gCurrentSquaddie->yaw2, yaw);
            if (diff < 0x200 && diff > -0x200) {
                gCurrentSquaddie->b7_5 = 1;
            }
            if (yaw > max) {
                yaw = max;
            }
            if (yaw < min) {
                yaw = min;
            }
            diff = rl_mathDiffAngle(gCurrentSquaddie->yaw2, yaw);
            gCurrentSquaddie->yawSpeed2 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->yawSpeed2, step);
            gCurrentSquaddie->yaw2 += gCurrentSquaddie->yawSpeed2 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3D * 6 + 2;
            *tilt++ = gCurrentSquaddie->yaw2;
            dy = gCurrentSquaddie->joint2.y - gCurrentSquaddie->targetObj->unk4C->unk10;
            pitch = -Arctanf(dy, distance);
            diff = rl_mathDiffAngle(gCurrentSquaddie->pitch2, pitch);
            if (diff >= 0x200 || diff <= -0x200) {
                gCurrentSquaddie->b7_5 = 0;
            }
            if (pitch > 0x2000) {
                pitch = 0x2000;
            }
            if (pitch < -0x1000) {
                pitch = -0x1000;
            }
            diff = rl_mathDiffAngle(gCurrentSquaddie->pitch2, pitch);
            gCurrentSquaddie->pitchSpeed2 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->pitchSpeed2, step);
            gCurrentSquaddie->pitch2 += gCurrentSquaddie->pitchSpeed2 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3D * 6;
            *tilt++ = gCurrentSquaddie->pitch2;
        }
    } else {
        if (gSquadsPieces->unk3A) {
            diff = rl_mathDiffAngle(gCurrentSquaddie->yaw1, 0);
            gCurrentSquaddie->yawSpeed1 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->yawSpeed1, step);
            gCurrentSquaddie->yaw1 += gCurrentSquaddie->yawSpeed1 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3A * 6 + 2;
            *tilt++ = gCurrentSquaddie->yaw1;
            diff = rl_mathDiffAngle(gCurrentSquaddie->pitch1, 0);
            gCurrentSquaddie->pitchSpeed1 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->pitchSpeed1, step);
            gCurrentSquaddie->pitch1 += gCurrentSquaddie->pitchSpeed1 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3A * 6 + 2;
            *tilt++ = gCurrentSquaddie->yaw1;
        }
        if (gSquadsPieces->unk3D) {
            diff = rl_mathDiffAngle(gCurrentSquaddie->yaw2, 0);
            gCurrentSquaddie->yawSpeed2 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->yawSpeed2, step);
            gCurrentSquaddie->yaw2 += gCurrentSquaddie->yawSpeed2 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3D * 6 + 2;
            *tilt++ = gCurrentSquaddie->yaw2;
            diff = rl_mathDiffAngle(gCurrentSquaddie->pitch2, 0);
            gCurrentSquaddie->pitchSpeed2 += rl_GetSmoothAcceleration(diff, gCurrentSquaddie->pitchSpeed2, step);
            gCurrentSquaddie->pitch2 += gCurrentSquaddie->pitchSpeed2 * rl_iDeltaTime * 0.5f;
            *tilt++ = gSquadsPieces->unk3D * 6 + 2;
            *tilt++ = gCurrentSquaddie->yaw2;
        }
    }
    if (!gCurrentSquaddie->disabled) {
        *tilt = 0x1000;
        return gSquadsTiltList;
    }
    for (i = 0; i < 15; i++) {
        if (gCurrentSquaddie->disabled & (1 << i)) {
            part = -1;
            j = gSquadsPieces->count;
            while (j--) {
                if (i == gSquadsPieces->parts[j].bit) {
                    part = gSquadsPieces->parts[j].unk3;
                }
            }
            if (part != -1) {
                offset = part * 6;
                *tilt++ = offset | 0x4000;
                *tilt++ = 0x20;
                *tilt++ = (offset + 2) | 0x4000;
                *tilt++ = 0x20;
                *tilt++ = (offset + 4) | 0x4000;
                *tilt++ = 0x20;
            }
        }
    }
    *tilt = 0x1000;
    return gSquadsTiltList;
}

SquadVoice gSquadsVoices[54] = {
    { 19, 209, 4, 1, 204 }, { 160, 140, 10, 9, 0 }, { 327, 334, 7, 7, 0 },
    { 313, 320, 7, 7, 0 }, { 523, 521, 4, 2, 0 }, { 160, 140, 10, 9, 0 },
    { 160, 140, 10, 9, 0 }, { 160, 140, 10, 9, 183 }, { 19, 209, 4, 1, 204 },
    { 19, 209, 4, 1, 204 }, { 19, 209, 4, 1, 204 }, { 19, 209, 4, 1, 204 },
    { 19, 209, 4, 1, 0 }, { 160, 140, 10, 9, 0 }, { 160, 140, 10, 9, 0 },
    { 160, 140, 10, 9, 0 }, { 257, 257, 4, 4, 0 }, { 257, 257, 4, 4, 0 },
    { 257, 257, 4, 4, 0 }, { 13, 0, 1, 0, 0 }, { 294, 301, 7, 7, 0 },
    { 313, 320, 7, 7, 0 }, { 278, 285, 7, 7, 0 }, { 257, 257, 4, 4, 0 },
    { 226, 233, 7, 8, 0 }, { 198, 198, 5, 5, 0 }, { 198, 198, 5, 5, 0 },
    { 198, 198, 5, 5, 0 }, { 198, 198, 5, 5, 0 }, { 198, 198, 5, 5, 0 },
    { 198, 198, 5, 5, 0 }, { 226, 233, 7, 8, 0 }, { 19, 320, 4, 7, 0 },
    { 19, 0, 4, 7, 0 }, { 19, 0, 4, 7, 0 }, { 294, 301, 7, 7, 0 },
    { 327, 334, 7, 7, 0 }, { 523, 521, 4, 2, 0 }, { 19, 209, 4, 1, 0 },
    { 19, 209, 4, 1, 515 }, { 19, 209, 4, 1, 204 }, { 19, 209, 4, 1, 482 },
    { 19, 209, 4, 1, 204 }, { 257, 257, 4, 4, 0 }, { 198, 198, 5, 5, 0 },
    { 198, 198, 5, 5, 0 }, { 198, 198, 5, 5, 0 }, { 198, 198, 5, 5, 0 },
    { 198, 198, 5, 5, 0 }, { 114, 310, 5, 1, 0 }, { 198, 198, 5, 5, 204 },
    { 198, 140, 5, 9, 0 }, { 313, 320, 7, 7, 0 }, { 257, 0, 4, 0, 0 },
};

void rl_RecceNodeMover(Object *, f32 *, f32 *, f32 *);
void rl_CorkScrewAttackMover(Object *, f32 *, f32 *, f32 *);
void rl_SpiderEatStuffMover(Object *, f32 *, f32 *, f32 *);
void rl_TurretFireMover(Object *, f32 *, f32 *, f32 *);
s32 rl_CorkScrewAttackFacer(Object *, s16 *, f32, f32);

SquadMissionMover gSquadsMissionMovers[26] = {
    NULL,
    rl_RecceNodeMover,
    squaddieHoldPosition,
    NULL,
    NULL,
    squaddieHoldWhileFiring,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    squaddieSeekWaterWhenBurning,
    squaddieSlowUntilDeath,
    squaddieMoveToStoredTarget,
    squaddieFinishTribalRescue,
    squaddieMoveToFormation,
    squaddiePlaySightingAnim,
    NULL,
    rl_CorkScrewAttackMover,
    squaddieUpdateJump,
    rl_SpiderEatStuffMover,
    squaddieUpdateDoubleTake,
    rl_TurretFireMover,
    squaddieReactToNearTarget,
    squaddieHoldPosition,
    squaddieUpdateElectrocution,
};

SquadMissionFacer gSquadsMissionFacers[26] = {
    NULL,
    squaddieRecceLookAround,
    squaddiePlayMissionAnim,
    squaddieFaceCurrentTarget,
    squaddieUseDefaultFacing,
    squaddieFaceCurrentTarget,
    squaddieFaceCurrentTarget,
    squaddieUseDefaultFacing,
    squaddieFaceCurrentTarget,
    NULL,
    NULL,
    squaddieUseDefaultFacing,
    squaddieUseDefaultFacing,
    squaddieFaceStoredTarget,
    squaddieFaceNearestPlayer,
    squaddieLookAtEvent,
    squaddieTwistTowardPlayer,
    squaddieFireWhenAligned,
    rl_CorkScrewAttackFacer,
    squaddieGetMovementHeading,
    squaddieFaceStoredTarget,
    squaddieLookDoubleTake,
    squaddieFaceCurrentTarget,
    squaddieFaceNearestPlayer,
    squaddieLookThenChangeState,
    squaddieUseDefaultFacing,
};

SquadBehaviourHandler gSquadsBehaviourHandlers[35] = {
    NULL,
    squadFollowTargetTrail,
    squadAdvancePatrol,
    squadPickRoamingPoint,
    squadSetPointAheadOfPlayer,
    squadSetPointFromOffset,
    NULL,
    squadSetPointAtPlayer,
    NULL,
    squadUpdateTimedHold,
    NULL,
    NULL,
    squadUpdateSniperPatrol,
    NULL,
    NULL,
    NULL,
    NULL,
    squadRunSmartControl,
    NULL,
    squadAdvancePatrol,
    squadTurnThenTravelToWaypoint,
    squadTurnToStoredHeading,
    squadUpdateTurnPause,
    squadExpireTimedBehavior,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    squadStartLeaderNodeApproach,
    squadUpdateLeaderNodeApproach,
    squadMoveWithNodeObject,
    squadPlaceLeaderAtPreviousNode,
    squadExpireTimedBehavior,
    squadWaitForMembersThenHold,
};

u32 gSquadsMissionMasks[26] = {
    0x00000001, 0x00000005, 0x00000081, 0x01008087, 0x01008007,
    0x0104800F, 0x01008007, 0x01B3817F, 0x01048087, 0x00040487,
    0x00000201, 0x01FF87FF, 0x03FF8FFF, 0x00C60FFF, 0x03FFBFFF,
    0x00000003, 0x0044817F, 0x0104800F, 0x01008087, 0x0180A083,
    0x01808001, 0x0004817F, 0x00800001, 0x00178007, 0x00808007,
    0x01F38EF7,
};

u16 gSquadsAnimMasks[14] = {
    0x0001, 0x0003, 0x0007, 0x000B, 0x0013, 0x0053, 0x001F,
    0x007F, 0x04FF, 0x05FF, 0x00FF, 0x07FF, 0x0FFF, 0x0FFF,
};

u8 gSquadsChildBits[] = { 10, 8, 9, 7, 0, 4, 5, 6 };

void squadsDecapitateSquaddie(Object *obj, Object *shot) {
    Object **owner = (Object **) shot->racer;

    obj->unk4C->unk6 = 0;
    obj->unk4C->unk3C = (s32) shot;
    rl_GetBaddyData(obj);
    rl_squadsPlayerShootsSquaddie(obj, *owner);
    if (gSquadsPieces->headPart != 31) {
        obj->unk4C->unk31 = gSquadsPieces->headPart;
        rl_SquaddieBodyPartHit(obj);
    }
}

void squaddieSelectDueShots(void) {
    SquadAnimData *anim = rl_GetAnimData(gSquadsObjectAC);
    f32 frame;
    f32 next;
    s32 slot = 0;
    s32 i;
    SquadWeaponSet *set;

    frame = gSquadsObjectAC->segment.unk28;
    next = frame;
    next += frame - gCurrentSquaddie->previousFrame;
    gCurrentSquaddie->slot0 = 7;
    gCurrentSquaddie->slot1 = 7;
    gCurrentSquaddie->slot2 = 7;
    gCurrentSquaddie->slot3 = 7;
    if (anim->weaponIndex != 0x7F) {
        set = &gSquadsData[anim->weaponIndex];
        i = 4;
        while (i--) {
            if ((gSquadsObjectAC->segment.unk28 <= set->timing[i] && set->timing[i] <= next) ||
                (gCurrentSquaddie->previousFrame == 0.0f && set->timing[i] == 0.0f)) {
                gCurrentSquaddie->b2_2 = 1;
                switch (slot++) {
                    case 0:
                        gCurrentSquaddie->slot0 = i;
                        break;
                    case 1:
                        gCurrentSquaddie->slot1 = i;
                        break;
                    case 2:
                        gCurrentSquaddie->slot2 = i;
                        break;
                    case 3:
                        gCurrentSquaddie->slot3 = i;
                        break;
                }
            }
        }
    }
}

void squaddieUpdateParticleTriggers(void) {
    f32 x, y, z, distance;
    s16 angle;
    f32 height;

    if (gCurrentSquaddie->b0_30 || gCurrentSquaddie->state == 51) {
        x = gSquadsObjectAC->segment.trans.x_position;
        y = gSquadsObjectAC->segment.trans.y_position;
        z = gSquadsObjectAC->segment.trans.z_position;
        distance = mathRnd(0, gSquadsObjectAC->unk4C->unk24);
        angle = mathRnd(-32768, 32767);
        gSquadsObjectAC->segment.trans.x_position += Sinf(angle) * distance;
        if (gCurrentSquaddie->state == 51) {
            height = 0.0f;
        } else {
            height = mathRnd(0, 2.0f * gSquadsObjectAC->unk4C->unk28);
        }
        gSquadsObjectAC->segment.trans.y_position += height;
        gSquadsObjectAC->segment.trans.z_position += Cosf(angle) * distance;
        rl_partUpdateTriggers(gSquadsObjectAC, rl_iDeltaTime);
        gSquadsObjectAC->segment.trans.x_position = x;
        gSquadsObjectAC->segment.trans.y_position = y;
        gSquadsObjectAC->segment.trans.z_position = z;
    } else {
        rl_partUpdateTriggers(gSquadsObjectAC, rl_iDeltaTime);
    }
}

void squadsPlayerShootsSquaddie(Object *obj, Object *player) {
    FormationSquaddie *squaddie = (FormationSquaddie *) obj->racer;

    if (obj->unk4A != 0x112) {
        if (squaddie->b3_3) {
            gSquadsReaction = 1;
            gSquadsOverrideReaction = 10;
        } else if (rl_PlayersDisguise == 1) {
            gSquadsReaction = 2;
            gSquadsOverrideReaction = 10;
        }
        squaddie->targetObj = player;
    }
}

void squadSetSharedTarget(Object *target) {
    Object *member = gCurrentSquadron->leader;
    FormationSquaddie *squaddie;

    while (member != NULL) {
        squaddie = (FormationSquaddie *) member->racer;
        member = squaddie->next;
        squaddie->targetObj = target;
    }
    gCurrentSquadron->state = 3;
}

typedef struct {
    u8 pad0[0x24];
    Object *owner;
} SquadTargetHelper;

typedef struct {
    u8 pad0[0x10D];
    u8 mounted;
    u8 pad10E[0x50C - 0x10E];
    Object *mount;
} SquadTargetPlayer;

typedef struct {
    SquadSpawn base;
    u8 unkA, unkB;
    f32 height;
    Object *owner;
} SquadPieceSpawn;

typedef struct {
    SquadSpawn base;
    u8 unkA, unkB, unkC;
} SquadCrashSpawn;

void rl_ReallyAddInterestingEvent(u32, s16, s16, s16, u8, u8, u8);
s32 rl_IsPointInRegionIdx(f32, f32, s32);
void rl_squadsChangeLevel(s32, s32);
void rl_squadsElectrocuteSquaddie(Object *);
void rl_levelSetObjectFlag(s32);
void rl_partModelObjEmitModelPart(Object *, f32, f32, f32, s32);
void rl_explosionAddBlast(f32, f32, f32, f32, f32, f32, s32, Object *);
s32 rl_runlinkEnsureJumpIsValid(void **);

void squaddieEmitBloodSpurts(s32, s32);

void SquaddieControl(Object *obj, s32 updateRate) {
    s16 maxHealth;
    s16 minHealth;
    s16 direction;
    s16 angle;
    s16 yaw;
    f32 x;
    f32 y;
    f32 z;
    f32 cosine;
    f32 sine;
    f32 speedX = obj->segment.unk1C;
    f32 speedZ = obj->segment.unk24;
    Object *source;
    SquadPointPosition *event;
    s32 anim;
    s32 turn;
    f32 speed;
    f32 radius;
    s32 i;
    SquadIntersect hit;
    SquadPiece *piece;
    SquadCrashSpawn crash;
    Object *spawned;
    s32 sound;
    s32 count;
    SquadModelInstance *instance;

    if (!rl_squadsPrepareToProcessSquaddie(obj)) {
        return;
    }
    rl_iDeltaTime = updateRate;
    gSquadsSpeedScale = updateRate;
    gSquadsHitPart = -1;
    gCurrentSquaddie->visible = 0;
    gCurrentSquaddie->sightChecked = 0;
    if (gCurrentSquadron->state == 9) {
        if (!gCurrentSquaddie->b1_3) {
            gCurrentSquadron->objectFlag--;
        }
        rl_RemoveSquaddie(gSquadsObjectAC);
        return;
    }
    yaw = gSquadsObjectAC->segment.trans.rotation.x;
    if (gSquadsObjectC4 != NULL) {
        if (gSquadsObjectC4->behaviorId == 2) {
            Object *owner = ((SquadTargetHelper *) gSquadsObjectC4->racer)->owner;

            if (!((SquadTargetPlayer *) owner->racer)->mounted) {
                gSquadsObjectC4 = owner;
                gCurrentSquaddie->targetObj = gSquadsObjectC4;
            }
        } else if (gSquadsObjectC4->behaviorId == 1) {
            SquadTargetPlayer *player = (SquadTargetPlayer *) gSquadsObjectC4->racer;
            Object *mount = player->mount;

            if (player->mounted && mount != NULL) {
                gSquadsObjectC4 = mount;
                gCurrentSquaddie->targetObj = gSquadsObjectC4;
            }
        }
    }
    gCurrentSquaddie->unk4E++;
    if (gCurrentSquaddie->unk4A) {
        gCurrentSquaddie->unk4A--;
    }
    if (gCurrentSquaddie->bounceTimer) {
        gCurrentSquaddie->bounceTimer--;
    }
    if (gCurrentSquaddie->b13_4) {
        gCurrentSquaddie->b13_4--;
    }
    if (gCurrentSquaddie->b0_30) {
        gSquadsObjectAC->unk84 = 1;
        if (gSquadsObjectAC->unk4C->unk6 > 0) {
            f32 rate = gCurrentSquadron->unk2A * 0.0025f;

            if (rate < 1.0f) {
                rate = 1.0f;
            }
            gSquadsObjectAC->unk4C->unk6 -= rate * gSquadsSpeedScale;
            if (gSquadsObjectAC->unk4C->unk6 <= 0 && !gCurrentSquaddie->b3_3) {
                ((SquadHitFlags *) ((u8 *) gSquadsObjectAC->unk4C + 8))->weapon = 6;
                rl_SquaddiePassesAway(gSquadsObjectAC);
            }
        }
    }
    if (gCurrentSquaddie->flash != NULL) {
        objFreeObject(gCurrentSquaddie->flash);
        gCurrentSquaddie->flash = NULL;
    }
    if (gCurrentSquadron->state == 3 && (gSquadsObjectAC->segment.header->unk14 & 0x80) &&
        gCurrentSquaddie->targetObj != NULL &&
        (gCurrentSquaddie->targetObj->behaviorId == 1 || gCurrentSquaddie->targetObj->behaviorId == 2)) {
        rl_CheckLineOfSight(gSquadsObjectAC);
    }
    if (gCurrentSquadron->objectId == 0x8D) {
        rl_ReallyAddInterestingEvent((u32) gSquadsObjectAC + 1, gSquadsObjectAC->segment.trans.x_position,
                                     gSquadsObjectAC->segment.trans.y_position,
                                     gSquadsObjectAC->segment.trans.z_position, 1, 8, 0);
        rl_ReallyAddInterestingEvent((u32) gSquadsObjectAC, gSquadsObjectAC->segment.trans.x_position,
                                     gSquadsObjectAC->segment.trans.y_position,
                                     gSquadsObjectAC->segment.trans.z_position, 4, 9, 0);
    }
    if ((gCurrentSquadron->flags & 0x800) && !gCurrentSquadron->door && !gCurrentSquaddie->b3_3) {
        if (rl_trackVisibleBlocks[*(s16 *) &gSquadsObjectAC->segment.pad2C[2] + 1]) {
            gCurrentSquaddie->b1_0 = 1;
            gCurrentSquaddie->b2_7 = 0;
            gCurrentSquaddie->unk58 = 150;
        } else if (gCurrentSquaddie->b1_0) {
            gCurrentSquaddie->unk58--;
            if (!gCurrentSquaddie->unk58) {
                gCurrentSquaddie->b2_7 = 1;
            }
        }
    }
    if (gCurrentSquaddie->mission != 7) {
        event = squaddieSelectDetectedEvent();
        if (event != NULL) {
            source = (Object *) (event->source & ~3);
        respond:
            switch (event->unk7) {
                case 1:
                    if (source != NULL && source->behaviorId == 1 && gCurrentSquadron->state == 2 &&
                        (gCurrentSquadron->reaction & 1)) {
                        squadSetSharedTarget(source);
                    } else if (gCurrentSquadron->state == 2 && gCurrentSquadron->movement != 33 &&
                               gCurrentSquaddie->mission != 15) {
                        if (source == NULL || source->behaviorId != 1 || !gCurrentSquaddie->b3_3 ||
                            !gCurrentSquaddie->alerted) {
                            if (gCurrentSquaddie->pointIndex != (s16) (event - gSquadsPositions)) {
                                if (++gCurrentSquaddie->b8_7 >= 6) {
                                    event->unk7 = 4;
                                    goto respond;
                                }
                            }
                            rl_TryToSetMission(14, 15, 0, 0, 0);
                        }
                    }
                    break;
                case 2:
                case 8:
                    if ((gCurrentSquadron->state == 2 || gCurrentSquadron->state == 3) &&
                        (gCurrentSquadron->movement == 14 || gCurrentSquadron->movement == 15 ||
                         gCurrentSquadron->movement == 9 || gCurrentSquadron->movement == 10 ||
                         gCurrentSquadron->movement == 11)) {
                        if (gCurrentSquaddie->pointIndex != (s16) (event - gSquadsPositions)) {
                            if (++gCurrentSquaddie->b8_7 >= 6) {
                                event->unk7 = 4;
                                goto respond;
                            }
                        }
                        gCurrentSquaddie->unk4A = 0;
                        rl_TryToSetMission(14, 15, 0, 0, 0);
                    }
                    break;
                case 4:
                    if (gCurrentSquadron->state == 2 && !gCurrentSquaddie->alerted) {
                        gCurrentSquadron->state = 3;
                    }
                    break;
                case 5:
                    /* Retail always sets state 4. IDO register allocation suggests an
                     * unused test. The values are inferred from cases 2 and 8 and
                     * the same transition in mission 24, requested by case 9. */
                    if (gCurrentSquadron->state == 2 || gCurrentSquadron->state == 3) {
                    }
                    gCurrentSquadron->state = 4;
                    break;
                case 7:
                    gCurrentSquadron->unk33 = 33;
                    gCurrentSquadron->timer = 50;
                    break;
                case 9:
                    squaddieDetachConfiguredPart(gSquadsObjectAC);
                    gCurrentSquaddie->targetObj = source;
                    rl_TryToSetMission(14, 24, 0, 0, 0);
                    break;
            }
            gCurrentSquaddie->pointIndex = (s16) (event - gSquadsPositions);
        } else {
            gCurrentSquaddie->pointIndex = -1;
        }
    }
    rl_SquaddieLightAndAnimate(gSquadsObjectAC);
    if (gCurrentSquaddie->hitParts) {
        i = gSquadsPieces->count;
        while (i--) {
            if ((1 << gSquadsPieces->parts[i].bit) & gCurrentSquaddie->hitParts) {
                piece = &gSquadsPieces->parts[i];
                if (piece != NULL) {
                    SquadPieceSpawn debris;
                    Object *spawned;

                    debris.base.objectID = 0x36;
                    debris.base.size = sizeof(SquadPieceSpawn);
                    debris.base.flags = 0;
                    debris.base.x = 0;
                    debris.base.y = 0;
                    debris.base.z = 0;
                    debris.unkA = piece->unk4;
                    debris.unkB = piece->unk5;
                    debris.owner = obj;
                    debris.height = obj->segment.trans.y_position;
                    spawned = objSetupObject((LevelObjectEntryCommon *) &debris, 1);
                    if (spawned != NULL) {
                        spawned->segment.unk3C = 0;
                    }
                }
            }
        }
        gCurrentSquaddie->disabled |= gCurrentSquaddie->hitParts;
        gCurrentSquaddie->hitParts = 0;
    }
    if (gCurrentSquaddie->hitParts2) {
        i = gSquadsPieces->count;
        while (rl_FreeRAM > 0xC000 && i--) {
            if ((1 << gSquadsPieces->parts[i].bit) & gCurrentSquaddie->hitParts2) {
                SquadDebris debris;
                Object *spawned;
                Object *shot;
                f32 scale;

#ifdef VERSION_jpn
                if (gSquadsPieces->parts[i].unk2 == 2) {
                    gCurrentSquaddie->hitParts2 ^= 1 << gSquadsPieces->parts[i].bit;
                    continue;
                }
#endif
                instance = *(SquadModelInstance **) gSquadsObjectAC->sprites;
                if (!instance->model->unk2F) {
                    return;
                }
                shot = (Object *) gSquadsObjectAC->unk4C->unk3C;
                if (shot != NULL) {
                    scale = 3.0f / sqrtf(shot->segment.unk1C * shot->segment.unk1C +
                                         shot->segment.unk20 * shot->segment.unk20 +
                                         shot->segment.unk24 * shot->segment.unk24);
                    if (scale > 1000.0f) {
                        scale = 1000.0f;
                    }
                } else {
                    scale = 3.0f;
                }
                piece = &gSquadsPieces->parts[i];
                if (piece != NULL) {
                    if (piece->unk6 == 14) {
                        debris.base.objectID = 0x89;
                        debris.base.size = sizeof(SquadDebris);
                        debris.base.flags = 0;
                        debris.base.x = 0;
                        debris.base.y = 0;
                        debris.base.z = 0;
                        debris.unk10 = piece->unk4;
                        debris.unk11 = piece->unk5;
                        debris.owner = gSquadsObjectAC;
                        debris.unk12 = piece->unk2;
                        spawned = objSetupObject((LevelObjectEntryCommon *) &debris, 1);
                        if (spawned != NULL && shot != NULL) {
                            spawned->segment.unk1C = shot->segment.unk1C * scale;
                            spawned->segment.unk20 = shot->segment.unk20 * scale;
                            spawned->segment.unk24 = shot->segment.unk24 * scale;
                        }
                    } else {
                        rl_partModelObjEmitModelPart(obj, shot->segment.unk1C * scale, shot->segment.unk20 * scale,
                                                     shot->segment.unk24 * scale, piece->unk6);
                    }
                }
                gSquadsHitPart = i;
                gSquadsHitCount = mathRnd(2, 4);
            }
        }
        gCurrentSquaddie->disabled |= gCurrentSquaddie->hitParts2;
        gCurrentSquaddie->hitParts2 = 0;
    }
    if (gCurrentSquaddie->unkA6 < gSquadsObjectAC->unk4C->unk6) {
        gSquadsObjectAC->unk4C->unk6 = gCurrentSquaddie->unkA6;
    }
    if (gCurrentSquaddie->unkA6 != gSquadsObjectAC->unk4C->unk6) {
        gCurrentSquaddie->b8_7 = 5;
        if (gCurrentSquadron->objectId == 0xE6) {
            gCurrentSquaddie->hitParts3 |= 1 << (u8) obj->unk4C->unk31;
        } else {
            i = gSquadsPieces->count;
            while (i--) {
                if (gSquadsPieces->parts[i].unk1 == (u8) obj->unk4C->unk31) {
                    gCurrentSquaddie->hitParts3 |= 1 << gSquadsPieces->parts[i].unk7;
                    break;
                }
            }
        }
        if (gCurrentSquadron->state == 2) {
            gCurrentSquadron->state = 3;
            gCurrentSquaddie->yawOffset = 0;
        }
        gCurrentSquaddie->unkA6 = gSquadsObjectAC->unk4C->unk6;
        if (gCurrentSquaddie->unkA6 <= 0) {
            SquadVoice *voice = &gSquadsVoices[gSquadsBaddyIndex];

            sound = voice->death;
            if (sound) {
                count = voice->deathCount;
                if (gCurrentSquaddie->sound != NULL) {
                    amSndStopXYZ(gCurrentSquaddie->sound);
                }
                amSndPlayXYZ(mathRnd(0, count - 1) + sound, gSquadsObjectAC->segment.trans.x_position,
                             gSquadsObjectAC->segment.trans.y_position, gSquadsObjectAC->segment.trans.z_position, 4,
                             &gCurrentSquaddie->sound);
            }
            if (gCurrentSquaddie->b3_3) {
                rl_mainSetTribalStatus(gCurrentSquadron->id, 2);
                rl_instShowBearBar();
            }
            if (!(gCurrentSquadron->flags & 4) && gCurrentSquadron->objectId != 0x2CE) {
                rl_levelSetObjectFlag(gCurrentSquaddie->objectFlag);
            }
        } else if (!gCurrentSquaddie->b0_30) {
            SquadVoice *voice = &gSquadsVoices[gSquadsBaddyIndex];

            sound = voice->hurt;
            if (sound) {
                count = voice->hurtCount;
                if (gCurrentSquaddie->sound != NULL) {
                    amSndStopXYZ(gCurrentSquaddie->sound);
                }
                amSndPlayXYZ(mathRnd(0, count - 1) + sound, gSquadsObjectAC->segment.trans.x_position,
                             gSquadsObjectAC->segment.trans.y_position, gSquadsObjectAC->segment.trans.z_position, 4,
                             &gCurrentSquaddie->sound);
            }
        }
        maxHealth = gCurrentSquadron->unk2A >> 3;
        if (maxHealth > 0xA00) {
            maxHealth = 0xA00;
        }
        if (maxHealth < 0x100) {
            if (gCurrentSquadron->unk2A == 0x100) {
                maxHealth = -0x8000;
            } else {
                maxHealth = 0x100;
            }
        }
        minHealth = -(gCurrentSquadron->unk2A >> 3);
        if (minHealth < -0xA00) {
            minHealth = -0xA00;
        }
        if (minHealth > -0x200) {
            minHealth = -0x200;
        }
        if (gCurrentSquaddie->unkA6 > minHealth && gCurrentSquaddie->unkA6 <= maxHealth &&
            (gSquadsPieces->b27_4 || gCurrentSquadron->objectId == 0x112) && !gCurrentSquaddie->b0_30) {
            gCurrentSquaddie->unkA6 = maxHealth + 1;
            gSquadsObjectAC->unk4C->unk6 = gCurrentSquaddie->unkA6;
        }
        if (gCurrentSquaddie->unkA6 <= 0) {
            s32 level = 0;

            switch (gCurrentSquadron->objectId) {
                case 0x144:
                    level = 0x178;
                    break;
                case 0x67:
                    level = 0x172;
                    break;
            }
            if (level) {
                rl_squadsChangeLevel(level, rl_objTvTimes(30));
            }
        }
        if (gCurrentSquaddie->unkA6 <= minHealth && gCurrentSquadron->objectId != 0x144) {
            squaddieBurstIntoPieces(gSquadsObjectAC);
            rl_squadsKillSquaddie(gSquadsObjectAC);
            return;
        }
        if (gCurrentSquaddie->unkA6 <= 0) {
            gSquadsObjectAC->pad8C[0x13] = 3;
            if (!gCurrentSquaddie->b0_30 && !gCurrentSquaddie->electrified) {
                rl_SquaddieBodyPartHit(gSquadsObjectAC);
            }
            if (gCurrentSquaddie->b2_4) {
                gCurrentSquaddie->b2_4 = 0;
                gCurrentSquaddie->b1_2 = 1;
                gCurrentSquaddie->b0_26 = 1;
            }
            if (gCurrentSquadron->unk34 & 3) {
                direction = gSquadsObjectAC->segment.trans.rotation.x;
                if ((gCurrentSquadron->unk34 & 3) == 2 ||
                    ((gCurrentSquadron->unk34 & 3) == 3 && !gSquadsObjectAC->unk4C->unk8_29)) {
                    direction -= 0x8000;
                }
                squaddieAccelerateAlongAngle(direction, 10.0f);
                gSquadsObjectAC->segment.unk20 += 5.0f;
                squaddieSyncMotionFromVelocity(gSquadsObjectAC);
                gCurrentSquaddie->b1_2 = 1;
                gCurrentSquaddie->b0_26 = 1;
            }
            gCurrentSquaddie->missionMode = 0;
            rl_TryToSetAnim(12, 33, 0, 0);
            if (gCurrentSquaddie->unk4B == 13) {
                gCurrentSquaddie->unk4B = 12;
            }
            switch (gSquadsPieces->unk2A) {
                case 1:
                    gSquadsObjectAC->segment.unk20 += 14.0f;
                    if (gCurrentSquadron->objectId == 0x150) {
                        gCurrentSquaddie->spin[0] = mathRnd(-3000, 3000);
                        gCurrentSquaddie->spin[1] = mathRnd(-350, 350);
                        gCurrentSquaddie->spin[2] = 0;
                    } else {
                        gCurrentSquaddie->spin[0] = mathRnd(-3000, 3000);
                        gCurrentSquaddie->spin[1] = mathRnd(-3000, 3000);
                        gCurrentSquaddie->spin[2] = mathRnd(-3000, 3000);
                    }
                    gSquadsObjectAC->unk84 |= 2;
                    break;
                case 5:
                    rl_squadsElectrocuteSquaddie(gSquadsObjectAC);
                    gCurrentSquaddie->missionArgs[2] = rl_objTvTimes(mathRnd(60, 90));
                    break;
            }
        } else if (gCurrentSquaddie->unkA6 <= maxHealth && squaddieChooseAnimForState(37, 1) != -1) {
            gSquadsObjectAC->pad8C[0x13] = 3;
            if (!gCurrentSquaddie->b0_30 && !gCurrentSquaddie->electrified) {
                rl_SquaddieBodyPartHit(gSquadsObjectAC);
            }
            if (rl_TryToSetMission(10, 12, 0, 0, 0)) {
                if (updateRate < 4) {
                    SquadFlash stars;

                    stars.base.objectID = 0x1B2;
                    stars.base.x = gSquadsObjectAC->segment.trans.x_position;
                    stars.base.y = gSquadsObjectAC->segment.trans.y_position + 50.0f;
                    stars.base.z = gSquadsObjectAC->segment.trans.z_position;
                    stars.unkB = 64;
                    spawned = objSetupObject((LevelObjectEntryCommon *) &stars, 1);
                    if (spawned != NULL) {
                        spawned->segment.unk3C = 0;
                        *(Object **) spawned->pad8C = gSquadsObjectAC;
                    }
                }
                rl_TryToSetAnim(13, 37, 0, 0);
                gCurrentSquaddie->b2_0 = 1;
            }
        } else {
            s32 part;

            for (part = 0; part < gSquadsPieces->count; part++) {
                if (gSquadsPieces->parts[part].unk1 == (u8) obj->unk4C->unk31) {
                    gSquadsHitPart = part;
                    gSquadsHitCount = 1;
                    break;
                }
            }
            if (((SquadHitFlags *) ((u8 *) gSquadsObjectAC->unk4C + 8))->flag || !gCurrentSquaddie->b3_3) {
                if ((u8) gSquadsObjectAC->unk4C->unk31 < 10) {
                    rl_TryToSetAnim(10, (u8) gSquadsObjectAC->unk4C->unk31 + 22, 22, 0);
                }
            }
        }
    }
    if (gCurrentSquaddie->electrified) {
        gSquadsObjectAC->pad8C[0x13] = 2;
    }
    if (gCurrentSquaddie->unkA6 <= 0) {
        rl_TryToUpdateAnim(12, 1.0f);
        switch (gSquadsPieces->unk2A) {
            case 0:
                rl_squadsKillSquaddie(gSquadsObjectAC);
                break;
            case 1:
                gSquadsObjectAC->segment.unk1C *= 0.99f;
                gSquadsObjectAC->segment.unk20 -= 1.0f;
                gSquadsObjectAC->segment.unk24 *= 0.99f;
                gSquadsObjectAC->segment.trans.rotation.x += gCurrentSquaddie->spin[0];
                gSquadsObjectAC->segment.trans.rotation.y += gCurrentSquaddie->spin[1];
                gSquadsObjectAC->segment.trans.rotation.z += gCurrentSquaddie->spin[2];
                gSquadsObjectAC->unk84 |= 2;
                squaddieApplyMovement(gSquadsObjectAC);
                radius = ((SquadObjectHeader *) obj->segment.header)->collision->radius;
                rl_trackMakePolylist(1, &gCurrentSquaddie->previous, &gSquadsObjectAC->segment.trans.position, &radius,
                                     0xCE000000, 0, 0);
                if (rl_trackGetIntersect(obj, &gCurrentSquaddie->previous, &gSquadsObjectAC->segment.trans.position,
                                         radius, ((SquadObjectHeader *) obj->segment.header)->collision->surface, &hit)) {
                    crash.base.size = sizeof(SquadCrashSpawn);
                    crash.base.flags = 0;
                    crash.base.x = gSquadsObjectAC->segment.trans.x_position;
                    crash.base.y = gSquadsObjectAC->segment.trans.y_position;
                    crash.base.z = gSquadsObjectAC->segment.trans.z_position;
                    crash.unkC = 0;
                    if (hit.normal[1] > 0.9f) {
                        crash.base.objectID = 0x10B;
                    } else {
                        crash.base.objectID = 0x17F;
                    }
                    crash.unkA = 15;
                    crash.unkB = 128;
                    spawned = objSetupObject((LevelObjectEntryCommon *) &crash, 1);
                    if (spawned != NULL) {
                        spawned->segment.unk3C = 0;
                    }
                    rl_explosionAddBlast(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                         obj->segment.trans.z_position, 60.0f, 80.0f, 0.5f, 100, NULL);
                    rl_squadsKillSquaddie(gSquadsObjectAC);
                    amSndPlayXYZ(34, gSquadsObjectAC->segment.trans.x_position, gSquadsObjectAC->segment.trans.y_position,
                                 gSquadsObjectAC->segment.trans.z_position, 4, NULL);
                }
                break;
            case 4:
                if (gCurrentSquaddie->unkA6 <= 0 && !gCurrentSquaddie->unk55 &&
                    rl_GetAnimData(gSquadsObjectAC)->unk2 == 53) {
                    gCurrentSquaddie->unk55 = 1;
                }
                if (gCurrentSquaddie->unk55) {
                    if ((i = gCurrentSquaddie->unk55) > 255 - rl_iDeltaTime * 2) {
                        rl_squadsKillSquaddie(gSquadsObjectAC);
                    } else {
                        gCurrentSquaddie->unk55 += rl_iDeltaTime * 2;
                    }
                }
                if (((gCurrentSquadron->unk34 & 3) || gCurrentSquaddie->b0_26) && !gCurrentSquaddie->b0_25) {
                    squaddieApplyMovement(gSquadsObjectAC);
                }
                break;
            case 5:
                if (gCurrentSquaddie->missionArgs[2] < rl_iDeltaTime) {
                    gSquadsObjectAC->unk4C->unk6 = -1000;
                    rl_explosionStart(2, gSquadsObjectAC->segment.trans.x_position,
                                      gSquadsObjectAC->segment.trans.y_position,
                                      gSquadsObjectAC->segment.trans.z_position, 100, NULL);
                } else {
                    gCurrentSquaddie->missionArgs[2] -= rl_iDeltaTime;
                }
                break;
        }
        squaddieUpdateParticleTriggers();
        return;
    }
    if (gCurrentSquadron->state == 8 ||
        (gCurrentSquadron->range &&
         rl_GetRange2D(gSquadsFallbackTarget->segment.trans.x_position, gSquadsFallbackTarget->segment.trans.z_position,
                       gSquadsObjectAC->segment.trans.x_position,
                       gSquadsObjectAC->segment.trans.z_position) > gCurrentSquadron->range)) {
        rl_UpdateOrSetAnim(0, 1.0f, 1);
        return;
    }
    if (gCurrentSquadron->unk33 == 25) {
        gSquadsPointX = gSquadsObjectAC->segment.trans.x_position;
        gSquadsPointY = gSquadsObjectAC->segment.trans.y_position;
        gSquadsPointZ = gSquadsObjectAC->segment.trans.z_position;
    } else if (gCurrentSquaddie->mission && gSquadsMissionMovers[gCurrentSquaddie->mission] != NULL) {
        gSquadsMissionMovers[gCurrentSquaddie->mission](gSquadsObjectAC, &gSquadsPointX, &gSquadsPointY, &gSquadsPointZ);
        GetFormationInfo(gSquadsSquadObject, &gSquadsBss008[0], &gSquadsBss008[1], &rl_squadsBehaviour);
    } else {
        rl_squadsGetFormationPosition(gSquadsSquadObject, gCurrentSquaddie->index, &gSquadsPointX, &gSquadsPointY,
                                      &gSquadsPointZ);
    }
    gCurrentSquaddie->b3_2 = 0;
    if (gCurrentSquadron->movement == 6 &&
        !rl_IsPointInRegionIdx(gSquadsObjectC4->segment.trans.x_position, gSquadsObjectC4->segment.trans.z_position,
                               gCurrentSquadron->region)) {
        gSquadsPointX = gSquadsObjectAC->segment.trans.x_position;
        gSquadsPointY = gSquadsObjectAC->segment.trans.y_position;
        gSquadsPointZ = gSquadsObjectAC->segment.trans.z_position;
        gCurrentSquaddie->b3_2 = 1;
    }
    gSquadsSpeedDelta = rl_GetRangeSquared2D(gSquadsPointX, gSquadsPointZ, gSquadsObjectAC->segment.trans.x_position,
                                             gSquadsObjectAC->segment.trans.z_position);
    if (gSquadsSpeedDelta >= 50.0f || gCurrentSquaddie->b7_0) {
        gSquadsMoveAngle = Arctanf(gSquadsPointX - gSquadsObjectAC->segment.trans.x_position,
                                   gSquadsPointZ - gSquadsObjectAC->segment.trans.z_position) - 0x8000;
    } else {
        gSquadsMoveAngle = gSquadsObjectAC->segment.trans.rotation.x;
    }
    gSquadsTargetYaw = gSquadsMoveAngle;
    if (gSquadsObjectC4 != NULL) {
        gSquadsTargetRange = rl_GetRange2D(gSquadsObjectC4->segment.trans.x_position,
                                           gSquadsObjectC4->segment.trans.z_position,
                                           gSquadsObjectAC->segment.trans.x_position,
                                           gSquadsObjectAC->segment.trans.z_position);
    } else {
        gSquadsTargetRange = 0.0f;
    }
    if (gCurrentSquaddie->mission == 19) {
        gSquadsTargetYaw = gCurrentSquaddie->heading - 0x8000;
        gSquadsObjectAC->segment.trans.rotation.x = gSquadsTargetYaw;
    } else {
        gCurrentSquaddie->b6_6 = 0;
        gSquadsTargetYaw = squaddieChooseFacingAngle(gSquadsSpeedDelta * 0.0001f, gSquadsPointX, gSquadsPointZ);
        if (!gCurrentSquaddie->b6_6) {
            s16 aim;

            if ((gCurrentSquadron->state == 3 && rl_CheckLineOfSight(gSquadsObjectAC)) ||
                (gCurrentSquadron->movement == 17 && !gCurrentSquaddie->b3_3) ||
                (gCurrentSquaddie->state >= 5 && gCurrentSquaddie->state < 8)) {
                squaddieGetTargetYawAndRange(gSquadsObjectAC, gCurrentSquaddie->targetObj, &aim, NULL, NULL, NULL,
                                                NULL, NULL);
            } else {
                aim = gSquadsTargetYaw;
            }
            gCurrentSquaddie->yawOffset = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x, aim);
        }
    }
    gSquadsSpeedDelta = sqrtf(gSquadsSpeedDelta);
    rl_runlinkEnsureJumpIsValid((void **) &gSquadsUpdates[gSquadsBaddyIndex]);
    if (gCurrentSquadron->movement != 11 && gSquadsUpdates[gSquadsBaddyIndex] != NULL) {
        gSquadsUpdates[gSquadsBaddyIndex](gSquadsObjectAC);
    }
    if (gCurrentSquaddie->b2_3) {
        squaddieTurnToYawSmoothly();
        squaddieApplyGravityAndLand();
    } else if ((gCurrentSquaddie->b0_26 && (!gSquadsPieces->b26_1 || gCurrentSquaddie->unkA6 <= 0)) ||
               gCurrentSquaddie->b0_28) {
        squaddieApplyGravityAndLand();
    } else {
        switch (gSquadsPieces->unk2B) {
            case 0:
                squaddieMoveWithCappedTurn();
                break;
            case 1:
                squaddieMoveOnGround();
                break;
            case 4:
                squaddieMoveWithGradualTurn();
                break;
            case 5:
                squaddieMoveWithSmoothAccel();
                break;
            case 6:
                switch (gSquadsBaddyIndex) {
                    case 50:
                        squaddieMoveForwardStrongAccel();
                        break;
                    case 23:
                        squaddieMoveDragonfly();
                        break;
                    case 38:
                        squaddieMoveFloater();
                        break;
                    case 53:
                        squaddieMoveForwardGradualTurn();
                        break;
                }
                break;
            case 2:
            case 3:
                break;
        }
    }
    if (gCurrentSquaddie->unkA6 <= 0 || gCurrentSquaddie->mission == 12) {
        gCurrentSquaddie->yawOffset = 0;
    }
    if (gCurrentSquaddie->yawOffset > 27000) {
        gCurrentSquaddie->yawOffset = 27000;
    } else if (gCurrentSquaddie->yawOffset < -27000) {
        gCurrentSquaddie->yawOffset = -27000;
    }
    if (gCurrentSquaddie->turnOffset != gCurrentSquaddie->yawOffset) {
        f32 step = gSquadsPieces->turnStep << gCurrentSquaddie->unk9;

        gCurrentSquaddie->turnRate +=
            rl_GetSmoothAcceleration(gCurrentSquaddie->yawOffset - gCurrentSquaddie->turnOffset,
                                     2.0f * gCurrentSquaddie->turnRate + gCurrentSquaddie->turnSpeed, step);
        gCurrentSquaddie->turnOffset += gCurrentSquaddie->turnRate * gSquadsSpeedScale * 0.5f;
    }
    if (gCurrentSquaddie->targetObj != NULL) {
        angle = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x,
                                 (s16) Arctanf(gSquadsObjectAC->segment.trans.x_position - gCurrentSquaddie->targetObj->segment.trans.x_position,
                                               gSquadsObjectAC->segment.trans.z_position - gCurrentSquaddie->targetObj->segment.trans.z_position));
    } else {
        angle = 0;
    }
    switch (gCurrentSquaddie->unk4B) {
        case 1: {
            f32 rate = rl_mathDiffAngle(gSquadsObjectAC->segment.trans.rotation.x, yaw) * -0.005f;

            if (rate < 7.0f) {
                rate = 7.0f;
            }
            if (rl_TryToUpdateAnim(1, rate) && angle > -0x1900 && angle < 0x1900) {
                gCurrentSquaddie->unk4B = 0;
                gCurrentSquaddie->b8_3 = 0;
            }
            break;
        }
        case 8:
            rl_TryToUpdateAnim(8, gCurrentSquaddie->speed > 1.0f ? gCurrentSquaddie->speed : 1.0f);
            break;
        case 11:
            rl_TryToUpdateAnim(11, mathRnd(0, 200) * 0.01f);
            break;
        case 10:
            if (rl_TryToUpdateAnim(10, 1.0f)) {
                gCurrentSquaddie->unk4B = 0;
                if (!gCurrentSquaddie->b0_30 && gSquadsPieces->b27_5) {
                    rl_ClearMissionFields(1, 0);
                    gCurrentSquaddie->b0_29 = 0;
                    gCurrentSquaddie->alerted = 1;
                }
            }
            break;
        case 13:
            rl_TryToUpdateAnim(13, 1.0f);
            break;
        case 5:
            if (rl_TryToUpdateAnim(5, 1.0f)) {
                gCurrentSquaddie->unk4B = 0;
            }
            break;
        case 6:
            if (rl_TryToUpdateAnim(6, 1.0f)) {
                gCurrentSquaddie->unk4B = 0;
                if (gCurrentSquaddie->mission == 5) {
                    rl_ClearMissionFields(1, mathRnd(gCurrentSquadron->delayMin, gCurrentSquadron->delayMax));
                    if (!(gCurrentSquadron->flags & 0x4000) && mathRnd(1, 3) == 1 &&
                        (angle < -0x1900 || angle > 0x1900)) {
                        gCurrentSquaddie->b8_3 = 1;
                    }
                }
            }
            break;
        case 0:
            speed = 1.0f;
            if (gCurrentSquaddie->b0_26 && !gSquadsPieces->b26_1) {
                if (gCurrentSquaddie->b13_0 < 10) {
                    gCurrentSquaddie->b13_0++;
                }
            } else {
                gCurrentSquaddie->b13_0 = 0;
            }
            if (gCurrentSquaddie->b2_4) {
                anim = 17;
            } else if (gCurrentSquaddie->b0_26 && gCurrentSquaddie->b13_0 == 10 && !gSquadsPieces->b26_1) {
                anim = 20;
            } else if (gCurrentSquaddie->tracking && !gCurrentSquaddie->b3_4) {
                anim = 1;
            } else if (gCurrentSquaddie->b3_2) {
                anim = 38;
            } else if (gCurrentSquadron->movement == 10) {
                anim = 34;
            } else if (gCurrentSquadron->movement == 14) {
                anim = 40;
            } else if (gCurrentSquadron->movement == 15) {
                anim = 39;
            } else if (gCurrentSquaddie->mission == 15) {
                anim = 3;
            } else if (gCurrentSquadron->movement == 11) {
                anim = 32;
            } else if (gCurrentSquaddie->speed < 1.0f) {
                if (gCurrentSquadron->objectId == 0x97) {
                    anim = 11;
                } else if (gCurrentSquaddie->b3_3 && gCurrentSquadron->reaction == 2 &&
                           rl_CheckLineOfSight(gSquadsObjectAC)) {
                    if (gCurrentSquadron->objectId != 0x70) {
                        squaddieDetachConfiguredPart(gSquadsObjectAC);
                    }
                    anim = 8;
                } else {
                    anim = 1;
                }
                if (gCurrentSquadron->state == 3 && squaddieChooseAnimForState(42, 1) != -1 &&
                    gCurrentSquadron->movement == 17 && gCurrentSquaddie->mission != 13) {
                    anim = 42;
                    gSquadsObjectAC->segment.unk1C = 0.0f;
                    gSquadsObjectAC->segment.unk24 = 0.0f;
                    squaddieSyncMotionFromVelocity(gSquadsObjectAC);
                }
                if (!(gCurrentSquadron->flags & 0x4000) && gCurrentSquaddie->targetObj != NULL &&
                    gCurrentSquaddie->alerted) {
                    turn = 0;
                    if (gCurrentSquadron->movement != 17) {
                        if (gSquadsPieces->b26_3) {
                            if ((gCurrentSquaddie->b7_2 && !gCurrentSquaddie->b7_4 && !gCurrentSquaddie->b7_3) ||
                                gCurrentSquaddie->b8_3) {
                                turn = 1;
                            }
                        } else if (angle < -0x1900 || angle > 0x1900) {
                            turn = 1;
                        }
                    }
                    if (turn && rl_GetAnimData(gSquadsObjectAC)->b4_1) {
                        rl_TryToSetAnim(1, angle > 0 ? 9 : 10, 11, 13);
                        gCurrentSquaddie->b8_3 = 0;
                    }
                }
            } else if (gCurrentSquadron->state == 3 || gCurrentSquadron->state == 4 ||
                       (gCurrentSquadron->state == 1 && (gCurrentSquadron->flags & 0x40))) {
                if (gCurrentSquadron->objectId == 0x121) {
                    anim = 11;
                } else if (squaddieChooseAnimForState(14, 1) == -1) {
                    anim = 13;
                } else {
                    anim = 14;
                }
                speed = gCurrentSquaddie->speed;
            } else if (gCurrentSquaddie->b0_30 || gCurrentSquadron->movement == 8) {
                anim = 15;
                speed = gCurrentSquaddie->speed;
            } else {
                anim = 11;
                speed = gCurrentSquaddie->speed;
            }
            rl_UpdateOrSetAnim(0, speed, anim);
            break;
    }
    squaddieSelectDueShots();
    x = gSquadsObjectAC->segment.trans.x_position;
    y = gSquadsObjectAC->segment.trans.y_position;
    z = gSquadsObjectAC->segment.trans.z_position;
    squaddieApplyMovement(gSquadsObjectAC);
    x -= gSquadsObjectAC->segment.trans.x_position;
    y -= gSquadsObjectAC->segment.trans.y_position;
    z -= gSquadsObjectAC->segment.trans.z_position;
    if (rl_squadsBehaviour == 8) {
        if (x < 0.0001f && x > -0.0001f && y < 1.0f && y > -1.0f && z < 0.0001f && z > -0.0001f) {
            gCurrentSquaddie->unk17++;
            if (gCurrentSquaddie->unk17 == 50) {
                gCurrentSquaddie->b1_6 = 1;
            }
        } else {
            gCurrentSquaddie->unk17 = 0;
        }
    }
    angle = gSquadsObjectAC->segment.trans.rotation.z;
    if (!gCurrentSquaddie->tracking || gCurrentSquaddie->b3_4) {
        switch (gSquadsPieces->unk2C) {
            case 0: {
                f32 deltaX = speedX - gSquadsObjectAC->segment.unk1C;
                f32 deltaZ;

                x = deltaX * deltaX * gSquadsPieces->tilt;
                deltaZ = speedZ - gSquadsObjectAC->segment.unk24;
                z = deltaZ * deltaZ * gSquadsPieces->tilt;
                if (speedX < gSquadsObjectAC->segment.unk1C) {
                    x = -x;
                }
                if (speedZ < gSquadsObjectAC->segment.unk24) {
                    z = -z;
                }
                if (x > gSquadsPieces->maxTilt) {
                    x = gSquadsPieces->maxTilt;
                } else if (x < -gSquadsPieces->maxTilt) {
                    x = -gSquadsPieces->maxTilt;
                }
                if (z > gSquadsPieces->maxTilt) {
                    z = gSquadsPieces->maxTilt;
                } else if (z < -gSquadsPieces->maxTilt) {
                    z = -gSquadsPieces->maxTilt;
                }
                sine = Sinf(gSquadsObjectAC->segment.trans.rotation.x);
                cosine = Cosf(gSquadsObjectAC->segment.trans.rotation.x);
                gSquadsObjectAC->segment.trans.rotation.y +=
                    ((s16) ((-sine * x - cosine * z) * gSquadsPieces->tiltScale) -
                     gSquadsObjectAC->segment.trans.rotation.y) >> 3;
                gSquadsObjectAC->segment.trans.rotation.z +=
                    ((s16) ((cosine * x - sine * z) * gSquadsPieces->tiltScale) -
                     gSquadsObjectAC->segment.trans.rotation.z) >> 3;
                break;
            }
            case 1:
                if (gCurrentSquaddie->unkA6) {
                    gSquadsObjectAC->segment.trans.rotation.y = gCurrentSquaddie->speed * gSquadsPieces->tiltScale;
                    gSquadsObjectAC->segment.trans.rotation.z = 0;
                }
                break;
        }
    }
    if (gCurrentSquaddie->b3_5) {
        gSquadsObjectAC->segment.trans.rotation.z = angle;
    }
    if ((gCurrentSquaddie->b0_28 && gCurrentSquaddie->unk17) || gCurrentSquaddie->b2_3) {
        if (gCurrentSquaddie->b0_28) {
            gCurrentSquaddie->unk17--;
            if (!gCurrentSquaddie->unk17) {
                gCurrentSquaddie->b0_28 = 0;
            }
        }
        if (gSquadsPieces->unk2C != 1) {
            gSquadsObjectAC->segment.trans.rotation.y =
                Arctanf(gSquadsObjectAC->segment.unk20,
                        sqrtf(gSquadsObjectAC->segment.unk1C * gSquadsObjectAC->segment.unk1C +
                              gSquadsObjectAC->segment.unk24 * gSquadsObjectAC->segment.unk24));
        }
    }
    if (gSquadsHitPart != -1 && !gCurrentSquaddie->b0_30 && !gCurrentSquaddie->b8_1) {
        squaddieEmitBloodSpurts(gSquadsHitPart, gSquadsHitCount);
    }
    if (!gCurrentSquaddie->electrified && gCurrentSquaddie->b8_1) {
        gCurrentSquaddie->b8_1--;
    }
    squaddieUpdateParticleTriggers();
    if (gCurrentSquadron->objectId == 0xBD) {
        Object **projectile = &gCurrentSquaddie->projectile;

        if (*projectile != NULL) {
            rl_squadsGetChildPolyPosition(0, &x, &y, &z);
            (*projectile)->segment.trans.x_position = x;
            (*projectile)->segment.trans.y_position = y;
            (*projectile)->segment.trans.z_position = z;
        }
    }
    if (gCurrentSquaddie->b2_2) {
        squaddieFireQueuedWeapons();
        gCurrentSquaddie->b2_2 = 0;
    }
}

extern s32 rl_SquaddieGrowlTimer;
s32 rl_BaddyTypeToIndex(s32);
f32 rl_GetRangeSquared(f32, f32, f32, f32, f32, f32);
f32 rl_alCents2Ratio(s32);
void rl_amSndSetXYZ(SoundMask *, f32, f32, f32);
void rl_amSndSetPitchXYZ(SoundMask *, u8);
s32 rl_squadsPrepareToProcessSquaddie(Object *);
void rl_squadsGetChildPolyPosition(s32 index, f32 *x, f32 *y, f32 *z);
void rl_objCreateBonusItem(f32, f32, f32, u8);
void rl_FatBobPhaseChange(Object *, s32);
void rl_SlugBossPhaseChange(Object *, s32);
Object **rl_squadsGetSquadronList(s32 *);
Object *rl_objGetPlayerNo(s32);

void squadUpdateMovingSound(void) {
    Object *obj;
    f32 best = 5000000000.0f;
    s32 type;
    s32 nearestType;
    Object *nearest = NULL;
    s32 sound;
    FormationSquaddie *squaddie;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 speed;
    s32 cents;
    f32 distance;
    f32 ratio;

    type = gCurrentSquadron->objectId;
    if (type == 0x2B || type == 0x2D || type == 0x54 || type == 0x6D || type == 0x83 || type == 0x150 ||
        type == 0x152) {
        obj = gCurrentSquadron->leader;
        while (obj != NULL) {
            squaddie = (FormationSquaddie *) obj->racer;
            if (squaddie->unkA6 > 0) {
                distance = rl_GetRangeSquared(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                              obj->segment.trans.z_position,
                                              gSquadsFallbackTarget->segment.trans.x_position,
                                              gSquadsFallbackTarget->segment.trans.y_position,
                                              gSquadsFallbackTarget->segment.trans.z_position);
                if (distance < best) {
                    best = distance;
                    nearest = obj;
                    nearestType = type;
                }
            }
            obj = squaddie->next;
        }
        if (nearest != NULL) {
            sound = gSquadsVoices[rl_BaddyTypeToIndex(nearestType)].movingSound;
            if (sound != 0) {
                if (gCurrentSquadron->sound == NULL) {
                    amSndPlayXYZ(sound, nearest->segment.trans.x_position, nearest->segment.trans.y_position,
                                 nearest->segment.trans.z_position, 1, &gCurrentSquadron->sound);
                } else {
                    rl_amSndSetXYZ(gCurrentSquadron->sound, nearest->segment.trans.x_position,
                                   nearest->segment.trans.y_position, nearest->segment.trans.z_position);
                }
                if (gCurrentSquadron->sound != NULL) {
                    dx = nearest->segment.trans.x_position - gSquadsFallbackTarget->segment.trans.x_position;
                    dy = nearest->segment.trans.y_position - gSquadsFallbackTarget->segment.trans.y_position;
                    dz = nearest->segment.trans.z_position - gSquadsFallbackTarget->segment.trans.z_position;
                    distance = sqrtf(dx * dx + dy * dy + dz * dz);
                    speed = (gCurrentSquadron->soundDistance - distance) / gSquadsSpeedScale;
                    if (speed > 15.0f) {
                        speed = 15.0f;
                    } else if (speed < -15.0f) {
                        speed = -15.0f;
                    }
#ifdef VERSION_jpn
                    if (speed == 10.0f) {
                        speed = 10.1f;
                    }
#endif
                    cents = (10.0f + speed) / (10.0f - speed) * 165.0f;
                    ratio = rl_alCents2Ratio(cents);
                    ratio = rl_alCents2Ratio(cents);
                    gCurrentSquadron->soundPitch += (ratio - gCurrentSquadron->soundPitch) * 0.5f;
                    if (gCurrentSquadron->soundPitch > 2.0f) {
                        gCurrentSquadron->soundPitch = 2.0f;
                    } else if (gCurrentSquadron->soundPitch < 0.2f) {
                        gCurrentSquadron->soundPitch = 0.2f;
                    }
                    gCurrentSquadron->soundDistance = distance;
                    ratio = gCurrentSquadron->soundPitch * 100.0f;
                    rl_amSndSetPitchXYZ(gCurrentSquadron->sound, ratio);
                }
            }
        } else if (gCurrentSquadron->sound != NULL) {
            amSndStopXYZ(gCurrentSquadron->sound);
        }
    }
}

void SquaddieAnimEventHandler(Object *obj, u16 event) {
    s32 sound = -1;
    s32 range = 0;
    f32 x;
    f32 y;
    f32 z;

    if (!rl_squadsPrepareToProcessSquaddie(obj)) {
        return;
    }
    if (event == 4U && gCurrentSquaddie->b3_3) {
        obj->unk84 = 4;
        return;
    }
    switch (gCurrentSquadron->objectId) {
        case 0x66:
            switch (event) {
                case 1:
                    obj->unk84 = 0x10;
                    break;
                case 2:
                    obj->unk84 = 0x20;
                    sound = 15;
                    range = 2;
                    break;
                case 3:
                    obj->unk84 = 0;
                    break;
            }
            break;
        case 0x97:
            rl_squadsGetChildPolyPosition(0, &x, &y, &z);
            rl_objCreateBonusItem(x, y, z, 20);
            return;
        case 0x11C:
            sound = 210;
            break;
        case 0x90:
            if (event == 1) {
                sound = 210;
            } else {
                sound = 15;
                range = 2;
            }
            break;
        case 0xA5:
            if (event == 1) {
                sound = -1;
            }
            break;
        case 0xE1:
            sound = event + 254;
            break;
        case 0x5F:
        case 0x78:
        case 0x8C:
        case 0x8D:
        case 0x99:
        case 0x9C:
        case 0x121:
        case 0x12F:
            sound = 341;
            range = 9;
            break;
        case 0x144:
            rl_FatBobPhaseChange(obj, event);
            return;
        case 0x67:
            rl_SlugBossPhaseChange(obj, event);
            return;
    }
    if (sound != -1) {
        if (range) {
            sound += mathRnd(0, range);
        }
        amSndPlayXYZ(sound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                     obj->segment.trans.z_position, 4, NULL);
    }
}

void squadUpdateGrowls(s32 updateRate) {
    s32 range;
    s32 sound;
    Object *obj;
    Object *nearest;
    FormationSquaddie *squaddie;
    FormationSquadron *squadron;
    FormationSquadron *nearestSquadron;
    Object *player;
    Object *squad;
    FormationSquaddie *growler;
    s32 found;
    s32 skip;
    s32 count;
    Object **squads = rl_squadsGetSquadronList(&count);

    if (rl_SquaddieGrowlTimer < updateRate) {
#ifdef VERSION_pal
        rl_SquaddieGrowlTimer = mathRnd(200, 300);
#else
        rl_SquaddieGrowlTimer = mathRnd(240, 360);
#endif
        skip = mathRnd(0, 5);
        nearest = NULL;
        player = rl_objGetPlayerNo(0);
        found = 0;
        while (count--) {
            squad = squads[count];
            squadron = (FormationSquadron *) squad->racer;
            obj = squadron->leader;
            while (obj != NULL && !found) {
                squaddie = (FormationSquaddie *) obj->racer;
                if (!obj->unkA0) {
                    if (rl_GetRangeSquared(player->segment.trans.x_position, player->segment.trans.y_position,
                                           player->segment.trans.z_position, obj->segment.trans.x_position,
                                           obj->segment.trans.y_position, obj->segment.trans.z_position) < 500000.0f) {
                        nearest = obj;
                        nearestSquadron = squadron;
                        if (skip == 0) {
                            count = 0;
                            found = 1;
                        } else {
                            skip--;
                        }
                    }
                }
                obj = squaddie->next;
            }
        }
        if (nearest != NULL) {
            growler = (FormationSquaddie *) nearest->racer;
            if (growler->sound == NULL && growler->unkA6 > 0) {
                switch (nearestSquadron->objectId) {
                    case 0x5F:
                    case 0x78:
                    case 0x83:
                    case 0x8C:
                    case 0x99:
                    case 0x9C:
                    case 0xBD:
                    case 0xBE:
                    case 0xEE:
                    case 0xEF:
                    case 0xF3:
                    case 0x121:
                    case 0x122:
                    case 0x12F:
                    case 0x143:
                    case 0x269:
                        sound = 390;
                        range = 8;
                        break;
                    default:
                        range = 0;
                        break;
                }
                if (range) {
                    amSndPlayXYZ(mathRnd(0, range - 1) + sound, nearest->segment.trans.x_position, nearest->segment.trans.y_position,
                                 nearest->segment.trans.z_position, 4, &growler->sound);
                }
            }
        }
    } else {
        rl_SquaddieGrowlTimer -= updateRate;
    }
}

void rl_mathMtxXFMF(Matrix, f32, f32, f32, f32 *, f32 *, f32 *);
void rl_pointListRPY(s32, Vec3s *, f32 *, f32 *);

void squaddieEmitBloodSpurts(s32 index, s32 count) {
    Vec2s angles;
    Vec3f velocity;
    f32 dx, dy;
    Vec3f point;
    f32 dz;
    f32 length;
    f32 x, y, z;
    f32 *matrix;
    SquadModelInstance *instance = (SquadModelInstance *) gSquadsObjectAC->sprites[(s8) gSquadsObjectAC->segment.pad3A[0]];
    SquadModel *model = instance->model;
    s32 brightness;
    s32 i;
    f32 *opacity = *(f32 **) &gSquadsObjectAC->pad4C[4];

    if (opacity != NULL) {
        brightness = *opacity * 255.0f;
    } else {
        brightness = 255;
    }
    for (i = 0; i < count; i++) {
        angles.x = mathRnd(0, 0xA000) - 0x5000;
        angles.y = 0;
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        velocity.z = -2.0f;
        mathOneFloatPY((Vec3s *) &angles, &velocity);
        if (!instance->needsUpdate) {
            if (model->pointCount <= 0) {
                break;
            }
            matrix = &instance->matrices[instance->matrixBuffer][model->points[0].matrixIndex * 16];
            rl_mathMtxXFMF((f32(*)[4]) matrix, velocity.x, velocity.y, velocity.z, &velocity.x, &velocity.y, &velocity.z);
            dx = velocity.x - matrix[12];
            dy = velocity.y - matrix[13];
            dz = velocity.z - matrix[14];
            length = sqrtf(dx * dx + dy * dy + dz * dz);
            if (length == 0.0f) {
                length = 2.0f;
            } else {
                length = 2.0f / length;
            }
            dx *= length;
            dy *= length;
            dz *= length;
            if (instance->points != NULL) {
                point.x = instance->points[0].x;
                point.y = instance->points[0].y;
                point.z = instance->points[0].z;
                if (!instance->model->worldSpace) {
                    point.x *= gSquadsObjectAC->segment.trans.scale;
                    point.y *= gSquadsObjectAC->segment.trans.scale;
                    point.z *= gSquadsObjectAC->segment.trans.scale;
                    rl_pointListRPY(1, &gSquadsObjectAC->segment.trans.rotation, &point.x, &point.x);
                    point.x += gSquadsObjectAC->segment.trans.x_position;
                    point.y += gSquadsObjectAC->segment.trans.y_position;
                    point.z += gSquadsObjectAC->segment.trans.z_position;
                }
                x = point.x;
                y = point.y;
                z = point.z;
            } else {
                x = gSquadsObjectAC->segment.trans.x_position;
                y = gSquadsObjectAC->segment.trans.y_position;
                z = gSquadsObjectAC->segment.trans.z_position;
            }
            rl_bloodSpurtAdd(x, y, z, dx, dy, dz, brightness, ((u8 *) gSquadsObjectAC->segment.header)[0x2F], 1.0f);
        }
    }
}

SquadSpawnEntry *rl_GetFirstDisactivatedSquaddie(s32);

Object *squadSpawnNextMember(void) {
    SquadSpawnEntry *entry = rl_GetFirstDisactivatedSquaddie(gCurrentSquadron->id);
    Object *obj;

    if (entry != NULL) {
        if (rl_levelObjectFlagSet(entry->flag)) {
            gCurrentSquadron->unk63++;
            return NULL;
        }
        obj = objSetupObject((LevelObjectEntryCommon *) entry, 1);
        rl_SquaddieInitFromRomdef(obj, (RomDefHeader *) entry);
        return obj;
    }
    if (rl_levelObjectFlagSet(gCurrentSquadron->objectFlag)) {
        gCurrentSquadron->unk63++;
        gCurrentSquadron->objectFlag++;
        return NULL;
    }
    return squadCreateMember();
}

void SquaddieInit(Object *obj, RomDefHeader *romdef) {
    if (!(rl_SquadsModuleFlags & 1) && !(rl_SquadsModuleFlags & 8)) {
        rl_SquaddieInitFromRomdef(obj, romdef);
    }
}

void squadsAddToActiveSquaddies(SquadSpawnEntry *entry) {
    squadSetupCurrentSquadron(rl_GetSquadronFromIdentifier(entry->squadId));
    if (rl_levelObjectFlagSet(entry->flag)) {
        gCurrentSquadron->unk63++;
        if (gCurrentSquadron->unk63 >= gCurrentSquadron->columns) {
            if (gCurrentSquadron->count == 0) {
                squadFinishAndUnlockDoor(gCurrentSquadron, 0);
            } else if (gCurrentSquadron->flags & 0x40) {
                squadSetSharedTarget(rl_objGetPlayerNo(0));
            } else if (gCurrentSquadron->f1Ahi == 2) {
                gCurrentSquadron->state = 8;
            } else {
                gCurrentSquadron->state = 2;
            }
        }
    } else {
        objSetupObject((LevelObjectEntryCommon *)entry, 1);
    }
}

s32 rl_mainGetTribalStatus(s32);
s32 rl_squadsIsFoodAvailable(s32 region);

s32 squadCheckTriggerAndActivate(Object *obj, s32 activate) {
    FormationSquadron *squadron = (FormationSquadron *) obj->racer;
    Object *target;
    /* Retail leaves this unset without a target, except for trigger type 6.
     * Type 3 bypasses it only outside state 8. */
    s32 triggered;
    f32 range;
    f32 y;
    s32 height;

    if (rl_squadsIsTribal(squadron->objectId) && rl_mainGetTribalStatus(squadron->id)) {
        return 2;
    }
    switch (squadron->f1Ahi) {
        case 1:
            target = gSquadsFallbackTarget;
            break;
        case 5:
            target = objGetClosestClass(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                        obj->segment.trans.z_position, 8);
            break;
        case 6:
            triggered = rl_squadsIsFoodAvailable(squadron->region);
        default:
            target = NULL;
            break;
    }
    if (target != NULL) {
        range = rl_GetRangeSquared2D(target->segment.trans.x_position, target->segment.trans.z_position,
                                     obj->segment.trans.x_position + (squadron->triggerX << 4),
                                     obj->segment.trans.z_position + (squadron->triggerZ << 4));
        triggered = squadron->triggerRadius << 4;
        triggered *= triggered;
        y = obj->segment.trans.y_position + (squadron->triggerY << 4);
        height = squadron->triggerHeight << 4;
        triggered = target != NULL && (s32) range < triggered && y - height < target->segment.trans.y_position &&
                    target->segment.trans.y_position < y + height;
    }
    if (squadron->state == 8) {
        if (triggered) {
            if (activate) {
                if (squadron->flags & 0x40) {
                    squadSetSharedTarget(rl_objGetPlayerNo(0));
                    return 1;
                }
                squadron->state = 2;
            }
            return 1;
        }
        return 2;
    }
    if (squadron->f1Ahi == 3 || triggered) {
        if (!activate) {
            return 1;
        }
        if (squadron->f1Ahi == 5) {
            squadron->target = target;
        }
        squadron->position.x = obj->segment.trans.x_position + (squadron->offsetX << 4);
        squadron->position.y = obj->segment.trans.y_position + (squadron->offsetY << 4);
        squadron->position.z = obj->segment.trans.z_position + (squadron->offsetZ << 4);
        squadron->mode = squadron->initialMode;
        squadron->movement = 0x18;
        obj->segment.trans.rotation.y_rotation = 0xC000 - (squadron->startYaw << 8);
        if (squadron->leader == NULL) {
            squadron->leader = squadSpawnNextMember();
        }
        if (squadron->pathSpacing) {
            if (squadron->unk63 < squadron->columns) {
                squadron->nodes = squadron->columns - squadron->unk63;
                squadron->unk3E = (s16) squadron->pathSpacing * 2;
                squadron->state = 1;
            } else {
                goto ready;
            }
            return 2;

        ready:
            if (squadron->count == 0) {
                squadFinishAndUnlockDoor(squadron, 0);
                return 2;
            }
            if (squadron->flags & 0x40) {
                squadSetSharedTarget(rl_objGetPlayerNo(0));
                return 2;
            }
            squadron->state = 2;
            return 2;
        }
        while (squadron->unk63 < squadron->columns) {
            squadSpawnNextMember();
        }
        if (squadron->count == 0) {
            squadFinishAndUnlockDoor(squadron, 0);
            return 2;
        }
        if (squadron->flags & 0x40) {
            squadSetSharedTarget(rl_objGetPlayerNo(0));
            return 2;
        }
        if (squadron->f1Ahi == 2) {
            squadron->state = 8;
            return 2;
        }
        squadron->state = 2;
        return 2;
    }
    return 2;
}

Object *squadSpawnNextMember(void);
void squaddieAssignDefaultTarget(Object *obj);
void squadSetupCurrentSquadron(Object *obj);
void squadFinishAndUnlockDoor(FormationSquadron *squadron, s32 flags);
void squadSetSharedTarget(Object *target);
void squadUpdateMovingSound(void);
void rl_GalaxianBatsSoundsHandler(FormationSquadron *squadron);

void SquadronControl(Object *obj, s32 updateRate) {
    Object *member;
    FormationSquaddie *squaddie;
    f32 alive;
    f32 size;
    f32 distance;
    f32 radius;
    f32 height;
    f32 y;
    f32 total;
    f32 travelled;
    PatrolNode *node;

    squadSetupCurrentSquadron(obj);
    gSquadsSpeedScale = updateRate;
    rl_iDeltaTime = updateRate;
    if (gCurrentSquadron->objectId == 0x2CE) {
        rl_GalaxianBatsSoundsHandler(gCurrentSquadron);
    } else {
        squadUpdateMovingSound();
    }
    if (gCurrentSquadron->f1Ahi == 4 || gCurrentSquadron->state == 7) {
        return;
    }
    if (gCurrentSquadron->state == 9) {
        gCurrentSquadron->timer--;
        if (gCurrentSquadron->timer == 0) {
            gCurrentSquadron->state = 0;
            gCurrentSquadron->unk63 = 0;
        }
    }
    if (gCurrentSquadron->unk33) {
        gCurrentSquadron->savedBehaviour = gCurrentSquadron->unk33;
    }
    if (gCurrentSquadron->state == 5) {
        if (gCurrentSquadron->f1Ahi == 1) {
            distance = rl_GetRangeSquared2D(gSquadsFallbackTarget->segment.trans.x_position,
                                            gSquadsFallbackTarget->segment.trans.z_position,
                                            obj->segment.trans.x_position + gCurrentSquadron->triggerX * 16,
                                            obj->segment.trans.z_position + gCurrentSquadron->triggerZ * 16);
            radius = gCurrentSquadron->triggerRadius * 16;
            y = obj->segment.trans.y_position + gCurrentSquadron->triggerY * 16;
            height = gCurrentSquadron->triggerHeight * 16;
            radius *= radius;
            if (radius < distance || gSquadsFallbackTarget->segment.trans.y_position < y - height ||
                y + height < gSquadsFallbackTarget->segment.trans.y_position) {
                gCurrentSquadron->state = 6;
            }
        } else {
            gCurrentSquadron->state = 6;
        }
    }
    if (gCurrentSquadron->state == 6) {
        gCurrentSquadron->timer--;
        if (gCurrentSquadron->timer <= 0) {
            gCurrentSquadron->state = 0;
            gCurrentSquadron->unk63 = 0;
        }
        return;
    }
    if (gCurrentSquadron->state == 0 || gCurrentSquadron->state == 8) {
        if (squadCheckTriggerAndActivate(gSquadsSquadObject, 1) & 2) {
            return;
        }
    }
    if (gCurrentSquadron->state == 1) {
        gCurrentSquadron->unk3E--;
        if (gCurrentSquadron->unk3E < 0) {
            if (gCurrentSquadron->unk63 < gCurrentSquadron->columns) {
                squadSpawnNextMember();
                gCurrentSquadron->unk3E = gCurrentSquadron->pathSpacing * 2;
                if (gCurrentSquadron->f1Ahi != 5) {
                    return;
                }
            } else if (gCurrentSquadron->count == 0) {
                squadFinishAndUnlockDoor(gCurrentSquadron, 0);
            } else if (gCurrentSquadron->flags & 0x40) {
                squadSetSharedTarget(rl_objGetPlayerNo(0));
            } else if (gCurrentSquadron->f1Ahi == 2) {
                gCurrentSquadron->state = 8;
            } else {
                gCurrentSquadron->state = 2;
            }
        } else if (gCurrentSquadron->f1Ahi != 5) {
            return;
        }
    }
    if (gCurrentSquadron->unk33 == 25) {
        gCurrentSquadron->timer--;
        if (gCurrentSquadron->timer == 0) {
            gCurrentSquadron->unk33 = 0;
        }
    }
    member = gCurrentSquadron->leader;
    if (member == NULL) {
        return;
    }
    while (TRUE) {
        squaddie = (FormationSquaddie *) member->racer;
        if (!squaddie->b2_7) {
            break;
        }
        member = squaddie->next;
        if (member == NULL) {
            gCurrentSquadron->state = 9;
            gCurrentSquadron->timer = 10;
            return;
        }
    }
    rl_GetBaddyData(gCurrentSquadron->leader);
    GetFormationInfo(obj, &gSquadsBss008[0], &gSquadsBss008[1], &rl_squadsBehaviour);
    if (gSquadsBehaviourHandlers[rl_squadsBehaviour] != NULL) {
        gSquadsBehaviourHandlers[rl_squadsBehaviour]();
    }
    if (gSquadsBss008[0] == 5) {
        gCurrentSquadron->pointX = gSquadsFallbackTarget->segment.trans.x_position;
        gCurrentSquadron->pointY = gSquadsFallbackTarget->segment.trans.y_position + gSquadsPieces->height;
        gCurrentSquadron->pointZ = gSquadsFallbackTarget->segment.trans.z_position;
    }
    switch (rl_squadsBehaviour) {
        case 2:
        case 12:
        case 19:
            obj->segment.trans.rotation.x = Arctanf(gCurrentSquadron->position.x - gCurrentSquadron->pointX,
                                                    gCurrentSquadron->position.z - gCurrentSquadron->pointZ);
            break;
        case 1:
            if (gCurrentSquadron->target != NULL) {
                obj->segment.trans.rotation.x = gCurrentSquadron->target->segment.trans.rotation.x;
            }
            break;
        case 3:
        case 8:
            obj->segment.trans.rotation.x = Arctanf(-obj->segment.unk1C, -obj->segment.unk24);
            break;
        case 5:
            if (!(gCurrentSquadron->flags & 0x4000)) {
                obj->segment.trans.rotation.x =
                    Arctanf(gCurrentSquadron->position.x - gSquadsFallbackTarget->segment.trans.x_position,
                            gCurrentSquadron->position.z - gSquadsFallbackTarget->segment.trans.z_position);
            }
            break;
        case 4:
        case 7:
        case 9:
        case 24:
        case 28:
            obj->segment.trans.rotation.x =
                Arctanf(gCurrentSquadron->position.x - gSquadsFallbackTarget->segment.trans.x_position,
                        gCurrentSquadron->position.z - gSquadsFallbackTarget->segment.trans.z_position);
            break;
    }
    switch (rl_squadsBehaviour) {
        case 3:
            gCurrentSquadron->position.x += obj->segment.unk1C;
            gCurrentSquadron->position.y += obj->segment.unk20;
            gCurrentSquadron->position.z += obj->segment.unk24;
            break;
        case 2:
        case 12:
        case 19:
            if (((FormationSquaddie *) gCurrentSquadron->leader->racer)->b2_3) {
                gCurrentSquadron->unk6C = 1.0f;
            }
            if (gCurrentSquadron->startX == 0 && gCurrentSquadron->startZ == 0) {
                gCurrentSquadron->position.x = gCurrentSquadron->pointX;
                gCurrentSquadron->position.y = gCurrentSquadron->pointY;
                gCurrentSquadron->position.z = gCurrentSquadron->pointZ;
            } else {
                gCurrentSquadron->position.x =
                    gCurrentSquadron->startX +
                    (gCurrentSquadron->pointX - gCurrentSquadron->startX) * gCurrentSquadron->unk6C;
                gCurrentSquadron->position.y =
                    gCurrentSquadron->startY +
                    (gCurrentSquadron->pointY - gCurrentSquadron->startY) * gCurrentSquadron->unk6C;
                gCurrentSquadron->position.z =
                    gCurrentSquadron->startZ +
                    (gCurrentSquadron->pointZ - gCurrentSquadron->startZ) * gCurrentSquadron->unk6C;
            }
            gCurrentSquadron->unk6C += gCurrentSquadron->unk70;
            if (gCurrentSquadron->unk6C >= 1.0f) {
                gCurrentSquadron->unk6C = 1.0f;
                gCurrentSquadron->unk70 = 0.0f;
            }
            break;
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
            gCurrentSquadron->position.x = gCurrentSquadron->pointX;
            gCurrentSquadron->position.y = gCurrentSquadron->pointY;
            gCurrentSquadron->position.z = gCurrentSquadron->pointZ;
            break;
        case 28:
            node = &rl_PatrolNodes[gCurrentSquadron->nodes & 0xFF];
            gCurrentSquadron->position.x = node->x;
            gCurrentSquadron->position.y = node->y;
            gCurrentSquadron->position.z = node->z;
            break;
    }
    if (gCurrentSquadron->flags & 0x1000) {
        total = rl_GetRange2D(gCurrentSquadron->startX, gCurrentSquadron->startZ, gCurrentSquadron->pointX,
                              gCurrentSquadron->pointZ);
        travelled = rl_GetRange2D(gCurrentSquadron->startX, gCurrentSquadron->startZ, gCurrentSquadron->position.x,
                                  gCurrentSquadron->position.z);
        if (!(total < 1.0f || total < travelled)) {
            gCurrentSquadron->position.y +=
                (Sinf(travelled / total * 98304.0f) + Sinf(travelled / total * 32768.0f) * 0.5) * 16.0;
        }
    }
    if (gCurrentSquadron->leader == NULL) {
        return;
    }
    if (gCurrentSquadron->state == 3 || gCurrentSquadron->state == 4) {
        gSquadsObjectAC = gCurrentSquadron->leader;
        while (gSquadsObjectAC != NULL) {
            gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
            squaddieAssignDefaultTarget(gSquadsObjectAC);
            if (gCurrentSquaddie->targetObj != NULL) {
                goto engaged;
            }
            gSquadsObjectAC = gCurrentSquaddie->next;
        }
        gCurrentSquadron->state = 2;
        if (gCurrentSquadron->reaction != 3) {
            gCurrentSquaddie->alerted = 0;
        }
        return;
    }
engaged:
    if (gCurrentSquadron->state == 2) {
        gSquadsObjectAC = gCurrentSquadron->leader;
        while (gSquadsObjectAC != NULL) {
            gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
            rl_CheckLineOfSight(gSquadsObjectAC);
            gSquadsObjectAC = gCurrentSquaddie->next;
        }
    }
    if (gCurrentSquadron->state == 4) {
        return;
    }
    if (gCurrentSquadron->objectId == 0xE1 && !rl_squadsIsFoodAvailable(gCurrentSquadron->region)) {
        gCurrentSquadron->state = 4;
    }
    alive = gCurrentSquadron->count;
    size = gCurrentSquadron->columns;
    if (alive / size * 100.0f < 100 - gCurrentSquadron->unkD) {
        gCurrentSquadron->state = 4;
        gCurrentSquadron->flags |= 0x10;
    }
    if (rl_squadsIsTribal(gCurrentSquadron->objectId)) {
        member = gCurrentSquadron->leader;
        while (member != NULL) {
            squaddie = (FormationSquaddie *) member->racer;
            if (squaddie->unkA6 < gCurrentSquadron->unk2A) {
                gCurrentSquadron->state = 4;
                return;
            }
            if (squaddie->targetObj != NULL &&
                (squaddie->targetObj->behaviorId != 1 || gCurrentSquadron->reaction == 1 ||
                 gCurrentSquadron->reaction == 3)) {
                gCurrentSquadron->state = 4;
                return;
            }
            member = squaddie->next;
        }
    }
}

Object *GetAttachObject(f32 x, f32 y, f32 z) {
    Object **objects;
    s32 first;
    s32 end;
    s32 i;
    Object *obj;
    u32 best = -1;
    u32 distance;
    Object *nearest;

    objects = rl_objGetObjList(&first, &end);
    nearest = NULL;
    for (i = first; i < end; i++) {
        obj = objects[i];
        if (obj->unkA0) {
            continue;
        }
        if (obj->unk4A == 0xA8 || obj->unk4A == 0x87 || obj->unk4A == 0x4A || obj->unk4A == 0xAE ||
            obj->unk4A == 0x2C3 || obj->unk4A == 0x168 || obj->unk4A == 0x135 || obj->unk4A == 0x171 ||
            obj->unk4A == 0x23A || obj->unk4A == 0x1E3 || obj->unk4A == 0x1E4 || obj->unk4A == 0x85 ||
            obj->unk4A == 0x86 || obj->unk4A == 0x1A8 || obj->unk4A == 0x16F) {
            distance = rl_GetRangeSquared(x, y, z, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                          obj->segment.trans.z_position);
            if (distance < best) {
                best = distance;
                nearest = obj;
            }
        }
    }
    return nearest;
}

Object *rl_GetAttachObject(f32, f32, f32);
int squadRegionFindLineCrossing(f32, f32, f32, f32, SquadRegionNode *);

void BindRegionsToObjects(void) {
    SquadRegion *region = gSquadsRegions + 1;
    s32 count = gSquadsRegionCount - 1;

    while (count-- > 0) {
        if (region->flags & 0x20) {
            region->attachment = rl_GetAttachObject(region->x, region->y, region->z);
        } else {
            region->attachment = NULL;
        }
        region++;
    }
}

typedef struct {
    s16 id;
    u8 size;
    u8 pad3;
    s16 x, y, z;
    u8 region;
    u8 index;
    u8 parent;
    u8 positioned;
    u8 unkE, unkF, unk10;
} SquadRegionDef;

extern s32 rl_MaxPatrolNodes;
void rl_PatrolPathsInit(RomDefHeader *, s32);
void rl_CreateBSPFromRegion(SquadRegion *);
s32 rl_GetRegionIndex(SquadRegion *);

void squadsInitAIArrays(RomDefHeader *start, s32 size) {
    s32 *regionCount = &gSquadsRegionCount;
    s32 remaining;
    s32 i;
    s32 offset;
    s32 changed;
    s32 j;
    SquadRegion *region;
    SquadRegion *parent;
    SquadRegionPoint *point;
    SquadRegionPoint *next;
    SquadRegionDef *cursor;
    SquadRegionDef *entry;
    SquadRegionDef *def;

    rl_MaxPatrolNodes = 0;
    gSquadsRegionPointCount = 0;
    gSquadsRegionCount = 0;
    gSquadsOverrideReaction = 0;
    offset = 0;
    entry = (SquadRegionDef *) start;
    while (offset < size) {
        if (entry->id == 0x61) {
            rl_PatrolPathsInit(start, size);
            break;
        }
        offset += entry->size;
        entry = (SquadRegionDef *) ((u8 *) entry + entry->size);
    }
    entry = (SquadRegionDef *) start;
    for (offset = 0; offset < size;) {
        if (entry->id == 5) {
            gSquadsRegionPointCount++;
            if (gSquadsRegionCount < entry->region + 1) {
                *regionCount = entry->region + 1;
            }
        }
        offset += entry->size;
        entry = (SquadRegionDef *) ((u8 *) entry + entry->size);
    }
    if (gSquadsRegionCount) {
        if (gSquadsRegions != NULL) {
            rl_mmFree(gSquadsRegions);
        }
        if (gSquadsRegionStorage != NULL) {
            rl_mmFree(gSquadsRegionStorage);
        }
        gSquadsRegions = rl_mmAlloc(gSquadsRegionCount * sizeof(SquadRegion), 0xFFFF00FF);
        gSquadsRegionStorage = rl_mmAlloc(gSquadsRegionPointCount * sizeof(SquadRegionPoint), 0xFFFF00FF);
    }
    if (gSquadsRegionCount) {
        i = gSquadsRegionCount;
        while (i--) {
            gSquadsRegions[i].points = NULL;
            gSquadsRegions[i].count = 0;
            gSquadsRegions[i].minY = 0;
            gSquadsRegions[i].maxY = 0;
            gSquadsRegions[i].prev = NULL;
            gSquadsRegions[i].next = NULL;
            gSquadsRegions[i].flags = 0;
            gSquadsRegions[i].root = NULL;
            gSquadsRegions[i].edges = NULL;
        }
        def = (SquadRegionDef *) start;
        for (offset = 0; offset < size;) {
            if (def->id == 5) {
                gSquadsRegions[def->region].count++;
            }
            offset += def->size;
            def = (SquadRegionDef *) ((u8 *) def + def->size);
        }
        remaining = 0;
        for (i = 0; i < gSquadsRegionCount; i++) {
            gSquadsRegions[i].points = &gSquadsRegionStorage[remaining];
            remaining += gSquadsRegions[i].count;
        }
        def = (SquadRegionDef *) start;
        for (offset = 0; offset < size;) {
            if (def->id == 5) {
                region = &gSquadsRegions[def->region];
                point = &region->points[def->index];
                point->x = def->x;
                point->z = def->z;
                if (def->y < region->minY) {
                    region->minY = def->y;
                }
                if (def->y > region->maxY) {
                    region->maxY = def->y;
                }
            }
            offset += def->size;
            def = (SquadRegionDef *) ((u8 *) def + def->size);
        }
        region = &gSquadsRegions[1];
        remaining = gSquadsRegionCount - 1;
        while (remaining-- > 0) {
            do {
                j = region->count;
                point = region->points;
                changed = 0;
                while (j-- > 1) {
                    next = j ? point + 1 : region->points;
                    if (point->x == next->x) {
                        next->x++;
                        changed = 1;
                    }
                    point++;
                }
            } while (changed);
            region++;
        }
        cursor = (SquadRegionDef *) start;
        for (offset = 0; offset < size;) {
            if (cursor->id == 0x69) {
                region = &gSquadsRegions[cursor->region];
                region->flags = cursor->index;
                region->unk28 = cursor->unkE;
                region->unk29 = cursor->unkF;
                region->unk2A = cursor->unk10;
                if (cursor->parent) {
                    parent = &gSquadsRegions[cursor->parent];
                    while (parent->next) {
                        parent = parent->next;
                    }
                    if (parent == region) {
                        rl_GetRegionIndex(parent);
                    } else {
                        parent->next = region;
                        region->prev = parent;
                    }
                }
                if (cursor->positioned) {
                    region->flags |= 0x20;
                    region->x = cursor->x;
                    region->y = cursor->y;
                    region->z = cursor->z;
                } else {
                    region->attachment = NULL;
                    region->flags &= ~0x20;
                }
            }
            offset += cursor->size;
            cursor = (SquadRegionDef *) ((u8 *) cursor + cursor->size);
        }
        region = &gSquadsRegions[1];
        remaining = gSquadsRegionCount - 1;
        while (remaining-- > 0) {
            if (!region->prev || (region->flags & 0x12)) {
                rl_CreateBSPFromRegion(region);
            }
            region++;
        }
    }
}

extern DisactivatedSquaddie **rl_DisactivatedSquaddies;
void rl_squadsFreePatrolRegions(void);

void squadsFreePatrolRegions(void) {
    s32 count;
    SquadRegion *region;

    if (gSquadsRegionCount) {
        count = gSquadsRegionCount - 1;
        region = gSquadsRegions + 1;
        while (count-- > 0) {
            if (region->root != NULL) {
                rl_mmFree(region->root);
            }
            region++;
        }
        rl_mmFree(gSquadsRegions);
        rl_mmFree(gSquadsRegionStorage);
        gSquadsRegions = NULL;
        gSquadsRegionStorage = NULL;
    }
}

void _AutoExit00003(void) {
    s32 count;
    Object **squads = rl_squadsGetSquadronList(&count);

    if (rl_PatrolNodes != NULL) {
        rl_mmFree(rl_PatrolNodes);
        rl_PatrolNodes = NULL;
    }
    if (rl_DisactivatedSquaddies != NULL) {
        rl_mmFree(rl_DisactivatedSquaddies);
        rl_DisactivatedSquaddies = NULL;
    }
    if (squads != NULL) {
        rl_mmFree(squads);
    }
    count = 16;
    while (count--) {
        if (rl_PathLists[count] != NULL) {
            rl_mmFree(rl_PathLists[count]);
        }
        rl_PathLists[count] = NULL;
    }
    rl_squadsFreePatrolRegions();
}

s32 DoSquaddiesCollide(Object *obj, Object *other) {
    FormationSquaddie *self = (FormationSquaddie *)obj->racer;
    FormationSquaddie *peer = (FormationSquaddie *)other->racer;
    Object *a = self->squad;
    Object *b = peer->squad;
    FormationSquadron *first = a != NULL ? (FormationSquadron *)a->racer : NULL;
    FormationSquadron *second = b != NULL ? (FormationSquadron *)b->racer : NULL;

    if (a == b && first != NULL && !(first->flags & 0x2000)) {
        return 0;
    }
    if ((first != NULL && other == first->target) || (second != NULL && obj == second->target)) {
        return 0;
    }
    return 1;
}

void squadsTidyEventList(u32 source) {
    SquadPointPosition *event = gSquadsPositions;
    u32 key;
    s32 i = 16;

    while (i--) {
        if (event->lifetime) {
            key = (event->source & ~3);
            if (key == source) {
                event->lifetime = 0;
            }
        }
        event++;
    }
}

void ReallyAddInterestingEvent(u32 source, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6) {
    static s32 eventIndex = 0;
    SquadPointPosition *event;
    s32 i;
    s32 found = 0;

    if (source) {
        event = gSquadsPositions;
        i = 15;
        do {
            if (event->lifetime && source == event->source) {
                found = 1;
                break;
            }
            event++;
        } while (i--);
    }
    if (found) {
        event->lifetime = 10;
    } else {
        i = eventIndex;
        event = &gSquadsPositions[i];
        eventIndex = i + 1;
        if (eventIndex >= 16) {
            eventIndex = 0;
        }
        event->lifetime = mathRnd(30, 40) * rl_iDeltaTime;
    }
    event->x = x;
    event->y = y;
    event->z = z;
    event->unk6 = arg4;
    event->unk7 = arg5;
    event->source = source;
    event->unk9 = arg6;
}

s16 gSquadsData1DEC[] = { -685, -448, -1362 };
s32 gSquadsData1DF4 = 14;

void squadsMakeTargetList(void) {
    s32 first, end;
    Object **objects = rl_objGetObjList(&first, &end);
    Object **target = gSquadsTargets;
    s32 i;
    s32 valid;
    Object *obj;

    gSquadsTargetCount = 0;
    i = first;
    if (i < end) {
        do {
            obj = objects[i];
            if (obj->unkA0 == 0) {
                valid = 0;
                switch (obj->behaviorId) {
                    case 0x9B:
                        valid = 1;
                        break;
                }
                if (valid) {
                    *target++ = obj;
                    if (++gSquadsTargetCount >= 32) {
                        break;
                    }
                }
            }
        } while (++i != end);
    }
}

extern s32 gSquadsTickParity;
extern s32 rl_MaxPatrolNodes;
void rl_mainChangeLevel(s32, s32, s32, s32, s32, s32);
void rl_SetBlockedNodes(void);
void rl_squadsMakeFoodList(void);
void rl_squadsMakeTargetList(void);

void squadsModuleTick(s32 updateRate) {
    SquadPointPosition *point = gSquadsPositions;
    s32 i;
    PatrolNode *node;
    Object *player = rl_objGetPlayerNo(0);
    s8 *racer;

    for (i = 0; i < 4; i++) {
        gSquadsShotPlayed[i] = 0;
    }
    if (gSquadsLevelPending) {
        if (rl_iDeltaTime >= gSquadsLevelArg) {
            rl_mainChangeLevel(gSquadsLevel, (s8) gSquadsFallbackTarget->racer->unk1, 0, 16, 1, 0);
            gSquadsLevelPending = 0;
        } else {
            gSquadsLevelArg -= rl_iDeltaTime;
        }
    }
    gSquadsTickParity ^= 1;
    if (gSquadsOverrideReaction && --gSquadsOverrideReaction == 0) {
        gSquadsReaction = 0;
    }
    if (player != NULL) {
        racer = (s8 *) player->racer;
        if (rl_PlayersDisguise != racer[0x189]) {
            rl_PlayersDisguise = racer[0x189];
        }
    }
    i = 16;
    while (i--) {
        if (point->lifetime) {
            point->lifetime--;
        }
        point++;
    }
    if (gSquadsPanicTimer < 10) {
        gSquadsPanicTimer++;
    }
    if (gSquadsSightDisabled) {
        gSquadsSightDisabled--;
    }
    if (rl_MaxPatrolNodes) {
        rl_SetBlockedNodes();
    }
    if (rl_MaxPatrolNodes) {
        i = rl_MaxPatrolNodes - 1;
        node = &rl_PatrolNodes[1];
        while (i--) {
            if (node && node->object) {
                node->x = node->object->segment.trans.x_position;
                node->y = node->object->segment.trans.y_position;
                node->z = node->object->segment.trans.z_position;
            }
            node++;
        }
    }
    if (rl_SquadsModuleFlags & 4) {
        rl_squadsMakeFoodList();
    }
    if (rl_SquadsModuleFlags & 16) {
        rl_squadsMakeTargetList();
    }
    squadUpdateGrowls(updateRate);
}

void squadsSaveTribal(Object *obj) {
    Object *saved = gSquadsObjectAC;

    if (rl_squadsPrepareToProcessSquaddie(obj) && gCurrentSquaddie->mission != 14) {
        rl_TryToSetMission(12, 14, 0, 0, 0);
        gCurrentSquaddie->raised = 0;
    }
    if (rl_PlayersDisguise) {
        gSquadsReaction = 3;
        gSquadsOverrideReaction = 10;
    }
    rl_squadsPrepareToProcessSquaddie(saved);
}

void AIJunctionControl(Object *obj, s32 updateRate) {
    SquadJunction *junction = (SquadJunction *)obj->racer;
    s32 i = 4;
    s16 paths[4];
    s16 numbers[4];
    u8 *entry = (u8 *)obj->segment.unk3C;

    if (!(junction->flags & 1)) {
        rl_animseqGetPathNumbers(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, paths, numbers);
        while (i--) {
            junction->links[i] = entry[0xC + i];
            junction->paths[i] = paths[i];
            junction->numbers[i] = numbers[i];
        }
        junction->flags |= 1;
    }
}

void squadsLowMemoryPanic(void) {
    Object *obj;
    FormationSquadron *squadron;
    FormationSquaddie *member;
    Object *squad;
    Object **squads;
    s32 count;
    s32 canRemove;

    squads = rl_squadsGetSquadronList(&count);
    if (gSquadsPanicTimer >= 10) {
        while (count--) {
            squad = squads[count];
            squadron = (FormationSquadron *)squad->racer;
            if (squadron->state >= 2 && squadron->state < 5) {
                obj = squadron->leader;
                canRemove = 1;
                while (obj != NULL) {
                    member = (FormationSquaddie *)obj->racer;
                    if (!obj->unkA0 && (squadron->door || rl_trackVisibleBlocks[*(s16 *)&obj->segment.pad2C[2] + 1] ||
                        (member->sightChecked && member->visible) || member->b3_3)) {
                        canRemove = 0;
                        break;
                    }
                    obj = member->next;
                }
                if (canRemove && !(squadCheckTriggerAndActivate(squad, 0) & 1)) {
                    squadron->state = 9;
                    squadron->timer = 10;
                }
            }
        }
    }
}

void CopyStaticsToSquads(Object *obj, Object *squad) {
    gSquadsObjectAC = obj;
    if (gSquadsObjectAC != NULL) {
        gCurrentSquaddie = (FormationSquaddie *) gSquadsObjectAC->racer;
    } else {
        gCurrentSquaddie = NULL;
    }
    gSquadsSquadObject = squad;
    if (gSquadsSquadObject != NULL) {
        gCurrentSquadron = (FormationSquadron *) gSquadsSquadObject->racer;
    } else {
        gCurrentSquadron = NULL;
    }
}

s32 IsPointInRegion(f32 x, f32 z, SquadRegion *region) {
    SquadRegionNode *node = region->root;
    SquadRegionEdge *edge;
    s32 count;
    s16 angle;

    if (region < gSquadsRegions || gSquadsRegionCount < region - gSquadsRegions || (u32) region->count < 3) {
        return 0;
    }
    while (!node->leaf) {
        if (z < node->slope * x + node->intercept) {
            node = node->below;
        } else {
            node = node->above;
        }
    }
    edge = &region->edges[node->start];
    count = node->count;
    while (count--) {
        angle = Arctanf(edge->z1 - z, edge->x1 - x);
        if (rl_mathDiffAngle(angle, (s16) Arctanf(edge->z2 - z, edge->x2 - x)) < 0) {
            return 0;
        }
        edge++;
    }
    return 1;
}

void squadRegionFindSplitPoint(f32 x1, f32 z1, f32 x2, f32 z2, f32 *x, f32 *z) {
    f32 slope, intercept;

    if (x1 == x2) {
        *x = x1;
        *z = gSquadsSlope * x1 + gSquadsIntercept;
    } else {
        slope = (z2 - z1) / (x2 - x1);
#ifdef VERSION_jpn
        if (slope == gSquadsSlope) {
            *x = x1;
            *z = z1;
            return;
        }
#endif
        intercept = z1 - slope * x1;
        *x = (gSquadsIntercept - intercept) / (slope - gSquadsSlope);
        *z = *x * slope + intercept;
    }
}

s32 rl_DoLinesIntersect(s32, s32, s32, s32, s32, s32, s32, s32, s16 *, s16 *);

int squadRegionFindLineCrossing(f32 x1, f32 z1, f32 x2, f32 z2, SquadRegionNode *node) {
    SquadRegionEdge *edge;
    s32 count;
    s16 x, z;
    s32 found;
    u32 distance;

    if (node->leaf == 1) {
        edge = &gSquadsRegionEdges[node->start];
        count = node->count;
        found = 0;
        while (count--) {
            if (rl_DoLinesIntersect(gSquadsLineX1, gSquadsLineZ1, gSquadsLineX2, gSquadsLineZ2,
                                    edge->x1, edge->z1, edge->x2, edge->z2, &x, &z)) {
                distance = (gSquadsLineX1 - x) * (gSquadsLineX1 - x) +
                           (gSquadsLineZ1 - z) * (gSquadsLineZ1 - z);
                if (distance && distance < gSquadsHitDistance) {
                    gSquadsHitDistance = distance;
                    gSquadsHitX = x;
                    gSquadsHitZ = z;
                    gSquadsHitVertex = edge->vertex;
                    gSquadsHitRegion = edge->region;
                }
                if (gSquadsLineHit != NULL) {
                    found = 1;
                } else {
                    return 1;
                }
            }
            edge++;
        }
        return gSquadsLineHit != NULL ? found : 0;
    }
    gSquadsBelow1 = z1 < node->slope * x1 + node->intercept;
    gSquadsBelow2 = z2 < node->slope * x2 + node->intercept;
    if (gSquadsBelow1 == gSquadsBelow2) {
        return squadRegionFindLineCrossing(x1, z1, x2, z2, gSquadsBelow1 ? node->below : node->above);
    }
    gSquadsIntercept = node->intercept;
    gSquadsSlope = node->slope;
    squadRegionFindSplitPoint(x1, z1, x2, z2, &gSquadsSplitX, &gSquadsSplitZ);
    if (gSquadsBelow1) {
        if (gSquadsLineHit != NULL) {
            return squadRegionFindLineCrossing(x1, z1, gSquadsSplitX, gSquadsSplitZ, node->below) |
                   squadRegionFindLineCrossing(gSquadsSplitX, gSquadsSplitZ, x2, z2, node->above);
        }
        return squadRegionFindLineCrossing(x1, z1, gSquadsSplitX, gSquadsSplitZ, node->below) ||
               squadRegionFindLineCrossing(gSquadsSplitX, gSquadsSplitZ, x2, z2, node->above);
    }
    if (gSquadsLineHit != NULL) {
        return squadRegionFindLineCrossing(x1, z1, gSquadsSplitX, gSquadsSplitZ, node->above) |
               squadRegionFindLineCrossing(gSquadsSplitX, gSquadsSplitZ, x2, z2, node->below);
    }
    return squadRegionFindLineCrossing(x1, z1, gSquadsSplitX, gSquadsSplitZ, node->above) ||
           squadRegionFindLineCrossing(gSquadsSplitX, gSquadsSplitZ, x2, z2, node->below);
}

s32 DoesLineCrossRegion(f32 x1, f32 z1, f32 x2, f32 z2, SquadRegion *region, SquadRegionHit *hit, s32 vertex, u8 source) {
    SquadRegion *hitRegion;
    SquadRegion *startRegion = rl_GetRegion(source);
    SquadRegionPoint *point;

    if (region < gSquadsRegions || gSquadsRegionCount < region - gSquadsRegions || (u32) region->count < 3) {
        return 0;
    }
    gSquadsRegionRoot = region->root;
    gSquadsRegionEdges = region->edges;
    gSquadsLineX1 = x1;
    gSquadsLineZ1 = z1;
    gSquadsLineX2 = x2;
    gSquadsLineZ2 = z2;
    gSquadsHitDistance = 0xFFFFFFFFU;
    gSquadsLineHit = hit;
    squadRegionFindLineCrossing(x1, z1, x2, z2, gSquadsRegionRoot);
    if (gSquadsHitDistance == 0xFFFFFFFFU) {
        return 0;
    }
    if (hit != NULL) {
        hit->x = gSquadsHitX;
        hit->z = gSquadsHitZ;
        hit->vertex = gSquadsHitVertex;
        hit->region = gSquadsHitRegion;
        hitRegion = rl_GetRegion(gSquadsHitRegion);
        squadGetAdjacentRegionVertices(hitRegion, hit->vertex, &hit->prev, &hit->next);
        if (vertex != -1) {
            point = &startRegion->points[vertex];
            if (gSquadsLineX1 == point->x && gSquadsLineZ1 == point->z &&
                !rl_IsPointInRegion(((gSquadsHitX - gSquadsLineX1) >> 1) + gSquadsLineX1,
                                    ((gSquadsHitZ - gSquadsLineZ1) >> 1) + gSquadsLineZ1, region)) {
                hit->x = point->x;
                hit->z = point->z;
                hit->vertex = vertex;
                hit->region = source;
                squadGetAdjacentRegionVertices(startRegion, vertex, &hit->prev, &hit->next);
                hit->atVertex = 0;
                return 1;
            }
        }
        point = &hitRegion->points[hit->vertex];
        if (gSquadsHitX == point->x && gSquadsHitZ == point->z) {
            hit->atVertex = 1;
        } else {
            hit->prev = hit->vertex;
            hit->vertex = 0xFF;
            hit->atVertex = 0;
        }
    }
    return 1;
}

s32 IsPointInRegionIdx(f32 x, f32 z, s32 index) {
    return rl_IsPointInRegion(x, z, &gSquadsRegions[index]);
}

s32 DoesLineCrossRegionIdx(f32 x1, f32 z1, f32 x2, f32 z2, s32 index, SquadRegionHit *hit, s32 vertex, u8 source) {
    return rl_DoesLineCrossRegion(x1, z1, x2, z2, &gSquadsRegions[index], hit, vertex, source);
}

void squadsChangeLevel(s32 level, s32 arg) {
    if (!gSquadsLevelPending) {
        gSquadsLevelArg = arg;
        gSquadsLevel = level;
        gSquadsLevelPending = 1;
    }
}

void _AutoInit00003(void) {
    rl_squadsInitAIArrays(rl_GlobalStartOfRomdefList, rl_GlobalSizeOfRomdefList);
}
