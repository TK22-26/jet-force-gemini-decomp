#include "objects.h"
#include "audio.h"
#include "camera.h"
#include "camlight.h"
#include "common.h"
#include "math.h"
#include "math/math.h"
#include "memory.h"
#include "menu.h"
#include "models.h"
#include "joy.h"
#include "level.h"
#include "lights.h"
#include "pi.h"
#include "runLink.h"
#include "squads.h"
#include "staticcamera.h"
#include "textures.h"
#include "track.h"

#define ASSET_LEVEL_OBJECT_OFFSETS 0x1C
#define ASSET_LEVEL_OBJECTS 0x1D
#define ASSET_OBJECT_DEFS 0x2F

#define ROMDEF_LIST_SIZE 0x3000
#define ROMDEF_HEADER_SIZE 0x10
#define OBJECT_LIST_COUNT 0x200 // Capacities allocated in overlay 34
#define NO_ADD_OBJECT_LIST_COUNT 0x40
#define OBJECT_TEMP_BUFFER_SIZE 0x2000
#define OBJECT_TEMP_BUFFER_SIZE_LARGE 0x4000

/* Top two bits of a model id pick the kind of asset. */
#define ASSET_TYPE_MASK 0xC000
#define ASSET_TYPE_TEXTURE 0xC000
#define ASSET_TYPE_SPRITE 0x8000
#define ASSET_ID_MASK 0x3FFF

/* Sprite attached to an object, as stored in the definition. Size: 0xC bytes */
typedef struct SpritePartDef {
    /* 0x00 */ u16 spriteId;
    /* 0x02 */ s8 unk2;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 scale;
    /* 0x06 */ u8 pad6[0x2];
    /* 0x08 */ u32 flags;
} SpritePartDef;

typedef struct ObjCollision {
    /* 0x00 */ Vec3f offset;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
} ObjCollision;

typedef struct PhysicsDef {
    /* 0x00 */ f32 gravity;
    /* 0x04 */ f32 maxSpeed;
    /* 0x08 */ f32 waterGravity;
    /* 0x0C */ f32 maxWaterSpeed;
    /* 0x10 */ s32 splashParticles;
    /* 0x14 */ u8 pad14[0x4];
    /* 0x18 */ f32 bounce;
    /* 0x1C */ u16 splashSound;
    /* 0x1E */ u16 bounceSound;
} PhysicsDef;

/* Object definition, loaded from the cartridge by objGetObjdef. */
typedef struct ObjDef {
    /* 0x00 */ f32 scale;
    /* 0x04 */ char name[0x10];
    /* 0x14 */ u16 flags;
    /* 0x16 */ u8 pad16[0x2];
    /* 0x18 */ s16 drawDistance;
    /* 0x1A */ s8 numInstances;
    /* 0x1B */ u8 classId;
    /* 0x1C */ s16 behaviorId;
    /* 0x1E */ s8 modelType;
    /* 0x1F */ s8 numModels;
    /* 0x20 */ s8 unk20;
    /* 0x21 */ s8 unk21;
    /* 0x22 */ s8 numTriggers;
    /* 0x23 */ u8 pad23[0x2];
    /* 0x25 */ s8 numLights;
    /* 0x26 */ u8 numFlares;
    /* 0x27 */ u8 pad27[0x7];
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 pad2F;
    /* 0x30 */ s32 *modelIds;
    /* 0x34 */ s32 *childDefIds;
    /* 0x38 */ void *unk38;
    /* 0x3C */ SpritePartDef *spriteParts;
    /* 0x40 */ ObjHeaderParticleEntry *triggers;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ void *lights;
    /* 0x4C */ void *flares;
    union {
        /* 0x50 */ void *unk50;
        /* 0x50 */ ObjCollision *collision;
    };
    /* 0x54 */ f32 shadowScale;
    /* 0x58 */ u8 pad58[0x8];
    /* 0x60 */ s8 unk60;
    /* 0x61 */ u8 shadowType;
    /* 0x62 */ u8 unk62;
    /* 0x63 */ u8 unk63;
    /* 0x64 */ s16 shadowTextureId;
    /* 0x66 */ u16 unk66;
    /* 0x68 */ u8 pad68[0xA];
    /* 0x72 */ s8 rippleType;
    /* 0x73 */ u8 pad73[0x2F];
    /* 0xA2 */ u8 scrollTexture; // 0xFF = none
    /* 0xA3 */ u8 scrollModel; // 0xFF = all
    /* 0xA4 */ s8 scrollSpeedU;
    /* 0xA5 */ s8 scrollSpeedV;
    /* 0xA6 */ u8 numAssets;
    /* 0xA7 */ u8 unkA7;
    /* 0xA8 */ u16 *assetIds;
    /* 0xAC */ void **assets;
    /* 0xB0 */ void *unkB0;
    /* 0xB4 */ s16 unkB4;
    /* 0xB6 */ s16 unkB6;
    /* 0xB8 */ s16 unkB8;
    /* 0xBA */ u8 unkBA;
    /* 0xBB */ u8 unkBB;
    /* 0xBC */ f32 unkBC;
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ f32 unkC4;
    /* 0xC8 */ f32 unkC8;
    /* 0xCC */ f32 lodDistance; // 0 = unused
    union {
        /* 0xD0 */ void *unkD0;
        /* 0xD0 */ PhysicsDef *physics;
    };
    /* 0xD4 */ s16 *animEvents;
    /* 0xD8 */ s16 animEventsId;
} ObjDef;

/* Level object record used when spawning. */
typedef struct SpawnEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 angle;
} SpawnEntry;

/* Size: 0x12 bytes */
typedef struct PlayerSpawn {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 roll;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 yaw;
    /* 0x10 */ s8 playerIndex;
    /* 0x11 */ u8 character;
} PlayerSpawn;

/* Size: 0x10 bytes */
typedef struct ChildSpawn {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0C */ void *owner;
} ChildSpawn;

typedef struct SetupPlayer {
    union {
        /* 0x000 */ s32 flags;
        struct {
            /* 0x000 */ u32 flagsHi : 4;
            /* 0x000 */ u32 hidden : 1;
            /* 0x000 */ u32 flagsLo : 27;
        };
        struct {
            /* 0x000 */ s8 unk0;
            /* 0x001 */ s8 character;
        };
    };
    /* 0x004 */ u8 pad4[0xF8];
    /* 0x0FC */ void *startPoint;
    /* 0x100 */ u8 pad100[0x40C];
    /* 0x50C */ void *child;
} SetupPlayer;

/* Size: 0x20 bytes */
typedef struct ObjectShadow {
    /* 0x00 */ f32 scale;
    /* 0x04 */ TextureHeader *texture;
    /* 0x08 */ u16 frame;
    /* 0x0A */ u16 frameSpeed;
    /* 0x0C */ u8 flags;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 pad10[0xC];
    /* 0x1C */ s32 model;
} ObjectShadow;

typedef struct SetupLighting {
    /* 0x00 */ f32 intensity;
    /* 0x04 */ u8 red;
    /* 0x05 */ u8 green;
    /* 0x06 */ u8 blue;
    /* 0x07 */ u8 alpha;
    /* 0x08 */ u8 pad8[0x4];
    /* 0x0C */ u8 max;
    /* 0x0D */ u8 min;
    /* 0x0E */ u8 padE[0x17];
    /* 0x25 */ u8 lightMax;
    /* 0x26 */ u8 pad26;
    /* 0x27 */ u8 lightMin;
} SetupLighting;

/* Size: 0x34 bytes */
typedef struct SetupHitSphere {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 vertexIndex;
    /* 0x08 */ s8 matrixIndex;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ Vec3f unkC;
    /* 0x18 */ u8 pad18[0xC];
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ u8 unk30_7 : 1;
    /*      */ u8 unk30_6 : 1;
    /*      */ u8 unk30_0 : 6;
} SetupHitSphere;

/* Size: 0x44 bytes */
typedef struct SetupHit {
    /* 0x00 */ u8 pad0[0x9];
    /* 0x09 */ u8 flags;
    /* 0x0A */ u8 padA[0x2];
    /* 0x0C */ Vec3f unkC;
    /* 0x18 */ Vec3f unk18;
    /* 0x24 */ u8 pad24[0xE];
    /* 0x32 */ s16 numSpheres;
    /* 0x34 */ u8 pad34[0xC];
    /* 0x40 */ SetupHitSphere *spheres;
} SetupHit;

/* View of ModelSphere with the fields copied to a hit sphere. Size: 0xC bytes */
typedef struct HitSphereDef {
    /* 0x00 */ u16 vertexIndex;
    /* 0x02 */ s8 matrixIndex;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u16 unk4;
    /* 0x06 */ u16 unk6;
    /* 0x08 */ f32 radius;
} HitSphereDef;

/* Sprite attached to an object. Size: 0x14 bytes */
typedef struct SpritePart {
    /* 0x00 */ TextureSprite *sprite;
    /* 0x04 */ s8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x08 */ f32 scale;
    /* 0x0C */ u32 flags;
    /* 0x10 */ f32 frame;
} SpritePart;

struct SetupObject;

typedef struct SetupPhit {
    /* 0x000 */ Matrix mtx[4]; // Two to local space, then two to world space
    /* 0x100 */ u8 pad100[0x28];
    /* 0x128 */ s16 prevYRotation;
    /* 0x12A */ u8 pad12A;
    /* 0x12B */ u8 mtxIndex;
    /* 0x12C */ s16 moving;
    /* 0x12E */ u8 pad12E[0x6];
    /* 0x134 */ s32 unk134;
} SetupPhit;

/* Child objects. Size: 0x34 bytes */
typedef struct SetupUnk60 {
    /* 0x00 */ s32 count;
    /* 0x04 */ struct SetupObject *objects[10];
    /* 0x2C */ void *unk2C;
    /* 0x30 */ u8 *unk30;
} SetupUnk60;

/* Size: 0x28 bytes */
typedef struct ObjectPhysics {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ s16 hit;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 waterHeight;
    /* 0x14 */ f32 speed;
    /* 0x18 */ SoundMask *sound;
    /* 0x1C */ struct SetupObject *platform; // Object it rests on
    /* 0x20 */ Object *ignore;
    /* 0x24 */ u8 pad24[0x4];
} ObjectPhysics;

/* View of Object with the fields used while it is being created, updated and drawn. Sub-structures
   are packed behind it, and addressed relative to the temporary buffer first. */
typedef struct SetupObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x4];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 animFrame; // 0 to 1
    /* 0x2C */ s16 defId;
    /* 0x2E */ s16 block;
    /* 0x30 */ f32 cameraDistance;
    /* 0x34 */ f32 drawDistance;
    /* 0x38 */ u8 pad38;
    /* 0x39 */ u8 opacity;
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ s8 animIndex;
    /* 0x3C */ SpawnEntry *entry;
    /* 0x40 */ ObjDef *header;
    /* 0x44 */ ModelVertex *vertices;
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ s16 objectID;
    /* 0x4C */ SetupHit *hit;
    /* 0x50 */ ObjectShadow *shadow;
    /* 0x54 */ SetupLighting *lighting;
    /* 0x58 */ u8 *ripple;
    /* 0x5C */ SetupPhit *phit;
    /* 0x60 */ SetupUnk60 *unk60;
    /* 0x64 */ SpritePart *spriteParts;
    union {
        /* 0x68 */ SetupPlayer *player;
        /* 0x68 */ void *data; // Layout depends on the behavior
    };
    /* 0x6C */ void **models;
    /* 0x70 */ u8 *triggers;
    /* 0x74 */ u8 *lights;
    /* 0x78 */ u8 *flares;
    union {
        /* 0x7C */ u8 *unk7C;
        /* 0x7C */ ObjectPhysics *physics;
    };
    /* 0x80 */ u8 *unk80;
    /* 0x84 */ s32 unk84;
    union {
        /* 0x88 */ s32 playerIndex;
        /* 0x88 */ s32 unk88;
    };
    union {
        /* 0x8C */ s32 startId;
        /* 0x8C */ s32 colour;
    };
    /* 0x90 */ u8 numSpriteParts;
    /* 0x91 */ u8 unk91;
    /* 0x92 */ u8 pad92;
    /* 0x93 */ u8 targetMode[4]; // For each camera
    union {
        struct {
            /* 0x97 */ u8 unk97;
            /* 0x98 */ u8 unk98;
            /* 0x99 */ u8 unk99;
            /* 0x9A */ u8 unk9A;
        };
        /* 0x97 */ u8 targetSphere[4]; // 0xFF = whole object
    };
    /* 0x9B */ u8 targetTimer[4];
    /* 0x9F */ u8 blinkMode;
    /* 0xA0 */ u8 unkA0;
    /* 0xA4 */ struct SetupObject *dependancy; // What this object registered with, or the one before it
    /* 0xA8 */ struct SetupObject *dependant; // Next object in the list
    /* 0xAC */ f32 prevAnimFrame;
    /* 0xB0 */ f32 animSpeed;
    /* 0xB4 */ void *modelList[1];
} SetupObject;

extern s8 D_800A0898_A1498;
extern Object *D_800A0834_A1434;
extern s16 *D_800A0930_A1530[9];
extern s16 D_800A0954_A1554[8];
extern s16 D_800A0964_A1564[8];
extern u8 D_800A0974_A1574;
extern u8 D_800A097C_A157C;
extern s32 D_800A333C_A3F3C;
extern void *D_800A3340_A3F40;
extern char *D_800A3344_A3F44;
extern s32 D_800A3348_A3F48;
extern void *objTempBuf;
extern s32 objTempBufSize;
extern s32 D_800F2C8C_B177C;
extern s32 D_800F2C90_B1780;
extern s32 D_800F2CA0_B1790; // Texture loaded by wakeSetupRipple
extern MemoryPoolSlot *objregion;
extern Object **NoAddObjList;
extern s32 D_800F2CE8_B17D8[2];
extern s32 *D_800F2CF0_B17E0[2];
extern s16 *objindex;
extern s32 D_800F2D00_B17F0;
extern Object **playerlist;
extern Object **deletelist;
extern Object *D_800F2D14_B1804;
extern s32 D_800F2EA0_B1990[16];
extern s32 D_800F2F20_B1A10[16];
extern s32 *RomTab;
extern s32 MaxTypes;
extern ObjDef **objdeflist;
extern u16 *objdefno;
extern s8 raceGameSingleScreen;
extern u8 racingCharacter;

void resetVars(void);
void objDoFrees(void);
void objDestroyObject(Object *obj, s32 arg1);
ObjDef *objGetObjdef(s32 defId);
void objFreeObjdef(s32 defId);
int objIsDeferredToSquads(int objectId);
void objDeleteRomDef(RomDefHeader *entry);
s32 objGetBehaviorSetupFlags(s32 behaviorId);
s32 objReserveBehaviorData(SetupObject *obj, void *addr);
void objFreeModelList(SetupObject *obj, s32 numModels, s32 modelType);
s32 objLoadAttachments(SetupObject *obj);
s32 objSetupParticleTriggers(SetupObject *obj, void *addr);
s32 objSetupPhysics(SetupObject *obj, void *addr);
s32 objSetupShadow(SetupObject *obj, void *addr);
s32 objSetupHitSpheres(SetupObject *obj, void *addr, s32 objectId);
s32 objReserveModelHitState(SetupObject *obj, void *addr);
s32 objReserveModelHitContacts(SetupObject *obj, void *addr);
SetupObject *objCreateAttachedChild(s32 defId);
void objSetup(SetupObject *obj, void *entry, s32 arg2);

s32 lightInitObjectLighting(SetupObject *obj, void *lighting);
void lightSetupFlareSources(SetupObject *obj);
s32 wakeSetupRipple(SetupObject *obj, void *addr);
s32 objExplosionSetupTriggers(SetupObject *obj, void *addr, void *entry);
void objEnsureNotTargetted(Object *obj);
void partInitTrigger(void *trigger, s32 triggerType, s32 particleType);
void partInitTriggerSPPos(void *trigger, s32 triggerType, s32 particleType, s32 spIndex);
void partInitTriggerPos(void *trigger, s32 triggerType, s32 particleType, s16 x, s16 y, s16 z);
s32 trackGetBlock(f32 x, f32 y, f32 z);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 arg10, u16 flags);
void squadsRememberRomdef(RomDefHeader *entry);
void frontSetupMultiPickup(RomDefHeader *entry);
s32 controlGetPlayerSetup(s16 *x, s16 *y, s16 *z, s16 *yaw);
Game *mainGetGame(void);
s32 mainGetNumberOfPlayers(void); // main.h has u8, which gives a different copy here
s32 mainGetPlayerCharacter(s32 index);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainGetGameFlag(s32 flag);

/* Overlay functions. */
void duckshootInit(s32 numPlayers);
void mizarInit(Object *obj);
void sprintInit(void);
void modPhitInit(SetupObject *obj, s32 modelFlags);
s32 cloneSetupShadow(SetupObject *obj);
s32 cloneBlobSetup(SetupObject *obj);

/* Views used by objDestroyObject only. Behavior data is what Object 0x68 points at.
   Structs named after a number have no better evidence for a name than that behavior id. */
typedef struct FreeObject FreeObject;

typedef struct ObjectChildren {
    /* 0x00 */ s32 count;
    /* 0x04 */ FreeObject *objects[1];
} ObjectChildren;

/* Size: 0x14 bytes */
typedef struct ObjectSpriteSlot {
    /* 0x00 */ TextureSprite *sprite;
    /* 0x04 */ u8 pad4[0x10];
} ObjectSpriteSlot;

typedef struct FreeShadow {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ TextureHeader *texture;
    /* 0x08 */ u8 pad8[0x14];
    /* 0x1C */ void *clone;
} FreeShadow;

typedef struct FreeUnk7C {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ SoundMask *sound;
} FreeUnk7C;

typedef struct PlayerData {
    /* 0x000 */ u8 pad0[0xBC];
    /* 0x0BC */ SoundMask *unkBC;
    /* 0x0C0 */ ALSoundState *unkC0;
    /* 0x0C4 */ ALSoundState *unkC4;
    /* 0x0C8 */ ALSoundState *unkC8;
    /* 0x0CC */ ALSoundState *unkCC;
    /* 0x0D0 */ ALSoundState *unkD0;
    /* 0x0D4 */ ALSoundState *unkD4;
    /* 0x0D8 */ ALSoundState *unkD8;
    /* 0x0DC */ u8 padDC[0xC];
    /* 0x0E8 */ SoundMask *unkE8;
    /* 0x0EC */ SoundMask *unkEC;
    /* 0x0F0 */ SoundMask *unkF0;
    /* 0x0F4 */ u8 padF4[0xAC];
    /* 0x1A0 */ Object *unk1A0;
    /* 0x1A4 */ u8 pad1A4[0x3AC];
    /* 0x550 */ void *chargeEffect;
    /* 0x554 */ CamLight *camLight;
    /* 0x558 */ void *light;
    /* 0x55C */ Object *unk55C;
    /* 0x560 */ Object *unk560;
    /* 0x564 */ u8 pad564[0x34];
    /* 0x598 */ void *cones[4];
    /* 0x5A8 */ u8 pad5A8[0x14];
    /* 0x5BC */ Object *unk5BC;
    /* 0x5C0 */ u8 pad5C0[0x10];
    /* 0x5D0 */ ALSoundState *unk5D0;
    /* 0x5D4 */ ALSoundState *unk5D4;
    /* 0x5D8 */ ALSoundState *unk5D8;
    /* 0x5DC */ ALSoundState *unk5DC;
    /* 0x5E0 */ SoundMask *unk5E0;
    /* 0x5E4 */ SoundMask *unk5E4;
    /* 0x5E8 */ SoundMask *unk5E8;
} PlayerData;

typedef struct SidekickData {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ FreeObject *unk24;
    /* 0x28 */ u8 pad28[0x28];
    /* 0x50 */ FreeObject *unk50;
    /* 0x54 */ u8 pad54[0x20];
    /* 0x74 */ ALSoundState *unk74;
    /* 0x78 */ ALSoundState *unk78;
    /* 0x7C */ ALSoundState *unk7C;
    /* 0x80 */ ALSoundState *unk80;
} SidekickData;

typedef struct Behavior7Data {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ SoundMask *unk8;
    /* 0x0C */ SoundMask *unkC;
} Behavior7Data;

typedef struct Behavior20Data {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ FreeObject *unk8;
    /* 0x0C */ FreeObject *unkC;
    /* 0x10 */ FreeObject *unk10;
} Behavior20Data;

typedef struct Behavior22Data {
    /* 0x000 */ Triangle triangles[8];
    /* 0x080 */ Vertex vertices[2 * 6]; // Two buffers
    /* 0x0F8 */ TextureHeader *texture;
    /* 0x0FC */ u8 vertexBuffer;
    /* 0x0FD */ u8 unkFD;
    /* 0x0FE */ u8 padFE[0x2];
    /* 0x100 */ FreeObject *unk100;
    /* 0x104 */ u8 pad104[0x8];
    /* 0x10C */ f32 scale;
    /* 0x110 */ s32 intensity;
    /* 0x114 */ s32 opacity;
} Behavior22Data;

typedef struct SquadData {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 pad1[0x57];
    /* 0x58 */ FreeObject *members;
    /* 0x5C */ u8 pad5C[0x28];
    /* 0x84 */ SoundMask *sound;
} SquadData;

typedef struct SquaddieData {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ FreeObject *unk24;
    /* 0x28 */ FreeObject *next;
    /* 0x2C */ u16 unk2C;
    /* 0x2E */ u8 pad2E[0x76];
    /* 0xA4 */ u16 unkA4; // Model parts that were hit
    /* 0xA6 */ s16 unkA6;
    /* 0xA8 */ Object *unkA8;
    /* 0xAC */ u8 padAC[0x4];
    /* 0xB0 */ void *unkB0;
    /* 0xB4 */ Object *unkB4;
    /* 0xB8 */ SoundMask *unkB8;
    /* 0xBC */ SoundMask *unkBC;
    /* 0xC0 */ void *trackLight;
    /* 0xC4 */ void *light;
} SquaddieData;

typedef struct Behavior40Data {
    /* 0x000 */ u8 pad0[0x190];
    /* 0x190 */ TextureHeader *texture;
} Behavior40Data;

typedef struct Behavior41Data {
    /* 0x000 */ u8 pad0[0x6E8];
    /* 0x6E8 */ TextureHeader *texture;
} Behavior41Data;

typedef struct Behavior56Data {
    /* 0x00 */ void *light;
    /* 0x04 */ CamLight *camLight;
} Behavior56Data;

typedef struct Behavior76Data {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ Object *unk14;
} Behavior76Data;

typedef struct Behavior78Data {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ void *unk14;
} Behavior78Data;

typedef struct Behavior82Data {
    /* 0x000 */ u8 pad0[0x4F8];
    /* 0x4F8 */ void *lights[3];
    /* 0x504 */ SoundMask *sound;
} Behavior82Data;

typedef struct Behavior83Data {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ void *light;
} Behavior83Data;

typedef struct Behavior88Data {
    /* 0x000 */ u8 pad0[0xF30];
    /* 0xF30 */ void *lights[4];
    /* 0xF40 */ u8 padF40[0x84];
    /* 0xFC4 */ ALSoundState *sound;
} Behavior88Data;

typedef struct Behavior89Data {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ void *trackLight;
    /* 0x08 */ void *light;
} Behavior89Data;

typedef struct Behavior90Data {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ SoundMask *sound;
} Behavior90Data;

typedef struct Behavior114Data {
    /* 0x00 */ void *unk0;
    /* 0x04 */ void *unk4;
} Behavior114Data;

typedef struct Behavior125Data {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ ALSoundState *sound;
} Behavior125Data;

typedef struct Behavior132Data {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ void *light;
    /* 0x24 */ u8 pad24[0x8];
    /* 0x2C */ void *trackLight;
} Behavior132Data;

typedef struct Behavior136Data {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Object *unk10;
} Behavior136Data;

typedef struct Behavior157Data {
    /* 0x00 */ u8 pad0[0x90];
    /* 0x90 */ SoundMask *sound;
} Behavior157Data;

typedef struct SplineCamData {
    /* 0x00 */ u8 index;
} SplineCamData;

typedef struct Behavior55Data {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ SoundMask *sound;
} Behavior55Data;

typedef struct Behavior69Data {
    /* 0x00 */ Object *unk0;
} Behavior69Data;

typedef struct Behavior99Data {
    /* 0x00 */ SoundMask *sound;
} Behavior99Data;

typedef struct Behavior105Data {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ SoundMask *sound;
} Behavior105Data;

typedef struct Behavior124Data {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ SoundMask *sound;
} Behavior124Data;

typedef struct Behavior127Data {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ void *unk4;
} Behavior127Data;

typedef struct Behavior139Data {
    /* 0x00 */ SoundMask *sound;
} Behavior139Data;

/* View of Object with the fields used while it is being freed. */
struct FreeObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x14];
    /* 0x2C */ s16 defId;
    /* 0x2E */ u8 pad2E[0x12];
    /* 0x40 */ ObjDef *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ s16 objectID;
    /* 0x4C */ u8 pad4C[0x4];
    /* 0x50 */ FreeShadow *shadow;
    /* 0x54 */ u8 pad54[0x4];
    /* 0x58 */ void *ripple;
    /* 0x5C */ u8 pad5C[0x4];
    /* 0x60 */ ObjectChildren *children;
    /* 0x64 */ ObjectSpriteSlot *spriteSlots;
    /* 0x68 */ union {
        void *any;
        PlayerData *player;
        SidekickData *sidekick;
        Behavior7Data *b7;
        SplineCamData *splineCam;
        Behavior20Data *b20;
        Behavior22Data *b22;
        SquadData *squad;
        SquaddieData *squaddie;
        Behavior40Data *b40;
        Behavior41Data *b41;
        Behavior55Data *b55;
        Behavior56Data *b56;
        Behavior69Data *b69;
        Behavior76Data *b76;
        Behavior78Data *b78;
        Behavior82Data *b82;
        Behavior83Data *b83;
        Behavior88Data *b88;
        Behavior89Data *b89;
        Behavior90Data *b90;
        Behavior99Data *b99;
        Behavior105Data *b105;
        Behavior114Data *b114;
        Behavior124Data *b124;
        Behavior125Data *b125;
        Behavior127Data *b127;
        Behavior132Data *b132;
        Behavior136Data *b136;
        Behavior139Data *b139;
        Behavior157Data *b157;
    } data;
    /* 0x6C */ s32 *models; // Model, sprite or texture pointers, depending on header->modelType
    /* 0x70 */ u8 pad70[0x4];
    /* 0x74 */ void **lights;
    /* 0x78 */ CamLight **flares;
    /* 0x7C */ FreeUnk7C *unk7C;
    /* 0x80 */ u8 pad80[0x8];
    /* 0x88 */ s32 unk88; // Sound, light or child object, depending on the behavior
    /* 0x8C */ FreeObject *unk8C;
    /* 0x90 */ u8 numSpriteSlots;
    /* 0x91 */ u8 pad91[0x11];
    /* 0xA2 */ u8 unkA2;
};

extern u8 D_800A0978_A1578;
extern s32 D_800F2EE0_B19D0[16];
extern s32 arithmeticSums[];
extern s16 trackFade;
extern s16 trackFadeEnd;
extern s16 trackFadeCount;

void objFreeObject(Object *obj);
void objClearDependantRefs(SetupObject *obj);
void objRemoveAnimPlayer(Object *obj);
void objDeleteMine(Object *obj);
void objEnsureNotTargetted(Object *obj);
void partObjFreeTriggers(Object *obj);
void partNullifyCircularParticleParents(Object *obj);
void controlPlayerStopAimAndLook(Object *obj);
void cameraDeleteOverrideObject(Object *obj);
void trackLightDelete(void *trackLight);
void severedLimbDestroy(Object *obj);
void fxFreeCone(void *cone);
void wakeFreeRipple(void *ripple);

/* Overlay functions. */
void squadsTidyEventList(u32 source);
void hoovertankFree(Object *obj);
void splinecamMakeSpline(s32 index);
void TidyLinkedList(Object *obj);
void shardClusterDestroy(Object *obj);
void animshipFree(Object *obj);
void mizarFree(Object *obj);
void mantismissileFree(Object *obj);
void menuCamFacingTVCleanup(Object *obj);
void menuCamCleanup(Object *obj);
void multiCharArmCleanup(Object *obj);
void sidekickpadFree(Object *obj);
void chargeEffectFree(void *effect);
void cloneDelete(void *clone);
void cloneBlobDelete(void *clone);

/* Used by the update, movement and drawing functions. */
#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                       \
    {                                                                                  \
        Gfx *_g = (Gfx *) (pkt);                                                       \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);     \
        _g->words.w1 = (unsigned int) (vtxOffset);                                     \
    }

/* Named by diRcpTexDma in src/diRcp.c. */
#define gSPLoadTextureOffsets(pkt, offsets, count) gDma1p(pkt, G_TEXDMA, offsets, (count) * 4, 0)

#define NUM_TEXTURE_OFFSETS 20

typedef struct Track {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ s16 minX;
    /* 0x22 */ s16 maxX;
    /* 0x24 */ s16 minY;
    /* 0x26 */ s16 maxY;
    /* 0x28 */ s16 minZ;
    /* 0x2A */ s16 maxZ;
} Track;

/* Bounding box of a track block. Size: 0xC bytes */
typedef struct BlockDim {
    /* 0x00 */ s16 minX;
    /* 0x02 */ s16 minY;
    /* 0x04 */ s16 minZ;
    /* 0x06 */ s16 maxX;
    /* 0x08 */ s16 maxY;
    /* 0x0A */ s16 maxZ;
} BlockDim;

/* Player data used by objObjectsTick and objMakeGunMtx. */
typedef struct TickPlayer {
    /* 0x000 */ u8 pad0[0x3C];
    /* 0x03C */ f32 prevX;
    /* 0x040 */ f32 prevY;
    /* 0x044 */ f32 prevZ;
    /* 0x048 */ u8 pad48[0xDA];
    /* 0x122 */ s16 prevYRotation;
    /* 0x124 */ s16 prevXRotation;
    /* 0x126 */ s16 prevZRotation;
    /* 0x128 */ u8 pad128[0xD2];
    /* 0x1FA */ u8 unk1FA;
    /* 0x1FB */ u8 pad1FB[0x341];
    /* 0x53C */ s8 unk53C;
} TickPlayer;

typedef struct DoorData {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ f32 unk4;
    /* 0x08 */ u8 pad8[0x2C];
    /* 0x34 */ s16 openDistance;
    /* 0x36 */ u8 pad36[0xC];
    /* 0x42 */ u8 type;
} DoorData;

typedef struct ShardClusterData {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ Gfx *dList;
    /* 0x10 */ u8 pad10[0xC];
    /* 0x1C */ u8 textured;
} ShardClusterData;

/* SeveredLimbData in models.h covers the first 0xC bytes, src/spranim.c names the rest. */
typedef struct SeveredLimbDraw {
    /* 0x00 */ SeveredLimbData limb;
    /* 0x0C */ Gfx *limbModel;
    /* 0x10 */ Gfx *stumpModel;
} SeveredLimbDraw;

/* Behavior 157 */
typedef struct LineData {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ Vec3f end;
} LineData;

/* Behavior 162 */
typedef struct TracerData {
    /* 0x00 */ Triangle triangles[2];
    /* 0x20 */ u8 pad20[0x43];
    /* 0x63 */ u8 unk63;
    /* 0x64 */ u8 pad64[0x8];
    /* 0x6C */ f32 width;
} TracerData;

/* Behavior 37 */
typedef struct ElectrocutionData {
    /* 0x00 */ Object *target;
    /* 0x04 */ u8 pad4[0xC];
    /* 0x10 */ s16 vertexIndices[6];
    /* 0x1C */ u8 pad1C[0x7];
    /* 0x23 */ u8 unk23;
} ElectrocutionData;

/* Behavior 152 */
typedef struct FireData {
    /* 0x000 */ Triangle triangles[6][16];
    /* 0x600 */ Vertex vertices[6][18];
    /* 0xA38 */ u8 padA38[0x1C];
    /* 0xA54 */ f32 spriteScale;
    /* 0xA58 */ u8 padA58[0x1E];
    /* 0xA76 */ s16 spriteAngle;
    /* 0xA78 */ s16 unkA78;
    /* 0xA7A */ u8 padA7A[0x5];
    /* 0xA7F */ u8 drawSprite;
    /* 0xA80 */ u8 padA80[0x3];
    /* 0xA83 */ u8 colourIndex;
} FireData;

/* Behavior 145 */
typedef struct Behavior145Data {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 red;
    /* 0x02 */ u8 green;
    /* 0x03 */ u8 blue;
} Behavior145Data;

/* Behavior 38 */
typedef struct Behavior38Data {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ u8 red2;
    /* 0x19 */ u8 green2;
    /* 0x1A */ u8 blue2;
    /* 0x1B */ u8 pad1B[0xD];
    /* 0x28 */ u8 red1;
    /* 0x29 */ u8 green1;
    /* 0x2A */ u8 blue1;
} Behavior38Data;

/* Level entry of behavior 57 */
typedef struct ColourCycleEntry {
    /* 0x00 */ u8 pad0[0xD];
    /* 0x0D */ u8 cycles; // 0x80 = enabled, then two 3-bit indices
} ColourCycleEntry;

extern Object **animplayerlist;
extern f32 obj_olddt;
extern s32 D_800F2C94_B1784;
extern Gfx *D_800F2CC8_B17B8;
extern Mtx *D_800F2CCC_B17BC;
extern Vertex *D_800F2CD0_B17C0;
extern f32 D_800F2E98_B1988;
extern u32 NullTextureOffsets[NUM_TEXTURE_OFFSETS];
extern Triangle D_800A09A8_A15A8[2];
extern Vertex D_800A09C8_A15C8[4];
extern Triangle D_800A09F0_A15F0[2];
extern u32 D_800A0A10_A1610[2][2];
extern s16 D_800A0BD8_A17D8[];
extern s32 refractThisObject;

s8 mainGetPauseMode(void);
Track *trackGetTrack(void);
BlockDim *trackBlockDim(s32 block);
void trackGetFog(s32 playerID, s16 *near, s16 *far, s16 *unk18, u8 *r, u8 *g, u8 *b, s8 *unk33);
s32 texAnimateSprite(TextureSprite *sprite, u32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void hitUpdate(void);
Object **hitGetHitModels(s32 *count);
void hitModelsTick(void);
void explosionHitTick(s32 updateRate);
void lightUpdateObjects(void);
void wakeUpdateRipple(Object *obj, s32 updateRate);
void controlPlayer(Object *obj, s32 updateRate);
void controlRestartPlayer(Object *obj, void *data);
s32 controlPlayerOpeningChest(Object *obj, void *data);
void doorSwitchControl(Object *obj, s32 updateRate);
void fxDrawLine3D(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2, u8 colour);
void objDrawShockWave(Gfx **dList, Mtx **mtx, Object *obj);
void camDoSpriteDirect(Gfx **dList, Mtx **mtx, Vertex **vtx, TextureSprite *sprite, s16 x, s16 y, s16 z, s16 angle,
                       f32 scale, f32 frame, s32 flags, u8 opacity);

void objUpdateObject(Object *obj, s32 updateRate);
void objScrollTexture(SetupObject *obj, s32 updateRate);
void objUpdateMineSound(void);
void objPrintModelObject(SetupObject *obj);
void objDrawMuzzleFlash(Gfx **dList, Mtx **mtx, SetupObject *obj);
void objPrintShardCluster(SetupObject *obj);
void objPrintSeveredLimb(SetupObject *obj);
void objDrawLaserBeamLine(SetupObject *obj);
void objDrawSimpleObject(SetupObject *obj, Vertex *vertices, s32 numVertices, Triangle *triangles, s32 numTriangles,
                         TextureHeader *texture, s32 flags, s32 texOffset, f32 scale, s32 intensity, s32 opacity);
void objDrawTracer(Gfx **dList, Vertex **vtx, TextureHeader *texture, Triangle *triangles, Vec3f *start, Vec3f *end,
                   f32 width, u32 primColour, u32 envColour, s32 flags);

/* Overlay functions. */
void duckshootUpdate(s32 numPlayers, s32 updateRate);
void sprintUpdate(s32 updateRate);
void shrinkbeamSoundUpdate(void);
void cutcameraControl(Object *obj, s32 updateRate);
void blastdoorControl(Object *obj, s32 updateRate);
void nightvisionpadControl(Object *obj, s32 updateRate);
void beamDraw(Gfx **dList, Mtx **mtx, SetupObject *obj);
void SquaddieLightAndAnimate(Object *obj);
s32 GetVtxPosition(Object *obj, s32 vertexIndex, f32 *x, f32 *y, f32 *z);
void FatBobDrawShockWave(Gfx **dList, Mtx **mtx, SetupObject *obj);
void objDrawInvincibilityShield(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void teleportEffectDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void lightShowDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void mantisboltDraw(Gfx **dList, Mtx **mtx, SetupObject *obj);
void mizarEyeBeamDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void mizarElectroDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void mizarImpactDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void mizarRockStormDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void mizarFireBallDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void mizarDeathDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void twisterDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);
void WaterBossDrawSprites(SetupObject *obj, Gfx **dList, Mtx **mtx, Vertex **vtx, TextureSprite *sprite, s32 flags,
                          u8 opacity, s32 arg7);

/* Used by the model, weapon and effect drawing functions. */
/* Values of targetMode in SetupObject, one for each camera. */
#define TARGET_MODE_NONE 0
#define TARGET_MODE_FLASH 1
#define TARGET_MODE_BOX 2
#define TARGET_MODE_CROSSHAIR 3
#define TARGET_MODE_OCTAGON 4
#define TARGET_MODE_HIDDEN 5
#define TARGET_MODE_COLOUR 6

/* gSPPolygon built on gDma1p. The muzzle flash code only matches this form. */
#define gSPPolygonDMA(pkt, ptr, numTris, texEnabled) \
    gDma1p(pkt, G_POL, ptr, (numTris) * 16, (((numTris) - 1) << 4) | (texEnabled))

struct Cone;

/* Player data used while drawing. */
typedef struct DrawPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x46];
    /* 0x048 */ f32 squash;
    /* 0x04C */ u8 pad4C[0x2C];
    /* 0x078 */ Matrix gunMtx;
    /* 0x0B8 */ u8 padB8[0x56];
    /* 0x10E */ s16 unk10E;
    /* 0x110 */ u8 pad110[0x87];
    /* 0x197 */ u8 unk197;
    /* 0x198 */ u8 pad198[0x62];
    /* 0x1FA */ u8 unk1FA;
    /* 0x1FB */ u8 pad1FB[0x341];
    /* 0x53C */ s8 unk53C;
    /* 0x53D */ u8 pad53D[0x3];
    /* 0x540 */ u32 unk540_26 : 6;
    /*       */ u32 muzzleFlash : 1;
    /*       */ u32 unk540_0 : 25;
    /* 0x544 */ Vec3f muzzlePos;
    /* 0x550 */ void *chargeEffect;
    /* 0x554 */ u8 pad554[0xC];
    /* 0x560 */ struct SetupObject *cannon;
    /* 0x564 */ u8 pad564[0x34];
    /* 0x598 */ struct Cone *cones[4];
    /* 0x5A8 */ u8 pad5A8[0x4];
    /* 0x5AC */ u8 coneOpacity[4];
    /* 0x5B0 */ s8 conePoints[4];
    /* 0x5B4 */ s8 coneMatrices[4];
} DrawPlayer;

/* Behavior 152, used by the flamethrower. */
typedef struct CannonData {
    /* 0x000 */ u8 pad0[0xA58];
    /* 0xA58 */ f32 unkA58;
    /* 0xA5C */ f32 unkA5C;
    /* 0xA60 */ u8 padA60[0x21];
    /* 0xA81 */ u8 unkA81;
} CannonData;

/* Behavior 7 */
typedef struct DoorDrawData {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ s32 intensity;
} DoorDrawData;

typedef struct MuzzleFlashData {
    /* 0x00 */ u8 point; // Index into the muzzle points of the owner's model
    /* 0x01 */ u8 type;
} MuzzleFlashData;

/* Size: 0x10 bytes */
typedef struct MuzzleFlashPart {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ Triangle *triangles;
    /* 0x08 */ f32 scale;
    /* 0x0C */ u8 numVertices;
    /* 0x0D */ u8 numTriangles;
    /* 0x0E */ u8 textureIndex;
} MuzzleFlashPart;

typedef struct SquadronView {
    /* 0x00 */ u8 pad0[0x2];
    /* 0x02 */ u8 scale;
    /* 0x03 */ u8 pad3[0x29];
    /* 0x2C */ u16 objectId;
} SquadronView;

extern u8 D_800A0A20_A1620; // Draw the next lower level of detail
extern MuzzleFlashPart D_800A0BEC_A17EC[2];
extern MuzzleFlashPart D_800A0C0C_A180C[1];
extern MuzzleFlashPart D_800A0C1C_A181C[1];
extern Vec3s D_800A0C2C_A182C[8]; // Rotation of the muzzle flash for each character
extern u8 D_800A0C5C_A185C;
extern u8 D_800A0C60_A1860;
extern u8 D_800A0C64_A1864;
extern u8 D_800A0C68_A1868;
extern u8 D_800A0C6C_A186C;

void lightObject(SetupObject *obj, ModelInstance_JFG *modInst, SetupLighting *lighting, f32 *joints);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix mf);
void camPushMuzzleMtx(Gfx **dList, Mtx **mtx, Vec3f *point, Matrix rotation);
void camScaleModelMtx(Gfx **dList, Mtx **mtx, f32 scale);
f32 camGetProjZ(f32 x, f32 y, f32 z);
void mathRpyXyzMtx(Matrix dest, ObjectTransform *trans);
s32 squadsIsTribal(s32 objectId);
void viGetCurrentSize(s32 *width, s32 *height);
void fxDrawCone(Gfx **dList, struct Cone *cone, s32 flags, u8 alpha);
void fxDrawLine(s16 x1, s16 y1, s16 x2, s16 y2, u8 colour);

void objPrintObjectByType(SetupObject *obj);

/* Overlay functions. */
void animseqMuzzleFlash(Gfx **dList, Mtx **mtx, SetupObject *obj);
void chargeEffectDraw(Gfx **dList, Mtx **mtx, void *effect, Vec3s *rotation, Vec3f *point, Matrix gunMtx);
void mantisSplitGfx(Gfx **dList, SetupObject *obj, s32 part);
void ShirukenPushMtx(Gfx **dList, Mtx **mtx, SetupObject *obj);
void mizarHandBitPushMtx(Gfx **dList, Mtx **mtx, SetupObject *obj);
void minePushMtx(Gfx **dList, Mtx **mtx, SetupObject *obj);
void windowDrawBeams(Gfx **dList, Mtx **mtx, SetupObject *obj);
void glassDraw(Gfx **dList, Mtx **mtx, SetupObject *obj);
void blastdoorDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, SetupObject *obj);

/* Used by the behavior switches and the physics function. */

/* Level entry of behavior 39 */
typedef struct ExplosionSizeEntry {
    /* 0x00 */ u8 pad0[0x31];
    /* 0x31 */ u8 unk31;
    /* 0x32 */ u8 unk32;
} ExplosionSizeEntry;

/* Values of ObjectPhysics flags. */
#define PHYSICS_IN_WATER 0x1
#define PHYSICS_RESTING 0x2
#define PHYSICS_ATTACHED 0x4
#define PHYSICS_SLIDING 0x8

/* Flags of squadsAddInterestingEvent set by the physics function. */
#define PHYSICS_EVENT_SOUND 0x1
#define PHYSICS_EVENT_PARTICLES 0x4

/* Result of trackGetIntersect. */
typedef struct PhysicsIntersect {
    /* 0x00 */ SetupObject *object;
    /* 0x04 */ f32 normal[3];
    /* 0x10 */ u8 pad10[0x14];
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 pad26[0x2];
} PhysicsIntersect;

s32 objMoveXYZ(SetupObject *obj, f32 x, f32 y, f32 z);
f32 camGetProjZ(f32 x, f32 y, f32 z);
void hitModelInit(SetupObject *obj);
void partUpdateTriggers(Object *obj, s32 updateRate);
void squadsAddInterestingEvent(s32 source, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, PhysicsIntersect *result);

void objUpdatePhysics(SetupObject *obj, s32 updateRate);
void objDispatchAnimEvents(SetupObject *obj);

/* Init functions, resident. */
void sidekickInit(SetupObject *obj, void *entry);
void controlPlayerInit(SetupObject *obj, void *entry);
void animInit(SetupObject *obj, void *entry, s32 arg2);
void spranimInit(SetupObject *obj, void *entry);
void sprasjiInit(SetupObject *obj, void *entry);
void hitanimInit(SetupObject *obj, void *entry);
void explosionInit(SetupObject *obj, void *entry);
void muzzleFlashInit(SetupObject *obj, void *entry);
void shockwaveInit(SetupObject *obj, void *entry);
void expspriteInit(SetupObject *obj, void *entry);
void lightAdjustGlowingLight(SetupObject *obj);
void severedLimbInit(SetupObject *obj, void *entry);
void dropletInit(SetupObject *obj, void *entry);
void splashInit(SetupObject *obj, void *entry);
void waterbubbleInit(SetupObject *obj, void *entry);
void invisibilityInit(SetupObject *obj, void *entry);
void animplayerInit(SetupObject *obj, void *entry);
void animdroidInit(SetupObject *obj, void *entry);

/* Init functions, overlays. */
void treeInit(SetupObject *obj, void *entry);
void fishInit(SetupObject *obj, void *entry, s32 arg2);
void fishfoodInit(SetupObject *obj, void *entry);
void exitInit(SetupObject *obj, void *entry);
void audioPointInit(SetupObject *obj, void *entry);
void audioLineInit(SetupObject *obj, void *entry);
void staticcamInit(SetupObject *obj, void *entry);
void setupInit(SetupObject *obj, void *entry);
void doorInit(SetupObject *obj, void *entry);
void doorSwitchInit(SetupObject *obj, void *entry);
void keyInit(SetupObject *obj, void *entry);
void fogInit(SetupObject *obj, void *entry);
void skyInit(SetupObject *obj, void *entry);
void texscrollInit(SetupObject *obj, void *entry, s32 arg2);
void rgbalightInit(SetupObject *obj, void *entry, s32 arg2);
void buoyInit(SetupObject *obj, void *entry, s32 arg2);
void weatherInit(SetupObject *obj, void *entry);
void lensflareInit(SetupObject *obj, void *entry);
void flareswitchInit(SetupObject *obj, void *entry, s32 arg2);
void waveswellInit(SetupObject *obj, void *entry, s32 arg2);
void butterflyInit(SetupObject *obj, void *entry, s32 arg2);
void hitstaticInit(SetupObject *obj, void *entry);
void hitBridgeInit(SetupObject *obj, void *entry);
void bubblerInit(SetupObject *obj, void *entry);
void frogInit(SetupObject *obj, void *entry);
void splinecamnodeInit(SetupObject *obj, void *entry, s32 arg2);
void laserboltInit(SetupObject *obj, void *entry);
void shrinkbeamInit(SetupObject *obj, void *entry);
void trackbeamInit(SetupObject *obj, void *entry);
void missileInit(SetupObject *obj, void *entry);
void CyborgMissileInit(SetupObject *obj, void *entry);
void TwinkleInit(SetupObject *obj, void *entry);
void grenadeInit(SetupObject *obj, void *entry);
void zombieFlobInit(SetupObject *obj, void *entry);
void ShirukenInit(SetupObject *obj, void *entry);
void MaggotBombInit(SetupObject *obj, void *entry);
void FlowerBoltInit(SetupObject *obj, void *entry);
void LaserBeamInit(SetupObject *obj, void *entry);
void SpiderSpitInit(SetupObject *obj, void *entry);
void SquadronInit(SetupObject *obj, void *entry);
void SquaddieInit(SetupObject *obj, void *entry);
void AIPointInit(SetupObject *obj, void *entry);
struct AIJunctionEntry;
void AIJunctionInit(SetupObject *obj, struct AIJunctionEntry *entry);
void spinlightInit(SetupObject *obj, void *entry);
void FatBobShockWaveInit(SetupObject *obj, void *entry);
void overrideCInit(SetupObject *obj, void *entry, s32 arg2);
void weaponPickupInit(SetupObject *obj, void *entry);
void healthPickupInit(SetupObject *obj, void *entry, s32 arg2);
void ammoPickupInit(SetupObject *obj, void *entry);
void beamInit(SetupObject *obj, void *entry, s32 arg2);
void shardClusterInit(SetupObject *obj, void *entry);
void electrocutionInit(SetupObject *obj, void *entry);
void menuCamInit(SetupObject *obj, void *entry);
void menuCamFocusInit(SetupObject *obj, void *entry);
void refuelInit(SetupObject *obj, void *entry);
void glassInit(SetupObject *obj, void *entry);
void invincibilityInit(SetupObject *obj, void *entry);
void invincibilityShieldInit(SetupObject *obj, void *entry);
void teleportEffectInit(SetupObject *obj, void *entry);
void fireExplosionInit(SetupObject *obj, void *entry);
void smokingfireInit(SetupObject *obj, void *entry);
void fireringInit(SetupObject *obj, void *entry);
void twisterInit(SetupObject *obj, void *entry);
void grubInit(SetupObject *obj, void *entry);
void mineInit(SetupObject *obj, void *entry);
void hitfragmentInit(SetupObject *obj, void *entry);
void flareInit(SetupObject *obj, void *entry);
void mrhintsInit(SetupObject *obj, void *entry);
void multiCharArmInit(SetupObject *obj, void *entry);
void damagecrateInit(SetupObject *obj, void *entry, s32 arg2);
void sidekickpadInit(SetupObject *obj, void *entry);
void totemPoleInit(SetupObject *obj, void *entry);
void floatingInit(SetupObject *obj, void *entry);
void collectableInit(SetupObject *obj, void *entry);
void animshipInit(SetupObject *obj, void *entry);
void mainclusterInit(SetupObject *obj, void *entry);
void smallclusterInit(SetupObject *obj, void *entry);
void animswitchInit(SetupObject *obj, void *entry);
void chestInit(SetupObject *obj, void *entry);
void cutcameraInit(SetupObject *obj, void *entry);
void fireflyInit(SetupObject *obj, void *entry);
void robottargetInit(SetupObject *obj, void *entry);
void robotcollectableInit(SetupObject *obj, void *entry);
void robotcheckInit(SetupObject *obj, void *entry);
void dopplerPointInit(SetupObject *obj, void *entry);
void mizarAISetup(SetupObject *obj, void *entry);
void mizarSetup(SetupObject *obj, void *entry);
void rockstormInit(SetupObject *obj, void *entry);
void flyingdebrisInit(SetupObject *obj, void *entry);
void targetswitchInit(SetupObject *obj, void *entry);
void markerboxInit(SetupObject *obj, void *entry, s32 arg2);
void craterInit(SetupObject *obj, void *entry);
void windowfxInit(SetupObject *obj, void *entry, s32 arg2);
void flagtargetInit(SetupObject *obj, void *entry);
void flagtriggerInit(SetupObject *obj, void *entry);
void genericplayerInit(SetupObject *obj, void *entry);
void multitargetInit(SetupObject *obj, void *entry);
void multiptargetInit(SetupObject *obj, void *entry, s32 arg2);
void racecheckInit(SetupObject *obj, void *entry);
void racepickupInit(SetupObject *obj, void *entry);
void raceobstacleInit(SetupObject *obj, void *entry);
void transformerInit(SetupObject *obj, void *entry);
void terminalInit(SetupObject *obj, void *entry);
void lightShowInit(SetupObject *obj, void *entry);
void nightvisionpadInit(SetupObject *obj, void *entry);
void blastdoorInit(SetupObject *obj, void *entry);
void mantisInit(SetupObject *obj, void *entry);
void mantismissileInit(SetupObject *obj, void *entry);
void mantisboltInit(SetupObject *obj, void *entry);
void mantisrockInit(SetupObject *obj, void *entry);
void mizarFireBallInit(SetupObject *obj, void *entry);
void mizarWingBitInit(SetupObject *obj, void *entry);
void mizarHandBitInit(SetupObject *obj, void *entry);
void mizarEyeBeamInit(SetupObject *obj, void *entry);
void mizarImpactInit(SetupObject *obj, void *entry);
void mizarElectroInit(SetupObject *obj, void *entry);
void mizarMonolithInit(SetupObject *obj, void *entry);
void spotlightInit(SetupObject *obj, void *entry);
void hoovertankInit(SetupObject *obj, void *entry);
void hoovergemInit(SetupObject *obj, void *entry);
void regionidInit(SetupObject *obj, void *entry);
void arcadeInit(SetupObject *obj, void *entry);
void fireworkInit(SetupObject *obj, void *entry);
void mizarDeathInit(SetupObject *obj, void *entry);

/* Control functions, resident. */
void sidekickControl(Object *obj, s32 updateRate);
void animControl(Object *obj, s32 updateRate);
void exitControl(Object *obj, s32 updateRate);
void doorControl(Object *obj, s32 updateRate);
void trackChangeFog(Object *obj);
void skyControl(Object *obj, s32 updateRate);
void spranimControl(Object *obj, s32 updateRate);
void spranimOnceControl(Object *obj, s32 updateRate);
void texscrollControl(Object *obj, s32 updateRate);
void animplayerControl(Object *obj, s32 updateRate);
void animtriggerControl(Object *obj, s32 updateRate);
void animobjControl(Object *obj, s32 updateRate);
void animdroidControl(Object *obj, s32 updateRate);
void effectboxControl(Object *obj, s32 updateRate);
void rangetriggerControl(Object *obj, s32 updateRate);
void explosionControl(Object *obj, s32 updateRate);
void shockwaveControl(Object *obj, s32 updateRate);
void expspriteControl(Object *obj, s32 updateRate);
void severedLimbControl(Object *obj, s32 updateRate);
void dropletControl(Object *obj, s32 updateRate);
void splashControl(Object *obj, s32 updateRate);
void waterbubbleControl(Object *obj, s32 updateRate);
void invisibilityControl(Object *obj, s32 updateRate);

/* Control functions, overlays. */
void treeControl(Object *obj, s32 updateRate);
void fishControl(Object *obj, s32 updateRate);
void fishfoodControl(Object *obj, s32 updateRate);
void keyControl(Object *obj, s32 updateRate);
void buoyControl(Object *obj, s32 updateRate);
void weatherControl(Object *obj, s32 updateRate);
void animshipControl(Object *obj, s32 updateRate);
void butterflyControl(Object *obj, s32 updateRate);
void hitBridgeControl(Object *obj, s32 updateRate);
void bubblerControl(Object *obj, s32 updateRate);
void frogControl(Object *obj, s32 updateRate);
void laserboltControl(Object *obj, s32 updateRate);
void shrinkbeamControl(Object *obj, s32 updateRate);
void trackbeamControl(Object *obj, s32 updateRate);
void missileControl(Object *obj, s32 updateRate);
void CyborgMissileControl(Object *obj, s32 updateRate);
void TwinkleControl(Object *obj, s32 updateRate);
void grenadeControl(Object *obj, s32 updateRate);
void zombieFlobControl(Object *obj, s32 updateRate);
void ShirukenControl(Object *obj, s32 updateRate);
void MaggotBombControl(Object *obj, s32 updateRate);
void FlowerBoltControl(Object *obj, s32 updateRate);
void LaserBeamControl(Object *obj, s32 updateRate);
void SpiderSpitControl(Object *obj, s32 updateRate);
void SquadronControl(Object *obj, s32 updateRate);
void SquaddieControl(Object *obj, s32 updateRate);
void AIJunctionControl(Object *obj, s32 updateRate);
void AIPointControl(Object *obj, s32 updateRate);
void spinlightControl(Object *obj, s32 updateRate);
void FatBobShockWaveControl(Object *obj, s32 updateRate);
void weaponPickupControl(Object *obj, s32 updateRate);
void healthPickupControl(Object *obj, s32 updateRate);
void ammoPickupControl(Object *obj, s32 updateRate);
void beamControl(Object *obj);
void shardClusterControl(Object *obj, s32 updateRate);
void electrocutionControl(Object *obj, s32 updateRate);
void menuCamControl(Object *obj, s32 updateRate);
void menuCamFocusControl(Object *obj, s32 updateRate);
void menuCamFacingTVControl(Object *obj, s32 updateRate);
void refuelControl(Object *obj, s32 updateRate);
void glassControl(Object *obj, s32 updateRate);
void invincibilityControl(Object *obj, s32 updateRate);
void invincibilityShieldControl(Object *obj, s32 updateRate);
void teleportEffectControl(Object *obj, s32 updateRate);
void fireExplosionControl(Object *obj, s32 updateRate);
void smokingfireControl(Object *obj, s32 updateRate);
void fireringControl(Object *obj, s32 updateRate);
void twisterControl(Object *obj, s32 updateRate);
void grubControl(Object *obj, s32 updateRate);
void mineControl(Object *obj, s32 updateRate);
void hitfragmentControl(Object *obj, s32 updateRate);
void flareControl(Object *obj, s32 updateRate);
void mrhintsControl(Object *obj, s32 updateRate);
void multiCharArmControl(Object *obj, s32 updateRate);
void damagecrateControl(Object *obj, s32 updateRate);
void sidekickpadControl(Object *obj, s32 updateRate);
void totemPoleControl(Object *obj, s32 updateRate);
void floatingControl(Object *obj, s32 updateRate);
void collectableControl(Object *obj, s32 updateRate);
void mainclusterControl(Object *obj, s32 updateRate);
void smallclusterControl(Object *obj, s32 updateRate);
void animswitchControl(Object *obj, s32 updateRate);
void chestControl(Object *obj, s32 updateRate);
void fireflyControl(Object *obj, s32 updateRate);
void robottargetControl(Object *obj, s32 updateRate);
void robotcollectableControl(Object *obj, s32 updateRate);
void robotcheckControl(Object *obj, s32 updateRate);
void dopplerPointControl(Object *obj, s32 updateRate);
void mizarControl(Object *obj, s32 updateRate);
void rockstormControl(Object *obj, s32 updateRate);
void robotTokenControl(Object *obj, s32 updateRate);
void flyingdebrisControl(Object *obj, s32 updateRate);
void targetswitchControl(Object *obj, s32 updateRate);
void craterControl(Object *obj, s32 updateRate);
void windowfxControl(Object *obj, s32 updateRate);
void flagtargetControl(Object *obj, s32 updateRate);
void flagtriggerControl(Object *obj, s32 updateRate);
void multitargetControl(Object *obj, s32 updateRate);
void multiptargetControl(Object *obj, s32 updateRate);
void racepickupControl(Object *obj, s32 updateRate);
void raceobstacleControl(Object *obj, s32 updateRate);
void transformerControl(Object *obj, s32 updateRate);
void terminalControl(Object *obj, s32 updateRate);
void lightShowControl(Object *obj, s32 updateRate);
void mantisControl(Object *obj, s32 updateRate);
void mantismissileControl(Object *obj, s32 updateRate);
void mantisboltControl(Object *obj, s32 updateRate);
void mantisrockControl(Object *obj, s32 updateRate);
void mizarFireBallControl(Object *obj, s32 updateRate);
void mizarWingBitControl(Object *obj, s32 updateRate);
void mizarEyeBeamControl(Object *obj, s32 updateRate);
void mizarImpactControl(Object *obj, s32 updateRate);
void mizarElectroControl(Object *obj, s32 updateRate);
void mizarMonolithControl(Object *obj, s32 updateRate);
void spotlightControl(Object *obj, s32 updateRate);
void hoovertankControl(Object *obj, s32 updateRate);
void hoovergemControl(Object *obj, s32 updateRate);
void regionidControl(Object *obj, s32 updateRate);
void arcadeControl(Object *obj, s32 updateRate);
void fireworkControl(Object *obj, s32 updateRate);
void mizarDeathControl(Object *obj, s32 updateRate);

/* Used by the animation, dependancy and mine functions. */
#define MAX_MINES 8

/* Animation event, stored behind the header of ObjDef.animEvents. Size: 6 bytes */
typedef struct AnimEvent {
    /* 0x00 */ u16 animId;
    /* 0x02 */ u16 frame; // 0xFFFF = end of the animation
    /* 0x04 */ u16 event;
} AnimEvent;

typedef struct AnimEventList {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 count;
    /* 0x04 */ AnimEvent events[1];
} AnimEventList;

/* Behavior 51 */
typedef struct AnimActorData {
    /* 0x00 */ u8 pad0[0x4C];
    /* 0x4C */ s16 actorId;
} AnimActorData;

/* Level object record of a bonus item. Size: 0xC bytes */
typedef struct BonusItemSpawn {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
} BonusItemSpawn;

/* Player data used by objCutCameraActive. */
typedef struct CutCameraPlayer {
    /* 0x000 */ u8 pad0[0x5C0];
    /* 0x5C0 */ void *cutCamera;
} CutCameraPlayer;

/* Squad member data used by objClearDependantRefs. */
typedef struct DependantSquaddie {
    /* 0x00 */ u8 pad0[0x1A];
    /* 0x1A */ u8 state;
    /* 0x1B */ u8 nextState;
    /* 0x1C */ u8 pad1C[0x8];
    /* 0x24 */ SetupObject *squad;
    /* 0x28 */ u8 pad28[0x4];
    /* 0x2C */ u16 type;
} DependantSquaddie;

/* Behavior 37 */
typedef struct DependantElectrocution {
    /* 0x00 */ u8 pad0[0x23];
    /* 0x23 */ u8 finished;
} DependantElectrocution;

/* Behavior 153 */
typedef struct DependantMissile {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ SetupObject *target;
} DependantMissile;

/* Behaviors 155 and 161 */
typedef struct DependantGrenade {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ s16 timer;
    /* 0x0A */ u8 padA[0x3];
    /* 0x0D */ u8 unkD;
} DependantGrenade;

/* Behavior 158 */
typedef struct Behavior158Data {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ SetupObject *target;
} Behavior158Data;

/* Behavior 167 */
typedef struct Behavior167Data {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ u8 soundOn;
} Behavior167Data;

extern s16 weaponPowerUpObjects[16];
/* Mines, oldest first. objAddMine only matches when the array is defined here. */
extern Object *D_800F2D20_B1810[MAX_MINES];

void modFreeAnim(s8 *anim);
void animGirlEventHandler(Object *obj, s32 event);
void animBoyEventHandler(Object *obj, s32 event);
void animDogEventHandler(Object *obj, s32 event);
void squadsCheckEnemyPointers(Object *obj);
void squadsCheckGrenades(Object *obj);
Camera *camGetListPtr(void);
Object *objGetClosestControlType(f32 x, f32 y, f32 z, u8 type);
s32 mainGetNumberOfCameras(void);
void objRegisterDependancy(SetupObject *obj, SetupObject *target);

/* Overlay functions. */
void mrHintsEventHandler(SetupObject *obj, s32 event);
void SquaddieAnimEventHandler(SetupObject *obj, s32 event);
void FlopsyDogFoodGone(SetupObject *obj);
void mineRemove(Object *obj);

/* BSS */
s8 D_800F2C60_F3860;
void *objTempBuf;
s32 objTempBufSize;
s32 D_800F2C6C_F386C;
s32 D_800F2C70_F3870;
s32 *RomTab;
s32 MaxTypes;
s32 *Ftables;
s32 *Findex;
s32 Fmax;
f32 obj_olddt;
s32 D_800F2C8C_B177C;
s32 D_800F2C90_B1780;
s32 D_800F2C94_B1784;
ObjDef **objdeflist;
u16 *objdefno;
s32 D_800F2CA0_B1790;
Object **ObjList;
s32 ObjListCount;
s32 D_800F2CAC_F38AC;
MemoryPoolSlot *objregion;
Object **NoAddObjList;
s32 D_800F2CB8_F38B8;
s32 D_800F2CBC_F38BC;
s16 D_800F2CC0_F38C0;
s16 D_800F2CC2_F38C2;
s32 D_800F2CC4_F38C4;
Gfx *D_800F2CC8_B17B8;
Mtx *D_800F2CCC_B17BC;
Vertex *D_800F2CD0_B17C0;
RomDefHeader *D_800F2CD8_B17C8[2];
s32 D_800F2CE0_B17D0[2];
s32 D_800F2CE8_B17D8[2];
s32 *D_800F2CF0_B17E0[2];
s16 *objindex;
s32 objindex_max;
s32 D_800F2D00_B17F0;
Object **deletelist;
s32 D_800F2D08_F3908;
Object **playerlist;
s32 D_800F2D10_F3910;
Object *D_800F2D14_B1804;
Object **animplayerlist;
s32 D_800F2D1C_F391C;
Object *D_800F2D20_B1810[MAX_MINES]; // Mines, oldest first
s32 D_800F2D40_F3940;
s32 D_800F2D44_unused; // Placeholder, nothing refers to it
VertexPosition gEnvmapPos;
s32 D_800F2D50_unused[2]; // Placeholder, nothing refers to it
Triangle swpolygons[20];
f32 D_800F2E98_B1988;
s32 D_800F2EA0_B1990[16];
s32 D_800F2EE0_B19D0[16];
s32 D_800F2F20_B1A10[16];
f32 D_800F2F60_F3B60;

const char D_800AAB50[] = "Objects out of ram(1) !!\n";
const char D_800AAB6C[] = "Char %d, Disguise %d\n";
const char D_800AAB84[] = "Found Boss Control At %d,%d,%d,%08x\n";
const char D_800AABAC[] = "ObjSetupObject(1) Memory fail!!\n";
const char D_800AABD0[] = "ObjSetupObject(2) Memory fail!!\n";
const char D_800AABF4[] = "ObjSetupObject(5) Memory fail!!\n";
const char D_800AAC18[] = "ObjSetupObject(6) Memory fail!!\n";
const char D_800AAC3C[] = "ObjSetupObject(3) Memory fail!!\n";
const char D_800AAC60[] = "ObjList Overflow %d!!!\n";
const char D_800AAC78[] = "NoAddObjList Overflow %d!!!\n";
const char D_800AAC98[] = "ObjSetupObject(4) Memory fail!!\n";
const char D_800AACBC[] = "objSetupObject: clone shadow set up failed\n";
const char D_800AACE8[] = "objSetupObject: clone blob shadow set up failed\n";
const char D_800AAD1C[] = "objSetupChild: memory fail\n";
#ifdef VERSION_kiosk
const char D_800AAD38[] = "stable\n";
#endif
const char D_800AAD40[] = "WARNING:%s (%x) already registered its dependancy with %s (%x)!\n";

void resetVars(void) {
    D_800F2C60_F3860 = 1;
    D_800F2C6C_F386C = 0;
    D_800F2C70_F3870 = 0;
    D_800F2D08_F3908 = 0;
    D_800F2D10_F3910 = 0;
    D_800F2D1C_F391C = 0;
    ObjListCount = 0;
    D_800F2CAC_F38AC = 0;
    D_800F2CB8_F38B8 = 0;
    D_800F2CBC_F38BC = 0;
    D_800F2CC4_F38C4 = 0;
    D_800F2CC0_F38C0 = 0;
    D_800F2CC2_F38C2 = 0;
    D_800F2D40_F3940 = 0;
}

void objFreeAll(void) {
    s32 i;
    s32 count;
    Object *obj;

    D_800F2D14_B1804 = NULL;
    objDoFrees();
    count = ObjListCount;
    for (i = 0; i < count; i++) {
        objDestroyObject(ObjList[i], 1);
    }
    count = D_800F2CB8_F38B8;
    for (i = 0; i < count; i++) {
        obj = NoAddObjList[i];
        if (obj->behaviorId == 24) {
            objDestroyObject(obj, 1);
        }
    }
    D_800F2D08_F3908 = 0;
    ObjListCount = 0;
    D_800F2CAC_F38AC = 0;
    resetVars();
    mmFree(D_800F2CF0_B17E0[0]);
    mmFree(D_800F2CF0_B17E0[1]);
}

Object *objGetClosestControlType(f32 x, f32 y, f32 z, u8 type) {
    Object **objects;
    Object *obj;
    s32 first;
    s32 last;
    s32 i;
    Object *closest;
    f32 range;
    f32 closestRange;

    objects = objGetObjList(&first, &last);
    closest = NULL;
    closestRange = 5000000000.0f;
    for (i = first; i < last; i++) {
        obj = objects[i];
        if (obj->unkA0) {
            continue;
        }
        if (obj != D_800A0834_A1434 && obj->behaviorId == type) {
            if (type == 24 && ((SetupPlayer *) obj->racer)->hidden) {
                continue;
            }
            range = GetRangeSquared(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                    obj->segment.trans.z_position, x, y, z);
            if (range < closestRange) {
                closestRange = range;
                closest = obj;
            }
        }
    }
    return closest;
}

Object *objGetClosestClass(f32 x, f32 y, f32 z, u8 classId) {
    Object **objects;
    Object *obj;
    s32 first;
    s32 last;
    s32 i;
    Object *closest;
    f32 range;
    f32 closestRange;

    objects = objGetObjList(&first, &last);
    closest = NULL;
    closestRange = 5000000000.0f;
    for (i = first; i < last; i++) {
        obj = objects[i];
        if (obj->unkA0) {
            continue;
        }
        if (obj != D_800A0834_A1434 && ((SetupObject *) obj)->header->classId == classId) {
            range = GetRangeSquared(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                    obj->segment.trans.z_position, x, y, z);
            if (range < closestRange) {
                closestRange = range;
                closest = obj;
            }
        }
    }
    return closest;
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
extern s8 D_800A0898_A1498;

void objSetObjRegionOverflow(s8 arg0) {
    D_800A0898_A1498 = arg0;
}
#endif

#define DEF_OFFSET_TO_PTR(def, type, field) (def)->field = (type) ((s32) (def) + (s32) (def)->field)

ObjDef *objGetObjdef(s32 defId) {
    ObjDef *def;
    s32 offset;
    s32 size;
    s32 i;

    if (objdefno[defId] != 0) {
        objdefno[defId]++;
        return objdeflist[defId];
    }
    offset = RomTab[defId];
    size = RomTab[defId + 1] - offset;
    def = mmAllocR(objregion, size);
    if (def == NULL && D_800A0898_A1498) {
        def = (ObjDef *) mmAlloc(size, COLOUR_TAG_BLUE);
    }
    if (def != NULL) {
        piRomLoadSection(ASSET_OBJECT_DEFS, def, offset, size);
        DEF_OFFSET_TO_PTR(def, void *, lights);
        DEF_OFFSET_TO_PTR(def, void *, flares);
        DEF_OFFSET_TO_PTR(def, ObjHeaderParticleEntry *, triggers);
        DEF_OFFSET_TO_PTR(def, void *, unkB0);
        DEF_OFFSET_TO_PTR(def, s32 *, childDefIds);
        DEF_OFFSET_TO_PTR(def, void *, unk38);
        DEF_OFFSET_TO_PTR(def, SpritePartDef *, spriteParts);
        DEF_OFFSET_TO_PTR(def, s32 *, modelIds);
        DEF_OFFSET_TO_PTR(def, u16 *, assetIds);
        DEF_OFFSET_TO_PTR(def, void **, assets);
        DEF_OFFSET_TO_PTR(def, void *, unk50);
        if (def->unkD0 != NULL) {
            DEF_OFFSET_TO_PTR(def, void *, unkD0);
        }
        for (i = 0; i < def->numAssets; i++) {
            if ((def->assetIds[i] & ASSET_TYPE_MASK) == ASSET_TYPE_TEXTURE) {
                def->assets[i] = texLoadTexture(def->assetIds[i] & ASSET_ID_MASK);
            } else if (def->assetIds[i] & ASSET_TYPE_SPRITE) {
                def->assets[i] = texLoadSprite(def->assetIds[i] & ASSET_ID_MASK, 1);
            } else {
                def->assets[i] = modLoadModel(def->assetIds[i], 0);
            }
        }
        if (def->animEventsId != -1) {
            def->animEvents = modLoadAnimEvents(def->animEventsId);
        } else {
            def->animEvents = NULL;
        }
        objdeflist[defId] = def;
        objdefno[defId] = 1;
    } else {
        return NULL;
    }
    return def;
}

void objFreeObjdef(s32 defId) {
    ObjDef *def;
    s32 i;

    if (objdefno[defId] != 0) {
        objdefno[defId]--;
        if (objdefno[defId] == 0) {
            def = objdeflist[defId];
            for (i = 0; i < def->numAssets; i++) {
                if ((def->assetIds[i] & ASSET_TYPE_MASK) == ASSET_TYPE_TEXTURE) {
                    texFreeTexture(def->assets[i]);
                } else if (def->assetIds[i] & ASSET_TYPE_SPRITE) {
                    texFreeSprite(def->assets[i]);
                } else {
                    modFreeModel(def->assets[i]);
                }
            }
            if (def->animEvents != NULL) {
                modFreeAnimEvents(def->animEvents);
            }
            mmFree(def);
        }
    }
}

s32 objTvTimes(s32 timer) {
    if (osTvType != OS_TV_TYPE_PAL || timer < 0) {
        return timer;
    } else {
        return (timer * 5) / 6;
    }
}

int objIsDeferredToSquads(int objectId) {
    return objectId == 0x29 || objectId == 0x2A || objectId == 0x2B || objectId == 0x2D || objectId == 0x54 ||
           objectId == 0x149 || objectId == 0x150 || objectId == 0x151 || objectId == 0x152 || objectId == 0x153 ||
           objectId == 0x166 || objectId == 0x5F || objectId == 0x67 || objectId == 0xDF || objectId == 0xE0 ||
           objectId == 0xE1 || objectId == 0x78 || objectId == 0x8C || objectId == 0x83 || objectId == 0x66 ||
           objectId == 0x11C || objectId == 0x11D || objectId == 0x11E || objectId == 0x11F || objectId == 0x120 ||
           objectId == 0x70 || objectId == 0x90 || objectId == 0xA5 || objectId == 0x97 || objectId == 0x157 ||
           objectId == 0x68 || objectId == 0x6D || objectId == 0xBE || objectId == 0xBD || objectId == 0x269 ||
           objectId == 0xEE || objectId == 0xEF || objectId == 0x8D || objectId == 0x99 || objectId == 0x9C ||
           objectId == 0x12F || objectId == 0xE6 || objectId == 0xF2 || objectId == 0xF3 || objectId == 0x121 ||
           objectId == 0xF1 || objectId == 0xF5 || objectId == 0xF6 || objectId == 0x122 || objectId == 0x143 ||
           objectId == 0x144 || objectId == 0x112 || objectId == 0x1E5;
}

void objLoadObjList(s32 listId, s32 index) {
    s32 i;
    s32 size;
    s32 offset;
    s32 *list;
    s32 *offsets;
    s32 count;
    UNUSED s32 unused;

    D_800F2CF0_B17E0[index] = (s32 *) mmAlloc(ROMDEF_LIST_SIZE, COLOUR_TAG_BLUE);
    D_800F2CD8_B17C8[index] = (RomDefHeader *) ((u8 *) D_800F2CF0_B17E0[index] + ROMDEF_HEADER_SIZE);
    list = D_800F2CF0_B17E0[index];
    D_800F2CE0_B17D0[index] = 0;
    D_800F2CE8_B17D8[index] = listId;
    offsets = (s32 *) piRomLoad(ASSET_LEVEL_OBJECT_OFFSETS);
    count = 0;
    while (offsets[count] != -1) {
        count++;
    }
    count--;
    if (listId >= count) {
        listId = 0;
    }
    offset = offsets[listId];
    size = offsets[listId + 1] - offset;
    mmFree(offsets);
    if (size != 0) {
        piRomLoadSection(ASSET_LEVEL_OBJECTS, list, offset, size);
        D_800F2CD8_B17C8[index] = (RomDefHeader *) ((u8 *) D_800F2CF0_B17E0[index] + ROMDEF_HEADER_SIZE);
        D_800F2CE0_B17D0[index] = list[0];
        D_800F2D00_B17F0 = index;
        if (index == 1) {
            squadsPreInit(D_800F2CD8_B17C8[index], D_800F2CE0_B17D0[index]);
        }
        i = 0;
        while (i < D_800F2CE0_B17D0[index]) {
            if (objIsDeferredToSquads(D_800F2CD8_B17C8[index]->id)) {
                squadsRememberRomdef(D_800F2CD8_B17C8[index]);
            } else if (D_800F2CD8_B17C8[index]->id == 302) {
                frontSetupMultiPickup(D_800F2CD8_B17C8[index]);
            } else {
                objSetupObject((LevelObjectEntryCommon *) D_800F2CD8_B17C8[index], OBJECT_SPAWN_UNK01);
            }
            i += D_800F2CD8_B17C8[index]->size;
            D_800F2CD8_B17C8[index] =
                (RomDefHeader *) ((s32) D_800F2CD8_B17C8[index] + D_800F2CD8_B17C8[index]->size);
        }
        // Leave the list pointing at its first entry for GetRomlistInfo and objDeleteRomDef.
        D_800F2CD8_B17C8[index] = (RomDefHeader *) ((u8 *) D_800F2CF0_B17E0[index] + ROMDEF_HEADER_SIZE);
        if (D_800F2C8C_B177C == 0) {
            objDoFrees();
        }
        D_800F2C8C_B177C = 1;
    }
}

void objSetupPlayers(s32 startId) {
    s32 i;
    s32 numPlayers;
    s32 character;
    ChildSpawn childSpawn;
    PlayerSpawn spawn[4];
    MultiCharacter *gameCharacter;
    s16 *objectIds;
    SpawnEntry *entry;
    Game *game;
    SetupObject *obj;
    SetupObject *startPoint;
    SetupPlayer *player;
    UNUSED s32 unused[2];
    LevelHeader *level;
    void *tempBuf;

    level = levelGetLevel();
    D_800F2C90_B1780 = 0;
    D_800F2D10_F3910 = 0;
    game = mainGetGame();
    numPlayers = mainGetNumberOfPlayers();
    startPoint = NULL;
    D_800F2D14_B1804 = NULL;
    if (multiPlayerGame && multiGameType == 6) {
        duckshootInit(numPlayers);
        return;
    }
    if (level->levelType == 1 || level->levelType == 2 || numPlayers <= 0) {
        return;
    }
    for (i = 0; i < numPlayers; i++) {
        character = mainGetPlayerCharacter(i);
        gameCharacter = mainGetGameCharacter(i, character);
        if (!multiPlayerGame && mainGetGameFlag(0x5F)) {
            character |= 4;
        }
        if (gameCharacter->unk4.lower5 < 9) {
            objectIds = D_800A0930_A1530[gameCharacter->unk4.lower5];
        } else {
            objectIds = D_800A0930_A1530[0];
        }
        spawn[i].objectID = objectIds[character & 7];
        if (multiPlayerGame && multiGameType == 4) {
            if (!raceGameSingleScreen) {
                spawn[i].objectID = D_800A0954_A1554[i];
            } else {
                spawn[i].objectID = D_800A0954_A1554[i + 4];
            }
        } else if (racingInGame) {
            if (!raceGameSingleScreen) {
                spawn[i].objectID = D_800A0954_A1554[(racingCharacter + i) & 3];
            } else if (i == 0) {
                spawn[i].objectID = D_800A0954_A1554[(racingCharacter & 1) + 4];
            } else {
                spawn[i].objectID = D_800A0954_A1554[6];
            }
        } else if (multiPlayerGame && numPlayers >= 3 && gameCharacter->unk4.lower5 == 0) {
            spawn[i].objectID = D_800A0964_A1564[character & 7];
        }
        spawn[i].size = sizeof(PlayerSpawn);
        spawn[i].x = 0;
        spawn[i].y = 0;
        spawn[i].z = 0;
        spawn[i].roll = 0;
        spawn[i].pitch = 0;
        spawn[i].yaw = 0;
        spawn[i].playerIndex = i;
        spawn[i].character = character;
    }
    for (i = 0; i < ObjListCount; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj->behaviorId == 6 && obj->startId == startId && obj->playerIndex < numPlayers) {
            entry = obj->entry;
            spawn[obj->playerIndex].x = entry->x;
            spawn[obj->playerIndex].y = entry->y;
            spawn[obj->playerIndex].z = entry->z;
            spawn[obj->playerIndex].yaw = obj->trans.rotation.y_rotation;
        }
    }
    for (i = 0; i < ObjListCount; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj->behaviorId == 0x61) {
            startPoint = obj;
            entry = obj->entry;
            spawn[0].x = entry->x;
            spawn[0].y = entry->y;
            spawn[0].z = entry->z;
            spawn[0].yaw = entry->angle;
        }
    }
    controlGetPlayerSetup(&spawn[0].x, &spawn[0].y, &spawn[0].z, &spawn[0].yaw);
    for (i = 0; i < numPlayers; i++) {
        obj = (SetupObject *) objSetupObject((LevelObjectEntryCommon *) &spawn[i], OBJECT_SPAWN_UNK01);
        playerlist[i] = (Object *) obj;
        if (obj != NULL) {
            player = obj->player;
            obj->entry = NULL;
            if (numPlayers == 1 && (spawn[0].character & 3) != 3) {
                game->unk0 = player->character;
                if (mainGetGameFlag(3)) {
                    childSpawn.objectID = 0x81;
                    childSpawn.size = 10;
                    childSpawn.unk3 = 0;
                    childSpawn.x = 0;
                    childSpawn.y = 0;
                    childSpawn.z = 0;
                    childSpawn.owner = obj;
                    player->child = objSetupObject((LevelObjectEntryCommon *) &childSpawn, OBJECT_SPAWN_UNK01);
                    if (player->child != NULL) {
                        ((SetupObject *) player->child)->entry = NULL;
                    }
                    D_800F2D14_B1804 = player->child;
                }
            }
            player->startPoint = startPoint;
        }
    }
    D_800F2D10_F3910 = numPlayers;
    for (i = 0; i < ObjListCount; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj->behaviorId == 0x6A) {
            tempBuf = objTempBuf;
            objTempBufSize = OBJECT_TEMP_BUFFER_SIZE_LARGE;
            objTempBuf = mmAlloc(objTempBufSize, COLOUR_TAG_BLUE);
            mizarInit((Object *) obj);
            mmFree(objTempBuf);
            objTempBufSize = OBJECT_TEMP_BUFFER_SIZE;
            objTempBuf = tempBuf;
        }
    }
    if ((multiPlayerGame && multiGameType == 4) || racingInGame) {
        sprintInit();
    }
}

void objDeleteMatchingRomDefs(s32 objectId, s32 arg1) {
    RomDefHeader *entry;
    RomDefHeader *end;
    s32 i;

    i = 2;
    while (i--) {
        entry = D_800F2CD8_B17C8[i];
        end = (RomDefHeader *) ((s32) D_800F2CD8_B17C8[i] + D_800F2CE0_B17D0[i]);
        while (entry < end) {
            if (entry->id == objectId && entry->unk11 == arg1) {
                objDeleteRomDef(entry);
                end = (RomDefHeader *) ((s32) D_800F2CD8_B17C8[i] + D_800F2CE0_B17D0[i]);
            } else {
                entry = (RomDefHeader *) ((s32) entry + entry->size);
            }
        }
    }
}

void objDeleteRomDef(RomDefHeader *entry) {
    s32 i;
    s32 size;
    SetupObject *obj;
    s32 ends[2];
    u8 *src;
    u8 *dst;
    u8 *end;
    s32 list;
    UNUSED s32 unused;

    size = entry->size;
    ends[0] = (s32) D_800F2CD8_B17C8[0] + D_800F2CE0_B17D0[0];
    ends[1] = (s32) D_800F2CD8_B17C8[1] + D_800F2CE0_B17D0[1];
    if ((s32) entry >= (s32) D_800F2CD8_B17C8[0] && (s32) entry < ends[0]) {
        list = 0;
    } else if ((s32) entry >= (s32) D_800F2CD8_B17C8[1] && (s32) entry < ends[1]) {
        list = 1;
    }
    dst = (u8 *) entry;
    src = (u8 *) entry + size;
    end = (u8 *) ends[list];
    while (src < end) {
        *dst++ = *src++;
    }
    D_800F2CE0_B17D0[list] -= size;
    for (i = 0; i < ObjListCount; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj != NULL && obj->entry != NULL) {
            if ((s32) entry < (s32) obj->entry && (s32) obj->entry < (s32) end) {
                obj->entry = (SpawnEntry *) ((s32) obj->entry - size);
            } else if ((s32) entry == (s32) obj->entry) {
                obj->entry = NULL;
            }
        }
    }
}

/**
 * Returns the object at the current offset by ID.
 */
Object *objGetObject(s32 index) {
    if (index < 0 || index >= ObjListCount) {
        return 0;
    }
    return ObjList[index];
}

Object **objGetObjList(s32 *first, s32 *last) {
    *first = D_800F2CAC_F38AC;
    *last = ObjListCount;
    return ObjList;
}

s16 objGetControlNo(s32 objectId) {
    s32 offset;
    s32 pad;
    u8 def[0xC0];

    offset = RomTab[objindex[objectId]];
    piRomLoadSection(ASSET_OBJECT_DEFS, def, offset, 0xC0);
    return ((ObjDef *) def)->behaviorId;
}

/* Sub-structures are built in objTempBuf: move a pointer to the final object. */
#define TEMP_TO_OBJ(obj, type, field) (field) = (type) ((s32) (obj) + (s32) (field) - (s32) objTempBuf)

Object *objSetupObject(LevelObjectEntryCommon *entry, s32 spawnFlags) {
    s32 temp;
    s32 size;
    s32 i;
    s32 numModels;
    s32 objSize;
    s32 setupFlags;
    s32 modelFlags;
    s16 defId;
    SetupObject *obj;
    SetupObject *tempObj;
    u8 *addr;
    s32 addToList;
    ObjDef *def;
    s8 failed;

    if (((SpawnEntry *) entry)->objectID == 5 || ((SpawnEntry *) entry)->objectID == 105) {
        return NULL;
    }
    if (((SpawnEntry *) entry)->objectID == 96 || ((SpawnEntry *) entry)->objectID == 97) {
        return NULL;
    }
    D_800A333C_A3F3C = 1;
    D_800A3340_A3F40 = NULL;
    D_800A3344_A3F44 = NULL;
    D_800A3348_A3F48 = 1;
    temp = ((SpawnEntry *) entry)->objectID;
    if (spawnFlags & OBJECT_SPAWN_UNK02) {
        defId = temp;
    } else {
        defId = objindex[temp];
    }
    if (defId < 0 || defId >= MaxTypes) {
        D_800A3348_A3F48 = 3;
        return NULL;
    }
    for (i = 0; i < objTempBufSize >> 2; i++) {
        ((s32 *) objTempBuf)[i] = 0;
    }
    obj = objTempBuf;
    D_800A3340_A3F40 = obj;
    obj->trans.flags = 2;
    obj->header = objGetObjdef(defId);
    if (obj->header == NULL) {
        D_800A3348_A3F48 = 2;
        return NULL;
    }
    D_800A3344_A3F44 = obj->header->name;
    obj->trans.flags |= obj->header->flags & 0x20C;
    obj->trans.x_position = ((SpawnEntry *) entry)->x;
    obj->trans.y_position = ((SpawnEntry *) entry)->y;
    obj->trans.z_position = ((SpawnEntry *) entry)->z;
    obj->block = trackGetBlock(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
    obj->defId = defId;
    obj->entry = (SpawnEntry *) entry;
    obj->objectID = temp;
    obj->trans.scale = obj->header->scale;
    obj->drawDistance = obj->header->drawDistance * obj->trans.scale;
    obj->opacity = 255;
    obj->unk91 = obj->header->unkA7;
    obj->unk97 = 255;
    obj->unk98 = 255;
    obj->unk99 = 255;
    obj->unk9A = 255;
    obj->dependancy = NULL;
    obj->dependant = NULL;
    obj->unkA0 = 0;
    setupFlags = objGetBehaviorSetupFlags(obj->header->behaviorId);
    modelFlags = setupFlags & 7;
    obj->header->numInstances++;
    numModels = obj->header->numModels;
    temp = obj->header->modelType;
    obj->models = obj->modelList;
    failed = FALSE;
    i = 0;
    switch (temp) {
        default:
            obj->models = NULL;
            break;
        case 4:
            while (i < numModels) {
                obj->models[i] = texLoadTexture(obj->header->modelIds[i]);
                if (obj->models[i++] == NULL) {
                    failed = TRUE;
                }
            }
            break;
        case 0:
            if (obj->header->unk2E) {
                modelSetModelFlags(0);
            }
            while (i < numModels) {
                if (i == obj->header->unk60) {
                    obj->models[i] = modLoadModel(obj->header->modelIds[i], modelFlags & ~3);
                } else {
                    obj->models[i] = modLoadModel(obj->header->modelIds[i], modelFlags);
                }
                if (obj->models[i++] == NULL) {
                    failed = TRUE;
                }
            }
            modelSetModelFlags(8);
            break;
        case 1:
            while (i < numModels) {
                obj->models[i] = texLoadSprite(obj->header->modelIds[i], 10);
                if (obj->models[i++] == NULL) {
                    failed = TRUE;
                }
            }
            break;
    }
    if (failed) {
        objFreeModelList(obj, numModels, temp);
        objFreeObjdef(defId);
        D_800A3348_A3F48 = 2;
        return NULL;
    }
    addr = (u8 *) &obj->models[obj->header->numModels];
    addr += objReserveBehaviorData(obj, addr);
    D_800F2CA0_B1790 = 0;
    if (setupFlags & 0x100) {
        addr += lightInitObjectLighting(obj, addr);
        obj->lighting->max = obj->lighting->lightMax;
        obj->lighting->min = obj->lighting->lightMin;
    }
    if ((setupFlags & 0x200) && obj->header->shadowType) {
        size = objSetupShadow(obj, addr);
        addr += size;
        if (size == 0) {
            objFreeModelList(obj, numModels, temp);
            objFreeObjdef(defId);
            D_800A3348_A3F48 = 2;
            return NULL;
        }
    }
    if ((setupFlags & 0x400) && obj->header->rippleType != -1) {
        size = wakeSetupRipple(obj, addr);
        addr += size;
        if (size == 0) {
            if (D_800F2CA0_B1790 != 0) {
                texFreeTexture((TextureHeader *) D_800F2CA0_B1790);
            }
            objFreeModelList(obj, numModels, temp);
            objFreeObjdef(defId);
            D_800A3348_A3F48 = 2;
            return NULL;
        }
    }
    if (setupFlags & 0x800) {
        addr += objSetupHitSpheres(obj, addr, ((SpawnEntry *) entry)->objectID);
    }
    if (setupFlags & 0x1000) {
        addr += objReserveModelHitState(obj, addr);
    }
    if (setupFlags & 0x2000) {
        addr += objReserveModelHitContacts(obj, addr);
    }
    if (obj->header->unk20 > 0 && obj->header->unk20 < 10) {
        obj->unk60 = (SetupUnk60 *) addr;
        addr = mmAlign4(addr + 0x34);
        obj->unk60->unk30 = addr;
        addr += obj->header->unk20 * 0x40;
    }
    if (obj->header->unk21 > 0 && obj->header->unk21 < 10) {
        addr = mmAlign4(addr);
        obj->spriteParts = (SpritePart *) addr;
        addr += obj->header->unk21 * 0x14;
    }
    if (obj->header->behaviorId == 39) {
        addr += objExplosionSetupTriggers(obj, addr, entry);
    } else if (obj->header->numTriggers > 0) {
        addr += objSetupParticleTriggers(obj, addr);
    }
    if (obj->header->numLights > 0) {
        obj->lights = addr;
        addr += obj->header->numLights * 4;
    }
    if (obj->header->numFlares > 0) {
        obj->flares = addr;
        addr += obj->header->numFlares * 4;
    }
    if (obj->header->unkD0 != NULL) {
        addr += objSetupPhysics(obj, addr);
    }
    if (obj->unk91) {
        addr = mmAlign4(addr);
        obj->unk80 = addr;
        addr += obj->header->unkA7 * 0x24;
    }
    objSize = (s32) addr - (s32) obj;
    if (objSize & 0xF) {
        objSize = (objSize & ~0xF) + 0x10;
    }
    tempObj = obj;
    obj = mmAllocR(objregion, objSize);
    if (obj == NULL && D_800A0898_A1498) {
        obj = (SetupObject *) mmAlloc(objSize, COLOUR_TAG_BLUE);
    }
    if (obj == NULL) {
        if (D_800F2CA0_B1790 != 0) {
            texFreeTexture((TextureHeader *) D_800F2CA0_B1790);
        }
        objFreeModelList(tempObj, numModels, temp);
        objFreeObjdef(defId);
        D_800A3348_A3F48 = 2;
        return NULL;
    }
    i = 0;
    objSize >>= 2;
    for (; i < objSize; i++) {
        ((s32 *) obj)[i] = ((s32 *) objTempBuf)[i];
    }
    if (obj->ripple != NULL) {
        TEMP_TO_OBJ(obj, u8 *, obj->ripple);
    }
    if (obj->shadow != NULL) {
        TEMP_TO_OBJ(obj, ObjectShadow *, obj->shadow);
        if (obj->shadow->model != 0) {
            TEMP_TO_OBJ(obj, s32, obj->shadow->model);
        }
    }
    if (obj->lighting != NULL) {
        TEMP_TO_OBJ(obj, SetupLighting *, obj->lighting);
    }
    if (obj->player != NULL) {
        TEMP_TO_OBJ(obj, SetupPlayer *, obj->player);
    }
    if (obj->hit != NULL) {
        TEMP_TO_OBJ(obj, SetupHit *, obj->hit);
        if (obj->hit->spheres != NULL) {
            TEMP_TO_OBJ(obj, SetupHitSphere *, obj->hit->spheres);
        }
    }
    if (obj->phit != NULL) {
        TEMP_TO_OBJ(obj, SetupPhit *, obj->phit);
        if (obj->phit->unk134 != 0) {
            TEMP_TO_OBJ(obj, s32, obj->phit->unk134);
        }
    }
    if (obj->unk60 != NULL) {
        TEMP_TO_OBJ(obj, SetupUnk60 *, obj->unk60);
    }
    if (obj->spriteParts != NULL) {
        TEMP_TO_OBJ(obj, SpritePart *, obj->spriteParts);
    }
    if (obj->unk80 != NULL) {
        TEMP_TO_OBJ(obj, u8 *, obj->unk80);
    }
    if (obj->triggers != NULL) {
        TEMP_TO_OBJ(obj, u8 *, obj->triggers);
    }
    if (obj->header->numLights > 0) {
        TEMP_TO_OBJ(obj, u8 *, obj->lights);
    }
    if (obj->header->numFlares > 0) {
        TEMP_TO_OBJ(obj, u8 *, obj->flares);
    }
    if (obj->header->unkD0 != NULL) {
        TEMP_TO_OBJ(obj, u8 *, obj->unk7C);
    }
    obj->models = obj->modelList;
    addToList = spawnFlags & OBJECT_SPAWN_UNK01;
    if (addToList) {
        ObjList[ObjListCount++] = (Object *) obj;
        if (ObjListCount > OBJECT_LIST_COUNT) {
            // Debug print of D_800AAC60, compiled out
        }
    } else {
        NoAddObjList[D_800F2CB8_F38B8++] = (Object *) obj;
        if (D_800F2CB8_F38B8 > NO_ADD_OBJECT_LIST_COUNT) {
            // Debug print of D_800AAC78, compiled out
        }
    }
    if (obj->hit != NULL) {
        def = obj->header;
        hitInitObjectHit((Object *) obj, 100, def->unkBA, def->unkBB, (f32) def->unkB4,
                         (f32) def->unkB6, (f32) def->unkB8, def->unkBC, def->unkC0,
                         def->unkC4, def->unkC8, 1);
    }
    if (obj->header->numLights > 0) {
        lightSetupLightSources((Object *) obj);
    }
    if (obj->header->numFlares > 0) {
        lightSetupFlareSources(obj);
    }
    objSetup(obj, entry, 0);
    if (obj->phit != NULL) {
        modPhitInit(obj, modelFlags);
    }
    if (objLoadAttachments(obj)) {
        if (D_800F2CA0_B1790 != 0) {
            texFreeTexture((TextureHeader *) D_800F2CA0_B1790);
        }
        objFreeModelList(obj, numModels, temp);
        objFreeObjdef(defId);
        mmFree(obj);
        if (addToList) {
            ObjListCount--;
        } else {
            D_800F2CB8_F38B8--;
        }
        D_800A3348_A3F48 = 2;
        return NULL;
    }
    if ((setupFlags & 0x200) && obj->header->shadowType && obj->shadow->model != 0) {
        if (obj->shadow->flags & 8) {
            if (!cloneSetupShadow(obj)) {
                // Debug print of D_800AACBC, compiled out
            }
        } else if (obj->shadow->flags & 0x10) {
            if (!cloneBlobSetup(obj)) {
                // Debug print of D_800AACE8, compiled out
            }
        }
    }
    D_800F2EA0_B1990[D_800A0974_A1574++] = (obj->behaviorId << 16) | obj->objectID;
    D_800A0974_A1574 &= 0xF;
    D_800A3348_A3F48 = 4;
    return (Object *) obj;
}

void objFreeModelList(SetupObject *obj, s32 numModels, s32 modelType) {
    s32 i;

    // The s32 casts are needed to match: they keep the tested value in its own register.
    if (modelType == 0) {
        for (i = 0; i < numModels; i++) {
            if (obj->models[i] != NULL) {
                modFreeModel((ModelInstance_JFG *) (s32) obj->models[i]);
            }
        }
    } else if (modelType == 4) {
        for (i = 0; i < numModels; i++) {
            if (obj->models[i] != NULL) {
                texFreeTexture((TextureHeader *) (s32) obj->models[i]);
            }
        }
    } else {
        for (i = 0; i < numModels; i++) {
            if (obj->models[i] != NULL) {
                texFreeSprite((TextureSprite *) (s32) obj->models[i]);
            }
        }
    }
}

#define SPRITE_PART_RANDOM_FRAME 0x80000000
#define SPRITE_PART_FRAME_AFTER 0x40000000
#define SPRITE_PART_FRAME_BEFORE 0x20000000

s32 objLoadAttachments(SetupObject *obj) {
    s32 i;
    s32 failed;
    s32 numFrames;
    s32 index;
    s32 offset;
    SetupUnk60 *children;
    SpritePart *part;
    SpritePartDef *partDef;
    SetupObject *child;
    TextureSprite *sprite;

    children = NULL;
    part = NULL;
    failed = FALSE;
    if (obj->header->unk20 > 0 && obj->header->unk20 < 10) {
        children = obj->unk60;
        children->count = obj->header->unk20;
        for (i = 0; i < children->count; i++) {
            child = objCreateAttachedChild(obj->header->childDefIds[i]);
            if (child != NULL) {
                child->trans.scale *= obj->trans.scale;
            }
            children->objects[i] = child;
            if (child == NULL) {
                failed = TRUE;
            }
        }
        children->unk2C = obj->header->unk38;
    }
    obj->numSpriteParts = obj->header->unk21;
    if (obj->numSpriteParts > 0 && obj->header->unk21 < 10) {
        part = obj->spriteParts;
        partDef = obj->header->spriteParts;
        for (i = 0; i < obj->numSpriteParts; i++) {
            sprite = texLoadSprite(partDef->spriteId, 1);
            part->sprite = sprite;
            part->unk4 = partDef->unk2;
            part->flags = partDef->flags;
            part->scale = partDef->scale / 500.0f * obj->trans.scale;
            part->unk5 = partDef->unk3;
            numFrames = *(u8 *) sprite;
            index = (part->flags >> 22) & 0x3F;
            offset = (part->flags >> 16) & 0x3F;
            if (part->flags & SPRITE_PART_RANDOM_FRAME) {
                part->frame = mathRnd(0, numFrames);
            } else if (part->flags & SPRITE_PART_FRAME_AFTER) {
                part->frame = obj->spriteParts[index].frame + offset;
            } else if (part->flags & SPRITE_PART_FRAME_BEFORE) {
                part->frame = obj->spriteParts[index].frame - offset;
            }
            if (part->frame > numFrames) {
                part->frame -= numFrames;
            } else if (part->frame < 0.0f) {
                part->frame += numFrames;
            }
            if (part->sprite == NULL) {
                failed = TRUE;
            }
            partDef++;
            part++;
        }
    }
    if (failed) {
        if (children != NULL) {
            for (i = 0; i < children->count; i++) {
                child = children->objects[i];
                if (child != NULL) {
                    objFreeModelList(child, child->header->numModels, child->header->modelType);
                    objFreeObjdef(child->defId);
                    mmFree(child);
                }
            }
            children->unk2C = NULL;
        }
        if (part != NULL) {
            // The part is not advanced here, so only the first sprite is freed.
            part = obj->spriteParts;
            for (i = 0; i < obj->numSpriteParts; i++) {
                if (part->sprite != NULL) {
                    texFreeSprite(part->sprite);
                    part->sprite = NULL;
                }
            }
        }
    }
    return failed;
}

#define PARTICLE_TRIGGER_SIZE 0x24 // sizeof(ParticleTrigger) in particles.c

s32 objSetupParticleTriggers(SetupObject *obj, void *addr) {
    s32 i;
    ObjHeaderParticleEntry *entries;
    ObjHeaderParticleEntry *entry;

    obj->triggers = addr;
    entries = obj->header->triggers;
    i = 0;
    if (obj->header->numTriggers > 0) {
        entry = entries;
        do {
            if ((entry->upper & 0xFFFF0000) == 0xFFFF0000) {
                partInitTrigger(&obj->triggers[i * PARTICLE_TRIGGER_SIZE], (entry->upper >> 8) & 0xFF,
                                entry->upper & 0xFF);
            } else if ((entry->upper & 0xFFFF0000) == 0xFFFE0000) {
                partInitTriggerSPPos(&obj->triggers[i * PARTICLE_TRIGGER_SIZE], (entry->upper >> 8) & 0xFF,
                                     entry->upper & 0xFF, entry->lower & 0xFF);
            } else {
                partInitTriggerPos(&obj->triggers[i * PARTICLE_TRIGGER_SIZE], (entry->upper >> 24) & 0xFF,
                                   (entry->upper >> 16) & 0xFF, entry->upper & 0xFFFF, (entry->lower >> 16) & 0xFFFF,
                                   entry->lower & 0xFFFF);
            }
            i++;
            entry++;
        } while (i < obj->header->numTriggers);
    }
    return (obj->header->numTriggers * PARTICLE_TRIGGER_SIZE + 3) & ~3;
}

s32 objSetupPhysics(SetupObject *obj, void *addr) {
    obj->unk7C = addr;
    obj->unk7C[0] = 2;
    return 0x28;
}

s32 objSetupShadow(SetupObject *obj, void *addr) {
    ObjDef *def;
    ObjectShadow *shadow;
    s32 size;

    def = obj->header;
    shadow = addr;
    obj->shadow = shadow;
    size = sizeof(ObjectShadow);
    shadow->scale = def->shadowScale;
    shadow->flags = def->shadowType;
    shadow->unkD = def->unk62;
    shadow->unkE = def->unk63;
    shadow->unkF = 0;
    shadow->frame = 0;
    shadow->frameSpeed = def->unk66;
    shadow->model = 0;
    if (!multiPlayerGame) {
        if (shadow->flags & 8) {
            shadow->model = (((s32) shadow + sizeof(ObjectShadow)) & ~3) + 4;
            size = shadow->model - (s32) shadow + 0xBC;
        } else if (shadow->flags & 0x10) {
            shadow->model = (((s32) shadow + sizeof(ObjectShadow)) & ~3) + 4;
            size = shadow->model - (s32) shadow + 0x38;
        }
    } else {
        shadow->flags = 5;
        shadow->unkD = 1;
    }
    shadow->texture = texLoadTexture(def->shadowTextureId);
    if (shadow->texture == NULL) {
        return 0;
    }
    D_800F2CA0_B1790 = (s32) shadow->texture;
    return (size & ~3) + 4;
}

#define MODEL_HIT_SPHERES(model) ((HitSphereDef *) (model)->unk38)

s32 objSetupHitSpheres(SetupObject *obj, void *addr, s32 objectId) {
    s32 i;
    s32 size;
    SetupHit *hit;
    SetupHitSphere *spheres;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;

    obj->hit = addr;
    size = sizeof(SetupHit);
    if (obj->header->modelType == 0) {
        modInst = obj->models[0];
        model = modInst->objModel;
        if (model->unk2F > 0) {
            hit = obj->hit;
            hit->numSpheres = model->unk2F;
            hit->spheres = (SetupHitSphere *) ((u8 *) addr + size);
            size += hit->numSpheres * sizeof(SetupHitSphere);
            spheres = hit->spheres;
            for (i = 0; i < hit->numSpheres; i++) {
                spheres[i].unk0 = 0;
                spheres[i].unk2 = 0;
                spheres[i].unk4 = 0;
                spheres[i].vertexIndex = MODEL_HIT_SPHERES(model)[i].vertexIndex;
                spheres[i].matrixIndex = MODEL_HIT_SPHERES(model)[i].matrixIndex;
                spheres[i].unk9 = MODEL_HIT_SPHERES(model)[i].unk3;
                spheres[i].unkA = 0;
                spheres[i].radius = MODEL_HIT_SPHERES(model)[i].radius * obj->trans.scale;
                spheres[i].unk28 = MODEL_HIT_SPHERES(model)[i].radius * obj->trans.scale;
                spheres[i].unk2E = MODEL_HIT_SPHERES(model)[i].unk4;
                spheres[i].unk2F = MODEL_HIT_SPHERES(model)[i].unk6;
                spheres[i].unk2C = 0;
                spheres[i].unk30_7 = 1;
                spheres[i].unk30_6 = 0;
            }
        }
    }
    if (objectId == 0xE6) {
        hit = obj->hit;
        hit->numSpheres = 40;
        hit->spheres = (SetupHitSphere *) ((u8 *) addr + size);
        size += hit->numSpheres * sizeof(SetupHitSphere);
        spheres = hit->spheres;
        for (i = 0; i < hit->numSpheres; i++) {
            spheres[i].unk0 = 0;
            spheres[i].unk2 = 0;
            spheres[i].unk4 = 0;
            spheres[i].vertexIndex = 0;
            spheres[i].matrixIndex = -1;
            spheres[i].unk9 = i;
            spheres[i].unkA = 0;
            spheres[i].radius = 40.0f;
            spheres[i].unk28 = 40.0f;
            spheres[i].unk2E = 100;
            spheres[i].unk2F = 0;
            spheres[i].unk2C = 0;
            spheres[i].unk30_7 = 1;
            spheres[i].unk30_6 = 0;
        }
    }
    return size;
}

s32 objReserveModelHitState(SetupObject *obj, void *addr) {
    obj->phit = addr;
    return 0x13C;
}

s32 objReserveModelHitContacts(SetupObject *obj, void *addr) {
    SetupPhit *phit = obj->phit;

    phit->unk134 = (s32) addr;
    return 0x11C;
}

SetupObject *objCreateAttachedChild(s32 defId) {
    s32 i;
    s32 size;
    s32 *src;
    s32 *dst;
    u8 *end;
    s32 modelFlags;
    s32 numModels;
    s32 modelType;
    SetupObject *tempObj;
    SetupObject *obj;
    ObjDef *def;
    s32 failed;

    if (defId >= MaxTypes) {
        defId = 0;
    }
    def = objGetObjdef(defId);
    if (def == NULL) {
        return NULL;
    }
    size = def->numModels * sizeof(void *) + (sizeof(SetupObject) - sizeof(void *));
    end = (u8 *) objTempBuf + size;
    tempObj = objTempBuf;
    i = objTempBufSize >> 2;
    dst = objTempBuf;
    while (i--) {
        *dst++ = 0;
    }
    tempObj->header = def;
    tempObj->trans.flags = 2;
    tempObj->defId = defId;
    tempObj->objectID = defId;
    tempObj->trans.scale = def->scale;
    tempObj->trans.flags |= def->flags & 0x20C;
    modelFlags = objGetBehaviorSetupFlags(def->behaviorId) & 7;
    numModels = tempObj->header->numModels;
    modelType = tempObj->header->modelType;
    tempObj->models = tempObj->modelList;
    for (i = 0, failed = FALSE; i < numModels; i++) {
        if (modelType == 0) {
            tempObj->models[i] = modLoadModel(tempObj->header->modelIds[i], modelFlags);
        } else {
            tempObj->models[i] = texLoadSprite(tempObj->header->modelIds[i], 10);
        }
        if (tempObj->models[i] == NULL) {
            failed = TRUE;
        }
    }
    if (!failed) {
        size = (s32) end - (s32) tempObj;
        if (size & 0xF) {
            size = (size + 0xF) & ~0xF;
        }
        obj = (SetupObject *) mmAlloc2(size, COLOUR_TAG_BLUE);
        if (obj != NULL) {
            i = size >> 2;
            src = objTempBuf;
            dst = (s32 *) obj;
            while (i--) {
                *dst++ = *src++;
            }
            obj->models = obj->modelList;
        } else {
            failed = TRUE;
        }
    }
    if (failed) {
        objFreeModelList(tempObj, numModels, modelType);
        objFreeObjdef(defId);
        obj = NULL;
    }
    return obj;
}

void objFreeObject(Object *obj) {
    if (!obj->unkA0) {
        deletelist[D_800F2D08_F3908++] = obj;
        obj->unkA0 = 1;
        objEnsureNotTargetted(obj);
        D_800F2F20_B1A10[D_800A097C_A157C++] = (obj->behaviorId << 16) | obj->unk4A;
        D_800A097C_A157C &= 0xF;
    }
}

void objDoFrees(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 index;
    Object *obj;

    D_800F2CC4_F38C4 = 0;
    for (i = 0; i < D_800F2D08_F3908; i++) {
        obj = deletelist[i];
        index = -1;
        for (j = 0; j < ObjListCount; j++) {
            if (obj == ObjList[j]) {
                index = j;
                if (j < D_800F2CC2_F38C2) {
                    D_800F2CC2_F38C2--;
                }
                ObjListCount--;
                for (k = j; k < ObjListCount; k++) {
                    ObjList[k] = ObjList[k + 1];
                }
                objDestroyObject(obj, 0);
                j = ObjListCount;
            }
        }
        if (index == -1) {
            for (j = 0; j < D_800F2CB8_F38B8; j++) {
                if (obj == NoAddObjList[j]) {
                    D_800F2CB8_F38B8--;
                    for (k = j; k < D_800F2CB8_F38B8; k++) {
                        NoAddObjList[k] = NoAddObjList[k + 1];
                    }
                    objDestroyObject(obj, 0);
                    j = D_800F2CB8_F38B8;
                }
            }
        }
    }
    D_800F2D08_F3908 = 0;
}

#define self ((FreeObject *) obj)

void objDestroyObject(Object *obj, s32 arg1) {
    s32 i;
    s32 j;
    s32 numModels;
    s32 modelType;
    FreeObject *other;
    FreeObject *next;
    FreeObject **objects;
    SidekickData *sidekick;

    D_800A333C_A3F3C = 2;
    D_800A3348_A3F48 = 1;
    D_800A3340_A3F40 = obj;
    D_800A3344_A3F44 = self->header->name;
    D_800F2EE0_B19D0[D_800A0978_A1578++] = (self->behaviorId << 16) | self->objectID;
    D_800A0978_A1578 &= 0xF;
    if (D_800F2D14_B1804 != NULL) {
        sidekick = ((FreeObject *) D_800F2D14_B1804)->data.sidekick;
        if (sidekick != NULL && sidekick->unk50 == self) {
            sidekick->unk50 = NULL;
        }
    }
    objEnsureNotTargetted(obj);
    if (*(u8 *) ((s32) arithmeticSums + 5) == 0x4F) {
        objClearDependantRefs((SetupObject *) obj);
    }
    if (runlinkIsModuleLoaded(3)) {
        squadsTidyEventList((u32) obj);
    }
    if (self->children != NULL) {
        for (i = 0; i < self->children->count; i++) {
            other = self->children->objects[i];
            modelType = other->header->modelType;
            numModels = other->header->numModels;
            if (modelType == 0) {
                for (j = 0; j < numModels; j++) {
                    modFreeModel((ModelInstance_JFG *) other->models[j]);
                }
            } else {
                for (j = 0; j < numModels; j++) {
                    texFreeSprite((TextureSprite *) other->models[j]);
                }
            }
            objFreeObjdef(other->defId);
            mmFree(other);
        }
    }
    if (self->spriteSlots != NULL) {
        for (i = 0; i < self->numSpriteSlots; i++) {
            texFreeSprite(self->spriteSlots[i].sprite);
        }
    }
    partObjFreeTriggers(obj);
    if (self->lights != NULL) {
        for (i = 0; i < self->header->numLights; i++) {
            killLight(self->lights[i]);
        }
    }
    if (self->flares != NULL) {
        for (i = 0; i < self->header->numFlares; i++) {
            camlightDelete(self->flares[i]);
        }
    }
    if (self->header->flags & 0x40) {
        controlPlayerStopAimAndLook(obj);
    }
    switch (self->behaviorId) {
        case 128:
            trackFade = trackFadeEnd = 0xFF;
            trackFadeCount = 0;
            break;
        case 100:
            joyEnable(0);
            break;
        case 136: {
            Behavior136Data *data = self->data.b136;
            if (data->unk10 != NULL) {
                objFreeObject(data->unk10);
            }
            break;
        }
        case 133:
            hoovertankFree(obj);
            break;
        case 132: {
            Behavior132Data *data = self->data.b132;
            if (data->light != NULL) {
                killLight(data->light);
            }
            if (data->trackLight != NULL) {
                trackLightDelete(data->trackLight);
            }
            break;
        }
        case 19:
            cameraDeleteOverrideObject(obj);
            break;
        case 56:
            if (self->data.b56->light != NULL) {
                killLight(self->data.b56->light);
            }
            if (self->data.b56->camLight != NULL) {
                camlightDelete(self->data.b56->camLight);
            }
            break;
        case 83:
            if (self->data.b83->light != NULL) {
                killLight(self->data.b83->light);
            }
            break;
        case 69:
            if (self->data.b69->unk0 != NULL) {
                objFreeObject(self->data.b69->unk0);
            }
            break;
        case 17:
            staticcamDelete((Camera *) obj);
            break;
        case 18: {
            SplineCamData *data = self->data.splineCam;
            splinecamMakeSpline(data->index);
            break;
        }
        case 1:
        case 50:
            i = ObjListCount;
            objects = (FreeObject **) ObjList;
            while (i--) {
                other = *objects++;
                if (other->behaviorId == 22) {
                    Behavior22Data *data = other->data.b22;
                    if (data->unk100 == self) {
                        data->unk100 = NULL;
                        data->unkFD = 1;
                    }
                } else if (other->behaviorId == 20) {
                    Behavior20Data *data = other->data.b20;
                    if (data->unk8 == self) {
                        data->unk8 = NULL;
                    }
                }
            }
            break;
        case 77:
            i = ObjListCount;
            objects = (FreeObject **) ObjList;
            while (i--) {
                other = *objects++;
                if (other->behaviorId == 20) {
                    Behavior20Data *data = other->data.b20;
                    if (data->unkC == self) {
                        data->unkC = NULL;
                    }
                }
            }
            break;
        case 166:
        case 167:
            objDeleteMine(obj);
            /* fallthrough */
        case 155:
            i = ObjListCount;
            objects = (FreeObject **) ObjList;
            while (i--) {
                other = *objects++;
                if (other->behaviorId == 20) {
                    Behavior20Data *data = other->data.b20;
                    if (data->unk10 == self) {
                        data->unk10 = NULL;
                    }
                }
            }
            break;
        case 30:
            killLight(self->data.any);
            break;
        case 16:
            if (self->data.any != NULL) {
                mmFree(self->data.any);
            }
            break;
        case 12:
            if (self->unk88 != 0) {
                camlightDelete((CamLight *) self->unk88);
            }
            break;
        case 23: {
            SquadData *data = self->data.squad;
            other = data->members;
            j = data->count;
            if (other != NULL && j > 0) {
                while (j--) {
                    if (other == NULL) {
                        break;
                    }
                    next = other->data.squaddie->next;
                    objFreeObject((Object *) other);
                    other = next;
                }
            }
            if (data->sound != NULL) {
                amSndStopXYZ(data->sound);
            }
            break;
        }
        case 24: {
            SquaddieData *data = self->data.squaddie;
            if (data->unkB4 != NULL) {
                objFreeObject(data->unkB4);
            }
            TidyLinkedList(obj);
            if (data->unkB8 != NULL) {
                amSndStopXYZ(data->unkB8);
            }
            if (data->unkBC != NULL) {
                amSndStopXYZ(data->unkBC);
            }
            if (data->trackLight != NULL) {
                trackLightDelete(data->trackLight);
                data->trackLight = NULL;
            }
            if (data->light != NULL) {
                killLight(data->light);
                data->light = NULL;
            }
            if (data->unkB0 != NULL) {
                mmFree(data->unkB0);
            }
            if (data->unk24 != NULL) {
                SquaddieData *otherData = data->unk24->data.squaddie;
                if (otherData->unk2C == 0x70 && data->unkA8 != NULL) {
                    objFreeObject(data->unkA8);
                }
            }
            i = ObjListCount;
            objects = (FreeObject **) ObjList;
            while (i--) {
                other = *objects++;
                if (other->objectID == 0x1B2) {
                    // Original tests and clears the freed object, not the one found
                    if (self->unk8C == self) {
                        self->unk8C = NULL;
                    }
                }
            }
            break;
        }
        case 65:
            lightKillGlowingLight(self->data.any);
            break;
        case 36:
            shardClusterDestroy(obj);
            break;
        case 64:
            severedLimbDestroy(obj);
            break;
        case 76: {
            Behavior76Data *data = self->data.b76;
            if (data->unk14 != NULL) {
                objFreeObject(data->unk14);
            }
            break;
        }
        case 78: {
            Behavior78Data *data = self->data.b78;
            if (data->unk14 != NULL) {
                mmFree(data->unk14);
            }
            break;
        }
        case 82: {
            Behavior82Data *data = self->data.b82;
            for (i = 0; i < 3; i++) {
                killLight(data->lights[i]);
            }
            if (data->sound != NULL) {
                amSndStopXYZ(data->sound);
            }
            break;
        }
        case 89: {
            Behavior89Data *data = self->data.b89;
            if (data->light != NULL) {
                killLight(data->light);
            }
            if (data->trackLight != NULL) {
                trackLightDelete(data->trackLight);
            }
            break;
        }
        case 88: {
            Behavior88Data *data = self->data.b88;
            for (i = 0; i < 4; i++) {
                killLight(data->lights[i]);
            }
            if (data->sound != NULL) {
                amSndStop(data->sound);
            }
            break;
        }
        case 157: {
            Behavior157Data *data = self->data.b157;
            if (data->sound != NULL) {
                amSndStopXYZ(data->sound);
            }
            break;
        }
        case 40: {
            Behavior40Data *data = self->data.b40;
            if (data->texture != NULL) {
                texFreeTexture(data->texture);
            }
            break;
        }
        case 41: {
            Behavior41Data *data = self->data.b41;
            if (data->texture != NULL) {
                texFreeTexture(data->texture);
            }
            break;
        }
        case 98:
            if (self->unk88 != 0) {
                objFreeObject((Object *) self->unk88);
            }
            break;
        case 95:
        case 150:
            animshipFree(obj);
            break;
        case 114: {
            Behavior114Data *data = self->data.b114;
            if (data->unk0 != NULL) {
                mmFree(data->unk0);
            }
            if (data->unk4 != NULL) {
                mmFree(data->unk4);
            }
            break;
        }
        case 127: {
            Behavior127Data *data = self->data.b127;
            if (data->unk4 != NULL) {
                mmFree(data->unk4);
            }
            break;
        }
        case 108:
            mizarFree(obj);
            break;
        case 169:
            mantismissileFree(obj);
            break;
        case 99:
            if (self->data.b99->sound != NULL) {
                amSndStopXYZ(self->data.b99->sound);
            }
            break;
        case 51:
            objRemoveAnimPlayer(obj);
            break;
    }
    switch (self->behaviorId) {
        case 46:
        case 47:
        case 48:
        case 49:
        case 50:
        case 51:
        case 147:
            if (self->unk88 != 0) {
                amSndStopXYZ((SoundMask *) self->unk88);
            }
            break;
        case 55:
            if (self->data.b55->sound != NULL) {
                amSndStopXYZ(self->data.b55->sound);
            }
            break;
        case 72:
            menuCamFacingTVCleanup(obj);
            break;
        case 70:
            menuCamCleanup(obj);
            break;
        case 92:
            multiCharArmCleanup(obj);
            break;
        case 105:
            if (self->data.b105->sound != NULL) {
                amSndStopXYZ(self->data.b105->sound);
            }
            break;
        case 139:
            if (self->data.b139->sound != NULL) {
                amSndStopXYZ(self->data.b139->sound);
            }
            break;
        case 93:
            sidekickpadFree(obj);
            break;
        case 2:
            sidekick = self->data.sidekick;
            if (sidekick->unk78 != NULL) {
                amSndStop(sidekick->unk78);
            }
            if (sidekick->unk74 != NULL) {
                amSndStop(sidekick->unk74);
            }
            if (sidekick->unk7C != NULL) {
                amSndStop(sidekick->unk7C);
            }
            if (sidekick->unk80 != NULL) {
                amSndStop(sidekick->unk80);
            }
            break;
        case 90:
            if (self->data.b90->sound != NULL) {
                amSndStopXYZ(self->data.b90->sound);
            }
            break;
        case 124:
            if (self->data.b124->sound != NULL) {
                amSndStopXYZ(self->data.b124->sound);
            }
            break;
        case 7: {
            Behavior7Data *data = self->data.b7;
            if (data->unk8 != NULL) {
                amSndStopXYZ(data->unk8);
            }
            if (data->unkC != NULL) {
                amSndStopXYZ(data->unkC);
            }
            break;
        }
        case 125:
            if (self->data.b125->sound != NULL) {
                amSndStop(self->data.b125->sound);
            }
            break;
    }
    if (self->behaviorId == 1) {
        PlayerData *data = self->data.player;
        if (data->unkC4 != NULL) {
            amSndStop(data->unkC4);
        }
        if (data->unkD0 != NULL) {
            amSndStop(data->unkD0);
        }
        if (data->unkC8 != NULL) {
            amSndStop(data->unkC8);
        }
        if (data->unkCC != NULL) {
            amSndStop(data->unkCC);
        }
        if (data->unkD4 != NULL) {
            amSndStop(data->unkD4);
        }
        if (data->unkD8 != NULL) {
            amSndStop(data->unkD8);
        }
        if (data->unkBC != NULL) {
            amSndStopXYZ(data->unkBC);
        }
        if (data->unkF0 != NULL) {
            amSndStopXYZ(data->unkF0);
        }
        if (data->unkE8 != NULL) {
            amSndStopXYZ(data->unkE8);
        }
        if (data->unkEC != NULL) {
            amSndStopXYZ(data->unkEC);
        }
        if (data->unkC0 != NULL) {
            amSndStop(data->unkC0);
        }
        if (data->unk5D4 != NULL) {
            amSndStop(data->unk5D4);
        }
        if (data->unk5D0 != NULL) {
            amSndStop(data->unk5D0);
        }
        if (data->unk5D8 != NULL) {
            amSndStop(data->unk5D8);
        }
        if (data->unk5DC != NULL) {
            amSndStop(data->unk5DC);
        }
        if (data->unk5E0 != NULL) {
            amSndStopXYZ(data->unk5E0);
        }
        if (data->unk5E4 != NULL) {
            amSndStopXYZ(data->unk5E4);
        }
        if (data->unk5E8 != NULL) {
            amSndStopXYZ(data->unk5E8);
        }
        if (data->chargeEffect != NULL) {
            chargeEffectFree(data->chargeEffect);
        }
        if (data->camLight != NULL) {
            camlightDelete(data->camLight);
        }
        if (data->light != NULL) {
            killLight(data->light);
        }
        if (data->unk55C != NULL) {
            objFreeObject(data->unk55C);
        }
        if (data->unk560 != NULL) {
            objFreeObject(data->unk560);
        }
        if (data->unk5BC != NULL) {
            objFreeObject(data->unk5BC);
        }
        for (j = 0; j < 4; j++) {
            if (data->cones[j] != NULL) {
                fxFreeCone(data->cones[j]);
            }
        }
        for (j = 0; j < ObjListCount; j++) {
            FreeObject *listed = ((FreeObject **) ObjList)[j];
            if (listed->behaviorId == 2) {
                SidekickData *listedData = listed->data.sidekick;
                if (listedData->unk24 == self) {
                    listedData->unk24 = NULL;
                }
            }
        }
    }
    if (self->shadow != NULL) {
        if (self->shadow->clone != NULL) {
            if (self->header->shadowType & 8) {
                cloneDelete(self->shadow->clone);
            } else if (self->header->shadowType & 0x10) {
                cloneBlobDelete(self->shadow->clone);
            }
        }
        if (self->shadow->texture != NULL) {
            texFreeTexture(self->shadow->texture);
        }
    }
    if (self->ripple != NULL) {
        wakeFreeRipple(self->ripple);
    }
    if (self->unk7C != NULL && self->unk7C->sound != NULL) {
        amSndStopXYZ(self->unk7C->sound);
    }
    if (self->unkA2) {
        partNullifyCircularParticleParents(obj);
    }
    modelType = self->header->modelType;
    numModels = self->header->numModels;
    if (modelType == 0) {
        for (j = 0; j < numModels; j++) {
            if (self->models[j] != 0) {
                modFreeModel((ModelInstance_JFG *) self->models[j]);
            }
        }
    } else if (modelType == 4) {
        for (j = 0; j < numModels; j++) {
            texFreeTexture((TextureHeader *) self->models[j]);
        }
    } else {
        for (j = 0; j < numModels; j++) {
            texFreeSprite((TextureSprite *) self->models[j]);
        }
    }
    objFreeObjdef(self->defId);
    mmFree(obj);
    D_800A3348_A3F48 = 4;
}

#undef self

/* Removes an object from the animation player list. */
void objRemoveAnimPlayer(Object *obj) {
    s32 i;

    if (D_800F2D1C_F391C > 0) {
        for (i = 0; i < D_800F2D1C_F391C; i++) {
            if (obj == animplayerlist[i]) {
                animplayerlist[i] = animplayerlist[D_800F2D1C_F391C - 1];
            }
        }
        D_800F2D1C_F391C--;
    }
}

void objObjectsPauseTick(void) {
}

void objObjectsTick(s32 updateRate) {
    s32 i;
    s32 count;
    s32 j;
    SetupObject *obj;
    Object **hitModels;
    SpritePart *part;
    ObjectShadow *shadow;
    TickPlayer *player;

    D_800F2C94_B1784 = D_800F2C90_B1780;
    if (D_800F2C90_B1780 > 0) {
        D_800F2C90_B1780 -= updateRate;
    }
    if (D_800F2C90_B1780 < 0) {
        D_800F2C90_B1780 = 0;
    }
    for (count = 0; count < D_800F2D10_F3910; count++) {
        player = (TickPlayer *) playerlist[count]->racer;
        player->prevX = playerlist[count]->segment.trans.x_position;
        player->prevY = playerlist[count]->segment.trans.y_position;
        player->prevZ = playerlist[count]->segment.trans.z_position;
        player->prevYRotation = playerlist[count]->segment.trans.rotation.y_rotation;
        player->prevXRotation = playerlist[count]->segment.trans.rotation.x_rotation;
        player->prevZRotation = playerlist[count]->segment.trans.rotation.z_rotation;
    }
    hitUpdate();
    explosionHitTick(updateRate);
    hitModels = hitGetHitModels(&i);
    for (count = 0; count < i; count++) {
        objUpdateObject(hitModels[count], updateRate);
    }
    hitModelsTick();
    count = ObjListCount;
    for (i = D_800F2CAC_F38AC; i < count; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj->behaviorId != 30 && obj->behaviorId != 9 && obj->behaviorId != 37) {
            if (obj->hit == NULL || (obj->hit != NULL && !(obj->hit->flags & 8))) {
                objUpdateObject((Object *) obj, updateRate);
            }
            if (obj->header->modelType == 0 && obj->header->scrollTexture != 0xFF) {
                objScrollTexture(obj, updateRate);
            }
            if (obj->behaviorId != 1 && obj->ripple != NULL) {
                wakeUpdateRipple((Object *) obj, updateRate);
            }
            shadow = obj->shadow;
            if (shadow != NULL && shadow->frameSpeed != 0 && shadow->texture != NULL) {
                shadow->frame += shadow->frameSpeed * updateRate;
                while (shadow->frame >= shadow->texture->numOfTextures) {
                    shadow->frame -= shadow->texture->numOfTextures;
                }
            }
            if (obj->spriteParts != NULL) {
                part = obj->spriteParts;
                for (j = 0; j < obj->numSpriteParts; j++) {
                    texAnimateSprite(part->sprite, &part->flags, part->unk5, &part->frame, updateRate);
                    part++;
                }
            }
        }
    }
    if (multiPlayerGame && multiGameType == 6) {
        duckshootUpdate(numberOfPlayers, updateRate);
    } else {
        for (i = 0; i < D_800F2D10_F3910; i++) {
            controlPlayer(playerlist[i], updateRate);
        }
        if ((multiPlayerGame && multiGameType == 4) || racingInGame) {
            sprintUpdate(updateRate);
        }
    }
    for (i = D_800F2CAC_F38AC; i < count; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj->behaviorId == 9 || obj->behaviorId == 37) {
            objUpdateObject((Object *) obj, updateRate);
        }
    }
    lightUpdateLights(updateRate);
    lightUpdateObjects();
    if (runlinkIsModuleLoaded(28)) {
        shrinkbeamSoundUpdate();
    }
    objUpdateMineSound();
    amPlayAudioMap(playerlist, D_800F2D10_F3910, updateRate);
    if (D_800F2C8C_B177C == 0) {
        objDoFrees();
    }
    D_800F2C8C_B177C = 1;
    obj_olddt = updateRate;
    D_800F2EA0_B1990[D_800A0974_A1574++] = -1;
    D_800A0974_A1574 &= 0xF;
    D_800F2F20_B1A10[D_800A097C_A157C++] = -1;
    D_800A097C_A157C &= 0xF;
    D_800F2EE0_B19D0[D_800A0978_A1578++] = -1;
    D_800A0978_A1578 &= 0xF;
}

/* Only doors and camera related objects keep running during a cutscene camera. */
void objObjectsCutCameraTick(s32 updateRate) {
    s32 i;
    s32 count;
    Object *obj;
    Object *nightvisionPad;

    nightvisionPad = NULL;
    count = ObjListCount;
    for (i = D_800F2CAC_F38AC; i < count; i++) {
        obj = ObjList[i];
        switch (obj->behaviorId) {
            case 100:
                cutcameraControl(obj, updateRate);
                break;
            case 67:
                doorSwitchControl(obj, updateRate);
                break;
            case 128:
                nightvisionPad = obj;
                break;
            case 129:
                blastdoorControl(obj, updateRate);
                break;
        }
    }
    if (nightvisionPad != NULL) {
        nightvisionpadControl(nightvisionPad, updateRate);
    }
    amPlayAudioMap(playerlist, D_800F2D10_F3910, updateRate);
    if (D_800F2C8C_B177C == 0) {
        objDoFrees();
    }
    D_800F2C8C_B177C = 1;
    obj_olddt = updateRate;
    D_800F6F54_B1794 = 0;
}

#define TEXTURE_STATE_INDEX 0xFF
#define TEXTURE_STATE_ANIMATED 0x10000
#define TEXTURE_STATE_BLINK 0x20000

void objAnimTextures(Object *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate) {
    s32 textureIndex;
    s32 frame;
    s32 i;
    s16 *offsets;
    TextureHeader *texture;
    ModelTextureState *state;

    if (mainGetPauseMode()) {
        updateRate = 0;
    }
    state = modInst->unk74;
    if (state != NULL) {
        offsets = modInst->unk78[modInst->unkB];
        for (i = 0; i < model->unk2C; i++) {
            textureIndex = state->unk4 & TEXTURE_STATE_INDEX;
            texture = model->textures[textureIndex].texture;
            if (state->unk4 & TEXTURE_STATE_ANIMATED) {
                frame = state->unk0;
                if (state->unk4 & TEXTURE_STATE_BLINK) {
                    blinkMode = ((SetupObject *) obj)->blinkMode;
                }
                texAnimateTexture(texture, (u32 *) &state->unk4, &frame, updateRate);
                state->unk0 = frame;
                if (state->unk2 >= 0) {
                    frame += 0x100;
                    if (frame >= texture->numOfTextures) {
                        if (texture->unk18) {
                            frame = 0;
                        } else {
                            frame -= 0x100;
                        }
                    }
                    state->unk2 = frame;
                }
            }
            if (state->unk2 >= 0) {
                *offsets++ = (state->unk2 >> 8) * texture->textureSize;
            }
            *offsets++ = (state->unk0 >> 8) * texture->textureSize;
            state++;
        }
        if (((SetupObject *) obj)->blinkMode == 1) {
            ((SetupObject *) obj)->blinkMode = 2;
        }
    }
}

void objResetAnimModels(s32 arg0) {
    s32 i;
    s32 j;
    SetupObject *obj;
    ModelInstance_JFG *modInst;

    i = D_800F2CAC_F38AC;
    for (; i < ObjListCount; i++) {
        obj = (SetupObject *) ObjList[i];
        if (obj->header->modelType == 0) {
            for (j = 0; j < obj->header->numModels; j++) {
                modInst = obj->models[j];
                if (modInst != NULL) {
                    modInst->unkA = arg0;
                }
            }
        }
    }
}

void objMoveXYZnocheck(void) {
    D_800A0980_A1580 = 1;
}

/* Returns TRUE if the object left the track. Projectiles and squaddies are freed when that happens. */
s32 objMoveXYZ(SetupObject *obj, f32 x, f32 y, f32 z) {
    Track *track;
    BlockDim *dim;
    s32 outside;
    s32 blockX;
    s32 blockY;
    s32 blockZ;
    s32 changed;
    f32 newX;
    f32 newY;
    f32 newZ;
    f32 limit;

    track = trackGetTrack();
    newX = obj->trans.x_position + x;
    newY = obj->trans.y_position + y;
    newZ = obj->trans.z_position + z;
    if (track == NULL) {
        D_800A0980_A1580 = 0;
        return FALSE;
    }
    outside = FALSE;
    limit = track->maxX + 1000.0f;
    if (newX > limit) {
        outside = TRUE;
    }
    limit = track->minX - 1000.0f;
    if (obj->trans.x_position < limit) {
        outside = TRUE;
    }
    limit = track->maxY + 3000.0f;
    if (obj->trans.y_position > limit) {
        outside = TRUE;
    }
    limit = track->minY - 1000.0f;
    if (obj->trans.y_position < limit) {
        outside = TRUE;
    }
    limit = track->maxZ + 1000.0f;
    if (obj->trans.z_position > limit) {
        outside = TRUE;
    }
    limit = track->minZ - 1000.0f;
    if (obj->trans.z_position < limit) {
        outside = TRUE;
    }
    if (D_800A0980_A1580) {
        outside = FALSE;
    }
    D_800A0980_A1580 = 0;
    if (outside) {
        if (obj->behaviorId == 153 || obj->behaviorId == 155 || obj->behaviorId == 61 || obj->behaviorId == 24 ||
            obj->behaviorId == 171 || obj->behaviorId == 173 || obj->behaviorId == 151 || obj->behaviorId == 134 ||
            obj->behaviorId == 89 || obj->behaviorId == 166 || obj->behaviorId == 167) {
            objFreeObject((Object *) obj);
            return TRUE;
        }
        if (obj->behaviorId == 1) {
            controlRestartPlayer((Object *) obj, obj->data);
        }
        obj->block = -1;
        return TRUE;
    }
    obj->trans.x_position = newX;
    obj->trans.y_position = newY;
    obj->trans.z_position = newZ;
    dim = trackBlockDim(obj->block);
    if (dim == NULL) {
        obj->block = trackGetBlock((s32) newX, (s32) newY, (s32) newZ);
        return FALSE;
    }
    changed = FALSE;
    blockX = newX;
    if (blockX > dim->maxX || blockX < dim->minX) {
        changed = TRUE;
    }
    blockY = newY;
    if (blockY > dim->maxY || blockY < dim->minY) {
        changed = TRUE;
    }
    blockZ = newZ;
    if (blockZ > dim->maxZ || blockZ < dim->minZ) {
        changed = TRUE;
    }
    if (changed) {
        blockX = trackGetBlock(blockX, blockY, blockZ);
        if (blockX != -1) {
            obj->block = blockX;
        }
    }
    return FALSE;
}

void objPrintShardCluster(SetupObject *obj) {
    ShardClusterData *data;

    data = obj->data;
    obj->trans.x_position = 0;
    obj->trans.y_position = 0;
    obj->trans.z_position = 0;
    camPushModelMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &obj->trans, 1.0f, 0.0f);
    texDPInit(&D_800F2CC8_B17B8);
    gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, obj->opacity);
    gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
    gSPDmaOffsets(D_800F2CC8_B17B8++, 0, 0);
    if (data->textured) {
        gSPLoadTextureOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
    }
    gSPDisplayList(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(data->dList));
    camRestoreModelMtx(&D_800F2CC8_B17B8);
    texDPInit(&D_800F2CC8_B17B8);
    gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
}

void objPrintSeveredLimb(SetupObject *obj) {
    SeveredLimbDraw *data;

    data = obj->data;
    texDPInit(&D_800F2CC8_B17B8);
    gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, obj->opacity);
    gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
    camPushModelMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &obj->trans, 1.0f, 0.0f);
    gSPDmaOffsets(D_800F2CC8_B17B8++, 0, 0);
    gSPLoadTextureOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
    if (obj->opacity == 255) {
        gSPDisplayList(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(data->limbModel));
    } else {
        gSPDisplayList(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(data->stumpModel));
    }
    gSPDmaOffsets(D_800F2CC8_B17B8++, 0, 0);
    camRestoreModelMtx(&D_800F2CC8_B17B8);
    gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
    texDPInit(&D_800F2CC8_B17B8);
}

void objDrawSimpleObject(SetupObject *obj, Vertex *vertices, s32 numVertices, Triangle *triangles, s32 numTriangles,
                         TextureHeader *texture, s32 flags, s32 texOffset, f32 scale, s32 intensity, s32 opacity) {
    s32 textured;

    textured = FALSE;
    camPushModelMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &obj->trans, scale, 0.0f);
    if (!(flags & 0x240)) {
        gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, intensity, intensity, intensity, opacity);
        gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
    }
    if (texture != NULL) {
        textured = TRUE;
    }
    if (opacity < 255) {
        flags |= 4;
    }
    texDPTextureX(&D_800F2CC8_B17B8, texture, flags, texOffset);
    gSPVertexJFG(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
    gSPPolygon(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(triangles), numTriangles, textured);
    camPopModelMtx(&D_800F2CC8_B17B8);
}

#define TRACER_NEAR -10.0f

/* Draws a camera facing quad between two points, clipped in front of the camera. */
void objDrawTracer(Gfx **dList, Vertex **vtx, TextureHeader *texture, Triangle *triangles, Vec3f *start, Vec3f *end,
                   f32 width, u32 primColour, u32 envColour, s32 flags) {
    f32 endX;
    f32 endY;
    f32 endZ;
    f32 startX;
    f32 startY;
    f32 startZ;
    f32 endScreenX;
    f32 endScreenY;
    f32 startScreenX;
    f32 startScreenY;
    f32 length;
    f32 dx;
    f32 dy;
    Matrix *mtx;
    Gfx *gfx;
    Vertex *vertex;

    if (end->x == start->x && end->y == start->y && end->z == start->z) {
        return;
    }
    mtx = camGetRotationMtx();
    mathMtxXFMF(*mtx, end->x, end->y, end->z, &endX, &endY, &endZ);
    mathMtxXFMF(*mtx, start->x, start->y, start->z, &startX, &startY, &startZ);
    if (endZ > TRACER_NEAR && startZ > TRACER_NEAR) {
        return;
    }
    if (endZ > TRACER_NEAR) {
        length = (TRACER_NEAR - endZ) / (startZ - endZ);
        endX += (startX - endX) * length;
        endY += (startY - endY) * length;
        endZ = TRACER_NEAR;
    } else if (startZ > TRACER_NEAR) {
        length = (TRACER_NEAR - startZ) / (endZ - startZ);
        startX += (endX - startX) * length;
        startY += (endY - startY) * length;
        startZ = TRACER_NEAR;
    }
    gfx = *dList;
    vertex = *vtx;
    if (camProjectPoint(endX, endY, endZ, &endScreenX, &endScreenY, FALSE) &&
        camProjectPoint(startX, startY, startZ, &startScreenX, &startScreenY, FALSE)) {
        dx = startScreenX - endScreenX;
        dy = startScreenY - endScreenY;
        length = dx * dx + dy * dy;
        if (length > 0.0f) {
            length = width / sqrtf(length);
            dx *= length;
            dy *= length;
        }
        gSPMatrix(gfx++, OS_K0_TO_PHYSICAL(camGetProjOrgMtx()), G_MTX_PROJECTION);
        texDPTextureX(&gfx, texture, flags | 2 | 4, 0);
        gDPSetPrimColorRGBA(gfx++, primColour);
        gDPSetEnvColorRGBA(gfx++, envColour);
        gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(vertex), 4, 0);
        gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(triangles), 2, TRIN_ENABLE_TEXTURE);
        gDPPipeSync(gfx++);
        gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor(gfx++, 255, 255, 255, 255);
        gSPSelectMatrixDKR(gfx++, G_MTX_DKR_INDEX_0);
        mathMtxXFMF(*mtx, end->x, end->y, end->z, &endX, &endY, &endZ);
        mathMtxXFMF(*mtx, start->x, start->y, start->z, &startX, &startY, &startZ);
        vertex->x = endX + dy;
        vertex->y = endY + dx;
        vertex->z = endZ;
        vertex->r = 255;
        vertex->g = 255;
        vertex->b = 255;
        vertex->a = 255;
        vertex++;
        vertex->x = endX - dy;
        vertex->y = endY - dx;
        vertex->z = endZ;
        vertex->r = 255;
        vertex->g = 255;
        vertex->b = 255;
        vertex->a = 255;
        vertex++;
        vertex->x = startX + dy;
        vertex->y = startY + dx;
        vertex->z = startZ;
        vertex->r = 255;
        vertex->g = 255;
        vertex->b = 255;
        vertex->a = 255;
        vertex++;
        vertex->x = startX - dy;
        vertex->y = startY - dx;
        vertex->z = startZ;
        vertex->r = 255;
        vertex->g = 255;
        vertex->b = 255;
        vertex->a = 255;
        vertex++;
    }
    *dList = gfx;
    *vtx = vertex;
}

void objDrawLaserBeamLine(SetupObject *obj) {
    LineData *data;

    data = obj->data;
    fxDrawLine3D(data->end.x, data->end.y, data->end.z, obj->trans.x_position, obj->trans.y_position,
                 obj->trans.z_position, 19);
}

void objPrintCustomObject(SetupObject *obj) {
    TracerData *tracer;
    FireData *fire;
    Behavior22Data *behavior22;
    s32 i;

    switch (obj->behaviorId) {
        case 68:
            beamDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
            break;
        case 162: {
            tracer = obj->data;
            objDrawTracer(&D_800F2CC8_B17B8, &D_800F2CD0_B17C0, obj->models[obj->modelIndex], tracer->triangles,
                          &obj->trans.position, tracer->unk63 ? &obj->hit->unkC : &obj->hit->unk18, tracer->width,
                          0xFFFFFFFF, obj->colour | 0xFF, 0x200);
            break;
        }
        case 157:
            objDrawLaserBeamLine(obj);
            break;
        case 63:
            objDrawMuzzleFlash(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
            break;
        case 152: {
            fire = obj->data;
            if (fire->unkA78 != 0) {
                Vertex *vertices;
                Triangle *triangles;
                TextureHeader *texture;
                s32 numVertices;
                s32 numTriangles;
                s32 textured;
                s32 opacity;

                numVertices = 18;
                numTriangles = 16;
                textured = TRUE;
                opacity = 192;
                vertices = fire->vertices[0];
                triangles = fire->triangles[0];
                texture = obj->header->assets[0];
                camPushModelMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &obj->trans, 1.0f, 0.0f);
                texDPTextureX(&D_800F2CC8_B17B8, texture, 0x206, 0);
                gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, opacity);
                gDPSetEnvColorRGBA(D_800F2CC8_B17B8++, D_800A0A10_A1610[fire->colourIndex][0]);
                for (i = 0; i < 3; i++) {
                    gSPVertexJFG(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
                    gSPPolygon(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(triangles), numTriangles, textured);
                    vertices += numVertices;
                    triangles += numTriangles;
                    gSPVertexJFG(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
                    gSPPolygon(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(triangles), numTriangles, textured);
                    vertices += numVertices;
                    triangles += numTriangles;
                    if (i == 0) {
                        gDPPipeSync(D_800F2CC8_B17B8++);
                        gDPSetEnvColorRGBA(D_800F2CC8_B17B8++, D_800A0A10_A1610[fire->colourIndex][1]);
                    }
                }
                camPopModelMtx(&D_800F2CC8_B17B8);
                if (fire->drawSprite) {
                    gDPPipeSync(D_800F2CC8_B17B8++);
                    gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, opacity);
                    camDoSpriteDirect(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj->header->assets[1],
                                      obj->trans.x_position, obj->trans.y_position, obj->trans.z_position,
                                      fire->spriteAngle, fire->spriteScale, 0.0f, 6, opacity);
                }
                texDPInit(&D_800F2CC8_B17B8);
            }
            break;
        }
        case 37: {
            ElectrocutionData *data = obj->data;
            s32 j;

            if (data->unk23 == 0) {
                if (data->target->unkA0) {
                    objFreeObject((Object *) obj);
                } else {
                    Vec3f start;
                    Vec3f end;

                    j = 5;
                    if (data->target->behaviorId == 24) {
                        SquaddieLightAndAnimate(data->target);
                    }
                    while (j--) {
                        if (GetVtxPosition(data->target, data->vertexIndices[j], &start.x, &start.y, &start.z) &&
                            GetVtxPosition(data->target, data->vertexIndices[j + 1], &end.x, &end.y, &end.z)) {
                            objDrawTracer(&D_800F2CC8_B17B8, &D_800F2CD0_B17C0, obj->header->assets[0],
                                          D_800A09A8_A15A8, &start, &end, 8.0f, 0xFFFFFFFF, obj->colour | 0xFF, 0x200);
                        }
                    }
                }
            }
            break;
        }
        case 36:
            objPrintShardCluster(obj);
            break;
        case 64:
            objPrintSeveredLimb(obj);
            break;
        case 22: {
            behavior22 = obj->data;
            if (behavior22->unkFD == 5) {
                obj->trans.scale = obj->header->scale * behavior22->scale;
                objDrawSimpleObject(obj, &behavior22->vertices[behavior22->vertexBuffer * 6], 6,
                                    behavior22->triangles, 8, behavior22->texture, 0xA, 0, 1.0f,
                                    (behavior22->intensity * 255) >> 8, (behavior22->opacity * 255) >> 8);
            } else {
                objDrawSimpleObject(obj, &behavior22->vertices[behavior22->vertexBuffer * 6], 6,
                                    behavior22->triangles, 8, behavior22->texture, 0xA, 0, 1.0f,
                                    255, 255);
            }
            break;
        }
        case 40:
            objDrawShockWave(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, (Object *) obj);
            break;
        case 41:
            FatBobDrawShockWave(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
            break;
        case 82:
            objDrawInvincibilityShield(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 88:
            teleportEffectDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 127:
            lightShowDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 170:
            mantisboltDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
            break;
        case 173:
            mizarEyeBeamDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 174:
            mizarElectroDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 139:
            mizarImpactDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 151:
            mizarRockStormDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 171:
            mizarFireBallDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 146:
            mizarDeathDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
            break;
        case 123:
            if (obj->objectID == 0x1FB) {
                objDrawSimpleObject(obj, D_800A09C8_A15C8, 4, D_800A09F0_A15F0, 2, obj->models[0], 4, 0, 1.0f, 0,
                                    obj->opacity);
            }
            break;
    }
}

void objDrawDoor(SetupObject *obj) {
    DoorData *data;
    f32 offsetX;
    f32 offsetZ;

    data = obj->data;
    if (data->type == 3) {
        if (data->openDistance == 0) {
            obj->modelIndex = 0;
            objPrintModelObject(obj);
        } else {
            // Two panels, moved apart by the same distance.
            offsetX = Cosf(-obj->trans.rotation.y_rotation) * data->openDistance;
            offsetZ = Sinf(-obj->trans.rotation.y_rotation) * data->openDistance;
            obj->modelIndex = 1;
            obj->trans.x_position -= offsetX;
            obj->trans.z_position -= offsetZ;
            objPrintModelObject(obj);
            obj->modelIndex = 2;
            obj->trans.x_position += offsetX + offsetX;
            obj->trans.z_position += offsetZ + offsetZ;
            objPrintModelObject(obj);
            obj->modelIndex = 0;
            obj->trans.x_position -= offsetX;
            obj->trans.z_position -= offsetZ;
        }
    } else if (data->type == 5) {
        D_800F2E98_B1988 = data->unk4;
        objPrintModelObject(obj);
        D_800F2E98_B1988 = 1.0f;
    } else {
        objPrintModelObject(obj);
    }
}

void objPrintSpriteObject(SetupObject *obj) {
    s32 flags;
    s32 intensity;
    s32 opacity;
    s32 primSet;
    s32 envSet;
    s32 colourOverride;
    ColourCycleEntry *entry;
    TextureSprite *sprite;
    SetupLighting *lighting;
    SquaddieData *squaddie;
    s16 fogNear;
    s16 fogFar;
    s16 fogUnk;
    u8 fogRed;
    u8 fogGreen;
    u8 fogBlue;
    s8 fogUnk2;

    colourOverride = FALSE;
    if (obj->behaviorId == 163) {
        twisterDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
        return;
    }
    flags = obj->trans.flags | 8;
    primSet = FALSE;
    envSet = FALSE;
    intensity = 255;
    if (obj->trans.scale < 0.0f) {
        flags |= 0x20000000;
        obj->trans.scale = -obj->trans.scale;
    }
    if (obj->lighting != NULL) {
        lighting = obj->lighting;
        intensity = lighting->intensity * 255.0f;
        primSet = TRUE;
        envSet = TRUE;
    }
    opacity = obj->opacity;
    if (opacity > 255) {
        opacity = 255;
    }
    if (opacity < 255) {
        flags |= 4;
        primSet = TRUE;
    }
    sprite = obj->models[obj->modelIndex];
    if (obj->behaviorId == 24) {
        squaddie = obj->data;
        if (runlinkIsModuleLoaded(2)) {
            if (!refractThisObject) {
                if (squaddie->unkA4 != 0) {
                    trackGetFog(0, &fogNear, &fogFar, &fogUnk, &fogRed, &fogGreen, &fogBlue, &fogUnk2);
                    gDPSetFogColor(D_800F2CC8_B17B8++, 255, 50, 50, 255);
                    gSPFogPosition(D_800F2CC8_B17B8++, 0, 100);
                    WaterBossDrawSprites(obj, &D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, sprite, flags,
                                         opacity, 1);
                    gDPSetFogColor(D_800F2CC8_B17B8++, fogRed, fogGreen, fogBlue, 255);
                    gSPFogPosition(D_800F2CC8_B17B8++, fogNear, fogFar);
                    squaddie->unkA4 = 0;
                }
                return;
            }
        } else {
            return;
        }
    }
    if (obj->behaviorId == 145) {
        Behavior145Data *data = obj->data;
        sprSetIA2ColOverride(255, 255, 255, data->red, data->green, data->blue);
        colourOverride = TRUE;
    } else if (obj->behaviorId == 134) {
        sprSetIA2ColOverride(224, 255, 255, 16, 160, 64);
        colourOverride = TRUE;
    } else if (obj->behaviorId == 61) {
        switch (obj->unk88) {
            case 1:
                sprSetIA2ColOverride(255, 255, 255, 128, 0, 204);
                break;
            case 2:
                sprSetIA2ColOverride(255, 255, 255, 208, 0, 0);
                break;
            default:
                sprSetIA2ColOverride(255, 255, 255, 0, 40, 255);
                break;
        }
        colourOverride = TRUE;
    } else if (obj->behaviorId == 38 && (sprite->flags & 0x200)) {
        Behavior38Data *data = obj->data;
        sprSetIA2ColOverride(data->red1, data->green1, data->blue1, data->red2, data->green2, data->blue2);
        colourOverride = TRUE;
    } else if (obj->behaviorId == 57 && obj->entry != NULL && (((ColourCycleEntry *) obj->entry)->cycles & 0x80)) {
        unkResetColourCycle *colours;
        unkResetColourCycle *cycle1;
        unkResetColourCycle *cycle2;

        colours = levelGetColourCycling();
        if (obj->entry != NULL) {
            entry = (ColourCycleEntry *) obj->entry;
            cycle1 = &colours[entry->cycles & 7];
            cycle2 = &colours[(entry->cycles >> 3) & 7];
        } else {
            cycle1 = colours;
            cycle2 = colours;
        }
        sprSetIA2ColOverride(cycle1->unk8, cycle1->unk9, cycle1->unkA, cycle2->unk8, cycle2->unk9, cycle2->unkA);
        colourOverride = TRUE;
    } else if (obj->behaviorId == 58) {
        if (obj->objectID == 0x32B) {
            sprSetIA2ColOverride(255, 255, 0, 229, 0, 0);
        } else {
            sprSetIA2ColOverride(40, 255, 60, 5, 70, 11);
        }
        colourOverride = TRUE;
    } else {
        if (primSet || opacity < 255) {
            gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, intensity, intensity, intensity, opacity);
        } else {
            gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, 255);
        }
        if (envSet) {
            gDPSetEnvColor(D_800F2CC8_B17B8++, lighting->red, lighting->green, lighting->blue, lighting->alpha);
        } else {
            gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
        }
    }
    camDoSprite(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, (ObjectSegment1 *) obj, (Sprite *) sprite,
                flags, opacity);
    if (obj->behaviorId == 24) {
        SquaddieData *data = obj->data;
        SquaddieData *target = data->unk24->data.squaddie;

        if (target->unk2C == 0xE6) {
            WaterBossDrawSprites(obj, &D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, sprite, flags,
                                 (u8) opacity, 0);
        }
    }
    if (colourOverride) {
        sprClearIA2ColOverride();
    }
    if (primSet) {
        gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, 255);
    }
    if (envSet) {
        gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 0);
    }
}

/* Builds the matrix of a held weapon, and the position of its muzzle. */
s32 objMakeGunMtx(SetupObject *obj, ModelInstance_JFG *modInst, ObjectModel_JFG *model, s32 weapon, Matrix mtx, f32 *x,
                  f32 *y, f32 *z) {
    s32 i;
    s32 result;
    TickPlayer *player;
    SetupObject *gun;
    ModelInstance_JFG *gunModel;
    f32 *src;
    f32 *dst;

    result = FALSE;
    player = obj->data;
    if (obj->behaviorId == 1) {
        if (player->unk1FA && controlPlayerOpeningChest((Object *) obj, player) < 2) {
            weapon = 0;
        } else if (weapon >= 9 || player->unk53C > 0) {
            weapon = 8;
        }
    }
    if (obj->unk60 != NULL) {
        gun = obj->unk60->objects[0];
        if (gun != NULL) {
            i = 0;
            dst = (f32 *) mtx;
            src = &modInst->unk10[modInst->unkB][model->unk30[0].matrixIndex << 4];
            for (; i < 15; i++) {
                *dst = *src;
                dst++;
                src++;
            }
            mtx[0][3] = 0.0f;
            mtx[1][3] = 0.0f;
            mtx[2][3] = 0.0f;
            mtx[3][3] = 1.0f;
            if (obj->behaviorId == 51 && model->unk30 != NULL) {
                for (i = 0; D_800A0BD8_A17D8[i] != -1;) {
                    if (obj->objectID == D_800A0BD8_A17D8[i++]) {
                        mtx[3][0] = modInst->unk68->x;
                        mtx[3][1] = modInst->unk68->y;
                        mtx[3][2] = modInst->unk68->z;
                        break;
                    }
                }
            }
            gunModel = gun->models[weapon];
            if (gunModel != NULL && gunModel->unk68 != NULL) {
                mathMtxXFMF(mtx, gunModel->unk68->x, gunModel->unk68->y, gunModel->unk68->z, x, y, z);
                result = TRUE;
            }
        }
    }
    return result;
}

/* Draws the weapon held by a character. */
void objDrawHeldWeapon(SetupObject *obj, ModelInstance_JFG *modInst, ObjectModel_JFG *model, s32 weapon, Matrix mtx) {
    SetupObject *gun;
    ModelInstance_JFG *gunModel;
    Gfx *dList;
    u32 *texOffsets;
    DrawPlayer *player;

    if (!D_800A0A20_A1620) {
        player = obj->data;
        if (obj->behaviorId == 1) {
            if (player->unk1FA && controlPlayerOpeningChest((Object *) obj, player) < 2) {
                weapon = 0;
            } else if (weapon >= 9 || player->unk53C > 0) {
                weapon = 8;
            }
        }
        if (obj->unk60 != NULL) {
            gun = obj->unk60->objects[0];
            if (gun != NULL) {
                gunModel = gun->models[weapon];
                if (gunModel != NULL) {
                    if (gunModel->unkA) {
                        lightObject(gun, gunModel, obj->lighting, (f32 *) mtx);
                        if (gunModel->objModel->unk11) {
                            objAnimTextures((Object *) gun, gunModel->objModel, gunModel, gunModel->unkA);
                        }
                        gunModel->unkA = 0;
                    }
                    if (obj->opacity < 255) {
                        dList = gunModel->objModel->unk78;
                    } else {
                        dList = gunModel->objModel->unk74;
                    }
                    if (gunModel->objModel->unk11) {
                        texOffsets = (u32 *) gunModel->unk78[gunModel->unkB];
                    } else {
                        texOffsets = NullTextureOffsets;
                    }
                    camPushFloatModelMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, mtx);
                    gSPDmaOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(gunModel->unk10[gunModel->unkB]),
                                  OS_K0_TO_PHYSICAL(gunModel->unk4));
                    gSPLoadTextureOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(texOffsets), NUM_TEXTURE_OFFSETS);
                    gSPDisplayList(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(dList));
                    gSPDmaOffsets(D_800F2CC8_B17B8++, 0, 0);
                    camRestoreModelMtx(&D_800F2CC8_B17B8);
                    texDPInit(&D_800F2CC8_B17B8);
                }
            }
        }
    }
}

/* Draws a muzzle flash. */
void objDrawMuzzleFlash(Gfx **dList, Mtx **mtx, SetupObject *obj) {
    SetupObject *owner;
    MuzzleFlashData *data;
    DrawPlayer *player;
    Gfx *gfx;
    Mtx *matrices;
    f32 scales[3];
    u8 opacities[3];
    s32 i;
    s32 type;
    s32 numParts;
    s32 draw;
    MuzzleFlashPart *parts;
    CannonData *cannon;
    SetupObject *gun;
    ObjectTransform trans;
    Matrix rotation;
    SquaddieData *squaddie;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    f32 *joint;
    f32 scale;
    Matrix scaling;

    owner = (SetupObject *) obj->unk88;
    gfx = *dList;
    matrices = *mtx;
    data = obj->data;
    if (owner->behaviorId == 1) {
        if (owner->unk60 == NULL) {
            return;
        }
        player = owner->data;
        if ((player->character & 3) == 3) {
            return;
        }
        type = mainGetGameCharacter(player->playerIndex, player->character)->unk70;
        if (player->unk1FA) {
            type = 0;
        }
        gun = owner->unk60->objects[0];
        draw = player->muzzleFlash && gun != NULL &&
               (type == 2 || type == 0 || type == 4 || type == 7);
        if (draw) {
            camPushFloatModelMtx(&gfx, &matrices, player->gunMtx);
            trans.rotation.y_rotation = D_800A0C2C_A182C[player->character].y_rotation;
            trans.rotation.x_rotation = D_800A0C2C_A182C[player->character].x_rotation;
            trans.rotation.z_rotation = D_800A0C2C_A182C[player->character].z_rotation;
            trans.scale = 1.0f;
            trans.x_position = 0.0f;
            trans.y_position = 0.0f;
            trans.z_position = 0.0f;
            mathRpyXyzMtx(rotation, &trans);
            camPushMuzzleMtx(&gfx, &matrices, &player->muzzlePos, rotation);
        }
    } else if (owner->behaviorId == 51) {
        if (obj->startId) {
            animseqMuzzleFlash(&gfx, &matrices, owner);
            type = data->type;
            draw = TRUE;
            objFreeObject((Object *) obj);
        }
    } else if (owner->behaviorId == 24 || obj->startId) {
        if (owner->behaviorId == 24) {
            scale = 100.0f / ((SquadronView *) ((SquaddieData *) owner->data)->unk24->data.any)->scale;
        } else {
            scale = 1.0f;
        }
        modInst = owner->models[obj->modelIndex];
        model = modInst->objModel;
        draw = FALSE;
        if (data->point < model->unk2D && !modInst->unkA) {
            joint = &modInst->unk10[modInst->unkB][model->unk30[data->point].matrixIndex * 16];
            joint[3] = 0.0f;
            joint[7] = 0.0f;
            joint[11] = 0.0f;
            joint[15] = 1.0f;
            camPushFloatModelMtx(&gfx, &matrices, (f32(*)[4]) joint);
            trans.rotation.y_rotation = 0;
            trans.rotation.x_rotation = 0x4000;
            trans.rotation.z_rotation = 0;
            trans.x_position = 0.0f;
            trans.y_position = 0.0f;
            trans.z_position = 0.0f;
            mathRpyXyzMtx(rotation, &trans);
            mathScaleMtx(scaling, scale, scale, scale);
            mathMtxCatF(rotation, scaling, rotation);
            camPushMuzzleMtx(&gfx, &matrices, &modInst->unk68[data->point], rotation);
            type = data->type;
            draw = TRUE;
        }
        if (obj->startId) {
            objFreeObject((Object *) obj);
        }
    }
    if (draw) {
        for (i = 0; i < 3; i++) {
            opacities[i] = 255;
            scales[i] = 1.0f;
        }
        numParts = 0;
        switch (type) {
            case 2:
                numParts = 2;
                parts = D_800A0BEC_A17EC;
                break;
            case 0:
                numParts = 1;
                parts = D_800A0C0C_A180C;
                break;
            case 4:
                numParts = 1;
                parts = D_800A0C1C_A181C;
                cannon = player->cannon->data;
                scales[0] = cannon->unkA58 + cannon->unkA5C;
                opacities[0] = cannon->unkA81;
                break;
            case 7:
                numParts = 2;
                parts = D_800A0BEC_A17EC;
                break;
        }
        for (i = 0; i < numParts; i++) {
            camScaleModelMtx(&gfx, &matrices, parts[i].scale * scales[i]);
            gDPPipeSync(gfx++);
            gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, opacities[i]);
            texDPTextureX(&gfx, obj->models[parts[i].textureIndex], 22, 0);
            gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(parts[i].vertices), parts[i].numVertices, 0);
            gSPPolygonDMA(gfx++, OS_K0_TO_PHYSICAL(parts[i].triangles), parts[i].numTriangles, TRIN_ENABLE_TEXTURE);
        }
        camRestoreModelMtx(&gfx);
        *dList = gfx;
        *mtx = matrices;
    }
}

/* Draws the light cones of a player from back to front, then the weapon charge effect. */
void objDrawPlayerEffects(Gfx **dList, Mtx **mtx, SetupObject *obj) {
    s16 i;
    s16 j;
    s16 count;
    s16 temp;
    s16 order[8];
    u16 opacities[8];
    f32 *matrices[8];
    f32 depths[8];
    struct Cone *cone;
    struct Cone *cones[8];
    ModelInstance_JFG *modInst;
    DrawPlayer *player;
    Vec3f *point;

    player = obj->data;
    modInst = obj->models[0];
    for (i = 0, count = 0; i < 4; i++) {
        if (player->coneOpacity[i]) {
            cone = player->cones[i];
            if (cone != NULL) {
                point = &modInst->unk68[player->conePoints[i]];
                order[count] = count;
                depths[count] = camGetProjZ(point->x, point->y, point->z);
                cones[count] = cone;
                matrices[count] = &modInst->unk10[modInst->unkB][player->coneMatrices[i] * 16];
                opacities[count] = player->coneOpacity[i];
                count++;
            }
        }
    }
    if (count > 0) {
        for (i = count - 1; i > 0; i--) {
            for (j = 0; j < i; j++) {
                if (depths[order[j + 1]] < depths[order[j]]) {
                    temp = order[j];
                    order[j] = order[j + 1];
                    order[j + 1] = temp;
                }
            }
        }
        for (i = 0; i < count; i++) {
            gSPMatrix((*dList)++, OS_K0_TO_PHYSICAL(matrices[order[i]]), 0x81);
            fxDrawCone(dList, cones[order[i]], 6, opacities[order[i]]);
        }
        gSPSelectMatrixDKR((*dList)++, G_MTX_DKR_INDEX_0);
    }
    if (player->chargeEffect != NULL) {
        chargeEffectDraw(dList, mtx, player->chargeEffect, &D_800A0C2C_A182C[player->character], &player->muzzlePos,
                         player->gunMtx);
    }
}

void objSetFlashPartColour(u8 red, u8 green, u8 blue, u8 timer) {
    D_800A0C5C_A185C = red;
    D_800A0C60_A1860 = green;
    D_800A0C64_A1864 = blue;
    D_800A0C68_A1868 = timer;
}

void objClearFlashes(s32 enabled) {
    D_800A0C6C_A186C = enabled;
}

/* Sets the fog for one part of a model. Parts that were hit flash. */
void objSetModelPartFog(SetupObject *obj, s32 part) {
    s16 fogNear;
    s16 fogFar;
    s16 fogUnk;
    u8 fogRed;
    u8 fogGreen;
    u8 fogBlue;
    s8 fogUnk2;
    SquaddieData *squaddie;

    trackGetFog(0, &fogNear, &fogFar, &fogUnk, &fogRed, &fogGreen, &fogBlue, &fogUnk2);
    if (obj->behaviorId == 24) {
        squaddie = obj->data;
        if (squaddie->unkA4 & (1 << part)) {
            gDPSetFogColor(D_800F2CC8_B17B8++, D_800A0C5C_A185C, D_800A0C60_A1860, D_800A0C64_A1864, 255);
            gSPFogPosition(D_800F2CC8_B17B8++, 0, 100);
            if (D_800A0C6C_A186C) {
                squaddie->unkA4 &= ~(1 << part);
                if (D_800A0C68_A1868) {
                    D_800A0C68_A1868--;
                    if (!D_800A0C68_A1868) {
                        D_800A0C5C_A185C = 255;
                        D_800A0C60_A1860 = 50;
                        D_800A0C64_A1864 = 50;
                    }
                }
            }
        } else {
            gDPSetFogColor(D_800F2CC8_B17B8++, fogRed, fogGreen, fogBlue, 255);
            gSPFogPosition(D_800F2CC8_B17B8++, fogNear, fogFar);
        }
    } else if (obj->behaviorId == 130) {
        mantisSplitGfx(&D_800F2CC8_B17B8, obj, part);
    }
}

void objPrintModelObject(SetupObject *obj) {
    s32 pad0;
    DrawPlayer *player;
    void *data;
    ModelInstance_JFG *modInst;
    ModelInstance_JFG *lodModInst;
    ObjectModel_JFG *model;
    ObjectModel_JFG *lodModel;
    Gfx *dList;
    s32 i;
    MultiCharacter *character;
    s32 camNo;
    s32 pad3;
    s32 lod;
    s32 hasTexOffsets;

    camNo = camGetNo() & 3;
    if (obj->behaviorId == 1 && camNo != ((DrawPlayer *) obj->data)->playerIndex &&
        ((DrawPlayer *) obj->data)->unk10E > 0) {
        return;
    }
    modInst = obj->models[obj->modelIndex];
    if (modInst == NULL) {
        return;
    }
    model = modInst->objModel;
    hasTexOffsets = FALSE;
    if (obj->targetMode[camNo] == TARGET_MODE_COLOUR) {
        u8 *colour = obj->data;

        gDPSetFogColor(D_800F2CC8_B17B8++, colour[0], colour[1], colour[2], 255);
        gSPFogPosition(D_800F2CC8_B17B8++, 0, 100);
    } else if (obj->targetMode[camNo] != TARGET_MODE_NONE) {
        s32 pad4;
        s32 red;
        s32 green;
        f32 targetX;
        f32 targetY;
        f32 targetZ;
        f32 screenX;
        f32 screenY;
        s16 x;
        s16 y;
        s16 size;
        SquaddieData *squaddie;

        size = obj->targetTimer[camNo] * 2;
        squaddie = (obj->behaviorId == 24) ? obj->data : NULL;
        if (obj->targetSphere[camNo] != 255 && obj->targetSphere[camNo] >= obj->hit->numSpheres) {
            obj->targetSphere[camNo] = 255;
        }
        if (D_800A0C6C_A186C && obj->targetTimer[camNo] < 8) {
            obj->targetTimer[camNo]++;
        }
        if (obj->targetMode[camNo] != TARGET_MODE_HIDDEN) {
            if (squaddie != NULL && squadsIsTribal(((SquadronView *) squaddie->unk24->data.any)->objectId)) {
                red = 255;
                green = 50;
            } else {
                red = 50;
                green = 255;
            }
            if ((obj->targetTimer[camNo] & 1) && obj->behaviorId != 108 && obj->behaviorId != 130) {
                gDPSetFogColor(D_800F2CC8_B17B8++, red, green, 50, 255);
                gSPFogPosition(D_800F2CC8_B17B8++, 0, 100);
            }
            if (obj->targetMode[camNo] != TARGET_MODE_FLASH && (squaddie == NULL || squaddie->unkA6 > 0)) {
                if (obj->targetSphere[camNo] == 255) {
                    targetX = obj->hit->unkC.x;
                    targetY = obj->hit->unkC.y;
                    targetZ = obj->hit->unkC.z;
                } else {
                    targetX = obj->hit->spheres[obj->targetSphere[camNo]].unkC.x;
                    targetY = obj->hit->spheres[obj->targetSphere[camNo]].unkC.y;
                    targetZ = obj->hit->spheres[obj->targetSphere[camNo]].unkC.z;
                }
                if (camProjectPoint(targetX, targetY, targetZ, &screenX, &screenY, TRUE)) {
                    s32 width;
                    s32 height;
                    s32 colour;

                    colour = 0;
                    if (red == 255) {
                        colour = 16;
                    }
                    viGetCurrentSize(&width, &height);
                    x = screenX;
                    y = screenY;
                    switch (obj->targetMode[camNo]) {
                        case TARGET_MODE_OCTAGON: {
                            s16 radius;
                            s16 offset;

                            radius = obj->targetTimer[camNo] * 2;
                            offset = radius * 0.41421356f;
                            fxDrawLine(x - offset, y - radius, x + offset, y - radius, colour);
                            fxDrawLine(x - offset, y + radius, x + offset, y + radius, colour);
                            fxDrawLine(x - radius, y - offset, x - radius, y + offset, colour);
                            fxDrawLine(x + radius, y - offset, x + radius, y + offset, colour);
                            colour = (colour & 0xFFF0) | 2;
                            fxDrawLine(x - radius, y + offset, x - offset, y + radius, colour);
                            fxDrawLine(x - radius, y - offset, x - offset, y - radius, colour);
                            fxDrawLine(x + radius, y + offset, x + offset, y + radius, colour);
                            fxDrawLine(x + radius, y - offset, x + offset, y - radius, colour);
                            break;
                        }
                        case TARGET_MODE_CROSSHAIR:
                            fxDrawLine(0, y, x - size, y, colour);
                            fxDrawLine(x + size, y, width - 1, y, colour);
                            fxDrawLine(x, 0, x, y - size, colour);
                            fxDrawLine(x, y + size, x, height - 1, colour);
                            /* fallthrough */
                        case TARGET_MODE_BOX:
                            fxDrawLine(x - size, y - size, x + size, y - size, colour);
                            fxDrawLine(x - size, y + size, x + size, y + size, colour);
                            fxDrawLine(x - size, y - size, x - size, y + size, colour);
                            fxDrawLine(x + size, y - size, x + size, y + size, colour);
                            break;
                    }
                }
            }
        }
    }
    lod = D_800A0A20_A1620;
    if (lod == 0 && obj->header->lodDistance > 0.0f) {
        if (obj->header->lodDistance <
            -camGetProjZ(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position)) {
            lod++;
        }
    }
    if (obj->modelIndex + lod >= obj->header->numModels) {
        lod = 0;
    }
    lodModInst = obj->models[obj->modelIndex + lod];
    lodModel = lodModInst->objModel;
    if (obj->behaviorId == 1) {
        player = obj->data;
        objDoPlayerTumble((Object *) obj);
    } else {
        player = NULL;
    }
    obj->vertices = modInst->unk4;
    if (model->unk4E) {
        if (modInst->unkA) {
            modGenAnimMatrices(modInst, model, (Object *) obj, D_800F2E98_B1988, 0.0f);
            lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
        }
    } else if (modInst->unkA) {
        if (model->unk11) {
            modInst->unkB ^= 1;
        }
        lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
    }
    if (lodModInst != modInst && lodModInst->unkA) {
        lightObject(obj, lodModInst, obj->lighting, modInst->unk10[modInst->unkB]);
        lodModInst->unkA = 0;
    }
    if (model->unk11) {
        if (modInst->unkA) {
            objAnimTextures((Object *) obj, model, modInst, modInst->unkA);
        }
        hasTexOffsets = TRUE;
    }
    modInst->unkA = 0;
    if (player != NULL) {
        objUndoPlayerTumble((Object *) obj);
    }
    if (obj->opacity == 255) {
        dList = lodModel->unk74;
    } else {
        dList = lodModel->unk78;
    }
    if (obj->behaviorId == 7) {
        i = ((DoorDrawData *) obj->data)->intensity;
        gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, i, i, i, obj->opacity);
    } else {
        gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, obj->opacity);
    }
    if (!model->unk4E) {
        if (obj->behaviorId == 153) {
            ShirukenPushMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
        } else if (obj->behaviorId == 138) {
            mizarHandBitPushMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
        } else if (obj->behaviorId == 166) {
            minePushMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
        } else {
            camPushModelMtx(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &obj->trans, D_800F2E98_B1988, 0.0f);
        }
    }
    gSPDmaOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(modInst->unk10[modInst->unkB]),
                  OS_K0_TO_PHYSICAL(lodModInst->unk4));
    if (hasTexOffsets) {
        if (lod) {
            gSPLoadTextureOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
        } else {
            gSPLoadTextureOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(modInst->unk78[modInst->unkB]),
                                  NUM_TEXTURE_OFFSETS);
        }
    }
    if (model->unk7C) {
        for (i = 0; i < model->unk7C + 1; i++) {
            objSetModelPartFog(obj, i);
            if (hasTexOffsets) {
                gSPLoadTextureOffsets(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
            }
            gSPDisplayList(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(model->unk84[i]));
        }
    } else {
        gSPDisplayList(D_800F2CC8_B17B8++, OS_K0_TO_PHYSICAL(dList));
    }
    gSPDmaOffsets(D_800F2CC8_B17B8++, 0, 0);
    camRestoreModelMtx(&D_800F2CC8_B17B8);
    texDPInit(&D_800F2CC8_B17B8);
    if (obj->behaviorId == 1) {
        character = mainGetGameCharacter(player->playerIndex, player->character);
        objDrawHeldWeapon(obj, modInst, model, character->unk70, player->gunMtx);
    } else if (obj->behaviorId == 51) {
        if (obj->unk60 != NULL) {
            data = obj->data;
            objDrawHeldWeapon(obj, modInst, model, obj->startId, data);
        }
    }
    if (obj->targetMode[camNo] || model->unk7C) {
        s16 fogNear;
        s16 fogFar;
        s16 fogUnk;
        u8 fogRed;
        u8 fogGreen;
        u8 fogBlue;
        s8 fogUnk2;

        trackGetFog(camGetNo(), &fogNear, &fogFar, &fogUnk, &fogRed, &fogGreen, &fogBlue, &fogUnk2);
        gDPSetFogColor(D_800F2CC8_B17B8++, fogRed, fogGreen, fogBlue, 255);
        gSPFogPosition(D_800F2CC8_B17B8++, fogNear, fogFar);
    }
    gDPSetPrimColor(D_800F2CC8_B17B8++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800F2CC8_B17B8++, 255, 255, 255, 255);
    D_800A0A20_A1620 = FALSE;
}

void objPrintObject(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj) {
    if (obj->segment.trans.flags & 0xC00) {
        return;
    }
    D_800F2CC8_B17B8 = *dList;
    D_800F2CCC_B17BC = *mtx;
    D_800F2CD0_B17C0 = *vtx;
    objPrintObjectByType((SetupObject *) obj);
    *dList = D_800F2CC8_B17B8;
    *mtx = D_800F2CCC_B17BC;
    *vtx = D_800F2CD0_B17C0;
}

void objDoPlayerTumble(Object *this) {
    UNUSED s32 pad;
    Object_Racer *racer;
    f32 cosZ;
    f32 tilt;
    f32 offset;

    if (this->behaviorId == 1) {
        racer = this->racer;
        this->segment.trans.rotation.y_rotation += racer->y_rotation_offset;
        this->segment.trans.rotation.x_rotation += racer->x_rotation_offset;
        this->segment.trans.rotation.z_rotation += racer->z_rotation_offset;
        cosZ = Cosf(racer->z_rotation_offset);
        tilt = Cosf(racer->x_rotation_offset - racer->unk146) * cosZ;
        offset = (tilt < 0.0f) ? 0 : tilt * tilt;
        offset = (1.0f - offset) * 24.0f + racer->unk64;
        this->segment.trans.y_position += offset;
        D_800F2F60_F3B60 = offset;
    }
}

void objUndoPlayerTumble(Object *obj) {
    if (obj->behaviorId == 1) {
        Object_Racer *racer = obj->racer;
        obj->segment.trans.rotation.x -= racer->y_rotation_offset;
        obj->segment.trans.rotation.y -= racer->x_rotation_offset;
        obj->segment.trans.rotation.z -= racer->z_rotation_offset;
        obj->segment.trans.y_position -= D_800F2F60_F3B60;
    }
}

/* Selects the vertical scale used to draw an object. */
void objSelectDrawYScale(SetupObject *obj) {
    f32 scale;
    DrawPlayer *player;

    scale = 1.0f;
    if (obj->behaviorId == 1) {
        player = obj->data;
        scale = player->squash;
        player->unk197 = 30;
    }
    D_800F2E98_B1988 = scale;
}

/* Draws an object with the function for its behavior or model type. */
void objPrintObjectByType(SetupObject *obj) {
    f32 y;

    objSelectDrawYScale(obj);
    if (obj->behaviorId == 114) {
        windowDrawBeams(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
    } else if (obj->behaviorId == 78) {
        glassDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, obj);
    } else if (obj->behaviorId == 129) {
        blastdoorDraw(&D_800F2CC8_B17B8, &D_800F2CCC_B17BC, &D_800F2CD0_B17C0, obj);
    } else if (obj->behaviorId == 7) {
        objDrawDoor(obj);
    } else if (obj->behaviorId == 122) {
        y = obj->trans.y_position;
        obj->trans.y_position += 40.0f;
        objPrintModelObject(obj);
        obj->trans.y_position = y;
    } else {
        switch (obj->header->modelType) {
            case 0:
                objPrintModelObject(obj);
                break;
            case 1:
                objPrintSpriteObject(obj);
                break;
            case 4:
                objPrintCustomObject(obj);
                break;
        }
    }
}

/* Scrolls one texture of an object's models. */
void objScrollTexture(SetupObject *obj, s32 updateRate) {
    s32 firstModel;
    s32 lastModel;
    s32 textureIndex;
    s32 i;
    s32 j;
    s32 k;
    s16 speedU;
    s16 speedV;
    s16 width;
    s16 height;
    s16 mask;
    s16 u1;
    s16 u2;
    s16 v1;
    s16 v2;
    ObjDef *header;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    TextureHeader *texture;
    Triangle *tri;

    header = obj->header;
    speedU = header->scrollSpeedU * updateRate;
    speedV = header->scrollSpeedV * updateRate;
    firstModel = header->scrollModel;
    textureIndex = header->scrollTexture;
    if (firstModel == 255 || firstModel < header->numModels) {
        if (firstModel == 255) {
            firstModel = 0;
            lastModel = header->numModels;
        } else {
            lastModel = firstModel + 1;
        }
        for (i = firstModel; i < lastModel; i++) {
            modInst = obj->models[i];
            model = modInst->objModel;
            if (textureIndex < model->numberOfTextures) {
                texture = model->textures[textureIndex].texture;
                width = texture->width << 5;
                height = texture->height << 5;
                for (j = 0; j < model->numberOfBatches; j++) {
                    if (textureIndex == model->batches[j].textureIndex) {
                        for (k = model->batches[j].facesOffset; k < model->batches[j + 1].facesOffset; k++) {
                            tri = &model->unk20[k];
                            if (speedU) {
                                u1 = tri->uv1.u - tri->uv0.u;
                                u2 = tri->uv2.u - tri->uv0.u;
                                mask = width - 1;
                                tri->uv0.u = (tri->uv0.u + speedU) & mask;
                                tri->uv1.u = tri->uv0.u + u1;
                                tri->uv2.u = tri->uv0.u + u2;
                            }
                            if (speedV) {
                                v1 = tri->uv1.v - tri->uv0.v;
                                v2 = tri->uv2.v - tri->uv0.v;
                                mask = height - 1;
                                tri->uv0.v = (tri->uv0.v + speedV) & mask;
                                tri->uv1.v = tri->uv0.v + v1;
                                tri->uv2.v = tri->uv0.v + v2;
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Moves the objects with flag 1 to the front of the active list. Returns the index of the first one without it. */
s32 objPartInv(s32 *count) {
    s32 first;
    s32 last;
    s32 low;
    s32 high;
    s32 stop;
    Object *temp;

    *count = ObjListCount;
    if (D_800F2CC2_F38C2) {
        return D_800F2CC2_F38C2;
    }
    low = D_800F2CAC_F38AC;
    high = ObjListCount - 1;
    first = low;
    last = high;
    while (high >= low) {
        for (stop = FALSE; low <= last && !stop;) {
            if (((SetupObject *) ObjList[low])->header->flags & 1) {
                low++;
            } else {
                stop = -1;
            }
        }
        for (stop = FALSE; high >= first && !stop;) {
            if (!(((SetupObject *) ObjList[high])->header->flags & 1)) {
                high--;
            } else {
                stop = -1;
            }
        }
        if (low < high) {
            temp = ObjList[low];
            ObjList[low] = ObjList[high];
            ObjList[high] = temp;
            low++;
            high--;
        }
    }
    D_800F2CC2_F38C2 = low;
    return low;
}

/* Sorts part of the object list by the distance to the camera, far objects first. */
void objZsortGroup(s32 first, s32 last) {
    s32 count;
    s32 i;
    s32 sorted;
    SetupObject *next;
    SetupObject *obj;
    SetupObject **list;

    count = last - first;
    if (count <= 0) {
        return;
    }
    list = (SetupObject **) &ObjList[first];
    for (i = last - first + 1; i != 0; i--) {
        obj = *list++;
        if (obj != NULL) {
            obj->cameraDistance = -camGetProjZ(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
        }
    }
    do {
        list = (SetupObject **) &ObjList[first];
        obj = *list;
        i = count--;
        sorted = TRUE;
        do {
            next = list[1];
            if (next->cameraDistance < obj->cameraDistance) {
                list[0] = next;
                list[1] = obj;
                sorted = FALSE;
            } else {
                obj = next;
            }
            list++;
        } while (--i);
    } while (!sorted && count != 0);
}

Object **objGetPlayerlist(s32 *count) {
    *count = D_800F2D10_F3910;
    return playerlist;
}

void objAddAnimPlayer(Object *obj) {
    animplayerlist[D_800F2D1C_F391C] = obj;
    D_800F2D1C_F391C++;
}

Object **objGetAnimPlayerlist(s32 *count) {
    *count = D_800F2D1C_F391C;
    return animplayerlist;
}

Object *objGetPlayerNo(s32 playerNo) {
    if (D_800F2D10_F3910 == 0) {
        return NULL;
    }
    if (playerNo < 0 || playerNo >= D_800F2D10_F3910) {
        return NULL;
    }
    return playerlist[playerNo];
}

void setObjectViewNormal(f32 x, f32 y, f32 z) {
    f32 vecLength = sqrtf((x * x) + (y * y) + (z * z));
    f32 normalizedLength;
    if (vecLength != 0.0f) {
        normalizedLength = -8192.0f / vecLength;
        x *= normalizedLength;
        y *= normalizedLength;
        z *= normalizedLength;
    }
    gEnvmapPos.x = x;
    gEnvmapPos.y = y;
    gEnvmapPos.z = z;
}

/**
 * Returns a pointer to the asset in the misc. section. If index is out of range, then this
 * function just returns the pointer to Ftables.
 */
s32 *objGetTable(s32 index) {
    if (index < 0 || index >= Fmax) {
        return Ftables;
    }
    return (s32 *) &Ftables[Findex[index]];
}

void objSetAnimGroup(s32 group) {
    D_800F2CC0_F38C0 = group;
}

/* Reserves the behavior data of a new object, and returns its size. */
s32 objReserveBehaviorData(SetupObject *obj, void *addr) {
    s32 size;
    s32 skip;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ExplosionSizeEntry *explosion;

    obj->data = addr;
    size = 0;
    switch (obj->header->behaviorId) {
        case 2:
            size = 0xb4;
            break;
        case 1:
            size = 0x5f0;
            break;
        case 7:
            size = 0x4c;
            break;
        case 67:
            size = 0x10;
            break;
        case 60:
            size = 0x1;
            break;
        case 8:
            size = 0x18;
            break;
        case 34:
            size = 0xc;
            break;
        case 45:
            size = 0x10;
            break;
        case 148:
            size = 0x14;
            break;
        case 35:
            size = 0xc;
            break;
        case 55:
            // One entry for each of these in the model
            modInst = obj->models[obj->modelIndex];
            model = modInst->objModel;
            size = model->unk2D * 0x28 + 0x30;
            break;
        case 22:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0x118;
            break;
        case 20:
            size = 0x4c;
            break;
        case 77:
            size = 0x10;
            break;
        case 18:
            size = 0x50;
            break;
        case 162:
            if ((s32) addr & 7) {
                size = 8 - ((s32) addr & 7);
            }
            obj->data = (u8 *) addr + size;
            size += 0x88;
            break;
        case 152:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0xa88;
            break;
        case 63:
            size = 0x2;
            break;
        case 69:
            size = 0x4;
            break;
        case 158:
            size = 0x3c;
            break;
        case 159:
            size = 0x18;
            break;
        case 160:
            size = 0x18;
            break;
        case 155:
            size = 0x10;
            break;
        case 161:
            size = 0x10;
            break;
        case 153:
            size = 0x88;
            break;
        case 135:
            size = 0x4;
            break;
        case 154:
            size = 0x34;
            break;
        case 157:
            size = 0x98;
            break;
        case 156:
            size = 0x8;
            break;
        case 23:
            size = 0x94;
            break;
        case 24:
            size = 0xcc;
            break;
        case 44:
            size = 0x4;
            break;
        case 149:
            size = 0xc;
            break;
        case 27:
            size = 0x12;
            break;
        case 56:
            size = 0x10;
            break;
        case 40:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0x1dc;
            break;
        case 41:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0x700;
            break;
        case 39:
            explosion = (ExplosionSizeEntry *) obj->entry;
            size = explosion->unk31 + explosion->unk32 * 2 + 0x30;
            break;
        case 38:
            size = 0x34;
            break;
        case 19:
            size = 0x30;
            break;
        case 147:
            size = 0x10;
            break;
        case 51:
            size = 0x60;
            break;
        case 68:
            size = 0xd0;
            break;
        case 36:
            size = 0x2c;
            break;
        case 37:
            size = 0x24;
            break;
        case 64:
            size = 0x20;
            break;
        case 70:
            size = 0x58;
            break;
        case 71:
            size = 0x8;
            break;
        case 72:
            size = 0x14;
            break;
        case 73:
            size = 0x10;
            break;
        case 75:
            size = 0x10;
            break;
        case 76:
            size = 0x20;
            break;
        case 78:
            if ((s32) addr & 7) {
                size = 8 - ((s32) addr & 7);
            }
            obj->data = (u8 *) addr + size;
            size += 0x60;
            break;
        case 66:
            size = 0xa;
            break;
        case 141:
            size = 0x10;
            break;
        case 82:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0x508;
            break;
        case 88:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0xfcc;
            break;
        case 163:
            size = 0x1c;
            break;
        case 166:
        case 167:
            size = 0xb0;
            break;
        case 89:
            size = 0x20;
            break;
        case 90:
            size = 0x38;
            break;
        case 61:
            size = 0x18;
            break;
        case 92:
            size = 0x1c;
            break;
        case 91:
            size = 0x20;
            break;
        case 93:
            size = 0x20;
            break;
        case 94:
            size = 0xc;
            break;
        case 95:
        case 150:
            size = 0xc0;
            break;
        case 98:
            size = 0x24;
            break;
        case 104:
            size = 0x18;
            break;
        case 100:
            size = 0x18;
            break;
        case 105:
            size = 0x10;
            break;
        case 84:
        case 168:
            size = 0x10;
            break;
        case 108:
            size = 0xcc;
            break;
        case 111:
            size = 0xe;
            break;
        case 151:
            size = 0x78;
            break;
        case 113:
            size = 0x4;
            break;
        case 114:
            size = 0xc;
            break;
        case 118:
            size = 0x20;
            break;
        case 119:
        case 120:
            size = 0x8;
            break;
        case 121:
            size = 0x40;
            break;
        case 123:
            size = 0x8;
            break;
        case 124:
            size = 0x20;
            break;
        case 125:
            size = 0x20;
            break;
        case 83:
            size = 0x14;
            break;
        case 127:
            size = 0x8;
            break;
        case 128:
            size = 0x10;
            break;
        case 129:
            size = 0x18;
            break;
        case 99:
            size = 0x4;
            break;
        case 130:
            size = 0xb0;
            break;
        case 169:
            size = 0x24;
            break;
        case 170:
            size = 0x8;
            break;
        case 172:
            size = 0x8;
            break;
        case 171:
            size = 0x18;
            break;
        case 137:
            size = 0x10;
            break;
        case 138:
            size = 0x14;
            break;
        case 173:
            size = 0x8;
            break;
        case 139:
            size = 0x1c;
            break;
        case 174:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0x6e8;
            break;
        case 142:
            size = 0x4;
            break;
        case 132:
            size = 0x30;
            break;
        case 133:
            size = 0x50;
            break;
        case 136:
            size = 0x158;
            break;
        case 143:
            size = 0x30;
            break;
        case 145:
            size = 0x20;
            break;
        case 146:
            skip = 16 - ((s32) addr & 0xF);
            obj->data = (u8 *) addr + skip;
            size = skip + 0x6c0;
            break;
        case 58:
            size = 0x6;
            break;
        default:
            obj->data = NULL;
            break;
    }
    return (size & ~3) + 4;
}

void objSetup(SetupObject *obj, void *entry, s32 arg2) {
    obj->behaviorId = obj->header->behaviorId;
    switch (obj->behaviorId) {
        case 2:
            sidekickInit(obj, entry);
            break;
        case 1:
            controlPlayerInit(obj, entry);
            break;
        case 3:
        case 4:
        case 5:
            treeInit(obj, entry);
            break;
        case 20:
            fishInit(obj, entry, arg2);
            break;
        case 77:
            fishfoodInit(obj, entry);
            break;
        case 34:
            animInit(obj, entry, arg2);
            break;
        case 8:
            exitInit(obj, entry);
            break;
        case 45:
            audioPointInit(obj, entry);
            break;
        case 148:
            audioLineInit(obj, entry);
            break;
        case 17:
            staticcamInit(obj, entry);
            break;
        case 6:
            setupInit(obj, entry);
            break;
        case 7:
            doorInit(obj, entry);
            break;
        case 67:
            doorSwitchInit(obj, entry);
            break;
        case 60:
            keyInit(obj, entry);
            break;
        case 9:
            fogInit(obj, entry);
            break;
        case 10:
            skyInit(obj, entry);
            break;
        case 57:
        case 62:
            spranimInit(obj, entry);
            break;
        case 58:
            sprasjiInit(obj, entry);
            break;
        case 35:
            texscrollInit(obj, entry, arg2);
            break;
        case 30:
            rgbalightInit(obj, entry, arg2);
            break;
        case 16:
            buoyInit(obj, entry, arg2);
            break;
        case 11:
            weatherInit(obj, entry);
            break;
        case 12:
            lensflareInit(obj, entry);
            break;
        case 13:
            flareswitchInit(obj, entry, arg2);
            break;
        case 14:
            waveswellInit(obj, entry, arg2);
            break;
        case 22:
            butterflyInit(obj, entry, arg2);
            break;
        case 48:
        case 49:
            hitanimInit(obj, entry);
            break;
        case 54:
            hitstaticInit(obj, entry);
            break;
        case 55:
            hitBridgeInit(obj, entry);
            break;
        case 32:
            bubblerInit(obj, entry);
            break;
        case 21:
            frogInit(obj, entry);
            break;
        case 18:
            splinecamnodeInit(obj, entry, arg2);
            break;
        case 39:
            explosionInit(obj, entry);
            break;
        case 162:
            laserboltInit(obj, entry);
            break;
        case 63:
            muzzleFlashInit(obj, entry);
            break;
        case 152:
            shrinkbeamInit(obj, entry);
            break;
        case 69:
            trackbeamInit(obj, entry);
            break;
        case 158:
            missileInit(obj, entry);
            break;
        case 159:
            CyborgMissileInit(obj, entry);
            break;
        case 160:
            TwinkleInit(obj, entry);
            break;
        case 155:
            grenadeInit(obj, entry);
            break;
        case 161:
            zombieFlobInit(obj, entry);
            break;
        case 153:
            ShirukenInit(obj, entry);
            break;
        case 135:
            MaggotBombInit(obj, entry);
            break;
        case 154:
            FlowerBoltInit(obj, entry);
            break;
        case 157:
            LaserBeamInit(obj, entry);
            break;
        case 156:
            SpiderSpitInit(obj, entry);
            break;
        case 23:
            SquadronInit(obj, entry);
            break;
        case 24:
            SquaddieInit(obj, entry);
            break;
        case 149:
            AIPointInit(obj, entry);
            break;
        case 27:
            AIJunctionInit(obj, entry);
            break;
        case 56:
            spinlightInit(obj, entry);
            break;
        case 40:
            shockwaveInit(obj, entry);
            break;
        case 41:
            FatBobShockWaveInit(obj, entry);
            break;
        case 38:
            expspriteInit(obj, entry);
            break;
        case 19:
            overrideCInit(obj, entry, arg2);
            break;
        case 43:
            weaponPickupInit(obj, entry);
            break;
        case 61:
            healthPickupInit(obj, entry, arg2);
            break;
        case 66:
            ammoPickupInit(obj, entry);
            break;
        case 65:
            lightAdjustGlowingLight(obj);
            break;
        case 68:
            beamInit(obj, entry, arg2);
            break;
        case 36:
            shardClusterInit(obj, entry);
            break;
        case 37:
            electrocutionInit(obj, entry);
            break;
        case 64:
            severedLimbInit(obj, entry);
            break;
        case 70:
            menuCamInit(obj, entry);
            break;
        case 71:
            menuCamFocusInit(obj, entry);
            break;
        case 73:
            dropletInit(obj, entry);
            break;
        case 74:
            splashInit(obj, entry);
            break;
        case 75:
            waterbubbleInit(obj, entry);
            break;
        case 76:
            refuelInit(obj, entry);
            break;
        case 78:
            glassInit(obj, entry);
            break;
        case 80:
            invisibilityInit(obj, entry);
            break;
        case 81:
            invincibilityInit(obj, entry);
            break;
        case 82:
            invincibilityShieldInit(obj, entry);
            break;
        case 88:
            teleportEffectInit(obj, entry);
            break;
        case 83:
            fireExplosionInit(obj, entry);
            break;
        case 85:
            smokingfireInit(obj, entry);
            break;
        case 86:
            fireringInit(obj, entry);
            break;
        case 163:
            twisterInit(obj, entry);
            break;
        case 87:
            grubInit(obj, entry);
            break;
        case 166:
        case 167:
            mineInit(obj, entry);
            break;
        case 84:
        case 168:
            hitfragmentInit(obj, entry);
            break;
        case 89:
            flareInit(obj, entry);
            break;
        case 51:
            animplayerInit(obj, entry);
            break;
        case 147:
            animdroidInit(obj, entry);
            break;
        case 90:
            mrhintsInit(obj, entry);
            break;
        case 92:
            multiCharArmInit(obj, entry);
            break;
        case 91:
            damagecrateInit(obj, entry, arg2);
            break;
        case 93:
            sidekickpadInit(obj, entry);
            break;
        case 141:
            totemPoleInit(obj, entry);
            break;
        case 94:
            floatingInit(obj, entry);
            break;
        case 59:
            collectableInit(obj, entry);
            break;
        case 95:
        case 150:
            animshipInit(obj, entry);
            break;
        case 164:
            mainclusterInit(obj, entry);
            break;
        case 165:
            smallclusterInit(obj, entry);
            break;
        case 96:
            animswitchInit(obj, entry);
            break;
        case 98:
            chestInit(obj, entry);
            break;
        case 100:
            cutcameraInit(obj, entry);
            break;
        case 99:
            fireflyInit(obj, entry);
            break;
        case 102:
            robottargetInit(obj, entry);
            break;
        case 103:
            robotcollectableInit(obj, entry);
            break;
        case 104:
            robotcheckInit(obj, entry);
            break;
        case 105:
            dopplerPointInit(obj, entry);
            break;
        case 107:
            mizarAISetup(obj, entry);
            break;
        case 106:
            mizarSetup(obj, entry);
            break;
        case 151:
            rockstormInit(obj, entry);
            break;
        case 110:
            flyingdebrisInit(obj, entry);
            break;
        case 111:
            targetswitchInit(obj, entry);
            break;
        case 112:
            markerboxInit(obj, entry, arg2);
            break;
        case 113:
            craterInit(obj, entry);
            break;
        case 114:
            windowfxInit(obj, entry, arg2);
            break;
        case 116:
            flagtargetInit(obj, entry);
            break;
        case 117:
            flagtriggerInit(obj, entry);
            break;
        case 118:
            genericplayerInit(obj, entry);
            break;
        case 119:
            multitargetInit(obj, entry);
            break;
        case 120:
            multiptargetInit(obj, entry, arg2);
            break;
        case 121:
            racecheckInit(obj, entry);
            break;
        case 122:
            racepickupInit(obj, entry);
            break;
        case 123:
            raceobstacleInit(obj, entry);
            break;
        case 124:
            transformerInit(obj, entry);
            break;
        case 125:
            terminalInit(obj, entry);
            break;
        case 127:
            lightShowInit(obj, entry);
            break;
        case 128:
            nightvisionpadInit(obj, entry);
            break;
        case 129:
            blastdoorInit(obj, entry);
            break;
        case 130:
            mantisInit(obj, entry);
            break;
        case 169:
            mantismissileInit(obj, entry);
            break;
        case 170:
            mantisboltInit(obj, entry);
            break;
        case 172:
            mantisrockInit(obj, entry);
            break;
        case 171:
            mizarFireBallInit(obj, entry);
            break;
        case 137:
            mizarWingBitInit(obj, entry);
            break;
        case 138:
            mizarHandBitInit(obj, entry);
            break;
        case 173:
            mizarEyeBeamInit(obj, entry);
            break;
        case 139:
            mizarImpactInit(obj, entry);
            break;
        case 174:
            mizarElectroInit(obj, entry);
            break;
        case 142:
            mizarMonolithInit(obj, entry);
            break;
        case 132:
            spotlightInit(obj, entry);
            break;
        case 133:
            hoovertankInit(obj, entry);
            break;
        case 134:
            hoovergemInit(obj, entry);
            break;
        case 136:
            regionidInit(obj, entry);
            break;
        case 143:
            arcadeInit(obj, entry);
            break;
        case 145:
            fireworkInit(obj, entry);
            break;
        case 146:
            mizarDeathInit(obj, entry);
            break;
    }
    if (obj->phit != NULL) {
        hitModelInit(obj);
    }
}

/* Returns the setup flags of a behavior. The low three bits are the model flags. */
s32 objGetBehaviorSetupFlags(s32 behaviorId) {
    s32 flags;

    flags = 0;
    switch (behaviorId) {
        case 1:
        case 2:
            flags = 0xf01;
            break;
        case 5:
            flags = 0x301;
            break;
        case 4:
            flags = 0xb01;
            break;
        case 111:
            flags = 0x1800;
            break;
        case 67:
            flags = 0x1800;
            break;
        case 7:
            flags = 0x1805;
            break;
        case 48:
            flags = 0x1b01;
            break;
        case 49:
            flags = 0x1a00;
            break;
        case 54:
            flags = 0x1901;
            break;
        case 55:
            flags = 0x3806;
            break;
        case 46:
        case 51:
        case 95:
        case 147:
            flags = 0x301;
            break;
        case 150:
            flags = 0x1b01;
            break;
        case 47:
            flags = 0x200;
            break;
        case 16:
            flags = 0x800;
            break;
        case 17:
        case 18:
        case 22:
        case 60:
            flags = 0x200;
            break;
        case 21:
            flags = 0x301;
            break;
        case 44:
        case 152:
        case 157:
        case 158:
        case 159:
        case 160:
        case 162:
        case 163:
            flags = 0x800;
            break;
        case 161:
            flags = 0xb01;
            break;
        case 135:
        case 153:
        case 154:
        case 155:
        case 156:
            flags = 0xa00;
            break;
        case 24:
            flags = 0xb01;
            break;
        case 27:
            flags = 0x200;
            break;
        case 149:
            flags = 0x200;
            break;
        case 56:
            flags = 0x800;
            break;
        case 61:
            flags = 0xa00;
            break;
        case 43:
        case 64:
        case 66:
        case 80:
        case 81:
            flags = 0x200;
            break;
        case 78:
            flags = 0x1800;
            break;
        case 87:
            flags = 0x901;
            break;
        case 89:
            flags = 0x101;
            break;
        case 166:
            flags = 0x901;
            break;
        case 167:
            flags = 0x901;
            break;
        case 84:
            flags = 0x101;
            break;
        case 168:
            flags = 0x901;
            break;
        case 90:
            flags = 0xb01;
            break;
        case 91:
            flags = 0x1b01;
            break;
        case 93:
            flags = 0x1800;
            break;
        case 94:
            flags = 0x301;
            break;
        case 59:
            flags = 0x301;
            break;
        case 164:
            flags = 0xb01;
            break;
        case 165:
            flags = 0xb01;
            break;
        case 96:
            flags = 0x901;
            break;
        case 98:
            flags = 0x1800;
            break;
        case 102:
            flags = 0x1a00;
            break;
        case 103:
            flags = 0x301;
            break;
        case 108:
            flags = 0xb01;
            break;
        case 151:
            flags = 0x800;
            break;
        case 109:
            flags = 0x301;
            break;
        case 110:
            flags = 0x301;
            break;
        case 113:
            flags = 0x200;
            break;
        case 115:
            flags = 0x101;
            break;
        case 116:
            flags = 0x1a00;
            break;
        case 119:
            flags = 0x901;
            break;
        case 120:
        case 141:
            flags = 0x1901;
            break;
        case 122:
            flags = 0x101;
            break;
        case 123:
            flags = 0x301;
            break;
        case 125:
            flags = 0x1901;
            break;
        case 126:
            flags = 0x101;
            break;
        case 76:
            flags = 0x1901;
            break;
        case 124:
            flags = 0x1901;
            break;
        case 128:
            flags = 0x1901;
            break;
        case 129:
            flags = 0x1800;
            break;
        case 130:
            flags = 0xb01;
            break;
        case 169:
            flags = 0x101;
            break;
        case 170:
        case 172:
            flags = 0x901;
            break;
        case 171:
            flags = 0x800;
            break;
        case 137:
            flags = 0x101;
            break;
        case 138:
            flags = 0x101;
            break;
        case 173:
            flags = 0x800;
            break;
        case 174:
            flags = 0x800;
            break;
        case 142:
            flags = 0x1901;
            break;
        case 132:
            flags = 0x1901;
            break;
        case 133:
            flags = 0x1901;
            break;
        case 134:
            flags = 0xa00;
            break;
        case 136:
            flags = 0x1800;
            break;
    }
    return flags;
}

/* Runs the control function of an object. The globals name the object on the crash screen. */
void objUpdateObject(Object *obj, s32 updateRate) {
    D_800A333C_A3F3C = 3;
    D_800A3348_A3F48 = 1;
    D_800A3340_A3F40 = obj;
    D_800A3344_A3F44 = ((SetupObject *) obj)->header->name;
    if (((SetupObject *) obj)->physics != NULL) {
        objUpdatePhysics((SetupObject *) obj, updateRate);
    }
    if (((SetupObject *) obj)->header->animEvents != NULL) {
        objDispatchAnimEvents((SetupObject *) obj);
    }
    switch (obj->behaviorId) {
        case 2:
            sidekickControl(obj, updateRate);
            break;
        case 4:
            treeControl(obj, updateRate);
            break;
        case 20:
            fishControl(obj, updateRate);
            break;
        case 77:
            fishfoodControl(obj, updateRate);
            break;
        case 34:
            animControl(obj, updateRate);
            break;
        case 8:
            exitControl(obj, updateRate);
            break;
        case 7:
            doorControl(obj, updateRate);
            break;
        case 67:
            doorSwitchControl(obj, updateRate);
            break;
        case 60:
            keyControl(obj, updateRate);
            break;
        case 9:
            trackChangeFog(obj);
            break;
        case 10:
            skyControl(obj, updateRate);
            break;
        case 57:
            spranimControl(obj, updateRate);
            break;
        case 62:
            spranimOnceControl(obj, updateRate);
            break;
        case 35:
            texscrollControl(obj, updateRate);
            break;
        case 16:
            buoyControl(obj, updateRate);
            break;
        case 11:
            weatherControl(obj, updateRate);
            break;
        case 51:
            animplayerControl(obj, updateRate);
            break;
        case 52:
            animtriggerControl(obj, updateRate);
            break;
        case 46:
        case 47:
        case 50:
            animobjControl(obj, updateRate);
            break;
        case 95:
        case 150:
            animshipControl(obj, updateRate);
            break;
        case 147:
            animdroidControl(obj, updateRate);
            break;
        case 22:
            butterflyControl(obj, updateRate);
            break;
        case 55:
            hitBridgeControl(obj, updateRate);
            break;
        case 31:
            effectboxControl(obj, updateRate);
            break;
        case 32:
            bubblerControl(obj, updateRate);
            break;
        case 33:
            rangetriggerControl(obj, updateRate);
            break;
        case 21:
            frogControl(obj, updateRate);
            break;
        case 39:
            explosionControl(obj, updateRate);
            break;
        case 162:
            laserboltControl(obj, updateRate);
            break;
        case 152:
            shrinkbeamControl(obj, updateRate);
            break;
        case 69:
            trackbeamControl(obj, updateRate);
            break;
        case 158:
            missileControl(obj, updateRate);
            break;
        case 159:
            CyborgMissileControl(obj, updateRate);
            break;
        case 160:
            TwinkleControl(obj, updateRate);
            break;
        case 155:
            grenadeControl(obj, updateRate);
            break;
        case 161:
            zombieFlobControl(obj, updateRate);
            break;
        case 153:
            ShirukenControl(obj, updateRate);
            break;
        case 135:
            MaggotBombControl(obj, updateRate);
            break;
        case 154:
            FlowerBoltControl(obj, updateRate);
            break;
        case 157:
            LaserBeamControl(obj, updateRate);
            break;
        case 156:
            SpiderSpitControl(obj, updateRate);
            break;
        case 23:
            SquadronControl(obj, updateRate);
            break;
        case 24:
            SquaddieControl(obj, updateRate);
            break;
        case 27:
            AIJunctionControl(obj, updateRate);
            break;
        case 149:
            AIPointControl(obj, updateRate);
            break;
        case 56:
            spinlightControl(obj, updateRate);
            break;
        case 40:
            shockwaveControl(obj, updateRate);
            break;
        case 41:
            FatBobShockWaveControl(obj, updateRate);
            break;
        case 38:
            expspriteControl(obj, updateRate);
            break;
        case 43:
            weaponPickupControl(obj, updateRate);
            break;
        case 61:
            healthPickupControl(obj, updateRate);
            break;
        case 66:
            ammoPickupControl(obj, updateRate);
            break;
        case 68:
            beamControl(obj);
            break;
        case 36:
            shardClusterControl(obj, updateRate);
            break;
        case 37:
            electrocutionControl(obj, updateRate);
            break;
        case 64:
            severedLimbControl(obj, updateRate);
            break;
        case 70:
            menuCamControl(obj, updateRate);
            break;
        case 71:
            menuCamFocusControl(obj, updateRate);
            break;
        case 72:
            menuCamFacingTVControl(obj, updateRate);
            break;
        case 73:
            dropletControl(obj, updateRate);
            break;
        case 74:
            splashControl(obj, updateRate);
            break;
        case 75:
            waterbubbleControl(obj, updateRate);
            break;
        case 76:
            refuelControl(obj, updateRate);
            break;
        case 78:
            glassControl(obj, updateRate);
            break;
        case 80:
            invisibilityControl(obj, updateRate);
            break;
        case 81:
            invincibilityControl(obj, updateRate);
            break;
        case 82:
            invincibilityShieldControl(obj, updateRate);
            break;
        case 88:
            teleportEffectControl(obj, updateRate);
            break;
        case 83:
            fireExplosionControl(obj, updateRate);
            break;
        case 85:
            smokingfireControl(obj, updateRate);
            break;
        case 86:
            fireringControl(obj, updateRate);
            break;
        case 163:
            twisterControl(obj, updateRate);
            break;
        case 87:
            grubControl(obj, updateRate);
            break;
        case 166:
        case 167:
            mineControl(obj, updateRate);
            break;
        case 84:
        case 168:
            hitfragmentControl(obj, updateRate);
            break;
        case 89:
            flareControl(obj, updateRate);
            break;
        case 90:
            mrhintsControl(obj, updateRate);
            break;
        case 92:
            multiCharArmControl(obj, updateRate);
            break;
        case 91:
            damagecrateControl(obj, updateRate);
            break;
        case 93:
            sidekickpadControl(obj, updateRate);
            break;
        case 141:
            totemPoleControl(obj, updateRate);
            break;
        case 94:
            floatingControl(obj, updateRate);
            break;
        case 59:
            collectableControl(obj, updateRate);
            break;
        case 164:
            mainclusterControl(obj, updateRate);
            break;
        case 165:
            smallclusterControl(obj, updateRate);
            break;
        case 96:
            animswitchControl(obj, updateRate);
            break;
        case 98:
            chestControl(obj, updateRate);
            break;
        case 100:
            cutcameraControl(obj, updateRate);
            break;
        case 99:
            fireflyControl(obj, updateRate);
            break;
        case 102:
            robottargetControl(obj, updateRate);
            break;
        case 103:
            robotcollectableControl(obj, updateRate);
            break;
        case 104:
            robotcheckControl(obj, updateRate);
            break;
        case 105:
            dopplerPointControl(obj, updateRate);
            break;
        case 108:
            mizarControl(obj, updateRate);
            break;
        case 151:
            rockstormControl(obj, updateRate);
            break;
        case 109:
            robotTokenControl(obj, updateRate);
            break;
        case 110:
            flyingdebrisControl(obj, updateRate);
            break;
        case 111:
            targetswitchControl(obj, updateRate);
            break;
        case 113:
            craterControl(obj, updateRate);
            break;
        case 114:
            windowfxControl(obj, updateRate);
            break;
        case 116:
            flagtargetControl(obj, updateRate);
            break;
        case 117:
            flagtriggerControl(obj, updateRate);
            break;
        case 119:
            multitargetControl(obj, updateRate);
            break;
        case 120:
            multiptargetControl(obj, updateRate);
            break;
        case 122:
            racepickupControl(obj, updateRate);
            break;
        case 123:
            raceobstacleControl(obj, updateRate);
            break;
        case 124:
            transformerControl(obj, updateRate);
            break;
        case 125:
            terminalControl(obj, updateRate);
            break;
        case 127:
            lightShowControl(obj, updateRate);
            break;
        case 128:
            nightvisionpadControl(obj, updateRate);
            break;
        case 129:
            blastdoorControl(obj, updateRate);
            break;
        case 130:
            mantisControl(obj, updateRate);
            break;
        case 169:
            mantismissileControl(obj, updateRate);
            break;
        case 170:
            mantisboltControl(obj, updateRate);
            break;
        case 172:
            mantisrockControl(obj, updateRate);
            break;
        case 171:
            mizarFireBallControl(obj, updateRate);
            break;
        case 137:
        case 138:
            mizarWingBitControl(obj, updateRate);
            break;
        case 173:
            mizarEyeBeamControl(obj, updateRate);
            break;
        case 139:
            mizarImpactControl(obj, updateRate);
            break;
        case 174:
            mizarElectroControl(obj, updateRate);
            break;
        case 142:
            mizarMonolithControl(obj, updateRate);
            break;
        case 132:
            spotlightControl(obj, updateRate);
            break;
        case 133:
            hoovertankControl(obj, updateRate);
            break;
        case 134:
            hoovergemControl(obj, updateRate);
            break;
        case 136:
            regionidControl(obj, updateRate);
            break;
        case 143:
            arcadeControl(obj, updateRate);
            break;
        case 145:
            fireworkControl(obj, updateRate);
            break;
        case 146:
            mizarDeathControl(obj, updateRate);
            break;
    }
    D_800A3348_A3F48 = 4;
}

/* Moves an object that falls, floats and bounces, and lets it rest on the ground or on another object. */
void objUpdatePhysics(SetupObject *obj, s32 updateRate) {
    ObjectPhysics *physics;
    PhysicsDef *def;
    SetupPhit *phit;
    SetupObject *platform;
    PhysicsIntersect result;
    f32 start[3];
    f32 end[3];
    f32 gravity;
    f32 friction;
    f32 x;
    f32 y;
    f32 z;
    f32 height;
    f32 newX;
    f32 newY;
    f32 newZ;
    f32 dot;
    UNUSED f32 unused1;
    UNUSED f32 unused2;
    f32 radius;
    f32 scale;
    f32 rate;
    s32 hit;
    s32 event;
    s32 bounced;
    UNUSED s32 unused3;
    s32 particles;
    s16 pitch;
    s16 roll;
    u16 surface;

    physics = obj->physics;
    physics->hit = FALSE;
    if (physics->flags & PHYSICS_RESTING) {
        if (physics->flags & PHYSICS_ATTACHED) {
            platform = physics->platform;
            phit = platform->phit;
            if (phit->moving) {
                mathMtxXFMF(phit->mtx[phit->mtxIndex ^ 1], obj->trans.x_position, obj->trans.y_position,
                            obj->trans.z_position, &x, &y, &z);
                mathMtxXFMF(phit->mtx[phit->mtxIndex + 2], x, y, z, &newX, &newY, &newZ);
                x = newX - obj->trans.x_position;
                y = newY - obj->trans.y_position;
                z = newZ - obj->trans.z_position;
                obj->trans.rotation.y_rotation += platform->trans.rotation.y_rotation - phit->prevYRotation;
                objMoveXYZ(obj, x, y, z);
            }
        }
        return;
    }
    rate = updateRate;
    def = obj->header->physics;
    physics->flags &= ~PHYSICS_ATTACHED;
    physics->platform = NULL;
    if (physics->flags & PHYSICS_SLIDING) {
        gravity = 0.0f;
        friction = def->maxSpeed;
    } else if (physics->flags & PHYSICS_IN_WATER) {
        gravity = -def->waterGravity;
        friction = def->maxWaterSpeed;
    } else {
        gravity = -def->gravity;
        friction = def->maxSpeed;
    }
#ifdef VERSION_pal
    friction *= 1.2f;
#endif
    start[0] = obj->header->collision->offset.x + obj->trans.x_position;
    start[1] = obj->header->collision->offset.y + obj->trans.y_position;
    start[2] = obj->header->collision->offset.z + obj->trans.z_position;
    end[0] = start[0] + obj->velocity.x * rate;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    end[2] = start[2] + obj->velocity.z * rate;
#ifdef VERSION_pal
    end[1] = start[1] + obj->velocity.y * rate + 0.5f * gravity * rate * rate * 1.44f;
#else
    end[1] = start[1] + obj->velocity.y * rate + 0.5f * gravity * rate * rate;
#endif
#else
    end[1] = start[1] + (obj->velocity.y * rate + 0.5f * gravity * rate * rate);
    end[2] = start[2] + obj->velocity.z * rate;
#endif
    surface = obj->header->collision->surface;
    radius = obj->header->collision->radius;
    trackMakePolylist(1, (Vec3f *) start, (Vec3f *) end, &radius, 0xCE002000, 0, physics->ignore);
    hit = trackGetIntersect((Object *) obj, (Vec3f *) start, (Vec3f *) end, radius, surface, &result);
    x = end[0] - start[0];
    y = end[1] - start[1];
    z = end[2] - start[2];
    objMoveXYZ(obj, x, y, z);
    if (!(physics->flags & PHYSICS_SLIDING)) {
#if defined(VERSION_pal)
        obj->velocity.y += gravity * rate * 1.2f;
#else
        obj->velocity.y += gravity * rate;
#endif
    }
    physics->speed = sqrtf(obj->velocity.x * obj->velocity.x + obj->velocity.y * obj->velocity.y +
                           obj->velocity.z * obj->velocity.z);
    height = end[1] - radius;
    if ((trackPolyHeight(obj->trans.x_position, obj->trans.z_position, &physics->waterHeight, 0x2000) & 0x2000) &&
        height < physics->waterHeight) {
        friction = def->maxWaterSpeed;
#ifdef VERSION_pal
        friction *= 1.2f;
#endif
        if (!(physics->flags & PHYSICS_IN_WATER)) {
            physics->flags |= PHYSICS_IN_WATER;
            event = 0;
            if (def->splashSound != 0 && physics->sound == NULL) {
                amSndPlayXYZ(def->splashSound, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4,
                             &physics->sound);
                if (physics->sound != NULL) {
                    scale = physics->speed / def->maxSpeed;
                    if (scale > 1.0f) {
                        scale = 1.0f;
                    }
                    amSndSetVolXYZ(physics->sound, 127.0f * scale);
                }
                event = PHYSICS_EVENT_SOUND;
            }
            if (def->splashParticles != 0) {
                pitch = obj->trans.rotation.x_rotation;
                roll = obj->trans.rotation.z_rotation;
                obj->trans.rotation.x_rotation = 0;
                obj->trans.rotation.z_rotation = 0;
                particles = obj->unk84;
                obj->unk84 = def->splashParticles;
                y = obj->trans.y_position;
                obj->trans.y_position = physics->waterHeight;
                partUpdateTriggers((Object *) obj, updateRate);
                obj->trans.y_position = y;
                obj->trans.rotation.x_rotation = pitch;
                obj->trans.rotation.z_rotation = roll;
                obj->unk84 = particles;
                event |= PHYSICS_EVENT_PARTICLES;
            }
            squadsAddInterestingEvent((s32) obj, obj->trans.x_position, obj->trans.y_position,
                                      obj->trans.z_position, event, 1, 71);
        }
    } else {
        physics->flags &= ~PHYSICS_IN_WATER;
    }
    if (friction < physics->speed) {
        scale = Powerf(0.92f, updateRate);
        obj->velocity.x *= scale;
        obj->velocity.y *= scale;
        obj->velocity.z *= scale;
        physics->speed = sqrtf(obj->velocity.x * obj->velocity.x + obj->velocity.y * obj->velocity.y +
                               obj->velocity.z * obj->velocity.z);
    }
    if (hit) {
        physics->normal.x = result.normal[0];
        physics->normal.y = result.normal[1];
        physics->normal.z = result.normal[2];
        physics->hit = TRUE;
        bounced = FALSE;
        if (def->bounce == 0.0f || (result.unk25 & 0x80) || physics->speed == 0.0f) {
            obj->velocity.x = 0.0f;
            obj->velocity.y = 0.0f;
            obj->velocity.z = 0.0f;
            physics->flags |= PHYSICS_RESTING;
            bounced = TRUE;
        } else {
            obj->velocity.x /= physics->speed;
            obj->velocity.y /= physics->speed;
            obj->velocity.z /= physics->speed;
            physics->speed *= def->bounce;
            dot = result.normal[0] * obj->velocity.x + result.normal[1] * obj->velocity.y +
                  result.normal[2] * obj->velocity.z;
            scale = -dot;
            obj->velocity.x = (result.normal[0] * (2.0f * scale) + obj->velocity.x) * physics->speed;
            obj->velocity.y = (result.normal[1] * (2.0f * scale) + obj->velocity.y) * physics->speed;
            obj->velocity.z = (result.normal[2] * (2.0f * scale) + obj->velocity.z) * physics->speed;
            if (sqrtf(obj->velocity.x * obj->velocity.x + obj->velocity.y * obj->velocity.y +
                      obj->velocity.z * obj->velocity.z) < 1.0f) {
                if (result.unk24 == 3) {
                    // Slide down the slope: normal x its horizontal part, then the result x normal.
                    start[0] = result.normal[0];
                    start[1] = 0.0f;
                    start[2] = result.normal[2];
                    end[0] = result.normal[1] * start[2] - result.normal[2] * start[1];
                    end[1] = result.normal[2] * start[0] - result.normal[0] * start[2];
                    end[2] = result.normal[0] * start[1] - result.normal[1] * start[0];
                    start[0] = end[1] * result.normal[2] - end[2] * result.normal[1];
                    start[1] = end[2] * result.normal[0] - end[0] * result.normal[2];
                    start[2] = end[0] * result.normal[1] - end[1] * result.normal[0];
                    scale = sqrtf(start[0] * start[0] + start[1] * start[1] + start[2] * start[2]);
                    start[0] /= scale;
                    start[1] /= scale;
                    start[2] /= scale;
                    obj->velocity.x = start[0] * 8.0f;
                    obj->velocity.y = start[1] * 8.0f;
                    obj->velocity.z = start[2] * 8.0f;
                    physics->flags |= PHYSICS_SLIDING;
                } else if (result.normal[1] < 0.707f) {
                    obj->velocity.x = result.normal[0];
                    obj->velocity.y = result.normal[1];
                    obj->velocity.z = result.normal[2];
                } else {
                    obj->velocity.x = 0.0f;
                    obj->velocity.y = 0.0f;
                    obj->velocity.z = 0.0f;
                    physics->speed = 0.0f;
                    physics->flags &= ~PHYSICS_SLIDING;
                    if (!(surface & 0x10)) {
                        physics->flags |= PHYSICS_RESTING;
                        if (result.object != NULL) {
                            physics->flags |= PHYSICS_ATTACHED;
                            physics->platform = result.object;
                        }
                    }
                }
            } else {
                bounced = TRUE;
                physics->flags &= ~PHYSICS_SLIDING;
            }
        }
        if (bounced) {
            event = 0;
            if (def->bounceSound != 0 && !(physics->flags & PHYSICS_IN_WATER) && physics->sound == NULL) {
                amSndPlayXYZ(def->bounceSound, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4,
                             &physics->sound);
                if (physics->sound != NULL) {
                    scale = physics->speed / def->maxSpeed;
                    if (scale > 1.0f) {
                        scale = 1.0f;
                    }
                    amSndSetVolXYZ(physics->sound, 127.0f * scale);
                }
                event = PHYSICS_EVENT_SOUND;
            }
            squadsAddInterestingEvent((s32) obj, obj->trans.x_position, obj->trans.y_position,
                                      obj->trans.z_position, event, 1, 71);
        }
    }
}

/* Sends the events of the current animation that were passed since the last frame. */
void objDispatchAnimEvents(SetupObject *obj) {
    s32 i;
    AnimEvent *event;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    AnimEventList *list;
    s32 animId;
    s32 wrapped;
    f32 frame;
    f32 start;
    f32 end;
    AnimActorData *actor;

    list = (AnimEventList *) obj->header->animEvents;
    modInst = obj->models[obj->modelIndex];
    model = modInst->objModel;
    animId = model->unk5C[obj->animIndex];
    end = obj->animFrame;
    start = obj->prevAnimFrame;
    event = list->events;
    if (obj->animSpeed < 0.0f) {
        end = 1.0f - end;
        start = 1.0f - start;
    }
    if (end < start) {
        end += 1.0f;
        wrapped = TRUE;
    } else {
        wrapped = FALSE;
    }
    for (i = 0; i < list->count; i++, event++) {
        if (animId == event->animId) {
            frame = event->frame * (1.0f / 65535.0f);
            if (wrapped && frame <= start) {
                frame += 1.0f;
            }
            if (start <= frame && frame <= end && start != end) {
                switch (obj->behaviorId) {
                    case 90:
                        mrHintsEventHandler(obj, event->event);
                        break;
                    case 24:
                        SquaddieAnimEventHandler(obj, event->event);
                        break;
                    case 51:
                        actor = obj->data;
                        switch (actor->actorId) {
                            case 0xC5:
                            case 0x118:
                                animGirlEventHandler((Object *) obj, event->event);
                                break;
                            case 0xC6:
                            case 0x119:
                                animBoyEventHandler((Object *) obj, event->event);
                                break;
                            case 0xC4:
                            case 0x11A:
                            case 0x1F6:
                            case 0x2AE:
                            case 0x2BA:
                                animDogEventHandler((Object *) obj, event->event);
                                break;
                        }
                        break;
                }
            }
        }
    }
}

/* Advances the animation. Returns TRUE when it reached its end. */
s32 objAnimDframe(SetupObject *obj, f32 speed, f32 updateRate) {
    s32 finished;
    ModelInstance_JFG *modInst;

    modInst = obj->models[obj->modelIndex];
    finished = FALSE;
    obj->prevAnimFrame = obj->animFrame;
    obj->animFrame += speed * updateRate;
    obj->animSpeed = speed;
    if (obj->animFrame >= 1.0f) {
        if (modInst->unk8[0]) {
            while (obj->animFrame >= 1.0f) {
                obj->animFrame -= 1.0f;
            }
        } else {
            obj->animFrame = 1.0f;
        }
        finished = TRUE;
    } else if (obj->animFrame < 0.0f) {
        if (modInst->unk8[0]) {
            while (obj->animFrame < 0.0f) {
                obj->animFrame += 1.0f;
            }
        } else {
            obj->animFrame = 0.0f;
        }
        finished = TRUE;
    }
    return finished;
}

/* Starts an animation, and keeps the previous one to blend from. */
s32 objAnimSetMove(SetupObject *obj, s32 move, f32 frame) {
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelAnim *anim;
    s32 blend;

    if (frame > 1.0f) {
        frame = 1.0f;
    } else if (frame < 0.0f) {
        frame = 0.0f;
    }
    obj->animFrame = frame;
    modInst = obj->models[obj->modelIndex];
    model = modInst->objModel;
    if (model->unk4E == 0) {
        return 0;
    }
    modInst->unk24[1] = modInst->unk24[0];
    modInst->unk28[1] = modInst->unk28[0];
    modInst->unk38[1] = modInst->unk38[0];
    modInst->unk30[1] = modInst->unk30[0];
    modInst->unk40[1] = modInst->unk40[0];
    modInst->unk60[1] = modInst->unk60[0];
    modInst->unk8[1] = modInst->unk8[0];
    if (move >= model->unk4E) {
        move = model->unk4E - 1;
    }
    if (move < 0) {
        move = 0;
    }
    obj->animIndex = move;
    modInst->unk24[0] = move;
    if (model->unk64 == 0) {
        anim = (ModelAnim *) model->unk50[modInst->unk24[0]];
        modInst->unk60[0] = anim->unk8;
        modInst->unk8[0] = anim->unk1 & 0xF0;
        modInst->unk38[0] = modInst->unk60[0][3];
        if (modInst->unk8[0] == 0) {
            modInst->unk38[0] -= 1.0f;
        }
        blend = anim->unk1 & 0xF;
        if (blend != 0) {
            modInst->unk5C = 0x3FF / blend;
            modInst->unk5E = 0x3FF;
        }
        modInst->unk28[0] = modInst->unk38[0] * frame;
    } else {
        if (modInst->unk80[1] != NULL) {
            modFreeAnim(modInst->unk80[1]);
        }
        modInst->unk88[1] = modInst->unk88[0];
        modInst->unk80[1] = modInst->unk80[0];
        modInst->unk80[0] = NULL;
    }
    modInst->unk30[0] = 0.0f;
    modInst->unk40[0] = 0.0f;
    return 0;
}

s32 objAnimSetFrame(SetupObject *obj, f32 frame) {
    if (frame > 0.999f) {
        frame = 0.999f;
    } else if (frame < 0.0f) {
        frame = 0.0f;
    }
    obj->animFrame = frame;
    return 0;
}

/* Creates a weapon power up (1 to 19) or another pickup (20 to 39). */
void objCreateBonusItem(f32 x, f32 y, f32 z, u8 item) {
    BonusItemSpawn entry;
    SetupObject *obj;

    if (item >= 40) {
        if (item == 40) {
            return;
        }
    } else if (item >= 20) {
        if (item == 23) {
            entry.objectID = 0xE9;
            entry.unkA = 0;
        } else {
            entry.objectID = 0xA9;
            entry.unkA = item - 20;
        }
        entry.unk3 = 1;
        entry.size = sizeof(BonusItemSpawn);
        entry.x = x;
        entry.y = y;
        entry.z = z;
        entry.unkB = 0;
        obj = (SetupObject *) objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
        if (obj != NULL) {
            obj->entry = NULL;
            if (obj->unk7C != NULL) {
                obj->velocity.y = 1.0f;
                *obj->unk7C &= ~2;
            }
        }
    } else if (item > 0) {
        item -= 1;
        if (item >= 16) {
            item = 15;
        }
        entry.objectID = weaponPowerUpObjects[item];
        entry.size = sizeof(BonusItemSpawn);
        entry.x = x;
        entry.y = y;
        entry.z = z;
        entry.unkA = 0;
        entry.unkB = 0;
        obj = (SetupObject *) objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
        if (obj != NULL) {
            obj->entry = NULL;
        }
    }
}

void GetRomlistInfo(RomDefHeader **list, s32 *size, s32 index) {
    *list = D_800F2CD8_B17C8[index];
    *size = D_800F2CE0_B17D0[index];
}

/* Adds an object to the list of those told when the target is freed. */
void objRegisterDependancy(SetupObject *obj, SetupObject *target) {
    SetupObject *node;

    node = target;
    if (target != NULL) {
        while (node != NULL) {
            if (node == obj) {
                return;
            }
            node = node->dependant;
        }
        obj->dependancy = target;
        obj->dependant = target->dependant;
        if (target->dependant != NULL) {
            target->dependant->dependancy = obj;
        }
        target->dependant = obj;
    }
}

void objRemoveDependancy(SetupObject *obj) {
    if (obj->dependant != NULL) {
        obj->dependant->dependancy = obj->dependancy;
    }
    if (obj->dependancy != NULL) {
        obj->dependancy->dependant = obj->dependant;
    }
    obj->dependant = NULL;
    obj->dependancy = NULL;
}

/* Clears the references to an object that is about to be freed. */
void objClearDependantRefs(SetupObject *obj) {
    SetupObject *node;
    s32 isHead;
    SetupObject *next;
    SetupObject *prev;
    s32 remove;
    DependantMissile *missile;
    DependantSquaddie *squaddie;
    DependantSquaddie *squad;
    DependantGrenade *grenade;
    DependantElectrocution *electrocution;

    if (obj->behaviorId == 1 || obj->behaviorId == 24 || obj->behaviorId == 77 || obj->behaviorId == 64) {
        squadsCheckEnemyPointers((Object *) obj);
    }
    if (obj->behaviorId == 155 || obj->behaviorId == 161) {
        squadsCheckGrenades((Object *) obj);
    }
    prev = obj->dependancy;
    next = obj->dependant;
    isHead = prev == NULL;
    if (prev != NULL) {
        prev->dependant = next;
    }
    if (next != NULL) {
        next->dependancy = prev;
    }
    obj->dependancy = NULL;
    obj->dependant = NULL;
    while (next != NULL) {
        node = next;
        remove = FALSE;
        switch (node->behaviorId) {
            case 153:
                missile = node->data;
                if (missile->target == obj) {
                    missile->target = NULL;
                    remove = TRUE;
                }
                break;
            case 158:
                if (((Behavior158Data *) node->data)->target == obj) {
                    ((Behavior158Data *) node->data)->target = NULL;
                    remove = TRUE;
                }
                break;
            case 155:
            case 161:
                if (isHead) {
                    grenade = node->data;
                    grenade->timer = 0;
                    grenade->unkD = 0;
                    remove = TRUE;
                }
                break;
            case 37:
                electrocution = node->data;
                electrocution->finished = TRUE;
                remove = TRUE;
                break;
            case 24:
                squaddie = node->data;
                squad = squaddie->squad->data;
                if (squad->type == 0x112) {
                    FlopsyDogFoodGone(node);
                    remove = TRUE;
                } else if (squad->type == 0xE1) {
                    if (squaddie->state == 20) {
                        squaddie->nextState = 5;
                    }
                    remove = TRUE;
                }
                break;
        }
        prev = node->dependancy;
        next = node->dependant;
        if (remove) {
            node->dependancy = NULL;
            node->dependant = NULL;
            if (prev != NULL) {
                prev->dependant = next;
            }
            if (next != NULL) {
                next->dependancy = prev;
            }
            if (node->behaviorId == 153) {
                missile = node->data;
                D_800A0834_A1434 = (Object *) obj;
                missile->target = (SetupObject *) objGetClosestControlType(
                    node->trans.x_position, node->trans.y_position, node->trans.z_position, 24);
                D_800A0834_A1434 = NULL;
                if (missile->target != NULL) {
                    objRegisterDependancy(node, missile->target);
                }
            }
        }
    }
}

s32 objCutCameraActive(void) {
    s32 i;
    CutCameraPlayer *player;

    for (i = 0; i < D_800F2D10_F3910; i++) {
        player = (CutCameraPlayer *) playerlist[i]->racer;
        if (player->cutCamera != NULL) {
            return TRUE;
        }
    }
    return FALSE;
}

f32 GetRange(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    f32 temp_f0;
    f32 temp_f16;
    f32 temp_f2;

    temp_f0 = x1 - x2;
    temp_f2 = y1 - y2;
    temp_f16 = z1 - z2;
    return sqrtf((temp_f0 * temp_f0) + (temp_f2 * temp_f2) + (temp_f16 * temp_f16));
}

f32 GetRangeSquared(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    f32 temp_f16;
    f32 temp_f18;
    f32 temp_f2;

    temp_f2 = x1 - x2;
    temp_f16 = y1 - y2;
    temp_f18 = z1 - z2;
    return (temp_f2 * temp_f2) + (temp_f16 * temp_f16) + (temp_f18 * temp_f18);
}

/* Adds a mine. The oldest one goes when there are too many. */
void objAddMine(Object *obj) {
    s32 i;

    if (D_800F2D40_F3940 >= MAX_MINES) {
        mineRemove(D_800F2D20_B1810[0]);
        i = 0;
        while (i < MAX_MINES - 1) {
            D_800F2D20_B1810[i] = D_800F2D20_B1810[i + 1];
            i++;
        }
        D_800F2D40_F3940 = MAX_MINES - 1;
    }
    D_800F2D20_B1810[D_800F2D40_F3940] = obj;
    D_800F2D40_F3940++;
}

void objDeleteMine(Object *obj) {
    s32 i;

    for (i = 0; i < D_800F2D40_F3940; i++) {
        if (obj == D_800F2D20_B1810[i]) {
            break;
        }
    }
    if (i < D_800F2D40_F3940) {
        for (; i < D_800F2D40_F3940 - 1; i++) {
            D_800F2D20_B1810[i] = D_800F2D20_B1810[i + 1];
        }
        D_800F2D40_F3940--;
    }
#ifdef VERSION_jpn
    for (i = 0; i < D_800F2D10_F3910; i++) {
        PlayerData *player = (PlayerData *) playerlist[i]->racer;
        if (player->unk1A0 == obj) {
            player->unk1A0 = NULL;
        }
    }
#endif
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
/* Plays the sound of behavior 167 at the active object closest to a camera. */
void objUpdateMineSound(void) {
    Camera *cameras;
    s32 cameraCount;
    Object **objects;
    Object *obj;
    s32 first;
    s32 last;
    s32 i;
    s32 j;
    Object *closest;
    Behavior167Data *data;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 closestRange;

    closest = NULL;
    closestRange = 10000000000.0f;
    cameras = camGetListPtr();
    cameraCount = mainGetNumberOfCameras();
    objects = objGetObjList(&first, &last);
    for (i = first; i < last; i++) {
        obj = objects[i];
        if (obj->behaviorId == 167) {
            data = (Behavior167Data *) obj->racer;
            if (data->soundOn) {
                for (j = 0; j < cameraCount; j++) {
                    dx = obj->segment.trans.x_position - cameras[j].trans.x_position;
                    dy = obj->segment.trans.y_position - cameras[j].trans.y_position;
                    dz = obj->segment.trans.z_position - cameras[j].trans.z_position;
                    if (dx * dx + dy * dy + dz * dz < closestRange || closest == NULL) {
                        closestRange = dx * dx + dy * dy + dz * dz;
                        closest = obj;
                    }
                }
            }
        }
    }
    if (closest != NULL) {
        if (D_800A089C_A149C == NULL) {
            amSndPlayXYZ(0xFB, closest->segment.trans.x_position, closest->segment.trans.y_position,
                         closest->segment.trans.z_position, 1, &D_800A089C_A149C);
        } else {
            amSndSetXYZ(D_800A089C_A149C, closest->segment.trans.x_position,
                        closest->segment.trans.y_position, closest->segment.trans.z_position);
        }
    } else if (D_800A089C_A149C != NULL) {
        amSndStopXYZ(D_800A089C_A149C);
    }
}
#endif
