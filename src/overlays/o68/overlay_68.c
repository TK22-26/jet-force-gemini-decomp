// RunLink resolves these imports at load time.
#define levelGetLevel rl_levelGetLevel
#define lightGetLights rl_lightGetLights
#define lightDistanceCalc rl_lightDistanceCalc
#define lightDirectionCalc rl_lightDirectionCalc
#define camPushFloatModelMtx rl_camPushFloatModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define camGetPtr rl_camGetPtr
#define camGetInvProjMtx rl_camGetInvProjMtx
#define camDoSpriteDirect rl_camDoSpriteDirect
#define texDPInit rl_texDPInit
#define Arctanf rl_Arctanf
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define Powerf rl_Powerf
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define bloodSpurtAdd rl_bloodSpurtAdd
#define bloodHitSpriteAdd rl_bloodHitSpriteAdd
#define amSndPlayXYZ rl_amSndPlayXYZ
#define dAngle rl_dAngle
#define amSndPlay rl_amSndPlay
#define amSndSetXYZ rl_amSndSetXYZ
#define amSndStopXYZ rl_amSndStopXYZ
#define camStartShake rl_camStartShake
#define explosionStart rl_explosionStart
#define frontGetMode rl_frontGetMode
#define frontSetInstrumentsHide rl_frontSetInstrumentsHide
#define hitGetHeights rl_hitGetHeights
#define hitInitObjectHit rl_hitInitObjectHit
#define lightObject rl_lightObject
#define mainChangeLevel rl_mainChangeLevel
#define mainGetNextCharacter rl_mainGetNextCharacter
#define mathSeed rl_mathSeed
#define modGenAnimMatrices rl_modGenAnimMatrices
#define objAnimSetMove rl_objAnimSetMove
#define objAnimTextures rl_objAnimTextures
#define objEnsureNotTargetted rl_objEnsureNotTargetted
#define objFreeObject rl_objFreeObject
#define objGetObjList rl_objGetObjList
#define objGetPlayerNo rl_objGetPlayerNo
#define objSetupObject rl_objSetupObject
#define osGetCount rl_osGetCount
#define partUpdateTriggers rl_partUpdateTriggers
#define setupClearScreen rl_setupClearScreen
#define toggleLight rl_toggleLight
#define trackGetHeights rl_trackGetHeights
#define alCents2Ratio rl_alCents2Ratio
#define amSndSetPitchXYZ rl_amSndSetPitchXYZ
#define amSndSetVolXYZ rl_amSndSetVolXYZ
#define camPopModelMtx rl_camPopModelMtx
#define camPushModelMtx rl_camPushModelMtx
#define camlightDelete rl_camlightDelete
#define mathMtxCatF rl_mathMtxCatF
#define mathMtxXFMF rl_mathMtxXFMF
#define mathOneFloatRPY rl_mathOneFloatRPY
#define mathOneFloatYPR rl_mathOneFloatYPR
#define matrixID rl_matrixID
#define matrix_RPY_XYZ rl_matrix_RPY_XYZ
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define objAnimDframe rl_objAnimDframe
#define objDrawTracer rl_objDrawTracer
#define objMoveXYZ rl_objMoveXYZ
#define partAdjustScaling rl_partAdjustScaling
#define resetColourCycle rl_resetColourCycle
#define sparkAdd rl_sparkAdd
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define texAnimateSprite rl_texAnimateSprite
#define texDPTextureX rl_texDPTextureX
#define trackGetIntersect rl_trackGetIntersect
#define trackGetPlayerIntersect rl_trackGetPlayerIntersect
#define trackMakePolylist rl_trackMakePolylist
#define trackNearestIntersection rl_trackNearestIntersection
#define updateColourCycle rl_updateColourCycle

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "audio.h"
#include "camera.h"
#include "camlight.h"
#include "fx.h"
#include "level.h"
#include "lights.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "textures.h"

#define LIGHT_ENTRIES 4

/* Light types */
#define LIGHT_DIRECTIONAL 0
#define LIGHT_CYLINDER 2
#define LIGHT_SPOT 3

#define MIZAR_NUM_LIMBS 11
#define MIZAR_FAR_DISTANCE 1.024e9f
#define MIZAR_NUM_JOINTS 42
#define MIZAR_NUM_POINTS 5
#define MIZAR_HEALTH 0x7D00
#if defined(VERSION_pal) || defined(VERSION_jpn)
#define MIZAR_SHOCK_SMALL 7.0f
#define MIZAR_SHOCK_LARGE 8.0f
#else
#define MIZAR_SHOCK_SMALL 5.0f
#define MIZAR_SHOCK_LARGE 6.0f
#endif
#define MIZAR_GRAVITY -1.0f

// PAL measures time at 50 Hz. Linear steps scale by 60/50, quadratic steps by its square.
#ifdef VERSION_pal
#define MIZAR_FPS 50.0f
#define MIZAR_EFFECT_LIFETIME 50
#define MIZAR_TOP_SPEED 24.0f
#define MIZAR_SLOW_SPEED 12.0f
#define MIZAR_MAX_CLIMB 18.0f
#define MIZAR_TILT_SCALE 170.66667f
#define MIZAR_ALPHA_SCALE (155.0f / 24.0f)
#define MIZAR_TILT_RATE 307
#define MIZAR_YAW_RATE 614
#define MIZAR_CAMERA_LAG 0.9641f
#define MIZAR_LIMB_LAG 0.9522f
#define MIZAR_TURN_LAG 0.8812f
#define MIZAR_ROCK_LAG 0.9403f
#define MIZAR_STEP(value) ((value) * 1.2f)
#define MIZAR_STEP_SQUARED(value) ((value) * 1.44f)
#else
#define MIZAR_FPS 60.0f
#define MIZAR_EFFECT_LIFETIME 60
#define MIZAR_TOP_SPEED 20.0f
#define MIZAR_SLOW_SPEED 10.0f
#define MIZAR_MAX_CLIMB 15.0f
#define MIZAR_TILT_SCALE 204.8f
#define MIZAR_ALPHA_SCALE 7.75f
#define MIZAR_TILT_RATE 0x100
#define MIZAR_YAW_RATE 0x200
#define MIZAR_CAMERA_LAG 0.97f
#define MIZAR_LIMB_LAG 0.96f
#define MIZAR_TURN_LAG 0.9f
#define MIZAR_ROCK_LAG 0.95f
#define MIZAR_STEP(value) (value)
#define MIZAR_STEP_SQUARED(value) (value)
#endif

/* Electric beams. Each strand is two crossed ribbons. */
#define ELECTRO_NUM_STRANDS 2
#define ELECTRO_NUM_SEGMENTS 8
#define ELECTRO_NUM_TRIANGLES (ELECTRO_NUM_SEGMENTS * 2)
#define ELECTRO_NUM_POINTS (ELECTRO_NUM_SEGMENTS + 1)
#define ELECTRO_RIBBON_VERTICES (ELECTRO_NUM_POINTS * 2)
#define ELECTRO_STRAND_VERTICES (ELECTRO_RIBBON_VERTICES * 2)
#define ELECTRO_NUM_VERTICES (ELECTRO_NUM_STRANDS * ELECTRO_STRAND_VERTICES)

#define ROCK_PATH_LENGTH 5

/* What happens as a rock is removed. */
#define ROCK_SPARKS 0x1
#define ROCK_SHARDS 0x2
#define ROCK_SCORCH 0x4
#define ROCK_SHAKE 0x8
#define ROCK_SOUND_HIT 0x10
#define ROCK_SOUND_DESTROYED 0x20

typedef enum RockState {
    ROCKSTATE_FLYING,
    ROCKSTATE_HIT_PLAYER,
    ROCKSTATE_DESTROYED,
    ROCKSTATE_HIT_TRACK
} RockState;

/* Size: 0x20 bytes */
typedef struct ObjectLightEntry {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u8 shift;
    /* 0x15 */ u8 max;
    /* 0x16 */ u8 range;
    /* 0x17 */ u8 min;
    /* 0x18 */ ObjectLightUnk70 *table;
    /* 0x1C */ s16 yaw;
    /* 0x1E */ s16 pitch;
} ObjectLightEntry;

/* Size: 0x90 bytes */
typedef struct ObjectLighting {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x8];
    /* 0x0C */ u8 max;
    /* 0x0D */ u8 min;
    /* 0x0E */ s16 numLights;
    /* 0x10 */ ObjectLightEntry lights[LIGHT_ENTRIES];
} ObjectLighting;

typedef struct LightLevelHeader {
    /* 0x00 */ u8 pad0[0xDB];
    /* 0xDB */ u8 lightMax;
    /* 0xDC */ u8 lightMin;
    /* 0xDD */ u8 padDD[0x2];
    /* 0xDF */ u8 lightOverride;
} LightLevelHeader;

/* Size: 0x10 bytes. Same layout as ModelBatch in models.h. */
typedef struct MizarBatch {
    /* 0x00 */ u8 textureIndex;
    /* 0x01 */ u8 pad1[0x5];
    /* 0x06 */ s16 verticesOffset;
    /* 0x08 */ u8 pad8[0x8];
} MizarBatch;

/* Size: 0xC bytes. Sphere tested against the track. */
typedef struct MizarModelPoint {
    /* 0x00 */ u8 pad0[0x3];
    /* 0x03 */ u8 surface;
    /* 0x04 */ u8 pad4[0x4];
    /* 0x08 */ f32 radius;
} MizarModelPoint;

/* Size: 0x4 bytes. Vertex that a piece breaks away from. */
typedef struct MizarBreakPoint {
    /* 0x00 */ u16 vertex;
    /* 0x02 */ u8 pad2[0x2];
} MizarBreakPoint;

/* Size: 0x8 bytes. Same layout as ModelTextureState in models.h. */
typedef struct MizarTextureState {
    /* 0x00 */ s16 frame;
    /* 0x02 */ u8 pad2[0x2];
    /* 0x04 */ s32 flags;
} MizarTextureState;

typedef struct MizarModel {
    /* 0x00 */ u8 pad0[0x16];
    /* 0x16 */ s16 numberOfBatches;
    /* 0x18 */ u8 pad18[0x4];
    /* 0x1C */ Vertex *vertices;
    /* 0x20 */ u8 pad20[0x4];
    /* 0x24 */ MizarBatch *batches;
    /* 0x28 */ u8 pad28[0x4];
    /* 0x2C */ u8 numTextureStates;
    /* 0x2D */ u8 pad2D[0x3];
    /* 0x30 */ MizarBreakPoint *breakPoints;
    /* 0x34 */ MizarModelPoint *points;
    /* 0x38 */ u8 pad38[0x4];
    /* 0x3C */ s16 minX;
    /* 0x3E */ s16 minY;
    /* 0x40 */ s16 minZ;
    /* 0x42 */ s16 maxX;
    /* 0x44 */ s16 maxY;
    /* 0x46 */ s16 maxZ;
    /* 0x48 */ u8 pad48[0x7];
    /* 0x4F */ s8 numJoints;
    /* 0x50 */ u8 pad50[0x24];
    /* 0x74 */ Gfx *dList;
    /* 0x78 */ Gfx *translucentDList;
} MizarModel;

typedef struct MizarModelInstance {
    /* 0x00 */ MizarModel *model;
    /* 0x04 */ Vertex *vertices;
    /* 0x08 */ u8 pad8[0x2];
    /* 0x0A */ s8 unkA; // Joint matrices are only used when this is clear.
    /* 0x0B */ s8 matrixSet;
    /* 0x0C */ u8 padC[0x4];
    /* 0x10 */ f32 *matrices[2]; // Sixteen floats for each joint.
    /* 0x18 */ u8 pad18[0x50];
    /* 0x68 */ Vec3f *muzzles;
    /* 0x6C */ Vec3f *points;
    /* 0x70 */ Vec3f *spheres; // Position of each hit sphere.
    /* 0x74 */ MizarTextureState *textureStates;
    /* 0x78 */ u8 pad78[0x1A];
    /* 0x92 */ s16 radius;
    /* 0x94 */ s16 height;
} MizarModelInstance;

typedef struct MizarHeaderShadow {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 radius;
} MizarHeaderShadow;

typedef struct MizarObjectHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x4C];
    /* 0x50 */ MizarHeaderShadow *shadow;
    /* 0x54 */ u8 pad54[0x58];
    /* 0xAC */ void **parts; // The first is a sprite and the others are model instances.
    /* 0xB0 */ u8 padB0[0x4];
    /* 0xB4 */ s16 unkB4;
    /* 0xB6 */ s16 unkB6;
    /* 0xB8 */ s16 unkB8;
    /* 0xBA */ u8 padBA[0x2];
    /* 0xBC */ f32 unkBC;
    /* 0xC0 */ f32 unkC0;
} MizarObjectHeader;

typedef struct MizarFlareColour {
    /* 0x00 */ u8 pad0[0xB];
    /* 0x0B */ u8 alpha;
} MizarFlareColour;

/* Per-object data at Object 0x68. */
typedef struct Mizar {
    /* 0x00 */ Vec3f home;
    /* 0x0C */ s16 homeYaw;
    /* 0x0E */ u8 shadowAlpha;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ f32 timer;
    /* 0x14 */ s32 step; // Step of a scripted sequence, or moves made so far.
    /* 0x18 */ f32 unk18;
    /* 0x1C */ s32 triggers;
    /* 0x20 */ f32 thrust;
    /* 0x24 */ f32 moveX;
    /* 0x28 */ f32 moveZ;
    /* 0x2C */ f32 velX;
    /* 0x30 */ f32 velZ;
    /* 0x34 */ f32 maxSpeed;
    /* 0x38 */ f32 velY;
    /* 0x3C */ f32 lift;
    /* 0x40 */ f32 height;
    /* 0x44 */ f32 dropHeight; // Taken off the height to fly at while falling. Grows with damage.
    /* 0x48 */ s32 flags;
    /* 0x4C */ s32 events; // Animation events since the last update.
    /* 0x50 */ s32 voices; // One bit for each voice line that is due.
    /* 0x54 */ s16 unk54;
    /* 0x56 */ s16 voiceMuzzle;
    /* 0x58 */ SoundMask *voiceSound;
    /* 0x5C */ SoundMask *sound5C;
    /* 0x60 */ u16 solidPoints; // One bit for each collision point.
    /* 0x62 */ u16 floorPoints; // Collision points on a floor since the last update.
    /* 0x64 */ f32 cameraDistance;
    /* 0x68 */ f32 doppler;
    /* 0x6C */ SoundMask *jetSound;
    /* 0x70 */ SoundMask *sound70;
    /* 0x74 */ f32 jetTimer;
    /* 0x78 */ s16 jetStep;
    /* 0x7A */ s16 jetFrame;
    /* 0x7C */ s16 jetFirstFrame; // Each stage of damage uses the next three frames.
    /* 0x7E */ s16 wingTilt;
    /* 0x80 */ s16 partAlpha;
    /* 0x82 */ s8 partsVisible;
    /* 0x83 */ s8 partSet;
    /* 0x84 */ MizarFlareColour *flareColour;
    /* 0x88 */ s16 flaresVisible; // Also selects the colour cycle.
    /* 0x8A */ s16 flareSpin;
    /* 0x8C */ s16 firstVertex;
    /* 0x8E */ s16 endVertex;
    /* 0x90 */ s16 lastRoll;
    /* 0x92 */ s16 lastPitch;
    /* 0x94 */ s16 lastYaw;
    /* 0x96 */ s16 roll;
    /* 0x98 */ s16 pitch;
    /* 0x9A */ s16 yaw;
    /* 0x9C */ s16 sweepSpeed;
    /* 0x9E */ s16 yawTarget;
    /* 0xA0 */ u8 padA0[0x8];
    /* 0xA8 */ s16 heightMode;
    /* 0xAA */ s16 state;
    /* 0xAC */ s16 moveState;
    /* 0xAE */ s16 jumpState;
    /* 0xB0 */ s16 attack;
    /* 0xB2 */ u8 padB2[0x2];
    /* 0xB4 */ s16 attackState;
    /* 0xB6 */ s16 unkB6;
    /* 0xB8 */ s16 onFloor;
    /* 0xBA */ s16 spot; // Index into gMizarSpots or gMizarPlanes.
    /* 0xBC */ s16 attackFlags;
    /* 0xBE */ s16 shots;
    /* 0xC0 */ f32 away[2]; // x and z
    /* 0xC8 */ s32 damage;
} Mizar;

/* Object data of the fire ball, object 0x252. Size: 0x18 bytes */
typedef struct MizarFireBall {
    /* 0x00 */ f32 speed;
    /* 0x04 */ f32 radius;
    /* 0x08 */ f32 time;
    /* 0x0C */ f32 lifetime;
    /* 0x10 */ struct MizarObject *owner;
    /* 0x14 */ s16 spin;
    /* 0x16 */ s8 fading;
    /* 0x17 */ s8 state;
} MizarFireBall;

/* Object data of the eye beam, object 0x30E. Size: 0x8 bytes */
typedef struct MizarEyeBeam {
    /* 0x00 */ struct MizarObject *owner;
    /* 0x04 */ s16 hit;
    /* 0x06 */ s16 exploding;
} MizarEyeBeam;

/* Object data of the electric beam. Size: 0x6E4 bytes */
typedef struct MizarElectro {
    /* 0x000 */ Triangle triangles[ELECTRO_NUM_TRIANGLES];
    /* 0x100 */ Vertex vertices[2][ELECTRO_NUM_VERTICES]; // One set for each frame buffer.
    /* 0x6A0 */ s16 angle[ELECTRO_NUM_STRANDS];
    /* 0x6A4 */ s16 spin[ELECTRO_NUM_STRANDS];
    /* 0x6A8 */ s16 twist[ELECTRO_NUM_STRANDS];
    /* 0x6AC */ f32 progress;
    /* 0x6B0 */ f32 growTime;
    /* 0x6B4 */ f32 fadeTime;
    /* 0x6B8 */ f32 totalTime;
    /* 0x6BC */ f32 time;
    /* 0x6C0 */ Vec3f *pos;
    /* 0x6C4 */ struct MizarObject *owner;
    /* 0x6C8 */ Vec3f target;
    /* 0x6D4 */ Vec3f tip;
    /* 0x6E0 */ s32 buffer;
} MizarElectro;

/* Object data of the arcs that join a dying limb to Mizar, object 0x64. Starts like MizarElectro. */
typedef struct MizarDeath {
    /* 0x000 */ Triangle triangles[ELECTRO_NUM_TRIANGLES];
    /* 0x100 */ Vertex vertices[2][ELECTRO_NUM_VERTICES]; // One set for each frame buffer.
    /* 0x6A0 */ s16 angle[ELECTRO_NUM_STRANDS];
    /* 0x6A4 */ s16 spin[ELECTRO_NUM_STRANDS];
    /* 0x6A8 */ s16 twist[ELECTRO_NUM_STRANDS];
    /* 0x6AC */ Vec3f target;
    /* 0x6B8 */ s16 limb;
    /* 0x6BA */ u8 visible;
    /* 0x6BB */ u8 buffer;
    /* 0x6BC */ struct MizarObject *owner;
} MizarDeath;

/* Object data of the shock wave. */
typedef struct MizarImpact {
    /* 0x00 */ SoundMask *sound;
    /* 0x04 */ f32 timer;
    /* 0x08 */ f32 fadeStart;
    /* 0x0C */ f32 lifetime;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 scale;
    /* 0x18 */ s32 damage;
} MizarImpact;

/* Object data of a rock in the rock storm. */
typedef struct MizarRock {
    /* 0x00 */ unkResetColourCycle *colour;
    /* 0x04 */ f32 path[ROCK_PATH_LENGTH * 3];
    /* 0x40 */ Vec3f direction;
    /* 0x4C */ f32 speed;
    /* 0x50 */ Vec3f normal;
    /* 0x5C */ f32 radius;
    /* 0x60 */ f32 timer;
    /* 0x64 */ f32 distance; // From the camera.
    /* 0x68 */ f32 pitch;
    /* 0x6C */ u8 red;
    /* 0x6D */ u8 green;
    /* 0x6E */ u8 blue;
    /* 0x70 */ s16 waypoint;
    /* 0x72 */ s16 spin;
    /* 0x74 */ s16 type;
    /* 0x76 */ s16 state;
} MizarRock;

/* Object data of a piece thrown from Mizar or from a monolith. */
typedef struct MizarBit {
    /* 0x00 */ f32 gravity;
    /* 0x04 */ f32 life;
    /* 0x08 */ f32 spinLife; // Spins once life falls below this.
    /* 0x0C */ s16 spin;
    /* 0x0E */ s16 active;
    /* 0x10 */ f32 (*matrix)[4];
} MizarBit;

typedef struct MizarMonolith {
    /* 0x00 */ s32 shattered;
} MizarMonolith;

/* Level entry at Object 0x3C. Marker and camera objects read different fields. */
typedef struct MizarEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u16 unkC;
    /* 0x0E */ u8 type;
    /* 0x0F */ u8 index;
} MizarEntry;

/* Level entry of the marker that spawns Mizar. */
typedef struct MizarMarkerEntry {
    /* 0x00 */ u8 pad0[0xB];
    /* 0x0B */ u8 unkB;
} MizarMarkerEntry;

/* Level entry built on the stack for objSetupObject. */
typedef struct MizarSpawn {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 padA[0x2];
} MizarSpawn;

typedef struct MizarPartSpawn {
    /* 0x00 */ MizarSpawn common;
    /* 0x0C */ u8 padC[0x24];
} MizarPartSpawn;

typedef struct MizarShadow {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ u8 alpha;
} MizarShadow;

/* Player fields used by Mizar. ControlPlayer in charControl.h is the same object. */
typedef struct MizarPlayer {
    /* 0x000 */ u8 pad0[0x18E];
    /* 0x18E */ u8 unk18E;
    /* 0x18F */ u8 pad18F[0x3D9];
    /* 0x568 */ u8 unk568;
    /* 0x569 */ u8 pad569[0x5F];
    /* 0x5C8 */ s16 unk5C8;
} MizarPlayer;

typedef struct MizarHeight {
    /* 0x00 */ f32 y;
} MizarHeight;

typedef struct MizarMatrices {
    /* 0x000 */ u8 pad0[0x80];
    /* 0x080 */ Matrix matrices[2];
    /* 0x100 */ u8 pad100[0x2B];
    /* 0x12B */ u8 current;
} MizarMatrices;

/* Object fields used by Mizar. */
typedef struct MizarObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x4];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 frame;
    /* 0x2C */ u8 pad2C[0x8];
    /* 0x34 */ f32 radius;
    /* 0x38 */ u8 pad38[0x1];
    /* 0x39 */ u8 opacity;
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ s8 animIndex;
    /* 0x3C */ void *entry;
    /* 0x40 */ MizarObjectHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[0x2];
    /* 0x4C */ ObjectHit *hit;
    /* 0x50 */ MizarShadow *shadow;
    /* 0x54 */ ObjectLighting *lighting;
    /* 0x58 */ u8 pad58[0x4];
    /* 0x5C */ MizarMatrices *matrices;
    /* 0x60 */ u8 pad60[0x8];
    /* 0x68 */ union {
        Mizar *mizar;
        MizarPlayer *player;
        MizarFireBall *fireBall;
        MizarEyeBeam *eyeBeam;
        MizarElectro *electro;
        MizarDeath *death;
        MizarImpact *impact;
        MizarRock *rock;
        MizarBit *bit;
        MizarMonolith *monolith;
        s32 *triggered;
    };
    /* 0x6C */ MizarModelInstance **models;
    /* 0x70 */ u8 pad70[0x4];
    /* 0x74 */ LightSource **lights;
    /* 0x78 */ CamLight **camLights;
    /* 0x7C */ u8 *collision;
    /* 0x80 */ u8 pad80[0x4];
    /* 0x84 */ u32 triggers; // Particle triggers to run.
    /* 0x88 */ u8 pad88[0x17];
    /* 0x9F */ u8 unk9F;
} MizarObject;

/* Size: 0x10 bytes */
typedef struct MizarFlare {
    /* 0x00 */ Vec3f *pos;
    /* 0x04 */ Vec3f *target;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 scale;
    /* 0x0C */ s16 angle;
} MizarFlare;

/* Size: 0xC bytes */
typedef struct MizarLimb {
    /* 0x00 */ s16 joint;
    /* 0x02 */ s16 lastJoint;
    /* 0x04 */ s16 firstSphere;
    /* 0x06 */ s16 lastSphere;
    /* 0x08 */ s16 health;
    /* 0x0A */ s16 unkA;
} MizarLimb;

/* Size: 0x20 bytes */
typedef struct MizarLimbState {
    /* 0x00 */ s16 targetYaw;
    /* 0x02 */ s16 targetPitch;
    /* 0x04 */ s16 targetRoll;
    /* 0x06 */ s16 yaw;
    /* 0x08 */ s16 pitch;
    /* 0x0A */ s16 roll;
    /* 0x0C */ f32 scale;
    /* 0x10 */ s16 health;
    /* 0x12 */ s8 hit;
    /* 0x13 */ s8 active;
    /* 0x14 */ f32 yawLag;
    /* 0x18 */ f32 pitchLag;
    /* 0x1C */ f32 rollLag;
} MizarLimbState;

/* The hit data of a rock is flagged once the rock heads for the player. */
typedef struct MizarRockHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
} MizarRockHit;

/* Size: 0x28 bytes. Same layout as TrackIntersect in track.c, which clears all of it. */
typedef struct MizarIntersect {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f normal; // The position, for trackNearestIntersection.
    /* 0x10 */ f32 unk10[4];
    /* 0x20 */ s32 batchFlags;
    /* 0x24 */ u8 surfaceType;
    /* 0x25 */ u8 hitFlags;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ s8 unk27;
} MizarIntersect;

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

typedef struct MizarColour {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
} MizarColour;

/* Entry returned by hitVectorCheck. Same layout as HitResult in hit.c. */
typedef struct HitResult {
    /* 0x00 */ Object *obj;
    /* 0x04 */ ObjectHit *hit;
    /* 0x08 */ ObjectHitSphere *sphere;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ Vec3f pos;
} HitResult;

typedef struct ExplosionBlast {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ f32 falloffScale;
} ExplosionBlast;

/* Size: 0x14 bytes. Spawns object 0x13B. */
typedef struct MizarDebrisEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ f32 unk10;
} MizarDebrisEntry;

/* Size: 0x14 bytes. Shock wave. Spawns objects 0x313 and 0x327. */
typedef struct MizarImpactEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 damage;
    /* 0x0C */ f32 fadeStart;
    /* 0x10 */ f32 lifetime;
} MizarImpactEntry;

/* Size: 0x24 bytes. Spawns object 0x14A. */
typedef struct MizarShockEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8 unk1C;
    /* 0x20 */ s32 unk20;
} MizarShockEntry;

/* Size: 0x24 bytes. Spawns object 0x252. */
typedef struct MizarFireBallEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 spin;
    /* 0x0C */ f32 speed;
    /* 0x10 */ Vec3f direction;
    /* 0x1C */ f32 distance;
    /* 0x20 */ MizarObject *owner;
} MizarFireBallEntry;

/* Size: 0x18 bytes. Spawns object 0x30E. */
typedef struct MizarEyeBeamEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 targetX;
    /* 0x0C */ s16 targetY;
    /* 0x0E */ s16 targetZ;
    /* 0x10 */ f32 speed;
    /* 0x14 */ MizarObject *owner;
} MizarEyeBeamEntry;

/* Size: 0x2C bytes. Spawns objects 0x315 and 0x31B. */
typedef struct MizarElectroEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 padA[0x2];
    /* 0x0C */ s16 angle[ELECTRO_NUM_STRANDS];
    /* 0x10 */ s16 spin[ELECTRO_NUM_STRANDS];
    /* 0x14 */ s16 twist[ELECTRO_NUM_STRANDS];
    /* 0x18 */ f32 growTime;
    /* 0x1C */ f32 fadeTime;
    /* 0x20 */ f32 totalTime;
    /* 0x24 */ Vec3f *pos;
    /* 0x28 */ MizarObject *owner;
} MizarElectroEntry;

/* Size: 0xA bytes. Spawns objects 0x18E, 0x1A7 and 0x6F. */
typedef struct MizarRockEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 type;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
} MizarRockEntry;

/* Size: 0x10 bytes */
typedef struct MizarRocks {
    /* 0x00 */ f32 interval;
    /* 0x04 */ f32 elapsed;
    /* 0x08 */ s16 chances[3]; // Running totals.
} MizarRocks;

/* Size: 0x2C bytes. Piece of a wing. Spawns object 0x32A. */
typedef struct MizarWingBitEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 active;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 roll;
    /* 0x10 */ Vec3f direction;
    /* 0x1C */ f32 life;
    /* 0x20 */ f32 spinLife;
    /* 0x24 */ f32 speed;
    /* 0x28 */ f32 gravity;
} MizarWingBitEntry;

/* Size: 0x30 bytes. Read by mizarHandBitInit to throw an existing part. Starts like MizarWingBitEntry. */
typedef struct MizarHandBitEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 active;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 roll;
    /* 0x10 */ Vec3f direction;
    /* 0x1C */ f32 life;
    /* 0x20 */ f32 spinLife;
    /* 0x24 */ f32 speed;
    /* 0x28 */ f32 gravity;
    /* 0x2C */ f32 (*matrix)[4];
} MizarHandBitEntry;

/* Size: 0x20 bytes. Spawns object 0x64. */
typedef struct MizarDeathEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 padA[0x2];
    /* 0x0C */ MizarObject *owner;
    /* 0x10 */ s16 angle[ELECTRO_NUM_STRANDS];
    /* 0x14 */ s16 spin[ELECTRO_NUM_STRANDS];
    /* 0x18 */ s16 twist[ELECTRO_NUM_STRANDS];
    /* 0x1C */ s32 limb;
} MizarDeathEntry;

/* Size: 0x24 bytes. Piece of a rock. Spawns object 0x2EE. */
typedef struct MizarShardEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ f32 scale;
    /* 0x14 */ f32 speed;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8 unk1C;
    /* 0x20 */ s32 unk20;
} MizarShardEntry;

/* Size: 0x14 bytes. Spawns object 0x1CF. */
typedef struct MizarScorchEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ f32 speed;
    /* 0x10 */ f32 scale;
} MizarScorchEntry;

typedef struct MizarMonolithEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 yaw;
    /* 0x0C */ u8 scale;
} MizarMonolithEntry;

typedef struct MizarSetup {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u8 yaw;
} MizarSetup;

typedef struct MizarAISetup {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
} MizarAISetup;

// Inline variant of the tables read by updateColourCycle in textures.c.
// Each flare has room for 128 frames even when only four or five are used.
typedef struct MizarFlareFrame {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
    s32 time;
} MizarFlareFrame;

typedef struct MizarFlareTable {
    s32 numberFrames;
    s32 totalTime;
    MizarFlareFrame frames[128];
} MizarFlareTable;

#ifdef VERSION_pal
f32 gMizarAnimSpeeds[51] = {
    0.0120f, 0.0240f, 0.0120f, 0.0036f, 0.0036f, 0.0036f, 0.0048f, 0.0072f, 0.0072f, 0.0060f,
    0.0036f, 0.0060f, 0.0072f, 0.0108f, 0.0120f, 0.0120f, 0.0120f, 0.0120f, 0.0204f, 0.0240f,
    0.0120f, 0.0108f, 0.0108f, 0.0120f, 0.0120f, 0.0120f, 0.0120f, 0.0240f, 0.0240f, 0.0096f,
    0.0096f, 0.0096f, 0.0096f, 0.0144f, 0.0480f, 0.0024f, 0.0120f, 0.0024f, 0.0024f, 0.0072f,
    0.0120f, 0.0120f, 0.0120f, 0.0120f, 0.0120f, 0.0120f, 0.0120f, 0.0024f, 0.0120f, 0.0024f,
    0.0036f,
};
#else
f32 gMizarAnimSpeeds[51] = {
    0.010f, 0.020f, 0.010f, 0.003f, 0.003f, 0.003f, 0.004f, 0.006f, 0.006f, 0.005f,
    0.003f, 0.005f, 0.006f, 0.009f, 0.010f, 0.010f, 0.010f, 0.010f, 0.017f, 0.020f,
    0.010f, 0.009f, 0.009f, 0.010f, 0.010f, 0.010f, 0.010f, 0.020f, 0.020f, 0.008f,
    0.008f, 0.008f, 0.008f, 0.012f, 0.040f, 0.002f, 0.010f, 0.002f, 0.002f, 0.006f,
    0.010f, 0.010f, 0.010f, 0.010f, 0.010f, 0.010f, 0.010f, 0.002f, 0.010f, 0.002f,
    0.003f,
};
#endif

#ifdef VERSION_pal
MizarFlareTable gMizarFlareTables[4] = {
    { 5, 175, { { 0, 0, 0, 0, 50 }, { 0, 0, 0, 0, 25 }, { 255, 0, 0, 255, 25 },
                { 0, 0, 0, 0, 25 }, { 0, 0, 0, 0, 50 } } },
    { 5, 150, { { 0, 0, 0, 0, 25 }, { 0, 0, 0, 0, 25 }, { 0, 255, 0, 255, 50 },
                { 0, 0, 0, 0, 25 }, { 0, 0, 0, 0, 25 } } },
    { 5, 150, { { 0, 0, 0, 0, 25 }, { 0, 0, 0, 0, 25 }, { 0, 100, 255, 255, 50 },
                { 0, 0, 0, 0, 25 }, { 0, 0, 0, 0, 25 } } },
    { 4, 100, { { 0, 0, 0, 0, 25 }, { 140, 14, 244, 255, 25 },
                { 0, 0, 0, 0, 25 }, { 0, 0, 0, 0, 25 } } },
};
#else
MizarFlareTable gMizarFlareTables[4] = {
    { 5, 210, { { 0, 0, 0, 0, 60 }, { 0, 0, 0, 0, 30 }, { 255, 0, 0, 255, 30 },
                { 0, 0, 0, 0, 30 }, { 0, 0, 0, 0, 60 } } },
    { 5, 180, { { 0, 0, 0, 0, 30 }, { 0, 0, 0, 0, 30 }, { 0, 255, 0, 255, 60 },
                { 0, 0, 0, 0, 30 }, { 0, 0, 0, 0, 30 } } },
    { 5, 180, { { 0, 0, 0, 0, 30 }, { 0, 0, 0, 0, 30 }, { 0, 100, 255, 255, 60 },
                { 0, 0, 0, 0, 30 }, { 0, 0, 0, 0, 30 } } },
    { 4, 120, { { 0, 0, 0, 0, 30 }, { 140, 14, 244, 255, 30 },
                { 0, 0, 0, 0, 30 }, { 0, 0, 0, 0, 30 } } },
};
#endif

unkResetColourCycle gMizarFlareCycles[4] = {
    { 0, 0, 0, 0, 0, 0, (unkResetColourCycle *) &gMizarFlareTables[0] },
    { 0, 0, 0, 0, 0, 0, (unkResetColourCycle *) &gMizarFlareTables[1] },
    { 0, 0, 0, 0, 0, 0, (unkResetColourCycle *) &gMizarFlareTables[2] },
    { 0, 0, 0, 0, 0, 0, (unkResetColourCycle *) &gMizarFlareTables[3] },
};

MizarFlare gMizarFlare0 = { NULL, NULL, -1, 16, 0 };
MizarFlare gMizarFlare1 = { NULL, NULL, -1, 16, 0 };
SoundMask *gMizarBitSound = NULL;
MizarObject *gMizarObj1150 = NULL;
MizarObject *gMizarObj1154 = NULL;
MizarObject *gMizarObj1158 = NULL;
MizarObject *gMizarObj115C = NULL;
#ifdef VERSION_pal
UnkScreenStruct gMizarFade = { 0x80, 100, 255, 255, 12, 0 };
#else
UnkScreenStruct gMizarFade = { 0x80, 100, 255, 255, 15, 0 };
#endif
MizarObject *gMizarCutObject = NULL;
Matrix gMizarBitMatrix = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};

MizarLimb gMizarLimbs[MIZAR_NUM_LIMBS] = {
    { 0, 1, 127, 133, 32767, 0 },
    { 2, 3, 134, 137, 32767, 0 },
    { 4, 4, 139, 139, 10000, 0 },
    { 5, 5, 139, 139, 10000, 0 },
    { 6, 17, 138, 138, 30000, 0x100 },
    { 18, 20, 100, 117, 20000, 0x100 },
    { 21, 29, 118, 126, 20000, 0x100 },
    { 30, 32, 0, 25, 32767, 0 },
    { 33, 35, 26, 51, 32767, 0 },
    { 36, 38, 52, 75, 32767, 0 },
    { 39, 41, 76, 99, 32767, 0 },
};

u8 gMizarFootPoints = 0x0F;
u8 gMizarUnusedPointMask = 0x10;
s32 gMizarNumPlanes = 0;
s32 gMizarNumSpots = 0;
s32 gMizarNumRestarts = 0;
s16 gMizarCutYaw = 0;
s32 gMizarNumRockPos = 0;
MizarRocks gMizarRocks = { 0.5f, 0.0f, { 60, 80, 100 } };
s32 gMizarRockCount = 0;
SoundMask *gMizarRockSound = NULL;
MizarObject *gMizarRockSoundObj = NULL;
s32 gMizarBeamDone = 0;
s16 gMizarCutAngle = 0;
s16 gMizarFindFloor = 1;
SoundMask *gMizarFireBallSounds[2] = { NULL, NULL };
Vec3f *gMizarCutTarget = NULL;
f32 gMizarCutHeight = 400.0f;
f32 gMizarCutRadius = 400.0f;
s32 gMizarFireBallSound = 0;
s32 gMizarFireBallExploding = 0;

Triangle gMizarEyeBeamTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0x7E0, 0 }, { 0x7E0, 0x1E0 }, { 0, 0 } },
    { { { BACKFACE_DRAW, 1, 2, 3 } }, { 0x7E0, 0x1E0 }, { 0, 0 }, { 0, 0x1E0 } },
};

f32 gMizarElectroWidths[ELECTRO_NUM_POINTS] = {
    0.6f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 0.6f, 0.8f, 1.0f,
};

Vertex gMizarElectroVertices[7] = {
    { -20, 128, -20, 255, 255, 255, 255 },
    { -20, -128, -20, 255, 255, 255, 255 },
    { 0, 128, -10, 255, 255, 255, 255 },
    { 0, 0, 0, 255, 255, 255, 255 },
    { 0, -128, -10, 255, 255, 255, 255 },
    { 20, 128, -20, 255, 255, 255, 255 },
    { 20, -128, -20, 255, 255, 255, 255 },
};

// The polygon list starts on a doubleword boundary.
union {
    Triangle triangles[6];
    u64 alignment;
} gMizarElectroTriangles = { {
    { { { BACKFACE_DRAW, 0, 2, 3 } }, { 0x7E0, 0 }, { 0, 0 }, { 0, 0xE0 } },
    { { { BACKFACE_DRAW, 0, 3, 1 } }, { 0x7E0, 0 }, { 0, 0xE0 }, { 0x7E0, 0x1E0 } },
    { { { BACKFACE_DRAW, 3, 4, 1 } }, { 0, 0xE0 }, { 0, 0x1E0 }, { 0x7E0, 0x1E0 } },
    { { { BACKFACE_DRAW, 2, 5, 3 } }, { 0, 0 }, { 0x7E0, 0 }, { 0, 0xE0 } },
    { { { BACKFACE_DRAW, 5, 6, 3 } }, { 0x7E0, 0 }, { 0x7E0, 0x1E0 }, { 0, 0xE0 } },
    { { { BACKFACE_DRAW, 3, 6, 4 } }, { 0, 0xE0 }, { 0x7E0, 0x1E0 }, { 0, 0x1E0 } },
} };
u32 gMizarElectroColours[ELECTRO_NUM_STRANDS] = { 0x00FF64FF, 0x0064FFFF };

// RunLink resolves these relative to the overlay BSS.
s16 *gMizarTiltNext;
s16 gMizarTiltList[128];
s32 gMizarMoveChanges;
MizarObject *gMizarObjs110[6];
MizarObject *gMizarObjs128[6];
Matrix gMizarMtx140;
Matrix gMizarMtx180;
MizarObject *gMizarObjs1C0[9];
Matrix gMizarMtx1E8[9];
MizarObject *gMizarObjs428[3];
Matrix gMizarMtx438[3];
MizarObject *gMizarObj4F8;
Matrix gMizarMtx500;
MizarObject *gMizarMonolithBits[6];
MizarLimbState gMizarLimbStates[MIZAR_NUM_LIMBS];
f32 gMizarSphereRadii[140];
f32 gMizarJointPos[MIZAR_NUM_JOINTS * 3]; // Three floats for each joint.
Vec3f gMizarPoints[MIZAR_NUM_POINTS];
f32 gMizarPlanes[10 * 4]; // Normal and distance.
f32 gMizarSpots[10 * 3]; // Three floats for each spot. The height to fly at is y.
Vec3f gMizarCutPos;
f32 gMizarRestartPos[10 * 3];
f32 gMizarRockPos[ROCK_PATH_LENGTH * 3]; // Path of the rocks. The first position is where they start.
Vec3f gMizarSweepPos;
s16 gMizarSweepAngle;
Vec3f gMizarCutCentre;
f32 gMizarCutBaseY;
f32 gMizarSweepWidth;
MizarColour gMizarElectroColour;
u8 gMizarBssD28[0x8];

void camPushFloatModelMtx(Gfx **dlist, Mtx **mtx, Matrix mf);
void camDoSpriteDirect(Gfx **dlist, Mtx **mtx, Vertex **vtx, Sprite *sprite, s16 x, s16 y, s16 z, s16 angle, f32 scale,
                       f32 arg9, s32 flags, u8 arg11);
void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 arg7, f32 scale);
void bloodHitSpriteAdd(f32 x, f32 y, f32 z, s32 opacity, s32 type);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);

void mizarFindPointNearLight(MizarObject *obj, LightSource *light, f32 *x, f32 *y, f32 *z);
void mizarDrawFlare(MizarObject *obj, Mizar *mizar, MizarFlare *flare, Gfx **dList, Mtx **mtx,
                                      Vertex **vtx);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void camStartShake(s32 camNo, f32 attack, f32 sustain, f32 decay, s32 magnitude);
void frontSetInstrumentsHide(s32 hide);
void hitInitObjectHit(MizarObject *obj, s32 health, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 arg10, u16 flags);
void lightObject(MizarObject *obj, MizarModelInstance *instance, ObjectLighting *lighting, f32 *joints);
s32 mainGetNextCharacter(void);
void mathSeed(u32 seed);
void modGenAnimMatrices(MizarModelInstance *instance, MizarModel *model, MizarObject *obj, f32 scaleY, f32 offsetY);
s32 objAnimSetMove(MizarObject *obj, s32 move, f32 frame);
void objAnimTextures(MizarObject *obj, MizarModel *model, MizarModelInstance *instance, s32 updateRate);
void objEnsureNotTargetted(MizarObject *obj);
void objFreeObject(MizarObject *obj);
MizarObject **objGetObjList(s32 *first, s32 *last);
MizarObject *objGetPlayerNo(s32 playerNo);
MizarObject *objSetupObject(void *entry, s32 spawnFlags);
void partUpdateTriggers(MizarObject *obj, s32 updateRate);
void partAdjustScaling(f32 scale);
void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch);
s32 objAnimDframe(MizarObject *obj, f32 speed, f32 updateRate);
void objDrawTracer(Gfx **dList, Vertex **vtx, TextureHeader *texture, Triangle *triangles, Vec3f *start, Vec3f *end,
                   f32 width, u32 primColour, u32 envColour, s32 flags);
s32 objMoveXYZ(MizarObject *obj, f32 x, f32 y, f32 z);
void *sparkAdd(SparkParams *params);
s32 texAnimateSprite(TextureSprite *sprite, u32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void trackMakePolylist(s32 count, Vec3f *start, Vec3f *end, f32 *radius, u32 flags, s32 arg5, s32 arg6);
s32 trackGetIntersect(MizarObject *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, MizarIntersect *result);
s32 trackGetPlayerIntersect(MizarObject *obj, Vec3f *target, Vec3f *starts, Vec3f *ends, f32 *radii, Vec3f *offsets,
                            u16 *surfaces, MizarIntersect *results, s32 count, s32 *nearest, Vec3f *normalSum);
s32 trackNearestIntersection(MizarObject *obj, Vec3f *start, Vec3f *end, MizarIntersect *result, s32 arg4, s32 arg5);
s32 hitGetHeights(f32 x, f32 z, s32 flags, MizarHeight ***heights);
s32 trackGetHeights(f32 x, f32 z, s32 flags, MizarHeight ***heights);

// Called through RunLink, although it is in this overlay.
void rl_mizarHandBitInit(MizarObject *obj, MizarHandBitEntry *entry);

void mizarEndCombatForCut(MizarObject *obj, Mizar *mizar);
void mizarSetLimbHittable(MizarObject *obj, s32 limb, s32 active);
void mizarSetAnimMove(MizarObject *obj, Mizar *mizar, s32 animIndex, f32 frame);
s16 mizarStepAngleToTarget(s16 from, s16 to, s16 rate, s32 updateRate);
void mizarBeginGroundFight(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarChooseGroundAttack(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarBreakElectroArm(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarBreakSlamArm(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarRunExplosiveDefeat(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarFinishAlternateDefeat(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarRestoreArmScale(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarStartOpeningRockStorm(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarTakeOffForAttackRun(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarFlyAttackRuns(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarBrakeAndTurn(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarFlyHome(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarFlyToCutPosAndFall(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarCrashLand(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarFlyRandomSpots(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarDescendAndLand(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarUpdateRockStormState(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarSetupRestartFlight(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarTakeOffAndHover(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarHoldFlightHeight(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarTurnToTargetYaw(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarUpdateAnimation(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF);
void mizarAttackGroundSlam(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackFlyingSlam(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackGroundFireBalls(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackFlyingFireBalls(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackGroundEyeBeams(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackFlyingEyeBeams(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackElectroSweep(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarAttackRockStorm(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarReactHeadHitWithArm(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarReactHeadHitArmless(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateMovement(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateAttackGlow(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateWingDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateFlightEffects(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateHeadDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateElectroArmDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateSlamArmDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarUpdateVoiceSound(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF);
void mizarStartElectroArmCut(MizarObject *obj, Mizar *mizar);
void mizarStartSlamArmCut(MizarObject *obj, Mizar *mizar);
void mizarStartExplosiveDefeat(MizarObject *obj, Mizar *mizar);
void mizarStartAlternateDefeat(MizarObject *obj, Mizar *mizar);
void mizarEndFlightCombat(MizarObject *obj, Mizar *mizar);
void mizarStartAttackRun(MizarObject *obj, Mizar *mizar);
void mizarStartRelocation(MizarObject *obj, Mizar *mizar);
void mizarStartFlightHome(MizarObject *obj, Mizar *mizar);
void mizarStartFlightToCutPos(MizarObject *obj, Mizar *mizar);
void mizarStartSpotFlight(MizarObject *obj, Mizar *mizar);
s32 mizarFlyTowardPoint(MizarObject *obj, Mizar *mizar, Vec3f *target, s16 yaw, s32 updateRate,
                                     f32 updateRateF);
void mizarShrinkDestroyedLimb(MizarObject *obj, s32 limbIndex);
f32 rockstormGetDopplerPitch(MizarObject *obj, MizarRock *rock, f32 updateRate);

void mizarSetup(MizarObject *obj, MizarSetup *setup) {
    obj->trans.rotation.x = (setup->yaw & 0x3F) << 10;
}

void mizarAISetup(MizarObject *obj, MizarAISetup *setup) {
    obj->trans.rotation.x = setup->unkC;
    obj->trans.rotation.y = setup->unkA;
}

s16 *mizarTiltList(UNUSED MizarObject *obj) {
    return gMizarTiltList;
}

void mizarLightUp(MizarObject *obj, ObjectLighting *lighting) {
    s32 i;
    s32 j;
    s32 intensity;
    LightLevelHeader *level;
    s32 strongest;
    LightSource *light;
    ObjectLightEntry *entry;
    f32 distance;
    f32 cone;
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 min;
    s32 scale;
    LightSource **lights;
    s32 count;
    s32 weakest;

    lighting->numLights = 1;
    strongest = 0;
    level = (LightLevelHeader *) levelGetLevel();
    lights = lightGetLights(&count);
    for (i = 0; i < count; i++) {
        light = lights[i];
        if ((light->flags & 1) && light->intensity != 0) {
            if (light->type != LIGHT_DIRECTIONAL) {
                mizarFindPointNearLight(obj, light, &x, &y, &z);
                dx = light->pos.x - x;
                dy = light->pos.y - y;
                dz = light->pos.z - z;
                intensity = 0;
                distance = (dx * dx) + (dz * dz);
                switch (light->type) {
                    case LIGHT_CYLINDER:
                        if (distance < light->radiusSquare && light->minY < y && y <= light->maxY) {
                            intensity = lightDistanceCalc(light->intensityF, sqrtf(distance), light->radiusInverse,
                                                          light->falloff);
                        }
                        break;
                    case LIGHT_SPOT:
                        distance += dy * dy;
                        if (distance < light->radiusSquare) {
                            distance = sqrtf(distance);
                            cone = lightDirectionCalc(light->direction.x, light->direction.y, light->direction.z, dx,
                                                      dy, dz, distance);
                            if (cone > 0.0f) {
                                intensity = lightDistanceCalc(light->intensityF, distance, light->radiusInverse,
                                                              light->falloff) *
                                            cone;
                            }
                        }
                        break;
                    default:
                        distance += dy * dy;
                        if (distance < light->radiusSquare) {
                            intensity = lightDistanceCalc(light->intensityF, sqrtf(distance), light->radiusInverse,
                                                          light->falloff);
                        }
                        break;
                }
            } else {
                dx = light->direction.x;
                dy = light->direction.y;
                dz = light->direction.z;
                intensity = light->intensity;
            }
            if (intensity != 0) {
                if ((light->flags & 0x20) && strongest < intensity) {
                    strongest = intensity;
                }
                if (lighting->numLights < LIGHT_ENTRIES) {
                    entry = &lighting->lights[lighting->numLights];
                    lighting->numLights++;
                } else {
                    entry = &lighting->lights[1];
                    weakest = entry->max;
                    for (j = 2; j < LIGHT_ENTRIES; j++) {
                        if (lighting->lights[j].max < weakest) {
                            entry = &lighting->lights[j];
                            weakest = entry->max;
                        }
                    }
                    if (entry->max >= intensity) {
                        entry = NULL;
                    }
                }
                if (entry != NULL) {
                    entry->x = dx;
                    entry->y = dy;
                    entry->z = dz;
                    entry->shift = 0;
                    entry->unkC = (1 << (8 - lighting->lights[0].shift)) << 6;
                    entry->max = intensity;
                    entry->min = 0;
                    entry->range = intensity;
                    entry->unk10 = intensity << lighting->lights[0].shift;
                    entry->table = light->table;
                }
            }
        }
    }
    if (level->lightOverride != 0) {
        min = level->lightMin;
        intensity = level->lightMax - min;
    } else {
        min = lighting->min;
        intensity = lighting->max - min;
    }
    if (strongest >= 64) {
        scale = 319 - strongest;
        min = (scale * min) >> 8;
        intensity = (scale * intensity) >> 8;
    }
    lighting->lights[0].max = min + intensity;
    lighting->lights[0].range = intensity;
    lighting->lights[0].min = min;
    lighting->lights[0].unk10 = intensity << lighting->lights[0].shift;
}

// Finds the point on the model closest to a light.
void mizarFindPointNearLight(MizarObject *obj, LightSource *light, f32 *x, f32 *y, f32 *z) {
    MizarModelInstance *instance;
    MizarModel *model;
    s32 i;
    f32 *closest;
    Vec3f *corner;
    Vec3f corners[8];
    f32 nearX;
    f32 nearY;
    f32 nearZ;
    f32 distance;
    f32 best;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 *matrix;

    instance = obj->models[obj->modelIndex];
    model = instance->model;
    if (model->numJoints != 0 && instance->unkA == 0) {
        best = MIZAR_FAR_DISTANCE;
        for (i = 0; i < model->numJoints; i++) {
            matrix = &instance->matrices[instance->matrixSet][i << 4];
            x1 = light->pos.x - matrix[12];
            y1 = light->pos.y - matrix[13];
            z1 = light->pos.z - matrix[14];
            distance = (x1 * x1) + (y1 * y1) + (z1 * z1);
            if (distance < best) {
                closest = matrix;
                best = distance;
            }
        }
        *x = closest[12];
        *y = closest[13];
        *z = closest[14];
    } else {
        nearX = obj->trans.x_position + (model->minX * obj->trans.scale);
        nearY = obj->trans.y_position + (model->minY * obj->trans.scale);
        nearZ = obj->trans.z_position + (model->minZ * obj->trans.scale);
        x2 = obj->trans.x_position + (model->maxX * obj->trans.scale);
        y2 = obj->trans.y_position + (model->maxY * obj->trans.scale);
        z2 = obj->trans.z_position + (model->maxZ * obj->trans.scale);
        corners[0].x = nearX;
        corners[0].y = nearY;
        corners[0].z = nearZ;
        corners[1].x = x2;
        corners[1].y = nearY;
        corners[1].z = nearZ;
        corners[2].x = x2;
        corners[2].y = nearY;
        corners[2].z = z2;
        corners[3].x = nearX;
        corners[3].y = nearY;
        corners[3].z = z2;
        corners[4].x = nearX;
        corners[4].y = y2;
        corners[4].z = nearZ;
        corners[5].x = x2;
        corners[5].y = y2;
        corners[5].z = nearZ;
        corners[6].x = x2;
        corners[6].y = y2;
        corners[6].z = z2;
        corners[7].x = nearX;
        corners[7].y = y2;
        corners[7].z = z2;
        best = MIZAR_FAR_DISTANCE;
        corner = corners;
        for (i = 0; i < 8; i++) {
            x1 = light->pos.x - corner->x;
            y1 = light->pos.y - corner->y;
            z1 = light->pos.z - corner->z;
            if ((x1 * x1) + (y1 * y1) + (z1 * z1) < best) {
                best = (x1 * x1) + (y1 * y1) + (z1 * z1);
                nearX = corner->x;
                nearY = corner->y;
                nearZ = corner->z;
            }
            corner++;
        }
        *x = nearX;
        *y = nearY;
        *z = nearZ;
    }
}

void mizarDrawEffects(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    Mizar *mizar;
    MizarModel *model;
    MizarModelInstance *part;
    MizarModelInstance *instance;
    f32 *matrix;

    mizar = obj->mizar;
    if (mizar->flaresVisible != 0) {
        mizarDrawFlare(obj, mizar, &gMizarFlare0, dList, mtx, vtx);
        mizarDrawFlare(obj, mizar, &gMizarFlare1, dList, mtx, vtx);
    }
    instance = obj->models[obj->modelIndex];
    if (instance->unkA == 0 && mizar->partsVisible != 0) {
        if (mizar->partSet != 0) {
            part = obj->header->parts[1];
        } else {
            part = obj->header->parts[2];
        }
        model = part->model;
        matrix = &instance->matrices[instance->matrixSet][gMizarLimbs[2].joint << 4];
        matrix[3] = 0.0f;
        matrix[7] = 0.0f;
        matrix[11] = 0.0f;
        matrix[15] = 1.0f;
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, mizar->partAlpha);
        camPushFloatModelMtx(dList, mtx, (f32 (*)[4]) matrix);
        fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_PHYSICAL_TO_K0(part->matrices[part->matrixSet]), 0, 24),
                   (u32) OS_PHYSICAL_TO_K0(part->vertices));
        gSPDisplayList((*dList)++, OS_PHYSICAL_TO_K0(model->dList));
        if (mizar->partSet != 0) {
            part = obj->header->parts[3];
        } else {
            part = obj->header->parts[4];
        }
        model = part->model;
        matrix = &instance->matrices[instance->matrixSet][gMizarLimbs[3].joint << 4];
        matrix[3] = 0.0f;
        matrix[7] = 0.0f;
        matrix[11] = 0.0f;
        matrix[15] = 1.0f;
        camPushFloatModelMtx(dList, mtx, (f32 (*)[4]) matrix);
        fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_PHYSICAL_TO_K0(part->matrices[part->matrixSet]), 0, 24),
                   (u32) OS_PHYSICAL_TO_K0(part->vertices));
        gSPDisplayList((*dList)++, OS_PHYSICAL_TO_K0(model->dList));
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8), 0);
        camRestoreModelMtx(dList);
        texDPInit(dList);
    }
}

// Draws a flare that brightens as it points at the camera.
void mizarDrawFlare(MizarObject *obj, Mizar *mizar, MizarFlare *flare, Gfx **dList, Mtx **mtx,
                                      Vertex **vtx) {
    f32 length;
    Camera *camera;
    Matrix *invProj;
    Vec3f toCamera;
    Vec3f direction;
    Vec3f view;
    f32 facing;
    f32 viewing;
    f32 strength;
    f32 size;
    f32 scale;
    f32 spin;
    s16 x;
    s16 y;
    s16 z;
    Sprite *sprite;

    camera = camGetPtr();
    invProj = camGetInvProjMtx();
    toCamera.f[0] = camera->trans.x_position - flare->pos->x;
    toCamera.f[1] = camera->trans.y_position - flare->pos->y;
    toCamera.f[2] = camera->trans.z_position - flare->pos->z;
    length = sqrtf((toCamera.f[0] * toCamera.f[0]) + (toCamera.f[1] * toCamera.f[1]) + (toCamera.f[2] * toCamera.f[2]));
    toCamera.f[0] /= length;
    toCamera.f[1] /= length;
    toCamera.f[2] /= length;
    direction.f[0] = flare->target->x - flare->pos->x;
    direction.f[1] = flare->target->y - flare->pos->y;
    direction.f[2] = flare->target->z - flare->pos->z;
    length = sqrtf((direction.f[0] * direction.f[0]) + (direction.f[1] * direction.f[1]) + (direction.f[2] * direction.f[2]));
    direction.f[0] /= length;
    direction.f[1] /= length;
    direction.f[2] /= length;
    facing = (direction.f[0] * toCamera.f[0]) + (direction.f[1] * toCamera.f[1]) + (direction.f[2] * toCamera.f[2]);
    view.f[0] = (*invProj)[2][0];
    view.f[1] = (*invProj)[2][1];
    view.f[2] = (*invProj)[2][2];
    viewing = (view.f[0] * toCamera.f[0]) + (view.f[1] * toCamera.f[1]) + (view.f[2] * toCamera.f[2]);
    strength = facing * viewing;
    if (strength > 0.7071f) {
        sprite = obj->header->parts[0];
        strength *= (strength - 0.7071f) * 3.4141345f;
        size = flare->scale * 0.0625f;
        scale = mizar->flareColour->alpha * (2.0f / 255.0f);
        scale *= strength * size;
        spin = mizar->flareColour->alpha * (1.0f / 255.0f);
        flare->angle += (s16) (mizar->flareSpin * spin);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, mizar->flareColour->alpha);
        x = flare->pos->x;
        y = flare->pos->y;
        z = flare->pos->z;
        camDoSpriteDirect(dList, mtx, vtx, sprite, x, y, z, flare->angle, scale, 0.0f, 0xC, mizar->flareColour->alpha);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    }
}

void mizarHitCallBack(MizarObject *target, MizarObject *obj, HitResult *result) {
    Mizar *mizar;
    s32 i;
    Vec3f velocity;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    s32 brightness;
    s32 min;
    s32 max;
    s32 yaw;
    s32 pitch;
    Vec3s angle;

    mizar = target->mizar;
    if (result->sphere->unk2F > 0) {
        if (obj->behaviorId == 0x9E) {
            brightness = target->lighting->scale * 255.0f;
            dx = -obj->velocity.x;
            dy = -obj->velocity.y;
            dz = -obj->velocity.z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            yaw = (s16) (Arctanf(dx, dz) + 0x8000);
            pitch = (s16) Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            if (mizar->flags & 0x20) {
                min = 1;
                max = 4;
            } else {
                min = 5;
                max = 10;
            }
            for (i = 0; i < 6; i++) {
                velocity.x = 0.0f;
                velocity.y = 0.0f;
                velocity.z = -(f32) mathRnd(min, max);
                angle.x = mathRnd(-0x1000, 0x1000) + yaw;
                angle.y = mathRnd(-0x1000, 0x1000) + pitch;
                mathOneFloatPY(&angle, &velocity);
                bloodSpurtAdd(result->pos.x, result->pos.y, result->pos.z, velocity.x, velocity.y, velocity.z,
                              brightness, 4, 2.0f);
            }
        } else if (mizar->flags & 0x20) {
            bloodHitSpriteAdd(result->pos.x, result->pos.y, result->pos.z, target->lighting->scale * 255.0f, 4);
            amSndPlayXYZ(mathRnd(0xAB, 0xAD), result->pos.x, result->pos.y, result->pos.z, 4, NULL);
        }
    }
}

void mizarExplosionCallBack(MizarObject *obj, ExplosionBlast *blast, f32 damage) {
    s32 i;
    s32 j;
    s32 nearest;
    f32 best;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    ObjectHit *hit;
    ObjectHitSphere *sphere;
    MizarLimb *limb;
    f32 amount;
    s32 count;
    Vec3f *pos;

    pos = &blast->pos;
    hit = obj->hit;
    for (i = 0; i < MIZAR_NUM_LIMBS; i++) {
        limb = &gMizarLimbs[i];
        if (limb->firstSphere >= 0 && gMizarLimbStates[i].active != 0) {
            nearest = -1;
            best = MIZAR_FAR_DISTANCE;
            for (j = limb->firstSphere; j <= limb->lastSphere; j++) {
                sphere = &hit->unk40[j];
                dx = pos->x - sphere->unkC;
                dy = pos->y - sphere->unk10;
                dz = pos->z - sphere->unk14;
                distance = (dx * dx) + (dy * dy) + (dz * dz) - (sphere->unk24 * sphere->unk24);
                if (distance < best) {
                    best = distance;
                    nearest = j;
                }
            }
            if (nearest >= 0) {
                if (best < 0.0f) {
                    distance = 0.0f;
                } else {
                    distance = sqrtf(best);
                }
                if (distance <= blast->radius) {
                    amount = Cosf(blast->falloffScale * distance) * damage;
                    hit->unk6 -= (s16) amount;
                    count = limb->lastSphere - limb->firstSphere + 1;
                    amount /= count;
                    for (j = limb->firstSphere; j <= limb->lastSphere; j++) {
                        hit->unk40[j].unk2C += amount;
                    }
                }
            }
        }
    }
}

void mizarCutCamera(UNUSED MizarObject *obj, Camera *camera, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 lag;
    s16 yaw;
    s16 pitch;

    dx = (Sinf(gMizarCutAngle) * gMizarCutRadius) + gMizarCutCentre.x;
    dy = gMizarCutBaseY + gMizarCutHeight;
    dz = (Cosf(gMizarCutAngle) * gMizarCutRadius) + gMizarCutCentre.z;
    lag = 1.0f - Powerf(MIZAR_CAMERA_LAG, updateRate);
    camera->trans.x_position += (dx - camera->trans.x_position) * lag;
    camera->trans.y_position += (dy - camera->trans.y_position) * lag;
    camera->trans.z_position += (dz - camera->trans.z_position) * lag;
    dx = camera->trans.x_position - gMizarCutTarget->x;
    dy = camera->trans.y_position - gMizarCutTarget->y;
    dz = camera->trans.z_position - gMizarCutTarget->z;
    yaw = 0x8000 - Arctanf(dx, dz);
    pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
    camera->trans.rotation.x = dAngle(camera->trans.rotation.x, yaw, lag);
    camera->trans.rotation.y = dAngle(camera->trans.rotation.y, pitch, lag);
    camera->trans.rotation.z = dAngle(camera->trans.rotation.z, 0, lag);
}

// Replaces the placed marker with Mizar, then builds its parts and reads the arena markers.
void mizarInit(MizarObject *marker) {
    s32 i;
    MizarObject *obj;
    MizarObject *other;
    MizarObject **objs;
    s32 j;
    MizarModel *model;
    MizarModelInstance *instance;
    Mizar *mizar;
    MizarMarkerEntry *markerEntry;
    MizarEntry *entry;
    MizarObjectHeader *header;
    ObjectHit *hit;
    ObjectHitSphere *sphere;
    MizarBatch *batch;
    s32 k;
    f32 *point;
    MizarSpawn spawn;
    MizarPartSpawn partSpawn;
    s32 first;
    s32 last;
    UNUSED s32 pad[2];
    Vec3s angle;

    spawn.objectID = 0x1A3;
    spawn.size = sizeof(MizarSpawn);
    spawn.unk3 = 0;
    spawn.x = marker->trans.x_position;
    spawn.y = marker->trans.y_position;
    spawn.z = marker->trans.z_position;
    obj = objSetupObject(&spawn, 1);
    if (obj != NULL) {
        mizar = obj->mizar;
        markerEntry = marker->entry;
        obj->entry = NULL;
        mizar->yaw = marker->trans.rotation.x;
        mizar->yawTarget = mizar->yaw;
        header = obj->header;
        hitInitObjectHit(obj, MIZAR_HEALTH, 2, 1, header->unkB4, header->unkB6, header->unkB8, header->unkBC, header->unkC0,
                         -1.0f, 1.0f, 1);
        mizar->unkF = markerEntry->unkB;
        if (mizar->unkF != 0) {
            objAnimSetMove(obj, 6, 0.0f);
            mizar->flags |= 0x20;
        } else {
            objAnimSetMove(obj, 6, 0.0f);
            mizar->flags |= 1;
        }
        mizar->state = 0;
        mizar->shadowAlpha = obj->shadow->alpha;
        mathSeed(osGetCount());
        for (i = 0; i < MIZAR_NUM_LIMBS; i++) {
            gMizarLimbStates[i].targetYaw = 0;
            gMizarLimbStates[i].targetPitch = 0;
            gMizarLimbStates[i].targetRoll = 0;
            gMizarLimbStates[i].yaw = 0;
            gMizarLimbStates[i].pitch = 0;
            gMizarLimbStates[i].roll = 0;
            gMizarLimbStates[i].scale = 1.0f;
            gMizarLimbStates[i].health = gMizarLimbs[i].health;
            gMizarLimbStates[i].hit = 0;
            gMizarLimbStates[i].active = 0;
            gMizarLimbStates[i].yawLag = MIZAR_LIMB_LAG;
            gMizarLimbStates[i].pitchLag = MIZAR_LIMB_LAG;
            gMizarLimbStates[i].rollLag = MIZAR_LIMB_LAG;
        }
        mizar->home.x = marker->trans.x_position;
        mizar->home.y = marker->trans.y_position;
        mizar->home.z = marker->trans.z_position;
        mizar->homeYaw = marker->trans.rotation.x;
        mizar->maxSpeed = MIZAR_TOP_SPEED;
        instance = obj->models[obj->modelIndex];
        model = instance->model;
        batch = model->batches;
        for (j = 0; j < model->numberOfBatches; j++) {
            if (batch->textureIndex == 0x1F) {
                mizar->firstVertex = batch[0].verticesOffset;
                mizar->endVertex = batch[1].verticesOffset;
                j = model->numberOfBatches;
            }
            batch++;
        }
        for (k = mizar->firstVertex; k < mizar->endVertex; k++) {
            instance->vertices[k].r = 0;
            instance->vertices[k].g = 0;
            instance->vertices[k].b = 0;
            instance->vertices[k].a = 255;
        }
        gMizarFlare0.pos = &instance->muzzles[0];
        gMizarFlare0.target = &instance->muzzles[2];
        gMizarFlare1.pos = &instance->muzzles[1];
        gMizarFlare1.target = &instance->muzzles[3];
        mizar->jetStep = 1;
        partSpawn.common.size = sizeof(MizarPartSpawn);
        partSpawn.common.unk3 = 0;
        partSpawn.common.x = 0;
        partSpawn.common.y = 0;
        partSpawn.common.z = 0;
        partSpawn.common.objectID = 0x305;
        for (k = 0; k < 6; k++) {
            other = objSetupObject(&partSpawn.common, 1);
            if (other != NULL) {
                gMizarObjs110[k] = other;
                other->entry = NULL;
                other->modelIndex = k;
            }
        }
        partSpawn.common.objectID = 0x306;
        for (k = 0; k < 6; k++) {
            other = objSetupObject(&partSpawn.common, 1);
            if (other != NULL) {
                gMizarObjs128[k] = other;
                other->entry = NULL;
                other->modelIndex = k;
            }
        }
        partSpawn.common.objectID = 0x339;
        for (k = 0; k < 9; k++) {
            other = objSetupObject(&partSpawn.common, 1);
            if (other != NULL) {
                gMizarObjs1C0[k] = other;
                other->entry = NULL;
                other->modelIndex = k;
            }
        }
        partSpawn.common.objectID = 0x7A;
        for (k = 0; k < 3; k++) {
            other = objSetupObject(&partSpawn.common, 1);
            if (other != NULL) {
                gMizarObjs428[k] = other;
                other->entry = NULL;
                other->modelIndex = k;
            }
        }
        partSpawn.common.objectID = 0x59;
        other = objSetupObject(&partSpawn.common, 1);
        if (other != NULL) {
            gMizarObj4F8 = other;
            other->entry = NULL;
            other->modelIndex = 0;
        }
        partSpawn.common.objectID = 0x65;
        for (k = 0; k < 6; k++) {
            other = objSetupObject(&partSpawn.common, 1);
            if (other != NULL) {
                gMizarMonolithBits[k] = other;
                other->entry = NULL;
                other->modelIndex = k;
            }
        }
        hit = obj->hit;
        for (k = 0; k < hit->unk32; k++) {
            sphere = &hit->unk40[k];
            sphere->unk2F = 0;
            sphere->unk30_29 = 1;
            gMizarSphereRadii[k] = sphere->unk24;
        }
        modGenAnimMatrices(instance, model, marker, 1.0f, 0.0f);
        instance->unkA = 0;
        point = (f32 *) gMizarPoints;
        for (k = 0; k < 5; k++) {
            point[0] = instance->points[k].x;
            point[1] = instance->points[k].y;
            point[2] = instance->points[k].z;
            point += 3;
        }
        objs = objGetObjList(&first, &last);
        while (first < last) {
            other = objs[first++];
            if (other->behaviorId == 0x6B) {
                entry = other->entry;
                switch (entry->type) {
                    case 0:
                        point = &gMizarRockPos[entry->index * 3];
                        point[0] = other->trans.x_position;
                        point[1] = other->trans.y_position;
                        point[2] = other->trans.z_position;
                        gMizarNumRockPos++;
                        break;
                    case 1:
                        point = &gMizarPlanes[entry->index * 4];
                        angle.x = other->trans.rotation.x;
                        angle.y = other->trans.rotation.y;
                        point[0] = 0.0f;
                        point[1] = 0.0f;
                        point[2] = -1.0f;
                        mathOneFloatPY(&angle, (Vec3f *) point);
                        point[3] = -((other->trans.x_position * point[0]) + (other->trans.y_position * point[1]) + (other->trans.z_position * point[2]));
                        gMizarNumPlanes++;
                        break;
                    case 2:
                        point = &gMizarSpots[entry->index * 3];
                        point[0] = other->trans.x_position;
                        point[1] = other->trans.y_position;
                        point[2] = other->trans.z_position;
                        gMizarNumSpots++;
                        break;
                    case 3:
                        gMizarCutPos.x = other->trans.x_position;
                        gMizarCutPos.y = other->trans.y_position;
                        gMizarCutPos.z = other->trans.z_position;
                        gMizarCutYaw = other->trans.rotation.x;
                        break;
                    case 4:
                        point = &gMizarRestartPos[entry->index * 3];
                        point[0] = other->trans.x_position;
                        point[1] = other->trans.y_position;
                        point[2] = other->trans.z_position;
                        gMizarNumRestarts++;
                        break;
                }
            } else if (other->behaviorId == 0x61) {
                entry = other->entry;
                gMizarCutCentre.x = other->trans.x_position;
                gMizarCutCentre.y = other->trans.y_position;
                gMizarCutCentre.z = other->trans.z_position;
                gMizarCutAngle = entry->unkA;
                gMizarSweepWidth = entry->unkC;
            } else if (other->behaviorId == 0x8E) {
                gMizarCutObject = other;
            }
        }
    }
}

void mizarFree(MizarObject *obj) {
    Mizar *mizar;

    mizar = obj->mizar;
    if (mizar->jetSound != NULL) {
        amSndStopXYZ(mizar->jetSound);
    }
    if (mizar->voiceSound != NULL) {
        amSndStopXYZ(mizar->voiceSound);
    }
    if (mizar->sound70 != NULL) {
        amSndStopXYZ(mizar->sound70);
    }
    if (mizar->sound5C != NULL) {
        amSndStopXYZ(mizar->sound5C);
    }
}

void _AutoExit00068(void) {
    if (gMizarRockSound != NULL) {
        amSndStopXYZ(gMizarRockSound);
    }
    if (gMizarFireBallSounds[0] != NULL) {
        amSndStopXYZ(gMizarFireBallSounds[0]);
    }
    if (gMizarFireBallSounds[1] != NULL) {
        amSndStopXYZ(gMizarFireBallSounds[1]);
    }
    if (gMizarBitSound != NULL) {
        amSndStopXYZ(gMizarBitSound);
    }
}

void mizarControl(MizarObject *obj, s32 updateRate) {
    s32 i;
    MizarModel *model;
    MizarModelInstance *instance;
    Mizar *mizar;
    MizarPlayer *player;
    MizarLimb *limb;
    MizarHeight **trackHeights;
    MizarHeight **hitHeights;
    MizarLimbState *state;
    s32 numHits;
    s32 j;
    f32 trackY;
    f32 hitY;
    f32 *matrix;
    f32 *point;
    s16 damage;
    UNUSED s32 pad[4];

    instance = obj->models[obj->modelIndex];
    model = instance->model;
    mizar = obj->mizar;
    gMizarTiltNext = gMizarTiltList;
    gMizarMoveChanges = 0;
    mizar->triggers = 0;
    mizar->solidPoints = 0;
    mizar->voices = 0;
    mizar->unk54 = 0;
    mizar->damage = 0;
    mizar->lastRoll = mizar->roll;
    mizar->lastPitch = mizar->pitch;
    mizar->lastYaw = mizar->yaw;
    if (gMizarFindFloor != 0) {
        if (mizar->flags & 0x20) {
            trackGetHeights(gMizarCutCentre.x, gMizarCutCentre.z, 0x800, &trackHeights);
            trackY = trackHeights[0]->y;
            gMizarCutBaseY = trackY;
        } else {
            numHits = hitGetHeights(gMizarCutCentre.x, gMizarCutCentre.z, 0x800, &hitHeights);
            if (trackGetHeights(gMizarCutCentre.x, gMizarCutCentre.z, 0x800, &trackHeights) != 0) {
                trackY = trackHeights[0]->y;
            } else {
                trackY = -32000.0f;
            }
            if (numHits != 0) {
                hitY = hitHeights[0]->y;
            } else {
                hitY = -32000.0f;
            }
            if (trackY < hitY) {
                gMizarCutBaseY = hitY;
            } else {
                gMizarCutBaseY = trackY;
            }
        }
        gMizarFindFloor = 0;
    }
    player = objGetPlayerNo(0)->player;
    if (mizar->flags & 0x20) {
        mizar->solidPoints |= 0x10;
        if (player->unk568 == 0x2A && !(mizar->flags & 0x200)) {
            mizarEndCombatForCut(obj, mizar);
        }
        switch (mizar->state) {
            case 0:
                mizarBeginGroundFight(obj, mizar, updateRate, updateRate);
                break;
            case 10:
                break;
            case 11:
                mizarBreakElectroArm(obj, mizar, updateRate, updateRate);
                break;
            case 12:
                mizarBreakSlamArm(obj, mizar, updateRate, updateRate);
                break;
            case 13:
                mizarRunExplosiveDefeat(obj, mizar, updateRate, updateRate);
                break;
            case 14:
                mizarFinishAlternateDefeat(obj, mizar, updateRate, updateRate);
                break;
            case 15:
                mizarRestoreArmScale(obj, mizar, updateRate, updateRate);
                break;
            case 255:
                break;
            default:
                break;
        }
        switch (mizar->heightMode) {
            case 0:
                break;
            case 3:
                mizarChooseGroundAttack(obj, mizar, updateRate, updateRate);
                break;
        }
        switch (*(u16 *) &mizar->attack) {
            case 0:
                break;
            case 1:
                mizarAttackGroundSlam(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 2:
                mizarAttackGroundFireBalls(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 3:
                mizarAttackGroundEyeBeams(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 6:
                mizarReactHeadHitWithArm(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 7:
                mizarReactHeadHitArmless(obj, mizar, model, instance, updateRate, updateRate);
                break;
        }
    } else {
        mizar->solidPoints |= 0x10;
        if (player->unk568 == 0x2A) {
            mizarSetLimbHittable(obj, 2, 0);
        }
        switch (mizar->state) {
            case 0:
                mizarStartOpeningRockStorm(obj, mizar, updateRate, updateRate);
                break;
            case 1:
                mizarTakeOffForAttackRun(obj, mizar, updateRate, updateRate);
                break;
            case 2:
                mizarBrakeAndTurn(obj, mizar, updateRate, updateRate);
                break;
            case 3:
                mizarFlyHome(obj, mizar, updateRate, updateRate);
                break;
            case 4:
                mizarFlyRandomSpots(obj, mizar, updateRate, updateRate);
                break;
            case 5:
                mizarFlyAttackRuns(obj, mizar, updateRate, updateRate);
                break;
            case 6:
                mizarDescendAndLand(obj, mizar, updateRate, updateRate);
                break;
            case 7:
                mizarUpdateRockStormState(obj, mizar, updateRate, updateRate);
                break;
            case 8:
                mizarFlyToCutPosAndFall(obj, mizar, updateRate, updateRate);
                break;
            case 9:
                mizarCrashLand(obj, mizar, updateRate, updateRate);
                break;
            case 15:
                mizarRestoreArmScale(obj, mizar, updateRate, updateRate);
                break;
            case 255:
                mizarSetupRestartFlight(obj, mizar, updateRate, updateRate);
                break;
            default:
                break;
        }
        switch (mizar->heightMode) {
            case 0:
                break;
            case 1:
                mizarTakeOffAndHover(obj, mizar, updateRate, updateRate);
                break;
            case 2:
                mizarHoldFlightHeight(obj, mizar, updateRate, updateRate);
                break;
        }
        switch (*(u16 *) &mizar->attack) {
            case 0:
                break;
            case 1:
                mizarAttackFlyingSlam(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 2:
                mizarAttackFlyingFireBalls(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 3:
                mizarAttackFlyingEyeBeams(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 4:
                mizarAttackElectroSweep(obj, mizar, model, instance, updateRate, updateRate);
                break;
            case 5:
                mizarAttackRockStorm(obj, mizar, model, instance, updateRate, updateRate);
                break;
        }
        mizarTurnToTargetYaw(obj, mizar, updateRate, updateRate);
    }
    mizarUpdateMovement(obj, mizar, model, instance, updateRate, updateRate);
    if (obj->hit->unk6 != MIZAR_HEALTH) {
        for (i = 0; i < MIZAR_NUM_LIMBS; i++) {
            limb = &gMizarLimbs[i];
            if (limb->firstSphere >= 0 && gMizarLimbStates[i].active != 0) {
                damage = 0;
                for (j = limb->firstSphere; j <= limb->lastSphere; j++) {
                    damage += obj->hit->unk40[j].unk2C;
                    obj->hit->unk40[j].unk2C = 0;
                }
                if (damage != 0) {
                    gMizarLimbStates[i].health -= damage;
                    gMizarLimbStates[i].hit = 1;
                    mizar->damage += damage;
                }
            }
        }
        obj->hit->unk6 = MIZAR_HEALTH;
    }
    if (!(mizar->flags & 0x200)) {
        if (mizar->flags & 0x20) {
            mizarUpdateHeadDamage(obj, mizar, model, instance, updateRate, updateRate);
            mizarUpdateElectroArmDamage(obj, mizar, model, instance, updateRate, updateRate);
            mizarUpdateSlamArmDamage(obj, mizar, model, instance, updateRate, updateRate);
            if (mizar->damage > 500) {
                mizar->voices |= 0x1000;
            }
        } else {
            mizarUpdateWingDamage(obj, mizar, model, instance, updateRate, updateRate);
        }
    }
    mizarUpdateFlightEffects(obj, mizar, model, instance, updateRate, updateRate);
    if (!(obj->trans.flags & 0x400)) {
        mizar->unk18 -= updateRate / MIZAR_FPS;
        if (mizar->unk18 > 0.0f) {
            mizar->triggers |= 1;
        } else {
            mizar->unk18 = 0.0f;
        }
        obj->triggers = mizar->triggers;
        partUpdateTriggers(obj, updateRate);
        obj->trans.rotation.y = 0;
        obj->trans.rotation.z = 0;
    }
    obj->trans.rotation.x = mizar->yaw;
    *gMizarTiltNext = gMizarLimbs[0].joint * 6;
    gMizarTiltNext++;
    *gMizarTiltNext = mizar->pitch;
    gMizarTiltNext++;
    *gMizarTiltNext = (gMizarLimbs[0].joint * 6) + 4;
    gMizarTiltNext++;
    *gMizarTiltNext = mizar->roll;
    gMizarTiltNext++;
    for (i = 0; i < MIZAR_NUM_LIMBS; i++) {
        state = &gMizarLimbStates[i];
        limb = &gMizarLimbs[i];
        if (state->yaw != state->targetYaw) {
            state->yaw = dAngle(state->yaw, state->targetYaw, 1.0f - Powerf(state->yawLag, updateRate));
        }
        if (state->pitch != state->targetPitch) {
            state->pitch = dAngle(state->pitch, state->targetPitch, 1.0f - Powerf(state->pitchLag, updateRate));
        }
        if (state->roll != state->targetRoll) {
            state->roll = dAngle(state->roll, state->targetRoll, 1.0f - Powerf(state->rollLag, updateRate));
        }
        if (state->yaw != 0) {
            *gMizarTiltNext = (limb->joint * 6) + 2;
            gMizarTiltNext++;
            *gMizarTiltNext = state->yaw;
            gMizarTiltNext++;
        }
        if (state->pitch != 0) {
            *gMizarTiltNext = limb->joint * 6;
            gMizarTiltNext++;
            *gMizarTiltNext = state->pitch;
            gMizarTiltNext++;
        }
        if (state->roll != 0) {
            *gMizarTiltNext = (limb->joint * 6) + 4;
            gMizarTiltNext++;
            *gMizarTiltNext = state->roll;
            gMizarTiltNext++;
        }
        if (state->scale != 1.0f) {
            *gMizarTiltNext = (limb->joint * 6) | 0x4000;
            gMizarTiltNext++;
            *gMizarTiltNext = (u16) (state->scale * 32768.0f);
            gMizarTiltNext++;
            *gMizarTiltNext = ((limb->joint * 6) + 2) | 0x4000;
            gMizarTiltNext++;
            *gMizarTiltNext = (u16) (state->scale * 32768.0f);
            gMizarTiltNext++;
            *gMizarTiltNext = ((limb->joint * 6) + 4) | 0x4000;
            gMizarTiltNext++;
            *gMizarTiltNext = (u16) (state->scale * 32768.0f);
            gMizarTiltNext++;
        }
    }
    mizarUpdateAnimation(obj, mizar, updateRate, updateRate);
    *gMizarTiltNext = 0x1000;
    gMizarTiltNext++;
    mizarUpdateAttackGlow(obj, mizar, model, instance, updateRate, updateRate);
    mizarUpdateVoiceSound(obj, mizar, model, instance, updateRate, updateRate);
    modGenAnimMatrices(instance, model, obj, 1.0f, 0.0f);
    lightObject(obj, instance, obj->lighting, instance->matrices[instance->matrixSet]);
    objAnimTextures(obj, model, instance, instance->unkA);
    instance->unkA = 0;
    for (i = 0; i < MIZAR_NUM_LIMBS; i++) {
        gMizarLimbStates[i].hit = 0;
    }
    point = gMizarJointPos;
    for (i = 0; i < MIZAR_NUM_JOINTS; i++) {
        matrix = &instance->matrices[instance->matrixSet][i << 4];
        point[0] = matrix[12];
        point[1] = matrix[13];
        point[2] = matrix[14];
        point += 3;
    }
    if (gMizarLimbStates[2].scale != 0.01f && !(mizar->flags & 0x20)) {
        limb = &gMizarLimbs[2];
        matrix = &instance->matrices[instance->matrixSet][limb->joint << 4];
        point = (f32 *) gMizarMtx140;
        for (j = 0; j < 12; j++) {
            point[j] = matrix[j];
        }
    }
    if (gMizarLimbStates[3].scale != 0.01f && !(mizar->flags & 0x20)) {
        limb = &gMizarLimbs[3];
        matrix = &instance->matrices[instance->matrixSet][limb->joint << 4];
        point = (f32 *) gMizarMtx180;
        for (j = 0; j < 12; j++) {
            point[j] = matrix[j];
        }
    }
    if (gMizarLimbStates[6].scale != 0.01f && ((mizar->flags & 0x20))) {
        limb = &gMizarLimbs[6];
        matrix = &instance->matrices[instance->matrixSet][limb->joint << 4];
        point = (f32 *) gMizarMtx1E8;
        for (i = 0; i < 9; i++) {
            for (j = 0; j < 12; j++) {
                point[j] = matrix[j];
            }
            point += 16;
            matrix += 16;
        }
    }
    if (gMizarLimbStates[5].scale != 0.01f && ((mizar->flags & 0x20))) {
        limb = &gMizarLimbs[5];
        matrix = &instance->matrices[instance->matrixSet][limb->joint << 4];
        point = (f32 *) gMizarMtx438;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 12; j++) {
                point[j] = matrix[j];
            }
            point += 16;
            matrix += 16;
        }
    }
    if (gMizarLimbStates[4].scale != 0.01f && ((mizar->flags & 0x20))) {
        limb = &gMizarLimbs[4];
        matrix = &instance->matrices[instance->matrixSet][limb->joint << 4];
        point = (f32 *) gMizarMtx500;
        for (j = 0; j < 12; j++) {
            point[j] = matrix[j];
        }
    }
}

void mizarBeginGroundFight(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarPlayer *player;

    if (mizar->events & 0x8000) {
        mizarSetLimbHittable(obj, 4, 1);
        mizar->heightMode = 3;
        mizar->state = 10;
        if (mizar->unkF == 0) {
            mizarSetLimbHittable(obj, 6, 1);
            mizarSetLimbHittable(obj, 5, 1);
            player = objGetPlayerNo(0)->player;
            player->unk18E = 0;
            player->unk5C8 = updateRate;
            frontSetInstrumentsHide(0);
        }
    }
}

void mizarChooseGroundAttack(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    f32 dx;
    f32 dz;
    s32 next;
    Vec3f *pos;
    MizarLimbState *state;

    player = objGetPlayerNo(0);
    pos = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
    dx = player->trans.x_position - pos->x;
    dz = player->trans.z_position - pos->z;
    state = &gMizarLimbStates[1];
    state->yawLag = MIZAR_TURN_LAG;
    if (mizar->attack == 1 || mizar->attack == 6 || mizar->attack == 7) {
        state->targetYaw = 0;
    } else {
        state->targetYaw = Arctanf(dx, dz) - mizar->yaw + 0x8000;
    }
    if (mizar->unkB6 == 0 && ((mizar->events & 0x8000) || mizar->attack == 0)) {
        if (mizar->flags & 0x80) {
            next = mathRnd(10, 29);
        } else {
            next = mathRnd(0, 29);
        }
        if (next < 10) {
            next = 1;
        } else if (next < 20) {
            next = 2;
        } else if (next < 30) {
            next = 3;
        }
        mizar->attackFlags = 0;
        mizar->shots = 0;
        mizar->timer = 0.0f;
        mizar->attack = next;
    } else if (mizar->unkB6 == 1 && ((mizar->events & 0x8000) || mizar->attack == 0)) {
        if ((mizar->flags & 0x80) && (mizar->flags & 0x40)) {
            next = 7;
        } else {
            next = 6;
        }
        mizar->attackFlags = 0;
        mizar->shots = 0;
        mizar->timer = 0.0f;
        mizar->attack = next;
    }
}

void mizarStartElectroArmCut(MizarObject *obj, Mizar *mizar) {
    MizarPlayer *player;

    player = objGetPlayerNo(0)->player;
    player->unk18E = 1;
    player->unk5C8 = MIZAR_HEALTH;
    frontSetInstrumentsHide(1);
    gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[6].joint * 3];
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 4, 0);
    mizarSetLimbHittable(obj, 5, 0);
    mizarSetLimbHittable(obj, 6, 0);
    mizar->heightMode = 0;
    mizar->state = 11;
    mizarSetAnimMove(obj, mizar, 0x25, 0.0f);
    if (mizar->voiceSound != NULL) {
        amSndStopXYZ(mizar->voiceSound);
    }
}

void mizarBreakElectroArm(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarPlayer *player;

    gMizarLimbStates[1].targetYaw = 0;
    if (mizar->events & 0x800) {
        gMizarLimbStates[6].hit = 1;
    } else if (mizar->events & 0x8000) {
        mizarSetLimbHittable(obj, 4, 1);
        if (!(mizar->flags & 0x80)) {
            mizarSetLimbHittable(obj, 5, 1);
        }
        mizar->heightMode = 3;
        mizar->state = 10;
        player = objGetPlayerNo(0)->player;
        player->unk18E = 0;
        player->unk5C8 = updateRate;
        frontSetInstrumentsHide(0);
    }
}

void mizarStartSlamArmCut(MizarObject *obj, Mizar *mizar) {
    MizarPlayer *player;

    player = objGetPlayerNo(0)->player;
    player->unk18E = 1;
    player->unk5C8 = MIZAR_HEALTH;
    frontSetInstrumentsHide(1);
    gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[5].joint * 3];
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 4, 0);
    mizarSetLimbHittable(obj, 5, 0);
    mizarSetLimbHittable(obj, 6, 0);
    mizar->heightMode = 0;
    mizar->state = 12;
    mizarSetAnimMove(obj, mizar, 0x26, 0.0f);
    if (mizar->voiceSound != NULL) {
        amSndStopXYZ(mizar->voiceSound);
    }
}

void mizarBreakSlamArm(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarPlayer *player;

    gMizarLimbStates[1].targetYaw = 0;
    if (mizar->events & 0x1000) {
        gMizarLimbStates[5].hit = 1;
    } else if (mizar->events & 0x8000) {
        mizarSetLimbHittable(obj, 4, 1);
        if (!(mizar->flags & 0x40)) {
            mizarSetLimbHittable(obj, 6, 1);
        }
        mizar->heightMode = 3;
        mizar->state = 10;
        player = objGetPlayerNo(0)->player;
        player->unk18E = 0;
        player->unk5C8 = updateRate;
        frontSetInstrumentsHide(0);
    }
}

void mizarStartExplosiveDefeat(MizarObject *obj, Mizar *mizar) {
    MizarPlayer *player;

    player = objGetPlayerNo(0)->player;
    player->unk18E = 1;
    player->unk5C8 = MIZAR_HEALTH;
    frontSetInstrumentsHide(1);
    gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[4].joint * 3];
    gMizarCutHeight = 300.0f;
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 4, 0);
    mizarSetLimbHittable(obj, 5, 0);
    mizarSetLimbHittable(obj, 6, 0);
    mizar->step = 0;
    mizar->timer = 0.0f;
    mizar->heightMode = 0;
    mizar->state = 13;
    mizarSetAnimMove(obj, mizar, 0x2F, 0.0f);
    if (mizar->voiceSound != NULL) {
        amSndStopXYZ(mizar->voiceSound);
    }
    mizar->voices |= 0x800;
}

void mizarRunExplosiveDefeat(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    Vec3f *pos;
    s32 character;

    gMizarLimbStates[1].targetYaw = 0;
    if (obj->lights != NULL) {
        toggleLight((UnkLight *) obj->lights[0]);
    }
    if (mizar->sound5C != NULL) {
        amSndSetXYZ(mizar->sound5C, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
    }
    if (mizar->step == 0) {
        if (mizar->events & 0x2000) {
            gMizarLimbStates[4].hit = 1;
        } else if (mizar->events & 0x8000) {
            gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[0].joint * 3];
            mizar->velX = Sinf(mizar->yaw) * 10.0f;
            mizar->velY = 1.0f;
            mizar->velZ = Cosf(mizar->yaw) * 10.0f;
            mizar->lift = 1.0f;
            mizar->timer = 5.0f;
        } else if (obj->animIndex == 0x30) {
            mizar->solidPoints |= 0xF;
            mizar->pitch += updateRate << 9;
            mizar->timer -= updateRateF / MIZAR_FPS;
            if (mizar->timer <= 0.0f) {
                mizar->velX = 0.0f;
                mizar->velY = 0.0f;
                mizar->velZ = 0.0f;
                mizar->timer = 0.0f;
                mizar->step++;
            }
        }
    } else if (mizar->step == 1) {
        pos = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
        explosionStart(19, pos->x, pos->y, pos->z, 100, NULL);
        camStartShake(0, 0.0f, 0.0f, 4.0f, 25);
        amSndPlay(0x22, NULL);
        setupClearScreen(&gMizarFade);
        objFreeObject(gMizarObj1150);
        objFreeObject(gMizarObj1154);
        objFreeObject(gMizarObj1158);
        objFreeObject(gMizarObj115C);
        obj->trans.flags |= 0x400;
        mizar->step++;
        mizar->timer = 2.0f;
        if (mizar->sound5C != NULL) {
            amSndStopXYZ(mizar->sound5C);
        }
    } else if (mizar->step == 2) {
        mizar->timer -= updateRateF / MIZAR_FPS;
        if (mizar->timer <= 0.0f) {
            character = mainGetNextCharacter();
            mainChangeLevel(0x175, character, 0, frontGetMode(), 1, 0);
        }
    }
}

void mizarStartAlternateDefeat(MizarObject *obj, Mizar *mizar) {
    MizarPlayer *player;

    player = objGetPlayerNo(0)->player;
    player->unk18E = 1;
    player->unk5C8 = MIZAR_HEALTH;
    frontSetInstrumentsHide(1);
    gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[4].joint * 3];
    gMizarCutHeight = 300.0f;
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 4, 0);
    mizarSetLimbHittable(obj, 5, 0);
    mizarSetLimbHittable(obj, 6, 0);
    mizar->step = 0;
    mizar->timer = 0.0f;
    mizar->heightMode = 0;
    mizar->state = 14;
    mizarSetAnimMove(obj, mizar, 0x32, 0.0f);
    if (mizar->voiceSound != NULL) {
        amSndStopXYZ(mizar->voiceSound);
    }
    mizar->voices |= 0x800;
}

void mizarFinishAlternateDefeat(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    UNUSED s32 pad;
    s32 mode;
    s32 character;

    gMizarLimbStates[1].targetYaw = 0;
    if (mizar->events & 0x4000) {
        character = mainGetNextCharacter();
        mode = frontGetMode();
        mainChangeLevel(0x184, character, 0, mode, 1, 0);
    }
}

void mizarEndCombatForCut(MizarObject *obj, Mizar *mizar) {
    MizarObject *playerObj;
    MizarPlayer *player;

    player = objGetPlayerNo(0)->player;
    mizar->state = 15;
    mizar->heightMode = 0;
    mizar->flags |= 0x200;
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 4, 0);
    mizarSetLimbHittable(obj, 6, 0);
    mizarSetLimbHittable(obj, 5, 0);
    mizarSetLimbHittable(obj, 2, 0);
    player->unk18E = 1;
    frontSetInstrumentsHide(1);
    gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
    mizarSetAnimMove(obj, mizar, 0x31, 0.0f);
}

void mizarRestoreArmScale(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    f32 *scale;

    gMizarLimbStates[1].targetYaw = 0;
    scale = &gMizarLimbStates[6].scale;
    if (gMizarLimbStates[6].scale != 1.0f) {
        *scale += (1.0f - *scale) * (1.0f - Powerf(0.97f, updateRate));
        if (*scale > 0.97f) {
            *scale = 1.0f;
        }
    }
    scale = &gMizarLimbStates[5].scale;
    if (gMizarLimbStates[5].scale != 1.0f) {
        *scale += (1.0f - *scale) * (1.0f - Powerf(0.97f, updateRate));
        if (*scale > 0.97f) {
            *scale = 1.0f;
        }
    }
}

void mizarEndFlightCombat(MizarObject *obj, Mizar *mizar) {
    MizarPlayer *player;

    player = objGetPlayerNo(0)->player;
    mizar->flags |= 0x200;
    player->unk18E = 1;
    frontSetInstrumentsHide(1);
    gMizarCutTarget = &mizar->home;
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 2, 0);
    mizarStartRelocation(obj, mizar);
}

void mizarStartOpeningRockStorm(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    if (mizar->events & 0x8000) {
        mizar->shots = 0;
        mizar->attackFlags = 0;
        mizar->attack = 5;
        mizar->attackState = 1;
        mizar->state = 7;
        mizar->timer = 0.0f;
    }
}

void mizarTakeOffForAttackRun(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    if (mizar->jumpState == 0) {
        mizar->heightMode = 1;
        mizar->height = 500.0f;
    } else if (mizar->jumpState == 3) {
        mizarStartAttackRun(obj, mizar);
        obj->shadow->alpha = 0;
    }
    mizar->partAlpha = 255;
}

// Starts a run at whichever of the two planes is further away.
void mizarStartAttackRun(MizarObject *obj, Mizar *mizar) {
    f32 *plane;
    f32 x;
    f32 z;
    f32 planeX;
    f32 planeZ;
    f32 planeD;
    f32 distance0;
    f32 distance1;

    planeX = gMizarPlanes[0];
    planeZ = gMizarPlanes[2];
    planeD = gMizarPlanes[3];
    distance0 = (planeX * obj->trans.x_position) + (obj->trans.z_position * planeZ) + planeD;
    planeX = gMizarPlanes[4];
    planeZ = gMizarPlanes[6];
    planeD = gMizarPlanes[7];
    distance1 = (planeX * obj->trans.x_position) + (obj->trans.z_position * planeZ) + planeD;
    if (distance0 < distance1) {
        plane = &gMizarPlanes[4];
        mizar->spot = 1;
        mizar->heightMode = 1;
        mizar->attackFlags = 0;
        mizar->maxSpeed = MIZAR_SLOW_SPEED;
    } else {
        plane = &gMizarPlanes[0];
        mizar->spot = 0;
        mizar->maxSpeed = MIZAR_TOP_SPEED;
        mizar->heightMode = 2;
        mizar->attackFlags = 1;
    }
    planeX = plane[0];
    planeZ = plane[2];
    planeX = -planeX;
    planeZ = -planeZ;
    mizar->moveX = planeX;
    mizar->moveZ = planeZ;
    mizar->thrust = 1.0f;
    mizarSetLimbHittable(obj, 2, 1);
    mizar->step = 0;
    mizar->moveState = 2;
    mizar->state = 5;
    mizar->attack = 1;
    mizar->timer = 0.0f;
    mizar->height = 310.0f;
}

void mizarFlyAttackRuns(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    MizarPlayer *data;
    f32 *plane;
    f32 dir[2];
    f32 face[2];
    f32 closing;
    f32 speed;
    f32 dot;
    f32 distance;
    f32 length;
    f32 dx;
    f32 dz;
    f32 stop;
    f32 along;
    f32 x;
    f32 z;

    mizar->solidPoints |= 0xF;
    player = objGetPlayerNo(0);
    data = player->player;
    if (mizar->moveState == 1) {
        if (mizar->events & 0x80) {
            if (data->unk568 == 0x2A && !(mizar->flags & 0x200)) {
                mizarEndFlightCombat(obj, mizar);
            } else if (mizar->step == 2) {
                mizarStartSpotFlight(obj, mizar);
            } else {
                dx = gMizarPlanes[0];
                dz = gMizarPlanes[2];
                mizar->thrust = 1.0f;
                mizar->moveX = dx;
                mizar->moveZ = dz;
                mizar->maxSpeed = MIZAR_SLOW_SPEED;
                mizar->moveState = 2;
                mizar->heightMode = 1;
                mizar->step++;
            }
        }
        mizar->partAlpha = 100;
    } else if (mizar->moveState == 2) {
        speed = sqrtf((mizar->velX * mizar->velX) + (mizar->velZ * mizar->velZ));
        if (speed > 0.0f) {
            dir[0] = mizar->velX / speed;
            dir[1] = mizar->velZ / speed;
        } else {
            dir[0] = 0.0f;
            dir[1] = 0.0f;
        }
        plane = &gMizarPlanes[mizar->spot * 4];
        dot = (dir[0] * plane[0]) + (dir[1] * plane[2]);
        closing = speed * dot;
        if (closing < 0.0f) {
            along = (mizar->moveX * plane[0]) + (mizar->moveZ * plane[2]);
            distance = (plane[0] * obj->trans.x_position) + (plane[1] * obj->trans.y_position) +
                       (plane[2] * obj->trans.z_position) + plane[3];
            stop = -(closing * closing) / (along + along);
            if (distance <= stop && along < 0.0f) {
                mizar->moveX = plane[0];
                mizar->moveZ = plane[2];
                if (mizar->spot == 0) {
                    mizar->thrust = (closing * closing) / (distance + distance);
                } else {
                    mizar->thrust = 1.0f;
                }
            } else if (mizar->spot == 0 && along < 0.0f) {
                dx = player->trans.x_position - obj->trans.x_position;
                dz = player->trans.z_position - obj->trans.z_position;
                length = sqrtf((dx * dx) + (dz * dz));
                dx /= length;
                dz /= length;
                mizar->moveX = dx;
                mizar->moveZ = dz;
            }
            if (mizar->spot == 0 || (mizar->spot == 1 && along > 0.0f)) {
                dx = gMizarPlanes[0];
                dz = gMizarPlanes[2];
                mizar->yawTarget = Arctanf(dx, dz);
            } else {
                dx = gMizarPlanes[0];
                dz = gMizarPlanes[2];
                mizar->yawTarget = Arctanf(dx, dz) + 0x8000;
            }
            face[0] = -Sinf(mizar->yaw);
            face[1] = -Cosf(mizar->yaw);
            dot = (face[0] * dir[0]) + (face[1] * dir[1]);
            mizar->pitch = mizarStepAngleToTarget(mizar->pitch, -MIZAR_TILT_SCALE * speed * dot,
                                                            MIZAR_TILT_RATE, updateRate);
            face[0] = -Sinf(mizar->yaw + 0x4000);
            face[1] = -Cosf(mizar->yaw + 0x4000);
            dot = (face[0] * dir[0]) + (face[1] * dir[1]);
            mizar->roll = mizarStepAngleToTarget(mizar->roll, MIZAR_TILT_SCALE * speed * dot,
                                                           MIZAR_TILT_RATE, updateRate);
        } else {
            mizar->spot ^= 1;
            if (mizar->spot == 1) {
                mizar->pitch = 0;
                mizar->roll = 0;
                mizar->moveState = 1;
                mizar->flaresVisible = 1;
                mizar->attackFlags |= 2;
                mizar->thrust = 0.0f;
                mizar->velX = 0.0f;
                mizar->velZ = 0.0f;
            } else {
                dx = player->trans.x_position - obj->trans.x_position;
                dz = player->trans.z_position - obj->trans.z_position;
                length = sqrtf((dx * dx) + (dz * dz));
                dx /= length;
                dz /= length;
                mizar->maxSpeed = MIZAR_TOP_SPEED;
                mizar->heightMode = 2;
                mizar->attackFlags |= 1;
                mizar->height = 310.0f;
                mizar->moveX = dx;
                mizar->moveZ = dz;
            }
        }
        mizar->partAlpha = (s16) (MIZAR_ALPHA_SCALE * speed) + 100;
    }
}

void mizarStartRelocation(MizarObject *obj, Mizar *mizar) {
    MizarPlayer *player;

    mizar->height = 500.0f;
    mizarSetLimbHittable(obj, 2, 0);
    mizar->attackFlags = 0;
    mizar->moveState = 2;
    mizar->attack = 0;
    mizar->heightMode = 1;
    mizar->state = 2;
    mizar->maxSpeed = MIZAR_TOP_SPEED;
    if (mizar->flags & 8) {
        mizar->yawTarget = gMizarCutYaw;
        player = objGetPlayerNo(0)->player;
        player->unk18E = 1;
        player->unk5C8 = 32000;
        frontSetInstrumentsHide(1);
        gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[2].joint * 3];
    } else {
        mizar->yawTarget = mizar->homeYaw;
    }
}

void mizarBrakeAndTurn(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    f32 dir[2];
    f32 face[2];
    f32 speed;
    f32 dot;

    speed = sqrtf((mizar->velX * mizar->velX) + (mizar->velZ * mizar->velZ));
    if (speed > 0.0f) {
        dir[0] = mizar->velX / speed;
        dir[1] = mizar->velZ / speed;
        mizar->thrust = 1.0f;
        mizar->moveX = -dir[0];
        mizar->moveZ = -dir[1];
        if (speed <= updateRateF) {
            mizar->thrust = 0.0f;
            mizar->velX = 0.0f;
            mizar->velZ = 0.0f;
            speed = 0.0f;
        }
        face[0] = -Sinf(mizar->yaw);
        face[1] = -Cosf(mizar->yaw);
        dot = (face[0] * dir[0]) + (face[1] * dir[1]);
        mizar->pitch = mizarStepAngleToTarget(mizar->pitch, -MIZAR_TILT_SCALE * speed * dot,
                                                        MIZAR_TILT_RATE, updateRate);
        face[0] = -Sinf(mizar->yaw + 0x4000);
        face[1] = -Cosf(mizar->yaw + 0x4000);
        dot = (face[0] * dir[0]) + (face[1] * dir[1]);
        mizar->roll = mizarStepAngleToTarget(mizar->roll, MIZAR_TILT_SCALE * speed * dot,
                                                       MIZAR_TILT_RATE, updateRate);
        mizar->partAlpha = (s16) (MIZAR_ALPHA_SCALE * speed) + 100;
    } else {
        if (mizar->flags & 8) {
            if (mizar->yaw == mizar->yawTarget) {
                mizarStartFlightToCutPos(obj, mizar);
            }
        } else if (mizar->yaw == mizar->yawTarget && obj->animIndex == 0xD) {
            mizarStartFlightHome(obj, mizar);
        }
        mizar->partAlpha = 100;
    }
}

void mizarStartFlightHome(MizarObject *obj, Mizar *mizar) {
    f32 dx;
    f32 dz;
    f32 distance;

    dx = mizar->home.x - obj->trans.x_position;
    dz = mizar->home.z - obj->trans.z_position;
    distance = sqrtf((dx * dx) + (dz * dz));
    if (distance > 0.0f) {
        dx /= distance;
        dz /= distance;
        mizar->moveState = 2;
        mizar->thrust = 1.0f;
        mizar->moveX = dx;
        mizar->moveZ = dz;
        mizar->away[0] = -dx;
        mizar->away[1] = -dz;
    } else {
        mizar->moveState = 1;
    }
    mizarSetLimbHittable(obj, 2, 0);
    mizar->attackFlags = 0;
    mizar->attack = 0;
    mizar->heightMode = 1;
    mizar->state = 3;
    mizar->height = 500.0f;
    mizar->maxSpeed = MIZAR_TOP_SPEED;
}

void mizarFlyHome(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    mizar->solidPoints |= 0xF;
    if (mizar->moveState == 1) {
        obj->shadow->alpha = mizar->shadowAlpha;
        mizarSetAnimMove(obj, mizar, 0x12, 0.0f);
        mizar->state = 6;
        mizar->partAlpha = 100;
    } else if (mizar->moveState == 2) {
        if (mizarFlyTowardPoint(obj, mizar, &mizar->home, mizar->homeYaw, updateRate, updateRateF) == 0) {
            obj->trans.x_position = mizar->home.x;
            obj->trans.z_position = mizar->home.z;
            mizar->moveState = 1;
            mizar->thrust = 0.0f;
            mizar->velX = 0.0f;
            mizar->velZ = 0.0f;
        }
    }
}

void mizarStartFlightToCutPos(MizarObject *obj, Mizar *mizar) {
    f32 dx;
    f32 dz;
    f32 distance;

    dx = gMizarCutPos.x - obj->trans.x_position;
    dz = gMizarCutPos.z - obj->trans.z_position;
    distance = sqrtf((dx * dx) + (dz * dz));
    if (distance > 0.0f) {
        dx /= distance;
        dz /= distance;
    }
    mizar->thrust = 1.0f;
    mizar->moveX = dx;
    mizar->moveZ = dz;
    mizar->away[0] = -dx;
    mizar->away[1] = -dz;
    mizar->height = gMizarCutPos.y;
    objEnsureNotTargetted(obj);
    mizarSetLimbHittable(obj, 2, 0);
    mizar->attackFlags = 0;
    mizar->moveState = 2;
    mizar->attack = 0;
    mizar->heightMode = 2;
    mizar->state = 8;
    mizar->maxSpeed = MIZAR_SLOW_SPEED * 0.5f;
}

void mizarFlyToCutPosAndFall(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    if (mizar->moveState == 1) {
        if (mizar->events & 0x400) {
            gMizarLimbStates[2].hit = 1;
        } else if (obj->animIndex == 0x23) {
            obj->shadow->alpha = mizar->shadowAlpha;
            mizar->state = 9;
            mizar->jumpState = 0;
            mizar->heightMode = 0;
            mizar->moveState = 0;
            mizar->partAlpha = 100;
            mizar->lift = 0.0f;
            gMizarCutTarget = &gMizarCutObject->trans.position;
        }
    } else if (mizar->moveState == 2) {
        if (mizarFlyTowardPoint(obj, mizar, &gMizarCutPos, gMizarCutYaw, updateRate, updateRateF) == 0) {
            obj->trans.x_position = gMizarCutPos.x;
            obj->trans.z_position = gMizarCutPos.z;
            mizar->moveState = 1;
            mizar->thrust = 0.0f;
            mizar->velX = 0.0f;
            mizar->velZ = 0.0f;
            mizarSetAnimMove(obj, mizar, 0x22, 0.0f);
        }
    }
}

void mizarCrashLand(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    s32 i;
    Vec3f *pos;
    s32 *triggered;
    MizarDebrisEntry entry;
    MizarObject *debris;

    if (mizar->onFloor != 0) {
        if (gMizarCutObject != NULL) {
            triggered = gMizarCutObject->triggered;
            *triggered = 1;
            gMizarCutObject = NULL;
            gMizarFindFloor = 1;
        }
        camStartShake(0, 0.0f, 0.0f, 4.0f, 25);
        amSndPlayXYZ(0x1CC, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        entry.objectID = 0x13B;
        entry.unkA = 0;
        entry.unkC = -0x4000;
        entry.unkE = 30;
        entry.unk10 = 0.5f;
        pos = gMizarPoints;
        for (i = 0; i < 4; i++, pos++) {
            entry.x = pos->x;
            entry.y = pos->y;
            entry.z = pos->z;
            debris = objSetupObject(&entry, 1);
            if (debris != NULL) {
                debris->entry = NULL;
            }
        }
        mizar->step = 0;
        mizar->shots = 0;
        mizar->attackFlags = 0;
        mizar->heightMode = 0;
        mizar->attack = 0;
        mizar->state = 0;
        mizar->flags |= 0x20;
        mizar->timer = 0.0f;
        gMizarCutTarget = (Vec3f *) &gMizarJointPos[gMizarLimbs[4].joint * 3];
    }
}

void mizarStartSpotFlight(MizarObject *obj, Mizar *mizar) {
    mizarSetLimbHittable(obj, 2, 0);
    mizar->spot = -1;
    mizar->step = 0;
    mizar->attackFlags = 0;
    mizar->attack = 0;
    mizar->moveState = 1;
    mizar->heightMode = 1;
    mizar->state = 4;
    mizar->timer = 0.0f;
    mizar->maxSpeed = MIZAR_TOP_SPEED;
    if (obj->animIndex != 0xD) {
        mizarSetAnimMove(obj, mizar, 0xD, 0.0f);
    }
}

void mizarFlyRandomSpots(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    MizarPlayer *data;
    Vec3f *spot;
    f32 distance;
    f32 dx;
    f32 dz;
    s32 next;
    s16 attack;
    s16 yaw;

    mizar->solidPoints |= 0xF;
    player = objGetPlayerNo(0);
    data = player->player;
    if (mizar->moveState == 1) {
        if (mizar->attack == 0) {
            if (data->unk568 == 0x2A && !(mizar->flags & 0x200)) {
                mizarEndFlightCombat(obj, mizar);
            } else if (mizar->step == 3) {
                mizarStartAttackRun(obj, mizar);
            } else {
                do {
                    next = mathRnd(0, gMizarNumSpots - 1);
                } while (next == mizar->spot);
                spot = (Vec3f *) &gMizarSpots[next * 3];
                dx = spot->x - obj->trans.x_position;
                dz = spot->z - obj->trans.z_position;
                distance = sqrtf((dx * dx) + (dz * dz));
                dx /= distance;
                dz /= distance;
                mizar->thrust = 1.0f;
                mizar->moveX = dx;
                mizar->moveZ = dz;
                mizar->away[0] = -dx;
                mizar->away[1] = -dz;
                mizar->height = spot->y;
                mizar->moveState = 2;
                mizar->step++;
                mizar->spot = next;
            }
        }
        mizar->partAlpha = 100;
    } else if (mizar->moveState == 2) {
        spot = (Vec3f *) &gMizarSpots[mizar->spot * 3];
        dx = player->trans.x_position - obj->trans.x_position;
        dz = player->trans.z_position - obj->trans.z_position;
        yaw = Arctanf(dx, dz) + 0x8000;
        if (mizarFlyTowardPoint(obj, mizar, spot, yaw, updateRate, updateRateF) == 0) {
            mizar->thrust = 0.0f;
            mizar->velX = 0.0f;
            mizar->velZ = 0.0f;
            attack = mathRnd(0, 29);
            if (attack < 10) {
                attack = 2;
            } else if (attack < 20) {
                attack = 3;
            } else if (attack < 30) {
                attack = 4;
            }
            mizar->attackFlags = 0;
            mizar->shots = 0;
            mizar->timer = 0.0f;
            mizar->attack = attack;
            mizar->moveState = 1;
        }
    }
}

s32 mizarFlyTowardPoint(MizarObject *obj, Mizar *mizar, Vec3f *target, s16 yaw, s32 updateRate,
                                     f32 updateRateF) {
    f32 dir[2];
    f32 face[2];
    f32 speed;
    f32 dx;
    f32 dz;
    f32 distance;
    f32 stop;
    s32 moving;
    f32 along;
    f32 dot;

    speed = sqrtf((mizar->velX * mizar->velX) + (mizar->velZ * mizar->velZ));
    if (speed > 0.0f) {
        dir[0] = mizar->velX / speed;
        dir[1] = mizar->velZ / speed;
    } else {
        dir[0] = 0.0f;
        dir[1] = 0.0f;
    }
    dot = (dir[0] * mizar->away[0]) + (dir[1] * mizar->away[1]);
    dx = obj->trans.x_position - target->x;
    dz = obj->trans.z_position - target->z;
    distance = sqrtf((dx * dx) + (dz * dz));
    if (speed * dot < 0.0f) {
        dot = (mizar->moveX * mizar->away[0]) + (mizar->moveZ * mizar->away[1]);
        stop = -(speed * speed) / (dot + dot);
        if (distance <= stop) {
            mizar->moveX = -dir[0];
            mizar->moveZ = -dir[1];
            mizar->thrust = 1.0f;
        }
        mizar->yawTarget = yaw;
        face[0] = -Sinf(mizar->yaw);
        face[1] = -Cosf(mizar->yaw);
        dot = (face[0] * dir[0]) + (face[1] * dir[1]);
        mizar->pitch = mizarStepAngleToTarget(mizar->pitch, -MIZAR_TILT_SCALE * speed * dot,
                                                        MIZAR_TILT_RATE, updateRate);
        face[0] = -Sinf(mizar->yaw + 0x4000);
        face[1] = -Cosf(mizar->yaw + 0x4000);
        dot = (face[0] * dir[0]) + (face[1] * dir[1]);
        mizar->roll = mizarStepAngleToTarget(mizar->roll, MIZAR_TILT_SCALE * speed * dot,
                                                       MIZAR_TILT_RATE, updateRate);
        moving = 1;
    } else {
        moving = 0;
    }
    mizar->partAlpha = (s16) (MIZAR_ALPHA_SCALE * speed) + 100;
    return moving;
}

void mizarDescendAndLand(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    s32 i;
    Vec3f *pos;
    MizarDebrisEntry entry;
    MizarObject *debris;

    if (mizar->events & 0x20) {
        mizar->height = mizar->home.y + 269.0f;
    } else if (mizar->onFloor != 0 && mizar->partsVisible != 0) {
        mizar->partsVisible = 0;
        mizar->partSet = 0;
        mizar->heightMode = 0;
        mizar->lift = -10.0f;
        camStartShake(0, 0.0f, 0.0f, 2.0f, 15);
        amSndPlayXYZ(0x1CC, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        mizarSetAnimMove(obj, mizar, 0x13, 0.0f);
        entry.objectID = 0x13B;
        entry.unkA = 0;
        entry.unkC = -0x4000;
        entry.unkE = 30;
        entry.unk10 = 0.5f;
        pos = gMizarPoints;
        for (i = 0; i < 4; i++, pos++) {
            entry.x = pos->x;
            entry.y = pos->y;
            entry.z = pos->z;
            debris = objSetupObject(&entry, 1);
            if (debris != NULL) {
                debris->entry = NULL;
            }
        }
    } else if (mizar->onFloor != 0 && (mizar->events & 0x8000)) {
        if (mizar->flags & 0x200) {
            mizar->attack = 0;
            mizar->lift = 0.0f;
            mizarEndCombatForCut(obj, mizar);
        } else {
            mizar->state = 7;
            mizar->attackState = 0;
            mizar->lift = 0.0f;
        }
    }
}

void mizarUpdateRockStormState(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    MizarPlayer *player;

    if (mizar->attackState == 0) {
        mizar->shots = 0;
        mizar->attackFlags = 0;
        mizar->attack = 5;
        mizar->attackState = 1;
        mizar->timer = 0.0f;
    } else if (mizar->attackState == 1 && mizar->attack == 0) {
        player = objGetPlayerNo(0)->player;
        if (player->unk568 == 0x2A && !(mizar->flags & 0x200)) {
            mizar->attack = 0;
            mizarEndCombatForCut(obj, mizar);
        } else {
            mizar->jumpState = 0;
            mizar->moveState = 0;
            mizar->state = 1;
        }
    }
}

void mizarSetupRestartFlight(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    if (gMizarNumRestarts != 0) {
        if (mizar->heightMode == 0) {
            obj->trans.x_position = gMizarRestartPos[0];
            obj->trans.z_position = gMizarRestartPos[2];
            mizar->height = gMizarRestartPos[1];
            mizarSetAnimMove(obj, mizar, 0xD, 0.0f);
            mizar->partsVisible = 1;
            obj->shadow->alpha = 0;
            mizar->yaw = 0;
            mizar->heightMode = 2;
            mizar->partAlpha = 255;
        } else {
            mizar->yawTarget = objGetPlayerNo(0)->trans.rotation.x;
            mizarSetLimbHittable(obj, 2, 1);
        }
        mizar->solidPoints |= 0x1F;
    }
}

void mizarTakeOffAndHover(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    f32 lift;
    f32 floor;
    f32 stop;
    f32 gap;

    if (mizar->jumpState == 1 && mizar->velY <= 0.0f) {
        mizar->jumpState = 3;
    } else if (mizar->jumpState == 2 && mizar->velY >= 0.0f) {
        mizar->jumpState = 3;
    }
    if (mizar->jumpState == 0) {
        if (obj->animIndex != 0xE) {
            mizarSetAnimMove(obj, mizar, 0xE, 0.0f);
        } else {
            if (mizar->events & 4) {
                mizar->partsVisible = 1;
            }
            if (mizar->events & 8) {
                if (obj->velocity.y > 0.0f) {
                    mizar->velY = obj->velocity.y;
                } else {
                    mizar->velY = 0.0f;
                }
                mizar->jumpState = 1;
            }
        }
    }
    if (mizar->jumpState != 0) {
        if (mizar->velY >= 0.0f) {
            lift = 0.0f + MIZAR_GRAVITY;
            floor = 0.0f;
        } else {
            lift = 1.2f + MIZAR_GRAVITY;
            floor = -mizar->dropHeight;
        }
        stop = -(mizar->velY * mizar->velY) / (lift + lift);
        gap = mizar->height + floor - obj->trans.y_position;
        if (gap <= stop) {
            mizar->lift = 0.0f;
        } else {
            mizar->lift = 1.2f;
        }
    }
    if (mizar->partsVisible != 0) {
        if (mizar->partSet != 0) {
            mizar->wingTilt = 0x3300;
        } else {
            mizar->wingTilt = 0;
        }
        mizar->partSet ^= 1;
    }
    if (mizar->wingTilt != 0) {
        *gMizarTiltNext++ = (gMizarLimbs[2].joint * 6) + 2;
        *gMizarTiltNext++ = mizar->wingTilt;
        *gMizarTiltNext++ = (gMizarLimbs[3].joint * 6) + 2;
        *gMizarTiltNext++ = -mizar->wingTilt;
    }
}

void mizarHoldFlightHeight(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    f32 stop;
    f32 gap;
    f32 lift;
    f32 next;
    f32 accel;

    if (obj->trans.y_position != mizar->height) {
        if (mizar->velY > 0.0f) {
            lift = 0.0f + MIZAR_GRAVITY;
        } else {
            lift = 1.2f + MIZAR_GRAVITY;
        }
        stop = -(mizar->velY * mizar->velY) / (lift + lift);
        gap = mizar->height - obj->trans.y_position;
        if (gap <= stop) {
            mizar->lift = 0.0f;
        } else {
            mizar->lift = 1.2f;
        }
        accel = mizar->lift + MIZAR_GRAVITY;
        next = obj->trans.y_position + (mizar->velY * updateRateF) + (accel * 0.5f * updateRateF * updateRateF);
        if (obj->trans.y_position <= mizar->height && mizar->height <= next) {
            obj->trans.y_position = mizar->height;
            mizar->velY = 0.0f;
            mizar->lift = 1.0f;
        } else if (obj->trans.y_position >= mizar->height && mizar->height >= next) {
            obj->trans.y_position = mizar->height;
            mizar->velY = 0.0f;
            mizar->lift = 1.0f;
        }
    } else {
        mizar->lift = 1.0f;
    }
    if (mizar->partsVisible != 0) {
        if (mizar->partSet != 0) {
            mizar->wingTilt = 0x3300;
        } else {
            mizar->wingTilt = 0;
        }
        mizar->partSet ^= 1;
    }
    if (mizar->wingTilt != 0) {
        *gMizarTiltNext++ = (gMizarLimbs[2].joint * 6) + 2;
        *gMizarTiltNext++ = mizar->wingTilt;
        *gMizarTiltNext++ = (gMizarLimbs[3].joint * 6) + 2;
        *gMizarTiltNext++ = -mizar->wingTilt;
    }
}

void mizarAttackGroundSlam(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    s32 i;
    s16 angle;
    MizarObject *spawned;
    MizarImpactEntry blast;
    MizarShockEntry shock;
    Vec3f *origin;
    f32 x;
    f32 y;
    f32 z;
    f32 radius;
    f32 unused1;

    if (mizar->state != 10) {
        mizar->attack = 0;
        return;
    }
    if (mizar->attackFlags == 0) {
        mizar->flaresVisible = 1;
        mizarSetAnimMove(obj, mizar, 0x27, 0.0f);
        mizar->attackFlags |= 1;
    } else if (mizar->events & 0x40) {
        origin = &instance->points[4];
        x = origin->x;
        y = gMizarCutBaseY;
        z = origin->z;
        camStartShake(0, 0.0f, 0.0f, 2.0f, 15);
        amSndPlayXYZ(0x1CC, x, y, z, 4, NULL);
        blast.objectID = 0x313;
        blast.size = sizeof(MizarImpactEntry);
        blast.unk3 = 0;
        blast.damage = 0x200;
        blast.fadeStart = 2.0f;
        blast.lifetime = 4.0f;
        blast.x = x;
        blast.y = y;
        blast.z = z;
        spawned = objSetupObject(&blast, 1);
        if (spawned != NULL) {
            spawned->entry = NULL;
        }
        shock.objectID = 0x14A;
        shock.unkE = MIZAR_EFFECT_LIFETIME;
        shock.unkC = 0x2000;
        shock.unk1C = 100;
        shock.unk20 = 0;
#if defined(VERSION_pal) || defined(VERSION_jpn)
        shock.unk18 = 0.2f;
#else
        shock.unk18 = 0.15f;
#endif
        shock.unk10 = 0.2f;
        if (mizar->unkF != 0) {
            radius = 60.0f;
            shock.unk14 = MIZAR_SHOCK_LARGE;
        } else {
            radius = 30.0f;
            shock.unk14 = MIZAR_SHOCK_SMALL;
        }
        angle = mizar->yaw - 0x4000;
        for (i = 0; i < 7; i++) {
            shock.x = x - (Sinf(angle) * radius);
            shock.y = (s16) y + 15;
            shock.z = z - (Cosf(angle) * radius);
            shock.yaw = angle;
            spawned = objSetupObject(&shock, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
            angle += 0x1554;
        }
    }
    if (mizar->events & 0x80) {
        mizar->attack = 0;
    }
}

void mizarAttackFlyingSlam(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    s32 i;
    s16 angle;
    MizarObject *spawned;
    MizarImpactEntry blast;
    MizarShockEntry shock;
    Vec3f *origin;
    f32 x;
    f32 y;
    f32 z;
    f32 radius;

    if (mizar->state != 5) {
        mizar->attack = 0;
        return;
    }
    mizar->solidPoints &= ~0x10;
    if (mizar->attackFlags & 1) {
        mizarSetAnimMove(obj, mizar, 0x14, 0.0f);
        mizar->attackFlags &= ~1;
    } else if (mizar->attackFlags & 2) {
        mizarSetAnimMove(obj, mizar, 0x16, 0.0f);
        mizar->voices |= 0x100;
        mizar->attackFlags &= ~2;
    }
    if (mizar->events & 0x40) {
        x = gMizarPoints[4].x;
        y = gMizarPoints[4].y - (model->points[4].radius * obj->trans.scale);
        z = gMizarPoints[4].z;
        camStartShake(0, 0.0f, 0.0f, 2.0f, 15);
        amSndPlayXYZ(0x1CC, x, y, z, 4, NULL);
        blast.objectID = 0x313;
        blast.size = sizeof(MizarImpactEntry);
        blast.unk3 = 0;
        blast.damage = 0x200;
        blast.fadeStart = 1.0f;
        blast.lifetime = 2.0f;
        blast.x = x;
        blast.y = y;
        blast.z = z;
        spawned = objSetupObject(&blast, 1);
        if (spawned != NULL) {
            spawned->entry = NULL;
        }
        shock.objectID = 0x14A;
        shock.unkE = MIZAR_EFFECT_LIFETIME;
        shock.unkC = 0x2000;
        shock.unk1C = 100;
        shock.unk20 = 0;
#if defined(VERSION_pal) || defined(VERSION_jpn)
        shock.unk18 = 0.2f;
#else
        shock.unk18 = 0.15f;
#endif
        shock.unk10 = 0.2f;
        radius = 30.0f;
        shock.unk14 = MIZAR_SHOCK_SMALL;
        angle = mizar->yaw - 0x4000;
        for (i = 0; i < 7; i++) {
            shock.x = x - (Sinf(angle) * radius);
            shock.y = (s16) y + 15;
            shock.z = z - (Cosf(angle) * radius);
            shock.yaw = angle;
            spawned = objSetupObject(&shock, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
            angle += 0x1554;
        }
    }
}

void mizarAttackGroundFireBalls(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    s32 i;
    MizarObject *spawned;
    MizarObject *player;
    MizarFireBallEntry beam;
    Vec3f *origin;
    f32 x;
    f32 y;
    f32 z;
    f32 distance;
    f32 step;

    if (mizar->state != 10) {
        gMizarBeamDone = 1;
        mizar->attack = 0;
        mizar->unk54 = 1;
        mizar->timer = 0.0f;
        return;
    }
    if (mizar->attackFlags == 0) {
        mizar->attackFlags |= 1;
        mizarSetAnimMove(obj, mizar, 0x28, 0.0f);
    }
    if (mizar->events & 0x10) {
        gMizarBeamDone = 0;
        mizar->flaresVisible = 2;
        mizar->timer = 1.0f;
    }
    if (mizar->timer > 0.0f) {
        player = objGetPlayerNo(0);
        origin = &instance->muzzles[4];
        step = gMizarCutBaseY + 30.0f;
        beam.objectID = 0x252;
        beam.size = sizeof(MizarFireBallEntry);
        beam.unk3 = 0;
        beam.owner = obj;
        x = player->trans.x_position - origin->x;
        y = step - origin->y;
        z = player->trans.z_position - origin->z;
        distance = sqrtf((x * x) + (y * y) + (z * z));
        x /= distance;
        y /= distance;
        z /= distance;
        beam.spin = 0x200;
        beam.speed = 20.0f;
        beam.direction.x = x;
        beam.direction.y = y;
        beam.direction.z = z;
        for (i = 0; i < updateRate; i++) {
            step = i * beam.speed;
            beam.x = origin->x + (x * step);
            beam.y = origin->y + (y * step);
            beam.z = origin->z + (z * step);
            beam.distance = distance - step;
            spawned = objSetupObject(&beam, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
        }
        mizar->timer -= updateRateF / MIZAR_FPS;
        if (mizar->timer <= 0.0f) {
            mizar->triggers |= 1;
            mizar->unk18 = 0.5f;
            gMizarBeamDone = 1;
            mizar->attack = 0;
            mizar->unk54 = 1;
            mizar->timer = 0.0f;
            mizarSetAnimMove(obj, mizar, 0x2A, 0.0f);
        }
    }
}

void mizarAttackFlyingFireBalls(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    MizarObject *spawned;
    Vec3f *joint;
    Vec3f *origin;
    s32 i;
    MizarFireBallEntry beam;
    f32 x;
    f32 y;
    f32 z;
    f32 targetY;
    f32 distance;
    f32 step;
    s16 yaw;
    s16 pitch;

    if (mizar->state != 4) {
        gMizarBeamDone = 1;
        mizar->attack = 0;
        mizar->unk54 = 1;
        mizar->timer = 0.0f;
        return;
    }
    player = objGetPlayerNo(0);
    targetY = gMizarCutBaseY + 30.0f;
    joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[0].joint * 3];
    x = player->trans.x_position - joint->x;
    y = targetY - joint->y;
    z = player->trans.z_position - joint->z;
    yaw = Arctanf(x, z) + 0x8000;
    mizar->yaw = mizarStepAngleToTarget(mizar->yaw, yaw, MIZAR_YAW_RATE, updateRate);
    mizar->yawTarget = mizar->yaw;
    pitch = Arctanf(y, sqrtf((x * x) + (z * z)));
    mizar->pitch = mizarStepAngleToTarget(mizar->pitch, pitch, MIZAR_TILT_RATE, updateRate);
    if (yaw == mizar->yaw && pitch == mizar->pitch) {
        mizar->attackFlags |= 1;
    }
    if ((mizar->attackFlags & 1) && !(mizar->attackFlags & 2)) {
        mizar->attackFlags |= 2;
        mizarSetAnimMove(obj, mizar, 0xF, 0.0f);
    }
    if (mizar->events & 0x10) {
        gMizarBeamDone = 0;
        mizar->flaresVisible = 2;
        mizar->timer = 2.0f;
    }
    if (mizar->timer > 0.0f) {
        origin = &instance->muzzles[4];
        beam.objectID = 0x252;
        beam.size = sizeof(MizarFireBallEntry);
        beam.unk3 = 0;
        beam.owner = obj;
        x = player->trans.x_position - origin->x;
        y = targetY - origin->y;
        z = player->trans.z_position - origin->z;
        distance = sqrtf((x * x) + (y * y) + (z * z));
        x /= distance;
        y /= distance;
        z /= distance;
        beam.spin = 0x200;
        beam.speed = 20.0f;
        beam.direction.x = x;
        beam.direction.y = y;
        beam.direction.z = z;
        for (i = 0; i < updateRate; i++) {
            step = i * beam.speed;
            beam.x = origin->x + (x * step);
            beam.y = origin->y + (y * step);
            beam.z = origin->z + (z * step);
            beam.distance = distance - step;
            spawned = objSetupObject(&beam, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
        }
        mizar->timer -= updateRateF / MIZAR_FPS;
        if (mizar->timer <= 0.0f) {
            mizar->triggers |= 1;
            mizar->unk18 = 0.5f;
            gMizarBeamDone = 1;
            mizar->attack = 0;
            mizar->unk54 = 1;
            mizar->timer = 0.0f;
            mizarSetAnimMove(obj, mizar, 0x11, 0.0f);
        }
    }
}

void mizarAttackGroundEyeBeams(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    MizarObject *spawned;
    Vec3f *muzzle;
    MizarEyeBeamEntry ball;
    f32 y;

    if (mizar->state != 10) {
        mizar->attack = 0;
        mizar->timer = 0.0f;
        return;
    }
    mizar->attackFlags |= 1;
    if ((mizar->attackFlags & 1) && !(mizar->attackFlags & 2)) {
        mizar->attackFlags |= 2;
        mizarSetAnimMove(obj, mizar, 0x2B, 0.0f);
    }
    if (mizar->events & 0x200) {
        mizar->attackFlags |= 4;
    }
    if (mizar->attackFlags & 4) {
        if (!(mizar->attackFlags & 0x30) && mizar->flaresVisible == 0) {
            mizar->flaresVisible = 4;
        }
        if (mizar->flareColour != NULL && mizar->flareColour->alpha >= 230) {
            mizar->attackFlags |= 8;
        }
        if (mizar->timer == 0.0f && (mizar->attackFlags & 8)) {
            player = objGetPlayerNo(0);
            y = gMizarCutBaseY + 30.0f;
            if (mizar->shots & 1) {
                muzzle = &instance->muzzles[1];
                mizar->attackFlags |= 0x20;
            } else {
                muzzle = &instance->muzzles[0];
                mizar->attackFlags |= 0x10;
            }
            ball.objectID = 0x30E;
            ball.size = sizeof(MizarEyeBeamEntry);
            ball.unk3 = 0;
            ball.x = muzzle->x;
            ball.y = muzzle->y;
            ball.z = muzzle->z;
            ball.targetX = player->trans.x_position;
            ball.targetY = y;
            ball.targetZ = player->trans.z_position;
            ball.speed = 30.0f;
            ball.owner = obj;
            spawned = objSetupObject(&ball, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
            amSndPlayXYZ(0x1D0, muzzle->x, muzzle->y, muzzle->z, 4, NULL);
            mizar->shots++;
            mizar->timer = 0.1f;
            if ((mizar->attackFlags & 0x30) == 0x30) {
                mizar->attackFlags &= ~0x38;
            }
        } else {
            mizar->timer -= updateRateF / MIZAR_FPS;
            if (mizar->timer <= 0.0f) {
                mizar->timer = 0.0f;
                if (mizar->shots == 4) {
                    mizar->attack = 0;
                    mizarSetAnimMove(obj, mizar, 0x2D, 0.0f);
                }
            }
        }
    }
}

void mizarAttackFlyingEyeBeams(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    MizarObject *spawned;
    Vec3f *muzzle;
    s32 pad[2];
    MizarEyeBeamEntry ball;
    f32 x;
    f32 y;
    f32 z;
    s16 yaw;
    s16 pitch;

    if (mizar->state != 4) {
        mizar->attack = 0;
        mizar->timer = 0.0f;
        return;
    }
    player = objGetPlayerNo(0);
    muzzle = (Vec3f *) &gMizarJointPos[gMizarLimbs[4].joint * 3];
    x = player->trans.x_position - muzzle->x;
    y = player->trans.y_position - muzzle->y;
    z = player->trans.z_position - muzzle->z;
    yaw = Arctanf(x, z) + 0x8000;
    mizar->yaw = mizarStepAngleToTarget(mizar->yaw, yaw, MIZAR_YAW_RATE, updateRate);
    mizar->yawTarget = mizar->yaw;
    pitch = Arctanf(y, sqrtf((x * x) + (z * z)));
    mizar->pitch = mizarStepAngleToTarget(mizar->pitch, pitch, MIZAR_TILT_RATE, updateRate);
    if (yaw == mizar->yaw && pitch == mizar->pitch) {
        mizar->attackFlags |= 1;
    }
    if ((mizar->attackFlags & 1) && !(mizar->attackFlags & 2)) {
        mizar->attackFlags |= 2;
        mizarSetAnimMove(obj, mizar, 0x1A, 0.0f);
    }
    if (mizar->events & 0x200) {
        mizar->attackFlags |= 4;
    }
    if (mizar->attackFlags & 4) {
        if (!(mizar->attackFlags & 0x30) && mizar->flaresVisible == 0) {
            mizar->flaresVisible = 4;
        }
        if (mizar->flareColour != NULL && mizar->flareColour->alpha >= 230) {
            mizar->attackFlags |= 8;
        }
        if (mizar->timer == 0.0f && (mizar->attackFlags & 8)) {
            if (mizar->shots & 1) {
                muzzle = &instance->muzzles[1];
                mizar->attackFlags |= 0x20;
            } else {
                muzzle = &instance->muzzles[0];
                mizar->attackFlags |= 0x10;
            }
            ball.objectID = 0x30E;
            ball.size = sizeof(MizarEyeBeamEntry);
            ball.unk3 = 0;
            ball.x = muzzle->x;
            ball.y = muzzle->y;
            ball.z = muzzle->z;
            ball.targetX = player->trans.x_position;
            ball.targetY = (s16) player->trans.y_position + 30.0f;
            ball.targetZ = player->trans.z_position;
            ball.speed = 30.0f;
            ball.owner = obj;
            spawned = objSetupObject(&ball, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
            amSndPlayXYZ(0x1D0, muzzle->x, muzzle->y, muzzle->z, 4, NULL);
            mizar->shots++;
            mizar->timer = 0.1f;
            if ((mizar->attackFlags & 0x30) == 0x30) {
                mizar->attackFlags &= ~0x38;
            }
        } else {
            mizar->timer -= updateRateF / MIZAR_FPS;
            if (mizar->timer <= 0.0f) {
                mizar->timer = 0.0f;
                if (mizar->shots == 6) {
                    mizar->attack = 0;
                    mizarSetAnimMove(obj, mizar, 0x1C, 0.0f);
                }
            }
        }
    }
}

void mizarAttackElectroSweep(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarObject *player;
    MizarObject *spawned;
    Vec3f *joint;
    Vec3f *muzzle;
    f32 time;
    MizarLimbState *state;
    MizarElectroEntry electro;
    f32 x;
    f32 y;
    f32 z;
    f32 offset;
    f32 fadeTime;
    s16 yaw;
    s16 angle;

    if (mizar->attackFlags == 0) {
        joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[0].joint * 3];
        x = gMizarCutCentre.x - joint->x;
        z = gMizarCutCentre.z - joint->z;
        yaw = Arctanf(x, z) + 0x8000;
        mizar->yaw = mizarStepAngleToTarget(mizar->yaw, yaw, MIZAR_YAW_RATE, updateRate);
        mizar->yawTarget = mizar->yaw;
        if (yaw == mizar->yaw) {
            mizar->attackFlags |= 1;
        }
    }
    if (mizar->attackFlags & 1) {
        if (mizar->timer == 0.0f) {
            if (!(mizar->attackFlags & 2)) {
                mizarSetAnimMove(obj, mizar, 0x17, 0.0f);
                mizar->attackFlags |= 2;
                mizar->flaresVisible = 3;
            }
            if (mizar->events & 0x100) {
                time = mathRnd(5, 15);
                fadeTime = 0.3f;
                electro.size = sizeof(MizarElectroEntry);
                electro.unk3 = 0;
                electro.fadeTime = time;
                electro.totalTime = time + fadeTime;
                electro.growTime = fadeTime;
                electro.owner = obj;

                muzzle = &instance->muzzles[32];
                electro.objectID = 0x315;
                electro.x = muzzle->x;
                electro.y = muzzle->y;
                electro.z = muzzle->z;
                electro.pos = muzzle;
                electro.angle[0] = 0;
                electro.spin[0] = 0x800;
                electro.twist[0] = 0x1000;
                electro.angle[1] = -0x8000;
                electro.spin[1] = -0x800;
                electro.twist[1] = -0x1000;
                spawned = objSetupObject(&electro, 1);
                if (spawned != NULL) {
                    spawned->entry = NULL;
                }

                muzzle = &instance->muzzles[33];
                electro.objectID = 0x31B;
                electro.x = muzzle->x;
                electro.y = muzzle->y;
                electro.z = muzzle->z;
                electro.pos = muzzle;
                electro.angle[0] = 0x4000;
                electro.spin[0] = 0x400;
                electro.twist[0] = 0x1000;
                electro.angle[1] = -0x4000;
                electro.spin[1] = -0x400;
                electro.twist[1] = -0x1000;
                spawned = objSetupObject(&electro, 1);
                if (spawned != NULL) {
                    spawned->entry = NULL;
                }

                muzzle = &instance->muzzles[34];
                electro.objectID = 0x315;
                electro.x = muzzle->x;
                electro.y = muzzle->y;
                electro.z = muzzle->z;
                electro.pos = muzzle;
                electro.angle[0] = 0;
                electro.spin[0] = -0x800;
                electro.twist[0] = 0x1000;
                electro.angle[1] = -0x8000;
                electro.spin[1] = 0x800;
                electro.twist[1] = 0x1000;
                spawned = objSetupObject(&electro, 1);
                if (spawned != NULL) {
                    spawned->entry = NULL;
                }

                mizar->timer = electro.totalTime;
                player = objGetPlayerNo(0);
                x = player->trans.x_position - gMizarCutCentre.x;
                z = player->trans.z_position - gMizarCutCentre.z;
                angle = Arctanf(x, z);
                mizar->sweepSpeed = mathRnd(0x50, 0x200);
                if (angle < gMizarCutAngle) {
                    mizar->sweepSpeed = -mizar->sweepSpeed;
                }
                gMizarSweepPos.x = gMizarCutCentre.x;
                gMizarSweepPos.y = gMizarCutBaseY + 15.0f;
                gMizarSweepPos.z = gMizarCutCentre.z;
                gMizarSweepAngle = 0;
            }
        } else {
            gMizarSweepAngle += mizar->sweepSpeed * updateRate;
            offset = Sinf(gMizarSweepAngle) * gMizarSweepWidth;
            gMizarSweepPos.x = (Sinf(gMizarCutAngle + 0x4000) * offset) + gMizarCutCentre.x;
            gMizarSweepPos.z = (Cosf(gMizarCutAngle + 0x4000) * offset) + gMizarCutCentre.z;
            joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[6].joint * 3];
            x = gMizarSweepPos.x - joint->x;
            z = gMizarSweepPos.z - joint->z;
            mizar->yaw = mizarStepAngleToTarget(mizar->yaw, Arctanf(x, z) + 0x8000,
                                                          MIZAR_YAW_RATE, updateRate);
            mizar->yawTarget = mizar->yaw;
            joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[6].joint * 3];
            x = gMizarSweepPos.x - joint->x;
            y = gMizarSweepPos.y - joint->y;
            z = gMizarSweepPos.z - joint->z;
            state = &gMizarLimbStates[6];
            state->targetPitch = Arctanf(y, sqrtf((x * x) + (z * z)));
            mizar->timer -= updateRateF / MIZAR_FPS;
            if (mizar->timer <= 0.0f) {
                mizar->timer = 0.0f;
                mizar->attack = 0;
                mizar->unk54 = 1;
                state->targetPitch = 0;
                mizarSetAnimMove(obj, mizar, 0x19, 0.0f);
            }
        }
    }
}

void mizarAttackRockStorm(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarObject *spawned;
    MizarRockEntry rock;
    s16 chance;
    MizarRocks *rocks;

    if (mizar->attackFlags == 0) {
        mizarSetAnimMove(obj, mizar, 7, 0.0f);
        mizar->attackFlags |= 1;
    }
    if (mizar->events & 1) {
        if (mizar->flags & 4) {
            mizar->timer = 20.0f;
        } else if (mizar->flags & 2) {
            mizar->timer = 15.0f;
        } else if (mizar->flags & 1) {
            mizar->timer = 10.0f;
        }
        mizar->attackFlags |= 2;
    }
    if (mizar->attackFlags & 2) {
        if (mizar->timer > 0.0f) {
            rocks = &gMizarRocks;
            if (gMizarRocks.elapsed >= gMizarRocks.interval) {
                chance = mathRnd(1, rocks->chances[2]);
                if (chance <= rocks->chances[0]) {
                    rock.objectID = 0x18E;
                    rock.type = 0;
                } else if (chance <= rocks->chances[1]) {
                    rock.objectID = 0x1A7;
                    rock.type = 1;
                } else if (chance <= rocks->chances[2]) {
                    rock.objectID = 0x6F;
                    rock.type = 2;
                }
                rock.size = sizeof(MizarRockEntry);
                rock.x = gMizarRockPos[0];
                rock.y = gMizarRockPos[1];
                rock.z = gMizarRockPos[2];
                spawned = objSetupObject(&rock, 1);
                if (spawned != NULL) {
                    spawned->entry = NULL;
                }
                rocks->elapsed = 0.0f;
            } else {
                rocks->elapsed += updateRateF / MIZAR_FPS;
            }
            mizar->timer -= updateRateF / MIZAR_FPS;
            if (mizar->timer <= 0.0f) {
                mizar->timer = 0.0f;
                mizarSetAnimMove(obj, mizar, 0x20, 0.0f);
            }
        } else if (gMizarRockCount == 0) {
            mizar->attack = 0;
        }
    }
}

void mizarReactHeadHitWithArm(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    if (mizar->state != 10) {
        mizar->attack = 0;
        mizar->unkB6 = 0;
        mizar->timer = 0.0f;
        return;
    }
    if (mizar->attackFlags == 0) {
        mizarSetAnimMove(obj, mizar, 0x24, 0.0f);
        mizar->attackFlags |= 1;
        mizar->timer = 5.0f;
    }
    if (mizar->attackFlags != 0) {
        mizar->timer -= updateRateF / MIZAR_FPS;
        if (mizar->timer <= 0.0f) {
            mizar->attack = 0;
            mizar->unkB6 = 0;
            mizar->timer = 0.0f;
        }
    }
}

void mizarReactHeadHitArmless(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    if (mizar->attackFlags == 0) {
        mizarSetAnimMove(obj, mizar, 0x2E, 0.0f);
        mizar->attackFlags |= 1;
        mizar->timer = 5.0f;
    }
    if (mizar->attackFlags != 0) {
        mizar->timer -= updateRateF / MIZAR_FPS;
        if (mizar->timer <= 0.0f) {
            mizar->attack = 0;
            mizar->unkB6 = 0;
            mizar->timer = 0.0f;
        }
    }
}

void mizarTurnToTargetYaw(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    s32 left;
    s32 right;
    f32 delta;

    // Turn smoothly towards yawTarget.
    if (mizar->yaw != mizar->yawTarget) {
        mizar->yaw = dAngle(mizar->yaw, mizar->yawTarget, 1.0f - Powerf(MIZAR_CAMERA_LAG, updateRate));
        right = (mizar->yawTarget - mizar->yaw) & 0xFFFF;
        left = (mizar->yaw - mizar->yawTarget) & 0xFFFF;
        if (left < right) {
            delta = -(f32) left;
        } else {
            delta = right;
        }
        if (delta >= -20.0f && delta <= 20.0f) {
            mizar->yaw = mizar->yawTarget;
        }
    }
}

void mizarUpdateMovement(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    Vec3f *end;
    Vec3f *delta;
    s32 i;
    s32 nearest;
    MizarIntersect results[MIZAR_NUM_POINTS];
    Vec3f ends[MIZAR_NUM_POINTS];
    f32 radii[MIZAR_NUM_POINTS];
    Vec3f offsets[MIZAR_NUM_POINTS];
    Vec3f offset;
    Vec3f normalSum;
    Vec3f target;
    f32 accelX;
    f32 accelY;
    f32 accelZ;
    f32 x;
    f32 y;
    f32 z;
    f32 velX;
    f32 velZ;
    f32 velY;
    f32 accel;
    f32 speed;
    f32 newSpeed;
    f32 half;
    u32 hits;
    u32 flags;
    Vec3s undo;
    Vec3s angle;
    u16 surfaces[MIZAR_NUM_POINTS];
    u16 bit;
    u16 solid;

    instance = obj->models[obj->modelIndex];
    model = instance->model;

    // Limit the climbing and falling speeds.
    accelY = mizar->lift + MIZAR_GRAVITY;
    velY = mizar->velY + MIZAR_STEP(accelY * updateRateF);
    speed = mizar->velY;
    if (accelY > 0.0f) {
        if (speed < MIZAR_MAX_CLIMB && velY < MIZAR_MAX_CLIMB) {
            accel = accelY;
        } else if (speed < MIZAR_MAX_CLIMB && velY >= MIZAR_MAX_CLIMB) {
            accel = (MIZAR_MAX_CLIMB - speed) / MIZAR_STEP(updateRateF);
        } else if (speed >= MIZAR_MAX_CLIMB) {
            accel = 0.0f;
        }
    } else if (accelY < 0.0f) {
        if (speed > -MIZAR_MAX_CLIMB && velY > -MIZAR_MAX_CLIMB) {
            accel = accelY;
        } else if (speed > -MIZAR_MAX_CLIMB && velY <= -MIZAR_MAX_CLIMB) {
            accel = (-MIZAR_MAX_CLIMB - speed) / MIZAR_STEP(updateRateF);
        } else if (speed <= -MIZAR_MAX_CLIMB) {
            accel = 0.0f;
        }
    } else {
        accel = 0.0f;
    }
    accelY = accel;

    // Limit the horizontal speed.
    accelX = mizar->moveX * mizar->thrust;
    accelZ = mizar->moveZ * mizar->thrust;
    speed = sqrtf((mizar->velX * mizar->velX) + (mizar->velZ * mizar->velZ));
    velX = mizar->velX + MIZAR_STEP(accelX * updateRateF);
    velZ = mizar->velZ + MIZAR_STEP(accelZ * updateRateF);
    newSpeed = sqrtf((velX * velX) + (velZ * velZ));
    accel = mizar->thrust;
    if (newSpeed > speed) {
        if (speed < mizar->maxSpeed && newSpeed < mizar->maxSpeed) {
            accel = mizar->thrust;
        } else if (speed < mizar->maxSpeed && newSpeed >= mizar->maxSpeed) {
            accel = (mizar->maxSpeed - speed) / MIZAR_STEP(updateRateF);
        } else if (speed >= mizar->maxSpeed) {
            accel = 0.0f;
        }
    }
    accelX = mizar->moveX * accel;
    accelZ = mizar->moveZ * accel;
    half = MIZAR_STEP_SQUARED(0.5f * updateRateF * updateRateF);
    target.x = obj->trans.x_position + MIZAR_STEP(mizar->velX * updateRateF) + (accelX * half);
    target.y = obj->trans.y_position + MIZAR_STEP(mizar->velY * updateRateF) + (accelY * half);
    target.z = obj->trans.z_position + MIZAR_STEP(mizar->velZ * updateRateF) + (accelZ * half);
    if (newSpeed >= mizar->maxSpeed) {
        velX /= newSpeed;
        velZ /= newSpeed;
        mizar->velX = mizar->maxSpeed * velX;
        mizar->velZ = mizar->maxSpeed * velZ;
    } else {
        mizar->velX = velX;
        mizar->velZ = velZ;
    }
    obj->velocity.x = mizar->velX;
    obj->velocity.z = mizar->velZ;
    mizar->velY += MIZAR_STEP(accelY * updateRateF);

    // Turn the collision points from the last rotation to the new one.
    undo.x = -mizar->lastYaw;
    undo.y = -mizar->lastPitch;
    undo.z = -mizar->lastRoll;
    angle.x = mizar->yaw;
    angle.y = mizar->pitch;
    angle.z = mizar->roll;
    solid = mizar->solidPoints;
    end = ends;
    delta = offsets;
    for (i = 0; i < MIZAR_NUM_POINTS; i++) {
        radii[i] = model->points[i].radius * obj->trans.scale;
        surfaces[i] = model->points[i].surface;
        if (solid & 1) {
            surfaces[i] |= 0x40;
        }
        offset.x = instance->points[i].x - obj->trans.x_position;
        offset.y = instance->points[i].y - obj->trans.y_position;
        offset.z = instance->points[i].z - obj->trans.z_position;
        mathOneFloatYPR(&undo, &offset);
        mathOneFloatRPY(&angle, &offset);
        end->x = target.x + offset.x;
        end->y = target.y + offset.y;
        end->z = target.z + offset.z;
        delta->x = end->x - target.x;
        delta->y = end->y - target.y;
        delta->z = end->z - target.z;
        solid >>= 1;
        end++;
        delta++;
    }
    trackMakePolylist(MIZAR_NUM_POINTS, gMizarPoints, ends, radii, 0, 0, 0);
    hits = trackGetPlayerIntersect(obj, &target, gMizarPoints, ends, radii, offsets,
                                   surfaces, results, MIZAR_NUM_POINTS, &nearest, &normalSum);
    x = target.x - obj->trans.x_position;
    y = target.y - obj->trans.y_position;
    z = target.z - obj->trans.z_position;
    objMoveXYZ(obj, x, y, z);
    obj->velocity.y = y / MIZAR_STEP(updateRateF);
    mizar->onFloor = 0;
    mizar->floorPoints = 0;
    bit = 1;
    flags = hits;
    for (i = 0; i < MIZAR_NUM_POINTS; i++) {
        if ((flags & 1) && (results[i].hitFlags & 0x12)) {
            mizar->floorPoints |= bit;
        }
        bit <<= 1;
        flags >>= 1;
    }
    if (mizar->floorPoints & gMizarFootPoints) {
        mizar->onFloor = 1;
        mizar->velY = 0.0f;
    }
    delta = ends;
    end = gMizarPoints;
    for (i = 0; i < MIZAR_NUM_POINTS; i++) {
        end->x = delta->x;
        end->y = delta->y;
        end->z = delta->z;
        end++;
        delta++;
    }
}

void mizarUpdateAttackGlow(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    unkResetColourCycle *cycle;
    s32 i;

    switch (mizar->flaresVisible) {
        case 1:
            cycle = &gMizarFlareCycles[0];
            break;
        case 2:
            cycle = &gMizarFlareCycles[1];
            break;
        case 3:
            cycle = &gMizarFlareCycles[2];
            break;
        case 4:
            cycle = &gMizarFlareCycles[3];
            break;
        default:
            cycle = NULL;
            break;
    }
    if (cycle != NULL) {
        if (obj->unk9F == 0) {
            resetColourCycle(cycle);
            obj->unk9F = 2;
            mizar->flareColour = (MizarFlareColour *) cycle;
        }
        updateColourCycle(cycle, updateRate);
        instance = obj->models[obj->modelIndex];
        for (i = mizar->firstVertex; i < mizar->endVertex; i++) {
            instance->vertices[i].r = cycle->unk8;
            instance->vertices[i].g = cycle->unk9;
            instance->vertices[i].b = cycle->unkA;
        }
        mizar->flareSpin = updateRate << 10;
        if (cycle->unk0 + 1 == cycle->unkC->unk0) {
            mizar->flaresVisible = 0;
            obj->unk9F = 0;
            mizar->flareColour = NULL;
        }
    }
}

void mizarShrinkDestroyedLimb(MizarObject *obj, s32 limbIndex) {
    s32 i;
    MizarLimb *limb;
    MizarLimbState *state;
    ObjectHit *hit;
    ObjectHitSphere *sphere;

    limb = &gMizarLimbs[limbIndex];
    state = &gMizarLimbStates[limbIndex];
    hit = obj->hit;
    state->yaw = 0;
    state->pitch = 0;
    state->roll = 0;
    state->targetYaw = 0;
    state->targetPitch = 0;
    state->targetRoll = 0;
    state->scale = 0.01f;
    state->active = 0;
    for (i = limb->firstSphere; i <= limb->lastSphere; i++) {
        sphere = &hit->unk40[i];
        sphere->unk2F = 0;
        sphere->unk30_29 = 1;
        sphere->unk24 = gMizarSphereRadii[i] * state->scale;
    }
}

void mizarSetLimbHittable(MizarObject *obj, s32 limbIndex, s32 active) {
    s32 i;
    MizarLimb *limb;
    ObjectHit *hit;
    ObjectHitSphere *sphere;
    s32 unk2F;
    s32 disabled;

    limb = &gMizarLimbs[limbIndex];
    hit = obj->hit;
    if (active) {
        unk2F = 100;
        disabled = 0;
        gMizarLimbStates[limbIndex].active = 1;
    } else {
        unk2F = 0;
        disabled = 1;
        gMizarLimbStates[limbIndex].active = 0;
    }
    for (i = limb->firstSphere; i <= limb->lastSphere; i++) {
        sphere = &hit->unk40[i];
        sphere->unk2F = unk2F;
        sphere->unk30_29 = disabled;
    }
}

void mizarUpdateWingDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarLimbState *state;
    MizarLimb *limb;
    MizarObject *spawned;
    Vec3f *muzzle;
    Vec3f *joint;
    MizarWingBitEntry wing;
    MizarHandBitEntry part;
    SparkParams spark;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    s32 i;
    s32 index;
    s32 count;
    s32 brightness;
    UNUSED s32 pad3[2];
    s32 effects;
    s16 yaw;
    s16 angle;

    state = &gMizarLimbStates[2];
    limb = &gMizarLimbs[2];
    if (state->hit) {
        effects = 1;
        if (!(mizar->flags & 0x10)) {
            if ((mizar->flags & 8) && (mizar->events & 0x400)) {
                mizar->flags |= 0x10;
                mizar->partsVisible = 0;
                mizarShrinkDestroyedLimb(obj, 2);
                mizarShrinkDestroyedLimb(obj, 3);
                effects = 0x1B;
                if (mizar->voiceSound != NULL) {
                    amSndStopXYZ(mizar->voiceSound);
                }
                mizar->voices |= 0x400;
                state->health = limb->health;
            } else if ((mizar->flags & 4) && state->health <= 0) {
                mizar->flags |= 8;
                mizarSetAnimMove(obj, mizar, 0x21, 0.0f);
                mizarStartRelocation(obj, mizar);
                mizar->jetFirstFrame = 9;
                mizar->jetFrame = 0;
                mizar->jetStep = 0;
                effects = 7;
                mizar->dropHeight = 150.0f;
                if (mizar->voiceSound != NULL) {
                    amSndStopXYZ(mizar->voiceSound);
                }
                mizar->voices |= 8;
                state->health = limb->health;
                muzzle = &instance->muzzles[15];
                amSndPlayXYZ(0x1CD, muzzle->x, muzzle->y, muzzle->z, 1, &mizar->sound70);
            } else if ((mizar->flags & 2) && state->health <= 0) {
                mizar->flags |= 4;
                mizarSetAnimMove(obj, mizar, 0x1F, 0.0f);
                mizarStartRelocation(obj, mizar);
                mizar->jetFirstFrame = 6;
                effects = 7;
                mizar->dropHeight = 100.0f;
                if (mizar->voiceSound != NULL) {
                    amSndStopXYZ(mizar->voiceSound);
                }
                mizar->voices |= 4;
                state->health = limb->health;
            } else if ((mizar->flags & 1) && state->health <= 0) {
                mizar->flags |= 2;
                mizarSetAnimMove(obj, mizar, 0x1E, 0.0f);
                mizarStartRelocation(obj, mizar);
                mizar->jetFirstFrame = 3;
                effects = 7;
                mizar->dropHeight = 50.0f;
                if (mizar->voiceSound != NULL) {
                    amSndStopXYZ(mizar->voiceSound);
                }
                mizar->voices |= 4;
                state->health = limb->health;
            } else if (mizar->damage > 500) {
                mizar->voices |= 0x1000;
            } else {
                joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
                amSndPlayXYZ(0x1C8, joint->x, joint->y, joint->z, 4, NULL);
            }
        }
        if (effects & 1) {
            index = mathRnd(15, 19);
            muzzle = &instance->muzzles[index];
            yaw = mizar->yaw + 0x8000;
            spark.position.x = muzzle->x;
            spark.position.y = muzzle->y;
            spark.position.z = muzzle->z;
            spark.textureId = 20;
            spark.duration = 15;
            spark.opacity = 255;
            if (mizar->jetFirstFrame == 0) {
                spark.startColour = 0xFFFF80FF;
                spark.endColour = 0xFF0000FF;
            } else if (mizar->jetFirstFrame == 3) {
                spark.startColour = 0x8080FFFF;
                spark.endColour = 0xFF00FFFF;
            } else if (mizar->jetFirstFrame == 6) {
                spark.startColour = 0x80FFFFFF;
                spark.endColour = 0xFFFF00FF;
            } else {
                spark.startColour = 0x808080FF;
                spark.endColour = 0x00FF00FF;
            }
            for (i = 0; i < 8; i++) {
                spark.rotation.x = mathRnd(yaw - 0x1000, yaw + 0x1000);
                spark.rotation.y = mathRnd(0x1000, 0x5000);
                spark.speed = mathRnd(50, 100) * 0.1f;
                spark.length = mathRnd(400, 600) * 0.01f;
                sparkAdd(&spark);
            }
        }
        if (effects & 2) {
            brightness = obj->lighting->scale * 255.0f;
            joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
            for (i = 0; i < 8; i++) {
                index = mathRnd(15, 19);
                muzzle = &instance->muzzles[index];
                dx = muzzle->x - joint->x;
                dy = muzzle->y - joint->y;
                dz = muzzle->z - joint->z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                dx /= length;
                dy /= length;
                dz /= length;
                length = mathRnd(50, 100) * 0.1f;
                dx *= length;
                dy *= length;
                dz *= length;
                bloodSpurtAdd(muzzle->x, muzzle->y, muzzle->z, dx, dy, dz, brightness, 4, 2.0f);
            }
        }
        if (effects & 4) {
            wing.objectID = 0x32A;
            wing.size = sizeof(MizarWingBitEntry);
            wing.active = 1;
            wing.yaw = 0;
            wing.pitch = 0;
            wing.life = 2.0f;
            wing.spinLife = 2.0f;
            wing.gravity = 0.15f;
            angle = 0;
            muzzle = &instance->muzzles[15];
            joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
            for (i = 0; i < 5; i++) {
                dx = muzzle->x - joint->x;
                dy = muzzle->y - joint->y;
                dz = muzzle->z - joint->z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                dx /= length;
                dy /= length;
                dz /= length;
                wing.roll = angle;
                wing.direction.x = dx;
                wing.direction.y = dy;
                wing.direction.z = dz;
                wing.speed = length / 15.0f;
                wing.x = muzzle->x;
                wing.y = muzzle->y;
                wing.z = muzzle->z;
                spawned = objSetupObject(&wing, 1);
                if (spawned != NULL) {
                    spawned->entry = NULL;
                }
                angle += 0x3333;
                muzzle++;
            }
        }
        if (effects & 8) {
            part.objectID = 0x305;
            part.active = 1;
            part.yaw = 0;
            part.pitch = 0;
            part.roll = 0;
            part.matrix = gMizarMtx140;
            part.life = 3.0f;
            part.spinLife = 2.0f;
            part.gravity = 0.15f;
            muzzle = &instance->muzzles[20];
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            for (i = 0; i < 6; i++) {
                part.x = muzzle->x;
                part.y = muzzle->y;
                part.z = muzzle->z;
                dx = muzzle->x - joint->x;
                dy = muzzle->y - joint->y;
                dz = muzzle->z - joint->z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                dx /= length;
                dy /= length;
                dz /= length;
                part.direction.x = dx;
                part.direction.y = dy;
                part.direction.z = dz;
                part.speed = length / 15.0f;
                rl_mizarHandBitInit(gMizarObjs110[i], &part);
                muzzle++;
            }
            part.objectID = 0x306;
            part.active = 1;
            part.yaw = 0;
            part.pitch = 0;
            part.roll = 0;
            part.matrix = gMizarMtx180;
            part.life = 3.0f;
            part.spinLife = 2.0f;
            part.gravity = 0.15f;
            muzzle = &instance->muzzles[26];
            joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[3].joint * 3];
            for (i = 0; i < 6; i++) {
                part.x = muzzle->x;
                part.y = muzzle->y;
                part.z = muzzle->z;
                dx = muzzle->x - joint->x;
                dy = muzzle->y - joint->y;
                dz = muzzle->z - joint->z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                dx /= length;
                dy /= length;
                dz /= length;
                part.direction.x = dx;
                part.direction.y = dy;
                part.direction.z = dz;
                part.speed = length / 15.0f;
                rl_mizarHandBitInit(gMizarObjs128[i], &part);
                muzzle++;
            }
        }
        if (effects & 0x10) {
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            explosionStart(3, joint->x, joint->y, joint->z, 100, NULL);
            amSndPlayXYZ(0x48, joint->x, joint->y, joint->z, 4, NULL);
        }
    }
    if (mizar->partsVisible != 0 && (mizar->flags & 0xE) && updateRate < 4 && mathRnd(0, 20) == 10) {
        brightness = obj->lighting->scale * 255.0f;
        if (mizar->flags & 8) {
            count = 3;
        } else if (mizar->flags & 4) {
            count = 2;
        } else if (mizar->flags & 2) {
            count = 1;
        }
        joint = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
        for (i = 0; i < count; i++) {
            index = mathRnd(15, 19);
            muzzle = &instance->muzzles[index];
            dx = muzzle->x - joint->x;
            dy = muzzle->y - joint->y;
            dz = muzzle->z - joint->z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            length = mathRnd(50, 100) * 0.1f;
            dx *= length;
            dy *= length;
            dz *= length;
            bloodSpurtAdd(muzzle->x, muzzle->y, muzzle->z, dx, dy, dz, brightness, 4, 2.0f);
        }
    }
    if (mizar->partsVisible != 0 && (mizar->flags & 0xE)) {
        if (mizar->flags & 8) {
            count = 3;
        } else if (mizar->flags & 4) {
            count = 2;
        } else if (mizar->flags & 2) {
            count = 1;
        }
        for (i = 0; i < count; i++) {
            index = mathRnd(1, 5);
            mizar->triggers |= 1 << index;
            index = mathRnd(6, 10);
            mizar->triggers |= 1 << index;
        }
    }
}

// Animates the jet flames and keeps the jet sound on Mizar, with a Doppler shift.
void mizarUpdateFlightEffects(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    s32 i;
    MizarTextureState *state;
    Vec3f *muzzle;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 speed;
#ifdef VERSION_jpn
    s32 cents;
#endif
    Camera *camera;

    mizar->jetTimer += updateRateF / MIZAR_FPS;
    if (mizar->jetTimer >= 0.1f) {
        mizar->jetTimer = 0.0f;
        mizar->jetFrame += mizar->jetStep;
        if (mizar->jetFrame >= 3) {
            mizar->jetFrame = 1;
            mizar->jetStep = -1;
        } else if (mizar->jetFrame < 0) {
            mizar->jetFrame = 1;
            mizar->jetStep = 1;
        }
    }
    updateRate = (mizar->jetFirstFrame + mizar->jetFrame) << 8;
    state = instance->textureStates;
    for (i = 0; i < model->numTextureStates; i++) {
        if ((state->flags & 0xFF) == 0x1B) {
            state->frame = updateRate;
        }
        state++;
    }
    muzzle = &instance->muzzles[15];
    if (mizar->partsVisible != 0 && mizar->jetSound == NULL) {
        amSndPlayXYZ(0x1C7, muzzle->x, muzzle->y, muzzle->z, 1, &mizar->jetSound);
    } else if (mizar->partsVisible == 0 && mizar->jetSound != NULL) {
        amSndStopXYZ(mizar->jetSound);
    }
    if (mizar->jetSound != NULL) {
        amSndSetXYZ(mizar->jetSound, muzzle->x, muzzle->y, muzzle->z);
        camera = camGetPtr();
        dx = muzzle->x - camera->trans.x_position;
        dy = muzzle->y - camera->trans.y_position;
        dz = muzzle->z - camera->trans.z_position;
        distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        speed = (mizar->cameraDistance - distance) / updateRateF;
#ifdef VERSION_jpn
        // The Japanese release avoids a zero denominator in the Doppler ratio.
        cents = 315;
        if (speed == 60) {
            speed += 1.0f;
        }
        mizar->doppler += ((alCents2Ratio(((60 + speed) / (60 - speed)) * cents) - 1.2f) - mizar->doppler) * 0.5f;
#else
        mizar->doppler += ((alCents2Ratio(((60 + speed) / (60 - speed)) * 315.0f) - 1.2f) - mizar->doppler) * 0.5f;
#endif
        if (mizar->doppler > 0.8f) {
            mizar->doppler = 0.8f;
        } else if (mizar->doppler < -0.8f) {
            mizar->doppler = -0.8f;
        }
        mizar->cameraDistance = distance;
        dx = (mizar->doppler + 1.0f) * 100.0f;
#ifdef VERSION_pal
        dx += (5.0f / 9.0f) * mizar->velY;
#else
        dx += (2.0f / 3.0f) * mizar->velY;
#endif
        amSndSetPitchXYZ(mizar->jetSound, dx);
    }
    if (mizar->sound70 != NULL) {
        if (mizar->partsVisible == 0) {
            amSndStopXYZ(mizar->sound70);
        } else {
            amSndSetXYZ(mizar->sound70, muzzle->x, muzzle->y, muzzle->z);
        }
    }
}

void mizarUpdateHeadDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarLimbState *state;
    MizarLimb *limb;
    UNUSED s32 pad1;
    Vec3f *joint;
    Vec3f *body;
    MizarHandBitEntry part;
    MizarDeathEntry death;
    Vec3f velocity;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    s32 brightness;
    s32 i;
    UNUSED s32 pad2;
    s16 yaw;
    s16 pitch;
    Vec2s angle;

    state = &gMizarLimbStates[4];
    limb = &gMizarLimbs[4];
    if (state->hit) {
        if ((mizar->flags & 0x100) && (mizar->events & 0x2000)) {
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            body = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
            part.x = joint->x;
            part.y = joint->y;
            part.z = joint->z;
            part.objectID = 0x59;
            part.active = 1;
            part.yaw = 0;
            part.pitch = 0;
            part.roll = 0;
            part.life = 5.0f;
            part.spinLife = 5.0f;
            part.gravity = 0.15f;
            dx = joint->x - body->x;
            dy = joint->y - body->y;
            dz = joint->z - body->z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            part.direction.x = dx;
            part.direction.y = dy;
            part.direction.z = dz;
            part.speed = 3.0f;
            part.matrix = gMizarMtx500;
            rl_mizarHandBitInit(gMizarObj4F8, &part);
            gMizarCutTarget = (Vec3f *) &gMizarObj4F8->trans.x_position;
            yaw = Arctanf(dx, dz) + 0x8000;
            pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            brightness = obj->lighting->scale * 255.0f;
            for (i = 0; i < 8; i++) {
                angle.x = mathRnd(-0x2000, 0x2000) + yaw;
                angle.y = mathRnd(-0x2000, 0x2000) + pitch;
                velocity.x = 0.0f;
                velocity.y = 0.0f;
                velocity.z = mathRnd(50, 100) * -0.1f;
                mathOneFloatPY((Vec3s *) &angle, &velocity);
                bloodSpurtAdd(joint->x, joint->y, joint->z, velocity.x, velocity.y, velocity.z, brightness, 4, 2.0f);
            }
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            explosionStart(0x12, joint->x, joint->y, joint->z, 100, NULL);
            amSndPlayXYZ(0xD1, joint->x, joint->y, joint->z, 4, NULL);
            mizarShrinkDestroyedLimb(obj, 4);
        } else if (state->health <= 0) {
            if (mizar->unkF != 0) {
                state->health = limb->health;
                mizar->flags |= 0x100;
                mizarStartAlternateDefeat(obj, mizar);
            } else {
                amSndPlayXYZ(0x97, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 1,
                             &mizar->sound5C);
                state->health = limb->health;
                mizar->flags |= 0x100;
                mizarStartExplosiveDefeat(obj, mizar);
                death.objectID = 0x64;
                death.size = sizeof(MizarDeathEntry);
                death.unk3 = 0;
                death.x = obj->trans.x_position;
                death.y = obj->trans.y_position;
                death.z = obj->trans.z_position;
                death.owner = obj;

                death.limb = 7;
                death.angle[0] = 0;
                death.spin[0] = 0x800;
                death.twist[0] = 0x1000;
                death.angle[1] = -0x8000;
                death.spin[1] = -0x800;
                death.twist[1] = -0x1000;
                gMizarObj1150 = objSetupObject(&death, 1);
                if (gMizarObj1150 != NULL) {
                    gMizarObj1150->entry = NULL;
                }

                death.limb = 8;
                death.angle[0] = 0x4000;
                death.spin[0] = 0x400;
                death.twist[0] = 0x1000;
                death.angle[1] = -0x4000;
                death.spin[1] = -0x400;
                death.twist[1] = -0x1000;
                gMizarObj1154 = objSetupObject(&death, 1);
                if (gMizarObj1154 != NULL) {
                    gMizarObj1154->entry = NULL;
                }

                death.limb = 9;
                death.angle[0] = 0;
                death.spin[0] = -0x800;
                death.twist[0] = 0x1000;
                death.angle[1] = -0x8000;
                death.spin[1] = 0x800;
                death.twist[1] = 0x1000;
                gMizarObj1158 = objSetupObject(&death, 1);
                if (gMizarObj1158 != NULL) {
                    gMizarObj1158->entry = NULL;
                }

                death.limb = 10;
                death.angle[0] = 0;
                death.spin[0] = -0x800;
                death.twist[0] = 0x1000;
                death.angle[1] = -0x8000;
                death.spin[1] = 0x800;
                death.twist[1] = 0x1000;
                gMizarObj115C = objSetupObject(&death, 1);
                if (gMizarObj115C != NULL) {
                    gMizarObj115C->entry = NULL;
                }
            }
        } else {
            mizar->unkB6 = 1;
        }
    } else if ((mizar->flags & 0x100) && obj->animIndex == 0x2F && obj->frame >= 0.89f) {
        joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
        body = (Vec3f *) &gMizarJointPos[gMizarLimbs[1].joint * 3];
        brightness = obj->lighting->scale * 255.0f;
        dx = joint->x - body->x;
        dy = joint->y - body->y;
        dz = joint->z - body->z;
        length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        dx /= length;
        dy /= length;
        dz /= length;
        length = mathRnd(50, 100) * 0.1f;
        dx *= length;
        dy *= length;
        dz *= length;
        bloodSpurtAdd(joint->x, joint->y, joint->z, dx, dy, dz, brightness, 4, 2.0f);
    }
}

void mizarUpdateElectroArmDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarLimbState *state;
    MizarLimb *limb;
    UNUSED s32 pad1;
    Vec3f *joint;
    Vec3f *origin;
    Vec3f *end;
    UNUSED s32 pad2;
    MizarHandBitEntry part;
    Vec3f velocity;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    s32 brightness;
    s32 i;
    UNUSED s32 pad3;
    s16 yaw;
    s16 pitch;
    Vec2s angle;

    state = &gMizarLimbStates[6];
    limb = &gMizarLimbs[6];
    if (state->hit) {
        if ((mizar->flags & 0x40) && (mizar->events & 0x800)) {
            part.objectID = 0x339;
            part.active = 1;
            part.yaw = 0;
            part.pitch = 0;
            part.roll = 0;
            part.life = 3.0f;
            part.spinLife = 2.0f;
            part.gravity = 0.15f;
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            for (i = 0; i < 9; i++) {
                part.x = joint->x;
                part.y = joint->y;
                part.z = joint->z;
                if (i == 4) {
                    end = &instance->muzzles[32];
                } else if (i == 6) {
                    end = &instance->muzzles[33];
                } else if (i == 8) {
                    end = &instance->muzzles[34];
                } else {
                    end = joint + 1;
                }
                if (i == 4 || i == 6 || i == 8) {
                    part.speed = 8.0f;
                } else if (i == 3 || i == 5 || i == 7) {
                    part.speed = 7.0f;
                } else {
                    part.speed = i + 4.0f;
                }
                dx = end->x - joint->x;
                dy = end->y - joint->y;
                dz = end->z - joint->z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                dx /= length;
                dy /= length;
                dz /= length;
                part.direction.x = dx;
                part.direction.y = dy;
                part.direction.z = dz;
                part.matrix = (f32 (*)[4]) ((f32 *) gMizarMtx1E8 + (i << 4));
                rl_mizarHandBitInit(gMizarObjs1C0[i], &part);
                joint++;
            }
            origin = &instance->muzzles[35];
            joint = &instance->muzzles[37];
            dx = joint->x - origin->x;
            dy = joint->y - origin->y;
            dz = joint->z - origin->z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            yaw = Arctanf(dx, dz) + 0x8000;
            pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            brightness = obj->lighting->scale * 255.0f;
            for (i = 0; i < 8; i++) {
                angle.x = mathRnd(-0x2000, 0x2000) + yaw;
                angle.y = mathRnd(-0x2000, 0x2000) + pitch;
                velocity.x = 0.0f;
                velocity.y = 0.0f;
                velocity.z = mathRnd(50, 100) * -0.1f;
                mathOneFloatPY((Vec3s *) &angle, &velocity);
                bloodSpurtAdd(origin->x, origin->y, origin->z, velocity.x, velocity.y, velocity.z, brightness, 4, 2.0f);
            }
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            explosionStart(3, joint->x, joint->y, joint->z, 100, NULL);
            amSndPlayXYZ(0xD1, joint->x, joint->y, joint->z, 4, NULL);
            mizarShrinkDestroyedLimb(obj, 6);
        } else if (state->health <= 0) {
            state->health = limb->health;
            mizar->flags |= 0x40;
            mizarStartElectroArmCut(obj, mizar);
        }
    } else if (mizar->flags & 0x40) {
        if (obj->animIndex == 0x25 && obj->frame >= 0.43f) {
            origin = &instance->muzzles[35];
            joint = &instance->muzzles[37];
            brightness = obj->lighting->scale * 255.0f;
            dx = joint->x - origin->x;
            dy = joint->y - origin->y;
            dz = joint->z - origin->z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            length = mathRnd(50, 100) * 0.1f;
            dx *= length;
            dy *= length;
            dz *= length;
            bloodSpurtAdd(origin->x, origin->y, origin->z, dx, dy, dz, brightness, 4, 2.0f);
            mizar->triggers |= 0x2800;
        } else if (obj->animIndex != 0x25 && mathRnd(1, 5) == 3) {
            mizar->triggers |= 0x2800;
        }
    }
}

void mizarUpdateSlamArmDamage(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    MizarLimbState *state;
    MizarLimb *limb;
    UNUSED s32 pad1;
    Vec3f *joint;
    Vec3f *origin;
    Vec3f *end;
    UNUSED s32 pad2;
    MizarHandBitEntry part;
    Vec3f velocity;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    s32 brightness;
    s32 i;
    UNUSED s32 pad3;
    s16 yaw;
    s16 pitch;
    Vec2s angle;

    state = &gMizarLimbStates[5];
    limb = &gMizarLimbs[5];
    if (state->hit) {
        if ((mizar->flags & 0x80) && (mizar->events & 0x1000)) {
            part.objectID = 0x7A;
            part.active = 1;
            part.yaw = 0;
            part.pitch = 0;
            part.roll = 0;
            part.life = 3.0f;
            part.spinLife = 2.0f;
            part.gravity = 0.15f;
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            for (i = 0; i < 3; i++) {
                part.x = joint->x;
                part.y = joint->y;
                part.z = joint->z;
                if (i == 2) {
                    end = &gMizarPoints[4];
                } else {
                    end = joint + 1;
                }
                dx = end->x - joint->x;
                dy = end->y - joint->y;
                dz = end->z - joint->z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                dx /= length;
                dy /= length;
                dz /= length;
                part.direction.x = dx;
                part.direction.y = dy;
                part.direction.z = dz;
                part.speed = i + 4.0f;
                part.matrix = (f32 (*)[4]) ((f32 *) gMizarMtx438 + (i << 4));
                rl_mizarHandBitInit(gMizarObjs428[i], &part);
                joint++;
            }
            origin = &instance->muzzles[36];
            joint = &instance->muzzles[38];
            dx = joint->x - origin->x;
            dy = joint->y - origin->y;
            dz = joint->z - origin->z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            yaw = Arctanf(dx, dz) + 0x8000;
            pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            brightness = obj->lighting->scale * 255.0f;
            for (i = 0; i < 8; i++) {
                angle.x = mathRnd(-0x2000, 0x2000) + yaw;
                angle.y = mathRnd(-0x2000, 0x2000) + pitch;
                velocity.x = 0.0f;
                velocity.y = 0.0f;
                velocity.z = mathRnd(50, 100) * -0.1f;
                mathOneFloatPY((Vec3s *) &angle, &velocity);
                bloodSpurtAdd(origin->x, origin->y, origin->z, velocity.x, velocity.y, velocity.z, brightness, 4, 2.0f);
            }
            joint = (Vec3f *) &gMizarJointPos[limb->joint * 3];
            explosionStart(3, joint->x, joint->y, joint->z, 100, NULL);
            amSndPlayXYZ(0xD1, joint->x, joint->y, joint->z, 4, NULL);
            mizarShrinkDestroyedLimb(obj, 5);
        } else if (state->health <= 0) {
            state->health = limb->health;
            mizar->flags |= 0x80;
            mizarStartSlamArmCut(obj, mizar);
        }
    } else if (mizar->flags & 0x80) {
        if (obj->animIndex == 0x26 && obj->frame >= 0.5f) {
            origin = &instance->muzzles[36];
            joint = &instance->muzzles[38];
            brightness = obj->lighting->scale * 255.0f;
            dx = joint->x - origin->x;
            dy = joint->y - origin->y;
            dz = joint->z - origin->z;
            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= length;
            dy /= length;
            dz /= length;
            length = mathRnd(50, 100) * 0.1f;
            dx *= length;
            dy *= length;
            dz *= length;
            bloodSpurtAdd(origin->x, origin->y, origin->z, dx, dy, dz, brightness, 4, 2.0f);
            mizar->triggers |= 0x5000;
        } else if (obj->animIndex != 0x26 && mathRnd(1, 5) == 3) {
            mizar->triggers |= 0x5000;
        }
    }
}

// Starts the most important voice line that is due, or keeps the current one on Mizar.
void mizarUpdateVoiceSound(MizarObject *obj, Mizar *mizar, MizarModel *model, MizarModelInstance *instance,
                                      s32 updateRate, f32 updateRateF) {
    Vec3f *muzzle;
    s32 sound;
    s32 type;

    if (mizar->voiceSound == NULL) {
        sound = -1;
        type = 0;
        if (mizar->voices & 1) {
            mizar->voiceMuzzle = 4;
            sound = 0x1CE;
            type = 4;
        } else if (mizar->voices & 2) {
            mizar->voiceMuzzle = 4;
            sound = 0x1CF;
            type = 4;
        } else if (mizar->voices & 4) {
            mizar->voiceMuzzle = 4;
            sound = 0x1C9;
            type = 4;
        } else if (mizar->voices & 8) {
            mizar->voiceMuzzle = 4;
            sound = 0x1CA;
            type = 4;
        } else if (mizar->voices & 0x10) {
            mizar->voiceMuzzle = 4;
            sound = 0x1CB;
            type = 1;
        } else if (mizar->voices & 0x20) {
            mizar->voiceMuzzle = 0x21;
            sound = 0x1D1;
            type = 1;
        } else if (mizar->voices & 0x40) {
            mizar->voiceMuzzle = 4;
            sound = 0x222;
            type = 4;
            mizar->unk18 = 1.0f;
        } else if (mizar->voices & 0x80) {
            mizar->voiceMuzzle = 4;
            sound = 0x223;
            type = 4;
            mizar->unk18 = 1.0f;
        } else if (mizar->voices & 0x100) {
            mizar->voiceMuzzle = 4;
            sound = 0x207;
            type = 4;
        } else if (mizar->voices & 0x200) {
            mizar->voiceMuzzle = 4;
            sound = 0x224;
            type = 4;
        } else if (mizar->voices & 0x400) {
            mizar->voiceMuzzle = 4;
            sound = 0x225;
            type = 4;
        } else if (mizar->voices & 0x800) {
            mizar->voiceMuzzle = 4;
            sound = 0x226;
            type = 4;
        } else if (mizar->voices & 0x1000) {
            mizar->voiceMuzzle = 4;
            sound = 0x227;
            type = 4;
        } else if (mizar->voices & 0x2000) {
            mizar->voiceMuzzle = 4;
            sound = 0x22B;
            type = 4;
        }
        if (sound != -1) {
            muzzle = &instance->muzzles[mizar->voiceMuzzle];
            amSndPlayXYZ(sound, muzzle->x, muzzle->y, muzzle->z, type, &mizar->voiceSound);
        }
    } else if (mizar->unk54 != 0) {
        amSndStopXYZ(mizar->voiceSound);
    } else {
        muzzle = &instance->muzzles[mizar->voiceMuzzle];
        amSndSetXYZ(mizar->voiceSound, muzzle->x, muzzle->y, muzzle->z);
    }
}

void mizarSetAnimMove(MizarObject *obj, Mizar *mizar, s32 animIndex, f32 frame) {
    if (obj->animIndex != animIndex) {
        objAnimSetMove(obj, animIndex, frame);
        gMizarMoveChanges++;
    }
}

// Advances the animation, records the events it passes and starts the move that follows it.
void mizarUpdateAnimation(MizarObject *obj, Mizar *mizar, s32 updateRate, f32 updateRateF) {
    f32 speed;
    f32 end;
    s32 animIndex;
    s32 next;

    mizar->events = 0;
    animIndex = obj->animIndex;
    speed = gMizarAnimSpeeds[animIndex];
    end = obj->frame + (speed * updateRateF);
    next = -1;
    switch (animIndex) {
        case 6:
            if (obj->frame <= 0.4f && end >= 0.4f) {
                if (mizar->unkF != 0) {
                    mizar->voices |= 0x40;
                } else {
                    mizar->voices |= 0x80;
                }
            }
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 7:
            if (end >= 1.0f) {
                next = 8;
                mizar->events |= 1;
            }
            break;
        case 12:
            if (obj->frame <= 0.45f && end >= 0.45f) {
                mizar->events |= 2;
            }
            if (end >= 1.0f) {
                next = 13;
            }
            break;
        case 14:
            if (obj->frame <= 0.2f && end >= 0.2f) {
                mizar->events |= 4;
            }
            if (obj->frame <= 0.36f && end >= 0.36f) {
                mizar->events |= 8;
            }
            if (end >= 1.0f) {
                next = 13;
            }
            break;
        case 15:
            if (obj->frame <= 0.8f && end >= 0.8f) {
                mizar->events |= 0x10;
                mizar->voices |= 0x10;
            }
            if (end >= 1.0f) {
                next = 16;
            }
            break;
        case 17:
            if (end >= 1.0f) {
                next = 13;
            }
            break;
        case 18:
            if (obj->frame <= 0.8f && end >= 0.8f) {
                mizar->events |= 0x20;
            }
            break;
        case 19:
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 20:
            if (end >= 1.0f) {
                next = 21;
            }
            break;
        case 22:
            if (obj->frame <= 0.4f && end >= 0.4f) {
                mizar->events |= 0x40;
            }
            if (end >= 1.0f) {
                next = 13;
                mizar->events |= 0x80;
            }
            break;
        case 23:
            if (obj->frame <= 0.78f && end >= 0.78f) {
                mizar->voices |= 0x20;
                mizar->events |= 0x100;
            }
            if (end >= 1.0f) {
                next = 24;
            }
            break;
        case 25:
            if (end >= 1.0f) {
                next = 13;
            }
            break;
        case 26:
            if (obj->frame <= 0.5f && end >= 0.5f) {
                mizar->events |= 0x200;
            }
            if (end >= 1.0f) {
                next = 27;
            }
            break;
        case 28:
            if (end >= 1.0f) {
                next = 13;
            }
            break;
        case 29:
        case 30:
        case 31:
            if (end >= 1.0f) {
                next = 13;
            }
            break;
        case 32:
            if (end >= 1.0f) {
                next = 2;
            }
            break;
        case 34:
            if (obj->frame <= 0.01f && end >= 0.01f) {
                mizar->events |= 0x400;
            }
            if (end >= 1.0f) {
                next = 35;
            }
            break;
        case 35:
            if (obj->frame <= 0.62f && end >= 0.62f) {
                mizar->voices |= 0x2000;
            }
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 37:
            if (obj->frame <= 0.425f && end >= 0.425f) {
                mizar->voices |= 0x200;
            } else if (obj->frame <= 0.49f && end >= 0.49f) {
                mizar->events |= 0x800;
            }
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 38:
            if (obj->frame <= 0.356f && end >= 0.356f) {
                mizar->voices |= 0x200;
            } else if (obj->frame <= 0.5f && end >= 0.5f) {
                mizar->events |= 0x1000;
            }
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 39:
            if (obj->frame <= 0.5f && end >= 0.5f) {
                mizar->events |= 0x40;
            } else if (obj->frame <= 0.72f && end >= 0.72f) {
                mizar->events |= 0xC0;
            }
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 40:
            if (obj->frame <= 0.8f && end >= 0.8f) {
                mizar->events |= 0x10;
                mizar->voices |= 0x10;
            }
            if (end >= 1.0f) {
                next = 41;
            }
            break;
        case 42:
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 43:
            if (obj->frame <= 0.8f && end >= 0.8f) {
                mizar->events |= 0x200;
            }
            if (end >= 1.0f) {
                next = 44;
            }
            break;
        case 45:
            if (end >= 1.0f) {
                mizar->events |= 0x8000;
            }
            break;
        case 47:
            if (obj->frame <= 0.9f && end >= 0.9f) {
                mizar->events |= 0x2000;
            }
            if (end >= 1.0f) {
                next = 48;
                mizar->events |= 0x8000;
            }
            break;
        case 49:
            if (obj->frame <= 0.42f && end >= 0.42f) {
                if (mizar->unkF != 0) {
                    mizar->voices |= 0x40;
                } else {
                    mizar->voices |= 0x80;
                }
            }
            if (end >= 1.0f) {
                next = 2;
            }
            break;
        case 50:
            if (obj->frame <= 0.9f && end >= 0.9f) {
                mizar->events |= 0x4000;
            }
            break;
    }
    objAnimDframe(obj, speed, updateRateF);
    if (next >= 0) {
        mizarSetAnimMove(obj, mizar, next, 0.0f);
    }
}

// Turns an angle towards a target by the shortest way.
s16 mizarStepAngleToTarget(s16 from, s16 to, s16 rate, s32 updateRate) {
    s32 up;
    s32 down;
    s32 result;

    rate *= updateRate;
    up = (to - from) & 0xFFFF;
    down = (from - to) & 0xFFFF;
    if (down >= up) {
        if (up < rate) {
            result = to;
        } else {
            result = from + rate;
        }
    } else if (down < rate) {
        result = to;
    } else {
        result = from - rate;
    }
    return result & 0xFFFF;
}

void mizarFireBallInit(MizarObject *obj, MizarFireBallEntry *entry) {
    MizarFireBall *ball;
    MizarHeaderShadow *shadow;

    ball = obj->fireBall;
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->velocity.x = entry->direction.x;
    obj->velocity.y = entry->direction.y;
    obj->velocity.z = entry->direction.z;
    ball->speed = entry->speed;
    ball->lifetime = entry->distance / entry->speed;
    ball->spin = entry->spin;
    obj->opacity = 55;
    ball->owner = entry->owner;
    shadow = obj->header->shadow;
    ball->radius = shadow->radius * obj->trans.scale;
    hitInitObjectHit(obj, 16, 1, 4, 0, 0, 0, shadow->radius, shadow->radius, -1.0f, 1.0f, 0x11);
}

void mizarFireBallControl(MizarObject *obj, s32 updateRate) {
    MizarFireBall *ball;
    MizarIntersect result;
    Vec3f target;
    f32 dx;
    f32 dy;
    f32 dz;
    s16 opacity;
    f32 age;
    u32 flags;
    f32 updateRateF;

    updateRateF = updateRate;
    ball = obj->fireBall;
    if (gMizarBeamDone != 0) {
        ball->fading = TRUE;
    }
    if (ball->state == 0) {
        if (obj->hit->unk6 <= 0) {
            if (gMizarFireBallExploding == 0) {
                gMizarFireBallExploding = 1;
                ball->state = 1;
                obj->frame = 0.0f;
            } else {
                ball->state = 2;
            }
            if (gMizarFireBallSounds[gMizarFireBallSound] == NULL) {
                amSndPlayXYZ(0x214, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4,
                             &gMizarFireBallSounds[gMizarFireBallSound]);
                gMizarFireBallSound ^= 1;
            }
        } else {
            dx = ball->speed * obj->velocity.x * updateRateF;
            dy = ball->speed * obj->velocity.y * updateRateF;
            dz = ball->speed * obj->velocity.z * updateRateF;
            target.x = obj->trans.x_position + dx;
            target.y = obj->trans.y_position + dy;
            target.z = obj->trans.z_position + dz;
            trackMakePolylist(1, &obj->trans.position, &target, &ball->radius, 0, 0, 0);
            if (trackGetIntersect(obj, &obj->trans.position, &target, ball->radius, 1, &result)) {
                obj->trans.x_position = 0.0f;
                obj->trans.y_position = 0.0f;
                obj->trans.z_position = 0.0f;
                objMoveXYZ(obj, target.x, target.y, target.z);
                if (gMizarFireBallExploding == 0) {
                    gMizarFireBallExploding = 1;
                    ball->state = 1;
                    obj->frame = 0.0f;
                } else {
                    ball->state = 2;
                }
                if (gMizarFireBallSounds[gMizarFireBallSound] == NULL) {
                    amSndPlayXYZ(0x214, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4,
                                 &gMizarFireBallSounds[gMizarFireBallSound]);
                    gMizarFireBallSound ^= 1;
                }
            } else {
                objMoveXYZ(obj, dx, dy, dz);
                ball->time += updateRateF;
                if (ball->time >= ball->lifetime) {
                    age = 1.0f;
                } else {
                    age = ball->time / ball->lifetime;
                }
                if (ball->fading) {
                    ball->speed *= Powerf(0.93f, updateRate);
                    opacity = obj->opacity - (updateRate * 4);
                    if (opacity <= 0) {
                        obj->opacity = 0;
                        ball->state = 2;
                    } else {
                        obj->opacity = opacity;
                    }
                    obj->trans.scale = (5.0f * age) + 1.0f;
                } else {
                    obj->trans.rotation.z += ball->spin * updateRate;
                    obj->trans.scale = (5.0f * age) + 1.0f;
                    obj->opacity = (s32) (200.0f * age) + 55;
                    if (age == 1.0f) {
                        ball->state = 2;
                    }
                }
                flags = 9;
                texAnimateSprite(obj->header->parts[0], &flags, 0x14, &obj->frame, updateRate);
            }
        }
    }
    if (ball->state == 1) {
        obj->modelIndex = 1;
        obj->trans.rotation.z = 0;
        obj->opacity = 100;
        flags = 1;
        if (texAnimateSprite(obj->header->parts[1], &flags, 0xA, &obj->frame, updateRate)) {
            ball->state = 2;
            gMizarFireBallExploding = 0;
        }
    } else if (ball->state == 2) {
        objFreeObject(obj);
    }
}

void mizarFireBallDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    Sprite *sprite;
    f32 scale;

    sprite = obj->header->parts[obj->modelIndex];
    if (obj->modelIndex == 0) {
        sprSetIA2ColOverride(255, 255, 255, 0, 255, 40);
        scale = obj->trans.scale;
    } else {
        sprSetIA2ColOverride(255, 255, 255, 150, 255, 150);
        scale = obj->trans.scale * 0.7f;
    }
    camDoSpriteDirect(dList, mtx, vtx, sprite, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 0, scale,
                      obj->frame, 0xC, obj->opacity);
    sprClearIA2ColOverride();
}

void mizarEyeBeamInit(MizarObject *obj, MizarEyeBeamEntry *entry) {
    MizarEyeBeam *beam;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;

    beam = obj->eyeBeam;
    beam->owner = entry->owner;
    dx = entry->targetX - obj->trans.x_position;
    dy = entry->targetY - obj->trans.y_position;
    dz = entry->targetZ - obj->trans.z_position;
    length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    dx /= length;
    dy /= length;
    dz /= length;
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->velocity.x = entry->speed * dx;
    obj->velocity.y = entry->speed * dy;
    obj->velocity.z = entry->speed * dz;
    hitInitObjectHit(obj, 256, 1, 4, 0, 0, 0, 10.0f, 10.0f, -1.0f, 1.0f, 0x11);
}

void mizarEyeBeamControl(MizarObject *obj, s32 updateRate) {
    MizarEyeBeam *beam;
    MizarObject *burst;
    SparkParams spark;
    MizarImpactEntry entry;
    s32 i;
    MizarIntersect result;
    Vec3f last;
    s16 yaw;
    f32 updateRateF;
    u32 flags;
    UNUSED s32 pad[1];

    beam = obj->eyeBeam;
    if (beam->exploding == 0) {
        if (obj->hit->unk6 <= 0) {
            beam->hit = 2;
        }
        if (beam->hit == 0) {
            last.x = obj->trans.x_position;
            last.y = obj->trans.y_position;
            last.z = obj->trans.z_position;
            updateRateF = updateRate;
            objMoveXYZ(obj, obj->velocity.x * updateRateF, obj->velocity.y * updateRateF, obj->velocity.z * updateRateF);
            beam->hit = trackNearestIntersection(obj, &last, &obj->trans.position, &result, 0, 0);
            if (beam->hit != 0) {
                objMoveXYZ(obj, result.normal.x - obj->trans.x_position, result.normal.y - obj->trans.y_position,
                           result.normal.z - obj->trans.z_position);
            }
            obj->triggers = 1;
            partUpdateTriggers(obj, updateRate);
        } else {
            spark.position.x = obj->trans.x_position;
            spark.position.y = obj->trans.y_position;
            spark.position.z = obj->trans.z_position;
            spark.textureId = 20;
            spark.duration = 20;
            spark.opacity = 190;
            spark.startColour = 0xFFFFFFFF;
            spark.endColour = 0x8C0EF4FF;
            spark.rotation.y = 0x2000;
            yaw = obj->trans.rotation.x - 0x4000;
            for (i = 0; i < 8; i++) {
                spark.rotation.x = yaw;
                spark.speed = mathRnd(10, 50) * 0.1f;
                spark.length = mathRnd(10, 50) * 0.1f;
                sparkAdd(&spark);
                yaw += 0x2000;
            }
            if (beam->hit == 1) {
                entry.objectID = 0x327;
                entry.x = obj->trans.x_position;
                entry.y = obj->trans.y_position;
                entry.z = obj->trans.z_position;
                entry.damage = 0;
                entry.lifetime = 1.5f;
                entry.fadeStart = 2.0f;
                burst = objSetupObject(&entry, 1);
                if (burst != NULL) {
                    burst->entry = NULL;
                }
            }
            amSndPlayXYZ(0x1D2, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
            camlightDelete(obj->camLights[0]);
            beam->hit = 0;
            beam->exploding = 1;
        }
    } else if (beam->hit == 0) {
        obj->trans.rotation.z = 0;
        obj->trans.scale = 1.0f;
        flags = 1;
        if (texAnimateSprite(obj->header->parts[1], &flags, 0xA, &obj->frame, updateRate)) {
            beam->hit = 1;
        }
    } else {
        objFreeObject(obj);
    }
}

void mizarEyeBeamDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    TextureSprite *sprite;
    MizarEyeBeam *beam;
    u8 primR;
    u8 primG;
    u8 primB;
    u8 envR;
    u8 envG;
    u8 envB;

    beam = obj->eyeBeam;
    if (beam->exploding == 0) {
        objDrawTracer(dList, vtx, (TextureHeader *) obj->models[obj->modelIndex], gMizarEyeBeamTriangles,
                      &obj->trans.position, (Vec3f *) obj->hit->pad18, 8.0f, 0xFFFFFFFF, 0x8C0EF4FF, 0x200);
        sprite = obj->header->parts[0];
        sprSetIA2ColOverride(sprite->primR, sprite->primG, sprite->primB, sprite->envR, sprite->envG, sprite->envB);
        camDoSpriteDirect(dList, mtx, vtx, (Sprite *) sprite, obj->trans.x_position, obj->trans.y_position,
                          obj->trans.z_position, 0, 2.0f, 0.0f, 0xC, 255);
        sprClearIA2ColOverride();
    } else {
        sprite = obj->header->parts[0];
        primR = sprite->primR;
        primG = sprite->primG;
        primB = sprite->primB;
        envR = sprite->envR;
        envG = sprite->envG;
        envB = sprite->envB;
        sprite = obj->header->parts[1];
        sprSetIA2ColOverride(primR, primG, primB, envR, envG, envB);
        camDoSpriteDirect(dList, mtx, vtx, (Sprite *) sprite, obj->trans.x_position, obj->trans.y_position,
                          obj->trans.z_position, 0, 2.0f, obj->frame, 0xC, 100);
        sprClearIA2ColOverride();
    }
}

void mizarElectroInit(MizarObject *obj, MizarElectroEntry *entry) {
    MizarElectro *electro;
    Vertex *vertex;
    Triangle *tri;
    s32 i;
    s32 j;
    s32 v;
    s32 lastV;
    s32 index;

    electro = obj->electro;
    electro->pos = entry->pos;
    electro->owner = entry->owner;
    for (i = 0; i < 2; i++) {
        vertex = electro->vertices[i];
        for (j = 0; j < ELECTRO_NUM_VERTICES; j++) {
            vertex->x = 0;
            vertex->y = 0;
            vertex->z = 0;
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = 255;
            vertex++;
        }
    }
    tri = electro->triangles;
    lastV = 0;
    index = 0;
    for (j = 1; j <= ELECTRO_NUM_SEGMENTS; j++) {
        v = (((j * 64) / ELECTRO_NUM_SEGMENTS) - 1) << 5;
        tri->flags = BACKFACE_DRAW;
        tri->vi0 = index;
        tri->vi1 = index + 1;
        tri->vi2 = index + 2;
        tri->uv0.u = 0x1E0;
        tri->uv0.v = lastV;
        tri->uv1.u = 0;
        tri->uv1.v = lastV;
        tri->uv2.u = 0x1E0;
        tri->uv2.v = v;
        tri++;
        tri->flags = BACKFACE_DRAW;
        tri->vi0 = index + 1;
        tri->vi1 = index + 3;
        tri->vi2 = index + 2;
        tri->uv0.u = 0;
        tri->uv0.v = lastV;
        tri->uv1.u = 0;
        tri->uv1.v = v;
        tri->uv2.u = 0x1E0;
        tri->uv2.v = v;
        tri++;
        lastV = v;
        index += 2;
    }
    for (j = 0; j < ELECTRO_NUM_STRANDS; j++) {
        electro->angle[j] = entry->angle[j];
        electro->spin[j] = entry->spin[j];
        electro->twist[j] = entry->twist[j];
    }
    electro->growTime = entry->growTime;
    electro->fadeTime = entry->fadeTime;
    electro->totalTime = entry->totalTime;
    hitInitObjectHit(obj, 256, 1, 4, 0, 0, 0, 5.0f, 5.0f, -1.0f, 1.0f, 0x11);
}

void mizarElectroControl(MizarObject *obj, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    MizarElectro *electro;
    ObjectHit *hit;
    SparkParams spark;
    Vec3f tip;
    f32 centres[ELECTRO_NUM_POINTS * 2];
    f32 progress;
    f32 radius;
    f32 width;
    f32 length;
    f32 cx;
    f32 cy;
    LightSource *light;
    Vec3f point;
    Triangle *tri;
    Vertex *ribbon0;
    Vertex *ribbon1;
    s32 i;
    s32 j;
    s32 k;
    s32 count;
    s32 angle;
    s32 scroll;
    f32 scale;
    s16 wave;
    s16 yaw;
    s16 z;
    s16 step;

    electro = obj->electro;
    obj->trans.x_position = electro->pos->x;
    obj->trans.y_position = electro->pos->y;
    obj->trans.z_position = electro->pos->z;
    electro->buffer ^= 1;
    hit = obj->hit;
    if (hit->unk6 <= 0) {
        hit->unk6 = 256;
        dx = electro->target.x - obj->trans.x_position;
        dy = electro->target.y - obj->trans.y_position;
        dz = electro->target.z - obj->trans.z_position;
    } else {
        dx = gMizarSweepPos.x - obj->trans.x_position;
        dy = gMizarSweepPos.y - obj->trans.y_position;
        dz = gMizarSweepPos.z - obj->trans.z_position;
    }
    obj->trans.rotation.x = Arctanf(dx, dz) + 0x8000;
    obj->trans.rotation.y = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
    if (electro->progress == 0.0f) {
        spark.position.x = obj->trans.x_position;
        spark.position.y = obj->trans.y_position;
        spark.position.z = obj->trans.z_position;
        spark.textureId = 20;
        spark.duration = 20;
        spark.opacity = 190;
        spark.startColour = 0xFFFFFFFF;
        spark.endColour = 0x00FF64FF;
        spark.rotation.y = obj->trans.rotation.y;
        yaw = obj->trans.rotation.x - 0x4000;
        for (i = 0; i < 6; i++) {
            spark.rotation.x = yaw;
            spark.speed = mathRnd(80, 100) * 0.1f;
            spark.length = mathRnd(80, 100) * 0.1f;
            sparkAdd(&spark);
            yaw += 0x1554;
        }
    }
    electro->time += updateRate / MIZAR_FPS;
    if (electro->time < electro->growTime) {
        electro->progress = electro->time / electro->growTime;
    } else if (electro->time >= electro->growTime && electro->time <= electro->fadeTime) {
        electro->progress = 1.0f;
    } else if (electro->time > electro->fadeTime) {
        electro->progress = 1.0f - ((electro->time - electro->fadeTime) / (electro->totalTime - electro->fadeTime));
    }
    if (electro->progress > 1.0f) {
        electro->progress = 1.0f;
    } else if (electro->progress < 0.0f) {
        electro->progress = 0.0f;
    }
    length = sqrtf((dx * dx) + (dy * dy) + (dz * dz)) * electro->progress;
    progress = electro->progress;
    step = -(length / ELECTRO_NUM_SEGMENTS);
    count = 0;
    for (j = 0; j < ELECTRO_NUM_STRANDS; j++) {
        angle = electro->angle[j];
        electro->angle[j] += updateRate * electro->spin[j];
        ribbon0 = &electro->vertices[electro->buffer][j * ELECTRO_STRAND_VERTICES];
        ribbon1 = ribbon0 + ELECTRO_RIBBON_VERTICES;
        wave = 0;
        z = 0;
        k = 0;
        for (i = 0; i < ELECTRO_NUM_POINTS; i++) {
            radius = Sinf(wave) * 20.0f * progress;
            wave += 0x1000;
            point.f[0] = Sinf(angle) * radius;
            point.f[1] = Cosf(angle) * radius;
            point.f[2] = 0.0f;
            if (j == 0) {
                centres[count++] = point.f[0];
                centres[count++] = point.f[1];
                point.f[0] = 0.0f;
                point.f[1] = 0.0f;
            }
            cx = centres[k++];
            cy = centres[k++];
            scale = gMizarElectroWidths[i] * progress;
            width = 18.0f * scale;
            ribbon0->x = point.f[0] - width + cx;
            ribbon0->y = point.f[1] + cy;
            ribbon0->z = z;
            ribbon0++;
            ribbon0->x = point.f[0] + width + cx;
            ribbon0->y = point.f[1] + cy;
            ribbon0->z = z;
            ribbon0++;
            ribbon1->x = point.f[0] + cx;
            ribbon1->y = point.f[1] - width + cy;
            ribbon1->z = z;
            ribbon1++;
            ribbon1->x = point.f[0] + cx;
            ribbon1->y = point.f[1] + width + cy;
            ribbon1->z = z;
            ribbon1++;
            if (i == ELECTRO_NUM_SEGMENTS) {
                electro->tip.x = point.f[0] + cx;
                electro->tip.y = point.f[1] + cy;
                electro->tip.z = z;
            }
            angle += electro->twist[j];
            z += step;
        }
    }
    scroll = updateRate << 5;
    tri = electro->triangles;
    for (i = 0; i < ELECTRO_NUM_TRIANGLES; i++) {
        tri->uv0.v -= scroll;
        tri->uv1.v -= scroll;
        tri->uv2.v -= scroll;
        tri++;
        if (tri->uv0.v < -0x800) {
            tri->uv0.v += 0x1000;
            tri->uv1.v += 0x1000;
            tri->uv2.v += 0x1000;
        }
    }
    if (obj->lights != NULL) {
        light = obj->lights[1];
        light->home.x = 0.0f;
        light->home.y = 0.0f;
        light->home.z = -length;
        gMizarElectroColour.r = light->red;
        gMizarElectroColour.g = light->green;
        gMizarElectroColour.b = light->blue;
    }
    dx = gMizarSweepPos.x - obj->trans.x_position;
    dy = gMizarSweepPos.y - obj->trans.y_position;
    dz = gMizarSweepPos.z - obj->trans.z_position;
    electro->target.x = obj->trans.x_position + (dx * electro->progress);
    electro->target.y = obj->trans.y_position + (dy * electro->progress);
    electro->target.z = obj->trans.z_position + (dz * electro->progress);
    if (electro->progress == 1.0f) {
        dx = obj->trans.x_position;
        dy = obj->trans.y_position;
        dz = obj->trans.z_position;
        tip.x = electro->tip.x;
        tip.y = electro->tip.y;
        tip.z = electro->tip.z;
        mathOneFloatRPY(&obj->trans.rotation, &tip);
        obj->trans.x_position += tip.x;
        obj->trans.y_position += tip.y;
        obj->trans.z_position += tip.z;
        obj->triggers = 1;
        partUpdateTriggers(obj, updateRate);
        obj->trans.x_position = dx;
        obj->trans.y_position = dy;
        obj->trans.z_position = dz;
    }
    obj->radius = length;
    if (electro->time >= electro->totalTime) {
        objFreeObject(obj);
    }
}

void mizarElectroDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    MizarElectro *electro;
    Sprite *sprite;
    Vertex *vertices;
    Triangle *triangles;
    s32 i;
    s32 numVertices;

    electro = obj->electro;
    if (electro->progress != 0) {
        obj->trans.scale = electro->progress;
        camPushModelMtx(dList, mtx, &obj->trans, 1.0f, 0.0f);
        texDPTextureX(dList, obj->header->parts[1], 0x16, 0);
        gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(gMizarElectroVertices), 7, 0);
        gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gMizarElectroTriangles.triangles), 6, TRIN_ENABLE_TEXTURE);
        gDPPipeSync((*dList)++);
        camPopModelMtx(dList);
        obj->trans.scale = 1.0f;
        camPushModelMtx(dList, mtx, &obj->trans, 1.0f, 0.0f);
        vertices = electro->vertices[electro->buffer];
        triangles = electro->triangles;
        texDPTextureX(dList, obj->header->parts[0], 0x206, 0);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 190);
        numVertices = ELECTRO_RIBBON_VERTICES;
        for (i = 0; i < ELECTRO_NUM_STRANDS; i++) {
            gDPSetEnvColorRGBA((*dList)++, gMizarElectroColours[i]);
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), ELECTRO_NUM_TRIANGLES, TRIN_ENABLE_TEXTURE);
            gDPPipeSync((*dList)++);
            vertices += numVertices;
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(vertices), numVertices, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(triangles), ELECTRO_NUM_TRIANGLES, TRIN_ENABLE_TEXTURE);
            gDPPipeSync((*dList)++);
            vertices += numVertices;
        }
        sprite = obj->header->parts[2];
        sprSetIA2ColOverride(255, 255, 255, gMizarElectroColour.r, gMizarElectroColour.g, gMizarElectroColour.b);
        camDoSpriteDirect(dList, mtx, vtx, sprite, electro->tip.x, electro->tip.y, electro->tip.z, 0,
                          electro->progress * 3.0f, 0.0f, 0xC, 255);
        sprClearIA2ColOverride();
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        camPopModelMtx(dList);
        texDPInit(dList);
    }
}

void mizarDeathInit(MizarObject *obj, MizarDeathEntry *entry) {
    MizarDeath *death;
    Vertex *vertex;
    Triangle *tri;
    s32 i;
    s32 j;
    s32 v;
    s32 lastV;
    s32 index;

    death = obj->death;
    death->limb = entry->limb;
    death->owner = entry->owner;
    for (i = 0; i < 2; i++) {
        vertex = death->vertices[i];
        for (j = 0; j < ELECTRO_NUM_VERTICES; j++) {
            vertex->x = 0;
            vertex->y = 0;
            vertex->z = 0;
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = 255;
            vertex++;
        }
    }
    tri = death->triangles;
    lastV = 0;
    index = 0;
    for (j = 1; j <= ELECTRO_NUM_SEGMENTS; j++) {
        v = (((j * 64) / ELECTRO_NUM_SEGMENTS) - 1) << 5;
        tri->flags = BACKFACE_DRAW;
        tri->vi0 = index;
        tri->vi1 = index + 1;
        tri->vi2 = index + 2;
        tri->uv0.u = 0x1E0;
        tri->uv0.v = lastV;
        tri->uv1.u = 0;
        tri->uv1.v = lastV;
        tri->uv2.u = 0x1E0;
        tri->uv2.v = v;
        tri++;
        tri->flags = BACKFACE_DRAW;
        tri->vi0 = index + 1;
        tri->vi1 = index + 3;
        tri->vi2 = index + 2;
        tri->uv0.u = 0;
        tri->uv0.v = lastV;
        tri->uv1.u = 0;
        tri->uv1.v = v;
        tri->uv2.u = 0x1E0;
        tri->uv2.v = v;
        tri++;
        lastV = v;
        index += 2;
    }
    for (j = 0; j < ELECTRO_NUM_STRANDS; j++) {
        death->angle[j] = entry->angle[j];
        death->spin[j] = entry->spin[j];
        death->twist[j] = entry->twist[j];
    }
}

void mizarDeathControl(MizarObject *obj, s32 updateRate) {
    Vertex *vtx1;
    Vertex *vtx2;
    Triangle *tri;
    MizarDeath *death;
    MizarModelInstance *instance;
    f32 *target;
    Vec3f *sphere;
    s32 numPoints;
    f32 points[ELECTRO_NUM_POINTS * 2];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 radius;
    f32 width;
    f32 scale;
    Vec3f offset;
    MizarLimb *limb;
    s32 k;
    s16 z;
    s32 scroll;
    f32 size;
    f32 centreX;
    f32 centreY;
    s32 i;
    s32 j;
    s32 angle;
    s16 wave;
    s16 step;

    death = obj->death;
    instance = death->owner->models[0];
    limb = &gMizarLimbs[death->limb];
    target = &gMizarJointPos[gMizarLimbs[4].joint * 3];
    sphere = &instance->spheres[mathRnd(limb->firstSphere, limb->lastSphere)];
    obj->trans.x_position = sphere->x;
    obj->trans.y_position = sphere->y;
    obj->trans.z_position = sphere->z;
    death->target.x = target[0];
    death->target.y = target[1];
    death->target.z = target[2];
    death->buffer ^= 1;
    dx = death->target.x - obj->trans.x_position;
    dy = death->target.y - obj->trans.y_position;
    dz = death->target.z - obj->trans.z_position;
    obj->trans.rotation.x = Arctanf(dx, dz) + 0x8000;
    obj->trans.rotation.y = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
    death->visible = TRUE;
    distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    step = -(distance / ELECTRO_NUM_SEGMENTS);
    scale = 1.0f;
    numPoints = 0;
    for (i = 0; i < ELECTRO_NUM_STRANDS; i++) {
        angle = death->angle[i];
        death->angle[i] += updateRate * death->spin[i];
        vtx1 = &death->vertices[death->buffer][i * ELECTRO_STRAND_VERTICES];
        vtx2 = vtx1 + ELECTRO_RIBBON_VERTICES;
        wave = 0;
        z = 0;
        j = 0;
        for (k = 0; &gMizarElectroWidths[k] < &gMizarElectroWidths[ELECTRO_NUM_POINTS]; k++) {
            radius = Sinf(wave) * 70.0f * scale;
            wave += 0x1000;
            offset.f[0] = Sinf(angle) * radius;
            offset.f[1] = Cosf(angle) * radius;
            offset.f[2] = 0.0f;
            if (i == 0) {
                points[numPoints++] = offset.f[0];
                points[numPoints++] = offset.f[1];
                offset.f[0] = 0.0f;
                offset.f[1] = 0.0f;
            }
            size = gMizarElectroWidths[k] * scale;
            centreX = points[j++];
            centreY = points[j++];
            width = 18.0f * size;
            vtx1->x = offset.f[0] - width + centreX;
            vtx1->y = offset.f[1] + centreY;
            vtx1->z = z;
            vtx1++;
            vtx1->x = offset.f[0] + width + centreX;
            vtx1->y = offset.f[1] + centreY;
            vtx1->z = z;
            vtx1++;
            vtx2->x = offset.f[0] + centreX;
            vtx2->y = offset.f[1] - width + centreY;
            vtx2->z = z;
            vtx2++;
            vtx2->x = offset.f[0] + centreX;
            vtx2->y = offset.f[1] + width + centreY;
            vtx2->z = z;
            vtx2++;
            angle += death->twist[i];
            z += step;
        }
    }
    tri = death->triangles;
    scroll = updateRate << 5;
    for (i = 0; i < ELECTRO_NUM_TRIANGLES; i++) {
        tri->uv0.v -= scroll;
        tri->uv1.v -= scroll;
        tri->uv2.v -= scroll;
        tri++;
        if (tri->uv0.v < -0x800) {
            tri->uv0.v += 0x1000;
            tri->uv1.v += 0x1000;
            tri->uv2.v += 0x1000;
        }
    }
    obj->radius = distance;
}

void mizarDeathDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    MizarDeath *death;
    Triangle *triangles;
    Vertex *vertices;
    s32 i;
    s32 numVertices;

    death = obj->death;
    if (death->visible) {
        obj->trans.scale = 1.0f;
        camPushModelMtx(dList, mtx, &obj->trans, 1.0f, 0.0f);
        vertices = death->vertices[death->buffer];
        texDPTextureX(dList, obj->header->parts[0], 0x206, 0);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 190);
        triangles = death->triangles;
        numVertices = ELECTRO_RIBBON_VERTICES;
        for (i = 0; i < ELECTRO_NUM_STRANDS; i++) {
            gDPSetEnvColorRGBA((*dList)++, gMizarElectroColours[i]);
            gSPVertexJFG((*dList)++, OS_PHYSICAL_TO_K0(vertices), numVertices, 0);
            gSPPolygon((*dList)++, OS_PHYSICAL_TO_K0(triangles), ELECTRO_NUM_TRIANGLES, TRIN_ENABLE_TEXTURE);
            gDPPipeSync((*dList)++);
            vertices += numVertices;
            gSPVertexJFG((*dList)++, OS_PHYSICAL_TO_K0(vertices), numVertices, 0);
            gSPPolygon((*dList)++, OS_PHYSICAL_TO_K0(triangles), ELECTRO_NUM_TRIANGLES, TRIN_ENABLE_TEXTURE);
            gDPPipeSync((*dList)++);
            vertices += numVertices;
        }
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        camPopModelMtx(dList);
        texDPInit(dList);
    }
}

void mizarImpactInit(MizarObject *obj, MizarImpactEntry *entry) {
    MizarImpact *impact;

    impact = obj->impact;
    impact->scale = 0.1f;
    impact->damage = entry->damage;
    impact->fadeStart = entry->fadeStart;
    impact->lifetime = entry->lifetime;
    impact->speed = 0.02f;
}

void mizarImpactControl(MizarObject *obj, s32 updateRate) {
    MizarObject *player;
    MizarPlayer *playerData;
    MizarModelInstance *instance;
    MizarImpact *impact;
    f32 rate;
    f32 reach;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 fade;
    f32 speed;
    s32 damage;

    impact = obj->impact;
    instance = obj->header->parts[0];
    rate = updateRate;
    impact->timer += rate / MIZAR_FPS;
    if (impact->timer > impact->fadeStart) {
        fade = 1.0f - ((impact->timer - impact->fadeStart) / (impact->lifetime - impact->fadeStart));
    } else {
        fade = 1.0f;
    }
    speed = impact->speed * fade;
    obj->opacity = (s32) (255.0f * fade);
    impact->scale += speed * rate;
    obj->trans.rotation.x += (s16) (512.0f * rate * fade);
    if (fade == 1.0f) {
        obj->triggers = 1;
        partUpdateTriggers(obj, updateRate);
    }
    if (impact->timer >= impact->lifetime) {
        objFreeObject(obj);
    }
    if (impact->damage != 0) {
        damage = impact->damage * fade;
        player = objGetPlayerNo(0);
        playerData = player->player;
        if (playerData->unk5C8 == 0) {
            dx = player->trans.x_position - obj->trans.x_position;
            dy = player->trans.y_position - obj->trans.y_position;
            dz = player->trans.z_position - obj->trans.z_position;
            distance = sqrtf((dx * dx) + (dz * dz));
            reach = instance->radius * impact->scale;
            distance -= reach;
            if (distance > -30.0f && distance < 30.0f && dy < instance->height) {
                player->hit->unk6 -= damage;
                impact->damage = 0;
            }
        }
    }
    obj->radius = instance->radius * impact->scale;
    if (impact->sound == NULL) {
        amSndPlayXYZ(0x1E6, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 1, &impact->sound);
    } else {
        amSndSetXYZ(impact->sound, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
        amSndSetVolXYZ(impact->sound, (s32) (127.0f * fade));
    }
}

void mizarImpactDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    MizarModelInstance *instance;
    MizarModel *model;
    MizarImpact *impact;
    Matrix rotation;
    MatrixStorage matrix;

    instance = obj->header->parts[0];
    impact = obj->impact;
    model = instance->model;
    matrixID(&matrix);
    matrix.values[0][0] = impact->scale;
    matrix.values[2][2] = impact->scale;
    matrix_RPY_XYZ(&obj->trans, rotation);
    mathMtxCatF(matrix.values, rotation, matrix.values);
    gDPSetPrimColor((*dList)++, 0, 0, 250, 60, 10, obj->opacity);
    camPushFloatModelMtx(dList, mtx, matrix.values);
    fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_PHYSICAL_TO_K0(instance->matrices[instance->matrixSet]), 0, 24),
               (u32) OS_PHYSICAL_TO_K0(instance->vertices));
    gSPDisplayList((*dList)++, OS_PHYSICAL_TO_K0(model->translucentDList));
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8), 0);
    camRestoreModelMtx(dList);
    texDPInit(dList);
    instance->unkA = 0;
}

void rockstormInit(MizarObject *obj, MizarRockEntry *entry) {
    MizarRock *rock;
    MizarHeaderShadow *shadow;
    f32 *point;
    Vec3f *source;
    Vec3f offset;
    s32 i;
    Vec3s angle;

    rock = obj->rock;
    rock->type = entry->type;
    rock->waypoint = 0;
    angle.x = 0;
    angle.y = 0x3000;
    angle.z = mathRnd(-0x7FBC, 0x7FBC);
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = -1000.0f;
    mathOneFloatYPR(&angle, &offset);
    obj->trans.x_position += offset.x;
    obj->trans.y_position += offset.y;
    obj->trans.z_position += offset.z;
    point = rock->path;
    source = (Vec3f *) gMizarRockPos;
    for (i = 0; i < gMizarNumRockPos; i++) {
        point[0] = source->x;
        point[1] = source->y;
        point[2] = source->z;
        point += 3;
        source++;
    }
    if (gMizarNumRockPos > 0) {
        angle.x = 0;
        angle.y = 0x4000;
        angle.z = mathRnd(-0x3000, 0x3000);
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = mathRnd(-400, -200);
        mathOneFloatYPR(&angle, &offset);
        point = &rock->path[(gMizarNumRockPos - 1) * 3];
        point[0] += offset.x;
        point[1] += offset.y;
        point[2] += offset.z;
    }
    rock->speed = MIZAR_STEP(mathRnd(100, 200) / 10.0f);
    rock->direction.x = -offset.x;
    rock->direction.y = -offset.y;
    rock->direction.z = -offset.z;
    rock->spin = (s32) (rock->speed * 100.0f);
    if (obj->lights != NULL && obj->lights[0] != NULL) {
        rock->colour = &obj->lights[0]->colourCycle;
        rock->red = rock->colour->unk8;
        rock->green = rock->colour->unk9;
        rock->blue = rock->colour->unkA;
    } else {
        rock->colour = NULL;
        rock->red = 155;
        rock->green = 155;
        rock->blue = 155;
    }
    obj->trans.scale = mathRnd(30, 100) / 100.0f;
    shadow = obj->header->shadow;
    rock->radius = shadow->radius * obj->trans.scale;
    hitInitObjectHit(obj, 0x100, 1, 5, 0, 0, 0, shadow->radius, shadow->radius, -1.0f, 1.0f, 16);
    if (rock->type == 2 || rock->type == 1) {
        obj->hit->unk2F = 0;
    } else {
        obj->hit->unk2F = 100;
    }
    gMizarRockCount++;
}

void rockstormControl(MizarObject *obj, s32 updateRate) {
    MizarRock *rock;
    MizarObject *player;
    MizarObject *spawned;
    f32 *point;
    s32 i;
    MizarIntersect result;
    SparkParams spark;
    MizarShardEntry shardEntry;
    MizarScorchEntry scorchEntry;
    Vec3f start;
    Vec3f end;
    f32 targetX;
    f32 targetY;
    f32 targetZ;
    f32 rate;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 lag;
    f32 pitch;
    s32 sparkYaw[2];
    s32 sparkPitch[2];
    s32 yawMax;
    s32 yawMin;
    s32 pitchMax;
    s32 pitchMin;
    s16 angle;
    s32 flags;
    UNUSED s32 pad;

    rock = obj->rock;
    rate = updateRate;
    if (rock->state == ROCKSTATE_FLYING && obj->hit->unk6 <= 0) {
        rock->state = ROCKSTATE_DESTROYED;
    }
    if (gMizarRockSound == NULL) {
        amSndPlayXYZ(0x1C5, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 1, &gMizarRockSound);
        gMizarRockSoundObj = obj;
    }
    if (rock->colour != NULL) {
        lag = rock->colour->unkB / 255.0f;
        rock->red = rock->colour->unk8 * lag;
        rock->green = rock->colour->unk9 * lag;
        rock->blue = rock->colour->unkA * lag;
    }
    if (rock->state != ROCKSTATE_FLYING) {
        switch (rock->state) {
            case ROCKSTATE_HIT_PLAYER:
                flags = ROCK_SOUND_HIT | ROCK_SPARKS;
                sparkYaw[0] = -0x8000;
                sparkYaw[1] = 0x7FFF;
                sparkPitch[0] = -0x3000;
                sparkPitch[1] = 0x3000;
                break;
            case ROCKSTATE_DESTROYED:
                flags = ROCK_SOUND_DESTROYED | ROCK_SHARDS | ROCK_SPARKS;
                sparkYaw[0] = -0x8000;
                sparkYaw[1] = 0x7FFF;
                sparkPitch[0] = -0x3000;
                sparkPitch[1] = 0x3000;
                angle = Arctanf(obj->velocity.x, obj->velocity.z) + 0x8000;
                yawMin = angle - 0x1000;
                yawMax = angle + 0x1000;
                angle = Arctanf(obj->velocity.y, sqrtf((obj->velocity.x * obj->velocity.x) + (obj->velocity.z * obj->velocity.z)));
                pitchMin = angle - 0x1000;
                pitchMax = angle + 0x1000;
                break;
            case ROCKSTATE_HIT_TRACK:
                flags = ROCK_SOUND_HIT | ROCK_SHARDS | ROCK_SPARKS;
                if (rock->waypoint == -1 || rock->waypoint == gMizarNumRockPos) {
                    flags = ROCK_SOUND_HIT | ROCK_SHAKE | ROCK_SHARDS | ROCK_SPARKS;
                }
                if (rock->normal.y >= 0.866f) {
                    flags |= ROCK_SCORCH;
                }
                angle = Arctanf(rock->normal.x, rock->normal.z) + 0x8000;
                sparkYaw[0] = angle - 0x1000;
                sparkYaw[1] = angle + 0x1000;
                yawMin = angle - 0x1000;
                yawMax = angle + 0x1000;
                angle = Arctanf(rock->normal.y, sqrtf((rock->normal.z * rock->normal.z) + (rock->normal.x * rock->normal.x)));
                sparkPitch[0] = angle - 0x1000;
                sparkPitch[1] = angle + 0x1000;
                pitchMin = angle - 0x1000;
                pitchMax = angle + 0x1000;
                break;
            default:
                flags = 0;
                break;
        }
        if (flags & ROCK_SPARKS) {
            spark.position.x = obj->trans.x_position;
            spark.position.y = obj->trans.y_position;
            spark.position.z = obj->trans.z_position;
            spark.textureId = 20;
            spark.duration = 10;
            spark.opacity = 255;
            if (rock->type == 0) {
                spark.startColour = 0xFFFF80FF;
                spark.endColour = 0x0000FFFF;
            } else if (rock->type == 1) {
                spark.startColour = 0xFFFF80FF;
                spark.endColour = 0xFF0000FF;
            } else if (rock->type == 2) {
                spark.startColour = 0xFFFF80FF;
                spark.endColour = 0x00FF00FF;
            }
            for (i = 0; i < 6; i++) {
                spark.rotation.x = mathRnd(sparkYaw[0], sparkYaw[1]);
                spark.rotation.y = mathRnd(sparkPitch[0], sparkPitch[1]);
                spark.speed = rock->speed;
                spark.length = mathRnd(25, 50) * 0.1f;
                sparkAdd(&spark);
            }
        }
        if (flags & ROCK_SHARDS) {
            shardEntry.objectID = 0x2EE;
            shardEntry.unkE = MIZAR_EFFECT_LIFETIME;
            shardEntry.unk18 = 0.15f;
            shardEntry.unk1C = 100;
            shardEntry.unk20 = 0;
            for (i = 0; i < 4; i++) {
                shardEntry.x = mathRnd(-15, 15) + (s16) obj->trans.x_position;
                shardEntry.y = mathRnd(-15, 15) + (s16) obj->trans.y_position;
                shardEntry.z = mathRnd(-15, 15) + (s16) obj->trans.z_position;
                shardEntry.yaw = mathRnd(yawMin, yawMax);
                shardEntry.pitch = mathRnd(pitchMin, pitchMax);
                shardEntry.speed = rock->speed;
                shardEntry.scale = obj->trans.scale * 0.75f;
                spawned = objSetupObject(&shardEntry, 1);
                if (spawned != NULL) {
                    spawned->entry = NULL;
                }
            }
        }
        if (flags & ROCK_SCORCH) {
            scorchEntry.objectID = 0x1CF;
            scorchEntry.x = obj->trans.x_position;
            scorchEntry.y = obj->trans.y_position;
            scorchEntry.z = obj->trans.z_position;
            scorchEntry.yaw = Arctanf(obj->velocity.x, obj->velocity.z);
            scorchEntry.scale = obj->trans.scale;
            scorchEntry.speed = rock->speed / 10.0f;
            spawned = objSetupObject(&scorchEntry, 1);
            if (spawned != NULL) {
                spawned->entry = NULL;
            }
        }
        if (flags & ROCK_SHAKE) {
            camStartShake(0, 0.0f, 0.0f, 2.0f, rock->speed * obj->trans.scale);
        }
        if (flags & ROCK_SOUND_HIT) {
            amSndPlayXYZ(0x22, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        }
        if (flags & ROCK_SOUND_DESTROYED) {
            amSndPlayXYZ(0x1C6, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, NULL);
        }
        if (obj == gMizarRockSoundObj && gMizarRockSound != NULL) {
            amSndStopXYZ(gMizarRockSound);
            gMizarRockSoundObj = NULL;
        }
        obj->triggers = 2;
        partAdjustScaling(obj->trans.scale);
        partUpdateTriggers(obj, updateRate);
        gMizarRockCount--;
        objFreeObject(obj);
        return;
    }
    if (rock->waypoint >= 0 && rock->waypoint < gMizarNumRockPos) {
        point = &rock->path[rock->waypoint * 3];
        targetX = point[0];
        targetY = point[1];
        targetZ = point[2];
    } else if (gMizarNumRockPos == rock->waypoint) {
        player = objGetPlayerNo(0);
        targetX = player->trans.x_position;
        targetY = player->trans.y_position + 40.0f;
        targetZ = player->trans.z_position;
    } else {
        targetX = obj->trans.x_position + (obj->velocity.x * rate);
        targetY = obj->trans.y_position + (obj->velocity.y * rate);
        targetZ = obj->trans.z_position + (obj->velocity.z * rate);
    }
    dx = targetX - obj->trans.x_position;
    dy = targetY - obj->trans.y_position;
    dz = targetZ - obj->trans.z_position;
    distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    if (distance > 0.0f) {
        dx /= distance;
        dy /= distance;
        dz /= distance;
        lag = Powerf(MIZAR_ROCK_LAG, updateRate);
        rock->direction.x += (dx - rock->direction.x) * (1.0f - lag);
        rock->direction.y += (dy - rock->direction.y) * (1.0f - lag);
        rock->direction.z += (dz - rock->direction.z) * (1.0f - lag);
        distance = sqrtf((rock->direction.z * rock->direction.z) +
                         ((rock->direction.x * rock->direction.x) + (rock->direction.y * rock->direction.y)));
        rock->direction.x /= distance;
        rock->direction.y /= distance;
        rock->direction.z /= distance;
        obj->velocity.x = rock->direction.x * rock->speed;
        obj->velocity.y = rock->direction.y * rock->speed;
        obj->velocity.z = rock->direction.z * rock->speed;
        start.x = obj->trans.x_position;
        start.y = obj->trans.y_position;
        start.z = obj->trans.z_position;
        end.x = obj->trans.x_position + (obj->velocity.x * rate);
        end.y = obj->trans.y_position + (obj->velocity.y * rate);
        end.z = obj->trans.z_position + (obj->velocity.z * rate);
        trackMakePolylist(1, &start, &end, &rock->radius, 0xCE000000, 0, 0);
        if (trackGetIntersect(obj, &start, &end, rock->radius, 1, &result)) {
            rock->state = ROCKSTATE_HIT_TRACK;
            rock->normal.x = result.normal.x;
            rock->normal.y = result.normal.y;
            rock->normal.z = result.normal.z;
            obj->trans.x_position = 0.0f;
            obj->trans.y_position = 0.0f;
            obj->trans.z_position = 0.0f;
            obj->trans.rotation.y += rock->spin * updateRate;
            objMoveXYZ(obj, end.x, end.y, end.z);
        } else {
            dx = end.x - start.x;
            dy = end.y - start.y;
            dz = end.z - start.z;
            obj->trans.rotation.y += rock->spin * updateRate;
            objMoveXYZ(obj, dx, dy, dz);
            distance = (dx * dx) + (dy * dy) + (dz * dz);
            dx = (targetX - start.x) * dx;
            dy = (targetY - start.y) * dy;
            dz = (targetZ - start.z) * dz;
            distance = (dx + dy + dz) / distance;
            if (rock->waypoint != -1 && distance >= 0.0f && distance <= 1.0f) {
                rock->waypoint++;
                if (gMizarNumRockPos == rock->waypoint) {
                    ((MizarRockHit *) obj->hit)->flags |= 1;
                } else if (gMizarNumRockPos < rock->waypoint) {
                    rock->waypoint = -1;
                }
            }
            if (rock->type != 0 && gMizarNumRockPos == rock->waypoint) {
                partAdjustScaling(obj->trans.scale);
                obj->triggers = 1;
                partUpdateTriggers(obj, updateRate);
            }
        }
    } else {
        rock->waypoint++;
        if (gMizarNumRockPos == rock->waypoint) {
            ((MizarRockHit *) obj->hit)->flags |= 1;
        } else if (gMizarNumRockPos < rock->waypoint) {
            rock->waypoint = -1;
        }
    }
    if (obj == gMizarRockSoundObj && gMizarRockSound != NULL) {
        pitch = rockstormGetDopplerPitch(obj, rock, updateRate);
        amSndSetXYZ(gMizarRockSound, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
        amSndSetPitchXYZ(gMizarRockSound, pitch);
    }
    if (rock->waypoint == -1) {
        rock->timer += updateRate / MIZAR_FPS;
        if (rock->timer > 1.0f) {
            rock->state = ROCKSTATE_DESTROYED;
        }
    }
}

void rockstormHitCallBack(MizarObject *target, MizarObject *obj, UNUSED HitResult *result) {
    MizarRock *rock;

    rock = obj->rock;
    if (target->behaviorId == 1) {
        rock->state = ROCKSTATE_HIT_PLAYER;
    }
}

// Pitch for the sound of a passing rock, from its speed towards the camera.
f32 rockstormGetDopplerPitch(MizarObject *obj, MizarRock *rock, f32 updateRate) {
    Camera *camera;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 speed;
#ifdef VERSION_jpn
    s32 cents;
#else
    f32 ratio;
#endif

    camera = camGetPtr();
    dx = obj->trans.x_position - camera->trans.x_position;
    dy = obj->trans.y_position - camera->trans.y_position;
    dz = obj->trans.z_position - camera->trans.z_position;
    distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    speed = (rock->distance - distance) / updateRate;
#ifdef VERSION_jpn
    cents = 315;
    if (speed == 40) {
        speed += 1.0f;
    }
    rock->pitch += ((alCents2Ratio((s32) ((40 + speed) / (40 - speed) * cents)) - 1.2f) - rock->pitch) * 0.5f;
#else
    ratio = alCents2Ratio((s32) ((40.0f + speed) / (40.0f - speed) * 315.0f)) - 1.2f;
    rock->pitch += (ratio - rock->pitch) * 0.5f;
#endif
    if (rock->pitch > 0.8f) {
        rock->pitch = 0.8f;
    } else if (rock->pitch < -0.8f) {
        rock->pitch = -0.8f;
    }
    rock->distance = distance;
    return (rock->pitch + 1.0f) * 100.0f;
}

void mizarRockStormDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, MizarObject *obj) {
    MizarModelInstance *instance;
    MizarModel *model;
    MizarRock *rock;
    Matrix matrix;

    rock = obj->rock;
    instance = obj->header->parts[0];
    model = instance->model;
    matrix_SCL_RPY_XYZ(&obj->trans, matrix);
    gDPSetPrimColor((*dList)++, 0, 0, rock->red, rock->green, rock->blue, 255);
    camPushFloatModelMtx(dList, mtx, matrix);
    fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL(OS_PHYSICAL_TO_K0(instance->matrices[instance->matrixSet]), 0, 24),
               (u32) OS_PHYSICAL_TO_K0(instance->vertices));
    gSPDisplayList((*dList)++, OS_PHYSICAL_TO_K0(model->dList));
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    fast3d_cmd((*dList)++, _SHIFTL(G_DMAOFFSETS, 24, 8), 0);
    camRestoreModelMtx(dList);
    texDPInit(dList);
    instance->unkA = 0;
}

void mizarWingBitInit(MizarObject *obj, MizarWingBitEntry *entry) {
    MizarBit *bit;

    if (entry->active) {
        bit = obj->bit;
        obj->velocity.x = entry->direction.x * entry->speed;
        obj->velocity.y = entry->direction.y * entry->speed;
        obj->velocity.z = entry->direction.z * entry->speed;
        bit->gravity = entry->gravity;
        bit->life = entry->life;
        bit->spinLife = entry->spinLife;
        bit->spin = mathRnd(8, 16);
        bit->active = TRUE;
        obj->trans.x_position = entry->x;
        obj->trans.y_position = entry->y;
        obj->trans.z_position = entry->z;
        obj->trans.rotation.x = entry->yaw;
        obj->trans.rotation.y = entry->pitch;
        obj->trans.rotation.z = entry->roll;
        obj->trans.flags &= ~0x400;
    } else {
        obj->trans.flags |= 0x400;
    }
}

void mizarWingBitControl(MizarObject *obj, s32 updateRate) {
    UNUSED s32 pad;
    MizarIntersect result;
    MizarBit *bit;
    Vec3f start;
    f32 rate;
    s32 spin;
    s32 state;

    bit = obj->bit;
    if (bit->active) {
        rate = updateRate;
        state = 0;
        bit->life -= rate / MIZAR_FPS;
        if (bit->life <= 0.0f) {
            state = 1;
        } else {
            if (bit->life <= bit->spinLife) {
                spin = bit->spin * updateRate;
                obj->trans.rotation.y += spin << 7;
                obj->triggers = 1;
                partUpdateTriggers(obj, updateRate);
            }
            if (obj->collision == NULL) {
                start.x = obj->trans.x_position;
                start.y = obj->trans.y_position;
                start.z = obj->trans.z_position;
                objMoveXYZ(obj, obj->velocity.x * rate, obj->velocity.y * rate, obj->velocity.z * rate);
                obj->velocity.y -= rate * bit->gravity;
                if (trackNearestIntersection(obj, &start, &obj->trans.position, &result, 0, 0)) {
                    objMoveXYZ(obj, result.normal.x - obj->trans.x_position, result.normal.y - obj->trans.y_position,
                               result.normal.z - obj->trans.z_position);
                    obj->trans.rotation.x = 0;
                    obj->trans.rotation.z = obj->trans.rotation.y = obj->trans.rotation.x;
                    bit->life = 0.0f;
                    state = 2;
                }
            }
        }
        if (state != 0) {
            switch (state) {
                default:
                    obj->triggers = 1;
                    break;
                case 1:
                    obj->triggers = 2;
                    break;
                case 2:
                    obj->triggers = 2;
                    if (gMizarBitSound == NULL) {
                        amSndPlayXYZ(0x16, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4,
                                     &gMizarBitSound);
                    }
                    break;
            }
            partAdjustScaling(2.0f);
            partUpdateTriggers(obj, updateRate);
            objFreeObject(obj);
        }
    }
}

void mizarHandBitInit(MizarObject *obj, MizarHandBitEntry *entry) {
    MizarBit *bit;

    if (entry->active) {
        bit = obj->bit;
        obj->velocity.x = entry->direction.x * entry->speed;
        obj->velocity.y = entry->direction.y * entry->speed;
        obj->velocity.z = entry->direction.z * entry->speed;
        bit->gravity = entry->gravity;
        bit->life = entry->life;
        bit->spinLife = entry->spinLife;
        bit->spin = mathRnd(8, 16);
        bit->active = TRUE;
        obj->trans.x_position = entry->x;
        obj->trans.y_position = entry->y;
        obj->trans.z_position = entry->z;
        obj->trans.rotation.x = entry->yaw;
        obj->trans.rotation.y = entry->pitch;
        obj->trans.rotation.z = entry->roll;
        bit->matrix = entry->matrix;
        bit->matrix[0][3] = 0.0f;
        bit->matrix[1][3] = 0.0f;
        bit->matrix[2][3] = 0.0f;
        bit->matrix[3][0] = 0.0f;
        bit->matrix[3][1] = 0.0f;
        bit->matrix[3][2] = 0.0f;
        bit->matrix[3][3] = 1.0f;
        if (obj->collision != NULL) {
            obj->collision[0] &= ~2;
        }
        obj->trans.flags &= ~0x400;
    } else {
        obj->trans.flags |= 0x400;
    }
}

void mizarHandBitPushMtx(Gfx **dList, Mtx **mtx, MizarObject *obj) {
    MizarBit *bit;
    Matrix matrix;
    Matrix combined;

    bit = obj->bit;
    matrix_SCL_RPY_XYZ(&obj->trans, matrix);
    mathMtxCatF(bit->matrix, matrix, combined);
    camPushFloatModelMtx(dList, mtx, combined);
}

void mizarMonolithInit(MizarObject *obj, MizarMonolithEntry *entry) {
    f32 scale;
    MizarModelInstance *instance;

    scale = entry->scale & 0xFF;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale *= 1.0f / 64.0f;
    obj->trans.scale = obj->header->scale * scale;
    obj->trans.rotation.x = entry->yaw;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    instance = obj->models[obj->modelIndex];
    obj->radius = instance->height * obj->trans.scale;
}

void mizarMonolithControl(MizarObject *obj, UNUSED s32 updateRate) {
    MizarMonolith *monolith;
    MizarModelInstance *instance;
    MizarModel *model;
    MizarMatrices *matrices;
    MizarObject *bit;
    f32 (*matrix)[4];
    s32 i;
    MizarHandBitEntry entry;
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    Vertex *vertex;

    monolith = obj->monolith;
    if (monolith->shattered) {
        matrices = obj->matrices;
        matrix = matrices->matrices[matrices->current];
        instance = obj->models[obj->modelIndex];
        model = instance->model;
        entry.objectID = 0x65;
        entry.active = TRUE;
        entry.yaw = obj->trans.rotation.x;
        entry.pitch = obj->trans.rotation.y;
        entry.roll = obj->trans.rotation.z;
        entry.life = 3.0f;
        entry.spinLife = 2.0f;
        entry.gravity = 0.15f;
        entry.matrix = gMizarBitMatrix;
        for (i = 0; i < 6; i++) {
            vertex = &model->vertices[model->breakPoints[i].vertex];
            mathMtxXFMF(matrix, vertex->x, vertex->y, vertex->z, &x, &y, &z);
            entry.x = x;
            entry.y = y;
            entry.z = z;
            dx = x - obj->trans.x_position;
            dy = y - obj->trans.y_position;
            dz = z - obj->trans.z_position;
            distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            dx /= distance;
            dy /= distance;
            dz /= distance;
            entry.direction.x = dx;
            entry.direction.y = dy;
            entry.direction.z = dz;
            entry.speed = distance / 10.0f;
            bit = gMizarMonolithBits[i];
            rl_mizarHandBitInit(bit, &entry);
            bit->trans.scale = obj->trans.scale;
        }
        objFreeObject(obj);
    }
}
