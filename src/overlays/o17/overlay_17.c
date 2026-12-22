// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlPlatform rl_controlPlatform
#define controlSquashCheckPrior rl_controlSquashCheckPrior
#define controlDisableJoypad rl_controlDisableJoypad
#define controlReadJoypad rl_controlReadJoypad
#define controlMakeGravity rl_controlMakeGravity
#define controlFSUvels rl_controlFSUvels
#define mathOneFloatYPR rl_mathOneFloatYPR
#define controlXjoy rl_controlXjoy
#define controlYjoy rl_controlYjoy
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define controlcam rl_controlcam
#define weaponTable rl_weaponTable
#define controlUpdatePlayerAim rl_controlUpdatePlayerAim
#define controlFadePlayer rl_controlFadePlayer
#define trackPolyHeight rl_trackPolyHeight
#define invulnerabilityCheat rl_invulnerabilityCheat
#define multiPlayerGame rl_multiPlayerGame
#define amTunePlay rl_amTunePlay
#define objEnsureNotTargetted rl_objEnsureNotTargetted
#define controlKeys rl_controlKeys
#define controlDkeys rl_controlDkeys
#define controlEmptyPlayersHand rl_controlEmptyPlayersHand
#define controlClearAimlocks rl_controlClearAimlocks
#define allweaponsCheat rl_allweaponsCheat
#define mainPlayerHas rl_mainPlayerHas
#define mainPlayerCollected rl_mainPlayerCollected
#define disablejoy rl_disablejoy
#define controlSelectWeapon rl_controlSelectWeapon
#define controlModeKeys rl_controlModeKeys
#define controlSelectNextWeapon rl_controlSelectNextWeapon
#define controlSelectPreviousWeapon rl_controlSelectPreviousWeapon
#define mainGetGame rl_mainGetGame
#define quickWeaponKey rl_quickWeaponKey
#define controlSquashCheckPost rl_controlSquashCheckPost
#define amSndPlay rl_amSndPlay
#define charSpeak rl_charSpeak
#define objAnimSetMove rl_objAnimSetMove
#define hitPlayerKilledPlayer rl_hitPlayerKilledPlayer
#define invincibilityShieldTransform rl_invincibilityShieldTransform
#define Powerf rl_Powerf
#define dAngle rl_dAngle
#define levelGetLevel rl_levelGetLevel
#define amSndStop rl_amSndStop
#define modGenAnimMatrices rl_modGenAnimMatrices
#define objMakeGunMtx rl_objMakeGunMtx
#define lightObject rl_lightObject
#define objAnimTextures rl_objAnimTextures
#define controlUpdateWeapon rl_controlUpdateWeapon
#define controlThrowWeapon rl_controlThrowWeapon
#define controlUpdateJetFlames rl_controlUpdateJetFlames
#define wakeUpdateRipple rl_wakeUpdateRipple
#define partUpdateTriggers rl_partUpdateTriggers
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndSetVol rl_amSndSetVol
#define controlSetRumble rl_controlSetRumble
#define objSetupObject rl_objSetupObject
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define dropletAdd rl_dropletAdd
#define mathSin rl_mathSin
#define fxNightVisionSkip rl_fxNightVisionSkip
#define frontFlashScreen rl_frontFlashScreen
#define blinkMode rl_blinkMode
#define texAnimateTexture rl_texAnimateTexture
#define lobbycamInuse rl_lobbycamInuse
#define staticcamInuse rl_staticcamInuse
#define controlWalkingBack rl_controlWalkingBack
#define controlHalfTurn rl_controlHalfTurn
#define frontGetTargetControl rl_frontGetTargetControl
#define controlGetManualAim rl_controlGetManualAim
#define camSetZoom rl_camSetZoom
#define controlPlayerGunWeight rl_controlPlayerGunWeight
#define objAnimDframe rl_objAnimDframe
#define charAnimSoundTick rl_charAnimSoundTick
#define controlchr_gravity rl_controlchr_gravity
#define sidekickpadMovePlayer rl_sidekickpadMovePlayer
#define transformerMovePlayer rl_transformerMovePlayer
#define objMoveXYZ rl_objMoveXYZ
#define controlGroundHits rl_controlGroundHits
#define numberOfPlayers rl_numberOfPlayers
#define mainPauseDisable rl_mainPauseDisable
#define mathDiffAngle rl_mathDiffAngle
#define controlFrozen rl_controlFrozen

#include "common.h"
#include "audio.h"
#include "charControl.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "staticcamera.h"
#include "textures.h"

// PAL runs at 50 Hz. Keep the speeds, blend coefficients and frame counts used by each release.
#ifdef VERSION_pal
#define DOG_RATE(ntsc, pal) (pal)
#else
#define DOG_RATE(ntsc, pal) (ntsc)
#endif

/* DogPlayer::state */
#define STATE_WALK 0
#define STATE_CROUCH 1
#define STATE_CRAWL 2
#define STATE_JUMP 3
#define STATE_SWIM 4
#define STATE_AIM 5
#define STATE_DEAD 10
#define STATE_AIM_MOVE 11

#define CHARACTER_DOG 2
#define CHARACTER_DOG_JET 6 // With the tracks and the jets

/* Entries of gDogMoves. */
#define MOVE_STAND 0
#define MOVE_CHARGE_JUMP 4
#define MOVE_JUMP 5
#define MOVE_SWIM 6
#define MOVE_CROUCH 7
#define MOVE_SKID 8
#define MOVE_IDLE 9
#define MOVE_THROW 14
#define MOVE_FALL 16
#define MOVE_LAND 17
#define MOVE_FLY 19
#define MOVE_SWIM_FORWARD 20
#define MOVE_SWIM_IDLE 21
#define MOVE_STILL 22
#define MOVE_DIE 23
#define MOVE_SWIM_JUMP 24
#define MOVE_STRAFE_LEFT 25
#define MOVE_STRAFE_RIGHT 26
#define MOVE_SWIM_THROW 27
#define MOVE_SWIM_DIE 28

/* The list of joint rotations holds pairs of a key and an angle. */
#define JOINT_X(joint) ((joint) * 6)
#define JOINT_Y(joint) ((joint) * 6 + 2)
#define JOINT_Z(joint) ((joint) * 6 + 4)
#define JOINT_LIST_END 0x1000
#define JOINT_SCALE 0x4000
#define ADD_JOINT(key, value)   \
    {                           \
        *gDogJointList = key;   \
        gDogJointList++;        \
        *gDogJointList = value; \
        gDogJointList++;        \
    }

#define TEXTURE_STATE_INDEX 0xFF
#define TEXTURE_STATE_BLINK 0x20000

/* Point of the player tested against the track. Same layout as ControlPoint in charControl.c. */
typedef struct DogPoint {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
    /* 0x11 */ u8 rotates;
} DogPoint;

/* Same layout as ControlSurface in charControl.c. Size: 0x14 bytes. */
typedef struct DogSurface {
    /* 0x00 */ DogPoint **points;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5; // Points that count as standing on the ground
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ s32 time;
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 radius;
} DogSurface;

/* Animations for one move. */
typedef struct DogMove {
    /* 0x00 */ u8 anim;
    /* 0x01 */ u8 armedAnim;
    /* 0x02 */ u8 heavyAnim;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 unk4;
} DogMove;

/* Same layout as MoodEvent in charControl.c. Size: 0x20 bytes. */
typedef struct DogMoodEvent {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} DogMoodEvent;

/* Follows the mood events here and in charControl.c. Size: 0x10 bytes. */
typedef struct DogUnkParams {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} DogUnkParams;

/* The dog controls' view of ControlPlayer, which pads some of these fields. */
typedef struct DogPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 inWater;
    /* 0x003 */ u8 prevInWater;
    /* 0x004 */ f32 speed;
    /* 0x008 */ f32 sideSpeed;
    /* 0x00C */ u8 padC[0x10 - 0xC];
    /* 0x010 */ f32 strafeSpeed;
    /* 0x014 */ f32 turnRate;
    /* 0x018 */ u8 pad18[0x3C - 0x18];
    /* 0x03C */ Vec3f prevPos;
    /* 0x048 */ f32 scaleY;
    /* 0x04C */ u8 pad4C[0x50 - 0x4C];
    /* 0x050 */ f32 upZ;
    /* 0x054 */ f32 upX;
    /* 0x058 */ f32 upY;
    /* 0x05C */ f32 waterY;
    /* 0x060 */ f32 waterDepth;
    /* 0x064 */ u8 pad64[0x6C - 0x64];
    /* 0x06C */ f32 pushX;
    /* 0x070 */ f32 pushZ;
    /* 0x074 */ f32 fallSpeed;
    /* 0x078 */ Matrix gunMtx;
    /* 0x0B8 */ u16 lastSpeech;
    /* 0x0BA */ u8 padBA[0xBC - 0xBA];
    /* 0x0BC */ SoundMask *speechSound;
    /* 0x0C0 */ u8 padC0[0xC8 - 0xC0];
    /* 0x0C8 */ SoundHandle skidSound;
    /* 0x0CC */ SoundHandle jetSound;
    /* 0x0D0 */ u8 padD0[0xD4 - 0xD0];
    /* 0x0D4 */ SoundHandle splashSound;
    /* 0x0D8 */ u8 padD8[0x104 - 0xD8];
    /* 0x104 */ s16 cameraYaw;
    /* 0x106 */ u8 pad106[0x10A - 0x106];
    /* 0x10A */ s16 cameraYawOffset;
    /* 0x10C */ u8 pad10C;
    /* 0x10D */ u8 sidekickPad;
    /* 0x10E */ u8 pad10E[0x11C - 0x10E];
    /* 0x11C */ s16 manualYaw;
    /* 0x11E */ s16 unk11E;
    /* 0x120 */ s16 lean;
    /* 0x122 */ u8 pad122[0x128 - 0x122];
    /* 0x128 */ s16 swimYaw;
    /* 0x12A */ s16 swimPitch;
    /* 0x12C */ s16 swimRoll;
    /* 0x12E */ u8 pad12E[0x13C - 0x12E];
    /* 0x13C */ s16 halfTurnYaw;
    /* 0x13E */ u8 halfTurning;
    /* 0x13F */ u8 pad13F[0x148 - 0x13F];
    /* 0x148 */ s8 hurtTime;
    /* 0x149 */ s8 pushTime;
    /* 0x14A */ s8 jetFlames; // One bit per jet flame
    /* 0x14B */ s8 burnTime;
    /* 0x14C */ u8 pad14C[0x185 - 0x14C];
    /* 0x185 */ s8 airTime;
    /* 0x186 */ s8 unk186;
    /* 0x187 */ u8 pad187;
    /* 0x188 */ u8 unk188;
    /* 0x189 */ u8 pad189;
    /* 0x18A */ u8 drownTime;
    /* 0x18B */ s8 bubbleTime;
    /* 0x18C */ u8 pad18C[0x190 - 0x18C];
    /* 0x190 */ u8 fallDamage;
    /* 0x191 */ u8 pad191[0x198 - 0x191];
    /* 0x198 */ u8 unk198;
    /* 0x199 */ s8 blocked;
    /* 0x19A */ u8 pad19A[0x19C - 0x19A];
    /* 0x19C */ s8 fade;
    /* 0x19D */ u8 pad19D;
    /* 0x19E */ u8 unk19E;
    /* 0x19F */ u8 transformer;
    /* 0x1A0 */ u8 pad1A0[0x1C6 - 0x1A0];
    /* 0x1C6 */ s16 aimYaw;
    /* 0x1C8 */ s16 aimPitch;
    /* 0x1CA */ s16 aimPointYaw;
    /* 0x1CC */ s16 aimPointPitch;
    /* 0x1CE */ s16 headYaw;
    /* 0x1D0 */ s16 headPitch;
    /* 0x1D2 */ u8 pad1D2[0x1D8 - 0x1D2];
    /* 0x1D8 */ s16 lookYaw;
    /* 0x1DA */ s16 lookPitch;
    /* 0x1DC */ s16 neckYaw;
    /* 0x1DE */ s16 neckPitch;
    /* 0x1E0 */ s16 unk1E0;
    /* 0x1E2 */ s16 manualPitch;
    /* 0x1E4 */ f32 aimYawVel;
    /* 0x1E8 */ f32 aimPitchVel;
    /* 0x1EC */ f32 zoom;
    /* 0x1F0 */ f32 zoomVel;
    /* 0x1F4 */ s8 armedTime;
    /* 0x1F5 */ s8 lookTime;
    /* 0x1F6 */ s8 recoilTime;
    /* 0x1F7 */ s8 recoil;
    /* 0x1F8 */ s8 unk1F8;
    /* 0x1F9 */ u8 unk1F9;
    /* 0x1FA */ u8 unk1FA;
    /* 0x1FB */ u8 pad1FB[0x240 - 0x1FB];
    /* 0x240 */ s16 jointList[(0x340 - 0x240) / 2]; // Length unknown
    /* 0x340 */ s8 rightHitTime;
    /* 0x341 */ u8 rightHitShift;
    /* 0x342 */ s8 leftHitTime;
    /* 0x343 */ u8 leftHitShift;
    /* 0x344 */ u8 pad344[0x34A - 0x344];
    /* 0x34A */ s16 bodyRoll;
    /* 0x34C */ u8 pad34C[0x354 - 0x34C];
    /* 0x354 */ f32 groundMoveX;
    /* 0x358 */ f32 groundMoveY;
    /* 0x35C */ f32 groundMoveZ;
    /* 0x360 */ DogSurface *surface;
    /* 0x364 */ u8 pad364[0x510 - 0x364];
    /* 0x510 */ Object *platform; // Object the player stands on
    /* 0x514 */ u8 pad514[0x520 - 0x514];
    /* 0x520 */ s32 surfaceFlags; // Batch flags under any point
    /* 0x524 */ u8 pad524[0x532 - 0x524];
    /* 0x532 */ u8 pointsHit; // One bit per point
    /* 0x533 */ u8 pad533;
    /* 0x534 */ u8 squashed;
    /* 0x535 */ u8 pad535;
    /* 0x536 */ s16 damageTaken;
    /* 0x538 */ s8 unk538; // Time until the next shot
    /* 0x539 */ u8 pad539[0x53D - 0x539];
    /* 0x53D */ s8 unk53D; // Time before the shot
    /* 0x53E */ u8 pad53E[0x540 - 0x53E];
    /* 0x540 */ u32 unk540_31 : 1;
    /*       */ u32 unk540_30 : 1;
    /*       */ u32 unk540_28 : 2;
    /*       */ u32 unk540_27 : 1;
    /*       */ u32 unk540_26 : 1;
    /*       */ u32 unk540_25 : 1;
    /*       */ u32 unk540_20 : 5;
    /*       */ u32 unk540_16 : 4;
    /*       */ u32 unk540_7 : 9;
    /*       */ u32 unk540_6 : 1;
    /*       */ u32 unk540_0 : 6;
    /* 0x544 */ Vec3f gunPos;
    /* 0x550 */ u8 pad550[0x568 - 0x550];
    /* 0x568 */ u8 state;
    /* 0x569 */ u8 walkingBack;
    /* 0x56A */ u8 landState; // State to return to after a fall
    /* 0x56B */ s8 landTime;
    /* 0x56C */ u8 strafing;
    /* 0x56D */ u8 pad56D[0x56F - 0x56D];
    /* 0x56F */ s8 unk56F;
    /* 0x570 */ u8 pad570[0x576 - 0x570];
    /* 0x576 */ s8 skidTime;
    /* 0x577 */ s8 throwTime;
    /* 0x578 */ u8 pad578[0x57A - 0x578];
    /* 0x57A */ s8 jumpDelay;
    /* 0x57B */ u8 jumpPower;
    /* 0x57C */ f32 groundY;
    /* 0x580 */ u8 pad580[0x585 - 0x580];
    /* 0x585 */ s8 weapon;
    /* 0x586 */ u8 pad586[0x58C - 0x586];
    /* 0x58C */ s16 fuel;
    /* 0x58E */ s8 hoverState; // 0 until the jump button has been released
    /* 0x58F */ s8 hoverTime;
    /* 0x590 */ s8 hoverPause;
    /* 0x591 */ s8 hoverCount;
    /* 0x592 */ s16 fuelShownTime;
    /* 0x594 */ f32 lift; // Part of the gravity taken away
    /* 0x598 */ u8 pad598[0x5BC - 0x598];
    /* 0x5BC */ Object *shield;
    /* 0x5C0 */ Object *cutCamera;
    /* 0x5C4 */ u8 pad5C4[0x5C8 - 0x5C4];
    /* 0x5C8 */ s16 invulnerableTime;
    /* 0x5CA */ u8 pad5CA[0x5D8 - 0x5CA];
    /* 0x5D8 */ SoundHandle engineSound;
    /* 0x5DC */ SoundHandle landSound;
    /* 0x5E0 */ u8 pad5E0[0x5EC - 0x5E0];
    /* 0x5EC */ u8 engineStopping;
    /* 0x5ED */ u8 engineVolume;
    /* 0x5EE */ u8 unk5EE;
} DogPlayer;

/* Same layout as ControlModeKeys in charControl.c. */
typedef struct DogModeKeys {
    /* 0x00 */ s32 fire;
    /* 0x04 */ s32 nextWeapon;
    /* 0x08 */ s32 previousWeapon;
    /* 0x0C */ s32 jump;
    /* 0x10 */ s32 crouch;
    /* 0x14 */ s32 strafeLeft;
    /* 0x18 */ s32 strafeRight;
    /* 0x1C */ s32 zoomIn;
    /* 0x20 */ s32 zoomOut;
} DogModeKeys;

/* Entry of weaponTable. Same layout as WeaponDef in charControl.c. Size: 0x30 bytes. */
typedef struct DogWeaponDef {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 range;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 yawAngle;
    /* 0x18 */ f32 pitchAngle;
    /* 0x1C */ f32 lockYawAngle;
    /* 0x20 */ f32 lockPitchAngle;
    /* 0x24 */ u8 pad24[0x30 - 0x24];
} DogWeaponDef;

/* Same layout as HitSphere in hit.c. Size: 0x34 bytes. */
typedef struct DogHitSphere {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
    /* 0x0C */ u8 padC[0x34 - 0xC];
} DogHitSphere;

/* Same layout as ObjectShadow in objects.c. */
typedef struct DogShadow {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ u8 unkE;
} DogShadow;

/* Same layout as Wake and WakeRipple in fx.c. */
typedef struct DogWake {
    /* 0x00 */ u8 flags;
} DogWake;

typedef struct DogRipple {
    /* 0x00 */ u8 pad0[0x75];
    /* 0x75 */ u8 visible;
    /* 0x76 */ u8 pad76[0x80 - 0x76];
    /* 0x80 */ f32 height;
    /* 0x84 */ DogWake *wake;
} DogRipple;

typedef struct DogLevel {
    /* 0x00 */ u8 pad0[0xE2];
    /* 0xE2 */ u8 groundType;
} DogLevel;

/* Entry of the splash object. */
typedef struct SplashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 scale;
    /* 0x0C */ f32 speed;
} SplashEntry;

typedef struct WaterbubbleEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 angle;
    /* 0x0C */ f32 speed;
    /* 0x10 */ f32 surfaceY;
} WaterbubbleEntry;

#define OBJ_ANIM(obj) (((s8 *) (obj))[0x3B])
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_SHADOW(obj) (*(DogShadow **) &(obj)->pad4C[0])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])
#define OBJ_RIPPLE(obj) (*(DogRipple **) &(obj)->pad4C[8])
#define OBJ_BLINK_MODE(obj) ((obj)->pad8C[0x13])

extern u8 invulnerabilityCheat;
extern u8 allweaponsCheat;
extern DogModeKeys *controlModeKeys;
extern DogWeaponDef weaponTable[];
extern s32 quickWeaponKey[4];

MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
void mainPlayerCollected(s32 playerIndex, s32 character, s32 item);
void mainPauseDisable(s32 arg0);
void controlPlatform(Object *obj, ControlPlayer *player, f32 updateRate);
void controlSquashCheckPrior(Object *obj, ControlPlayer *player, s32 updateRate);
void controlSquashCheckPost(Object *obj, ControlPlayer *player, s32 updateRate);
void controlUpdatePlayerAim(Object *obj, ControlPlayer *player, f32 range, f32 yawAngle, f32 pitchAngle,
                            f32 lockYawAngle, f32 lockPitchAngle, s32 updateRate);
void controlFadePlayer(ControlPlayer *player, MultiCharacter *character, s32 updateRate);
void controlEmptyPlayersHand(Object *obj);
void controlClearAimlocks(ControlPlayer *player);
s32 controlSelectWeapon(Object *obj, ControlPlayer *player, s32 weapon);
void controlSelectNextWeapon(Object *obj, ControlPlayer *player);
void controlSelectPreviousWeapon(Object *obj, ControlPlayer *player);
s32 controlUpdateWeapon(Object *obj, ControlPlayer *player, f32 updateRate);
s32 controlThrowWeapon(s32 weapon);
void controlUpdateJetFlames(Object *obj, ControlPlayer *player, s32 burnTriggers, s32 startTriggers, s32 updateRate);
void controlSetRumble(s32 controllerIndex, s32 arg1, s32 arg2, s32 thrown, s32 damage);
void controlWalkingBack(Object *obj, ControlPlayer *player, f32 *speed, s16 yaw, s16 forwardRange, s16 backRange,
                        f32 forwardLimit, f32 backLimit);
void controlHalfTurn(Object *obj, ControlPlayer *player, f32 *speed, s16 *yaw, s16 startRange, s16 endRange,
                     s32 *started, f32 scale, f32 updateRate);
s32 controlGetManualAim(Object *obj, ControlPlayer *player, s16 yawRange, s16 pitchRange, s32 minPitch, s32 maxPitch,
                        s16 *yawOut, s16 *pitchOut, f32 updateRate);
s32 controlPlayerGunWeight(ControlPlayer *player);
s32 controlGroundHits(Object *obj, ControlPlayer *player, f32 updateRate);
void controlFrozen(Object *obj, ControlPlayer *player);
void sidekickpadMovePlayer(Object *obj, ControlPlayer *player, s32 updateRate);
void transformerMovePlayer(Object *obj, ControlPlayer *player, s32 updateRate);
void invincibilityShieldTransform(Object *shield, f32 scale, f32 height, s32 opacity);
s32 trackPolyHeight(f32 xPos, f32 zPos, f32 *yOut, s32 flags);
void objEnsureNotTargetted(Object *obj);
s32 hitPlayerKilledPlayer(Object *killer, Object *victim);
s32 objMakeGunMtx(Object *obj, ModelInstance_JFG *modInst, ObjectModel_JFG *model, s32 weapon, Matrix mtx, f32 *x,
                  f32 *y, f32 *z);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void objAnimTextures(Object *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void wakeUpdateRipple(Object *obj, s32 updateRate);
void partUpdateTriggers(Object *obj, s32 updateRate);
void amSndSetVol(u16 index, ALSoundState *handle, u8 volume);
void *dropletAdd(f32 scale, f32 x, f32 y, f32 z, f32 groundY, f32 velX, f32 velY, f32 velZ);
void fxNightVisionSkip(void);
void frontFlashScreen(Gfx **gfx, s32 player, s32 effect);
void camSetZoom(s32 camNo, f32 zoom);
s32 mathSin(s16 angle);

void dogSplashIntoWater(Object *obj, DogPlayer *player, s32 updateRate);
void dogEmitFootstepDroplets(Object *obj, DogPlayer *player, f32 prevFrame, f32 speed);
void dogUpdateHitReactions(Object *obj, DogPlayer *player, s32 updateRate);
void dogJetAnimateTextures(ObjectModel_JFG *model, ModelInstance_JFG *modInst, DogPlayer *player, s32 updateRate);
void dogUpdateStrafe(Object *obj, DogPlayer *player, f32 updateRate);
void dogCrawlStub(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void dogUpdateWalkState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void dogUpdateCrouchState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void dogUpdateJumpState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void dogPoseAimJoint(DogPlayer *player, s16 roll, s16 pitch, s16 yaw);
void dogPoseNeckJoint(s16 pitch, s16 yaw);
void dogUpdateAimState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void dogUpdateAimMoveState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
s32 dogSelectGroundMove(DogPlayer *player, f32 *frame);
void dogSetAnimMove(Object *obj, DogPlayer *player, s32 move, f32 frame);
void dogUpdateAnimation(Object *obj, DogPlayer *player, f32 speed, f32 updateRate);
void dogUpdateMovement(Object *obj, DogPlayer *player, f32 updateRate);
void dogUpdateAutoAimPose(Object *obj, DogPlayer *player, s32 updateRate);
void dogUpdateSwimState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void dogUpdateDeadState(Object *obj, DogPlayer *player, f32 speed, f32 yaw, f32 updateRate);

DogPoint gDogPoints[4] = {
    { { 0.0f, 18.0f, -9.0f }, 18.0f, 2, TRUE },
    { { 0.0f, 18.0f, 9.0f }, 18.0f, 2, TRUE },
    { { -8.0f, 22.0f, -2.0f }, 22.0f, 2, TRUE },
    { { 8.0f, 22.0f, -2.0f }, 22.0f, 2, TRUE },
};

DogPoint *gDogPointLists[2][2] = {
    { &gDogPoints[0], &gDogPoints[1] },
    { &gDogPoints[2], &gDogPoints[3] },
};

DogSurface gDogSurfaces[2] = {
    { gDogPointLists[0], 0, 3, 0, 0, 5, 36.0f, 54.0f },
    { gDogPointLists[1], 0, 3, 0, 0, 5, 44.0f, 60.0f },
};

DogMove gDogMoves[29] = {
    { 0, 0, 0, 0, 0 },    { 1, 1, 1, 0, 0 },    { 2, 2, 2, 0, 0 },    { 3, 3, 3, 0, 0 },    { 4, 4, 4, 0, 0 },
    { 5, 5, 5, 0, 0 },    { 6, 6, 6, 0, 0 },    { 7, 7, 7, 0, 0 },    { 8, 8, 8, 0, 0 },    { 9, 18, 9, 0, 0 },
    { 10, 18, 10, 0, 0 }, { 11, 18, 11, 0, 0 }, { 12, 18, 12, 0, 0 }, { 13, 18, 13, 0, 0 }, { 14, 14, 14, 0, 0 },
    { 15, 15, 15, 0, 0 }, { 16, 16, 16, 0, 0 }, { 17, 17, 17, 0, 0 }, { 9, 18, 9, 0, 0 },   { 19, 19, 19, 0, 0 },
    { 20, 20, 20, 0, 0 }, { 21, 21, 21, 0, 0 }, { 22, 22, 22, 0, 0 }, { 23, 23, 23, 0, 0 }, { 24, 24, 24, 0, 0 },
    { 25, 25, 25, 0, 0 }, { 26, 26, 26, 0, 0 }, { 27, 27, 27, 0, 0 }, { 28, 28, 28, 0, 0 },
};

/* Speed of each animation. */
#ifdef VERSION_pal
f32 gDogAnimSpeeds[24] = {
    0.014f, 0.011f, 0.007f, 0.014f, 0.0144f, 0.024f, 0.02f, 0.012f, 0.03f, 0.006f,
    0.009f, 0.006f, 0.006f, 0.024f, 0.024f, 0.006f, 0.012f, 0.04f, 0.006f, 0.012f,
    0.01f, 0.024f, 0.012f, 0.008f,
};
#else
f32 gDogAnimSpeeds[24] = {
    0.014f, 0.011f, 0.007f, 0.014f, 0.012f, 0.02f, 0.0167f, 0.01f,  0.025f, 0.005f, 0.0075f, 0.005f,
    0.005f, 0.02f,  0.02f,  0.005f, 0.01f,  0.0334f, 0.005f, 0.01f, 0.01f,  0.02f,  0.01f,   0.0067f,
};
#endif

#ifdef VERSION_pal
f32 gDogJetAnimSpeeds[29] = {
    0.015f, 0.0175f, 0.02f, 0.015f, 0.0144f, 0.024f, 0.0252f, 0.0144f, 0.03f, 0.018f,
    0.018f, 0.018f, 0.018f, 0.018f, 0.024f, 0.006f, 0.024f, 0.03f, 0.018f, 0.0264f,
    0.012f, 0.0204f, 0.012f, 0.008f, 0.024f, 0.06f, 0.06f, 0.024f, 0.008f,
};
#else
f32 gDogJetAnimSpeeds[29] = {
    0.015f, 0.0175f, 0.02f, 0.015f, 0.012f, 0.02f, 0.021f, 0.012f, 0.025f,  0.015f,
    0.015f, 0.015f,  0.015f, 0.015f, 0.02f, 0.005f, 0.02f, 0.025f, 0.015f,  0.022f,
    0.012f, 0.017f,  0.01f, 0.0067f, 0.02f, 0.05f, 0.05f,  0.02f,  0.0067f,
};
#endif

s16 D_overlay_17_00006430[16] = { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 };

/* Object::unk84 flags for each ground type. */
s32 gDogSkidTriggers[3] = { 2, 4, 2 };
s32 gDogLandTriggers[3] = { 8, 16, 64 };

DogMoodEvent gDogMoodEvents[13] = {
    { 500, -250, -250, "Player hit (soft)" },
    { 1000, -500, -500, "Player hit (normal)" },
    { 2000, -1000, -1000, "Player hit (hard)" },
    { 400, 0, -32718, "Player Fired" },
    { 800, 0, -32668, "Player Threw Grenade" },
    { 0, 250, -32718, "Enemy hit (soft)" },
    { 0, 500, -32668, "Enemy hit (normal)" },
    { 0, 1000, -32568, "Enemy hit (hard)" },
    { 0, 1500, -32368, "Killed Enemy" },
    { -4000, 0, 2000, "Player Saved a Bear" },
    { 2000, -1000, -1000, "Player hit a Bear" },
    { 4000, -2000, -2000, "Player Killed a Bear" },
    { 1000, 0, -500, "Enemy killed a Bear" },
};

DogUnkParams D_overlay_17_00006608[19] = {
    { 0.004f, 0.8f, 0, 0 }, { 0.007f, 0.85f, 0, 0 }, { 0.01f, 0.85f, 0, 0 },  { 0.004f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.004f, 0.5f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.84f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
};

/* Turning while swimming, for each unit of speed. */
#ifdef VERSION_pal
f32 gDogSwimTurnRates[8] = { 0.006f, 0.0299f, 0.0359f, 0.0419f, 0.0478f, 0.0538f, 0.0597f, 0.0597f };
#else
f32 gDogSwimTurnRates[8] = { 0.005f, 0.025f, 0.03f, 0.035f, 0.04f, 0.045f, 0.05f, 0.05f };
#endif
#ifdef VERSION_pal
f32 gDogSwimYawRates[8] = { 0.012f, 0.018f, 0.024f, 0.0299f, 0.0419f, 0.0538f, 0.0538f, 0.0538f };
#else
f32 gDogSwimYawRates[8] = { 0.01f, 0.015f, 0.02f, 0.025f, 0.035f, 0.045f, 0.045f, 0.045f };
#endif
#ifdef VERSION_pal
f32 gDogJetSwimTurnRates[8] = { 0.012f, 0.0359f, 0.0448f, 0.0567f, 0.0716f, 0.0864f, 0.0864f, 0.0864f };
#else
f32 gDogJetSwimTurnRates[8] = { 0.01f, 0.03f, 0.0375f, 0.0475f, 0.06f, 0.0725f, 0.0725f, 0.0725f };
#endif
#ifdef VERSION_pal
f32 gDogJetSwimYawRates[8] = { 0.018f, 0.024f, 0.0329f, 0.0448f, 0.0597f, 0.0745f, 0.0745f, 0.0745f };
#else
f32 gDogJetSwimYawRates[8] = { 0.015f, 0.02f, 0.0275f, 0.0375f, 0.05f, 0.0625f, 0.0625f, 0.0625f };
#endif

s32 gDogRumbleTime;
s32 gDogRumbleStrength;
s32 gDogMoveChanges;
s32 gDogStandUp;
s32 gDogThrowTime; // DogPlayer::throwTime at the start of the update
s16 *gDogJointList;

void dogControl(Object *obj, s32 updateRate) {
    s32 swimming;
    s32 thrown;
    f32 speed;
    f32 height;
    f32 scaleY;
    Vec3f up;
    s16 yaw;
    Vec3s rotation;
    s32 waterFlags;
    DogWake *wake;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    MultiCharacter *character;
    DogPlayer *player;
    DogWeaponDef *def;
    s32 weapon;
    s32 i;
    Game *game;
    s32 pad44;

    gDogMoveChanges = 0;
    gDogStandUp = FALSE;
    player = (DogPlayer *) obj->racer;
    obj->unk84 = 0;
    gDogJointList = player->jointList;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    if (player->state != STATE_JUMP) {
        player->landState = STATE_WALK;
    }
    player->jetFlames = 0;
    player->unk19E = 0;
    player->unk11E = 0;
    player->lean = 0;
    gDogRumbleTime = 0;
    gDogRumbleStrength = 0;

    controlPlatform(obj, (ControlPlayer *) player, updateRate);
    controlSquashCheckPrior(obj, (ControlPlayer *) player, updateRate);
    gDogThrowTime = player->throwTime;
    if (player->landTime) {
        controlDisableJoypad(1);
        player->landTime -= updateRate;
        if (player->landTime < 0) {
            player->landTime = 0;
        }
    }
    if (player->throwTime) {
        controlDisableJoypad(1);
        player->throwTime -= updateRate;
        if (player->throwTime < 0) {
            player->throwTime = 0;
        }
    }
    if (player->unk1F9 || player->unk1FA || player->unk186 || player->unk198 || player->unk5EE ||
        player->state == STATE_DEAD || player->cutCamera != NULL) {
        controlDisableJoypad(1);
    }
    if (player->transformer || player->sidekickPad) {
        controlDisableJoypad(1);
        if (OBJ_ANIM(obj) != MOVE_STILL) {
            dogSetAnimMove(obj, player, MOVE_STILL, 0.0f);
        }
    }
#if defined(VERSION_pal) || defined(VERSION_jpn)
    if (player->unk1F9 >= 3) {
        player->unk1F9 = 0;
    }
#endif
    if (player->unk1FA >= 2) {
        player->unk1FA = 0;
        gDogStandUp = TRUE;
    }
    if (player->unk198 >= 2) {
        player->unk198 = 0;
    }
    if (player->sidekickPad == 4) {
        player->sidekickPad = 0;
        player->lift = 0.0f;
    }
    controlReadJoypad(player->playerIndex);
    controlMakeGravity((ControlPlayer *) player);
    if (obj->segment.unk1C < -20.0f) {
        obj->segment.unk1C = -20.0f;
    }
    if (obj->segment.unk1C > 20.0f) {
        obj->segment.unk1C = 20.0f;
    }
    if (obj->segment.unk20 < -20.0f) {
        obj->segment.unk20 = -20.0f;
    }
    if (obj->segment.unk20 > 15.0f) {
        obj->segment.unk20 = 15.0f;
    }
    if (obj->segment.unk24 < -20.0f) {
        obj->segment.unk24 = -20.0f;
    }
    if (obj->segment.unk24 > 20.0f) {
        obj->segment.unk24 = 20.0f;
    }
    if (player->speed < -20.0f) {
        player->speed = -20.0f;
    }
    if (player->speed > 20.0f) {
        player->speed = 20.0f;
    }
    if (player->sideSpeed < -20.0f) {
        player->sideSpeed = -20.0f;
    }
    if (player->sideSpeed > 20.0f) {
        player->sideSpeed = 20.0f;
    }
    controlFSUvels((s16 *) obj, (ControlPlayer *) player);
    rotation.x = -player->manualYaw;
    rotation.y = -obj->segment.trans.rotation.y;
    rotation.z = -obj->segment.trans.rotation.z;
    up.z = up.x = 0.0f;
    up.y = -1.0f;
    mathOneFloatYPR(&rotation, &up);
    player->upX = up.x;
    player->upY = up.y;
    player->upZ = up.z;
    speed = sqrtf(controlXjoy * controlXjoy + controlYjoy * controlYjoy);
    if (speed > 65.0f) {
        speed = 65.0f;
    }
    speed *= DOG_RATE(0.0625f, 0.075f);
    if (speed != 0.0f) {
        yaw = Arctanf(controlXjoy, -controlYjoy) - controlcam->trans.rotation.x;
    } else {
        yaw = player->manualYaw;
    }
    if ((player->state == STATE_WALK || player->state == STATE_AIM || player->state == STATE_AIM_MOVE) &&
        !(player->surface->unk5 & player->pointsHit) && !player->sidekickPad && !player->transformer) {
        player->airTime += updateRate;
        if (player->airTime >= DOG_RATE(16, 14)) {
            player->groundY = obj->segment.trans.y_position;
            dogSetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->landState = player->state;
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    } else if ((player->state == STATE_CRAWL || player->state == STATE_CROUCH) &&
               !(player->surface->unk5 & player->pointsHit)) {
        player->airTime += updateRate;
        if (player->airTime >= DOG_RATE(16, 14)) {
            player->groundY = obj->segment.trans.y_position;
            dogSetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->landState = STATE_WALK;
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    } else {
        player->airTime = 0;
    }
    if (((player->surface->unk5 & player->pointsHit) && player->state != STATE_JUMP) || player->state == STATE_SWIM) {
        player->groundY = obj->segment.trans.y_position;
    }
    def = &weaponTable[character->unk70];
    if (player->state != STATE_AIM && player->state != STATE_AIM_MOVE && player->state != STATE_DEAD) {
        controlUpdatePlayerAim(obj, (ControlPlayer *) player, def->range, def->yawAngle, def->pitchAngle,
                               def->lockYawAngle, def->lockPitchAngle, updateRate);
    } else {
        player->armedTime = 1;
    }
    if (player->state != STATE_DEAD) {
        controlFadePlayer((ControlPlayer *) player, character, updateRate);
    }
    swimming = FALSE;
    waterFlags =
        trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &player->waterY, 0x80002000);
    if ((waterFlags & 0x80000000) && obj->segment.trans.y_position < player->waterY) {
        player->unk5EE = 1;
    }
    if ((waterFlags & 0x2000) && obj->segment.trans.y_position < player->waterY) {
        player->inWater = TRUE;
        player->waterDepth = player->waterY - obj->segment.trans.y_position;
        if (player->prevInWater != TRUE && player->fallSpeed < 0.0f) {
            dogSplashIntoWater(obj, player, updateRate);
        }
        if ((player->character == CHARACTER_DOG_JET && player->waterDepth > 12.5f) ||
            (player->character == CHARACTER_DOG && player->waterDepth > 28.0f)) {
            swimming = TRUE;
        }
    } else {
        player->inWater = FALSE;
        player->waterDepth = 0.0f;
    }
    if ((player->state < STATE_SWIM || player->state == STATE_AIM_MOVE || player->state == STATE_AIM) && swimming) {
        player->state = STATE_SWIM;
        player->swimPitch = 0;
        player->swimRoll = 0;
        player->swimYaw = player->manualYaw;
        if (player->character == CHARACTER_DOG_JET) {
            dogSetAnimMove(obj, player, MOVE_SWIM, obj->segment.unk28);
        } else {
            player->unk53D = 0;
            player->unk540_31 = FALSE;
            player->unk538 = 0;
            if (player->speed < -0.85f || player->speed > 0.85f || obj->segment.unk20 > 0.85f) {
                dogSetAnimMove(obj, player, MOVE_SWIM_FORWARD, obj->segment.unk28);
            } else {
                dogSetAnimMove(obj, player, MOVE_SWIM_IDLE, obj->segment.unk28);
            }
        }
    }
    if (obj->unk4C->unk6 < 0x100 && player->state != STATE_DEAD) {
        if (invulnerabilityCheat) {
            obj->unk4C->unk6 = 0x2200;
        } else {
            if (player->character == CHARACTER_DOG_JET && player->state == STATE_SWIM) {
                dogSetAnimMove(obj, player, MOVE_SWIM_DIE, 0.0f);
            } else {
                dogSetAnimMove(obj, player, MOVE_DIE, 0.0f);
            }
            obj->unk4C->unk6 = 0;
            if (!multiPlayerGame) {
                amTunePlay(56);
            } else {
                objEnsureNotTargetted(obj);
            }
            player->state = STATE_DEAD;
            controlKeys = 0;
            controlDkeys = 0;
            player->unk53D = 0;
            controlEmptyPlayersHand(obj);
            controlClearAimlocks((ControlPlayer *) player);
        }
    }
    if (player->state != STATE_WALK) {
        player->halfTurning = FALSE;
        if (player->state != STATE_CROUCH) {
            player->skidTime = 0;
        }
    }
    switch (player->state) {
        case STATE_WALK:
            dogUpdateWalkState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CROUCH:
            dogUpdateCrouchState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CRAWL:
            dogCrawlStub(obj, player, speed, yaw, updateRate);
            break;
        case STATE_JUMP:
            dogUpdateJumpState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM:
            dogUpdateAimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_SWIM:
            dogUpdateSwimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_DEAD:
            dogUpdateDeadState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM_MOVE:
            dogUpdateAimMoveState(obj, player, speed, yaw, updateRate);
            break;
    }
    if (player->recoilTime) {
        player->recoilTime -= updateRate;
        if (player->recoilTime < 0) {
            player->recoilTime = 0;
        }
    }
    if (allweaponsCheat) {
        character->unk6F = 15;
        character->unkA.half = 0x7FFF;
    }
    if ((character->unkA.half_unsigned & 0x20) && !mainPlayerHas(player->playerIndex, player->character, 10)) {
        mainPlayerCollected(player->playerIndex, player->character, 10);
    }
    player->unk540_28 = 0;
    if (character->unk6F >= 2) {
        weapon = character->unk70;
        if (player->weapon != character->unk70 && !disablejoy) {
            controlSelectWeapon(obj, (ControlPlayer *) player, player->weapon);
        } else if (controlModeKeys->nextWeapon & controlDkeys) {
            controlSelectNextWeapon(obj, (ControlPlayer *) player);
        } else if (controlModeKeys->previousWeapon & controlDkeys) {
            controlSelectPreviousWeapon(obj, (ControlPlayer *) player);
        } else {
            i = 0;
            game = mainGetGame();
            while (i < 4) {
                if ((quickWeaponKey[i] & controlDkeys) &&
                    controlSelectWeapon(obj, (ControlPlayer *) player, game->unk534[i])) {
                    break;
                }
                i++;
            }
        }
        if (weapon != character->unk70) {
            player->unk538 = 0;
            player->unk53D = 0;
            player->weapon = character->unk70;
        }
    }
    dogUpdateAnimation(obj, player, speed, updateRate);
    dogUpdateMovement(obj, player, updateRate);
    controlSquashCheckPost(obj, (ControlPlayer *) player, updateRate);
    if ((player->surfaceFlags & 0x8000) && player->state != STATE_DEAD && player->invulnerableTime == 0) {
        amSndPlay(0x214, &player->splashSound);
        charSpeak(obj, 3);
        obj->unk4C->unk6 -= 0x900;
        if (obj->unk4C->unk6 >= 0x100) {
            player->state = STATE_JUMP;
            obj->segment.unk20 = DOG_RATE(6.0f, 6.6255f);
            player->lift = 0.7f;
            player->burnTime = 60;
            player->jumpDelay = 0;
            player->groundY = obj->segment.trans.y_position;
            player->hoverState = 0;
            gDogRumbleTime |= 1;
            gDogRumbleStrength |= 1;
            objAnimSetMove(obj, MOVE_JUMP, 0.0f);
        } else {
            obj->unk4C->unk6 = 0;
            if (multiPlayerGame) {
                hitPlayerKilledPlayer(obj, obj);
            }
        }
    } else if (player->burnTime > 0) {
        player->burnTime -= updateRate;
        obj->unk84 |= 0x80;
    }
    if (player->state != STATE_AIM && player->state != STATE_AIM_MOVE && player->state != STATE_JUMP &&
        player->state != 8) {
        dogUpdateAutoAimPose(obj, player, updateRate);
    }
    if (player->shield != NULL) {
        switch (player->state) {
            case STATE_CRAWL:
                invincibilityShieldTransform(player->shield, 1.5f, 0.5f, 40);
                break;
            case STATE_SWIM:
                invincibilityShieldTransform(player->shield, 1.5f, 0.5f, 120);
                break;
            case STATE_CROUCH:
                invincibilityShieldTransform(player->shield, 1.0f, 0.75f, 120);
                break;
            default:
                invincibilityShieldTransform(player->shield, 1.0f, 1.0f, 120);
                break;
        }
    }
    if (player->character == CHARACTER_DOG_JET) {
        if (player->state == STATE_WALK) {
            player->bodyRoll = dAngle(player->bodyRoll, player->lean, 1.0f - Powerf(0.96f, updateRate));
        } else {
            player->bodyRoll = dAngle(player->bodyRoll, 0, 1.0f - Powerf(0.96f, updateRate));
        }
        if (player->bodyRoll < 0) {
            ADD_JOINT(JOINT_Z(15), -player->bodyRoll);
        } else if (player->bodyRoll > 0) {
            ADD_JOINT(JOINT_Z(13), -player->bodyRoll);
        }
    }
    dogUpdateHitReactions(obj, player, updateRate);
    if (player->character == CHARACTER_DOG_JET) {
        ADD_JOINT(JOINT_Z(9), -obj->segment.trans.rotation.z);
    } else {
        ADD_JOINT(JOINT_Z(15), -obj->segment.trans.rotation.z);
    }
    if (player->unk540_6) {
        ADD_JOINT(JOINT_SCALE | JOINT_X(8), 0x20);
        ADD_JOINT(JOINT_SCALE | JOINT_Y(8), 0x20);
        ADD_JOINT(JOINT_SCALE | JOINT_Z(8), 0x20);
    }
    *gDogJointList = JOINT_LIST_END;
    gDogJointList++;
    if (player->skidTime ||
        (player->unk188 && (player->pointsHit & player->surface->unk5) &&
         (obj->segment.unk1C < -1.0f || obj->segment.unk1C > 1.0f || obj->segment.unk24 < -1.0f ||
          obj->segment.unk24 > 1.0f))) {
        obj->unk84 |= gDogSkidTriggers[((DogLevel *) levelGetLevel())->groundType];
        if (player->skidSound == NULL) {
            amSndPlay(28, &player->skidSound);
        }
    } else {
        obj->unk84 &= ~6;
        if (player->skidSound != NULL) {
            amSndStop(player->skidSound);
        }
    }
    if (player->state == STATE_DEAD || player->sidekickPad || player->transformer) {
        OBJ_BLINK_MODE(obj) = 3;
    } else {
        OBJ_BLINK_MODE(obj) = 0;
    }
    modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    if (modInst != NULL && modInst->unkA) {
        model = modInst->objModel;
        scaleY = player->scaleY;
        modGenAnimMatrices(modInst, model, obj, scaleY, 0.0f);
        player->unk540_26 = objMakeGunMtx(obj, modInst, model, character->unk70, player->gunMtx, &player->gunPos.x,
                                          &player->gunPos.y, &player->gunPos.z);
        lightObject(obj, modInst, OBJ_LIGHTING(obj), modInst->unk10[modInst->unkB]);
        if (player->character == CHARACTER_DOG) {
            objAnimTextures(obj, model, modInst, modInst->unkA);
        } else {
            dogJetAnimateTextures(model, modInst, player, modInst->unkA);
        }
        modInst->unkA = 0;
        if (model->unk2F >= 3) {
            height = modInst->unk70[2].y + 4.0f - obj->segment.trans.y_position;
            if (height >= 64.0f) {
                height = 63.9f;
            }
            OBJ_SHADOW(obj)->unkE = (s32) (height * 4.0f);
        }
    }
    thrown = controlUpdateWeapon(obj, (ControlPlayer *) player, updateRate);
    if (controlThrowWeapon(thrown)) {
        if (player->character == CHARACTER_DOG_JET && player->state == STATE_SWIM) {
            if (OBJ_ANIM(obj) == MOVE_SWIM_THROW) {
                objAnimSetMove(obj, MOVE_SWIM_THROW, 0.0f);
            } else {
                dogSetAnimMove(obj, player, MOVE_SWIM_THROW, 0.0f);
            }
        } else if (OBJ_ANIM(obj) == MOVE_THROW) {
            objAnimSetMove(obj, MOVE_THROW, 0.0f);
        } else {
            dogSetAnimMove(obj, player, MOVE_THROW, 0.0f);
        }
        player->throwTime = DOG_RATE(40, 34);
    }
    controlUpdateJetFlames(obj, (ControlPlayer *) player, 0xF000, 0xF00, updateRate);
    OBJ_RIPPLE(obj)->visible = FALSE;
    wake = OBJ_RIPPLE(obj)->wake;
    if (wake != NULL) {
        wake->flags &= ~2;
    }
    if (player->inWater == TRUE && player->waterDepth < 50.0f) {
        OBJ_RIPPLE(obj)->height = player->waterY;
        OBJ_RIPPLE(obj)->visible = TRUE;
        if (wake != NULL && (player->speed < -1.0f || player->speed > 1.0f || player->strafeSpeed < -1.0f ||
                             player->strafeSpeed > 1.0f)) {
            wake->flags |= 2;
        }
    }
    wakeUpdateRipple(obj, updateRate);
    partUpdateTriggers(obj, updateRate);
    if (OBJ_ANIM(obj) == MOVE_IDLE || OBJ_ANIM(obj) == 12) {
        if (player->speechSound == NULL) {
            amSndPlayXYZ(0x135, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 1, &player->speechSound);
            player->lastSpeech = 0x135;
        } else if (player->lastSpeech == 0x135) {
            amSndSetXYZ(player->speechSound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                        obj->segment.trans.z_position);
        }
    } else if (player->speechSound != NULL && player->lastSpeech == 0x135) {
        amSndStopXYZ(player->speechSound);
    }
    if (player->character == CHARACTER_DOG_JET) {
        if ((player->speed < -0.1f || player->speed > 0.1f || player->sideSpeed < -0.5f || player->sideSpeed > 0.5f) &&
            player->state != STATE_JUMP &&
            (controlXjoy || controlYjoy ||
             ((controlModeKeys->zoomOut | controlModeKeys->strafeLeft | controlModeKeys->strafeRight |
               controlModeKeys->zoomIn) &
              controlKeys))) {
            if (player->engineSound != NULL && player->engineStopping == TRUE) {
                amSndStop(player->engineSound);
            }
            if (player->engineSound == NULL) {
                player->engineStopping = FALSE;
                player->engineVolume = 127;
                amSndPlay(0x1F8, &player->engineSound);
            }
            player->engineVolume -= updateRate;
            if (player->engineVolume < 48) {
                player->engineVolume = 48;
            }
            amSndSetVol(0x1F8, player->engineSound, player->engineVolume);
        } else if (player->engineSound != NULL && player->engineStopping == FALSE) {
            amSndStop(player->engineSound);
            player->engineStopping = TRUE;
            amSndPlay(0x1F9, &player->engineSound);
        }
    }
    if (player->jetFlames) {
        if (player->jetSound == NULL) {
            amSndPlay(0x9C, &player->jetSound);
        }
    } else if (player->jetSound != NULL) {
        amSndStop(player->jetSound);
    }
    controlSetRumble(player->playerIndex, gDogRumbleTime, gDogRumbleStrength, thrown,
                     player->damageTaken / updateRate);
    player->damageTaken = 0;
}

s32 dogCanFire(Object *obj, DogPlayer *player) {
    s32 state;

    if (!player->skidTime && !player->halfTurning) {
        state = player->state & ~0x20;
        if (state == STATE_WALK || state == STATE_AIM || state == STATE_AIM_MOVE || state == STATE_DEAD ||
            (state == STATE_JUMP && player->jetFlames)) {
            return TRUE;
        }
        if (player->character == CHARACTER_DOG_JET && state == STATE_SWIM) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Splashes into the water. */
void dogSplashIntoWater(Object *obj, DogPlayer *player, s32 updateRate) {
    s32 volume;
    s32 triggers;
    Object *splash;
    SplashEntry entry;
    f32 speed;
    s16 rotationY;
    s16 rotationZ;

    volume = -player->fallSpeed * 15.0f;
    if (volume >= 128) {
        volume = 127;
    }
    amSndPlay(13, &player->splashSound);
    amSndSetVol(13, player->splashSound, volume);
    if (player->fallSpeed < -5.0f) {
        entry.common.objectID = 0xC0;
        entry.common.size = sizeof(SplashEntry);
        entry.common.x = obj->segment.trans.x_position;
        entry.common.y = player->waterY;
        entry.common.z = obj->segment.trans.z_position;
        entry.scale = 0x100;
        speed = -(player->fallSpeed + 5.0f);
        if (speed > 10.0f) {
            speed = 10.0f;
        }
        entry.speed = speed;
        splash = objSetupObject(&entry.common, 1);
        if (splash != NULL) {
            splash->segment.unk3C = 0;
        }
    } else {
        triggers = obj->unk84;
        rotationZ = obj->segment.trans.rotation.z;
        rotationY = obj->segment.trans.rotation.y;
        obj->segment.trans.y_position += player->waterDepth;
        obj->segment.trans.rotation.z = 0;
        obj->segment.trans.rotation.y = 0;
        obj->unk84 = 0x40;
        partUpdateTriggers(obj, updateRate);
        obj->segment.trans.y_position -= player->waterDepth;
        obj->segment.trans.rotation.y = rotationY;
        obj->segment.trans.rotation.z = rotationZ;
        obj->unk84 = triggers;
    }
}

/* Throws up drops of water when a paw comes down in it. */
void dogEmitFootstepDroplets(Object *obj, DogPlayer *player, f32 prevFrame, f32 speed) {
    s32 step;
    s32 count;
    f32 start;
    f32 end;
    f32 sine;
    f32 cosine;
    f32 x;
    f32 z;
    f32 side;
    f32 forward;
    f32 scale;
    Vec3f velocity;
    s16 rotation[2]; // Yaw and pitch

    if (player->state == STATE_WALK && player->waterDepth > 0.0f && player->speed < -1.0f) {
        step = FALSE;
        if (speed < 0.0f) {
            start = obj->segment.unk28;
            end = prevFrame;
            if (start > end) {
                start -= 1.0f;
            }
        } else {
            end = obj->segment.unk28;
            start = prevFrame;
            if (end < start) {
                end += 1.0f;
            }
        }
        if (start < 0.4f && end >= 0.4f) {
            side = 4.0f;
            forward = 16.0f;
            step = TRUE;
        } else if (start < 0.9f && end > 0.9f) {
            side = -4.0f;
            forward = 16.0f;
            step = TRUE;
        }
        if (step) {
            count = 2 - (s32) (player->speed + 1.0f);
            sine = Sinf(obj->segment.trans.rotation.x);
            cosine = Cosf(obj->segment.trans.rotation.x);
            x = obj->segment.trans.x_position + (side * cosine + forward * sine);
            z = obj->segment.trans.z_position + (forward * cosine - side * sine);
            while (count--) {
                scale = mathRnd(50, 100) * 0.01f;
                rotation[0] = obj->segment.trans.rotation.x + mathRnd(-0x2555, 0x2555);
                rotation[1] = mathRnd(0x2400, 0x3C00);
                velocity.z = mathRnd(12, 22) * -0.1f + player->speed * 0.25f;
                mathOneFloatPY((Vec3s *) rotation, &velocity);
                dropletAdd(scale, x, player->waterY, z, player->waterY, velocity.x, velocity.y, velocity.z);
            }
        }
    }
}

/* Reacts to hits, landings and other damage. */
void dogUpdateHitReactions(Object *obj, DogPlayer *player, s32 updateRate) {
    s32 i;
    s32 hurt;
    u8 leftTime;
    s32 leftShift;
    u8 rightTime;
    s32 rightShift;
    s32 damage;
    s32 angle;
    DogHitSphere *sphere;

    sphere = (DogHitSphere *) obj->unk4C->unk40;
    i = 0;
    hurt = FALSE;
    leftTime = 0;
    rightTime = 0;
    for (; i < obj->unk4C->unk32; i++) {
        if (sphere->flags & 0x40) {
            hurt = TRUE;
            if (player->character == CHARACTER_DOG) {
                switch (i) {
                    case 0:
                    case 1:
                        rightTime = 15;
                        rightShift = 4;
                        gDogRumbleTime |= 2;
                        gDogRumbleStrength |= 1;
                        break;
                    case 2:
                        rightTime = 15;
                        rightShift = 3;
                        gDogRumbleTime |= 4;
                        gDogRumbleStrength |= 1;
                        break;
                    default:
                        gDogRumbleTime |= 1;
                        gDogRumbleStrength |= 1;
                        leftTime = 15;
                        leftShift = 5;
                        break;
                }
            } else {
                switch (i) {
                    case 0:
                        gDogRumbleTime |= 4;
                        gDogRumbleStrength |= 1;
                        rightTime = 15;
                        rightShift = 3;
                        break;
                    case 1:
                        gDogRumbleTime |= 2;
                        gDogRumbleStrength |= 1;
                        rightTime = 15;
                        rightShift = 4;
                        break;
                    default:
                        gDogRumbleTime |= 1;
                        gDogRumbleStrength |= 1;
                        leftTime = 15;
                        leftShift = 5;
                        break;
                }
            }
        }
        sphere++;
    }
#ifdef VERSION_jpn
    if (hurt && obj->unk4C->unk6 >= 0x100) {
#else
    if (hurt) {
#endif
        if (leftTime && player->leftHitTime == 0) {
            player->leftHitTime = leftTime;
            player->leftHitShift = leftShift;
        }
        if (rightTime && player->rightHitTime == 0) {
            player->rightHitTime = rightTime;
            player->rightHitShift = rightShift;
        }
    }
    if (player->leftHitTime) {
        angle = mathSin(player->leftHitTime << 11) >> player->leftHitShift;
        if (player->character == CHARACTER_DOG) {
            ADD_JOINT(JOINT_Y(8), angle);
        } else {
            ADD_JOINT(JOINT_Y(5), angle);
        }
        if (player->leftHitTime > updateRate) {
            player->leftHitTime -= updateRate;
        } else {
            player->leftHitTime = 0;
        }
    }
    if (player->rightHitTime) {
        angle = mathSin(player->rightHitTime << 11) >> player->rightHitShift;
        if (player->character == CHARACTER_DOG) {
            ADD_JOINT(JOINT_X(8), angle);
        } else {
            ADD_JOINT(JOINT_X(5), angle);
        }
        if (player->rightHitTime > updateRate) {
            player->rightHitTime -= updateRate;
        } else {
            player->rightHitTime = 0;
        }
    }
    if (obj->unk4C->unk6 >= 0x100) {
        damage = player->fallDamage;
        if (damage == 0x80) {
            if (player->invulnerableTime == 0) {
                player->fallDamage = DOG_RATE(60, 50);
                obj->unk4C->unk6 -= 0x100;
                gDogRumbleTime |= 2;
                gDogRumbleStrength |= 2;
                hurt = TRUE;
            }
        } else if (damage == 0xC0) {
            if (player->invulnerableTime == 0) {
                player->fallDamage = DOG_RATE(60, 50);
                obj->unk4C->unk6 -= 0x200;
                gDogRumbleTime |= 4;
                gDogRumbleStrength |= 2;
                hurt = TRUE;
            }
        } else if (player->unk56F && player->fallDamage == 0) {
            player->fallDamage = DOG_RATE(60, 50);
            gDogRumbleTime |= 1;
            gDogRumbleStrength |= 1;
            hurt = TRUE;
        }
        if (obj->unk4C->unk6 < 0x100) {
            obj->unk4C->unk6 = 0;
            if (multiPlayerGame) {
                hitPlayerKilledPlayer(obj, obj);
            }
        }
    }
    player->fallDamage &= 0x3F;
    damage = player->fallDamage;
    if (damage > updateRate) {
        player->fallDamage = damage - updateRate;
    } else {
        player->fallDamage = 0;
    }
    if (hurt && player->state != STATE_DEAD) {
        charSpeak(obj, 3);
        player->hurtTime = DOG_RATE(8, 7);
    } else if (player->hurtTime > updateRate) {
        player->hurtTime -= updateRate;
    } else {
        player->hurtTime = 0;
    }
    if (player->hurtTime) {
        fxNightVisionSkip();
#ifdef VERSION_jpn
        frontFlashScreen(NULL, player->playerIndex, 0xFF7F7FFF);
#else
        frontFlashScreen(NULL, player->playerIndex, 0xFF0000FF);
#endif
    }
}

/* Animates the eyes and the tracks. */
void dogJetAnimateTextures(ObjectModel_JFG *model, ModelInstance_JFG *modInst, DogPlayer *player, s32 updateRate) {
    s32 textureIndex;
    s32 i;
    s32 frame;
    f32 strafeSpeed;
    f32 speed;
    s16 *offsets;
    TextureHeader *texture;
    ModelTextureState *state;

    state = modInst->unk74;
    offsets = modInst->unk78[modInst->unkB];
    for (i = 0; i < model->unk2C; i++) {
        textureIndex = state->unk4 & TEXTURE_STATE_INDEX;
        texture = model->textures[textureIndex].texture;
        switch (textureIndex) {
            case 2:
                frame = state->unk0;
                if ((state->unk4 & TEXTURE_STATE_BLINK) && player->state == STATE_DEAD) {
                    blinkMode = 3;
                }
                texAnimateTexture(texture, (u32 *) &state->unk4, &frame, updateRate);
                state->unk0 = frame;
                break;
            case 9:
            case 11:
                frame = state->unk0;
                if (player->skidTime == 0) {
                    strafeSpeed = player->strafeSpeed;
                    if (strafeSpeed < 0.0f) {
                        strafeSpeed = -strafeSpeed;
                    }
                    speed = player->speed;
                    if (speed < 0.0f) {
                        speed = -speed;
                    }
                    if (strafeSpeed > speed) {
                        frame += (s32) (-player->strafeSpeed * 128.0f);
                    } else {
                        frame += (s32) (-player->speed * 128.0f);
                    }
                }
                while (frame >= texture->numOfTextures) {
                    frame -= texture->numOfTextures;
                }
                while (frame < 0) {
                    frame += texture->numOfTextures;
                }
                state->unk0 = frame;
                break;
        }
        *offsets++ = (state->unk0 >> 8) * texture->textureSize;
        if (state->unk2 >= 0) {
            *offsets++ = (state->unk2 >> 8) * texture->textureSize;
        }
        state++;
    }
}

/* Moves sideways with the left and right buttons. */
void dogUpdateStrafe(Object *obj, DogPlayer *player, f32 updateRate) {
    player->strafing = FALSE;
    if (player->state == STATE_WALK || player->state == STATE_AIM || player->state == STATE_AIM_MOVE) {
        if (controlModeKeys->strafeLeft & controlKeys) {
            player->strafeSpeed -= DOG_RATE(0.175f, 0.21f) * updateRate;
            if (player->strafeSpeed < -DOG_RATE(2.25f, 2.7f)) {
                player->strafeSpeed = -DOG_RATE(2.25f, 2.7f);
            }
            if (player->character == CHARACTER_DOG_JET && OBJ_ANIM(obj) != MOVE_STRAFE_LEFT) {
                dogSetAnimMove(obj, player, MOVE_STRAFE_LEFT, 0.0f);
            }
            player->strafing = TRUE;
        } else if (controlModeKeys->strafeRight & controlKeys) {
            player->strafeSpeed += DOG_RATE(0.175f, 0.21f) * updateRate;
            if (player->strafeSpeed > DOG_RATE(2.25f, 2.7f)) {
                player->strafeSpeed = DOG_RATE(2.25f, 2.7f);
            }
            if (player->character == CHARACTER_DOG_JET && OBJ_ANIM(obj) != MOVE_STRAFE_RIGHT) {
                dogSetAnimMove(obj, player, MOVE_STRAFE_RIGHT, 0.0f);
            }
            player->strafing = TRUE;
        }
    }
    if (!player->strafing) {
        player->strafeSpeed *= Powerf(DOG_RATE(0.85f, 0.8228f), updateRate);
        if (player->strafeSpeed > -DOG_RATE(0.1f, 0.12f) && player->strafeSpeed < DOG_RATE(0.1f, 0.12f)) {
            player->strafeSpeed = 0.0f;
        }
    }
}

/* The dog does not crawl. */
void dogCrawlStub(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
}

/* Walking */
void dogUpdateWalkState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 halfTurnStarted;
    f32 absSpeed;
    f32 frame;
    s16 turn;

    if (player->skidTime) {
        player->skidTime -= (s32) updateRate;
        if (player->skidTime < 0) {
            player->skidTime = 0;
        }
    }
    if (OBJ_ANIM(obj) == MOVE_LAND && player->landTime == 0) {
        dogSetAnimMove(obj, player, dogSelectGroundMove(player, &frame), 0.0f);
    }
    if (controlKeys & R_TRIG) {
        player->manualYaw -= player->cameraYawOffset;
        player->cameraYawOffset = 0;
        yaw = player->manualYaw;
        if (lobbycamInuse() == NULL) {
            staticcamInuse();
        }
        player->manualPitch = 0;
        player->unk1E0 = 0;
        player->state = STATE_AIM_MOVE;
        player->headYaw = 0;
        player->headPitch = 0;
        player->aimYawVel = 0.0f;
        player->aimPitchVel = 0.0f;
        player->aimYaw = obj->segment.trans.rotation.x;
        player->aimPitch = obj->segment.trans.rotation.y;
        player->aimPointYaw = player->aimYaw;
        player->aimPointPitch = player->aimPitch;
        player->neckYaw = player->headYaw;
        player->neckPitch = player->headPitch;
        return;
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, DOG_RATE(5.0f, 6.0f),
                       DOG_RATE(3.0f, 3.6f));
    dogUpdateStrafe(obj, player, updateRate);
    if ((controlModeKeys->jump & controlDkeys) && !player->squashed) {
        absSpeed = player->speed;
        if (absSpeed < 0) {
            absSpeed = -absSpeed;
        }
        if (player->walkingBack) {
            player->jumpDelay = DOG_RATE(20, 18);
            player->jumpPower = 0;
            dogSetAnimMove(obj, player, MOVE_JUMP, 0.0f);
        } else if ((absSpeed > DOG_RATE(1.25f, 1.5f) && speed != 0.0f) || player->strafing) {
            player->jumpDelay = 0;
            obj->segment.unk20 += DOG_RATE(10.0f, 11.043f);
            if (player->platform != NULL) {
                obj->segment.unk20 -= player->platform->segment.unk20;
            }
            dogSetAnimMove(obj, player, MOVE_JUMP, 0.0f);
            charSpeak(obj, 0);
        } else {
            player->jumpDelay = DOG_RATE(24, 20);
            player->jumpPower = 0;
            dogSetAnimMove(obj, player, MOVE_CHARGE_JUMP, 0.0f);
        }
        player->groundY = obj->segment.trans.y_position;
        player->state = STATE_JUMP;
        player->hoverState = 0;
    } else if (controlModeKeys->crouch & controlDkeys) {
        absSpeed = player->speed;
        if (absSpeed < 0.0f) {
            absSpeed = -absSpeed;
        }
        if (absSpeed > DOG_RATE(2.0f, 2.4f)) {
            dogSetAnimMove(obj, player, MOVE_SKID, 0.0f);
            player->skidTime = DOG_RATE(40, 34);
        } else {
            dogSetAnimMove(obj, player, MOVE_CROUCH, 0.0f);
        }
        player->strafing = FALSE;
        player->state = STATE_CROUCH;
    }
    if (controlModeKeys->fire & controlKeys) {
        player->armedTime = 15;
    }
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    controlHalfTurn(obj, (ControlPlayer *) player, &speed, &yaw, 0x6AAA, 0x38E, &halfTurnStarted, DOG_RATE(0.0625f, 0.075f), updateRate);
    if (halfTurnStarted) {
        dogSetAnimMove(obj, player, MOVE_SKID, 0.0f);
    }
    turn = player->manualYaw;
    if (lobbycamInuse() == NULL && staticcamInuse() == NULL) {
        if (player->unk540_16 && !frontGetTargetControl(player->playerIndex)) {
            player->turnRate += (DOG_RATE(0.0333f, 0.0398f) - player->turnRate) * (1.0f - Powerf(DOG_RATE(0.9f, 0.8812f), updateRate));
        } else {
            player->turnRate += (DOG_RATE(0.075f, 0.0893f) - player->turnRate) * (1.0f - Powerf(DOG_RATE(0.975f, 0.9701f), updateRate));
        }
    }
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    absSpeed /= 1.0f;
    absSpeed *= absSpeed;
    if (absSpeed > 1.0f) {
        absSpeed = 1.0f;
    }
    absSpeed = 1.0f - ((player->turnRate - DOG_RATE(0.005f, 0.006f)) * absSpeed + DOG_RATE(0.005f, 0.006f));
    if (player->halfTurning) {
        absSpeed = DOG_RATE(0.925f, 0.9107f);
    }
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(absSpeed, updateRate));
    absSpeed = player->speed;
    player->speed = (1.0f - Powerf(DOG_RATE(0.95f, 0.9403f), updateRate)) * (speed - player->speed) + player->speed;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    turn = mathDiffAngle(turn, player->manualYaw);
#else
    turn = player->manualYaw - turn;
#endif
    absSpeed -= player->speed;
    if (player->state == STATE_WALK && absSpeed < DOG_RATE(-0.38f, -0.456f) && OBJ_ANIM(obj) != MOVE_THROW &&
        OBJ_ANIM(obj) != MOVE_SWIM_THROW && OBJ_ANIM(obj) != MOVE_LAND) {
        player->skidTime = 4;
        dogSetAnimMove(obj, player, MOVE_SKID, 0.0f);
    }
    absSpeed = player->speed;
    if (player->speed < 0.0f) {
        absSpeed = -player->speed;
    }
    if (absSpeed > DOG_RATE(3.0f, 3.6f)) {
        absSpeed = DOG_RATE(3.0f, 3.6f);
    }
    player->lean = turn * absSpeed * DOG_RATE(0.3333f, 0.2315f);
}

/* Crouching */
void dogUpdateCrouchState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    dogUpdateStrafe(obj, player, updateRate);
    if (player->skidTime) {
        player->skidTime -= (s32) updateRate;
        if (player->skidTime <= 0) {
            player->skidTime = 0;
            player->speed = 0.0f;
            dogSetAnimMove(obj, player, MOVE_CROUCH, 0.0f);
        }
    } else if (obj->segment.unk28 == 1.0f) {
        dogSetAnimMove(obj, player, MOVE_STAND, 0.0f);
        player->state = STATE_WALK;
        player->skidTime = 0;
    }
    player->speed *= Powerf(DOG_RATE(0.95f, 0.9403f), updateRate);
}

/* Jumping, falling and flying with the jets */
void dogUpdateJumpState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 pad74;
    s32 count;
    s32 sound;
    s32 turn;
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
    s32 absSpeed;
#endif
    s32 fuel;
    s32 volume;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 absSpeed;
#endif
    f32 rate;
    f32 frame;
    s32 ticks;
    f32 fallHeight;

    ticks = updateRate;
    if (player->hoverState == 0 && !(controlModeKeys->jump & controlKeys)) {
        player->hoverState = 1;
        player->hoverTime = DOG_RATE(60, 50);
        if (player->burnTime == 0) {
            player->lift = 0.0f;
        }
        player->hoverPause = 0;
        player->hoverCount = 0;
    }
    player->skidTime = 0;
    if ((player->surface->unk5 & player->pointsHit) && player->jumpDelay == 0) {
        if (!(player->surfaceFlags & 0x8000) || player->invulnerableTime != 0) {
            player->jetFlames = 0;
            player->burnTime = 0;
            player->state = player->landState;
            player->lift = 0.0f;
            fallHeight = player->groundY - obj->segment.trans.y_position;
            if (player->character == CHARACTER_DOG) {
                if (fallHeight > 240.0f) {
                    player->fallDamage = 0x80;
                } else if (fallHeight > 400.0f) {
                    player->fallDamage = 0xC0;
                }
            }
            dogSetAnimMove(obj, player, dogSelectGroundMove(player, &frame), 0.0f);
            player->state = STATE_WALK;
            charSpeak(obj, 1);
            if (player->character == CHARACTER_DOG_JET && fallHeight > 0.0f) {
                if (fallHeight >= 200) {
                    volume = 100;
                } else {
                    volume = 40.0f * fallHeight / 200.0f + 60.0f;
                }
                amSndPlay(0xF3, &player->landSound);
                amSndSetVol(0xF3, player->landSound, volume);
            }
            if (player->waterDepth < 1.0f) {
                obj->unk84 |= gDogLandTriggers[((DogLevel *) levelGetLevel())->groundType];
            }
        }
    } else if (player->jumpDelay > 0) {
        player->jumpDelay -= ticks;
        if (controlModeKeys->jump & controlKeys) {
            player->jumpPower += ticks;
        } else {
            player->jumpDelay = 0;
        }
        if (player->jumpDelay <= 0) {
            if (obj->segment.unk28 < 0.25f) {
                obj->segment.unk28 = 0.4f;
            }
            player->jumpDelay = 0;
            charSpeak(obj, 0);
            if (player->walkingBack) {
                obj->segment.unk20 += DOG_RATE(10.0f, 11.043f);
            } else {
                if (player->jumpPower > DOG_RATE(24, 20)) {
                    player->jumpPower = DOG_RATE(24, 20);
                }
                obj->segment.unk20 += DOG_RATE(6, (f32) 6.6255) + DOG_RATE(6.0f, 6.6255f) * player->jumpPower / DOG_RATE(24.0f, 20.0f);
            }
        }
        speed = 0.0f;
    } else if (player->character == CHARACTER_DOG_JET && player->hoverState != 0 && player->fuel > 0) {
        player->groundY +=
            (obj->segment.trans.y_position - player->groundY) * (1.0f - Powerf(DOG_RATE(0.9f, 0.8812f), updateRate));
        fuel = player->fuel;
        if ((controlModeKeys->crouch & controlKeys) && player->fuel > 0) {
            dogSetAnimMove(obj, player, MOVE_FLY, 0.0f);
            player->jetFlames = 0xF;
            if (player->fuel > 0) {
                player->fuel -= ticks;
            }
            player->hoverCount += ticks * 2;
            rate = 1.0f - Powerf(DOG_RATE(0.95f, 0.9403f), updateRate);
            player->lift += (Sinf(player->hoverCount << 8) * 0.125f + 1.0f - player->lift) * rate;
            obj->segment.unk20 *= Powerf(DOG_RATE(0.925f, 0.9107f), updateRate);
            player->burnTime = 0;
            gDogRumbleTime |= 1;
            gDogRumbleStrength |= 1;
        } else if ((controlModeKeys->jump & controlKeys) && player->fuel > 0) {
            dogSetAnimMove(obj, player, MOVE_FLY, 0.0f);
            player->jetFlames = 0xF;
            if (player->fuel > 0) {
                player->fuel -= ticks * 2;
            }
            player->lift += (1.0f - player->lift) * (1.0f - Powerf(DOG_RATE(0.95f, 0.9403f), updateRate));
            obj->segment.unk20 += (DOG_RATE(5.0f, 6.0f) - obj->segment.unk20) * (1.0f - Powerf(DOG_RATE(0.95f, 0.9403f), updateRate));
            player->burnTime = 0;
            gDogRumbleTime |= 2;
            gDogRumbleStrength |= 1;
        } else if (player->burnTime == 0) {
            player->lift *= Powerf(DOG_RATE(0.96f, 0.9522f), updateRate);
            if (player->lift < 0.2f) {
                dogSetAnimMove(obj, player, MOVE_FALL, 0.0f);
                player->lift = 0.0f;
            }
        }
        if (fuel != player->fuel) {
            player->fuelShownTime = DOG_RATE(360, 300);
        }
        count = DOG_RATE(600, 500);
        sound = 0x169;
        while (count) {
            if (count < fuel && count >= player->fuel) {
                amSndPlay(sound, NULL);
                count = 0;
            } else {
                count -= DOG_RATE(60, 50);
                sound--;
            }
        }
        if (player->fuel <= 0) {
            player->hoverState = 0;
        }
    } else if (player->hoverState != 0) {
        if (controlModeKeys->jump & controlKeys) {
            player->groundY += (obj->segment.trans.y_position - player->groundY) * (1.0f - Powerf(0.9f, updateRate));
            if (player->hoverCount < 4) {
                player->jetFlames = 0xF;
            }
            dogSetAnimMove(obj, player, MOVE_FLY, 0.0f);
            player->burnTime = 0;
            controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, DOG_RATE(5.0f, 6.0f),
                       DOG_RATE(3.0f, 3.6f));
        }
        if (player->hoverPause != 0) {
            player->lift *= Powerf(DOG_RATE(0.89f, 0.8695f), updateRate);
            player->hoverPause -= ticks;
            if (player->hoverPause <= 0) {
                player->hoverPause = 0;
                player->hoverTime = DOG_RATE(60, 50);
            }
            player->hoverState = 1;
        } else if ((controlModeKeys->jump & controlKeys) && player->hoverCount < 4) {
            player->jetFlames = 0xF;
            player->hoverState = 2;
            player->hoverTime -= ticks;
            obj->segment.unk20 *= Powerf(DOG_RATE(0.9f, 0.8812f), updateRate);
            player->lift += (1.15f - player->lift) * (1.0f - Powerf(DOG_RATE(0.89f, 0.8695f), updateRate));
            if (player->hoverTime <= 0) {
                player->hoverPause = DOG_RATE(12, 10);
                player->hoverCount++;
            }
            gDogRumbleTime |= 1;
            gDogRumbleStrength |= 1;
        } else {
            if (player->hoverState == 2) {
                player->hoverPause = DOG_RATE(12, 10);
                player->hoverCount++;
            }
            player->hoverState = 1;
            if (player->burnTime == 0) {
                player->lift *= Powerf(DOG_RATE(0.89f, 0.8695f), updateRate);
                if (player->lift < 0.01f) {
                    player->lift = 0.0f;
                }
                if (obj->segment.trans.y_position < player->groundY - 120.0f && OBJ_ANIM(obj) != MOVE_FALL) {
                    dogSetAnimMove(obj, player, MOVE_FALL, 0.0f);
                }
            }
        }
    } else if (player->burnTime == 0) {
        if (0.0f != player->lift) {
            player->lift *= Powerf(DOG_RATE(0.96f, 0.9522f), updateRate);
            if (player->lift < 0.2f) {
                player->lift = 0.0f;
            }
        }
        if (obj->segment.trans.y_position < player->groundY - 120.0f && OBJ_ANIM(obj) != MOVE_FALL) {
            dogSetAnimMove(obj, player, MOVE_FALL, 0.0f);
        }
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, DOG_RATE(5.0f, 6.0f),
                       DOG_RATE(3.0f, 3.6f));
    dogUpdateStrafe(obj, player, updateRate);
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    turn = player->manualYaw;
    player->speed = (1.0f - Powerf(DOG_RATE(0.95f, 0.9403f), updateRate)) * (speed - player->speed) + player->speed;
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(DOG_RATE(0.975f, 0.97f), updateRate));
#if defined(VERSION_pal) || defined(VERSION_jpn)
    turn = mathDiffAngle(turn, player->manualYaw);
#else
    turn = player->manualYaw - turn;
#endif
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    if (absSpeed > DOG_RATE(3.0f, 3.6f)) {
        absSpeed = DOG_RATE(3, 3.6);
    }
#if defined(VERSION_pal) || defined(VERSION_jpn)
    player->lean = turn / ticks * absSpeed * DOG_RATE(0.3333f, 0.2315f) * 6.0f;
#else
    player->lean = (f32) turn * absSpeed * 0.3333f * 3.0f;
#endif
    if (player->jetFlames) {
        turn = obj->segment.trans.rotation.z + (obj->segment.trans.rotation.z >> 1);
        ADD_JOINT(JOINT_Z(5), turn);
        ADD_JOINT(JOINT_Z(2), turn);
        ADD_JOINT(JOINT_Z(21), turn);
        ADD_JOINT(JOINT_Z(24), turn);
        turn = player->speed * 1400.0f;
        ADD_JOINT(JOINT_X(5), turn);
        ADD_JOINT(JOINT_X(2), turn);
        ADD_JOINT(JOINT_X(21), turn);
        ADD_JOINT(JOINT_X(24), turn);
    }
}

/* Turns the head towards the aim. */
void dogPoseAimJoint(DogPlayer *player, s16 roll, s16 pitch, s16 yaw) {
    if (player->character == CHARACTER_DOG_JET) {
        ADD_JOINT(JOINT_X(9), pitch);
        ADD_JOINT(JOINT_Y(9), yaw);
    } else {
        ADD_JOINT(JOINT_X(15), pitch);
        ADD_JOINT(JOINT_Y(15), yaw);
    }
}

void dogPoseNeckJoint(s16 pitch, s16 yaw) {
    if (pitch > 0x2AAA) {
        pitch = 0x2AAA;
    } else if (pitch < -0x2AAA) {
        pitch = -0x2AAA;
    }
    ADD_JOINT(JOINT_X(8), pitch);
    ADD_JOINT(JOINT_Y(8), yaw);
}

/* Aiming by hand */
void dogUpdateAimState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    f32 blend;

    player->skidTime = 0;
    player->halfTurning = FALSE;
    if (!(controlKeys & R_TRIG) && gDogThrowTime == 0) {
        player->state = STATE_WALK;
        player->manualYaw -= 0x18E3;
        obj->segment.trans.rotation.x -= 0x18E3;
        player->headYaw += 0x18E3;
        player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
        return;
    }
    dogUpdateStrafe(obj, player, updateRate);
    player->speed *= Powerf(DOG_RATE(0.95f, 0.9403f), updateRate);
    if (player->speed > -DOG_RATE(0.1f, 0.12f) && player->speed < DOG_RATE(0.1f, 0.12f)) {
        player->speed = 0.0f;
    }
    if (gDogThrowTime == 0) {
        controlGetManualAim(obj, (ControlPlayer *) player, 0xE38, 0xE38, -0x2AAA, 0x2AAA, &aimYaw, &aimPitch,
                            updateRate);
        aimYaw -= 0x18E3;
    } else {
        aimYaw = player->neckYaw;
        aimPitch = player->neckPitch - player->manualPitch;
    }
    blend = 1.0f - Powerf(DOG_RATE(0.8333f, 0.8035f), updateRate);
    player->unk1E0 = dAngle(player->unk1E0, aimPitch, blend);
    aimPitch += player->manualPitch;
    player->neckYaw = dAngle(player->neckYaw, aimYaw, blend);
    player->neckPitch = dAngle(player->neckPitch, aimPitch, blend);
    player->headYaw = dAngle(player->headYaw, aimYaw, blend);
    player->headPitch = dAngle(player->headPitch, aimPitch, blend);
    player->aimYaw = player->headYaw + obj->segment.trans.rotation.x;
    player->aimPitch = player->headPitch + obj->segment.trans.rotation.y;
    player->aimPointYaw = player->aimYaw;
    player->aimPointPitch = player->aimPitch;
    aimYaw = player->headYaw;
    aimPitch = player->headPitch;
    if (player->recoilTime) {
        aimPitch += (player->recoil * mathSin(player->recoilTime << 12)) >> 8;
    }
    dogPoseNeckJoint(player->neckPitch, player->neckYaw);
    dogPoseAimJoint(player, -obj->segment.trans.rotation.z, aimPitch, aimYaw);
}

/* Aiming by hand while moving */
void dogUpdateAimMoveState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    f32 accel;
    f32 blend;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->skidTime = 0;
    player->halfTurning = FALSE;
    if (!(controlKeys & R_TRIG) && gDogThrowTime == 0) {
        player->state = STATE_WALK;
        player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
        return;
    }
    dogUpdateStrafe(obj, player, updateRate);
    if (frontGetTargetControl(player->playerIndex) && character->unk70 != 7 &&
        ((controlModeKeys->zoomOut | controlModeKeys->zoomIn) & controlKeys)) {
        if (player->blocked) {
            accel = 0.0825f * updateRate;
        } else {
            accel = 0.2f * updateRate;
        }
        if (controlModeKeys->zoomIn & controlKeys) {
            player->speed -= accel;
            if (player->speed < -DOG_RATE(4.0625f, 4.875f)) {
                player->speed = -DOG_RATE(4.0625f, 4.875f);
            }
        } else {
            player->speed += accel;
            if (player->speed > DOG_RATE(3.0f, 3.6f)) {
                player->speed = DOG_RATE(3.0f, 3.6f);
            }
        }
    } else {
        player->speed *= Powerf(DOG_RATE(0.95f, 0.9403f), updateRate);
        if (player->speed > -DOG_RATE(0.1f, 0.12f) && player->speed < DOG_RATE(0.1f, 0.12f)) {
            player->speed = 0.0f;
        }
    }
    if (gDogThrowTime == 0) {
        if (controlGetManualAim(obj, (ControlPlayer *) player, 0xE38, 0xE38, -0x2AAA, 0x2AAA, &aimYaw, &aimPitch,
                                updateRate)) {
            camSetZoom(player->playerIndex, player->zoom);
        }
    } else {
        aimYaw = player->neckYaw;
        aimPitch = player->neckPitch - player->manualPitch;
    }
    blend = 1.0f - Powerf(DOG_RATE(0.8333f, 0.8035f), updateRate);
    player->unk1E0 = dAngle(player->unk1E0, aimPitch, blend);
    aimPitch += player->manualPitch;
    player->neckYaw = dAngle(player->neckYaw, aimYaw, blend);
    player->neckPitch = dAngle(player->neckPitch, aimPitch, blend);
    player->headYaw = dAngle(player->headYaw, aimYaw, blend);
    player->headPitch = dAngle(player->headPitch, aimPitch, blend);
    player->aimYaw = player->headYaw + obj->segment.trans.rotation.x;
    player->aimPitch = player->headPitch + obj->segment.trans.rotation.y;
    player->aimPointYaw = player->aimYaw;
    player->aimPointPitch = player->aimPitch;
    aimYaw = player->headYaw;
    aimPitch = player->headPitch;
    if (player->recoilTime) {
        aimPitch += (player->recoil * mathSin(player->recoilTime << 12)) >> 8;
    }
    dogPoseNeckJoint(player->neckPitch, player->neckYaw);
    dogPoseAimJoint(player, -obj->segment.trans.rotation.z, aimPitch, aimYaw);
}

/* Returns the move that suits the speed. */
s32 dogSelectGroundMove(DogPlayer *player, f32 *frame) {
    f32 speed;
    f32 strafeSpeed;
    f32 maxSpeed;
    s32 move;

    speed = player->speed;
    if (speed < 0.0f) {
        speed = -speed;
    }
    strafeSpeed = player->strafeSpeed;
    if (strafeSpeed < 0.0f) {
        strafeSpeed = -strafeSpeed;
    }
    maxSpeed = speed;
    if (speed < strafeSpeed) {
        maxSpeed = strafeSpeed;
    }
    if (maxSpeed < DOG_RATE(0.1f, 0.12f)) {
        if (player->unk1FA) {
            move = MOVE_IDLE;
        } else if (player->unk1F9) {
            move = MOVE_IDLE;
        } else if (player->unk198) {
            move = MOVE_IDLE;
        } else {
            move = mathRnd(MOVE_IDLE, 13);
        }
        *frame = 0.0f;
    } else if (player->walkingBack) {
        move = 3;
    } else if (maxSpeed > DOG_RATE(3.5f, 4.2f)) {
        move = 2;
    } else if (maxSpeed > DOG_RATE(2.0f, 2.4f)) {
        move = 1;
    } else {
        move = MOVE_STAND;
    }
    return move;
}

void dogSetAnimMove(Object *obj, DogPlayer *player, s32 move, f32 frame) {
    if (player->armedTime) {
        move = gDogMoves[move].armedAnim;
    } else if (controlPlayerGunWeight((ControlPlayer *) player)) {
        move = gDogMoves[move].heavyAnim;
    } else {
        move = gDogMoves[move].anim;
    }
    if (move != OBJ_ANIM(obj)) {
        objAnimSetMove(obj, move, frame);
        gDogMoveChanges++;
    }
}

void dogUpdateAnimation(Object *obj, DogPlayer *player, f32 speed, f32 updateRate) {
    f32 absSpeed;
    f32 strafeSpeed;
    f32 maxSpeed;
    f32 animSpeed;
    f32 frame;
    f32 prevFrame;
    s32 move;

    absSpeed = player->speed;
    if (absSpeed < 0) {
        absSpeed = -absSpeed;
    }
    strafeSpeed = player->strafeSpeed;
    if (strafeSpeed < 0) {
        strafeSpeed = -strafeSpeed;
    }
    maxSpeed = absSpeed;
    if (absSpeed < strafeSpeed) {
        maxSpeed = strafeSpeed;
    }
    move = OBJ_ANIM(obj);
    frame = obj->segment.unk28;
    prevFrame = obj->segment.unk28;
    if (player->character == CHARACTER_DOG_JET) {
        animSpeed = gDogJetAnimSpeeds[OBJ_ANIM(obj)];
    } else {
        animSpeed = gDogAnimSpeeds[OBJ_ANIM(obj)];
    }
    switch (OBJ_ANIM(obj)) {
        case 0:
        case 1:
        case 2:
        case 3:
            animSpeed *= maxSpeed;
            move = dogSelectGroundMove(player, &frame);
            break;
        case MOVE_SWIM:
            if (player->character == CHARACTER_DOG_JET && obj->segment.unk28 == 1.0f) {
                if (maxSpeed > 0.85f || obj->segment.unk20 > 0.85f) {
                    move = MOVE_SWIM_FORWARD;
                } else {
                    move = MOVE_SWIM_IDLE;
                }
            }
            break;
        case MOVE_CROUCH:
            if (gDogStandUp) {
                move = dogSelectGroundMove(player, &frame);
                frame = 0.0f;
            }
            break;
        case MOVE_SKID:
            if (player->skidTime == 0) {
                move = MOVE_STAND;
                frame = 0.0f;
            }
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 18:
            if (maxSpeed > DOG_RATE(0.1f, 0.12f)) {
                move = dogSelectGroundMove(player, &frame);
                frame = 0.25f;
            } else if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
                if (player->unk1FA) {
                    OBJ_ANIM(obj) = -1;
                    move = MOVE_IDLE;
                } else if (player->unk1F9) {
                    OBJ_ANIM(obj) = -1;
                    move = MOVE_IDLE;
                } else if (player->unk198) {
                    OBJ_ANIM(obj) = -1;
                    move = MOVE_IDLE;
                } else {
                    move = mathRnd(MOVE_IDLE, 13);
                }
                frame = 0.0f;
            }
            break;
        case MOVE_THROW:
            if (obj->segment.unk28 > 0.98f) {
                move = MOVE_STAND;
                frame = 0.25f;
            }
            break;
        case MOVE_SWIM_IDLE:
            if (maxSpeed > 0.85f || obj->segment.unk20 > 0.85f) {
                move = MOVE_SWIM_FORWARD;
            }
            break;
        case MOVE_SWIM_FORWARD:
            animSpeed *= maxSpeed;
            if (maxSpeed < 0.7f && obj->segment.unk20 < 0.7f) {
                move = MOVE_SWIM_IDLE;
            }
            break;
        case MOVE_STILL:
            if (!player->transformer && !player->sidekickPad) {
                move = dogSelectGroundMove(player, &frame);
                frame = 0.0f;
            }
            break;
        case MOVE_STRAFE_LEFT:
        case MOVE_STRAFE_RIGHT:
            if (strafeSpeed > -0.1f && strafeSpeed < 0.1f) {
                move = dogSelectGroundMove(player, &frame);
            }
            break;
        case MOVE_SWIM_THROW:
            if (obj->segment.unk28 > 0.98f) {
                move = MOVE_SWIM_IDLE;
                frame = 0.25f;
            }
            break;
    }
    objAnimDframe(obj, animSpeed, updateRate);
    charAnimSoundTick(obj, prevFrame, animSpeed);
    dogEmitFootstepDroplets(obj, player, prevFrame, animSpeed);
    dogSetAnimMove(obj, player, move, frame);
}

/* Moves the player. */
void dogUpdateMovement(Object *obj, DogPlayer *player, f32 updateRate) {
    f32 x;
    f32 z;
    f32 diff;
    s32 ticks;
    Vec3f velocity;
    f32 scale;
    f32 sin;
    f32 cos;
    s32 blocked;
    s16 yaw;
    Vec3s rotation;

    ticks = updateRate;
    if (player->state == STATE_AIM) {
        player->manualYaw -= 0x18E3;
    }
#ifdef VERSION_pal
    obj->segment.unk20 -= (1.0f - player->lift) * (controlchr_gravity * updateRate * 1.2f);
#else
    obj->segment.unk20 -= (1.0f - player->lift) * (controlchr_gravity * updateRate);
#endif
    player->fallSpeed = obj->segment.unk20;
    player->sideSpeed = 0.0f;
    obj->segment.trans.rotation.x = player->manualYaw;
    if (player->state == STATE_SWIM) {
        yaw = player->swimYaw;
    } else if (player->halfTurning) {
        yaw = player->halfTurnYaw;
    } else {
        yaw = player->manualYaw;
    }
    sin = Sinf(yaw);
    cos = Cosf(yaw);
    obj->segment.unk1C = player->speed * sin;
    obj->segment.unk24 = player->speed * cos;
    yaw = player->manualYaw;
    if (player->halfTurning) {
        yaw = player->halfTurnYaw;
    }
    obj->segment.unk1C += player->strafeSpeed * Cosf(yaw);
    obj->segment.unk24 -= player->strafeSpeed * Sinf(yaw);
    x = obj->segment.unk1C;
    z = obj->segment.unk24;
    if (player->pushTime) {
        x += player->pushX;
        z += player->pushZ;
    }
    if (disablejoy == 1) {
        x *= 0.65f;
        z *= 0.65f;
        if (player->speed < -0.5f || player->speed > 0.5f) {
            player->speed *= 0.65f;
        } else {
            player->speed = 0.0f;
        }
        if (player->sideSpeed < -0.5f || player->sideSpeed > 0.5f) {
            player->sideSpeed *= 0.65f;
        } else {
            player->sideSpeed = 0.0f;
        }
    }
    if (player->sidekickPad) {
        sidekickpadMovePlayer(obj, (ControlPlayer *) player, updateRate);
    }
    if (player->transformer) {
        transformerMovePlayer(obj, (ControlPlayer *) player, updateRate);
    }
    objMoveXYZ(obj, x * updateRate + player->groundMoveX, obj->segment.unk20 * updateRate,
               z * updateRate + player->groundMoveZ);
    scale = 1.0f / updateRate;
    x = (obj->segment.trans.x_position - player->prevPos.x) * scale;
    z = (obj->segment.trans.z_position - player->prevPos.z) * scale;
    blocked = controlGroundHits(obj, (ControlPlayer *) player, updateRate);
    obj->segment.unk1C = (obj->segment.trans.x_position - player->prevPos.x) * scale;
    obj->segment.unk20 = (obj->segment.trans.y_position - player->prevPos.y) * scale;
    obj->segment.unk24 = (obj->segment.trans.z_position - player->prevPos.z) * scale;
    if (player->squashed && obj->segment.unk20 > 0.0f) {
        obj->segment.unk20 = 0.0f;
    } else if (player->platform != NULL && player->pointsHit) {
        obj->segment.unk20 = 0.0f;
    }
    if (player->halfTurning) {
        yaw = player->halfTurnYaw;
    } else {
        yaw = player->manualYaw;
    }
    rotation.x = -yaw;
    rotation.y = -obj->segment.trans.rotation.y;
    rotation.z = -obj->segment.trans.rotation.z;
    velocity.x = x; velocity.y = 0.0f; velocity.z = z; mathOneFloatYPR(&rotation, &velocity);
    x = velocity.x;
    if (player->pushTime) {
        player->pushTime -= ticks;
        if (player->pushTime < 0) {
            player->pushTime = 0;
        }
    } else {
        diff = player->speed - velocity.z;
        if (diff > 0.5f) {
            player->speed -= diff - 0.5f;
        }
        if (diff < -0.5f) {
            player->speed -= diff + 0.5f;
        }
        diff = player->sideSpeed - x;
        if (diff > 0.5f) {
            player->sideSpeed -= diff - 0.5f;
        }
        if (diff < -0.5f) {
            player->sideSpeed -= diff + 0.5f;
        }
    }
    if (blocked) {
        if (player->speed < -DOG_RATE(2.0f, 2.4f)) {
            player->speed = -DOG_RATE(2.0f, 2.4f);
        }
        if (player->speed > DOG_RATE(2.0f, 2.4f)) {
            player->speed = DOG_RATE(2.0f, 2.4f);
        }
        if (player->sideSpeed < -DOG_RATE(2.0f, 2.4f)) {
            player->sideSpeed = -DOG_RATE(2.0f, 2.4f);
        }
        if (player->sideSpeed > DOG_RATE(2.0f, 2.4f)) {
            player->sideSpeed = DOG_RATE(2.0f, 2.4f);
        }
        player->blocked = TRUE;
    } else {
        player->blocked = FALSE;
    }
    if (player->state == STATE_AIM) {
        player->manualYaw += 0x18E3;
        obj->segment.trans.rotation.x += 0x18E3;
    }
}

/* Turns the head and the neck when the player is not aiming by hand. */
void dogUpdateAutoAimPose(Object *obj, DogPlayer *player, s32 updateRate) {
    s16 pitch;
    s16 yaw;
    s16 i;

    pitch = player->aimPitch - obj->segment.trans.rotation.y;
    if (pitch < -0x1800) {
        pitch = -0x1800;
    }
    if (pitch > 0x3000) {
        pitch = 0x3000;
    }
    yaw = player->aimYaw - obj->segment.trans.rotation.x;
    if (yaw < -0x1000) {
        yaw = -0x1000;
    }
    if (yaw > 0x1000) {
        yaw = 0x1000;
    }
    for (i = 0; i < updateRate; i++) {
        player->headPitch += (pitch - player->headPitch) >> 2;
        player->headYaw += (yaw - player->headYaw) >> 2;
    }
    if (player->lookTime > 0) {
        pitch = player->lookPitch;
        yaw = player->lookYaw;
        player->lookTime -= updateRate;
    } else {
        pitch = 0;
        yaw = 0;
    }
    if (pitch < -14563.553f) { pitch = -0x38E3; } if (pitch > 14563.553f) { pitch = 0x38E3; }
    if (yaw < -3640.8882f) { yaw = -0xE38; } if (yaw > 3640.8882f) { yaw = 0xE38; }
    for (i = 0; i < updateRate; i++) {
        player->neckPitch += (pitch - player->neckPitch) >> 4;
        player->neckYaw += (yaw - player->neckYaw) >> 4;
    }
    if (player->armedTime) {
        pitch = player->headPitch;
        if (player->recoilTime) {
            pitch += (player->recoil * mathSin(player->recoilTime << 12)) >> 8;
        }
        dogPoseNeckJoint(player->neckPitch, player->neckYaw);
        dogPoseAimJoint(player, -obj->segment.trans.rotation.z, pitch, player->headYaw);
    }
}

/* Swimming */
void dogUpdateSwimState(Object *obj, DogPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 roll;
    s32 index;
    f32 absSpeed;
    s16 prevYaw;
    f32 turnRate;
    f32 yawRate;
    f32 surfaceDepth;
    f32 liftScale;
    f32 accel;
    f32 *turnRates;
    f32 *yawRates;

    if (player->character == CHARACTER_DOG_JET) {
        surfaceDepth = 8.0f;
        liftScale = 0.1f;
        accel = DOG_RATE(0.03f, 0.0359f);
        turnRates = gDogJetSwimTurnRates;
        yawRates = gDogJetSwimYawRates;
        speed *= 1.4f;
    } else {
        player->unk540_16 = 0;
        surfaceDepth = 24.0f;
        liftScale = 0.037037037f;
        accel = DOG_RATE(0.0175f, 0.021f);
        turnRates = gDogSwimTurnRates;
        yawRates = gDogSwimYawRates;
    }
    if (!player->inWater || (player->waterDepth < surfaceDepth && ((player->surface->unk5 & player->pointsHit) ||
                                                                   obj->segment.unk20 > 5.0f))) {
        player->jumpDelay = 0;
        player->groundY = obj->segment.trans.y_position;
        player->state = STATE_JUMP;
        player->hoverState = 0;
        player->lift = 0.0f;
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, DOG_RATE(5.0f, 6.0f),
                       DOG_RATE(3.0f, 3.6f));
    dogUpdateStrafe(obj, player, updateRate);
    if (controlModeKeys->jump & controlDkeys) {
        player->jumpDelay = 0;
        player->groundY = obj->segment.trans.y_position;
        obj->segment.unk20 += DOG_RATE(12.0f, 13.251f);
        if (obj->segment.unk20 > DOG_RATE(12.0f, 13.251f)) {
            obj->segment.unk20 = DOG_RATE(12.0f, 13.251f);
        }
        if (player->character == CHARACTER_DOG_JET) {
            dogSetAnimMove(obj, player, MOVE_SWIM_JUMP, 0.0f);
        } else {
            dogSetAnimMove(obj, player, MOVE_JUMP, 0.0f);
        }
        charSpeak(obj, 0);
    } else {
        obj->segment.unk20 = Powerf(DOG_RATE(0.915f, 0.8989f), updateRate) * obj->segment.unk20;
    }
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    if (player->state == STATE_SWIM) {
        player->unk19E = 1;
        player->lift = player->waterDepth * liftScale;
        if (player->lift > 1.5f) {
            player->lift = 1.5f;
        }
    }
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    index = absSpeed;
    if (index > 6) {
        index = 6;
    }
    turnRate = turnRates[index] + (turnRates[index + 1] - turnRates[index]) * (absSpeed - index);
    prevYaw = player->manualYaw;
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(1.0f - turnRate, updateRate));
    player->speed = (1.0f - Powerf(1.0f - accel, updateRate)) * (speed - player->speed) + player->speed;
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    index = absSpeed;
    if (index > 6) {
        index = 6;
    }
    yawRate = (absSpeed - index) * (yawRates[index + 1] - yawRates[index]) + yawRates[index];
    player->swimYaw = dAngle(player->swimYaw, player->manualYaw, 1.0f - Powerf(1.0f - yawRate, updateRate));
#ifdef VERSION_jpn
    index = mathDiffAngle(prevYaw, player->manualYaw);
#elif defined(VERSION_pal)
    prevYaw = mathDiffAngle(prevYaw, player->manualYaw);
#else
    prevYaw = player->manualYaw - prevYaw;
#endif
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
#ifdef VERSION_jpn
    roll = index * 1.5f * absSpeed;
#else
    roll = prevYaw * 1.5f * absSpeed;
#endif
    if (roll < -0x1000) {
        roll = -0x1000;
    }
    if (roll > 0x1000) {
        roll = 0x1000;
    }
    player->swimRoll = dAngle(player->swimRoll, roll, 1.0f - Powerf(DOG_RATE(0.925f, 0.9107f), updateRate));
    ADD_JOINT(JOINT_Z(0), player->swimRoll);
}

/* Dying */
void dogUpdateDeadState(Object *obj, DogPlayer *player, f32 speed, f32 yaw, f32 updateRate) {
    f32 damping;
    Vec3f *point;
    Object *bubble;
    WaterbubbleEntry entry;
    s32 index;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    s32 ticks;

    if (numberOfPlayers == 1) {
        mainPauseDisable(10);
    }
    obj->unk4C->unk6 = 0;
    ticks = updateRate;
    damping = Powerf(0.85f, updateRate);
    player->speed *= damping;
    if (player->speed > -0.1f && player->speed < 0.1f) {
        player->speed = 0.0f;
    }
    player->strafeSpeed *= damping;
    if (player->strafeSpeed > -0.1f && player->strafeSpeed < 0.1f) {
        player->strafeSpeed = 0.0f;
    }
    player->unk540_16 = 0;
    if (!player->inWater) {
        player->lift *= damping;
    } else {
        player->lift = 0.875f;
        obj->segment.unk20 *= Powerf(DOG_RATE(0.8f, 0.7651f), updateRate);
        if (player->drownTime < DOG_RATE(240, 200)) {
            player->drownTime++;
        }
        if (player->bubbleTime <= ticks) {
            modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
            model = modInst->objModel;
            index = mathRnd(0, model->unk2F - 1);
            point = &modInst->unk70[index];
            if (point->y < player->waterY) {
                entry.common.objectID = 0xBA;
                entry.common.size = sizeof(WaterbubbleEntry);
                entry.common.flags = 0;
                entry.common.x = point->x;
                entry.common.y = point->y;
                entry.common.z = point->z;
                entry.angle = mathRnd(-0x8000, 0x7FFF);
                entry.speed = mathRnd(0, 35) * 0.01f;
                entry.surfaceY = player->waterY;
                bubble = objSetupObject(&entry.common, 1);
                if (bubble != NULL) {
                    bubble->segment.unk3C = 0;
                }
            }
            player->bubbleTime = player->drownTime >> 2;
        } else {
            player->bubbleTime -= ticks;
        }
    }
    player->fade = 0;
    if (obj->segment.unk28 == 1.0f) {
        controlFrozen(obj, (ControlPlayer *) player);
    }
}
