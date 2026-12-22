#include "charControl.h"
#include "common.h"
#include "joy.h"
#include "math/math.h"
#include "objects.h"
#include "camera.h"
#include "camlight.h"
#include "level.h"
#include "lights.h"
#include "main.h"
#include "memory.h"
#include "menu.h"
#include "models.h"
#include "staticcamera.h"
#include "track.h"

const char D_800AC5E0[] = "charAnimSoundTick: Illegal soundtype\n";
const char D_800AC608[] = "The maximum number of camera objects has been exceeded.\n";
const char D_800AC644[] = "Cannot delete camera object, it is not in list.\n";
// PAL runs at 50 Hz. Keep the per-effect blend coefficients and frame counts used by each release.
#ifdef VERSION_pal
#define CONTROL_RATE(ntsc, pal) (pal)
#else
#define CONTROL_RATE(ntsc, pal) (ntsc)
#endif

#ifdef VERSION_kiosk
const char D_800AC678[] = "grenade\n";
#endif

/* Size: 8 bytes. One group of sounds, holding count entries per character. */
typedef struct CharSoundGroup {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 flags;
    /* 0x04 */ s16 *sounds;
} CharSoundGroup;

/* Size: 8 bytes */
typedef struct AnimSoundEvent {
    /* 0x00 */ f32 frame;
    /* 0x04 */ u8 type;
    /* 0x05 */ u8 sound;
} AnimSoundEvent;

/* Size: 0xC bytes */
typedef struct AnimSounds {
    /* 0x00 */ s8 animId; // -1 ends the list
    /* 0x04 */ AnimSoundEvent *events;
    /* 0x08 */ u8 numEvents;
} AnimSounds;

/* One per player, size = 0x2C */
typedef struct CameraState {
    /* 0x00 */ Object *overrideObj;
    /* 0x04 */ struct CameraOverride *override;
    /* 0x08 */ f32 heightOffset;
    /* 0x0C */ f32 radiusOffset;
    /* 0x10 */ f32 radiusScale;
    /* 0x14 */ f32 heightScale;
    /* 0x18 */ f32 aimBlend;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 ledgeBlend;
    /* 0x28 */ f32 unk28;
} CameraState;

/* The follow camera's view of controlcam. Camera has other names or padding at these offsets. */
typedef struct ControlCamera {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ Vec3f unk18;
    /* 0x24 */ u8 pad24[0x44 - 0x24];
    /* 0x44 */ u8 unk44[4];
    /* 0x48 */ u8 pad48;
    /* 0x49 */ u8 unk49;
} ControlCamera;

#define CONTROL_CAMERA ((ControlCamera *) controlcam)

/* Point of the player tested against the track. x, y and z come first so that it can be read as a Vec3f. */
typedef struct ControlPoint {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
    /* 0x11 */ u8 rotates; // Follows the rotation of the player
} ControlPoint;

/* Size: 0x14 bytes. */
typedef struct ControlSurface {
    /* 0x00 */ ControlPoint **points; // ControlPlayer::unk530 entries
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x08 */ s32 time; // Updates taken to change to it
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 radius;
} ControlSurface;

/* Focal point handed to the lobby and spline cameras. */
typedef struct CameraFocus {
    /* 0x00 */ Vec3s rotation;
    /* 0x06 */ s16 flags;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ Vec3f offset;
} CameraFocus;

/* Size: 0x2C bytes */
typedef struct TrackIntersection {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ u8 pad10[0x20 - 0x10];
    /* 0x20 */ f32 distance;
    /* 0x24 */ u8 pad24[0x2C - 0x24];
} TrackIntersection;

typedef struct TrackHeight {
    /* 0x00 */ f32 y;
} TrackHeight;

typedef struct CameraTrack {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s16 lowestY;
} CameraTrack;

typedef struct CameraLevel {
    /* 0x00 */ u8 pad0[0xDF];
    /* 0xDF */ u8 unkDF;
    /* 0xE0 */ u8 padE0[0x10E - 0xE0];
    /* 0x10E */ s16 unk10E;
    /* 0x110 */ s16 unk110;
} CameraLevel;

typedef struct ObjectShading {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ u8 pad4[0x10 - 0x4];
    /* 0x10 */ Vec3f unk10;
} ObjectShading;

#define OBJ_SHADING(obj) (*(ObjectShading **) &(obj)->pad4C[4])

extern CharSoundGroup D_800A26C4_A32C4[];
extern s16 D_800A265C_A325C[];
extern s16 D_800A2664_A3264[];
extern s16 D_800A266C_A326C[];
extern s16 D_800A2674_A3274[];
extern AnimSounds *D_800A2BC0_A37C0[];
extern f32 D_800A2C60_A3860[9];
extern f32 D_800A2C84_A3884[9];
extern f32 D_800A2CA8_A38A8[9];
extern f32 D_800A2CCC_A38CC[9];
extern f32 D_800A2CF0_A38F0[9];
extern f32 D_800A2D14_A3914[9];

MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void squadsAddInterestingEvent(s32 source, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void camSetWaterLine(s32 camNo, s32 waterLine);
CameraTrack *trackGetTrack(void);
s32 trackGetBlock(f32 x, f32 y, f32 z);
s32 trackCylinderHeights(f32 x, f32 z, f32 minY, f32 maxY, f32 radius, s32 flags, s32 arg6, TrackHeight ***heights);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
struct AnimObject *animseqCamera(s32 arg0, Camera *camera);
void cutcameraUpdate(Camera *camera, Object *cutCamera, s32 updateRate);
void chestcameraUpdate(Camera *camera, s32 updateRate);
void arcadecameraUpdate(Camera *camera, s32 updateRate);
void terminalCameraUpdate(Camera *camera, s32 updateRate);
void girlMagicCamera(Camera *camera, ControlPlayer *player, s32 updateRate);
void mizarCutCamera(Object *obj, Camera *camera, s32 updateRate);
void sidekickpadCamera(Camera *camera, s32 updateRate);
void transformerCamera(Camera *camera, s32 updateRate);
void hovershipCamera(Camera *camera, Object *obj, f32 updateRate);
void splinecamMovementCheck(s16 *node, u8 *data, f32 x, f32 y, f32 z);
void splinecamCameraPos(s16 *node, u8 *data, CameraFocus *focus, f32 *x, f32 *y, f32 *z, s16 *rotX, s16 *rotY,
                        s16 *rotZ);
void cameraUpdateBossArena(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraUpdateInteractionView(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraUpdateSidekickView(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraUpdateAimView(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraUpdateLobby(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraUpdateSpline(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraResolveTrackCollision(Vec3f *from, Vec3f *to, f32 height);
void cameraUpdateDefaultFollow(Object *obj, ControlPlayer *player, f32 updateRate);
void cameraUpdateOverrideArea(s32 playerIndex, f32 x, f32 y, f32 z);
void cameraApplyOverride(s32 playerIndex, f32 *radius, f32 *height, s32 *fixedPos, f32 *pos, s32 *follow, s32 smooth,
                         s32 delta);
void cameraSetCharacterHeights(s32 character, f32 scale);

/* Zone set up by a camera override object (Object::racer). */
typedef struct CameraOverride {
    /* 0x00 */ f32 enterRadius;
    /* 0x04 */ f32 enterMaxY;
    /* 0x08 */ f32 enterMinY;
    /* 0x0C */ f32 leaveRadius;
    /* 0x10 */ f32 leaveMaxY;
    /* 0x14 */ f32 leaveMinY;
    /* 0x18 */ s32 flags;
    /* 0x1C */ f32 heightOffset;
    /* 0x20 */ f32 radiusOffset;
    /* 0x24 */ f32 position[3];
} CameraOverride;

#define CAMERA_OVERRIDE_HEIGHT 0x1
#define CAMERA_OVERRIDE_RADIUS 0x2
#define CAMERA_OVERRIDE_POSITION 0x4
#define CAMERA_OVERRIDE_FOLLOW 0x8
#define CAMERA_OVERRIDE_ENTER_Y 0x4000
#define CAMERA_OVERRIDE_LEAVE_Y 0x8000

/* Object::unk4C as the sidekick's aiming uses it. Size: 0x44 bytes. Same layout as HitState in hit.c. */
typedef struct AimHitState {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ Vec3f pos;
    /* 0x18 */ Vec3f prevPos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ f32 height;
    /* 0x2C */ u8 pad2C[0x30 - 0x2C];
    /* 0x30 */ u8 shape;
    /* 0x31 */ u8 pad31[0x44 - 0x31];
} AimHitState;

/* Entry returned by hitVectorCheck. Size: 0x1C bytes. */
typedef struct AimHitResult {
    /* 0x00 */ Object *obj;
    /* 0x04 */ AimHitState *hit;
    /* 0x08 */ ObjectHitSphere *sphere;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ Vec3f pos;
} AimHitResult;

/* Behaviour data of the sidekick (Object::racer, behaviorId 2). */
typedef struct ControlSidekick {
    /* 0x00 */ Vec3f target;
    /* 0x0C */ Vec3f pos;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 timeLeft;
    /* 0x1E */ s16 timeLeftTick;
    /* 0x20 */ s16 slideTimer;
    /* 0x22 */ s16 bounced;
    /* 0x24 */ Object *owner;
    /* 0x28 */ Vec3f direction;
    /* 0x34 */ f32 speed;
    /* 0x38 */ f32 forwardAccel;
    /* 0x3C */ f32 reverseAccel;
    /* 0x40 */ f32 shake;
    /* 0x44 */ f32 slideAnim;
    /* 0x48 */ f32 cursorX;
    /* 0x4C */ f32 cursorY;
    /* 0x50 */ Object *aimTarget;
    /* 0x54 */ AimHitState *aimHit;
    /* 0x58 */ ObjectHitSphere *aimSphere;
    /* 0x5C */ u8 lockTime;
    /* 0x5D */ s8 lockDelay;
    /* 0x5E */ s16 releaseDelay;
    /* 0x60 */ Vec3s rotation;
    /* 0x66 */ s16 yawVel;
    /* 0x68 */ s16 pitchVel;
    /* 0x6A */ u8 pad6A[0x6C - 0x6A];
    /* 0x6C */ f32 bobX;
    /* 0x70 */ f32 bobY;
    /* 0x74 */ SoundHandle engineSound;
    /* 0x78 */ SoundHandle turnSound;
    /* 0x7C */ SoundHandle bounceSound;
    /* 0x80 */ SoundHandle slideSound;
    /* 0x84 */ f32 enginePitch;
    /* 0x88 */ f32 turnPitch;
    /* 0x8C */ f32 slideVolume;
    /* 0x90 */ s16 fade;
    /* 0x92 */ s16 blinkTimer;
    /* 0x94 */ u32 cooperative : 1;
    /*      */ u32 onTarget : 1;
    /* 0x96 */ s16 tiltList[3]; // Written through D_800F6DE8_B1798, ended by 0x1000
} ControlSidekick;

/* Behaviour data of ControlPlayer::unk1A0. */
typedef struct LinkedObjectData {
    /* 0x00 */ u8 pad0[0x9C];
    /* 0x9C */ s32 unk9C;
    /* 0xA0 */ s32 unkA0;
} LinkedObjectData;

/* Entry handed to sidekickInit. */
typedef struct SidekickEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0C */ Object *owner;
} SidekickEntry;

/* Entry handed to controlPlayerInit. */
typedef struct PlayerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotationZ;
    /* 0x0C */ s16 rotationY;
    /* 0x0E */ s16 rotationX;
    /* 0x10 */ u8 playerIndex;
    /* 0x11 */ u8 character;
} PlayerEntry;

/* Entry of a default bullet. Size: 0x24 bytes. */
typedef struct BulletEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 weapon;
    /* 0x13 */ s8 unk13;
    /* 0x14 */ f32 speed;
    /* 0x18 */ Object *owner;
    /* 0x1C */ Vec3f *unk1C;
    /* 0x20 */ Vec3s *unk20;
} BulletEntry;

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 unk10[4];
    /* 0x20 */ s32 batchFlags;
    /* 0x24 */ u8 surfaceType;
    /* 0x25 */ u8 hitFlags; // 1 = nearest, 2 = floor, 4 = wall, 8 = ceiling, 0x80 = gave up. The same << 3 for objects
    /* 0x26 */ u8 unk26;
    /* 0x27 */ s8 unk27;
} TrackIntersect;

typedef struct SidekickCollision {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
} SidekickCollision;

typedef struct SidekickHeader {
    /* 0x00 */ u8 pad0[0x50];
    /* 0x50 */ SidekickCollision *collision;
} SidekickHeader;

/* Size: 0xC bytes */
typedef struct TrackBlockDim {
    /* 0x00 */ s16 minX;
    /* 0x02 */ s16 minY;
    /* 0x04 */ s16 minZ;
    /* 0x06 */ s16 maxX;
    /* 0x08 */ s16 maxY;
    /* 0x0A */ s16 maxZ;
} TrackBlockDim;

/* Animated texture state of a model instance. Size: 8 bytes. */
typedef struct ModelTexAnim {
    /* 0x00 */ s16 offset;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s32 type;
} ModelTexAnim;

typedef struct SidekickModel {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ u8 numTexAnims;
} SidekickModel;

typedef struct SidekickModelInstance {
    /* 0x00 */ SidekickModel *model;
    /* 0x04 */ u8 pad4[0x74 - 0x4];
    /* 0x74 */ ModelTexAnim *texAnims;
} SidekickModelInstance;

#define OBJ_HEADER(obj) ((SidekickHeader *) (obj)->segment.header)
#define OBJ_BLOCK(obj) (*(s16 *) &(obj)->segment.pad2C[2])
#define OBJ_ANIM(obj) ((obj)->segment.pad3A[1])
#define OBJ_AIM_LOCKED(obj) (&(obj)->pad8C[7]) // One byte per player

extern f32 D_800A2BE0_A37E0[4];
extern f32 D_800A2BF0_A37F0[4];
extern f32 D_800A2C00_A3800[4];
extern f32 D_800A2C10_A3810[4];
extern f32 D_800A2C20_A3820[4];
extern f32 D_800A2C30_A3830[4];
extern f32 D_800A2C50_A3850[4];
extern s32 D_800A2D38_A3938; // Number of camera override objects
extern f32 sidekickHeight;
extern Vec3f D_800A2D44_A3944[2]; // Sidekick gun positions
extern Vec3f D_800A2D5C_A395C[2]; // The same in a cooperative game
extern Vec3f D_800A2D74_A3974[5];
extern Vec3f D_800A1790_A2390[];
extern Vec3s D_800A1850_A2450[];
extern u8 cooperativeGame;
extern s32 robotTime;

void cameraUpdatePlayerView(Object *obj, ControlPlayer *player, f32 updateRate);
void objFreeObject(Object *obj);
void objMoveXYZnocheck(void);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 arg10, u16 flags);
s32 hitVectorCheck(Object *obj, AimHitState *hit, s32 count, Object **objects, AimHitResult **results, Object *owner);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void camReversePoint(f32 x, f32 y, f32 *outX, f32 *outY, f32 *z, u8 transform);
void amSndSetVol(u16 index, ALSoundState *handle, u8 volume);
void amSndSetPitchDirect(ALSoundState *handle, f32 pitch);
void partUpdateTriggers(Object *obj, s32 updateRate);
s32 trackGetPlayerIntersect(Object *obj, Vec3f *delta, Vec3f *starts, Vec3f *ends, f32 *radii, Vec3f *offsets,
                            u16 *surfaces, TrackIntersect *results, s32 count, s32 *nearest, Vec3f *normalSum);
TrackBlockDim *trackBlockDim(s32 block);
void sidekickUpdateHeightScale(Object *obj, ControlSidekick *sidekick, s32 updateRate);
void sidekickUpdateAimAndFire(Object *obj, ControlSidekick *sidekick, u8 mode, s32 updateRate);
void sidekickUpdateBlinkTexture(Object *obj, ControlSidekick *sidekick, ControlPlayer *player, s32 updateRate);
void controlEmptyPlayersHand(Object *obj);
void controlPlayerInit(Object *obj, PlayerEntry *entry);
void controlClearAimlocks(ControlPlayer *player);
void sidekickFindFollowPosition(Object *obj, f32 *x, f32 *y, f32 *z, s32 arg4);
s32 sidekickUpdateTargetLock(Object *obj, Vec3f *from, Vec3f *to, f32 *distance, s32 updateRate);
void controlClearByteRange(u8 *start, u8 *end);

/* Size: 0x28 bytes. Same layout as in fx.c, up to the length. */
typedef struct Cone {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ s16 length;
    /* 0x22 */ u8 pad22[0x28 - 0x22];
} Cone;

/* Two sets of buttons, picked by frontGetTargetControl. */
typedef struct ControlModeKeys {
    /* 0x00 */ s32 fire;
    /* 0x04 */ s32 unk4[2];
    /* 0x0C */ s32 strafe;
    /* 0x10 */ s32 unk10[3];
    /* 0x1C */ s32 zoomIn;
    /* 0x20 */ s32 zoomOut;
} ControlModeKeys;

/* Object::unk4C fields the shared ObjectHit still pads. Same layout as HitState in hit.c. */
typedef struct PlayerHitState {
    /* 0x00 */ u8 pad0[0x9];
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u16 flags;
    /* 0x0C */ u8 padC[0x34 - 0xC];
    /* 0x34 */ f32 unk34;
} PlayerHitState;

/* Jet flames of one character. Size: 0x10 bytes. */
typedef struct JetFlameDef {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 firstPoint;
    /* 0x02 */ s16 yaw;
    /* 0x04 */ s16 pitch;
    /* 0x06 */ s16 radius;
    /* 0x08 */ s16 length;
    /* 0x0A */ s16 numSides;
    /* 0x0C */ s16 textureId;
    /* 0x0E */ s16 outerTextureId;
} JetFlameDef;

/* Size: 0xC bytes. */
typedef struct PlayerChildEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 padA[2];
} PlayerChildEntry;

/* Entry of ControlPlayer::levelExit. */
typedef struct LevelExitEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 level;
    /* 0x0B */ u8 levelHi; // 255 = none
    /* 0x0C */ s8 unkC;
    /* 0x0D */ u8 padD[0x14 - 0xD];
    /* 0x14 */ s8 world; // -1 = none
    /* 0x15 */ u8 pad15;
    /* 0x16 */ s8 animGroup; // -1 = none
    /* 0x17 */ u8 pad17[0x1A - 0x17];
    /* 0x1A */ s8 unk1A;
} LevelExitEntry;

/* Object behind ControlPlayer::flamethrower. */
typedef struct Flamethrower {
    /* 0x000 */ u8 pad0[0x620];
    /* 0x620 */ u32 unk620_14 : 18;
    /*       */ u32 released : 1;
    /*       */ u32 unk620_0 : 13;
} Flamethrower;

/* Light behind ControlPlayer::unk558. Same layout as LightSource in lights.c. */
typedef struct PlayerLight {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ Vec3f pos;
} PlayerLight;

/* What Object + 0x60 points to. */
typedef struct ObjectAttachment {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ Object *obj;
} ObjectAttachment;

/* Header of the held weapon. */
typedef struct WeaponHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 numModels;
} WeaponHeader;

#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_PLAYER_HIT(obj) ((PlayerHitState *) (obj)->unk4C)
#define OBJ_ATTACHMENT(obj) (*(ObjectAttachment **) &(obj)->pad60[0])
#define OBJ_CAMLIGHTS(obj) (*(CamLight ***) &(obj)->pad78[0])

extern ControlModeKeys ControlModeNormal;
extern ControlModeKeys ControlModeExpert;
extern ControlModeKeys *controlModeKeys;
extern JetFlameDef D_800A18FC_A24FC[8];
extern ControlSurface D_800A1BF8_A27F8;
extern ControlSurface D_800A20B4_A2CB4;
extern ControlSurface D_800A23A8_A2FA8;
extern ControlSurface D_800A23BC_A2FBC;
extern ControlSurface D_800A25A0_A31A0;
#ifdef VERSION_kiosk
extern s16 D_800A2DB0_A39B0; // Updates spent walking back without a target
extern u8 D_800A2DD8_A39D8[8];
extern u8 rumbletime_bytes[];
extern f32 rumbletime_floats[];
#else
s16 D_800A2DB0_A39B0 = 0; // Updates spent walking back without a target
f32 D_800A2DB4_A39B4[] = {
    0.0f, 0.0f, 1.0f,
    0.0f, 1.0f, 0.0f,
    1.0f, 0.0f, 0.0f
};
u8 D_800A2DD8_A39D8[8] = { 0, 2, 1, 2, 1, 4, 0, 2 };
u8 D_800A2DE0_A39E0[8] = { 0, 2, 1, 1, 1, 2, 0, 1 };
u8 rumbletime_bytes[8] = { 0, 40, 50, 50, 75, 75, 75, 75 };
f32 rumbletime_floats[8] = { 0.0f, 0.2f, 0.35f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f };
#endif
extern u8 multiFinished;

Camera *camGetListPtr(void);
void mainPauseDisable(s32 arg0);
void mainRestartAfterDeath(void);
void mainSetAnimGroup(s32 arg0);
s32 mainGetNextCharacter(void);
s32 runlinkIsModuleLoaded(s32 module);
s32 mathSin(s16 angle);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY, Object **players);
s32 hitPlayerKilledPlayer(Object *killer, Object *victim);
void partUpdateTriggers(Object *obj, s32 updateRate);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
struct Cone *fxAllocateCone(s16 x, s16 y, s16 z, s16 yaw, s16 pitch, f32 radius, f32 length, s32 numSides,
                            s32 textureId, s32 outerTextureId);
void fxMakeConeTextureCoords(struct Cone *cone, s16 angle);
void fxMakeConeLength(struct Cone *cone, s16 length, s32 intensity);
s32 osRamTest4_6105(void);
void *chargeEffectCreate(s32 arg0, s32 arg1, s32 arg2, f32 arg3, f32 arg4);
void chargeEffectSetPower(void *effect, f32 power);
void chargeEffectUpdate(void *effect, s32 updateRate);
struct SplineNode *splinecamSplineHead(s32 arg0, s32 arg1);
s32 splinecamGetNearestNode(s32 arg0, f32 x, f32 y, f32 z, s32 *arg4, f32 *arg5);
void flamethrowerUpdate(Flamethrower *flamethrower, f32 x, f32 y, f32 z, s32 updateRate);
void flamethrowerConstrain(Flamethrower *flamethrower);
void flamethrowerHits(Flamethrower *flamethrower);
s32 sprintCountdown(void);
void girlBossControl(Object *obj, s32 updateRate);
void boyBossControl(Object *obj, s32 updateRate);
void dogBossControl(Object *obj, s32 updateRate);
void girlControl(Object *obj, s32 updateRate);
void boyControl(Object *obj, s32 updateRate);
void dogControl(Object *obj, s32 updateRate);
void hovershipControl(Object *obj, s32 updateRate);
s32 girlCanFire(Object *obj, ControlPlayer *player);
s32 boyCanFire(Object *obj, ControlPlayer *player);
s32 dogCanFire(Object *obj, ControlPlayer *player);
void controlRestartPlayer(Object *obj, ControlPlayer *player);
void controlGetGunBarrelPos(Object *obj, ControlPlayer *player, f32 *x, f32 *y, f32 *z);
void controlUpdateCollisionPoints(Object *obj, ControlPlayer *player, f32 arg2);
void controlUpdateSquashScale(ControlPlayer *player, f32 updateRate);

/* Entry of weaponTable, returned by controlGetWeaponDef. Size: 0x30 bytes. */
typedef struct WeaponDef {
    /* 0x00 */ u8 characters; // One bit per character, see controlPlayerGunWeight
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 unk2; // Copied to ControlPlayer::unk1F7
    /* 0x03 */ u8 unk3; // Power of the shot
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5; // Time until the next shot
    /* 0x06 */ s8 unk6; // Time before the shot. -1 = charged while the button is held, -2 = uses up its charge
    /* 0x07 */ u8 unk7; // Damage
    /* 0x08 */ s16 unk8; // Spread
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 padC[0x10 - 0xC];
    /* 0x10 */ f32 speed;
    /* 0x14 */ u8 pad14[0x24 - 0x14];
    /* 0x24 */ s16 maxAmmo;
    /* 0x26 */ s16 capacityStep;
    /* 0x28 */ s16 startAmmo;
    /* 0x2A */ s16 smallAmmo;
    /* 0x2C */ s16 largeAmmo;
    /* 0x2E */ s16 capacityLimit;
} WeaponDef;

/* Changes to the player's mood, see controlAdjustMoodLevel. Size: 0x20 bytes. */
typedef struct MoodEvent {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} MoodEvent;

#define OBJ_MOVE(obj) (((s8 *) (obj))[0x3B])

extern WeaponDef weaponTable[];
extern MoodEvent D_800A11C0_A1DC0[];
extern u8 D_800A2EB0_A3AB0[8];

Object **objGetPlayerlist(s32 *count);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
s32 controlAdjustMoodLevel(s32 level, s32 delta);

/* What Object + 0x5C points to. Same layout as HitObject5C in hit.c. */
typedef struct PlatformState {
    /* 0x000 */ Matrix worldToModel[2]; // For the current and the previous transform
    /* 0x080 */ Matrix modelToWorld[2];
    /* 0x100 */ u8 pad100[0x128 - 0x100];
    /* 0x128 */ s16 rotY;
    /* 0x12A */ s8 unk12A;
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ s16 moved;
} PlatformState;

/* How a character reaches a ledge. */
typedef struct LedgeDef {
    /* 0x00 */ f32 maxSpeed;
    /* 0x04 */ f32 maxSideSpeed;
    /* 0x08 */ f32 distance;
    /* 0x0C */ f32 endDistance; // Kept from the end of a ledge that turns
    /* 0x10 */ f32 height;
    /* 0x14 */ s32 turnTime;
    /* 0x18 */ s32 moveTime;
} LedgeDef;

#define OBJ_PLATFORM(obj) ((PlatformState *) (obj)->unk5C)
#define OBJ_SQUASH_YAW(obj) (*(s32 *) &(obj)->pad8C[0]) // Degrees, 0 = away from the object

extern u8 DebugAmmoFlag;

void rumbleMax(s32 controllerIndex, s32 arg1, f32 arg2);
void matrixTransposeVectorMultiply(Matrix m, Vec4f *in, Vec4f *out);
void hitCrateCheck(Vec3f *min, Vec3f *max, Object *ignore);
Object *hitSquashCheck(Vec3f *pos, f32 radius, Object *ignore, f32 *height);
void hitMakePolylist(Vec3f *min, Vec3f *max, s32 ignoreFlags, s32 forceFlags, Object *ignore);
s32 hitGetLedgeCrossed(Vec3f *start, Vec3f *end, ControlLedge *ledge, Object **ledgeObj);
s32 hitGetAdjacentLedge(ControlLedge *ledge, ControlLedge *result);
s32 trackGetLedgeCrossed(Vec3f *start, Vec3f *end, ControlLedge *ledge);
s32 trackGetAdjacentLedge(ControlLedge *ledge, ControlLedge *adjacent);
void controlAlignToGround(Object *obj, ControlPlayer *player, Vec3f *normal, s32 updateRate);
void controlUpdatePlatformLedge(Object *obj, ControlPlayer *player, f32 *x, f32 *y, f32 *z);

/* Behaviour data of ControlPlayer::unk560. */
typedef struct ShockerData {
    /* 0x000 */ u8 pad0[0xA58];
    /* 0xA58 */ f32 unkA58;
    /* 0xA5C */ u8 padA5C[0xA7D - 0xA5C];
    /* 0xA7D */ u8 firing;
} ShockerData;

/* Behaviour data of a flare in the player's hand (behaviorId 0x59). */
typedef struct HeldFlare {
    /* 0x00 */ u8 pad0[0x1E];
    /* 0x1E */ s16 unk1E;
} HeldFlare;

/* Size: 0x18 bytes. */
typedef struct PlasmaShotEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 power;
    /* 0x0B */ u8 damage;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
} PlasmaShotEntry;

/* Tri-rockets and homing missiles. Size: 0x28 bytes. */
typedef struct RocketEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 power;
    /* 0x0B */ u8 damage;
    /* 0x0C */ f32 speed;
    /* 0x10 */ Object *owner;
    /* 0x14 */ Object *target;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 yaw;
    /* 0x20 */ s16 pitch;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ u8 homing;
    /* 0x25 */ u8 sphere; // From GetAutoAimTarget
    /* 0x26 */ u8 weapon;
} RocketEntry;

/* Size: 0x2C bytes. */
typedef struct ShockerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 padA[0x10 - 0xA];
    /* 0x10 */ Object *owner;
    /* 0x14 */ s16 unk14[3];
    /* 0x1A */ s16 unk1A[3];
    /* 0x20 */ s16 unk20[3];
    /* 0x26 */ s16 unk26;
    /* 0x28 */ u8 power;
    /* 0x29 */ u8 unk29;
    /* 0x2A */ u8 unk2A;
} ShockerEntry;

/* Size: 0x14 bytes. */
typedef struct FishFoodEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ f32 speed;
} FishFoodEntry;

/* Size: 0x1C bytes. */
typedef struct GrenadeEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 power;
    /* 0x0B */ u8 damage;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
    /* 0x18 */ u8 unk18;
} GrenadeEntry;

/* Size: 0x10 bytes. */
typedef struct ShurikenEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0C */ Object *owner;
} ShurikenEntry;

/* Size: 0x1C bytes. */
typedef struct MineEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 type; // 0 = dropped, 1 = charged, 2 = steered by the player
    /* 0x0B */ u8 charge;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
    /* 0x18 */ u8 power;
    /* 0x19 */ u8 damage;
} MineEntry;

/* Size: 0x18 bytes. */
typedef struct FlareEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ u8 power;
    /* 0x0F */ u8 damage;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *holder;
} FlareEntry;

/* Size: 0x18 bytes. */
typedef struct ClusterBombEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 damage;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ f32 speed;
    /* 0x14 */ Object *owner;
} ClusterBombEntry;

/* Pitch of a thrown weapon. It follows the aim only while aiming by hand or against a boss. */
#define THROW_PITCH(player, pitch) \
    (((player)->unk568 == 5 || (player)->unk568 == 11 || (player)->unkFC != 0) ? (player)->aimPointPitch : (pitch))

extern u8 D_800A2E10_A3A10[16 * 3]; // Light colour of each weapon: red, green, blue
extern s16 D_800A2E40_A3A40[16];   // Weapon to try when out of ammo, -1 = none
extern s32 arithmeticSums[];

Object *GetAutoAimTarget(Object *obj, u8 *sphere);
void mainIncreaseWeaponShots(s32 weapon);
void flamethrowerInit(Object *obj, struct Flamethrower *flamethrower);
void flamethrowerFire(struct Flamethrower *flamethrower, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, s32 updateRate);
void flareThrow(Object *obj, s16 rotationY, s16 rotationX, f32 speed);
s32 controlThrowWeapon(s32 weapon);
s32 controlGetMaxCharge(MultiCharacter *character, s32 weapon);
s32 controlGetWeaponCycleDirection(MultiCharacter *character, s32 weapon);
s32 controlHasAmmoToFire(ControlPlayer *player, MultiCharacter *character);
void controlAlterMood(Object *obj, s32 mood);
s32 controlFireSelectedWeapon(Object *obj, ControlPlayer *player, WeaponDef *def, f32 updateRate);
void controlFirePlasmaShot(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage);
void controlFireBullet(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage, s32 arg10);
void controlFireTriRocket(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage);
void controlFireHomingMissile(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage);
void controlFireShocker(Object *obj, ControlPlayer *player, s32 updateRate);
void controlThrowFishFood(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage);
void controlThrowGrenade(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage);
void controlThrowShuriken(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage);
void controlThrowMine(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage, u8 type, u8 charge);
s32 controlCreateOrThrowFlare(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                        s32 power, s32 damage);
void controlThrowClusterBomb(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 damage);

// .bss
s32 controlKeys;
s32 controlDkeys;
s32 controlReleasedKeys;
s32 controlXjoy;
s32 controlYjoy;
s32 controlAbsXjoy;
s32 controlAbsYjoy;
s32 disablejoy;
Camera *controlcam;
f32 controlchr_gravity;
CameraFocus D_800F6DC8_F79C8;
s16 *D_800F6DE8_B1798;
s16 D_800F6DEC_B179C;
s16 D_800F6DEE_B179E;
s16 D_800F6DF0_B17A0;
s16 D_800F6DF2_B17A2;
Object *D_800F6DF8_B17A8[24]; // Camera override objects
CameraState D_800F6E58_B1808[4];

void charSpeak(Object *obj, u8 soundType) {
    ControlPlayer *player;
    CharSoundGroup *group;
    s16 *sounds;
    s16 sound;

    player = (ControlPlayer *) obj->racer;
    if (player->speechSound != NULL) {
        if (!(D_800A26C4_A32C4[soundType].flags & 1)) {
            return;
        }
        amSndStopXYZ(player->speechSound);
    }
    group = &D_800A26C4_A32C4[soundType];
    sounds = (group->count * (player->character & 3)) + group->sounds;
    if (group->count == 1) {
        player->lastSpeech = 0x7FFF;
    }
    sound = player->lastSpeech;
    while (sound == player->lastSpeech) {
        sound = sounds[mathRnd(0, group->count - 1)];
    }
    amSndPlayXYZ(sound, obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position, 4,
                 &player->speechSound);
    squadsAddInterestingEvent((s32) obj + 1, obj->segment.trans.x_position, obj->segment.trans.y_position,
                              obj->segment.trans.z_position, 1, 1, sound);
    player->lastSpeech = sound;
}

void charPlaySoundEffect(Object *obj, u8 soundType) {
    ControlPlayer *player;
    s16 *sounds;
    s16 sound;
    CharSoundGroup *group;

    player = (ControlPlayer *) obj->racer;
    group = &D_800A26C4_A32C4[soundType];
    sounds = (group->count * (player->character & 3)) + group->sounds;
    sound = sounds[mathRnd(0, group->count - 1)];
    if (sqrtf((obj->segment.unk1C * obj->segment.unk1C) + (obj->segment.unk24 * obj->segment.unk24)) > 0.7f) {
        amSndPlayXYZ(sound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                     obj->segment.trans.z_position, 4, NULL);
        squadsAddInterestingEvent((s32) obj + 1, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, 1, 1, sound);
    }
}

void charAnimSoundTick(Object *obj, f32 prevFrame, f32 speed) {
    ControlPlayer *player;
    AnimSounds *anim;
    AnimSoundEvent *event;
    f32 frame;
    f32 eventFrame;
    s32 wrapped;
    s32 i;

    player = (ControlPlayer *) obj->racer;
    if (player->unk60 > 0.0f) {
        D_800A26C4_A32C4[4].sounds = D_800A266C_A326C;
        D_800A26C4_A32C4[5].sounds = D_800A2674_A3274;
    } else {
        D_800A26C4_A32C4[4].sounds = D_800A265C_A325C;
        D_800A26C4_A32C4[5].sounds = D_800A2664_A3264;
    }
    anim = D_800A2BC0_A37C0[player->character];
    if (anim != NULL) {
        frame = obj->segment.unk28;
        if (speed < 0.0f) {
            frame = 1.0f - frame;
            prevFrame = 1.0f - prevFrame;
        }
        if (frame < prevFrame) {
            frame += 1.0f;
            wrapped = TRUE;
        } else {
            wrapped = FALSE;
        }
        while (anim->animId != -1) {
            if (anim->animId == ((s8 *) obj)[0x3B]) {
                event = anim->events;
                for (i = 0; i < anim->numEvents; i++) {
                    eventFrame = event->frame;
                    if (wrapped && eventFrame <= prevFrame) {
                        eventFrame += 1.0f;
                    }
                    if (eventFrame >= prevFrame && eventFrame <= frame) {
                        switch (event->type) {
                            case 0:
                                charSpeak(obj, event->sound);
                                break;
                            case 1:
                                charPlaySoundEffect(obj, event->sound);
                                break;
                        }
                    }
                    event++;
                }
            }
            anim++;
        }
    }
}

f32 cameraGetBlend(s32 playerIndex) {
    return D_800F6E58_B1808[playerIndex].aimBlend;
}

void cameraUpdatePlayerView(Object *obj, ControlPlayer *player, f32 updateRate) {
    CameraTrack *track;
    CameraLevel *level;
    f32 minY;
    s32 block;

    if (player->playerIndex < mainGetNumberOfCameras()) {
        cameraUpdateOverrideArea(player->playerIndex, obj->segment.trans.x_position, obj->segment.trans.y_position,
                            obj->segment.trans.z_position);
        if (animseqCamera(0, controlcam) == 0) {
            if (player->cutCamera != NULL) {
                cutcameraUpdate(controlcam, player->cutCamera, updateRate);
            } else if (player->unk1FA) {
                chestcameraUpdate(controlcam, updateRate);
            } else if (player->unk198) {
                arcadecameraUpdate(controlcam, updateRate);
            } else if (player->unk1F9 == 2) {
                terminalCameraUpdate(controlcam, updateRate);
            } else if (player->unk1F9) {
                cameraUpdateInteractionView(obj, player, updateRate);
            } else if (player->unk19D >= 2) {
                girlMagicCamera(controlcam, player, updateRate);
            } else if (staticcamInuse()) {
                staticcamPosition(controlcam);
            } else if (player->unk568 & 0x20) {
                if (player->unk18E) {
                    mizarCutCamera(obj, controlcam, updateRate);
                } else {
                    cameraUpdateBossArena(obj, player, updateRate);
                }
            } else if (player->unk10D & 1) {
                cameraUpdateSidekickView(obj, player, updateRate);
            } else if (player->unk10D & 2) {
                sidekickpadCamera(controlcam, updateRate);
            } else if (player->unk19F) {
                transformerCamera(controlcam, updateRate);
            } else if (player->unk568 == 11) {
                cameraUpdateAimView(obj, player, updateRate);
            } else if ((player->character & 3) == 3) {
                hovershipCamera(controlcam, obj, updateRate);
            } else if (player->unk568 == 5) {
                cameraUpdateAimView(obj, player, updateRate);
            } else if (lobbycamInuse()) {
                cameraUpdateLobby(obj, player, updateRate);
            } else if (player->splineNode[0] >= 0) {
                cameraUpdateSpline(obj, player, updateRate);
            } else {
                cameraUpdateDefaultFollow(obj, player, updateRate);
            }
        }
        track = trackGetTrack();
        if (track != NULL) {
            minY = track->lowestY - 100.0f;
            if (controlcam->trans.y_position < minY) {
                controlcam->trans.y_position += (minY - controlcam->trans.y_position) * CONTROL_RATE(0.175f, 0.206f);
            }
        }
        level = (CameraLevel *) levelGetLevel();
        block = trackGetBlock(controlcam->trans.x_position, controlcam->trans.y_position, controlcam->trans.z_position);
        if (block != -1 && block != level->unk10E && block != level->unk110) {
            controlcam->unk3E = block;
        }
        if (OBJ_SHADING(obj) != NULL && ((CameraLevel *) levelGetLevel())->unkDF == 0) {
            OBJ_SHADING(obj)->unk10.x = controlcam->trans.x_position - obj->segment.trans.x_position;
            OBJ_SHADING(obj)->unk10.y = controlcam->trans.y_position - obj->segment.trans.y_position;
            OBJ_SHADING(obj)->unk10.z = controlcam->trans.z_position - obj->segment.trans.z_position;
        }
    }
}

void cameraUpdateBossArena(Object *obj, ControlPlayer *player, f32 updateRate) {
    s32 pad0;
    Vec3s rotation;
    f32 x;
    f32 y;
    f32 z;
    f32 blend;
    s32 pad;
    Vec3f behind;
    Vec3f above;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->cameraYawOffset = 0;
    camGetPtr()->fov = 60.0f;
    rotation.x = obj->segment.trans.rotation.x;
    rotation.y = -obj->segment.trans.rotation.y;
    rotation.z = 0;
    if (character->unk70 != 7) {
        if (player->manualPitch > 0) {
            rotation.y -= (player->manualPitch * 220) >> 8;
        } else {
            rotation.y -= (player->manualPitch * 160) >> 8;
        }
    } else {
        rotation.y -= player->manualPitch;
    }
    blend = 0.0f;
    if (player->manualPitch > 910) {
        blend = (player->manualPitch - 910) / (25.0f * 182.0444f);
    }
    if (player->manualPitch < -910) {
        blend = (-910 - player->manualPitch) / (25.0f * 182.0444f);
    }
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    behind.x = 0.0f;
    behind.y = 0.0f;
    behind.z = (-105.0f * blend) + 150.0f;
    rotation.y = -rotation.y;
    pointListRPY(1, &rotation, behind.f, behind.f);
    above.x = 0.0f;
    above.y = 60.0f;
    above.z = 0.0f;
    pointListRPY(1, &obj->segment.trans.rotation, above.f, above.f);
    x = above.x;
    x += obj->segment.trans.x_position + behind.x;
    y = above.y;
    y += obj->segment.trans.y_position + behind.y;
    z = above.z;
    z += obj->segment.trans.z_position + behind.z;
    blend = 1.0f;
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), updateRate);
    }
    controlcam->trans.rotation.x = dAngle(controlcam->trans.rotation.x, 0x8000 - rotation.x, blend);
    controlcam->trans.rotation.y = dAngle(controlcam->trans.rotation.y, -rotation.y, blend);
    controlcam->trans.rotation.z = dAngle(controlcam->trans.rotation.z, rotation.z, blend);
    blend = 1.0f;
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), updateRate);
    }
    controlcam->trans.x_position += (x - controlcam->trans.x_position) * blend;
    controlcam->trans.y_position += (y - controlcam->trans.y_position) * blend;
    controlcam->trans.z_position += (z - controlcam->trans.z_position) * blend;
}

void cameraUpdateInteractionView(Object *obj, ControlPlayer *player, f32 updateRate) {
    s32 rate;
    s16 angle;
    s16 pitch;
    f32 dist;
    f32 blend;
    f32 y;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 pad;
    Vec3f focus;

    dx = controlcam->trans.x_position - obj->segment.trans.x_position;
    dz = controlcam->trans.z_position - obj->segment.trans.z_position;
    dy = controlcam->trans.y_position - obj->segment.trans.y_position;
    dist = sqrtf((dx * dx) + (dz * dz));
    rate = updateRate;
    angle = 0x6000 - obj->segment.trans.rotation.x;
    player->cameraYaw = dAngle(player->cameraYaw, angle, 1.0f - Powerf(CONTROL_RATE(0.9f, 0.8812f), rate));
    dist = ((1.0f - Powerf(CONTROL_RATE(0.925f, 0.9107f), rate)) * (120.0f - dist)) + dist;
    dy = ((1.0f - Powerf(CONTROL_RATE(0.925f, 0.9107f), rate)) * (50.0f - dy)) + dy;
    dx = (Sinf(player->cameraYaw) * dist) + obj->segment.trans.x_position;
    y = obj->segment.trans.y_position + dy;
    dz = obj->segment.trans.z_position - (Cosf(player->cameraYaw) * dist);
    blend = 1.0f - Powerf(CONTROL_RATE(0.9334f, 0.9206f), rate);
    controlcam->trans.x_position += (dx - controlcam->trans.x_position) * blend;
    controlcam->trans.y_position += (y - controlcam->trans.y_position) * blend;
    controlcam->trans.z_position += (dz - controlcam->trans.z_position) * blend;
    focus.x = 0.0f;
    focus.y = 45.0f;
    focus.z = -80.0f;
    pointListRPY(1, &obj->segment.trans.rotation, focus.f, focus.f);
    dx = controlcam->trans.x_position - (focus.x + obj->segment.trans.x_position);
    y = controlcam->trans.y_position - (focus.y + obj->segment.trans.y_position);
    dz = controlcam->trans.z_position - (focus.z + obj->segment.trans.z_position);
    angle = 0x8000 - Arctanf(dx, dz);
    pitch = Arctanf(y, sqrtf((dx * dx) + (dz * dz)));
    blend = 1.0f - Powerf(CONTROL_RATE(0.9f, 0.8812f), rate);
    controlcam->trans.rotation.x = dAngle(controlcam->trans.rotation.x, angle, blend);
    controlcam->trans.rotation.y = dAngle(controlcam->trans.rotation.y, pitch, blend);
    controlcam->trans.rotation.z = dAngle(controlcam->trans.rotation.z, 0, blend);
}

void cameraUpdateSidekickView(Object *obj, ControlPlayer *player, f32 updateRate) {
    Object *target;
    s16 *angles;

    target = player->unk50C;
    if (target != NULL) {
        angles = (s16 *) target->racer;
        controlcam->trans.x_position = target->segment.trans.x_position;
        controlcam->trans.y_position = target->segment.trans.y_position;
        controlcam->trans.z_position = target->segment.trans.z_position;
        controlcam->trans.rotation.z = angles[0x64 / 2];
        controlcam->trans.rotation.y = angles[0x62 / 2];
        controlcam->trans.rotation.x = -angles[0x60 / 2];
        camSetWaterLine(camGetNo(), 0);
    }
}

void controlCameraNoOp(void) {
}

void cameraUpdateAimView(Object *obj, ControlPlayer *player, f32 updateRate) {
    s32 rate;
    Vec3f target;
    Vec3f offset;
    Vec3f base;
    f32 points[9];
    f32 blend;
    s32 i;
    f32 dx;
    f32 dy;
    f32 dz;
    Vec3s rotation;
    TrackIntersection hit;
    CameraState *cam;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    cam = &D_800F6E58_B1808[player->playerIndex & 3];
    player->cameraYawOffset = 0;
    cameraSetCharacterHeights(player->character, 1.0f);
    rate = updateRate;
    cam->aimBlend += (1.0f - cam->aimBlend) * (1.0f - Powerf(CONTROL_RATE(0.98f, 0.976f), rate));
    cam->unk1C = 0.0f;
    if (player->unk568 == 5) {
        for (i = 0; i < 9; i++) {
            points[i] = D_800A2C60_A3860[i] + ((D_800A2CA8_A38A8[i] - D_800A2C60_A3860[i]) * cam->aimBlend);
        }
    } else {
        for (i = 0; i < 9; i++) {
            points[i] = D_800A2C60_A3860[i] + ((D_800A2C84_A3884[i] - D_800A2C60_A3860[i]) * cam->aimBlend);
        }
    }
    camGetPtr()->fov = (cam->aimBlend * 8.0f) + 52.0f;
    if ((player->character & 3) == 2 && character->unk70 == 7) {
        rotation.x = obj->segment.trans.rotation.x;
        rotation.y = -obj->segment.trans.rotation.y - player->manualPitch;
        rotation.z = 0;
        offset.x = 0.0f;
        offset.y = 6.0f;
        offset.z = 16.0f;
        rotation.y = -rotation.y;
        pointListRPY(1, &rotation, offset.f, offset.f);
        base.x = player->unk544.x;
        base.y = player->unk544.y;
        base.z = player->unk544.z;
    } else {
        rotation.x = obj->segment.trans.rotation.x;
        rotation.y = -obj->segment.trans.rotation.y;
        rotation.z = 0;
        if (character->unk70 != 7) {
            if (player->manualPitch > 0) {
                rotation.y -= (player->manualPitch * 288) >> 8;
            } else {
                rotation.y -= (player->manualPitch * 288) >> 8;
            }
        } else {
            rotation.y -= player->manualPitch;
        }
        blend = 0.0f;
        if (player->manualPitch > 910) {
            blend = (player->manualPitch - 910) / (20.0f * 182.0444f);
        }
        if (player->manualPitch < -910) {
            blend = (-910 - player->manualPitch) / (20.0f * 182.0444f);
        }
        if (blend > 1.0f) {
            blend = 1.0f;
        }
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = points[3];
        rotation.y = -rotation.y;
        pointListRPY(1, &rotation, offset.f, offset.f);
        pointListRPY(1, &obj->segment.trans.rotation, points, base.f);
        base.x += obj->segment.trans.x_position;
        base.y += obj->segment.trans.y_position;
        base.z += obj->segment.trans.z_position;
    }
    target.x = base.x + offset.x;
    target.y = base.y + offset.y;
    target.z = base.z + offset.z;
    if (trackNearestIntersection(obj, &base, &target, &hit, 0x2000, 0)) {
        dx = base.x - hit.pos.x;
        dy = base.y - hit.pos.y;
        dz = base.z - hit.pos.z;
        if ((dx * dx) + (dy * dy) + (dz * dz) > 1024.0f) {
            target.x = hit.pos.x;
            target.y = hit.pos.y;
            target.z = hit.pos.z;
        } else {
            target.x = 0.0f;
            target.y = 0.0f;
            target.z = 32.0f;
            pointListRPY(1, &rotation, target.f, target.f);
            target.x += base.x;
            target.y += base.y;
            target.z += base.z;
        }
    }
    blend = 1.0f;
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), rate);
    }
    controlcam->trans.rotation.x = dAngle(controlcam->trans.rotation.x, 0x8000 - rotation.x, blend);
    controlcam->trans.rotation.y = dAngle(controlcam->trans.rotation.y, -rotation.y, blend);
    controlcam->trans.rotation.z = dAngle(controlcam->trans.rotation.z, rotation.z, blend);
    blend = 1.0f;
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), rate);
    }
    controlcam->trans.x_position =
        ((target.x - controlcam->trans.x_position) * blend) + controlcam->trans.x_position;
    controlcam->trans.y_position =
        ((target.y - controlcam->trans.y_position) * blend) + controlcam->trans.y_position;
    controlcam->trans.z_position =
        ((target.z - controlcam->trans.z_position) * blend) + controlcam->trans.z_position;
}

void cameraUpdateLobby(Object *obj, ControlPlayer *player, f32 updateRate) {
    D_800F6DC8_F79C8.position.x = obj->segment.trans.x_position;
    D_800F6DC8_F79C8.position.y = obj->segment.trans.y_position;
    D_800F6DC8_F79C8.position.z = obj->segment.trans.z_position;
    D_800F6DC8_F79C8.rotation.x = obj->segment.trans.rotation.x;
    D_800F6DC8_F79C8.rotation.y = obj->segment.trans.rotation.y;
    D_800F6DC8_F79C8.rotation.z = obj->segment.trans.rotation.z;
    D_800F6DC8_F79C8.flags = 0;
    lobbycamPosition((Camera *) &D_800F6DC8_F79C8, controlcam, updateRate, player->cameraSmooth);
}

void cameraUpdateSpline(Object *obj, ControlPlayer *player, f32 updateRate) {
    f32 x;
    f32 y;
    f32 z;
    f32 blend;
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    CameraFocus *focus;
    s32 pad;

    if (controlDkeys & 0xF00) {
        controlcam->unk3D = (controlcam->unk3D + 1) & 1;
    }
    focus = &D_800F6DC8_F79C8;
    focus->position.x = obj->segment.trans.x_position;
    focus->position.y = obj->segment.trans.y_position;
    focus->position.z = obj->segment.trans.z_position;
    focus->offset.x = 0.0f;
    focus->offset.y = 0.0f;
    focus->offset.z = -48.0f;
    if (controlcam->unk3D) {
        focus->rotation.x = obj->segment.trans.rotation.x;
        focus->rotation.y = obj->segment.trans.rotation.y;
        focus->rotation.z = obj->segment.trans.rotation.z;
        focus->flags = 0;
    } else {
        focus->flags = 2;
    }
    splinecamMovementCheck(player->splineNode, player->splineData, obj->segment.trans.x_position,
                           obj->segment.trans.y_position, obj->segment.trans.z_position);
    splinecamCameraPos(player->splineNode, player->splineData, focus, &x, &y, &z, &rotX, &rotY, &rotZ);
    blend = 1.0f;
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), updateRate);
    }
    controlcam->trans.rotation.x = dAngle(controlcam->trans.rotation.x, rotX, blend);
    controlcam->trans.rotation.y = dAngle(controlcam->trans.rotation.y, rotY, blend);
    controlcam->trans.rotation.z = dAngle(controlcam->trans.rotation.z, rotZ, blend);
    blend = 1.0f;
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), updateRate);
    }
    controlcam->trans.x_position += (x - controlcam->trans.x_position) * blend;
    controlcam->trans.y_position += (y - controlcam->trans.y_position) * blend;
    controlcam->trans.z_position += (z - controlcam->trans.z_position) * blend;
}

void cameraResolveTrackCollision(Vec3f *from, Vec3f *to, f32 height) {
    TrackIntersection hit;
    s32 i;
    s32 done;
    s32 x;
    s32 z;
    f32 minY;
    f32 maxY;
    f32 y;
    Vec3f pos;
    s32 mode;
    s32 count;
    TrackHeight **heights;

    pos.x = from->x;
    pos.y = from->y;
    pos.z = from->z;
    y = to->y;
    mode = 1;
    done = FALSE;
    do {
        if (!trackNearestIntersection(0, &pos, to, &hit, 0, 0)) {
            done = TRUE;
        } else if (mode != 2 && hit.obj != NULL && (hit.obj->behaviorId == 0x30 || hit.obj->behaviorId == 0x31)) {
            mode = 2;
            pos.x = hit.pos.x;
            pos.y = hit.pos.y;
            pos.z = hit.pos.z;
            to->y = hit.pos.y;
        } else {
            mode = 3;
            to->x = hit.pos.x;
            to->y = hit.pos.y;
            to->z = hit.pos.z;
            done = TRUE;
        }
    } while (!done);
    x = to->x;
    z = to->z;
    // The rounding-mode changes survive both conversions. The discarded test is inferred.
    if (x == z) {}
    count = trackCylinderHeights(to->x, to->z, -32000.0f, 32000.0f, 16.0f, 0xC00, 1, &heights);
    while (count--) {
        maxY = heights[count]->y + 1.0f;
        minY = heights[count]->y - 16.0f;
        if (minY < to->y && to->y < maxY) {
            to->y = minY;
        }
    }
    count = trackCylinderHeights(to->x, to->z, -32000.0f, 32000.0f, 16.0f, 0xC00, 0, &heights);
    while (count--) {
        maxY = heights[count]->y + 16.0f;
        minY = heights[count]->y - 1.0f;
        if (minY < to->y && to->y < maxY) {
            to->y = maxY;
        }
    }
    if (mode == 1) {
        count = trackCylinderHeights(to->x, to->z, -32000.0f, 32000.0f, 16.0f, 0xC00, 0, &heights);
        if (count) {
            done = FALSE;
            // Inferred from the parallel height search in overlay 53. Neither search sets done.
            for (i = 0; i < count && !done; i++) {
                if (heights[i]->y > from->y + height) {
                    done = FALSE;
                }
            }
        }
        if (to->y < y) {
            to->y = y;
        }
    }
}

/* Default player camera after the special camera modes have been ruled out. */
void cameraUpdateDefaultFollow(Object *obj, ControlPlayer *player, f32 updateRate) {
    s32 i;
    s32 count;
    s32 lowCeiling;
    s32 fixedPos;
    s32 aiming;
    s32 targeting;
    s32 follow;
    s32 manualYaw;
    s16 angle;
    s16 rotated;
    f32 distBlend;
    f32 farBlend;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    f32 height;
    f32 lerp;
    f32 pitchLerp;
    f32 offset[3];
    f32 pos[3];
    f32 params[9];
    f32 power;
    f32 temp;
    f32 diff;
    s16 yaw;
    s16 pitch;
    f32 prevDiff;
    TrackHeight **heights;
    CameraState *cam;
    Camera *camera;
    s32 pad;
    s32 delta;

    if (player->unk568 == 2 && (player->unk4 < -0.5f || player->unk4 > 0.5f)) {
        player->cameraRecentre = TRUE;
    } else if (player->unk4 < -0.75f || player->unk4 > 0.75f) {
        player->cameraRecentre = TRUE;
    }

    rotated = FALSE;
    aiming = controlKeys & 0x10;
    targeting = player->unk540_0;
    if (frontGetTargetControl(player->playerIndex)) {
        targeting = FALSE;
    }
    if (targeting || aiming) {
        player->cameraRecentre = TRUE;
    } else if (controlKeys & 1) {
        player->cameraYawOffset -= CONTROL_RATE((s32) updateRate << 8, (s32) updateRate * 307);
        rotated = TRUE;
        player->cameraRecentre = FALSE;
    } else if (controlKeys & 2) {
        player->cameraYawOffset += CONTROL_RATE((s32) updateRate << 8, (s32) updateRate * 307);
        rotated = TRUE;
        player->cameraRecentre = FALSE;
    }
    delta = updateRate;
    updateRate = delta; // whole frames only
    if (player->cameraYawOffset > 0x2000) {
        player->cameraYawOffset = 0x2000;
    }
    if (player->cameraYawOffset < -0x2000) {
        player->cameraYawOffset = -0x2000;
    }
    if (player->cameraRecentre) {
        if (aiming) {
            player->cameraYawOffset *= CONTROL_RATE(0.8f, 0.7651f);
        } else {
            player->cameraYawOffset *= CONTROL_RATE(0.95f, 0.9403f);
        }
        if (player->cameraYawOffset > -0x200 && player->cameraYawOffset < 0x200) {
            player->cameraYawOffset = 0;
        }
    }

    cam = &D_800F6E58_B1808[player->playerIndex & 3];
    if (player->surface->unk5 & player->unk532) {
        cam->ledgeBlend = 1.0f;
    }
    lerp = 1.0f;
    pitchLerp = 1.0f;
    // State 2 never reaches the character test below. Retail keeps it here and in sidekickUpdateHeightScale.
    if (player->unk568 == 2 || player->unk568 == 10) {
        cam->heightScale = (1.0f - Powerf(CONTROL_RATE(0.95f, 0.9403f), delta)) * (0.35f - cam->heightScale) + cam->heightScale;
    } else if (player->unk568 == 1 || (player->unk568 == 2 && player->character != 2)) {
        cam->heightScale = (1.0f - Powerf(CONTROL_RATE(0.95f, 0.9403f), delta)) * (0.6f - cam->heightScale) + cam->heightScale;
    } else {
        cam->heightScale = (1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), delta)) * (1.0f - cam->heightScale) + cam->heightScale;
    }

    if (player->cameraSmooth) {
        lerp = 1.0f - Powerf(CONTROL_RATE(0.98f, 0.976f), delta);
    }
    if (!targeting || player->unk568 == 6 || player->unk568 == 7 || player->unk568 == 8) {
        cam->aimBlend += (0.0f - cam->aimBlend) * lerp;
        if (cam->aimBlend < 0.05f) {
            cam->aimBlend = 0.0f;
        }
    } else {
        cam->aimBlend += (1.0f - cam->aimBlend) * lerp;
    }
    if (player->unk14A == 0) {
        cam->unk1C = (1.0f - Powerf(CONTROL_RATE(0.875f, 0.8519f), delta)) * (0.0f - cam->unk1C) + cam->unk1C;
        if (cam->unk1C < 0.01f) {
            cam->unk1C = 0.0f;
        }
    } else {
        cam->unk1C = (1.0f - Powerf(CONTROL_RATE(0.95f, 0.9403f), delta)) * (1.0f - cam->unk1C) + cam->unk1C;
    }
    if (player->unk19E == 0) {
        cam->unk20 = (1.0f - Powerf(CONTROL_RATE(0.97f, 0.9641f), delta)) * (0.0f - cam->unk20) + cam->unk20;
        if (cam->unk20 < 0.01f) {
            cam->unk20 = 0.0f;
        }
    } else {
        cam->unk20 = (1.0f - Powerf(CONTROL_RATE(0.98f, 0.976f), delta)) * (1.0f - cam->unk20) + cam->unk20;
    }
    if (player->unk1FB == 0) {
        cam->unk28 = (1.0f - Powerf(CONTROL_RATE(0.97f, 0.9641f), delta)) * (0.0f - cam->unk28) + cam->unk28;
        if (cam->unk28 < 0.01f) {
            cam->unk28 = 0.0f;
        }
    } else {
        cam->unk28 = (1.0f - Powerf(CONTROL_RATE(0.98f, 0.976f), delta)) * (1.0f - cam->unk28) + cam->unk28;
    }

    cameraSetCharacterHeights(player->character, cam->heightScale);
    camera = camGetPtr();
    camera->fov = cam->aimBlend * (1.0f - cam->unk1C) * 8.0f + 52.0f;

    for (i = 0; i < 9; i++) {
        params[i] = D_800A2C60_A3860[i];
    }
    if (cam->aimBlend != 0.0f) {
        for (i = 0; i < 9; i++) {
            params[i] += (D_800A2C84_A3884[i] - params[i]) * cam->aimBlend;
        }
    }
    if (cam->unk1C != 0.0f) {
        for (i = 0; i < 9; i++) {
            params[i] += (D_800A2CCC_A38CC[i] - params[i]) * cam->unk1C;
        }
    }
    if (cam->unk20 != 0.0f) {
        for (i = 0; i < 9; i++) {
            params[i] += (D_800A2CF0_A38F0[i] - params[i]) * cam->unk20;
        }
    }
    if (cam->unk28 != 0.0f) {
        for (i = 0; i < 9; i++) {
            params[i] += (D_800A2D14_A3914[i] - params[i]) * cam->unk28;
        }
    }

    dx = controlcam->trans.x_position - obj->segment.trans.x_position;
    dz = controlcam->trans.z_position - obj->segment.trans.z_position;
    dist = sqrtf((dx * dx) + (dz * dz));
    if (dist > 240.0f) {
        distBlend = 1.0f;
        farBlend = 1.0f;
    } else if (dist > 220.0f) {
        distBlend = 1.0f;
        farBlend = (dist - 220.0f) / 20.0f;
    } else if (dist > 200.0f) {
        distBlend = (dist - 200.0f) / 20.0f;
        farBlend = 0.0f;
    } else if (dist > 115.0f) {
        distBlend = 0.0f;
        farBlend = 0.0f;
    } else if (dist > 85.0f) {
        distBlend = (dist - 115.0f) / -30.0f;
        farBlend = 0.0f;
    } else {
        distBlend = 1.0f;
        farBlend = 0.0f;
    }
    player->cameraDistBlend += (distBlend - player->cameraDistBlend) * (1.0f - Powerf(CONTROL_RATE(0.75f, 0.7081f), delta));
    player->cameraFarBlend += (farBlend - player->cameraFarBlend) * (1.0f - Powerf(CONTROL_RATE(0.75f, 0.7081f), delta));

    height = params[4];
    radius = params[3];
    cameraApplyOverride(player->playerIndex, &radius, &height, &fixedPos, pos, &follow, player->cameraSmooth, delta);
    if (player->unk186) {
        pos[0] = controlcam->trans.x_position;
        pos[1] = controlcam->trans.y_position;
        pos[2] = controlcam->trans.z_position;
        fixedPos = TRUE;
    }

    if (aiming || targeting || !player->cameraSmooth || player->cameraFarBlend > 0.05f || cam->unk1C != 0.0f ||
        player->unk568 == 6 || player->unk568 == 7 || player->unk568 == 8 || player->unk568 == 12 ||
        ((player->cameraYawOffset != 0 || rotated) && follow && !player->cameraRecentre)) {
        if (aiming && !targeting) {
            temp = CONTROL_RATE(0.125f, 0.1481f);
        } else {
            temp = params[5];
        }
        if (player->cameraSmooth) {
            lerp = 1.0f - Powerf(1.0f - temp, delta);
        }
        if ((player->character & 3) == 3) {
            angle = 0x8000 - player->unk128;
        } else {
            angle = 0x8000 - obj->segment.trans.rotation.y_rotation;
        }
        if (follow) {
            angle += player->cameraYawOffset;
        }
        player->cameraYaw = dAngle(player->cameraYaw, angle, lerp);
    } else {
        player->cameraYaw = 0x8000 - Arctanf(dx, dz);
    }

    if (!fixedPos) {
        if (cam->aimBlend != 0.0f || (rotated && follow)) {
            height += (params[4] - height) * cam->aimBlend;
            radius = params[3];
        } else {
            power = Powerf(1.0f - player->cameraDistBlend, delta);
            dist += (params[3] - dist) * (1.0f - power);
            radius = cam->radiusScale * dist;
        }
        pos[0] = (Sinf(player->cameraYaw) * radius) + obj->segment.trans.x_position;
        pos[1] = obj->segment.trans.y_position + height;
        pos[2] = obj->segment.trans.z_position - (Cosf(player->cameraYaw) * radius);
    }
    if (player->unk568 == 8 || (player->unk568 == 3 && cam->aimBlend == 0.0f)) {
        if (player->groundY < obj->segment.trans.y_position) {
            pos[1] += player->groundY - obj->segment.trans.y_position;
        }
    }

    CONTROL_CAMERA->unk49 = levelGetCamera() + 1;
    if (CONTROL_CAMERA->unk49 == 1 && !fixedPos) {
        offset[0] = 0.0f;
        offset[1] = 40.0f;
        offset[2] = 0.0f;
        pointListRPY(1, &obj->segment.trans.rotation, offset, offset);
        offset[0] += obj->segment.trans.x_position;
        offset[1] += obj->segment.trans.y_position;
        offset[2] += obj->segment.trans.z_position;
        if (player->unk568 == 8 || player->unk568 == 6 || player->unk568 == 7) {
            offset[1] += 60.0f;
        } else if (player->unk1FB) {
            offset[1] = obj->segment.trans.y_position;
        }
        cameraResolveTrackCollision((Vec3f *) offset, (Vec3f *) pos, height);
    } else if (CONTROL_CAMERA->unk49 == 2 && !fixedPos) {
        lowCeiling = FALSE;
        count = trackCylinderHeights(pos[0], pos[2], -32000.0f, 32000.0f, 16.0f, 0xC00, 0, &heights);
        if (count > 0) {
            prevDiff = 32767.0f;
            count--;
            for (i = 0; i < count && pos[1] < heights[i]->y; i++) {}
            if (i > 0) {
                prevDiff = pos[1] - heights[i]->y;
                if (prevDiff < 0.0f) {
                    prevDiff = -prevDiff;
                }
                i--;
            }
            diff = pos[1] - heights[i]->y;
            if (diff < 0.0f) {
                diff = -diff;
            }
            if (diff < prevDiff) {
                if (diff > 128.0f) {
                    lowCeiling = TRUE;
                }
                pos[1] = heights[i]->y + height;
            } else {
                if (prevDiff > 128.0f) {
                    lowCeiling = TRUE;
                }
                pos[1] = heights[i + 1]->y + height;
            }
        }
        if (player->cameraSmooth) {
            lerp = 1.0f - Powerf(CONTROL_RATE(0.95f, 0.9403f), delta);
        }
        if (lowCeiling) {
            cam->radiusScale += (0.15f - cam->radiusScale) * lerp;
        } else {
            cam->radiusScale += (1.0f - cam->radiusScale) * lerp;
        }
    }

    temp = params[8];
    if (player->cameraSmooth) {
        lerp = 1.0f - Powerf(1.0f - temp, delta);
    }
    controlcam->trans.x_position = (pos[0] - controlcam->trans.x_position) * lerp + controlcam->trans.x_position;
    controlcam->trans.y_position = (pos[1] - controlcam->trans.y_position) * lerp + controlcam->trans.y_position;
    controlcam->trans.z_position = (pos[2] - controlcam->trans.z_position) * lerp + controlcam->trans.z_position;
    CONTROL_CAMERA->unk18.x = controlcam->trans.x_position;
    CONTROL_CAMERA->unk18.y = controlcam->trans.y_position;
    CONTROL_CAMERA->unk18.z = controlcam->trans.z_position;

    manualYaw = player->manualYaw;
    angle = manualYaw - player->prevManualYaw;
    if (angle < 0) {
        angle = -angle;
    }
    if (player->turning) {
        if (angle < 0x500) {
            player->turnTimer--;
        } else {
            player->turnTimer = 5;
        }
        if (player->turnTimer == 0) {
            player->turning = FALSE;
        }
    } else {
        if (angle > 0x680) {
            player->turnTimer--;
        } else {
            player->turnTimer = 5;
        }
        if (player->turnTimer == 0) {
            player->turning = TRUE;
        }
    }
    player->prevManualYaw = manualYaw;
    if (player->turning || targeting || player->unk568 == 10) {
        if (player->cameraSmooth) {
            lerp = 1.0f - Powerf(CONTROL_RATE(0.75f, 0.7081f), delta);
        }
        player->cameraSideOffset *= lerp;
    } else {
        if (player->cameraSmooth) {
            lerp = 1.0f - Powerf(CONTROL_RATE(0.995f, 0.994f), delta);
        }
        if (player->unk569) {
            player->cameraSideOffset += (50.0f - player->cameraSideOffset) * lerp;
        } else {
            player->cameraSideOffset += (-50.0f - player->cameraSideOffset) * lerp;
        }
    }

    dx = controlcam->trans.x_position - obj->segment.trans.x_position;
    dz = controlcam->trans.z_position - obj->segment.trans.z_position;
    dist = sqrtf((dx * dx) + (dz * dz));
    if (dist < 90.0f) {
        distBlend = 0.0f;
    } else if (dist < 140.0f) {
        distBlend = (dist - 90.0f) / 50.0f;
    } else {
        distBlend = 1.0f;
    }
    offset[0] = params[0];
    offset[1] = params[1];
    offset[2] = params[2] + (player->cameraSideOffset * distBlend);
    pointListRPY(1, &obj->segment.trans.rotation, offset, offset);
    dx = controlcam->trans.x_position - (offset[0] + obj->segment.trans.x_position);
    dy = controlcam->trans.y_position - (offset[1] + obj->segment.trans.y_position);
    dz = controlcam->trans.z_position - (offset[2] + obj->segment.trans.z_position);
    if (!(player->surface->unk5 & player->unk532) && cam->unk1C == 0.0f && cam->aimBlend == 0.0f &&
        player->unk568 != 4 && player->groundY < obj->segment.trans.y_position &&
        obj->segment.trans.y_position - player->groundY < 108.0f) {
        cam->ledgeBlend += (1.0f - cam->ledgeBlend) * (1.0f - Powerf(CONTROL_RATE(0.95f, 0.9403f), delta));
    } else {
        cam->ledgeBlend *= Powerf(CONTROL_RATE(0.95f, 0.9403f), delta);
    }
    dy += (obj->segment.trans.y_position - player->groundY) * cam->ledgeBlend;

    yaw = 0x8000 - Arctanf(dx, dz);
    dist = sqrtf((dx * dx) + (dz * dz));
    pitch = Arctanf(dy, dist);
    temp = params[6];
    if (player->cameraSmooth) {
        lerp = 1.0f - Powerf(1.0f - temp, delta);
        temp = params[7];
        pitchLerp = 1.0f - Powerf(1.0f - temp, delta);
    }
    controlcam->trans.rotation.y_rotation = dAngle(controlcam->trans.rotation.y_rotation, yaw, lerp);
    controlcam->trans.rotation.x_rotation = dAngle(controlcam->trans.rotation.x_rotation, pitch, pitchLerp);
    controlcam->trans.rotation.z_rotation = dAngle(controlcam->trans.rotation.z_rotation, 0, lerp);

    dx = obj->segment.trans.x_position - controlcam->trans.x_position;
    dz = obj->segment.trans.z_position - controlcam->trans.z_position;
    radius = (dx * dx) + (dz * dz);
    dist = sqrtf(radius);
    if (radius < 1024.0f) {
        if (radius != 0.0f) {
            radius = 32.0f / sqrtf(radius) - 1.0f;
            dx *= radius;
            dz *= radius;
        }
        objMoveXYZ(obj, dx, 0.0f, dz);
    }
}

void cameraTopDown(Object *obj, ControlPlayer *player, f32 updateRate) {
    s32 delta;
    s32 i;
    f32 y;

    if (controlKeys & 8) {
        controlcam->unk3D -= (s32) updateRate;
        if (controlcam->unk3D > 80) {
            controlcam->unk3D = 0;
        }
    }
    delta = updateRate;
    if (controlKeys & 4) {
        controlcam->unk3D += delta;
        if (controlcam->unk3D > 80) {
            controlcam->unk3D = 80;
        }
    }
    y = obj->segment.trans.y_position + (512.0f * (controlcam->unk3D + 40) * 0.025f);
    controlcam->trans.x_position = obj->segment.trans.x_position;
    for (i = delta; i > 0; i--) {
        controlcam->trans.y_position += (y - controlcam->trans.y_position) * 0.1f;
    }
    controlcam->trans.z_position = obj->segment.trans.z_position;
    controlcam->trans.rotation.x = 0;
    controlcam->trans.rotation.y = 0x4000;
    controlcam->trans.rotation.z = 0;
}

void cameraInitPlayerView(Object *obj, ControlPlayer *player) {
    s32 i;

    controlcam = camGetPtr();
    controlcam->trans.rotation.z = 0;
    controlcam->trans.rotation.y = 0;
    controlcam->trans.rotation.x = 0;
    controlcam->unk28 = 48.0f;
    controlcam->unk3D = 0;
    CONTROL_CAMERA->unk44[0] = 255;
    CONTROL_CAMERA->unk44[1] = 255;
    CONTROL_CAMERA->unk44[2] = 255;
    CONTROL_CAMERA->unk44[3] = 255;
    controlcam->unk40 = 0.0f;
    controlcam->unk24 = 150.0f;
    controlcam->unk28 = 40.0f;
    controlcam->trans.y_position = obj->segment.trans.y_position + 80.0f;
    CONTROL_CAMERA->unk18.x = controlcam->trans.x_position;
    CONTROL_CAMERA->unk18.y = controlcam->trans.y_position;
    CONTROL_CAMERA->unk18.z = controlcam->trans.z_position;
    CONTROL_CAMERA->unk49 = 1;
    if (player->playerIndex >= 0 && player->playerIndex < 4) {
        D_800F6E58_B1808[player->playerIndex].overrideObj = NULL;
        D_800F6E58_B1808[player->playerIndex].heightOffset = 0.0f;
        D_800F6E58_B1808[player->playerIndex].radiusOffset = 0.0f;
        D_800F6E58_B1808[player->playerIndex].radiusScale = 1.0f;
        D_800F6E58_B1808[player->playerIndex].heightScale = 1.0f;
        D_800F6E58_B1808[player->playerIndex].aimBlend = 0.0f;
        D_800F6E58_B1808[player->playerIndex].unk1C = 0.0f;
        D_800F6E58_B1808[player->playerIndex].unk20 = 0.0f;
        D_800F6E58_B1808[player->playerIndex].ledgeBlend = 1.0f;
        D_800F6E58_B1808[player->playerIndex].unk28 = 0.0f;
    }
    player->cameraSmooth = FALSE;
    for (i = 0; i < 8; i++) {
        cameraUpdatePlayerView(obj, player, 1.0f);
    }
    player->cameraSmooth = TRUE;
}

void cameraAddOverrideObject(Object *obj) {
    if (D_800A2D38_A3938 < 24) {
        D_800F6DF8_B17A8[D_800A2D38_A3938++] = obj;
    }
}

void cameraDeleteOverrideObject(Object *obj) {
    s32 i;
    s32 index;

    i = 0;
    index = -1;
    for (; i < D_800A2D38_A3938; i++) {
        if (D_800F6DF8_B17A8[i] == obj) {
            index = i;
        }
    }
    if (index != -1) {
        for (i = index; i < D_800A2D38_A3938 - 1; i++) {
            D_800F6DF8_B17A8[i] = D_800F6DF8_B17A8[i + 1];
        }
        D_800A2D38_A3938--;
    }
}

void cameraUpdateOverrideArea(s32 playerIndex, f32 x, f32 y, f32 z) {
    CameraState *cam;
    CameraOverride *override;
    f32 radius;
    f32 dx;
    f32 dz;
    s32 i;

    if (playerIndex >= 0 && playerIndex < 4) {
        cam = &D_800F6E58_B1808[playerIndex];
        if (cam->overrideObj != NULL) {
            override = cam->override;
            if (override != NULL) {
                radius = override->leaveRadius;
                radius *= radius;
                dx = cam->overrideObj->segment.trans.x_position - x;
                dz = cam->overrideObj->segment.trans.z_position - z;
                if ((dx * dx) + (dz * dz) > radius) {
                    cam->overrideObj = NULL;
                } else if ((override->flags & CAMERA_OVERRIDE_LEAVE_Y) &&
                           (y < override->leaveMinY || y > override->leaveMaxY)) {
                    cam->overrideObj = NULL;
                }
            }
        }
        if (cam->overrideObj == NULL) {
            for (i = 0; i < D_800A2D38_A3938; i++) {
                override = (CameraOverride *) D_800F6DF8_B17A8[i]->racer;
                radius = override->enterRadius;
                radius *= radius;
                dx = D_800F6DF8_B17A8[i]->segment.trans.x_position - x;
                dz = D_800F6DF8_B17A8[i]->segment.trans.z_position - z;
                if ((dx * dx) + (dz * dz) < radius) {
                    cam->overrideObj = D_800F6DF8_B17A8[i];
                    cam->override = override;
                    if ((override->flags & CAMERA_OVERRIDE_ENTER_Y) &&
                        (y < override->enterMinY || y > override->enterMaxY)) {
                        cam->overrideObj = NULL;
                    }
                }
            }
        }
    }
}

void cameraApplyOverride(s32 playerIndex, f32 *radius, f32 *height, s32 *fixedPos, f32 *pos, s32 *follow, s32 smooth,
                         s32 delta) {
    s32 pad0;
    f32 heightOffset;
    f32 radiusOffset;
    f32 blend;
    CameraOverride *override;
    CameraState *cam;

    *fixedPos = FALSE;
    *follow = TRUE;
    if (playerIndex >= 0 && playerIndex < 4) {
        cam = &D_800F6E58_B1808[playerIndex];
        heightOffset = 0.0f;
        radiusOffset = 0.0f;
        if (cam->overrideObj != NULL) {
            override = cam->override;
            if (override != NULL) {
                if (override->flags & CAMERA_OVERRIDE_HEIGHT) {
                    heightOffset += override->heightOffset;
                }
                if (override->flags & CAMERA_OVERRIDE_RADIUS) {
                    radiusOffset += override->radiusOffset;
                }
                if (override->flags & CAMERA_OVERRIDE_POSITION) {
                    *fixedPos = TRUE;
                    pos[0] = override->position[0];
                    pos[1] = override->position[1];
                    pos[2] = override->position[2];
                }
                if (!(override->flags & CAMERA_OVERRIDE_FOLLOW)) {
                    *follow = FALSE;
                }
            }
        }
        blend = 1.0f;
        if (smooth) {
            blend = 1.0f - Powerf(CONTROL_RATE(0.9f, 0.8812f), delta);
        }
        cam->heightOffset += (heightOffset - cam->heightOffset) * blend;
        cam->radiusOffset += (radiusOffset - cam->radiusOffset) * blend;
        *height += cam->heightOffset;
        *radius += cam->radiusOffset;
    }
}

void cameraSetCharacterHeights(s32 character, f32 scale) {
    character &= 3;
    D_800A2C60_A3860[1] = D_800A2C20_A3820[character] * scale;
    D_800A2C84_A3884[1] = D_800A2C30_A3830[character] * scale;
    D_800A2CCC_A38CC[1] = D_800A2C50_A3850[character] * scale;
    D_800A2C60_A3860[4] = D_800A2BE0_A37E0[character] * scale;
    D_800A2C84_A3884[4] = D_800A2BF0_A37F0[character] * scale;
    D_800A2CA8_A38A8[1] = D_800A2C00_A3800[character] * scale;
    D_800A2CCC_A38CC[4] = D_800A2C10_A3810[character] * scale;
}

// func_setting_floyd_height
void sidekickUpdateHeightScale(Object *obj, ControlSidekick *data, s32 updateRate) {
    f32 height;
    f32 blend;
    ControlPlayer *player;

    if (data->owner != NULL) {
        player = (ControlPlayer *) data->owner->racer;
        // As in the default camera, retail repeats the state 2 test in the second arm.
        if (player->unk568 == 2 || player->unk568 == 10) {
            height = 0.5f;
            blend = CONTROL_RATE(0.95f, 0.940304f);
        } else if (player->unk568 == 1 || (player->unk568 == 2 && player->character != 2)) {
            height = 0.75f;
            blend = CONTROL_RATE(0.95f, 0.940304f);
        } else {
            height = 1.0f;
            blend = CONTROL_RATE(0.875f, 0.851941f);
        }
        sidekickHeight += (height - sidekickHeight) * (1.0f - Powerf(blend, updateRate));
    }
}

void sidekickInit(Object *obj, SidekickEntry *entry) {
    ControlSidekick *data;

    data = (ControlSidekick *) obj->racer;
    data->owner = entry->owner;
    sidekickHeight = 1.0f;
    sidekickFindFollowPosition(obj, &data->target.x, &data->target.y, &data->target.z, 0);
    objMoveXYZnocheck();
    objMoveXYZ(obj, data->target.x - obj->segment.trans.x_position, data->target.y - obj->segment.trans.y_position,
               data->target.z - obj->segment.trans.z_position);
    data->unk18 = 0;
    data->unk1A = 0;
    hitInitObjectHit(obj, -1, 1, 2, 0, 0, 0, 125.0f, 125.0f, 1.0f, 1.0f, 17);
    data->pos.x = obj->segment.trans.x_position;
    data->pos.y = obj->segment.trans.y_position;
    data->pos.z = obj->segment.trans.z_position;
    data->cursorX = 0.0f;
    data->cursorY = 0.0f;
    data->cooperative = cooperativeGame;
    obj->unk88 = 1;
}

void sidekickControl(Object *obj, s32 updateRate) {
    TrackIntersect hit;
    s32 hitIndex;
    ControlSidekick *sidekick;
    TrackBlockDim *dim;
    ControlPlayer *player;
    Object *effect;
    Camera *camera;
    f32 z;
    f32 y;
    f32 x;
    Vec3f vec;
    Vec3f offset;
    s32 i;
    f32 blend;
    f32 radius;
    f32 updateRateF;
    f32 accel;
    f32 dirX;
    f32 dirY;
    f32 dirZ;
    f32 dot;
    f32 turnPitch;
    f32 length;
    f32 speedPitch;
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 block;
    s32 temp;
    s32 lastTime;
    Vec3f *dir;
    s16 pad;
    s16 angle;
    s16 yaw;
    s16 pitch;
    s16 surface;
    u8 volume;

    updateRateF = updateRate;
    sidekick = (ControlSidekick *) obj->racer;
    if (sidekick->owner == NULL) {
        return;
    }
    player = (ControlPlayer *) sidekick->owner->racer;
    D_800F6DE8_B1798 = sidekick->tiltList;
    if (player->unk10D == 0 && !multiPlayerGame) {
        if (!cooperativeGame) {
            if (joyGetPressed(1) & START_BUTTON) {
                cooperativeGame = TRUE;
                sidekick->cooperative = TRUE;
            }
        } else if (joyGetPressed(1) & START_BUTTON) {
            cooperativeGame = FALSE;
            sidekick->cooperative = FALSE;
        }
    }
    if (sidekick->cooperative) {
        controlReadJoypad(1);
    } else if (player->unk10D & 1) {
        if (player->unk10D != 1) {
            controlDisableJoypad(1);
        }
        controlReadJoypad(((ControlPlayer *) sidekick->owner->racer)->playerIndex);
    }
    controlDisableJoypad(0);

    sidekick->unk18 += updateRate * CONTROL_RATE(0x100, 307);
    sidekick->unk1A += updateRate * 0x4800;
    sidekick->pos.x = sidekick->target.x;
    sidekick->pos.y = sidekick->target.y;
    sidekick->pos.z = sidekick->target.z;
    if (!(player->unk10D & 1)) {
        sidekickUpdateHeightScale(obj, sidekick, updateRate);
        sidekickFindFollowPosition(obj, &x, &y, &z, updateRate);
        if (sidekick->fade == 0) {
            blend = 1.0f;
        } else {
            blend = 1.0f - Powerf(CONTROL_RATE(0.925f, 0.910689f), updateRate);
        }
        sidekick->target.x += (x - sidekick->target.x) * blend;
        sidekick->target.y += (y - sidekick->target.y) * blend;
        sidekick->target.z += (z - sidekick->target.z) * blend;
        sidekick->bobX = 1.5f;
        sidekick->bobY = 3.0f;
        if (sidekick->fade != 0) {
            obj->segment.trans.flags &= ~0x400;
        }
    } else {
        obj->segment.trans.flags |= 0x400;
        blend = 1.0f - Powerf(CONTROL_RATE(0.9f, 0.881234f), updateRate);
        temp = controlAbsXjoy;
        if (temp > 12) {
            if (temp > 65) {
                temp = 65;
            }
            temp = CONTROL_RATE((12 - temp) << 3, (12 - temp) * 10);
        } else if (temp < -12) {
            if (temp < -65) {
                temp = -65;
            }
            temp = -CONTROL_RATE((temp + 12) << 3, (temp + 12) * 10);
        } else {
            temp = 0;
        }
        sidekick->yawVel += (s32) ((temp - sidekick->yawVel) * blend);
        if (temp == 0 && sidekick->yawVel > -18 && sidekick->yawVel < 18) {
            sidekick->yawVel = 0;
        }
        sidekick->rotation.x += sidekick->yawVel * updateRate;
        temp = controlAbsYjoy;
        if (temp > 12) {
            if (temp > 65) {
                temp = 65;
            }
            temp = (temp - 12) * CONTROL_RATE(6, 8);
        } else if (temp < -12) {
            if (temp < -65) {
                temp = -65;
            }
            temp = (temp + 12) * CONTROL_RATE(6, 8);
        } else {
            temp = 0;
        }
        sidekick->pitchVel += (s32) ((temp - sidekick->pitchVel) * blend);
        if (temp == 0 && sidekick->pitchVel > -18 && sidekick->pitchVel < 18) {
            sidekick->pitchVel = 0;
        }
        sidekick->rotation.y += sidekick->pitchVel * updateRate;
        if (sidekick->rotation.y > 0x4000) {
            sidekick->rotation.y = 0x4000;
        }
        if (sidekick->rotation.y < -0x4000) {
            sidekick->rotation.y = -0x4000;
        }
        if (player->unk10D == 3) {
            sidekick->rotation.y -= (sidekick->rotation.y * updateRate) >> 3;
        }
        sidekick->rotation.z = dAngle(sidekick->rotation.z, sidekick->yawVel * -20,
                                      1.0f - Powerf(CONTROL_RATE(0.95f, 0.940304f), updateRate));
        obj->segment.trans.rotation.z = sidekick->rotation.z;
        obj->segment.trans.rotation.y = sidekick->rotation.y;
        obj->segment.trans.rotation.x = sidekick->rotation.x;
        effect = (Object *) player->chargeGlow;
        camera = camGetPtr();
        camUseShake();
        if (controlKeys & A_BUTTON) {
            sidekick->forwardAccel += updateRate * CONTROL_RATE(0.02f, 0.024f);
            if (sidekick->forwardAccel > 1) {
                sidekick->forwardAccel = 1;
            }
        } else {
            sidekick->forwardAccel = 0.0f;
        }
        if (controlKeys & B_BUTTON) {
            sidekick->reverseAccel += updateRate * CONTROL_RATE(0.02f, 0.024f);
            if (sidekick->reverseAccel > 1) {
                sidekick->reverseAccel = 1;
            }
        } else {
            sidekick->reverseAccel = 0.0f;
        }
        accel = (sidekick->forwardAccel - sidekick->reverseAccel) * updateRateF;
        vec.f[0] = 0.0f;
        vec.f[1] = 0.0f;
        vec.f[2] = accel;
        mathOneFloatPY(&sidekick->rotation, &vec);
        if (accel != 0.0f) {
            sidekick->direction.x *= sidekick->speed;
            sidekick->direction.y *= sidekick->speed;
            sidekick->direction.z *= sidekick->speed;
            x = vec.f[0] + sidekick->direction.x;
            y = vec.f[1] + sidekick->direction.y;
            z = vec.f[2] + sidekick->direction.z;
            dir = &sidekick->direction;
            blend = 1.0f - Powerf(CONTROL_RATE(0.8f, 0.74f), updateRate);
            dir->x += (x - dir->x) * blend;
            dir->y += (y - dir->y) * blend;
            dir->z += (z - dir->z) * blend;
            sidekick->speed = sqrtf((dir->f[0] * dir->f[0]) + (dir->f[1] * dir->f[1]) + (dir->f[2] * dir->f[2]));
            if (sidekick->speed > 0.0f) {
                dir->x /= sidekick->speed;
                dir->y /= sidekick->speed;
                dir->z /= sidekick->speed;
                if (sidekick->speed > CONTROL_RATE(8.0f, 9.6f)) {
                    sidekick->speed = CONTROL_RATE(8.0f, 9.6f);
                }
            }
        } else {
            sidekick->speed *= Powerf(CONTROL_RATE(0.98f, 0.976048f), updateRate);
            if (sidekick->speed < CONTROL_RATE(.1f, 0.12f)) {
                sidekick->speed = 0.0f;
            }
        }
        if (sidekick->slideTimer != 0) {
            if (sidekick->speed > CONTROL_RATE(2.0f, 2.4f)) {
                sidekick->speed -= CONTROL_RATE(0.5f, 0.6f) * updateRate;
                if (sidekick->speed < CONTROL_RATE(2.0f, 2.4f)) {
                    sidekick->speed = CONTROL_RATE(2.0f, 2.4f);
                }
            }
        } else if (sidekick->bounced) {
            sidekick->speed *= 0.5f;
        }
        obj->segment.unk1C = sidekick->direction.x * sidekick->speed;
        obj->segment.unk20 = sidekick->direction.y * sidekick->speed;
        obj->segment.unk24 = sidekick->direction.z * sidekick->speed;
        sidekick->target.x += obj->segment.unk1C * updateRateF;
        sidekick->target.y += obj->segment.unk20 * updateRateF;
        sidekick->target.z += obj->segment.unk24 * updateRateF;
        blend = Powerf(CONTROL_RATE(0.95f, 0.940304f), updateRate);
        sidekick->bobX *= blend;
        if (sidekick->speed > 0.0f) {
            sidekick->bobY *= blend;
        } else {
            sidekick->bobY += (3.0f - sidekick->bobY) * (1.0f - blend);
        }
        if (player->unk10D == 1) {
            lastTime = sidekick->timeLeft;
            i = updateRate;
            while (sidekick->timeLeft > 0 && i--) {
                robotTime++;
                sidekick->timeLeftTick--;
                if (sidekick->timeLeftTick <= 0) {
                    sidekick->timeLeft--;
                    sidekick->timeLeftTick = CONTROL_RATE(6, 5);
                }
            }
            if (sidekick->timeLeft < 0) {
                sidekick->timeLeft = 0;
            }
            if (sidekick->timeLeft <= 100) {
                for (i = 1; i <= 10; i++) {
                    if (sidekick->timeLeft <= i * 10 && lastTime > i * 10) {
                        amSndPlay(i + 0x15F, NULL);
                        break;
                    }
                }
            }
        }
        if (player->unk10D == 1 && sidekick->timeLeft == 0) {
            amSndPlay(0x15F, NULL);
            player->unk10D = 3;
        }
    }

    if (sidekick->fade == 0) {
        sidekick->slideTimer = 0;
        sidekick->bounced = 0;
        sidekick->yawVel = 0;
        sidekick->pitchVel = 0;
        sidekick->speed = 0.0f;
        sidekick->forwardAccel = 0.0f;
        sidekick->reverseAccel = 0.0f;
        sidekick->direction.x = 0.0f;
        sidekick->direction.y = 0.0f;
        sidekick->direction.z = 0.0f;
        sidekick->pos.x = sidekick->target.x;
        sidekick->pos.y = sidekick->target.y;
        sidekick->pos.z = sidekick->target.z;
        if (!(player->unk10D & 1)) {
            obj->segment.trans.flags &= ~0x400;
        }
    } else if (player->unk10D & 1) {
        radius = OBJ_HEADER(obj)->collision->radius;
        surface = OBJ_HEADER(obj)->collision->surface;
        sidekick->bounced = 0;
        trackMakePolylist(1, &sidekick->pos, &sidekick->target, &radius, 0x8E002000, 0, 0);
        if (trackGetPlayerIntersect(obj, 0, &sidekick->pos, &sidekick->target, &radius, 0, (u16 *) &surface, &hit,
                                    1, &hitIndex, &offset)) {
            dirX = -sidekick->direction.x;
            dirY = -sidekick->direction.y;
            dirZ = -sidekick->direction.z;
            dot = (dirX * hit.normal.x) + (dirY * hit.normal.y) + (hit.normal.f[2] * dirZ);
            if (hitIndex >= 0) {
                dirZ = hit.normal.f[2];
                dirX = hit.normal.f[0];
                angle = (s16) Arctanf(hit.normal.f[1], sqrtf((dirZ * dirZ) + (dirX * dirX))) - 0x4000;
                dirX = hit.normal.f[0];
                dirY = Sinf(angle);
                dirZ = hit.normal.f[2];
                length = sqrtf((dirX * dirX) + (dirY * dirY) + (dirZ * dirZ));
                sidekick->direction.x = dirX / length;
                sidekick->direction.y = dirY / length;
                sidekick->direction.z = dirZ / length;
                sidekick->speed = CONTROL_RATE(8.0f, 9.6f);
            } else if (sidekick->slideTimer == 0 && sidekick->speed >= CONTROL_RATE(2.0f, 2.4f) &&
                       (dot < -0.2f || dot > 0.2f)) {
                sidekick->direction.x = (hit.normal.f[0] * (2.0f * dot)) - dirX;
                sidekick->direction.y = (hit.normal.f[1] * (2.0f * dot)) - dirY;
                sidekick->direction.z = (hit.normal.f[2] * (2.0f * dot)) - dirZ;
                sidekick->shake = sidekick->speed * CONTROL_RATE(2.5f, 2.0833333f);
                camera->shake.x = hit.normal.f[0] * sidekick->shake;
                camera->shake.y = hit.normal.f[1] * sidekick->shake;
                camera->shake.z = hit.normal.f[2] * sidekick->shake;
                sidekick->bounced = 1;
            } else {
                x = (hit.normal.f[1] * sidekick->direction.z) - (hit.normal.f[2] * sidekick->direction.f[1]);
                y = (hit.normal.z * sidekick->direction.f[0]) - (sidekick->direction.f[2] * hit.normal.x);
                z = (hit.normal.x * sidekick->direction.f[1]) - (sidekick->direction.f[0] * hit.normal.y);
                sidekick->direction.x = (y * hit.normal.f[2]) - (hit.normal.f[1] * z);
                sidekick->direction.y = (z * hit.normal.f[0]) - (hit.normal.f[2] * x);
                sidekick->direction.z = (x * hit.normal.f[1]) - (hit.normal.f[0] * y);
                obj->segment.trans.x_position = sidekick->target.x - (hit.normal.x * radius);
                obj->segment.trans.y_position = sidekick->target.y - (hit.normal.y * radius);
                obj->segment.trans.z_position = sidekick->target.z - (hit.normal.z * radius);
                pitch = obj->segment.trans.rotation.y;
                yaw = obj->segment.trans.rotation.x;
                obj->segment.trans.rotation.x = Arctanf(hit.normal.x, hit.normal.z);
                obj->segment.trans.rotation.y =
                    Arctanf(sqrtf((hit.normal.z * hit.normal.z) + (hit.normal.x * hit.normal.x)), hit.normal.y);
                obj->unk84 = 1;
                partUpdateTriggers(obj, updateRate);
                obj->segment.trans.rotation.y = pitch;
                obj->segment.trans.rotation.x = yaw;
                sidekick->slideTimer += updateRate;
            }
        } else {
            sidekick->slideTimer = 0;
            sidekick->bounced = 0;
        }
        vec.f[0] = 0.0f;
        vec.f[1] = 0.0f;
        vec.f[2] = 1.0f;
        mathOneFloatPY(&sidekick->rotation, &vec);
        effect->segment.trans.x_position = vec.f[0] + sidekick->target.x;
        effect->segment.trans.y_position = vec.f[1] + sidekick->target.y;
        effect->segment.trans.z_position = vec.f[2] + sidekick->target.z;
        dirX = sidekick->slideTimer * CONTROL_RATE(4.0f, 4.7619047f);
        if (dirX > 200.0f) {
            dirX = 200.0f;
        }
        sidekick->slideAnim += (dirX - sidekick->slideAnim) * (1.0f - Powerf(CONTROL_RATE(0.95f, 0.940304f), updateRate));
        OBJ_ANIM(effect) = sidekick->slideAnim;
    }

    sidekick->fade += updateRate * 4;
    if (sidekick->fade > 255) {
        sidekick->fade = 255;
    }
    obj->segment.trans.x_position = (Sinf(sidekick->unk18 * 2) * sidekick->bobX) + sidekick->target.x;
    obj->segment.trans.y_position = (Sinf(sidekick->unk18) * sidekick->bobY) + sidekick->target.y;
    obj->segment.trans.z_position = sidekick->target.z;
    if (sidekick->cooperative || (player->unk10D & 1)) {
        sidekickUpdateAimAndFire(obj, sidekick, player->unk10D, updateRate);
    } else {
        if (sidekick->owner != NULL) {
            if ((player->character & 3) == 2 || player->unk568 == 2) {
                temp = 0;
            } else {
                temp = sidekick->owner->segment.trans.rotation.z;
            }
            // This follow path uses 0.089311 in PAL, unlike the steering path above.
            blend = 1.0f - Powerf(CONTROL_RATE(0.9f, 0.089311f), updateRate);
            obj->segment.trans.rotation.x =
                dAngle(obj->segment.trans.rotation.x, sidekick->owner->segment.trans.rotation.x + 0x8000, blend);
            obj->segment.trans.rotation.y =
                dAngle(obj->segment.trans.rotation.y, -sidekick->owner->segment.trans.rotation.y, blend);
            obj->segment.trans.rotation.z = dAngle(obj->segment.trans.rotation.z, temp, blend);
        }
        sidekick->rotation.x = obj->segment.trans.rotation.x;
        sidekick->rotation.y = obj->segment.trans.rotation.y;
        sidekick->rotation.z = 0;
    }

    posX = obj->segment.trans.x_position;
    posY = obj->segment.trans.y_position;
    posZ = obj->segment.trans.z_position;
    block = OBJ_BLOCK(obj);
    dim = trackBlockDim(block);
    if (dim == NULL || posX < dim->minX || posX > dim->maxX || posY < dim->minY || posY > dim->maxY ||
        posZ < dim->minZ || posZ > dim->maxZ) {
        block = trackGetBlock(posX, posY, posZ);
    }
    if (block != -1) {
        OBJ_BLOCK(obj) = block;
    }

    *D_800F6DE8_B1798 = 0x2008;
    D_800F6DE8_B1798++;
    *D_800F6DE8_B1798 = sidekick->unk1A;
    D_800F6DE8_B1798++;
    *D_800F6DE8_B1798 = 0x1000;
    D_800F6DE8_B1798++;
    sidekickUpdateBlinkTexture(obj, sidekick, player, updateRate);

    if (sidekick->cooperative || (player->unk10D & 1)) {
        if (sidekick->engineSound == NULL) {
            amSndPlay(0xF6, &sidekick->engineSound);
        }
        if (sidekick->turnSound == NULL) {
            amSndPlay(0xF5, &sidekick->turnSound);
        }
        yaw = sidekick->yawVel;
        if (yaw < 0) {
            yaw = -yaw;
        }
        pitch = sidekick->pitchVel;
        if (pitch < 0) {
            pitch = -pitch;
        }
        speedPitch = CONTROL_RATE(sidekick->speed * 0.125f, sidekick->speed / (8.0f * 1.2f)) * 0.2f;
        turnPitch = 0.6f + (Sinf(yaw * 45) * 0.1f) + (Sinf(pitch * 45) * 0.1f) + speedPitch;
        sidekick->enginePitch += ((0.6f + speedPitch) - sidekick->enginePitch) *
                                 (1.0f - Powerf(CONTROL_RATE(0.8f, 0.765082f), updateRate));
        amSndSetPitchDirect(sidekick->engineSound, sidekick->enginePitch);
        sidekick->turnPitch += (turnPitch - sidekick->turnPitch) * (1.0f - Powerf(CONTROL_RATE(0.8f, 0.765082f), updateRate));
        amSndSetPitchDirect(sidekick->turnSound, sidekick->turnPitch);
        if (sidekick->bounced) {
            if (sidekick->bounceSound != NULL) {
                amSndStop(sidekick->bounceSound);
            }
            volume = sidekick->speed * CONTROL_RATE(15.875f, 13.229166f);
            amSndPlay(0x137, &sidekick->bounceSound);
            amSndSetVol(0x137, sidekick->bounceSound, volume);
        }
        dirX = sidekick->slideTimer * 4.233333f;
        if (dirX > 127.0f) {
            dirX = 127.0f;
        }
        sidekick->slideVolume += (dirX - sidekick->slideVolume) * (1.0f - Powerf(CONTROL_RATE(0.9f, 0.881234f), updateRate));
        volume = sidekick->slideVolume;
        if (volume) {
            if (sidekick->slideSound == NULL) {
                amSndPlay(0x138, &sidekick->slideSound);
            }
            length = CONTROL_RATE(sidekick->speed * 0.125f, sidekick->speed / (8.0f * 1.2f)) + 0.75f;
            amSndSetPitchDirect(sidekick->slideSound, length);
            amSndSetVol(0x138, sidekick->slideSound, volume);
        } else if (sidekick->slideSound != NULL) {
            amSndStop(sidekick->slideSound);
        }
    } else {
        if (sidekick->engineSound != NULL) {
            amSndStop(sidekick->engineSound);
        }
        if (sidekick->turnSound != NULL) {
            amSndStop(sidekick->turnSound);
        }
        if (sidekick->bounceSound != NULL) {
            amSndStop(sidekick->bounceSound);
        }
        if (sidekick->slideSound != NULL) {
            amSndStop(sidekick->slideSound);
        }
    }
}

void sidekickUpdateAimAndFire(Object *obj, ControlSidekick *data, u8 arg2, s32 updateRate) {
    TrackIntersection hit;
    s32 hitTrack;
    s32 x;
    s32 y;
    s32 hitObj;
    s32 i;
    u32 width;
    u32 height;
    Vec3s rotation;
    Camera *camera;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 blend;
    f32 halfWidth;
    f32 halfHeight;
    f32 screenX0;
    f32 screenY0;
    f32 screenX1;
    f32 screenY1;
    f32 scaleX;
    f32 scaleY;
    s16 yaw;
    s16 pitch;
    s16 angle;
    s32 pad;
    f32 distance;
    Vec3f far[2];
    Vec3f near[2];
    Vec3f from;
    Vec3f to;
    Vec3f target;
    ControlPlayer *player;
    s32 pad1;
    BulletEntry bullet;
    Object *spawned;
    Vec3f *gun;
    Vec3f guns[2];

    camera = camGetPtr();
    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    halfWidth = width >> 1;
    halfHeight = height >> 1;
    x = controlAbsXjoy;
    if (x > 65) {
        x = 65;
    }
    if (x < -65) {
        x = -65;
    }
    y = -controlAbsYjoy;
    if (y > 65) {
        y = 65;
    }
    if (y < -65) {
        y = -65;
    }
    blend = 1.0f - Powerf(CONTROL_RATE(0.7f, 0.651805f), updateRate);
    data->cursorX += (((x * 80) / 65.0f) - data->cursorX) * blend;
    data->cursorY += (((y * 80) / 65.0f) - data->cursorY) * blend;
    near[0].x = -16.0f;
    near[0].y = 16.0f;
    near[0].z = -16.0f;
    near[1].x = 16.0f;
    near[1].y = -16.0f;
    near[1].z = -16.0f;
    far[0].z = -2048.0f;
    far[1].z = -2048.0f;
    data->onTarget = FALSE;
    if (!camProjectPoint(near[0].x, near[0].y, near[0].z, &screenX0, &screenY0, FALSE)) {
        return;
    }
    if (!camProjectPoint(near[1].x, near[1].y, near[1].z, &screenX1, &screenY1, FALSE)) {
        return;
    }
    camReversePoint(screenX0, screenY0, &far[0].x, &far[0].y, &far[0].z, FALSE);
    camReversePoint(screenX1, screenY1, &far[1].x, &far[1].y, &far[1].z, FALSE);
    scaleX = (near[1].x - near[0].x) / (screenX1 - screenX0);
    scaleY = (near[0].y - near[1].y) / (screenY0 - screenY1);
    from.x = near[0].x + (((halfWidth + data->cursorX) - screenX0) * scaleX);
    from.y = near[0].y + (((halfHeight - data->cursorY) - screenY0) * scaleY);
    from.z = near[0].z;
    scaleX = (far[1].x - far[0].x) / (screenX1 - screenX0);
    scaleY = (far[0].y - far[1].y) / (screenY0 - screenY1);
    to.x = far[0].x + (((halfWidth + data->cursorX) - screenX0) * scaleX);
    to.y = far[0].y + (((halfHeight - data->cursorY) - screenY0) * scaleY);
    to.z = far[0].z;
    rotation.x = -0x8000 - camera->trans.rotation.x;
    rotation.y = -camera->trans.rotation.y;
    rotation.z = -camera->trans.rotation.z;
    pointListRPY(1, &rotation, from.f, from.f);
    from.x += camera->trans.x_position;
    from.y += camera->trans.y_position;
    from.z += camera->trans.z_position;
    pointListRPY(1, &rotation, to.f, to.f);
    to.x += camera->trans.x_position;
    to.y += camera->trans.y_position;
    to.z += camera->trans.z_position;
    hitTrack = trackNearestIntersection(0, &from, &to, &hit, 0, 0);
    hitObj = sidekickUpdateTargetLock(obj, &from, &to, &distance, updateRate);
    if (hitObj || data->aimTarget != NULL) {
        data->onTarget = TRUE;
    }
    if (hitObj || data->aimTarget == NULL) {
        target.x = to.x;
        target.y = to.y;
        target.z = to.z;
        if (hitTrack | hitObj) {
            dx = from.x - to.x;
            dy = from.y - to.y;
            dz = from.z - to.z;
            distance = 1.0f - (hit.distance / sqrtf((dx * dx) + (dy * dy) + (dz * dz)));
            target.x += dx * distance;
            target.y += dy * distance;
            target.z += dz * distance;
        }
    } else if (data->aimSphere != NULL) {
        target.x = data->aimSphere->unkC;
        target.y = data->aimSphere->unk10;
        target.z = data->aimSphere->unk14;
    } else {
        target.x = data->aimHit->pos.x;
        target.y = data->aimHit->pos.y;
        target.z = data->aimHit->pos.z;
    }
    dx = obj->segment.trans.x_position - target.x;
    dy = target.y - obj->segment.trans.y_position;
    dz = obj->segment.trans.z_position - target.z;
    yaw = Arctanf(dx, dz);
    pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
    if (!arg2) {
        blend = 1.0f - Powerf(CONTROL_RATE(0.9f, 0.881234f), updateRate);
        obj->segment.trans.rotation.x = dAngle(obj->segment.trans.rotation.x, yaw + 0x8000, blend);
        if (pitch < -0x2000) {
            angle = 0x2000;
        } else if (pitch > 0x2000) {
            angle = -0x2000;
        } else {
            angle = -pitch;
        }
        obj->segment.trans.rotation.y = dAngle(obj->segment.trans.rotation.y, angle, blend);
        obj->segment.trans.rotation.z = dAngle(obj->segment.trans.rotation.z, 0, blend);
    }
    if (data->owner != NULL) {
        player = (ControlPlayer *) data->owner->racer;
        if (player != NULL && (player->unk568 & 0xF) == 10) {
            controlDkeys &= ~0x2000;
        }
    }
    if (controlDkeys & 0x2000) {
        bullet.common.objectID = 0x50;
        bullet.unkA = 1;
        bullet.unkB = 30;
        bullet.unk10 = 0;
        bullet.unk11 = 0;
        bullet.speed = CONTROL_RATE(35.0f, 42.0f);
        bullet.owner = obj;
        bullet.unk1C = D_800A1790_A2390;
        bullet.unk20 = D_800A1850_A2450;
        bullet.unk13 = -1;
        if (data->cooperative) {
            pointListRPY(2, &obj->segment.trans.rotation, D_800A2D5C_A395C->f, guns->f);
        } else {
            pointListRPY(2, &obj->segment.trans.rotation, D_800A2D44_A3944->f, guns->f);
        }
        guns[0].x += obj->segment.trans.x_position;
        guns[0].y += obj->segment.trans.y_position;
        guns[0].z += obj->segment.trans.z_position;
        guns[1].x += obj->segment.trans.x_position;
        guns[1].y += obj->segment.trans.y_position;
        guns[1].z += obj->segment.trans.z_position;
        for (i = 0, gun = guns; i < 2; i++, gun++) {
            dx = gun->x - target.x;
            dy = target.y - gun->y;
            dz = gun->z - target.z;
            bullet.common.x = gun->x;
            bullet.common.y = gun->y;
            bullet.common.z = gun->z;
            bullet.yaw = Arctanf(dx, dz);
            bullet.pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
            spawned = objSetupObject(&bullet.common, OBJECT_SPAWN_UNK01);
            if (spawned != NULL) {
                spawned->segment.unk3C = 0;
            }
        }
        amSndPlay(0xDA, NULL);
    }
}

void sidekickUpdateBlinkTexture(Object *obj, ControlSidekick *data, ControlPlayer *player, s32 updateRate) {
    s32 offset;
    s32 i;
    SidekickModelInstance *instance;
    SidekickModel *model;
    ModelTexAnim *anim;

    data->blinkTimer += updateRate;
    offset = 0x300;
    if (player->unk540_0 && (data->blinkTimer & 0x20)) {
        offset = 0;
    } else if (OBJ_SHADING(obj)->unk0 < 0.6f) {
        offset = 0x100;
    }
    instance = ((SidekickModelInstance **) obj->sprites)[0];
    model = instance->model;
    anim = instance->texAnims;
    for (i = 0; i < model->numTexAnims; i++) {
        if ((anim->type & 0xFF) == 3) {
            anim->offset = offset;
        }
        anim++;
    }
}

s32 sidekickUpdateTargetLock(Object *obj, Vec3f *from, Vec3f *to, f32 *distance, s32 updateRate) {
    Object **objList;
    s32 first;
    s32 last;
    s32 i;
    s32 count;
    Object *other;
    f32 dx;
    AimHitState hit;
    s32 pad;
    AimHitResult *results;
    ControlSidekick *data;
    s32 pad1;
    s32 pad2;
    Object *list[256];

    data = (ControlSidekick *) obj->racer;
    hit.prevPos.x = from->x;
    hit.prevPos.y = from->y;
    hit.prevPos.z = from->z;
    hit.pos.x = to->x;
    hit.pos.y = to->y;
    hit.pos.z = to->z;
    hit.radius = 1.0f;
    hit.height = 1.0f;
    count = 0;
    objList = objGetObjList(&first, &last);
    i = last - first;
    objList = &objList[first];
    while (i--) {
        other = *objList++;
        if (other->unk4C != NULL && (other->segment.header->unk14 & 0x40) &&
            (((AimHitState *) other->unk4C)->shape == 1 || ((AimHitState *) other->unk4C)->shape == 2) &&
            other->behaviorId != 1 && other->behaviorId != 0x98) {
            list[count++] = other;
        }
    }
    if (count > 0) {
        count = hitVectorCheck(NULL, &hit, count, list, &results, obj);
    }
    data->lockTime += updateRate;
    if (data->lockTime > 32) {
        data->lockTime = 32;
    }
    if (count > 0) {
        if (results->obj == data->aimTarget) {
            data->lockDelay -= updateRate;
            if (data->lockDelay <= 0) {
                data->lockDelay = 0;
                data->releaseDelay = CONTROL_RATE(90, 75);
            }
        } else {
            data->lockDelay = CONTROL_RATE(20, 17);
            data->releaseDelay = 0;
            data->lockTime = 0;
        }
        data->aimTarget = results->obj;
        data->aimHit = results->hit;
        data->aimSphere = results->sphere;
        dx = hit.prevPos.x - results->pos.x;
        // Retail uses the X difference for all three terms.
        *distance = sqrtf((dx * dx) + (dx * dx) + (dx * dx));
    } else {
        data->releaseDelay -= updateRate;
        if (data->releaseDelay <= 0) {
            data->aimTarget = NULL;
            data->lockDelay = CONTROL_RATE(20, 17);
        }
    }
    return count;
}

void sidekickFindFollowPosition(Object *obj, f32 *x, f32 *y, f32 *z, s32 arg4) {
    s32 i;
    ControlSidekick *data;
    Object *owner;
    TrackIntersect result;
    f32 radius[3];
    Vec3f points[5];
    f32 height;
    u8 surface;

    data = (ControlSidekick *) obj->racer;
    owner = data->owner;
    surface = ((SidekickHeader *) obj->segment.header)->collision->surface;
    height = 48.0f * sidekickHeight;
    i = 5;
    while (i--) {
        D_800A2D74_A3974[i].y = height;
    }
    pointListRPY(5, &owner->segment.trans.rotation, D_800A2D74_A3974->f, points->f);
    i = 5;
    while (i--) {
        points[i].x += owner->segment.trans.x_position;
        points[i].y += owner->segment.trans.y_position;
        points[i].z += owner->segment.trans.z_position;
    }
    radius[0] = 10.0f;
    radius[1] = 10.0f;
    radius[2] = 10.0f;
    trackMakePolylist(3, points, &points[2], radius, 0x2000, 0, 0);
    if (trackGetIntersect(obj, points, &points[1], 10.0f, surface, &result)) {
        i = obj->unk88;
        do {
            if (i == 1) {
                i++;
            }
            if (!trackGetIntersect(obj, points, &points[i], 10.0f, surface, &result)) {
                obj->unk88 = i;
            } else {
                i = (i & 3) + 1;
            }
        } while (i != obj->unk88);
    } else {
        obj->unk88 = 1;
    }
    *x = points[obj->unk88].x;
    *y = points[obj->unk88].y;
    *z = points[obj->unk88].z;
}

void controlClearAimlocks(ControlPlayer *player) {
    s32 i;
    Object *target;

    i = 6;
    if (player->aimLocks[5] != NULL) {
        while (i--) {
            target = player->aimLocks[i];
            if (target != NULL) {
                OBJ_AIM_LOCKED(target)[player->playerIndex] = FALSE;
                player->aimLocks[i] = NULL;
            }
        }
    }
}

void controlClearByteRange(u8 *start, u8 *end) {
    u8 *ptr;

    ptr = start;
    while (ptr < end) {
        *ptr++ = 0;
    }
}

void controlPlayerReInit(Object *obj, f32 x, f32 y, f32 z, s16 rotationX, s16 rotationY, s16 rotationZ) {
    PlayerEntry entry;
    ControlPlayer *player;

    player = (ControlPlayer *) obj->racer;
    entry.playerIndex = player->playerIndex;
    entry.character = player->character;
    entry.rotationX = rotationX;
    entry.rotationY = rotationY;
    entry.rotationZ = rotationZ;
    obj->segment.trans.flags &= ~0x400;
    obj->segment.trans.x_position = x;
    obj->segment.trans.y_position = y;
    obj->segment.trans.z_position = z;
    OBJ_BLOCK(obj) = trackGetBlock(x, y, z);
    obj->segment.opacity = 255;
    if (player->unk1A0 != NULL) {
        ((LinkedObjectData *) player->unk1A0->racer)->unkA0 = 0;
    }
    if (player->unk5BC != NULL) {
        objFreeObject(player->unk5BC);
        player->unk5BC = NULL;
    }
    controlClearByteRange(&player->unk00, (u8 *) &player->speechSound);
    controlClearByteRange((u8 *) &player->levelExit, player->unk100);
    controlClearByteRange((u8 *) &player->cameraYaw, (u8 *) &player->cameraFocus);
    controlClearByteRange(player->unk340, (u8 *) player->unk364);
    controlClearByteRange(player->unk510, (u8 *) &player->chargeEffect);
    controlClearByteRange(&player->unk568, (u8 *) player->jetCones);
    controlClearByteRange((u8 *) &player->unk5BC, (u8 *) &player->unk5CA);
    player->unk5CA = 0;
    controlEmptyPlayersHand(obj);
    controlClearAimlocks(player);
    controlPlayerInit(obj, &entry);
}

void controlDecapitatePlayer(s32 arg0) {
}

void controlPlayerInit(Object *obj, PlayerEntry *entry) {
    ControlPlayer *player;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    JetFlameDef *jets;
    ModelVertex *vertex;
    s32 i;
    s32 pointNo;
    ControlSurface *surface;
    s32 anim;
    Vec3f *startPoint;
    MultiCharacter *character;
    Vec3f *point;
    PlayerChildEntry child;
    ObjectHeader48 light;
    Vec3f *prevPoint;
    UnkStruct_Arg1 glow;

    player = (ControlPlayer *) obj->racer;
    player->tiltList[0] = 0x1000;
    player->playerIndex = entry->playerIndex;
    player->character = entry->character;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->unk189 = character->unk4.lower5;
    switch (player->character & 3) {
        case 0:
            player->unk14 = CONTROL_RATE(0.075f, 0.0893f);
            break;
        case 1:
            player->unk14 = CONTROL_RATE(0.075f, 0.0893f);
            break;
        case 2:
            player->unk14 = CONTROL_RATE(0.075f, 0.0893f);
            break;
        default:
            player->unk14 = 0;
            break;
    }
    obj->segment.trans.rotation.x = entry->rotationX;
    obj->segment.trans.rotation.y = entry->rotationY;
    obj->segment.trans.rotation.z = entry->rotationZ;
    player->unk48 = 1.0f;
    player->unk4C = 1.0f;
    player->manualYaw = obj->segment.trans.rotation.x;
    player->unk128 = obj->segment.trans.rotation.x;
    player->unk120 = obj->segment.trans.rotation.z;
    player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
    player->groundY = obj->segment.trans.y_position;
    i = 6;
    while (i--) {
        player->aimLocks[i] = NULL;
    }
    if ((player->character & 3) != 2) {
        player->unk1F8 = 8;
    }
    switch (player->character) {
        case 0:
        case 4:
            player->unk530 = 5;
            player->unk518 = 0xCE002000;
            player->unk51C = 0x2000000;
            surface = &D_800A1BF8_A27F8;
            break;
        case 1:
        case 5:
            player->unk530 = 5;
            player->unk518 = 0xCE00A000;
            player->unk51C = 0x4000000;
            surface = &D_800A20B4_A2CB4;
            break;
        case 2:
            player->unk530 = 2;
            player->unk518 = 0xCE002000;
            player->unk51C = 0x8000000;
            surface = &D_800A23A8_A2FA8;
            break;
        case 6:
            player->unk530 = 2;
            player->unk518 = 0xCE002000;
            player->unk51C = 0x8000000;
            surface = &D_800A23BC_A2FBC;
            break;
        case 3:
        case 7:
            player->unk530 = 2;
            player->unk518 = 0;
            player->unk51C = 0;
            surface = &D_800A25A0_A31A0;
            break;
    }
    player->surface = surface;
    anim = 0;
    switch (player->character & 3) {
        case 0:
            anim = 16;
            break;
        case 1:
            anim = 16;
            break;
        case 2:
            anim = 9;
            break;
    }
    objAnimSetMove(obj, anim, 0.0f);
    objAnimSetMove(obj, anim, 0.0f);
    startPoint = player->unk364;
    for (i = 0; i < player->unk530; i++) {
        startPoint->x = player->surface->points[i]->x;
        startPoint->y = player->surface->points[i]->y;
        startPoint->z = player->surface->points[i]->z;
        startPoint++;
    }
    player->unk535 = 0;
    controlUpdateCollisionPoints(obj, player, 0.0f);
    prevPoint = player->unk484;
    point = player->unk3C4;
    for (i = 0; i < player->unk530; i++) {
        prevPoint->x = point->x;
        prevPoint->y = point->y;
        prevPoint->z = point->z;
        prevPoint++;
        point++;
    }

    modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    model = modInst->objModel;
    jets = &D_800A18FC_A24FC[player->character & 7];
    if (jets->count) {
        pointNo = jets->firstPoint;
        for (i = 0; i < jets->count; i++) {
            if (player->jetCones[i] == NULL) {
                vertex = &model->vertices[model->unk30[pointNo].vertexIndex];
                player->jetCones[i] =
                    fxAllocateCone(vertex->x, vertex->y, vertex->z, jets->yaw, jets->pitch, jets->radius, jets->length,
                                   jets->numSides, jets->textureId, jets->outerTextureId);
                player->jetPhase[i] = mathRnd(-128, 127);
                player->jetIntensity[i] = 0;
                player->jetPoint[i] = pointNo;
                player->jetMatrix[i] = model->unk30[pointNo].matrixIndex;
                player->jetState[i] = 0;
            }
            pointNo++;
        }
    } else {
        for (i = 0; i < 4; i++) {
            player->jetCones[i] = NULL;
        }
    }

    player->unk3C.x = obj->segment.trans.x_position;
    player->unk3C.y = obj->segment.trans.y_position;
    player->unk3C.z = obj->segment.trans.z_position;
    OBJ_PLAYER_HIT(obj)->unk34 = -1.0f;
    OBJ_PLAYER_HIT(obj)->unk9 = 2;
    OBJ_PLAYER_HIT(obj)->flags |= 0x11;
    player->unk192 = 255;
    player->unk186 = 0;
    player->unk514 = 0;
    player->unk531 = player->surface->unk4;
    player->zoom = 1.0f;
    player->splineState = -2;
    player->nearestNode = 0;
    player->unk200 = 0;
    player->unk204 = 0;
    player->unk208.x = obj->segment.trans.x_position;
    player->unk208.y = obj->segment.trans.y_position;
    player->unk208.z = obj->segment.trans.z_position;
    player->unk21C = 0;
    player->unk21E = 255;
    player->unk220 = 0;
    player->unk224 = 0;
    player->unk19A = 0;
    if (player->playerIndex != -1) {
        camSetNo(player->playerIndex);
        cameraInitPlayerView(obj, player);
    }
    player->unk344 = 0;
    player->unk345 = 0;
    player->unk346 = 0;
    player->unk348 = 0;
    player->unk34A = 0;
    player->unk34C = 0;
    player->unk350 = 1.0f;
    D_800F6DC8_F79C8.flags = 0;
    D_800F6DC8_F79C8.offset.x = 0;
    D_800F6DC8_F79C8.offset.y = 0;
    D_800F6DC8_F79C8.offset.z = -48.0f;
    player->cameraFocus = &D_800F6DC8_F79C8;
    player->unk568 = 0;
    if (character->unk0 < 0x100) {
        character->unk0 = ((character->unk2 * 5) + 4) << 8;
    }
    obj->unk4C->unk6 = character->unk0;
    player->unk586 = character->unkC;
    player->unk588 = character->unkE;
    player->unk58A = character->unk10;
    player->unk540_25 = FALSE;
    player->unkC0 = 0;
    player->unk53A = 0;
    player->flamethrower = NULL;
    if (player->chargeEffect == NULL && !multiPlayerGame) {
        player->chargeEffect = chargeEffectCreate(24, 3, 5, 75.0f, 175.0f);
    }
    if (player->chargeGlow == NULL) {
        glow.unk0 = 1;
        glow.unk18 = -1;
        glow.unk1 = 0;
        glow.unk2 = 0;
        glow.unk4 = 0;
        glow.unk6 = 0;
        glow.unk14 = 192;
        glow.unk15 = 192;
        glow.unk16 = 255;
        glow.unk17 = 0;
        glow.unk1A = 250;
        glow.unk1C = 250;
        glow.unk1E = -1;
        glow.unk1F = 1;
        glow.unk8 = 0.0f;
        glow.unkC = 0.0f;
        glow.unk10 = 0.0f;
        player->chargeGlow = camlightAdd(NULL, &glow);
    }
    if (player->unk558 == NULL) {
        light.unk0 = 1;
        light.unk1 = 3;
        light.unk2 = 0x40;
        light.unk4 = 0;
        light.unk3 = -1;
        light.unk6 = 0;
        light.unk8 = 0;
        light.unkA = 0;
        light.unk13 = 255;
        light.unkC = 150;
        light.unkE = 150;
        light.unk14 = -1;
        light.unk16 = 0;
        light.unk17 = 0;
        player->unk558 = (UnkLight *) addObjectLight(NULL, &light);
    }
    if (player->unk55C == NULL) {
        child.common.objectID = 0xAC;
        child.common.x = 0;
        child.common.y = 0;
        child.common.z = 0;
        child.common.size = sizeof(PlayerChildEntry);
        player->unk55C = objSetupObject(&child.common, OBJECT_SPAWN_UNK01);
        player->unk55C->unk88 = (s32) obj;
        player->unk55C->segment.unk3C = 0;
        player->unk55C->segment.trans.x_position = obj->segment.trans.x_position;
        player->unk55C->segment.trans.y_position = obj->segment.trans.y_position;
        player->unk55C->segment.trans.z_position = obj->segment.trans.z_position;
        player->unk55C->segment.trans.z_position = obj->segment.trans.z_position;
        OBJ_BLOCK(player->unk55C) = OBJ_BLOCK(obj);
    }
    player->unk2 = 0;
    player->unk3 = 0;
    player->breathTime = 0;
    player->breathStarted = FALSE;
    player->unk5CC = NULL;
    player->unk58C = 0;
    player->unk592 = 0;
    player->breathPhase = 0.0f;
    player->breathEffort = 0;
    player->unk585 = character->unk70;
    player->unk5EE = 0;
}

#ifdef VERSION_jpn
extern s32 D_800A317C;
#endif

void controlPlayer(Object *obj, s32 updateRate) {
    ControlPlayer *player;
    Object *weapon;
    s32 index;
    LevelExitEntry *entry;
    ObjectHitSphere *sphere;
    MultiCharacter *character;
    ObjectHit *hit;
    Object *child;
    s32 health;
    s32 damage;
    ModelInstance_JFG *modInst;
    UnkLight *light;
    s32 i;
    Game *game;
    s32 level;
    s32 cameraNo;
    CamLight *glow;
    s32 characterNo;
    f32 power;
    f32 blend;

    game = mainGetGame();
#ifdef VERSION_jpn
    D_800A317C = FALSE;
#endif
    player = (ControlPlayer *) obj->racer;
    if (player->playerIndex == 0) {
        if (game->unk514 < 0xF0000000) {
            game->unk514 += updateRate;
        }
        if (game->unk518 < 0xF0000000) {
            game->unk518 += updateRate;
        }
    }
    controlcam = camGetListPtr();
    cameraNo = mainGetNumberOfCameras() - 1;
    if (player->playerIndex < cameraNo) {
        cameraNo = player->playerIndex;
    }
    controlcam = &controlcam[cameraNo];
    if (frontGetTargetControl(player->playerIndex)) {
        controlModeKeys = &ControlModeExpert;
    } else {
        controlModeKeys = &ControlModeNormal;
    }
    player->unk540_26 = FALSE;
    player->unk3 = player->unk2;
#ifdef ANTI_TAMPER
    if (!osRamTest4_6105() && mathRnd(0, 1000) > 990) {
        obj->unk4C->unk6 -= 0x40;
    }
#endif
    if (player->levelExit != NULL) {
        if (obj->unk4C->unk6 >= 0x100) {
            entry = (LevelExitEntry *) player->levelExit->segment.unk3C;
            level = entry->level;
            if (entry->levelHi != 255) {
                level |= entry->levelHi << 8;
            }
            if (entry->world != -1) {
                characterNo = game->unk0;
                if (game->characters[characterNo & 3].unk64 & (1 << entry->world)) {
                    game->characters[characterNo & 3].unk64 |= 1 << levelGetWorld(game->characters[characterNo & 3].unk4.upper11);
                    mainChangeLevel(0, 0, 0, 17, 1, 1);
                } else {
                    game->characters[characterNo & 3].unk64 |= 1 << levelGetWorld(game->characters[characterNo & 3].unk4.upper11);
                    game->characters[characterNo & 3].unk64 |= 1 << entry->world;
                    mainChangeLevel(level, mainGetNextCharacter(), entry->unkC, frontGetMode(), entry->unk1A, 1);
                    if (entry->animGroup != -1) {
                        mainSetAnimGroup(entry->animGroup);
                    }
                }
            } else {
                mainChangeLevel(level, mainGetNextCharacter(), entry->unkC, frontGetMode(), entry->unk1A, 1);
            }
            player->unk5C8 = CONTROL_RATE(60, 50);
            if (entry->animGroup != -1) {
                mainSetAnimGroup(entry->animGroup);
            }
            player->unk196 = 0;
            objFreeObject(player->levelExit);
        }
        player->levelExit = NULL;
    }
    if (player->unk1F9 && player->unk5C8 < 10) {
        player->unk5C8 = 10;
    }
    if (player->splineState == -2) {
        player->splineState = -1;
        if (runlinkIsModuleLoaded(11) && splinecamSplineHead(0, 0)) {
            player->nearestNode =
                splinecamGetNearestNode(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                        obj->segment.trans.z_position, &player->unk200, &player->unk204);
            player->splineState = 0;
        }
    }
    if (player->flamethrower != NULL) {
        player->flamethrower->released = !(controlModeKeys->fire & controlKeys);
        flamethrowerUpdate(player->flamethrower, player->unk544.x, player->unk544.y, player->unk544.z, updateRate);
    }
    if (player->unk56F > 0) {
        if (player->unk5C8 <= 0 && player->character != 1 && player->character != 5) {
            if (updateRate < player->unk56F) {
                damage = updateRate;
            } else {
                damage = player->unk56F;
            }
            health = obj->unk4C->unk6;
            obj->unk4C->unk6 = health - (damage * 16);
            player->unk56F -= damage;
            if (multiPlayerGame && obj->unk4C->unk6 < 0x100 && health >= 0x100) {
                if (player->attacker != NULL) {
                    hitPlayerKilledPlayer(player->attacker, obj);
                } else {
                    hitPlayerKilledPlayer(obj, obj);
                }
            }
        } else {
            player->unk56F = 0;
        }
    }
    if (player->unk56F <= 0) {
        player->attacker = NULL;
    }
    if ((multiPlayerGame && multiGameType == 4) || racingInGame) {
        if (sprintCountdown()) {
            controlDisableJoypad(1);
        }
    }
    if (player->unkFC != 0) {
        switch (player->character) {
            case 0:
            case 4:
                girlBossControl(obj, updateRate);
                break;
            case 1:
            case 5:
                boyBossControl(obj, updateRate);
                break;
            case 2:
            case 6:
                dogBossControl(obj, updateRate);
                break;
        }
    } else {
        switch (player->character) {
            case 0:
            case 4:
                girlControl(obj, updateRate);
                break;
            case 1:
            case 5:
                boyControl(obj, updateRate);
                break;
            case 2:
            case 6:
                dogControl(obj, updateRate);
                break;
            case 3:
            case 7:
                hovershipControl(obj, updateRate);
                break;
        }
    }
    child = player->unk5CC;
    if (child != NULL) {
        controlGetGunBarrelPos(obj, player, &child->segment.trans.x_position, &child->segment.trans.y_position,
                               &child->segment.trans.z_position);
        OBJ_BLOCK(child) = OBJ_BLOCK(obj);
    }
    if (player->unk149) {
        blend = Powerf(CONTROL_RATE(0.9f, 0.8812f), updateRate);
        player->unk6C *= blend;
        player->unk70 *= blend;
    }
    if (player->flamethrower != NULL) {
        flamethrowerConstrain(player->flamethrower);
        flamethrowerHits(player->flamethrower);
    }
    if (player->unk10E != 0) {
        player->unk10E -= updateRate;
        if (player->unk10E < 0) {
            player->unk10E = 0;
        }
    } else {
        squadsAddInterestingEvent((s32) obj, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, 4, 1, 0);
    }
    if (player->unk48 != player->unk4C) {
        controlUpdateSquashScale(player, updateRate);
    }
    blend = updateRate;
    if (player->unk5C8 != 0) {
        hit = obj->unk4C;
        sphere = hit->unk40;
        if (!sphere->unk30_30) {
            i = hit->unk32;
            do {
                sphere->unk30_30 = TRUE;
                sphere++;
                i--;
            } while (i > 0);
        }
        player->unk5C8 -= updateRate;
        if (player->unk5C8 <= 0) {
            player->unk5C8 = 0;
            i = hit->unk32;
            do {
                sphere->unk30_30 = FALSE;
                sphere++;
                i--;
            } while (i > 0);
        }
    }
    camSetNo(player->playerIndex);
    cameraUpdatePlayerView(obj, player, blend);
    controlDisableJoypad(0);
    character = mainGetGameCharacter(player->playerIndex, player->character & 3);
    if (player->unk586 < 0) {
        player->unk586 += updateRate * 8;
    }
    if (player->unk586 > 0) {
        player->unk586 -= updateRate * 8;
    }
    if (player->unk588 < 0) {
        player->unk588 += updateRate * 4;
    }
    if (player->unk588 > 0) {
        player->unk588 -= updateRate * 4;
    }
    if (player->unk58A < 0) {
        player->unk58A += updateRate * 2;
    }
    if (player->unk58A > 0) {
        player->unk58A -= updateRate * 2;
    }
#ifdef ANTI_TAMPER
    if (osCicId != 6105 && mathRnd(0, 10000) > 9995) {
        character->unk14[character->unk70] = 0;
    }
#endif
    character->unkC = player->unk586;
    character->unkE = player->unk588;
    character->unk10 = player->unk58A;
    character->unk0 = obj->unk4C->unk6;
    if (player->chargeEffect != NULL && player->unk10D == 0) {
        if (player->unk540_31 && character->unk70 == 3) {
            power = (f32) player->unk53E / (character->unk54[3] << 5);
        } else {
            power = 0.0f;
            if (player->unkF0 != NULL) {
                amSndStopXYZ(player->unkF0);
            }
        }
        chargeEffectSetPower(player->chargeEffect, power);
        chargeEffectUpdate(player->chargeEffect, updateRate);
        glow = player->chargeGlow;
        if (glow != NULL) {
            glow->unkC.x = player->unk544.x;
            glow->unkC.y = player->unk544.y;
            glow->unkC.z = player->unk544.z;
            glow->unk3B = (s32) (64.0f * power);
        }
    }
    light = player->unk558;
    if (light != NULL) {
        if (player->unk540_25) {
            ((PlayerLight *) light)->pos.x = player->unk544.x;
            ((PlayerLight *) light)->pos.y = player->unk544.y;
            ((PlayerLight *) light)->pos.z = player->unk544.z;
            changeLightIntensity(light, 255);
            turnLightOn(light);
        } else {
            changeLightIntensity(light, 0);
            turnLightOff(light);
        }
    }
    if (player->unk55C != NULL) {
        player->unk55C->segment.trans.x_position = obj->segment.trans.x_position;
        player->unk55C->segment.trans.y_position = obj->segment.trans.y_position;
        player->unk55C->segment.trans.z_position = obj->segment.trans.z_position;
        OBJ_BLOCK(player->unk55C) = OBJ_BLOCK(obj);
    }
    if (player->unk560 != NULL) {
        player->unk560->segment.trans.x_position = player->unk544.x;
        player->unk560->segment.trans.y_position = player->unk544.y;
        player->unk560->segment.trans.z_position = player->unk544.z;
        player->unk560->segment.trans.rotation.x = player->aimPointYaw;
        player->unk560->segment.trans.rotation.y = player->aimPointPitch;
        OBJ_BLOCK(player->unk560) = OBJ_BLOCK(obj);
    }
    if (OBJ_ATTACHMENT(obj) != NULL) {
        weapon = OBJ_ATTACHMENT(obj)->obj;
        if (weapon != NULL) {
            index = character->unk70;
            if (index >= 9 ||
                ((player->unk1FA || player->unk568 == 4) && player->character != 2 && player->character != 6)) {
                index = 8;
            }
            if (index < ((WeaponHeader *) weapon->segment.header)->numModels) {
                modInst = ((ModelInstance_JFG **) weapon->sprites)[index];
                if (modInst != NULL) {
                    modInst->unkA = updateRate;
                }
                weapon->segment.trans.x_position = player->unk544.x;
                weapon->segment.trans.y_position = player->unk544.y;
                weapon->segment.trans.z_position = player->unk544.z;
                weapon->segment.trans.rotation.x = player->aimPointYaw;
                weapon->segment.trans.rotation.y = player->aimPointPitch;
                weapon->segment.trans.rotation.z = 0;
            }
        }
    }
    if (player->character == 3 || player->character == 7) {
        blend = Powerf(CONTROL_RATE(0.9f, 0.8812f), updateRate);
        player->unk354 *= blend;
        if (player->unk354 > -0.1f && player->unk354 < 0.1f) {
            player->unk354 = 0.0f;
        }
        player->unk35C *= blend;
        if (player->unk35C > -0.1f && player->unk35C < 0.1f) {
            player->unk35C = 0.0f;
        }
    } else {
        player->unk354 = 0.0f;
        player->unk35C = 0.0f;
    }
    player->unk358 = 0.0f;
    player->unk536 = 0;
}

void controlFrozen(Object *obj, ControlPlayer *player) {
    s32 buttons;

    if (mainGetNumberOfPlayers() == 1) {
        mainPauseDisable(10);
    }
    buttons = joyGetPressed(player->playerIndex);
    if (multiPlayerGame && ((s8) multiPlayer[player->playerIndex].unk13 == 0 || multiFinished)) {
        buttons = 0;
    }
    if (buttons & (A_BUTTON | B_BUTTON | Z_TRIG | START_BUTTON | CONT_E | CONT_D | CONT_C | CONT_F)) {
        controlRestartPlayer(obj, player);
    }
}

void controlRestartPlayer(Object *obj, ControlPlayer *player) {
    s32 first;
    s32 last;
    Object **objList;
    Object *start;
    s32 count;
    s32 result;
    Object *players[4];
    Object *starts[8];
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    character->unk14[0] = character->unk34[0];
    obj->unk4C->unk6 = 0;
    character->unk0 = 0;
    if (mainGetNumberOfPlayers() >= 2) {
        objList = objGetObjList(&first, &last);
        count = 0;
        while (first < last) {
            start = objList[first++];
            if (start->behaviorId == 6) {
                result = hitPlayer(start->segment.trans.x_position, start->segment.trans.y_position,
                                   start->segment.trans.z_position, 32.0f, FALSE, players);
                if (result == 0 || (result == 1 && players[0] == obj)) {
                    starts[count++] = start;
                }
            }
        }
        if (count == 0) {
            start = obj;
        } else if (count == 1) {
            start = starts[0];
        } else {
            start = starts[mathRnd(0, count - 1)];
        }
        controlPlayerReInit(obj, start->segment.trans.x_position, start->segment.trans.y_position,
                            start->segment.trans.z_position, start->segment.trans.rotation.x,
                            start->segment.trans.rotation.y, start->segment.trans.rotation.z);
    } else {
        mainRestartAfterDeath();
    }
}

void controlFadePlayer(ControlPlayer *player, MultiCharacter *character, s32 updateRate) {
    s32 fade;
    s32 limit;

    fade = player->unk540_0;
    if (frontGetTargetControl(player->playerIndex)) {
        fade = FALSE;
    }
    limit = 40;
    if ((player->character & 3) == 3) {
        fade = FALSE;
    }
    if (player->unk568 == 11 || player->unk568 == 5) {
        fade = TRUE;
        if (character != NULL && character->unk70 == 7) {
            limit = 64;
        }
    } else if (player->unk568 == 8 || player->unk568 == 6 || player->unk568 == 7 || player->unk568 == 4) {
        fade = FALSE;
    } else if (lobbycamInuse()) {
        fade = FALSE;
    }
    if (player->unk19D || player->unk1F9 || player->unk1FA || player->unk198) {
        fade = FALSE;
    }
    if (fade && !staticcamInuse()) {
        player->unk19C += updateRate;
        if (player->unk19C > limit) {
            player->unk19C = limit;
        }
    } else if (player->unk19C != 0) {
        player->unk19C -= updateRate << 4;
        if (player->unk19C < 0) {
            player->unk19C = 0;
        }
    }
}

void controlWalkingBack(Object *obj, ControlPlayer *player, f32 *speed, s16 yaw, s16 forwardRange, s16 backRange,
                        f32 forwardLimit, f32 backLimit) {
    s16 diff;

    diff = yaw - player->manualYaw;
    if (player->unk569) {
        if (-forwardRange < diff && diff < forwardRange) {
            player->unk569 = FALSE;
        }
        if (player->unk540_0 == 0) {
            D_800A2DB0_A39B0++;
            if (D_800A2DB0_A39B0 >= 30) {
                player->unk569 = FALSE;
            }
        } else {
            D_800A2DB0_A39B0 = 0;
        }
    } else if (player->unk540_0 && !frontGetTargetControl(player->playerIndex) &&
               (diff < -backRange || backRange < diff)) {
        player->unk569 = TRUE;
    }
    if (player->unk569) {
        if (backLimit < *speed) {
            *speed = backLimit;
        }
    } else {
        if (forwardLimit < *speed) {
            *speed = forwardLimit;
        }
    }
}

s32 controlCharacterCanFire(Object *obj, ControlPlayer *player) {
    switch (player->character) {
        case 0:
        case 4:
            return girlCanFire(obj, player);
        case 1:
        case 5:
            return boyCanFire(obj, player);
        case 2:
        case 6:
            return dogCanFire(obj, player);
    }
    return TRUE;
}

s32 controlThrowWeapon(s32 weapon) {
    if (weapon == 8 || weapon == 10 || weapon == 11 || weapon == 12 || weapon == 13 || weapon == 14) {
        return 1;
    }
    if (weapon == 9) {
        return 2;
    }
    return 0;
}

s16 dAngle(s16 arg0, s16 arg1, f32 arg2) {
    s32 temp_t1;
    s32 var_v1;

    var_v1 = (arg1 - arg0) & 0xFFFF;
    temp_t1 = (arg0 - arg1) & 0xFFFF;
    if (temp_t1 < var_v1) {
        var_v1 = -temp_t1;
    }
    return (s16) (arg0 + (s32) ((f32) var_v1 * arg2));
}

void controlMakeGravity(ControlPlayer *player) {
    s32 pad;
    f32 *table1;
    f32 *table2;

    table1 = (f32 *) objGetTable(1);
    table2 = (f32 *) objGetTable(2);
    controlchr_gravity = table1[player->gravityType & 3] * table2[player->gravityScaleIndex];
    if (player->gravityDisabled == TRUE) {
        controlchr_gravity = 0.0f;
    }
}

f32 controlMakeV(f32 from, f32 to, f32 *table, f32 time) {
    s32 i;
    f32 value;

    to *= 10.0f;
    i = to;
    to -= i;
    value = table[i] + ((table[i + 1] - table[i]) * to);
    from *= 10.0f;
    i = from;
    from -= i;
    value -= table[i] + ((table[i + 1] - table[i]) * from);
    return value / time;
}

void controlFSUvels(s16 *rotation, ControlPlayer *player) {
    Vec3s sp18;

    sp18.x = rotation[0];
    sp18.y = rotation[1];
    sp18.z = 0;
    pointListRPY(3, &sp18, D_800A2DB4_A39B4, (f32 *) &player->unk18);
}

void controlUpdateJetFlames(Object *obj, ControlPlayer *player, s32 burnTriggers, s32 startTriggers, s32 updateRate) {
    s32 i;
    s32 mask;
    s32 intensity;
    s32 phase;
    s32 length;
    s32 triggers;
    struct Cone *cone;
    CamLight *glow;

    glow = NULL;
    if (OBJ_CAMLIGHTS(obj) != NULL) {
        glow = OBJ_CAMLIGHTS(obj)[0];
        if (glow != NULL) {
            if (glow->unk3B > updateRate * 8) {
                glow->unk3B -= updateRate * 8;
            } else {
                glow->unk3B = 0;
            }
        }
    }
    for (i = 0, mask = 1; i < 4; i++, mask <<= 1) {
        cone = player->jetCones[i];
        if (cone != NULL) {
            length = cone->length;
            intensity = player->jetIntensity[i];
            phase = player->jetPhase[i];
            switch (player->jetState[i]) {
                case 0:
                    intensity = 0;
                    if (player->unk14A & mask) {
                        triggers = obj->unk84;
                        obj->unk84 = startTriggers;
                        partUpdateTriggers(obj, 2);
                        obj->unk84 = triggers;
                        player->jetState[i] = 1;
                    }
                    break;
                case 1:
                    intensity += updateRate * 32;
                    length = (cone->length * intensity) >> 7;
                    if (intensity > 255) {
                        intensity = 255;
                        if (glow != NULL) {
                            glow->unk3B = 128;
                        }
                        if (player->unk14A & mask) {
                            player->jetState[i] = 2;
                        } else {
                            player->jetState[i] = 3;
                        }
                    }
                    break;
                case 2:
                    intensity += updateRate * 16;
                    if (intensity > 255) {
                        intensity = 255;
                    }
                    phase += updateRate * 16;
                    length = ((mathSin(phase << 8) + 0x18000) * ((length * intensity) >> 8)) >> 16;
                    obj->unk84 = burnTriggers;
                    if (!(player->unk14A & mask)) {
                        player->jetState[i] = 3;
                    }
                    break;
                case 3:
                    intensity -= updateRate * 8;
                    if (intensity <= 0) {
                        intensity = 0;
                        player->jetState[i] = 0;
                    } else {
                        phase += updateRate * 16;
                        length = ((mathSin(phase << 8) + 0x18000) * ((length * intensity) >> 8)) >> 16;
                        if (player->unk14A & mask) {
                            player->jetState[i] = 2;
                        }
                    }
                    break;
            }
            player->jetIntensity[i] = intensity;
            player->jetPhase[i] = phase;
            if (intensity != 0) {
                fxMakeConeTextureCoords(cone, player->jetPhase[i] << 8);
                fxMakeConeLength(cone, length, player->jetIntensity[i]);
            }
        }
    }
}

void controlAlignToGround(Object *obj, ControlPlayer *player, Vec3f *normal, s32 updateRate) {
    s32 pad;
    s32 onSurface;
    f32 sine;
    f32 cosine;
    f32 x;
    f32 y;
    f32 z;
    s16 roll;
    s16 pitch;

    onSurface = FALSE;
    switch (player->character) {
        case 0:
        case 4:
            if (player->unk568 == 2 || player->unk568 == 10) {
                onSurface = TRUE;
            }
            break;
        case 1:
        case 5:
            if (player->unk568 == 2 || player->unk568 == 10) {
                onSurface = TRUE;
            }
            break;
        case 2:
        case 6:
            if (player->surface->unk5 & player->unk532) {
                onSurface = TRUE;
            }
            break;
        case 3:
        case 7:
            if (player->surface->unk5 & player->unk532) {
                onSurface = TRUE;
            }
            break;
    }
    roll = 0;
    pitch = 0;
    if (onSurface) {
        sine = Sinf(-obj->segment.trans.rotation.x);
        cosine = Cosf(-obj->segment.trans.rotation.x);
        x = (normal->z * sine) + (normal->x * cosine);
        y = normal->y;
        z = (normal->z * cosine) - (normal->x * sine);
        roll = Arctanf(-x, y);
        pitch = Arctanf(z, y);
    }
    roll += player->unk120;
    pitch += player->unk11E;
    obj->segment.trans.rotation.z =
        dAngle(obj->segment.trans.rotation.z, roll, 1.0f - Powerf(CONTROL_RATE(0.96f, 0.9522f), updateRate));
    obj->segment.trans.rotation.y =
        dAngle(obj->segment.trans.rotation.y, pitch, 1.0f - Powerf(CONTROL_RATE(0.96f, 0.9522f), updateRate));
}

void controlHalfTurn(Object *obj, ControlPlayer *player, f32 *speed, s16 *yaw, s16 startRange, s16 endRange,
                     s32 *started, f32 scale, f32 updateRate) {
    f32 sine;
    f32 cosine;
    f32 dx;
    f32 dz;
    f32 joyX;
    f32 joyY;
    s16 diff;

    *started = FALSE;
    if ((controlModeKeys->strafe & controlDkeys) || player->unk569 ||
        (player->unk1F4 && !frontGetTargetControl(player->playerIndex)) ||
        (player->unk568 != 0 && player->unk568 != 2)) {
        player->halfTurning = FALSE;
    } else if (!player->halfTurning) {
        diff = obj->segment.trans.rotation.x - *yaw;
        if (diff < -startRange || startRange < diff) {
            player->halfTurnYaw = obj->segment.trans.rotation.x;
            player->halfTurning = TRUE;
            player->halfTurnStop = FALSE;
            if (player->unk4 < -2.5f) {
                player->unk576 = 2;
                player->halfTurnStop = TRUE;
                *started = TRUE;
            }
        }
    } else {
        if (player->halfTurnStop) {
            player->unk576 = 2;
            *speed = 0.0f;
        } else {
            dx = -Sinf(player->halfTurnYaw);
            dz = -Cosf(player->halfTurnYaw);
            sine = Sinf(obj->segment.trans.rotation.x);
            cosine = Cosf(obj->segment.trans.rotation.x);
            joyX = controlXjoy;
            joyY = -controlYjoy;
            dx *= (joyX * cosine) + (joyY * sine);
            dz *= (joyY * cosine) - (joyX * sine);
            *speed = sqrtf((dx * dx) + (dz * dz)) * scale;
        }
        diff = player->halfTurnYaw - *yaw;
        if (-startRange < diff && diff < startRange) {
            player->halfTurning = FALSE;
        }
        diff = *yaw - obj->segment.trans.rotation.x;
        if (-endRange < diff && diff < endRange) {
            player->halfTurning = FALSE;
        }
        if (!player->halfTurning) {
            if (*speed > 0.0f) {
                *speed = -*speed;
            }
            if (player->unk4 > 0.0f) {
                player->unk4 = -player->unk4;
            }
            player->unk576 = 0;
        }
    }
}

void controlUpdateBreathing(ControlPlayer *player, f32 updateRate) {
    f32 temp;
    f32 effort;

    if (player->unk568 == 10) {
        player->breathTime = 0;
        player->breathStarted = FALSE;
    }
    effort = player->unk4;
    if (effort < 0.0f) {
        effort = -effort;
    }
    temp = player->unk10;
    if (temp < 0.0f) {
        temp = -temp;
    }
    if (effort < temp) {
        effort = temp;
    }
    if (effort >= 4.0f) {
        effort = 1.0f;
    } else {
        effort *= 0.25f;
    }
    if (player->breathEffort < effort) {
        temp = CONTROL_RATE(0.0013f, 0.00156f);
    } else {
        temp = CONTROL_RATE(0.0025f, 0.003f);
    }
    player->breathEffort += (effort - player->breathEffort) * (1.0f - Powerf(1.0f - temp, (s32) updateRate));
    player->breathPhase += updateRate / (180.0f + (-130.0f * player->breathEffort));
    if (player->breathPhase >= 1.0f) {
        player->breathTime = (180.0f + (-130.0f * player->breathEffort)) * 0.2f;
        player->breathStarted = TRUE;
        player->breathPhase -= 1.0f;
    } else {
        player->breathTime -= (s32) updateRate;
        if (player->breathTime < 0) {
            player->breathTime = 0;
        }
        player->breathStarted = FALSE;
    }
}

s32 controlGroundHits(Object *obj, ControlPlayer *player, f32 updateRate) {
    Object *crusher;
    u8 bit;
    s32 pad;
    s32 count;
    s32 hits;
    s32 nearest;
    TrackIntersect results[8];
    Vec3f points[8];
    Vec3f offsets[8];
    f32 radii[8];
    Vec3f normal;
    Vec3f normalSum;
    f32 x;
    f32 y;
    f32 z;
    f32 length;
    f32 speed;
    s32 i;
    u32 bits;
    s32 stuck;
    s32 blocked;
    s32 flags;
    s32 slide;
    TrackIntersect *hit;
    u32 mask;
    Vec3f *from;
    Vec3f *point;
    Vec3f *offset;
    u16 surfaces[8];
    s32 pad3;

    mask = player->unk531;
    count = player->unk530;
    controlUpdateCollisionPoints(obj, player, updateRate);
    from = player->unk3C4;
    point = points;
    offset = offsets;
    for (i = 0; i < player->unk530; i++) {
        point->x = from->x;
        point->y = from->y;
        point->z = from->z;
        radii[i] = player->surface->points[i]->radius;
        surfaces[i] = player->surface->points[i]->surface;
        if (mask & 1) {
            surfaces[i] |= 0x40;
        }
        offset->x = point->x - obj->segment.trans.x_position;
        offset->y = point->y - obj->segment.trans.y_position;
        offset->z = point->z - obj->segment.trans.z_position;
        from++;
        point++;
        offset++;
        mask >>= 1;
    }
    trackMakePolylist(count, player->unk484, points, radii, player->unk518, player->unk51C, player->unk514);
    hits = trackGetPlayerIntersect(obj, &obj->segment.trans.position, player->unk484, points, radii, offsets, surfaces,
                                   results, count, &nearest, &normalSum);
    flags = 0;
    stuck = FALSE;
    blocked = FALSE;
    if ((hits & 0x11110000) == 0x11110000) {
        obj->segment.trans.x_position = player->unk524.x;
        obj->segment.trans.y_position = player->unk524.y;
        obj->segment.trans.z_position = player->unk524.z;
        blocked = TRUE;
        flags = 2;
    } else if ((hits & 0xFFFF0000) == 0xFFFF0000) {
        obj->segment.trans.x_position = player->unk524.x;
        obj->segment.trans.y_position = player->unk524.y;
        obj->segment.trans.z_position = player->unk524.z;
        flags = 2;
        stuck = TRUE;
    }
    slide = -1;
    player->unk532 = 0;
    player->unk533 = 0;
    player->unk534 = 0;
    player->unk184 = 1;
    crusher = NULL;
    bit = 1;
    player->unk187 = 0;
    player->platform = NULL;
    player->unk520 = 0;
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    bits = hits;
    for (i = 0; i < count; i++) {
        hit = &results[i];
        if ((bits & 1) && (hit->hitFlags & 1)) {
            if (hit->hitFlags & 0x12) {
                if (hit->unk26 && (hit->batchFlags & 0xCE000000)) {
                    slide = i;
                } else {
                    player->unk532 |= bit;
                    if ((hit->hitFlags & 0x10) && (surfaces[i] & 0x22) && hit->obj != NULL) {
                        player->platform = hit->obj;
                    }
                    if (((hit->hitFlags & 2) && (hit->hitFlags & 0x10)) || hit->unk27 >= 2) {
                        if (surfaces[i] & 0x22) {
                            player->unk184 = 0;
                        }
                    }
                }
            }
            if (hit->hitFlags & 0x48) {
                player->unk534 |= bit;
                if (hit->hitFlags & 0x40) {
                    crusher = hit->obj;
                }
            }
            if (hit->hitFlags & 0x24) {
                player->unk533 |= bit;
                flags |= 1;
                if (player->ledgeObj == NULL && (hit->hitFlags & 0x20)) {
                    player->unk184 = 0;
                }
            }
            if (hit->hitFlags & 0x80) {
                if (surfaces[i] & 0x22) {
                    player->unk532 |= bit;
                }
                stuck |= 2;
            }
        }
        if ((bits & 1) && (hit->hitFlags & 0x12)) {
            x += hit->normal.x;
            y += hit->normal.y;
            z += hit->normal.z;
        }
        player->unk4E4[i] = hit->surfaceType;
        player->unk4EC[i] = hit->batchFlags;
        player->unk520 |= hit->batchFlags;
        bit <<= 1;
        bits >>= 1;
    }
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 0.0f;
    if (hits) {
        length = sqrtf((x * x) + (y * y) + (z * z));
        if (length > 0.0f) {
            normal.x = x / length;
            normal.y = y / length;
            normal.z = z / length;
        }
    }
    controlAlignToGround(obj, player, &normal, updateRate);
    if (blocked) {
        if (crusher != NULL && OBJ_PLATFORM(crusher)->moved) {
            player->unk187 = 1;
            flags |= 4;
        } else if (player->platform != NULL && OBJ_PLATFORM(player->platform)->moved) {
            player->unk187 = 2;
        }
    } else if (stuck) {
        x = normalSum.f[0];
        z = normalSum.f[2];
        length = (x * x) + (z * z);
        if (length > 0.0f) {
            length = sqrtf(length);
            x /= length;
            z /= length;
            player->unk149 = 10;
            player->unk6C = x * 5.0f;
            player->unk70 = z * 5.0f;
        }
    } else if ((player->unk520 & 0x8000) && player->unk568 != 10) {
        x = normalSum.f[0];
        y = normalSum.f[1];
        z = normalSum.f[2];
        length = (x * x) + (z * z);
        if (length > 0.0f) {
            length = sqrtf(length);
            if (y < length) {
                x /= length;
                z /= length;
                player->unk149 = 20;
                player->unk6C = x * 5.0f;
                player->unk70 = z * 5.0f;
            }
        }
    } else if (nearest >= 0) {
        x = results[nearest].normal.x;
        z = results[nearest].normal.z;
        length = (x * x) + (z * z);
        if (length > 0.0f) {
            if (levelGetNumber() == 129) {
                speed = 8.0f;
            } else {
                speed = 20.0f;
            }
            length = sqrtf(length);
            x /= length;
            z /= length;
            player->unk149 = 10;
            player->unk6C = x * speed;
            player->unk70 = z * speed;
        }
    } else if (slide != -1 && obj->segment.unk20 < 0.0f) {
        x = results[slide].normal.x;
        z = results[slide].normal.z;
        length = (x * x) + (z * z);
        if (length > 0.0f) {
            length = sqrtf(length);
            x /= length;
            z /= length;
            player->unk149 = 5;
            player->unk6C = x * 5.0f;
            player->unk70 = z * 5.0f;
        }
    }
    offset = points;
    point = player->unk484;
    for (i = 0; i < count; i++) {
        point->x = offset->x;
        point->y = offset->y;
        point->z = offset->z;
        point++;
        offset++;
    }
    return flags;
}

void controlSetTransition(Object *obj, ControlPlayer *player, ControlSurface *surfaces, u8 index) {
    Vec3f *point;
    Vec3f *step;
    ControlSurface *surface;
    s32 i;
    f32 time;

    surface = &surfaces[index];
    if (surface != player->surface) {
        player->unk531 = surface->unk4;
        player->unk535 = surface->time;
        player->surface = surface;
        time = player->unk535;
        point = player->unk364;
        step = player->unk424;
        for (i = 0; i < player->unk530; i++) {
            step->x = (player->surface->points[i]->x - point->x) / time;
            step->y = (player->surface->points[i]->y - point->y) / time;
            step->z = (player->surface->points[i]->z - point->z) / time;
            point++;
            step++;
        }
    }
}

void controlUpdateCollisionPoints(Object *obj, ControlPlayer *player, f32 updateRate) {
    Vec3f *point;
    Vec3f *local;
    Vec3f *step;
    f32 time;
    s32 left;
    s32 i;
    s32 pad;
    Vec3s rotation;

    rotation.x = obj->segment.trans.rotation.x;
    if (player->unk568 == 4 && (player->character & 3) != 2) {
        rotation.y = player->unk12A;
        rotation.z = player->unk12C;
    } else {
        rotation.y = obj->segment.trans.rotation.y;
        rotation.z = obj->segment.trans.rotation.z;
    }
    if (player->unk535 > 0) {
        left = player->unk535 - (s32) updateRate;
        if (left >= 0) {
            player->unk535 -= (s32) updateRate;
            time = updateRate;
        } else if (left < 0) {
            time = player->unk535;
            player->unk535 = 0;
        }
    } else {
        time = 0.0f;
    }
    local = player->unk364;
    point = player->unk3C4;
    step = player->unk424;
    for (i = 0; i < player->unk530; i++) {
        if (time > 0.0f) {
            local->x += step->x * time;
            local->y += step->y * time;
            local->z += step->z * time;
        }
        point->x = local->x;
        point->y = local->y;
        point->z = local->z;
        if (player->surface->points[i]->rotates) {
            mathOneFloatRPY(&rotation, point);
        }
        point->x += obj->segment.trans.x_position;
        point->y += obj->segment.trans.y_position;
        point->z += obj->segment.trans.z_position;
        local++;
        point++;
        step++;
    }
}

void controlPlatform(Object *obj, ControlPlayer *player, f32 updateRate) {
    Object *platform;
    PlatformState *state;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 x;
    f32 y;
    f32 z;
    s16 yaw;
    u8 index;

    player->unk524.x = player->unk3C.x;
    player->unk524.y = player->unk3C.y;
    player->unk524.z = player->unk3C.z;
    platform = player->platform;
    if (platform != NULL) {
        state = OBJ_PLATFORM(platform);
    } else {
        state = NULL;
    }
    if (state != NULL && state->moved) {
        yaw = platform->segment.trans.rotation.x - state->rotY;
        if (player->halfTurning) {
            player->halfTurnYaw += yaw;
        }
        if (player->unk568 == 8 || player->unk568 == 6 || player->unk568 == 7 || player->unk568 == 12) {
            controlUpdatePlatformLedge(obj, player, &x, &y, &z);
            dx = x - obj->segment.trans.x_position;
            dy = y - obj->segment.trans.y_position;
            dz = z - obj->segment.trans.z_position;
        } else {
            index = state->matrixIndex;
            mathMtxXFMF(state->worldToModel[index ^ 1], obj->segment.trans.x_position, obj->segment.trans.y_position,
                        obj->segment.trans.z_position, &dx, &dy, &dz);
            mathMtxXFMF(state->modelToWorld[index], dx, dy, dz, &x, &y, &z);
            dx = x - obj->segment.trans.x_position;
            dy = y - obj->segment.trans.y_position;
            dz = z - obj->segment.trans.z_position;
        }
        if (player->unk568 == 8 || player->unk568 == 7) {
            player->manualYaw = player->ledgeYaw;
        } else {
            player->manualYaw += yaw;
        }
        objMoveXYZ(obj, dx, dy, dz);
        player->unk3C.x += dx;
        player->unk3C.y += dy;
        player->unk3C.z += dz;
    }
}

void controlAttitude(Object *obj, ControlPlayer *player, f32 updateRate) {
    if (player->unk568 == 8 || player->unk568 == 6 || player->unk568 == 7 || player->unk568 == 12) {
        obj->segment.trans.rotation.z = player->unk120 = player->ledgePitch;
    }
}

void controlUpdatePlatformLedge(Object *obj, ControlPlayer *player, f32 *x, f32 *y, f32 *z) {
    PlatformState *state;
    ControlLedge *ledge;
    Vec3f pos;
    Vec3f point;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    Vec3s rotation;
    u8 other;
    u8 index;

    state = OBJ_PLATFORM(player->platform);
    index = state->matrixIndex;
    other = state->matrixIndex ^ 1;
    ledge = &player->ledge;
    dx = ledge->end.x - ledge->start.x;
    dy = ledge->end.y - ledge->start.y;
    dz = ledge->end.z - ledge->start.z;
    point.f[0] = ledge->start.x + (ledge->position * dx);
    point.f[1] = ledge->start.y + (ledge->position * dy);
    point.f[2] = ledge->start.z + (ledge->position * dz);
    mathMtxXFMF(state->modelToWorld[other], point.f[0], point.f[1], point.f[2], &pos.x, &pos.y, &pos.z);
    pos.x -= obj->segment.trans.x_position;
    pos.y -= obj->segment.trans.y_position;
    pos.z -= obj->segment.trans.z_position;
    mathMtxXFMF(state->modelToWorld[index], ledge->start.x, ledge->start.y, ledge->start.z, &x0, &y0, &z0);
    mathMtxXFMF(state->modelToWorld[index], ledge->end.x, ledge->end.y, ledge->end.z, &x1, &y1, &z1);
    dx = x1 - x0;
    dy = y1 - y0;
    dz = z1 - z0;
    player->ledgeYaw = (Arctanf(dx, dz) - 0x4000) & 0xFFF0;
    length = sqrtf((dx * dx) + (dz * dz));
    player->ledgePitch = Arctanf(dy, length) & 0xFFF0;
    point.f[0] = (ledge->position * dx) + x0;
    point.f[1] = (ledge->position * dy) + y0;
    point.f[2] = (ledge->position * dz) + z0;
    player->ledgeY = point.f[1];
    rotation.x = -player->unk122;
    rotation.y = 0;
    rotation.z = -player->unk126;
    mathOneFloatYPR(&rotation, &pos);
    rotation.x = player->ledgeYaw;
    rotation.y = 0;
    rotation.z = player->ledgePitch;
    mathOneFloatRPY(&rotation, &pos);
    *x = point.f[0] - pos.x;
    *y = point.f[1] - pos.y;
    *z = point.f[2] - pos.z;
}

void controlHangOK(Object *obj, ControlPlayer *player, f32 speed, f32 angle, f32 updateRate, LedgeDef *def) {
    Object *ledgeObj;
    s32 found;
    ControlLedge adjacent;
    PlatformState *state;
    Vec3f pos;
    Vec4f normal;
    ControlLedge *ledge;
    f32 length;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 sine;
    f32 cosine;
    f32 distance;
    s32 pad;
    f32 forwardSpeed;
    f32 sideSpeed;
    u16 turn;
    s32 ok;
    s16 yaw;
    s16 roll;
    s16 pitch;
    s16 ledgeYaw;
    u8 index;
    f32 yawSine;
    f32 yawCosine;
    f32 angleCosine;

    if (player->unk184) {
        ledge = &player->ledge;
        if (player->platform != NULL) {
            found = hitGetLedgeCrossed(&player->unk3C, &obj->segment.trans.position, ledge, &ledgeObj);
        } else {
            found = trackGetLedgeCrossed(&player->unk3C, &obj->segment.trans.position, ledge);
        }
        if (found == -1) {
            if (player->platform != NULL) {
                state = OBJ_PLATFORM(player->platform);
                index = state->matrixIndex;
                mathMtxXFMF(state->modelToWorld[index], ledge->start.x, ledge->start.y, ledge->start.z, &x0, &y0, &z0);
                mathMtxXFMF(state->modelToWorld[index], ledge->end.x, ledge->end.y, ledge->end.z, &x1, &y1, &z1);
                matrixTransposeVectorMultiply(state->worldToModel[index], ledge->plane, &normal);
            } else {
                x0 = ledge->start.x;
                y0 = ledge->start.y;
                z0 = ledge->start.z;
                x1 = ledge->end.x;
                y1 = ledge->end.y;
                z1 = ledge->end.z;
                normal.x = ledge->plane->x;
                normal.y = ledge->plane->y;
                normal.z = ledge->plane->z;
            }
            dx = x1 - x0;
            dy = y1 - y0;
            dz = z1 - z0;
            pos.f[0] = (ledge->position * dx) + x0;
            pos.f[1] = (ledge->position * dy) + y0;
            pos.f[2] = (ledge->position * dz) + z0;
            length = sqrtf((dx * dx) + (dz * dz));
            ledgeYaw = Arctanf(dx, dz);
            pitch = Arctanf(dy, length);
            sine = Sinf(-ledgeYaw);
            cosine = Cosf(-ledgeYaw);
            roll = Arctanf((normal.z * sine) + (normal.x * cosine), normal.y);
            ok = FALSE;
            forwardSpeed = player->unk4;
            sideSpeed = player->unk10;
            yaw = ledgeYaw - 0x4000;
            angleCosine = Cosf((s32) angle);
            yawCosine = Cosf(yaw);
            yawSine = Sinf(yaw);
            sine = Sinf((s32) angle);
            if (-def->maxSpeed < forwardSpeed && forwardSpeed < def->maxSpeed && -def->maxSideSpeed < sideSpeed &&
                sideSpeed < def->maxSideSpeed) {
                ok = TRUE;
            } else if (speed == 0.0f && (forwardSpeed != 0.0f || sideSpeed != 0.0f)) {
                ok = TRUE;
            } else if ((sine * yawSine) + (yawCosine * angleCosine) > 0.0f) {
                ok = TRUE;
            }
            if (ok) {
                if (obj->segment.trans.y_position - 10.0f < pos.f[1] && pos.f[1] < obj->segment.trans.y_position + 10.0f) {
                    obj->segment.trans.x_position = pos.f[0];
                    obj->segment.trans.y_position = pos.f[1];
                    obj->segment.trans.z_position = pos.f[2];
                    player->unk568 = 6;
                    player->unk579 = def->turnTime;
                    player->unk578 = def->moveTime;
                    player->ledgeTurn = player->manualYaw - yaw;
                    player->ledgeTurn /= def->turnTime;
                    player->ledgeStepX = def->distance / def->moveTime;
                    player->unk576 = 0;
                    player->halfTurning = FALSE;
                    player->ledgeObj = player->platform;
                    player->ledgePitch = pitch;
                    player->ledgeRoll = roll;
                    player->ledgeYaw = yaw;
                    player->ledgeY = pos.f[1];
                    player->unk1F4 = 0;
                    if (player->platform != NULL) {
                        found = hitGetAdjacentLedge(ledge, &adjacent);
                    } else {
                        found = trackGetAdjacentLedge(ledge, &adjacent);
                    }
                    player->ledgeStepZ = 0.0f;
                    if (found) {
                        if (player->platform != NULL) {
                            mathMtxXFMF(state->modelToWorld[index], adjacent.start.x, adjacent.start.y, adjacent.start.z,
                                        &x0, &y0, &z0);
                            mathMtxXFMF(state->modelToWorld[index], adjacent.end.x, adjacent.end.y, adjacent.end.z, &x1,
                                        &y1, &z1);
                            turn = (s16) Arctanf(x1 - x0, z1 - z0);
                        } else {
                            turn = (s16) Arctanf(adjacent.end.x - adjacent.start.x, adjacent.end.z - adjacent.start.z);
                        }
                        yaw = (s16) turn - ledgeYaw;
                        if (yaw < -3000 || yaw > 3000) {
                            length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                            if (ledge->position < 0.5f) {
                                length *= ledge->position;
                                if (length < def->endDistance) {
                                    player->ledgeStepZ = (def->endDistance - length) / def->moveTime;
                                }
                            } else {
                                length *= 1.0f - ledge->position;
                                if (length < def->endDistance) {
                                    player->ledgeStepZ = -(def->endDistance - length) / def->moveTime;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void controlGrabOK(Object *obj, ControlPlayer *player, f32 arg2, s16 arg3, f32 updateRate, LedgeDef *def) {
    s32 found;
    Object *ledgeObj;
    PlatformState *state;
    Vec3f from;
    Vec3f to;
    Vec3f pos;
    Vec3f min;
    Vec3f max;
    f32 gravity;
    f32 speedY;
    f32 time;
    f32 discriminant;
    ControlLedge *ledge;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    f32 reach;
    s32 pad;
    Vec3s rotation;
    s16 pitch;
    s16 yaw;
    u8 index;

    if (obj->segment.unk20 < 0.0f && player->unk4 <= 0.0f) {
        reach = (player->unk4 / -5.0f) * 70.0f;
        if (reach < 20.0f) {
            reach = 20.0f;
        }
        from.x = obj->segment.trans.x_position;
        from.y = obj->segment.trans.y_position + def->height;
        from.z = obj->segment.trans.z_position;
        to.x = from.x - (Sinf(player->manualYaw) * reach);
        to.y = from.y;
        to.z = from.z - (Cosf(player->manualYaw) * reach);
        ledgeObj = NULL;
        ledge = &player->ledge;
        found = trackGetLedgeCrossed(&from, &to, ledge);
        if (!found) {
            min.x = obj->segment.trans.x_position - reach;
            min.y = obj->segment.trans.y_position;
            min.z = obj->segment.trans.z_position - reach;
            max.x = obj->segment.trans.x_position + reach;
            max.y = obj->segment.trans.y_position + 80.0f;
            max.z = obj->segment.trans.z_position + reach;
            hitMakePolylist(&min, &max, -1, 0, NULL);
            found = hitGetLedgeCrossed(&from, &to, ledge, &ledgeObj);
        }
        if (found == 1) {
            if (ledgeObj != NULL) {
                state = OBJ_PLATFORM(ledgeObj);
                index = state->matrixIndex;
                mathMtxXFMF(state->modelToWorld[index], ledge->start.x, ledge->start.y, ledge->start.z, &x0,
                            &y0, &z0);
                mathMtxXFMF(state->modelToWorld[index], ledge->end.x, ledge->end.y, ledge->end.z, &x1, &y1,
                            &z1);
            } else {
                x0 = ledge->start.x;
                y0 = ledge->start.y;
                z0 = ledge->start.z;
                x1 = ledge->end.x;
                y1 = ledge->end.y;
                z1 = ledge->end.z;
            }
            dx = x1 - x0;
            dy = y1 - y0;
            dz = z1 - z0;
            pos.f[0] = (ledge->position * dx) + x0;
            pos.f[1] = (ledge->position * dy) + y0;
            pos.f[2] = (ledge->position * dz) + z0;
            if (obj->segment.trans.y_position <= pos.f[1] && pos.f[1] < from.y) {
                length = sqrtf((dx * dx) + (dz * dz));
                yaw = Arctanf(dx, dz) - 0x4000;
                pitch = Arctanf(dy, length);
                pos.f[0] += def->distance * Sinf(yaw);
                pos.f[2] += def->distance * Cosf(yaw);
                rotation.x = yaw;
                rotation.y = 0;
                rotation.z = pitch;
                from.x = 0.0f;
                from.y = -def->height;
                from.z = 0.0f;
                mathOneFloatRPY(&rotation, &from);
                from.x += pos.f[0];
                from.y += pos.f[1];
                from.z += pos.f[2];
                dx = from.x - obj->segment.trans.x_position;
                dy = from.y - obj->segment.trans.y_position;
                dz = from.z - obj->segment.trans.z_position;
                gravity = -controlchr_gravity;
                speedY = obj->segment.unk20;
                discriminant = (speedY * speedY) + (2 * gravity * dy);
                if (discriminant > 0.0f) {
                    time = (-sqrtf(discriminant) - speedY) / gravity;
                    if (time >= 1.0f) {
                        player->unk568 = 12;
                        player->unk578 = time;
                        player->ledgeStepX = dx / player->unk578;
                        player->ledgeTurn = player->manualYaw - yaw;
                        player->ledgeStepZ = dz / player->unk578;
                        player->ledgeTurn /= player->unk578;
                        player->ledgePitch = pitch;
                        player->ledgeYaw = yaw;
                        player->ledgeY = pos.f[1];
                        if (ledgeObj != NULL) {
                            player->ledgeObj = ledgeObj;
                        } else {
                            player->ledgeObj = NULL;
                        }
                    }
                }
            }
        }
    }
}

void controlSquashCheckPrior(Object *obj, ControlPlayer *player, s32 updateRate) {
    s32 i;
    Vec3f *local;
    Vec3f *point;
    Object *hitObj;
    Object *squasher;
    f32 top;
    Vec3f points[8];
    Vec3f min;
    Vec3f max;
    u32 mask;
    f32 height;
    s32 pad;
    PlatformState *state;
    Vec3s rotation;

    min.x = obj->segment.trans.x_position - player->surface->radius;
    min.y = obj->segment.trans.y_position;
    min.z = obj->segment.trans.z_position - player->surface->radius;
    max.x = obj->segment.trans.x_position + player->surface->radius;
    max.y = obj->segment.trans.y_position + player->surface->height;
    max.z = obj->segment.trans.z_position + player->surface->radius;
    hitCrateCheck(&min, &max, player->platform);
    if (player->unk568 == 6 || player->unk568 == 8 || player->unk568 == 7 || player->unk568 == 12) {
        rotation.x = obj->segment.trans.rotation.x;
        rotation.y = obj->segment.trans.rotation.y;
        rotation.z = obj->segment.trans.rotation.z;
        local = player->unk364;
        point = points;
        for (i = 0; i < player->unk530; i++) {
            point->x = local->x;
            point->y = local->y;
            point->z = local->z;
            if (player->surface->points[i]->rotates) {
                mathOneFloatRPY(&rotation, point);
            }
            point->x += obj->segment.trans.x_position;
            point->y += obj->segment.trans.y_position;
            point->z += obj->segment.trans.z_position;
            local++;
            point++;
        }
        mask = player->unk531;
        top = obj->segment.trans.y_position + player->surface->height;
        squasher = NULL;
        local = points;
        for (i = 0; i < player->unk530; i++) {
            if (!(mask & 1)) {
                hitObj = hitSquashCheck(local, player->surface->points[i]->radius, player->platform, &height);
                if (hitObj != NULL && height <= top) {
                    top = height;
                    squasher = hitObj;
                }
            }
            local++;
            mask >>= 1;
        }
        if (squasher != NULL) {
            if (player->platform != NULL) {
                player->unk186 = CONTROL_RATE(30, 25);
                player->unk514 = player->platform;
                player->platform = NULL;
                player->ledgeObj = NULL;
            } else {
                player->unk186 = CONTROL_RATE(30, 25);
                player->unk514 = squasher;
                player->unk149 = 10;
                player->unk6C = Sinf(player->manualYaw) * 5.0f;
                player->unk70 = Cosf(player->manualYaw) * 5.0f;
            }
        } else if (player->platform != NULL && (state = OBJ_PLATFORM(player->platform))->moved) {
            if (trackCylinderHeights(obj->segment.trans.x_position, obj->segment.trans.z_position,
                                     obj->segment.trans.y_position,
                                     obj->segment.trans.y_position + player->surface->height + 20.0f,
                                     player->surface->radius, 0, 0, NULL)) {
                player->unk186 = CONTROL_RATE(30, 25);
                player->unk514 = player->platform;
                player->platform = NULL;
                player->ledgeObj = NULL;
            }
        }
    }
}

void controlSquashCheckPost(Object *obj, ControlPlayer *player, s32 updateRate) {
    Vec3f *point;
    Object *squasher;
    Object *hitObj;
    f32 top;
    f32 height;
    s32 i;
    u32 mask;
    f32 x;
    f32 z;
    s16 yaw;
    s32 pad[2];

    if (player->unk186) {
        player->unk186 -= updateRate;
        if (player->unk186 <= 0) {
            player->unk514 = NULL;
            player->unk186 = 0;
        }
    }
    if (player->unk187 == 1) {
        player->unk188 = 1;
    } else if (player->unk187 == 2) {
        player->unk186 = CONTROL_RATE(30, 25);
        player->unk514 = player->platform;
        player->platform = NULL;
        squasher = player->unk514;
        top = obj->segment.trans.x_position - squasher->segment.trans.x_position;
        z = obj->segment.trans.z_position - squasher->segment.trans.z_position;
        yaw = Arctanf(top, z);
        player->unk149 = 10;
        player->unk6C = Sinf(yaw) * 10.0f;
        player->unk70 = Cosf(yaw) * 10.0f;
    }
    if (player->unk188) {
        mask = player->unk531;
        squasher = NULL;
        top = obj->segment.trans.y_position + player->surface->height;
        point = player->unk484;
        for (i = 0; i < player->unk530; i++) {
            if (!(mask & 1)) {
                hitObj = hitSquashCheck(point, player->surface->points[i]->radius, player->platform, &height);
                if (hitObj != NULL && height <= top) {
                    top = height;
                    squasher = hitObj;
                }
            }
            point++;
            mask >>= 1;
        }
        if (squasher != NULL) {
            if (player->platform != NULL) {
                player->unk186 = updateRate;
                player->unk514 = squasher;
                player->unk4C = (top - obj->segment.trans.y_position) / player->surface->height;
                player->unk57A = 0;
                if (obj->segment.unk20 > 0.0f) {
                    obj->segment.unk20 = 0.0f;
                }
            } else {
                player->unk186 = updateRate;
                player->unk514 = squasher;
                if (OBJ_SQUASH_YAW(squasher) == 0) {
                    yaw = Arctanf(obj->segment.trans.x_position - squasher->segment.trans.x_position,
                                  obj->segment.trans.z_position - squasher->segment.trans.z_position);
                } else {
                    yaw = (OBJ_SQUASH_YAW(squasher) * 182) + 0x8000;
                }
                x = Sinf(yaw) * 5.0f;
                z = Cosf(yaw) * 5.0f;
                player->unk149 = 10;
                player->unk6C = x;
                player->unk70 = z;
                player->unk4C = (top - obj->segment.trans.y_position) / player->surface->height;
                player->unk57A = 0;
                if (obj->segment.unk20 > 0.0f) {
                    obj->segment.unk20 = 0.0f;
                }
            }
        } else {
            player->unk188 = 0;
        }
    }
}

void controlUpdateSquashScale(ControlPlayer *player, f32 updateRate) {
    if (player->unk48 < player->unk4C) {
        player->unk48 += (((player->unk4C - player->unk48) * 0.125f) + 0.02f) * updateRate;
        if (player->unk48 >= player->unk4C) {
            player->unk48 = player->unk4C;
            player->unk4C = 1.0f;
        }
    } else {
        player->unk48 += (((player->unk4C - player->unk48) * 0.125f) - 0.02f) * updateRate;
        if (player->unk48 <= player->unk4C) {
            player->unk48 = player->unk4C;
            player->unk4C = 1.0f;
        }
    }
}

s32 controlCeiling(f32 x, f32 y, f32 z, f32 height, f32 radius) {
    TrackIntersect hit;
    Vec3f start;
    Vec3f end;
    s32 clear;

    clear = TRUE;
    start.x = x;
    start.y = y;
    start.z = z;
    end.x = x;
    end.y = y + height;
    end.z = z;
    trackMakePolylist(1, &start, &end, &radius, 0, 0, 0);
    if (trackGetIntersect(NULL, &start, &end, radius, 1, &hit)) {
        if (hit.hitFlags & 0x48) {
            clear = FALSE;
        }
    }
    return clear;
}

void controlDisableJoypad(s32 arg0) {
    disablejoy = arg0;
}

void controlReadJoypad(s32 player) {
    if (player >= 0 && player < MAXCONTROLLERS && !disablejoy) {
        controlXjoy = joyGetStickX(player);
        controlAbsXjoy = joyGetAbsX(player);
        controlYjoy = joyGetStickY(player);
        controlAbsYjoy = joyGetAbsY(player);
        controlKeys = joyGetButtons(player);
        controlDkeys = joyGetPressed(player);
        controlReleasedKeys = joyGetReleased(player);
    } else {
        controlXjoy = 0;
        controlAbsXjoy = 0;
        controlYjoy = 0;
        controlAbsYjoy = 0;
        controlKeys = 0;
        controlDkeys = 0;
        controlReleasedKeys = 0;
    }
}

#ifndef VERSION_kiosk
/* Players supply paired event masks. The retail code only uses the first
 * to select the motor settings. IDO removes the secondary accumulation. */
void controlSetRumble(s32 controllerIndex, s32 flags, s32 secondaryFlags, s32 event, s32 damage) {
    if (event >= 0 && event < 8) {
        flags |= D_800A2DD8_A39D8[event];
        secondaryFlags |= D_800A2DE0_A39E0[event];
    }
    if (damage >= 32) {
        if (damage >= 128) {
            flags |= 4;
            secondaryFlags |= 1;
        } else if (damage >= 64) {
            flags |= 2;
            secondaryFlags |= 1;
        } else {
            flags |= 1;
            secondaryFlags |= 1;
        }
    }
    if (flags) {
        rumbleMax(controllerIndex, rumbletime_bytes[flags & 7], rumbletime_floats[flags & 7]);
    }
}
#endif

s32 controlGetMaxCharge(MultiCharacter *character, s32 weapon) {
    u8 *charge;

    switch (weapon) {
        case 6:
            return 110;
        case 4:
            return 30;
        default:
            charge = &character->unk54[weapon];
            return *charge << 5;
    }
}

s32 controlGetWeaponCycleDirection(MultiCharacter *character, s32 weapon) {
    s32 up;
    s32 down;
    s32 bit;
    s32 start;

    start = 1 << character->unk70;
    weapon = 1 << weapon;
    up = 0;
    bit = start;
    while (bit != weapon) {
        if (character->unkA.half_unsigned & bit) {
            up++;
        }
        bit <<= 1;
        if (bit == 0x10000) {
            bit = 1;
        }
    }
    bit = start;
    down = 0;
    while (bit != weapon) {
        if (character->unkA.half_unsigned & bit) {
            down++;
        }
        if (bit == 1) {
            bit = 0x10000;
        }
        bit >>= 1;
    }
    if (down >= up) {
        return 2;
    }
    return 1;
}

// can_fire_weapon
s32 controlHasAmmoToFire(ControlPlayer *player, MultiCharacter *character) {
    u8 weapon;

    if (DebugAmmoFlag) {
        return TRUE;
    }
    weapon = character->unk70;
    if (weapon == 0 || character->unk14[weapon]) {
        return TRUE;
    }
    if (weapon == 13) {
        if (player->unk5CC != NULL && player->unk5CC->behaviorId == 0x59) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 controlUpdateWeapon(Object *obj, ControlPlayer *player, f32 updateRate) {
    f32 x;
    f32 y;
    f32 z;
    s32 nextWeapon;
    s32 found;
    s32 fire;
    s32 delta;
    s32 shot;
    s32 canFire;
    MultiCharacter *character;
    s32 hasAmmo;
    WeaponDef *def;
    s32 maxCharge;
    s32 stopped;
    ShockerData *shocker;
    s32 delay;
    u8 *colour;
    Object *linked;
    u8 weapon;

    delta = updateRate;
    fire = FALSE;
    shot = -1;
    canFire = controlCharacterCanFire(obj, player);
    character = mainGetGameCharacter(player->playerIndex, player->character);
    hasAmmo = controlHasAmmoToFire(player, character);
    weapon = character->unk70;
    maxCharge = controlGetMaxCharge(character, weapon);
    shocker = NULL;
    stopped = FALSE;
    colour = &D_800A2E10_A3A10[character->unk70 * 3];
    if (player->unk558 != NULL) {
        changeLightColour(player->unk558, colour[0], colour[1], colour[2]);
    }
    if (character->unk70 != 2 && character->unk70 != 4) {
        player->unk540_25 = FALSE;
    }
    if (player->unk560 != NULL) {
        shocker = (ShockerData *) player->unk560->racer;
    }
    if (player->unk542 > delta) {
        player->unk542 -= delta;
    } else {
        player->unk542 = 0;
    }
    linked = player->unk1A0;
    if (linked != NULL) {
        if ((player->unk568 & 0xF) == 10) {
            player->unk1A0 = NULL;
        } else if (character->unk70 == 12) {
            if (!(controlModeKeys->fire & controlDkeys)) {
                controlKeys &= ~controlModeKeys->fire;
                controlDkeys &= ~controlModeKeys->fire;
            } else {
                player->unk1A0 = NULL;
            }
        }
        if (player->unk1A0 == NULL) {
            ((LinkedObjectData *) linked->racer)->unk9C = 0;
            player->unk538 = CONTROL_RATE(60, 50);
            return -1;
        }
    }
    if ((controlModeKeys->fire & controlDkeys) && !hasAmmo) {
        found = FALSE;
        nextWeapon = D_800A2E40_A3A40[character->unk70];
        controlClearAimlocks(player);
        while (!found) {
            if (nextWeapon == -1 ||
                ((character->unkA.half_unsigned & (1 << nextWeapon)) && character->unk14[nextWeapon])) {
                found = TRUE;
            } else {
                nextWeapon = D_800A2E40_A3A40[nextWeapon];
            }
        }
        if (nextWeapon != -1) {
            player->unk540_28 = controlGetWeaponCycleDirection(character, nextWeapon);
            player->unk543_7 = TRUE;
            player->unk585 = nextWeapon;
            character->unk70 = nextWeapon;
        }
    }
#ifdef ANTI_TAMPER
    if (*(u16 *) ((s32) arithmeticSums + 12) != 0xE773) {
        player->unk543_7 = TRUE;
    }
#endif
    if (player->unk543_7) {
        if (controlModeKeys->fire & controlKeys) {
            controlKeys &= ~controlModeKeys->fire;
            controlDkeys &= ~controlModeKeys->fire;
        } else {
            player->unk543_7 = FALSE;
        }
    }
    if (!hasAmmo) {
        controlKeys &= ~controlModeKeys->fire;
        controlDkeys &= ~controlModeKeys->fire;
    }
    if (player->unk568 != 4 && player->unk2 != 0 && !controlThrowWeapon(character->unk70)) {
        controlGetGunBarrelPos(obj, player, &x, &y, &z);
        if (y <= player->unk5C) {
            if (character->unk70 == 3) {
                player->unk540_31 = FALSE;
                player->unk53E = 0;
                player->unk540_30 = FALSE;
                stopped = TRUE;
            }
            if ((controlModeKeys->fire & controlDkeys) && player->unkC0 == NULL) {
                amSndPlay(0x1C8, &player->unkC0);
                player->unk53A = 0x1C8;
            }
            controlKeys &= ~controlModeKeys->fire;
            controlDkeys &= ~controlModeKeys->fire;
        }
    }
    if (player->unk540_31) {
        if (player->unk53D != 0) {
            player->unk53D -= delta;
            if (player->unk53D <= 0) {
                player->unk53D = 0;
                fire = TRUE;
            }
        } else if (!canFire || (controlModeKeys->fire & controlKeys)) {
            stopped = TRUE;
            if (player->unk1F4 == 0) {
                player->unk1F4 = 15;
            }
            player->unk53E += delta;
            if (character->unk70 == 3) {
                player->unk53E += delta;
            }
            if (player->unk53E > maxCharge) {
                player->unk53E = maxCharge;
            }
        } else if (character->unk70 == 11) {
            if ((player->unk568 & ~0x20) != 10) {
                shot = character->unk70;
                player->unk53D = CONTROL_RATE(26, 22);
            } else {
                player->unk53D = 0;
                player->unk540_31 = FALSE;
            }
        } else {
            fire = TRUE;
        }
        if (fire) {
            player->unk540_31 = FALSE;
            player->unk53D = 0;
            player->unk538 = 0;
            if (player->unk1F6 == 0) {
                player->unk1F6 = 7;
                player->unk1F7 = ((weaponTable[weapon].unk2 * player->unk53E) >> 9) + weaponTable[weapon].unk2;
            }
            if (character->unk70 == 3) {
                shot = 3;
            }
            stopped = controlFireSelectedWeapon(obj, player, &weaponTable[weapon], updateRate);
            player->unk53E = 0x20;
        }
    } else if (canFire) {
        if (player->unk538 != 0) {
            player->unk538 -= delta;
            if (player->unk538 < 0) {
                player->unk538 = 0;
            }
        }
        if (player->unk53D != 0) {
            player->unk53D -= delta;
            if (player->unk53D <= 0) {
                stopped = controlFireSelectedWeapon(obj, player, &weaponTable[weapon], updateRate);
                player->unk53D = 0;
            }
        } else if (controlModeKeys->fire & controlKeys) {
            if (character->unk70 == 0) {
                if (player->unk542 < 0xD3 && player->unk538 == 0) {
                    player->unk542 += 0x2A;
                    player->unk540_31 = FALSE;
                    player->unk540_30 = FALSE;
                    def = &weaponTable[weapon];
                    stopped = FALSE;
                    player->unk53D = CONTROL_RATE(def->unk6, (def->unk6 * 5 + 3) / 6);
                    delay = player->unk1F8 * delta;
                    if (player->unk53D < delay) {
                        player->unk53D = delay;
                    }
                    if (player->unk1F6 == 0) {
                        player->unk1F6 = 7;
                        player->unk1F7 = def->unk2;
                    }
                    shot = 0;
                    if (player->unk53D == 0) {
                        stopped = controlFireSelectedWeapon(obj, player, def, updateRate);
                    }
                }
            } else {
                def = &weaponTable[weapon];
                if (def->unk6 == -1) {
                    player->unk540_31 = TRUE;
                    player->unk540_30 = FALSE;
                    stopped = TRUE;
                    if (character->unk70 == 3 && (controlModeKeys->fire & controlDkeys)) {
                        if (player->unkF0 != NULL) {
                            amSndStopXYZ(player->unkF0);
                        }
                        amSndPlayXYZ(0xFA, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                     obj->segment.trans.z_position, 4, &player->unkF0);
                    }
                } else if (player->unk538 == 0) {
                    stopped = FALSE;
                    player->unk540_31 = FALSE;
                    if (!player->unk540_30) {
                        if (def->unk6 == -2) {
                            player->unk540_30 = TRUE;
                            player->unk53D = 0;
                        } else {
                            player->unk540_30 = FALSE;
                            player->unk53D = CONTROL_RATE(def->unk6, (def->unk6 * 5 + 3) / 6);
                        }
                    }
                    if (player->unk540_30) {
                        player->unk53E -= delta;
                        if (player->unk53E <= 0) {
                            player->unk53E = 0;
                            stopped = TRUE;
                        }
                    }
                    delay = player->unk1F8 * delta;
                    if (player->unk53D < delay) {
                        player->unk53D = delay;
                    }
                    if (player->unk1F6 == 0) {
                        player->unk1F6 = 7;
                        player->unk1F7 = def->unk2;
                    }
                    shot = character->unk70;
                    if (character->unk70 == 13 && player->character != 2 && player->character != 6) {
                        if (player->unk5CC == NULL) {
                            player->unk53D = 0;
                            shot = -1;
                        } else if (player->unk5CC->behaviorId == 0x59) {
                            if (((HeldFlare *) player->unk5CC->racer)->unk1E < CONTROL_RATE(60, 50)) {
                                ((HeldFlare *) player->unk5CC->racer)->unk1E = CONTROL_RATE(60, 50);
                            }
                        }
                    }
                    if (player->unk53D == 0 && !stopped) {
                        stopped = controlFireSelectedWeapon(obj, player, def, updateRate);
                    }
                }
            }
            if (character->unk70 == 2 && player->unk53D == 0) {
                player->unk540_25 ^= 1;
            }
        } else {
            player->unk53D = 0;
            player->unk540_30 = FALSE;
            player->unk540_25 = FALSE;
            stopped = TRUE;
            if (character->unk70 != 1 && character->unk70 != 5 && character->unk70 != 7) {
                player->unk538 = 0;
            }
            if (weaponTable[weapon].unk6 == -2) {
                player->unk53E += delta;
                if (player->unk53E > maxCharge) {
                    player->unk53E = maxCharge;
                }
            } else {
                player->unk53E = 0x20;
            }
        }
    } else {
        stopped = TRUE;
    }
    if (stopped) {
        switch (character->unk70) {
            case 2:
                if (player->unk53A == 8) {
                    if (player->unkC0 != NULL) {
                        amSndStop((ALSoundState *) player->unkC0);
                    }
                    amSndPlay(14, &player->unkC0);
                    player->unk53A = 14;
                    if (player->unk5D4 != NULL) {
                        amSndStop((ALSoundState *) player->unk5D4);
                    }
                    amSndPlay(0x1E1, &player->unk5D4);
                }
                break;
            case 6:
                if (player->unkC0 != NULL && player->unk53A == 1) {
                    amSndStop((ALSoundState *) player->unkC0);
                    player->unk53A = 0;
                }
                break;
            case 4:
                if (shocker != NULL) {
                    shocker->firing = FALSE;
                    if (player->unkC0 != NULL && player->unk53A == 0x97) {
                        player->unk53A = 0;
                    }
                }
                break;
        }
        player->unk540_25 = FALSE;
    }
    if (shocker != NULL && character->unk70 != 4) {
        shocker->firing = FALSE;
    }
    if (shocker != NULL && character->unk70 == 4 && shocker->unkA58 > 0.1f) {
        player->unk540_25 = TRUE;
    }
    return shot;
}

void controlSelectNextWeapon(Object *obj, ControlPlayer *player) {
    s32 weapon;
    u16 mask;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    weapon = character->unk70;
    mask = 1 << weapon;
    while (TRUE) {
        if (weapon == 15) {
            weapon = 0;
            mask = 1;
        } else {
            weapon++;
            mask <<= 1;
        }
        if (character->unkA.half_unsigned & mask) {
            break;
        }
    }
    if (weapon != character->unk70) {
        if (character->unk70 == 2 && player->unkC0 != NULL) {
            amSndStop((ALSoundState *) player->unkC0);
            player->unk53A = 0;
        }
        character->unk70 = weapon;
        player->unk543_7 = FALSE;
        player->unk540_28 |= 2;
        player->unk540_30 = FALSE;
        controlEmptyPlayersHand(obj);
        controlClearAimlocks(player);
    }
}

s32 controlSelectWeapon(Object *obj, ControlPlayer *player, s32 weapon) {
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    if (weapon != character->unk70 && (character->unkA.half_unsigned & (1 << weapon))) {
        if (character->unk70 == 2 && player->unkC0 != NULL) {
            amSndStop((ALSoundState *) player->unkC0);
            player->unk53A = 0;
        }
        player->unk540_28 = controlGetWeaponCycleDirection(character, weapon);
        player->unk540_30 = FALSE;
        player->unk543_7 = FALSE;
        character->unk70 = weapon;
        controlEmptyPlayersHand(obj);
        controlClearAimlocks(player);
        return TRUE;
    }
    return FALSE;
}

void controlSelectPreviousWeapon(Object *obj, ControlPlayer *player) {
    s32 weapon;
    u16 mask;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    weapon = character->unk70;
    mask = 1 << weapon;
    do {
        if (weapon == 0) {
            weapon = 15;
            mask = 0x8000;
        } else {
            weapon--;
            mask >>= 1;
        }
    } while (!(character->unkA.half_unsigned & mask));
    if (weapon != character->unk70) {
        if (character->unk70 == 2 && player->unkC0 != NULL) {
            amSndStop((ALSoundState *) player->unkC0);
            player->unk53A = 0;
        }
        character->unk70 = weapon;
        player->unk543_7 = FALSE;
        player->unk540_28 |= 1;
        player->unk540_30 = FALSE;
        controlEmptyPlayersHand(obj);
        controlClearAimlocks(player);
    }
}

void controlFireDummyShot(Object *obj, ControlPlayer *player) {
    if (player->unk558 != NULL) {
        changeLightColour(player->unk558, D_800A2E10_A3A10[0], D_800A2E10_A3A10[1], D_800A2E10_A3A10[2]);
    }
    if (player->unkC0 != NULL) {
        amSndStop((ALSoundState *) player->unkC0);
    }
    amSndPlay(3, &player->unkC0);
    player->unk53A = 3;
    player->unk540_25 = TRUE;
}

// shooting_func
s32 controlFireSelectedWeapon(Object *obj, ControlPlayer *player, WeaponDef *def, f32 updateRate) {
    s32 pad;
    s16 pitch;
    s32 mineType;
    s32 charge;
    s32 isMine;
    s32 failed;
    f32 x;
    f32 y;
    f32 z;
    ModelInstance_JFG *modInst;
    MultiCharacter *character;
    s32 triggers;
    s32 power;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    if (DebugAmmoFlag && character->unk14[character->unk70] == 0) {
        character->unk14[character->unk70] = 100;
    }
    if (!controlHasAmmoToFire(player, character)) {
        return TRUE;
    }
    player->aimPointYaw += mathRnd(-def->unk8, def->unk8);
    player->aimPointPitch += mathRnd(-def->unkA, def->unkA);
    modInst = ((ModelInstance_JFG **) obj->sprites)[0];
    if (modInst != NULL && modInst->unk68 != NULL && character->unk70 == 2 &&
        !(character->unk14[character->unk70] & 3)) {
        x = obj->segment.trans.x_position;
        y = obj->segment.trans.y_position;
        z = obj->segment.trans.z_position;
        triggers = obj->unk84;
        obj->unk84 = 1;
        obj->segment.trans.x_position = modInst->unk68->x;
        obj->segment.trans.y_position = modInst->unk68->y + 3.0f;
        obj->segment.trans.z_position = modInst->unk68->z;
        partUpdateTriggers(obj, 2);
        obj->unk84 = triggers;
        obj->segment.trans.x_position = x;
        obj->segment.trans.y_position = y;
        obj->segment.trans.z_position = z;
    }
    controlGetGunBarrelPos(obj, player, &x, &y, &z);
    isMine = FALSE;
    failed = FALSE;
    player->unk538 = CONTROL_RATE(def->unk5, (def->unk5 * 5 + 3) / 6);
    switch (character->unk70) {
        case 13:
            if (controlCreateOrThrowFlare(obj, player, x, y, z, player->aimPointYaw, THROW_PITCH(player, 0x2000), def->speed,
                                    def->unk3, def->unk7)) {
                if (player->character != 2 && player->character != 6) {
                    return FALSE;
                }
            } else {
                failed = TRUE;
            }
            break;
        case 11:
            mineType = 1;
            charge = (player->unk53E - 0x20) >> 4;
            if (charge == 0) {
                mineType = 0;
            }
            isMine = TRUE;
            break;
        case 12:
            mineType = 2;
            charge = 0;
            isMine = TRUE;
            break;
        case 10:
            controlThrowFishFood(obj, player, x, y, z, player->aimPointYaw, THROW_PITCH(player, 0x1800), def->speed,
                                def->unk3, def->unk7);
            break;
        case 9:
            controlThrowShuriken(obj, player, x, y, z, player->aimPointYaw, player->aimPointPitch, def->speed,
                                def->unk3, def->unk7);
            break;
        case 8:
            controlAlterMood(obj, 4);
            controlThrowGrenade(obj, player, x, y, z, player->aimPointYaw, THROW_PITCH(player, 0x1800), def->speed,
                                def->unk3, def->unk7);
            break;
        case 6:
            if (player->flamethrower == NULL) {
                player->flamethrower = (struct Flamethrower *) mmAlloc(0x624, COLOUR_TAG_BLUE);
                flamethrowerInit(obj, player->flamethrower);
            }
            flamethrowerFire(player->flamethrower, x, y, z, player->aimPointYaw, player->aimPointPitch, updateRate);
            break;
        case 5:
            controlFireTriRocket(obj, player, x, y, z, player->aimPointYaw, player->aimPointPitch, def->speed,
                                def->unk3, def->unk7);
            break;
        case 1:
            controlFireHomingMissile(obj, player, x, y, z, player->aimPointYaw, player->aimPointPitch, def->speed,
                                def->unk3, def->unk7);
            break;
        case 4:
            controlFireShocker(obj, player, updateRate);
            break;
        case 3:
            controlFirePlasmaShot(obj, player, x, y, z, player->aimPointYaw, player->aimPointPitch, def->speed,
                                player->unk53E >> 5, def->unk7);
            break;
        case 14:
            controlThrowClusterBomb(obj, player, x, y, z, player->aimPointYaw, THROW_PITCH(player, 0x1800), def->speed,
                                def->unk7);
            break;
        default:
            controlAlterMood(obj, 3);
            if (def->unk6 < 0) {
                power = player->unk53E >> 5;
            } else if (character->unk70 == 0 && character->unk14[character->unk70] == 0) {
                power = 0;
            } else {
                power = def->unk3;
            }
            controlFireBullet(obj, player, x, y, z, player->aimPointYaw, player->aimPointPitch, def->speed,
                                power,
                                def->unk7, def->unk1);
            break;
    }
    if (isMine) {
        pitch = THROW_PITCH(player, 0x1000);
        controlThrowMine(obj, player, x, y, z, player->aimPointYaw, pitch, def->speed,
                            def->unk3, def->unk7, mineType, charge);
    }
    if (character->unk14[character->unk70] > 0) {
        character->unk14[character->unk70]--;
    }
    if (failed) {
        return TRUE;
    }
    return FALSE;
}

void controlFreePlayersStuff(void) {
    s32 count;
    Object **players;
    ControlPlayer *player;

    players = objGetPlayerlist(&count);
    while (count--) {
        player = (ControlPlayer *) (*players++)->racer;
        if (player->flamethrower != NULL) {
            mmFree(player->flamethrower);
        }
    }
}

// shoot_plasmashot
void controlFirePlasmaShot(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage) {
    PlasmaShotEntry entry;
    Object *shot;

    entry.common.objectID = 0x13E;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.speed = speed;
    entry.power = power;
    entry.damage = damage;
    entry.owner = obj;
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
    mainIncreaseWeaponShots(3);
    if (player->unkC0 != NULL) {
        amSndStop((ALSoundState *) player->unkC0);
    }
    amSndPlay(0xE1, &player->unkC0);
    player->unk53A = 0xE1;
}

// shoot_default
void controlFireBullet(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage, s32 arg10) {
    BulletEntry entry;
    Object *shot;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    entry.common.objectID = 0x50;
    entry.common.size = sizeof(BulletEntry);
    entry.common.flags = 0;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.unkA = power;
    entry.unkB = damage;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.unk10 = arg10;
    entry.unk11 = 0;
    entry.speed = speed;
    entry.owner = obj;
    entry.unk1C = &D_800A1790_A2390[character->unk70];
    entry.unk20 = &D_800A1850_A2450[character->unk70];
    entry.weapon = character->unk70;
    entry.unk13 = -1;
    mainIncreaseWeaponShots(character->unk70);
    if (character->unk70 == 2) {
        if (player->unkC0 == NULL || player->unk53A != 8) {
            if (player->unkC0 != NULL) {
                amSndStop((ALSoundState *) player->unkC0);
            }
            amSndPlay(8, &player->unkC0);
            player->unk53A = 8;
        }
    } else {
        if (player->unkC0 != NULL) {
            amSndStop((ALSoundState *) player->unkC0);
        }
        if (character->unk70 == 7 && player->unk568 == 11) {
            player->unk53A = 3;
            amSndPlay(3, &player->unkC0);
        } else if (power != 0) {
            player->unk53A = 3;
            amSndPlay(3, &player->unkC0);
            player->unk540_25 = TRUE;
        } else {
            player->unk53A = 14;
            amSndPlay(14, &player->unkC0);
        }
    }
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
}

// shoot_TriRocket
void controlFireTriRocket(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage) {
    RocketEntry entry;
    Object *shot;

    mainIncreaseWeaponShots(5);
    entry.common.objectID = 0xA4;
    entry.common.size = sizeof(RocketEntry);
    entry.common.flags = 0;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.speed = speed;
    entry.power = power;
    entry.damage = damage;
    entry.owner = obj;
    entry.homing = FALSE;
    entry.weapon = 5;
    if (player->unkC0 != NULL) {
        amSndStop((ALSoundState *) player->unkC0);
    }
    entry.unk18 = 0;
    entry.unk1A = mathRnd(0x40, 0x300);
    if (mathRnd(0, 1) == 1) {
        entry.unk1A = -entry.unk1A;
    }
    entry.unk1C = mathRnd(0, 10);
    entry.unk22 = mathRnd(1, 5);
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
    entry.damage--;
    entry.unk18 = -0x8000;
    entry.unk1A = mathRnd(0x40, 0x300);
    entry.unk1C = mathRnd(0, 10);
    entry.unk22 = mathRnd(1, 5);
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
    entry.damage--;
    entry.unk18 = -0x8000;
    entry.unk1A = 0;
    entry.unk1C = 0;
    entry.unk22 = 0;
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
    if (player->unkC0 != NULL) {
        amSndStop((ALSoundState *) player->unkC0);
    }
    amSndPlay(0x95, &player->unkC0);
    player->unk53A = 0x95;
}

// shoot_HomingMissle
void controlFireHomingMissile(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage) {
    RocketEntry entry;
    Object *shot;
    u8 sphere;

    mainIncreaseWeaponShots(1);
    entry.common.objectID = 0xA4;
    entry.common.size = sizeof(RocketEntry);
    entry.common.flags = 0;
    entry.target = GetAutoAimTarget(obj, &sphere);
    entry.sphere = sphere;
    entry.homing = TRUE;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.speed = speed;
    entry.power = power;
    entry.damage = damage;
    if (entry.target == NULL) {
        entry.damage >>= 2;
    }
    entry.owner = obj;
    entry.weapon = 1;
    if (player->unkC0 != NULL) {
        amSndStop((ALSoundState *) player->unkC0);
    }
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
    if (player->unkC0 != NULL) {
        amSndStop((ALSoundState *) player->unkC0);
    }
    amSndPlay(0x95, &player->unkC0);
    player->unk53A = 0x95;
}

// shoot_Shocker
void controlFireShocker(Object *obj, ControlPlayer *player, s32 updateRate) {
    ShockerEntry entry;
    ShockerData *data;

    if (player->unk560 == NULL) {
        entry.common.objectID = 0xB6;
        entry.common.size = sizeof(ShockerEntry);
        entry.power = weaponTable[4].unk3;
        entry.common.x = 0;
        entry.common.y = 0;
        entry.common.z = 0;
        entry.owner = obj;
        entry.unk26 = 400;
        entry.unk2A = 0;
        entry.unk14[0] = 0;
        entry.unk1A[0] = 0x800;
        entry.unk20[0] = 0x2000;
        entry.unk14[1] = 0x4000;
        entry.unk1A[1] = -0x1200;
        entry.unk20[1] = 0x2000;
        entry.unk14[2] = 0;
        entry.unk1A[2] = 0x800;
        entry.unk20[2] = -0x2000;
        entry.unk29 = 0;
        player->unk560 = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
        // Retail does not test this spawn for NULL.
        player->unk560->segment.unk3C = 0;
    }
    data = (ShockerData *) player->unk560->racer;
    data->firing = TRUE;
    if (player->unk53A != 0x97) {
        if (player->unkC0 != NULL) {
            amSndStop((ALSoundState *) player->unkC0);
        }
        player->unk53A = 0x97;
    }
}

// shoot_FishFood
void controlThrowFishFood(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage) {
    s32 i;
    Object *shot;
    FishFoodEntry entry;

    entry.common.objectID = 0xF0;
    entry.common.size = sizeof(FishFoodEntry);
    entry.common.flags = 0;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.speed = speed;
    for (i = 0; i < 2; i++) {
        entry.yaw = mathRnd(-0x800, 0x800) + yaw;
        entry.pitch = mathRnd(-0x800, 0x800) + pitch;
        entry.unkE = mathRnd(2, 4);
        shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
        if (shot != NULL) {
            shot->segment.unk3C = 0;
        }
    }
}

// shoot_Grenades
void controlThrowGrenade(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage) {
    Object *shot;
    GrenadeEntry entry;

    mainIncreaseWeaponShots(8);
    entry.common.objectID = 0x72;
    entry.common.size = sizeof(GrenadeEntry);
    entry.common.flags = 0;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.speed = speed;
    entry.power = power;
    entry.damage = damage;
    entry.owner = obj;
    entry.unk18 = 0;
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    amSndPlay(0x2F, NULL);
    charSpeak(obj, 2);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
    }
}

// shoot_shuriken
void controlThrowShuriken(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage) {
    ShurikenEntry entry;
    Object *shot;

    entry.common.objectID = 0x39;
    entry.common.size = sizeof(LevelObjectEntryCommon);
    entry.common.flags = 0;
    entry.owner = obj;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk1C = -Sinf(yaw) * Cosf(pitch) * speed;
        shot->segment.unk20 = Sinf(pitch) * speed;
        shot->segment.unk24 = -Cosf(yaw) * Cosf(pitch) * speed;
        amSndPlay(0x2F, NULL);
        charSpeak(obj, 2);
        shot->segment.unk3C = 0;
        mainIncreaseWeaponShots(9);
    }
}

// shoot_Mines
void controlThrowMine(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 power, s32 damage, u8 type, u8 charge) {
    MineEntry entry;
    Object *shot;
    s32 weapon;

    if (type == 0) {
        entry.common.objectID = 0x127;
        weapon = 11;
    } else if (type == 1) {
        entry.common.objectID = 0x147;
        weapon = 11;
    } else {
        entry.common.objectID = 0x148;
        weapon = 12;
    }
    entry.common.size = sizeof(MineEntry);
    entry.common.flags = 1;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.type = type;
    entry.charge = charge;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.speed = speed;
    entry.owner = obj;
    entry.power = power;
    entry.damage = damage;
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        shot->segment.unk3C = 0;
        if (type == 2) {
            player->unk1A0 = shot;
        }
        mainIncreaseWeaponShots(weapon);
    }
    amSndPlay(0x2F, NULL);
    charSpeak(obj, 2);
}

// shoot_Flares
s32 controlCreateOrThrowFlare(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                        s32 power, s32 damage) {
    s32 thrown;
    FlareEntry entry;
    Object *flare;
    Object *held;

    thrown = FALSE;
    held = player->unk5CC;
    if (held != NULL) {
        if (held->behaviorId == 0x59) {
            flareThrow(held, yaw, pitch, speed);
            player->unk5CC = NULL;
            thrown = TRUE;
        } else {
            controlEmptyPlayersHand(obj);
        }
    }
    if (!thrown) {
        entry.common.objectID = 0xF7;
        entry.common.x = x;
        entry.common.y = y;
        entry.common.z = z;
        entry.yaw = yaw;
        entry.pitch = pitch;
        entry.power = power;
        entry.damage = damage;
        entry.speed = speed;
        entry.holder = obj;
        if (player->character == 2 || player->character == 6) {
            entry.holder = NULL;
            thrown = TRUE;
        }
        flare = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
        if (flare != NULL) {
            flare->segment.unk3C = 0;
            if (entry.holder != NULL) {
                player->unk5CC = flare;
            }
        }
    }
    if (thrown) {
        if (player->unkC0 != NULL) {
            amSndStop((ALSoundState *) player->unkC0);
        }
        amSndPlay(0xF1, &player->unkC0);
        player->unk53A = 0xF1;
        charSpeak(obj, 2);
        return TRUE;
    }
    return FALSE;
}

// shoot_clusterBombs
void controlThrowClusterBomb(Object *obj, ControlPlayer *player, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed,
                         s32 damage) {
    Object *shot;
    ClusterBombEntry entry;

    entry.common.objectID = 0x13A;
    entry.common.x = x;
    entry.common.y = y;
    entry.common.z = z;
    entry.damage = damage * 6;
    entry.yaw = yaw;
    entry.pitch = pitch;
    entry.speed = speed;
    entry.owner = obj;
    shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
    if (shot != NULL) {
        amSndPlay(0x2F, NULL);
        charSpeak(obj, 2);
        shot->segment.unk3C = 0;
        mainIncreaseWeaponShots(14);
    }
}

/* Behaviour-specific data (Object::racer) of the two object types the aiming code singles out. */
typedef struct AimObjectData {
    /* 0x00 */ Object *owner; // behaviorId 0x9B
    /* 0x04 */ u8 pad4[0x1A - 0x4];
    /* 0x1A */ u8 unk1A; // behaviorId 0x18
} AimObjectData;

extern f32 D_800A2E60_A3A60[20];

MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainPlayerHas(s32, s32, s32);
void controlGetGunBarrelPos(Object *obj, ControlPlayer *player, f32 *x, f32 *y, f32 *z);
void controlClearAimlocks(ControlPlayer *player);
s32 controlCharacterCanFire(Object *obj, ControlPlayer *player);

void controlUpdatePlayerAim(Object *obj, ControlPlayer *player, f32 range, f32 yawAngle, f32 pitchAngle,
                            f32 lockYawAngle, f32 lockPitchAngle, s32 updateRate) {
    s32 first;
    s32 last;
    s32 total;
    s32 hasItem;
    s32 prevUnk540;
    s16 yawRange;
    s16 pitchRange;
    s16 yawDiff;
    s16 pitchDiff;
    s16 bestYaw;
    s16 bestPitch;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 x;
    f32 y;
    f32 z;
    f32 dist;
    f32 score;
    f32 bestScore;
    f32 lockScore;
    MultiCharacter *character;
    Object *target;
    Object **objList;
    Object *bestTarget;
    ObjectHitSphere *sphere;
    ObjectHit *hit;
    ObjectHitSphere *spheres;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    if (player->unk1F4 != 0) {
        player->unk1F4--;
        player->unk1F8--;
        if (player->unk1F8 < 0) {
            player->unk1F8 = 0;
        }
    } else if ((player->character & 3) != 2) {
        player->unk1F8 = 4;
    }
    if (player->unk540_0) {
        player->unk540_0--;
    }
    prevUnk540 = player->unk540_0;
    controlGetGunBarrelPos(obj, player, &x, &y, &z);
    range *= range;
    hasItem = FALSE;
    if (character->unk70 == 0 && mainPlayerHas(player->playerIndex, player->character, 0x12)) {
        hasItem = TRUE;
    }

    if (player->aimTarget != NULL) {
        yawRange = lockYawAngle * 182.0444f;
        pitchRange = lockPitchAngle * 182.0444f;
        target = player->aimTarget;
        hit = target->unk4C;
        player->aimTarget = NULL;
        if (target->behaviorId == 0x9B && hasItem) {
            yawRange = 0x2AAA;
            pitchRange = 0x3800;
        }
        if (hit->unk6 > 0 && (target->behaviorId != 0x18 || ((AimObjectData *) target->racer)->unk1A != 12)) {
            dx = x - hit->unkC;
            dz = z - hit->unk14;
            dist = (dx * dx) + (dz * dz);
            if (dist < 129600.0f) {
                player->unk540_0 = 10;
            }
            if (dist > 0.0f && dist < range) {
                yawDiff = Arctanf(dx, dz) - obj->segment.trans.rotation.y_rotation;
                if (-yawRange < yawDiff && yawDiff < yawRange) {
                    dx = sqrtf(dist);
                    pitchDiff = Arctanf(hit->unk10 - y, dx) - obj->segment.trans.rotation.x_rotation;
                    if (-pitchRange < pitchDiff && pitchDiff < pitchRange) {
                        first = hit->unk32;
                        player->aimTarget = target;
                        player->aimPitch = pitchDiff + obj->segment.trans.rotation.x_rotation;
                        player->aimYaw = yawDiff + obj->segment.trans.rotation.y_rotation;
                        lockScore = -dx;
                        if (target->behaviorId == 0x9B) {
                            lockScore += 32768.0f;
                        }
                        if (first == 0) {
                            player->aimPointPitch = player->aimPitch;
                            player->aimPointYaw = player->aimYaw;
                        } else {
                            spheres = hit->unk40;
                            total = 0;
                            for (last = 0; last < first; last++) {
                                if (!spheres[last].unk30_30) {
                                    total += spheres[last].pad2E;
                                }
                            }
                            if (total >= 2) {
                                total = mathRnd(1, total);
                            }
                            for (last = 0; total > 0 && last < first; last++) {
                                if (!spheres[last].unk30_30) {
                                    total -= spheres[last].pad2E;
                                }
                            }
                            sphere = spheres;
                            sphere += last;
                            if (last != 0) {
                                last--;
                                sphere--;
                            }
                            dx = x - sphere->unkC;
                            dy = sphere->unk10 - y;
                            dz = z - sphere->unk14;
                            dist = sqrtf((dx * dx) + (dz * dz));
                            player->aimPointPitch = Arctanf(dy, dist);
                            player->aimPointYaw = Arctanf(dx, dz);
                        }
                    }
                }
            }
        }
    }

    yawRange = yawAngle * 182.0444f;
    pitchRange = pitchAngle * 182.0444f;
    objList = objGetObjList(&first, &last);
    bestTarget = NULL;
    bestYaw = obj->segment.trans.rotation.y_rotation;
    bestPitch = obj->segment.trans.rotation.x_rotation;
    bestScore = -32768.0f;
    for (; first < last; first++) {
        target = objList[first];
        hit = target->unk4C;
        if (target->behaviorId == 0x9B) {
            if (((AimObjectData *) target->racer)->owner == obj) {
                target = obj;
            } else if (hasItem) {
                yawRange = 0x2000;
                pitchRange = 0x3000;
            }
        }
        if (target != obj && hit != NULL && hit->unk6 > 0 && (target->segment.header->unk14 & 0x40) &&
            !(target->segment.header->unk14 & 0x1000) &&
            (target->behaviorId != 0x18 || ((AimObjectData *) target->racer)->unk1A != 12)) {
            dx = x - hit->unkC;
            dz = z - hit->unk14;
            dist = (dx * dx) + (dz * dz);
            if (dist > 0.0f && dist < range) {
                player->unk540_0 = 10;
                yawDiff = Arctanf(dx, dz) - obj->segment.trans.rotation.y_rotation;
                if (-yawRange < yawDiff && yawDiff < yawRange) {
                    dy = hit->unk10 - y;
                    dx = sqrtf(dist);
                    pitchDiff = Arctanf(dy, dx) - obj->segment.trans.rotation.x_rotation;
                    if (-pitchRange < pitchDiff && pitchDiff < pitchRange) {
                        score = -dx;
                        if (target->behaviorId == 0x9B) {
                            score += 32768.0f;
                        }
                        if (bestScore < score) {
                            bestTarget = target;
                            bestYaw = yawDiff + obj->segment.trans.rotation.y_rotation;
                            bestPitch = pitchDiff + obj->segment.trans.rotation.x_rotation;
                            bestScore = score;
                        }
                    }
                }
            }
        }
        if (target->behaviorId == 0x9B && hasItem) {
            yawRange = yawAngle * 182.0444f;
            pitchRange = pitchAngle * 182.0444f;
        }
    }

    if (bestTarget != NULL &&
        (player->aimTarget == NULL || (player->aimTarget != NULL && lockScore < bestScore))) {
        hit = bestTarget->unk4C;
        first = hit->unk32;
        player->aimTarget = bestTarget;
        player->aimPitch = bestPitch;
        player->aimYaw = bestYaw;
        if (first == 0) {
            player->aimPointPitch = player->aimPitch;
            player->aimPointYaw = player->aimYaw;
        } else {
            spheres = hit->unk40;
            total = 0;
            for (last = 0; last < first; last++) {
                if (!spheres[last].unk30_30) {
                    total += spheres[last].pad2E;
                }
            }
            if (total >= 2) {
                total = mathRnd(1, total);
            }
            for (last = 0; total > 0 && last < first; last++) {
                if (!spheres[last].unk30_30) {
                    total -= spheres[last].pad2E;
                }
            }
            sphere = spheres;
            sphere += last;
            if (last != 0) {
                last--;
                sphere--;
            }
            dx = x - sphere->unkC;
            dy = sphere->unk10 - y;
            dz = z - sphere->unk14;
            dist = sqrtf((dx * dx) + (dz * dz));
            player->aimPointPitch = Arctanf(dy, dist);
            player->aimPointYaw = Arctanf(dx, dz);
        }
    }

    if (player->aimTarget != NULL) {
        player->unk1F4 = 15;
        if (player->unk568 != 5 && player->unk568 != 11) {
            player->unk1F5 = 30;
            player->unk1DA = player->aimPitch - obj->segment.trans.rotation.x_rotation;
            player->unk1D8 = player->aimYaw - obj->segment.trans.rotation.y_rotation;
        }
    } else {
        player->aimPitch = obj->segment.trans.rotation.x_rotation;
        player->aimYaw = obj->segment.trans.rotation.y_rotation;
        player->aimPointPitch = obj->segment.trans.rotation.x_rotation;
        player->aimPointYaw = obj->segment.trans.rotation.y_rotation;
    }
    if (player->unk50C != 0 && controlCharacterCanFire(obj, player) && player->unk540_0 != 0 && prevUnk540 == 0 &&
        player->aimSound == NULL) {
        total = mathRnd(0, 1) + 0x1E4;
        amSndPlay(total, &player->aimSound);
    }
    controlClearAimlocks(player);
}

s32 controlGetManualAim(Object *obj, ControlPlayer *player, s16 yawRange, s16 pitchRange, s32 minPitch, s32 maxPitch,
                        s16 *yawOut, s16 *pitchOut, f32 updateRate) {
    s32 joyX;
    s32 joyY;
    s32 i;
    s32 zooming;
    f32 yawVel;
    f32 pitchVel;
    f32 scale;
    f32 zoom;
    f32 zoomVel;
    f32 blend;
    f32 lag;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    zooming = FALSE;
    pitchVel = 0.0f;
    yawVel = 0.0f;
    if (character != NULL && character->unk70 == 7 && player->unk18E == 0) {
        zooming = TRUE;
    }
    joyX = -controlAbsXjoy;
    joyY = -controlAbsYjoy;
    if (zooming) {
        if (controlModeKeys->zoomIn & controlKeys) {
            zoomVel = CONTROL_RATE(0.05f, 0.06f);
        } else if (controlModeKeys->zoomOut & controlKeys) {
            zoomVel = -CONTROL_RATE(0.05f, 0.06f);
        } else {
            zoomVel = 0.0f;
        }
        zoomVel = (1.0f - Powerf(CONTROL_RATE(0.875f, 0.852f), updateRate)) * (zoomVel - player->zoomVel) + player->zoomVel;
        zoom = player->zoom + zoomVel * updateRate;
        if (zoom < 1.0f) {
            zoom = 1.0f;
            if (zoomVel < 0.0f) {
                zoomVel = 0.0f;
            }
        }
        if (zoom > 5.0f) {
            zoom = 5.0f;
            if (zoomVel > 0.0f) {
                zoomVel = 0.0f;
            }
        }
        player->zoom = zoom;
        player->zoomVel = zoomVel;
    } else {
        zoom = 1.0f;
        player->zoomVel = 0.0f;
    }
    scale = 1.0f / zoom;
    blend = 1.0f / ((zoom - 1.0f) * (zoom * 0.5f) + 1.0f);
    yawRange = yawRange * blend;
    pitchRange = pitchRange * blend;

    if (joyX < -40) {
        if (joyX < -45 && player->unk1CE < 0x2D8 - yawRange) {
            i = -45 - joyX;
            if (i >= 20) {
                i = 19;
            }
            yawVel = -D_800A2E60_A3A60[i] * scale * CONTROL_RATE(1.0f, 1.2f);
        }
        joyX = -40;
    }
    if (joyX > 40) {
        if (joyX > 45 && player->unk1CE > yawRange - 0x2D8) {
            i = joyX - 45;
            if (i >= 20) {
                i = 19;
            }
            yawVel = D_800A2E60_A3A60[i] * scale * CONTROL_RATE(1.0f, 1.2f);
        }
        joyX = 40;
    }
    if (joyY < -40) {
        if (joyY < -45 && player->unk1E0 < 0x2D8 - pitchRange) {
            i = -45 - joyY;
            if (i >= 20) {
                i = 19;
            }
            pitchVel = -D_800A2E60_A3A60[i] * scale * CONTROL_RATE(1.0f, 1.2f);
        }
        joyY = -40;
    }
    if (joyY > 40) {
        if (joyY > 45 && player->unk1E0 > pitchRange - 0x2D8) {
            i = joyY - 45;
            if (i >= 20) {
                i = 19;
            }
            pitchVel = D_800A2E60_A3A60[i] * scale * CONTROL_RATE(1.0f, 1.2f);
        }
        joyY = 40;
    }

    lag = 1.0f - Powerf(0.8334f, updateRate);
    player->aimYawVel += (yawVel - player->aimYawVel) * lag;
    player->aimPitchVel += (pitchVel - player->aimPitchVel) * lag;
    if (yawVel == 0.0f && player->aimYawVel > -1.0f && player->aimYawVel < 1.0f) {
        player->aimYawVel = 0.0f;
    }
    if (pitchVel == 0.0f && player->aimPitchVel > -1.0f && player->aimPitchVel < 1.0f) {
        player->aimPitchVel = 0.0f;
    }
    *yawOut = (yawRange * joyX) / 40;
    *pitchOut = (pitchRange * joyY) / 40;
    player->manualYaw += (s32) (player->aimYawVel * updateRate);
    player->manualPitch += (s32) (player->aimPitchVel * updateRate);
    if (player->manualPitch < minPitch) {
        player->manualPitch = minPitch;
    }
    if (player->manualPitch > maxPitch) {
        player->manualPitch = maxPitch;
    }
    return zooming;
}

s32 controlPlayerGunWeight(ControlPlayer *player) {
    MultiCharacter *character = mainGetGameCharacter(player->playerIndex, player->character);

    return (weaponTable[character->unk70].characters >> player->character) & 1;
}

void controlPlayerStopAim(Object *obj) {
    Object **players;
    s32 numPlayers;
    s32 i;
    ControlPlayer *player;

    players = objGetPlayerlist(&numPlayers);
    for (i = 0; i < numPlayers; i++, players++) {
        player = (ControlPlayer *) (*players)->racer;
        if (player->aimTarget == obj) {
            player->aimTarget = NULL;
        }
    }
}

void controlPlayerStopAimAndLook(Object *obj) {
    Object **players;
    s32 numPlayers;
    s32 i;
    ControlPlayer *player;

    players = objGetPlayerlist(&numPlayers);
    for (i = 0; i < numPlayers; i++, players++) {
        player = (ControlPlayer *) (*players)->racer;
        if (player->aimTarget == obj) {
            player->aimTarget = NULL;
        }
        if (player->lookTarget == obj) {
            player->lookTarget = NULL;
        }
    }
}

void controlGetGunBarrelPos(Object *obj, ControlPlayer *player, f32 *x, f32 *y, f32 *z) {
    ModelInstance_JFG *modInst;

    if (player->unk540_26) {
        *x = player->unk544.x;
        *y = player->unk544.y;
        *z = player->unk544.z;
    } else {
        modInst = ((ModelInstance_JFG **) obj->sprites)[0];
        if (modInst->unk68 != NULL) {
            *x = modInst->unk68->x;
            *y = modInst->unk68->y;
            *z = modInst->unk68->z;
        } else {
            *x = obj->segment.trans.x_position;
            *y = obj->segment.trans.y_position;
            *z = obj->segment.trans.z_position;
        }
    }
}

s16 *controlPlayerTiltList(Object *obj) {
    ControlPlayer *player = (ControlPlayer *) obj->racer;
    return player->tiltList;
}

s16 *controlSidekickTiltList(Object *obj) {
    ControlSidekick *sidekick = (ControlSidekick *) obj->racer;
    return sidekick->tiltList;
}

f32 controlGravity(void) {
    return controlchr_gravity;
}

void *controlGetWeaponDef(s32 weapon) {
    return &weaponTable[weapon];
}

/* Adds delta to a mood level. Deltas from 0x8000 to 0xBFFF move the level towards zero by their low 14 bits. */
s32 controlAdjustMoodLevel(s32 level, s32 delta) {
    if (delta != 0) {
        if ((delta & 0xC000) == 0x8000) {
            if (level < 0) {
                level += delta & 0x3FFF;
                if (level > 0) {
                    level = 0;
                }
            } else {
                level -= delta & 0x3FFF;
                if (level < 0) {
                    level = 0;
                }
            }
        } else {
            level += delta;
            if (level < -0x8000) {
                level = -0x8000;
            }
            if (level >= 0x8000) {
                level = 0x7FFF;
            }
        }
    }
    return level;
}

void controlAlterMood(Object *obj, s32 event) {
    ControlPlayer *player;
    MoodEvent *mood;

    if (obj->behaviorId == 1) {
        player = (ControlPlayer *) obj->racer;
        if (event >= 13) {
            event = 0;
        }
        mood = &D_800A11C0_A1DC0[event];
        player->unk586 = controlAdjustMoodLevel(player->unk586, mood->unk0);
        player->unk588 = controlAdjustMoodLevel(player->unk588, mood->unk2);
        player->unk58A = controlAdjustMoodLevel(player->unk58A, mood->unk4);
    }
}

void controlSetPlayerSetup(s16 x, s16 y, s16 z, s16 yaw) {
    D_800F6DEC_B179C = x;
    D_800F6DEE_B179E = y;
    D_800F6DF0_B17A0 = z;
    D_800F6DF2_B17A2 = yaw;
    D_800A2EB0_A3AB0[0] = TRUE;
}

s32 controlGetPlayerSetup(s16 *x, s16 *y, s16 *z, s16 *yaw) {
    if (D_800A2EB0_A3AB0[0]) {
        *x = D_800F6DEC_B179C;
        *y = D_800F6DEE_B179E;
        *z = D_800F6DF0_B17A0;
        *yaw = D_800F6DF2_B17A2;
        D_800A2EB0_A3AB0[0] = FALSE;
        return TRUE;
    }
    return FALSE;
}

void controlClearPlayerSetup(void) {
    D_800A2EB0_A3AB0[0] = 0;
}

void controlPlayerOpenChest(Object *obj, ControlPlayer *player) {
    switch (player->characterId) {
        case 0:
        case 4:
            objAnimSetMove(obj, 0x30, 0.0f);
            break;
        case 1:
        case 5:
            objAnimSetMove(obj, 0x2B, 0.0f);
            break;
        case 2:
        case 6:
            objAnimSetMove(obj, 7, 0.0f);
            break;
    }
}

/* Returns 2 at the start of the opening move, 1 until the chest should open and 0 otherwise. */
s32 controlPlayerOpeningChest(Object *obj, ControlPlayer *player) {
    switch (player->characterId) {
        case 0:
        case 4:
            if (OBJ_MOVE(obj) == 0x30) {
                if (obj->segment.unk28 < 0.15f) {
                    return 2;
                }
                if (obj->segment.unk28 < 0.53f) {
                    return 1;
                }
            }
            break;
        case 1:
        case 5:
            if (OBJ_MOVE(obj) == 0x2B) {
                if (obj->segment.unk28 < 0.15f) {
                    return 2;
                }
                if (obj->segment.unk28 < 0.53f) {
                    return 1;
                }
            }
            break;
        case 2:
        case 3:
        case 6:
            break;
    }
    return 0;
}

void controlEmptyPlayersHand(Object *obj) {
    ControlPlayer *player;
    Object *held;
    Object_Racer *data;

    player = (ControlPlayer *) obj->racer;
    held = player->unk5CC;
    if (held != NULL) {
        if (held->behaviorId == 0x59) {
            held->segment.unk1C = 0.0f;
            held->segment.unk20 = 0.0f;
            held->segment.unk24 = 0.0f;
            data = held->racer;
            data->flags = 0;
        }
        player->unk5CC = NULL;
    }
}
