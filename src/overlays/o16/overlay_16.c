// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlPlatform rl_controlPlatform
#define controlAttitude rl_controlAttitude
#define controlSquashCheckPrior rl_controlSquashCheckPrior
#define multiPlayerGame rl_multiPlayerGame
#define arithmeticSums rl_arithmeticSums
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
#define controlHangOK rl_controlHangOK
#define controlGrabOK rl_controlGrabOK
#define invincibilityShieldTransform rl_invincibilityShieldTransform
#define deformedchars rl_deformedchars
#define levelGetLevel rl_levelGetLevel
#define amSndPlay rl_amSndPlay
#define amSndStop rl_amSndStop
#define modGenAnimMatrices rl_modGenAnimMatrices
#define objMakeGunMtx rl_objMakeGunMtx
#define lightObject rl_lightObject
#define objAnimTextures rl_objAnimTextures
#define controlUpdateWeapon rl_controlUpdateWeapon
#define controlThrowWeapon rl_controlThrowWeapon
#define objAnimSetMove rl_objAnimSetMove
#define controlFireDummyShot rl_controlFireDummyShot
#define controlUpdateJetFlames rl_controlUpdateJetFlames
#define wakeUpdateRipple rl_wakeUpdateRipple
#define partUpdateTriggers rl_partUpdateTriggers
#define controlSetRumble rl_controlSetRumble
#define amSndSetVol rl_amSndSetVol
#define objSetupObject rl_objSetupObject
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define dropletAdd rl_dropletAdd
#define mathSin rl_mathSin
#define hitPlayerKilledPlayer rl_hitPlayerKilledPlayer
#define charSpeak rl_charSpeak
#define fxNightVisionSkip rl_fxNightVisionSkip
#define frontFlashScreen rl_frontFlashScreen
#define lobbycamInuse rl_lobbycamInuse
#define staticcamInuse rl_staticcamInuse
#define controlWalkingBack rl_controlWalkingBack
#define controlHalfTurn rl_controlHalfTurn
#define frontGetTargetControl rl_frontGetTargetControl
#define Powerf rl_Powerf
#define dAngle rl_dAngle
#define controlCeiling rl_controlCeiling
#define controlGetManualAim rl_controlGetManualAim
#define camSetZoom rl_camSetZoom
#define mathDiffAngle rl_mathDiffAngle
#define controlMakeV rl_controlMakeV
#define controlPlayerGunWeight rl_controlPlayerGunWeight
#define controlSetTransition rl_controlSetTransition
#define objAnimDframe rl_objAnimDframe
#define charAnimSoundTick rl_charAnimSoundTick
#define controlchr_gravity rl_controlchr_gravity
#define sidekickpadMovePlayer rl_sidekickpadMovePlayer
#define transformerMovePlayer rl_transformerMovePlayer
#define objMoveXYZ rl_objMoveXYZ
#define controlGroundHits rl_controlGroundHits
#define numberOfPlayers rl_numberOfPlayers
#define mainPauseDisable rl_mainPauseDisable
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

/* BoyPlayer::state */
#define STATE_WALK 0
#define STATE_CROUCH 1
#define STATE_CRAWL 2
#define STATE_JUMP 3
#define STATE_SWIM 4
#define STATE_AIM 5
#define STATE_LEDGE_MOVE 6 // Moving to the edge
#define STATE_CLIMB 7
#define STATE_HANG 8
#define STATE_DEAD 10
#define STATE_AIM_MOVE 11
#define STATE_GRAB 12

#define CHARACTER_BOY 1
#define CHARACTER_BOY_JET 5 // With the jets

/* Entries of gBoyMoves. */
#define MOVE_WALK 0
#define MOVE_JOG 1
#define MOVE_RUN 2
#define MOVE_WALK_BACK 3
#define MOVE_CRAWL 4
#define MOVE_CHARGE_JUMP 5
#define MOVE_JUMP 6
#define MOVE_JUMP_BACK 7
#define MOVE_STAND_UP 8
#define MOVE_STRAFE_LEFT 9
#define MOVE_STRAFE_RIGHT 10
#define MOVE_ROLL_RIGHT 11
#define MOVE_CRAWL_ROLL_RIGHT 12
#define MOVE_CROUCH 13
#define MOVE_CROUCH_IDLE 14
#define MOVE_SKID 15
#define MOVE_IDLE 16
#define MOVE_IDLE_STILL 18
#define MOVE_THROW 21
#define MOVE_CRAWL_IDLE 22
#define MOVE_DIE 23
#define MOVE_FALL 24
#define MOVE_LAND 25
#define MOVE_SWIM_FORWARD 37
#define MOVE_SWIM_IDLE 38
#define MOVE_STILL 39
#define MOVE_HANG 40
#define MOVE_CLIMB 41
#define MOVE_GRAB 42
#define MOVE_DUMMY_SHOT 43
#define MOVE_THROW_2 46
#define MOVE_ROLL_LEFT 49
#define MOVE_CRAWL_ROLL_LEFT 50
#define MOVE_FLY 51

/* BoyPlayer::roll */
#define ROLL_NONE 0
#define ROLL_LEFT 1
#define ROLL_RIGHT 2
#define ROLL_CRAWL_LEFT 3
#define ROLL_CRAWL_RIGHT 4

/* Standing still. Not in the script, armed or posing, one of the four idle moves is chosen at random. */
#define LIMIT(value, min, max) \
    if (value < min) {         \
        value = min;           \
    }                          \
    if (value > max) {         \
        value = max;           \
    }

#define PICK_IDLE_MOVE(move)                              \
    if (player->unk1FA) {                                 \
        move = MOVE_IDLE;                                 \
    } else if (player->unk1F9 || player->armedTime) {     \
        move = MOVE_IDLE_STILL;                           \
    } else if (player->unk198) {                          \
        move = MOVE_IDLE_STILL;                           \
    } else {                                              \
        move = mathRnd(MOVE_IDLE, 19);                    \
    }

/* The list of joint rotations holds pairs of a key and an angle. */
#define JOINT_X(joint) ((joint) * 6)
#define JOINT_Y(joint) ((joint) * 6 + 2)
#define JOINT_Z(joint) ((joint) * 6 + 4)
#define JOINT_LIST_END 0x1000
#define JOINT_SCALE 0x4000
#define ADD_JOINT(key, value)   \
    {                           \
        *gBoyJointList = key;   \
        gBoyJointList++;        \
        *gBoyJointList = value; \
        gBoyJointList++;        \
    }

#define TEXTURE_STATE_INDEX 0xFF
#define TEXTURE_STATE_BLINK 0x20000

/* Point of the player tested against the track. Same layout as ControlPoint in charControl.c. */
typedef struct BoyPoint {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
    /* 0x11 */ u8 rotates;
} BoyPoint;

/* Same layout as ControlSurface in charControl.c. Size: 0x14 bytes. */
typedef struct BoySurface {
    /* 0x00 */ BoyPoint **points;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5; // Points that count as standing on the ground
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ s32 time;
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 radius;
} BoySurface;

/* Animations for one move. */
typedef struct BoyMove {
    /* 0x00 */ u8 anim;
    /* 0x01 */ u8 armedAnim;
    /* 0x02 */ u8 heavyAnim;
    /* 0x03 */ u8 surface; // Entry of gBoySurfaces
    /* 0x04 */ u8 armedSurface;
} BoyMove;

/* Same layout as LedgeDef in charControl.c. */
typedef struct BoyLedge {
    /* 0x00 */ f32 maxSpeed;
    /* 0x04 */ f32 maxSideSpeed;
    /* 0x08 */ f32 distance;
    /* 0x0C */ f32 endDistance;
    /* 0x10 */ f32 height;
    /* 0x14 */ s32 turnTime;
    /* 0x18 */ s32 moveTime;
} BoyLedge;

/* Same layout as MoodEvent in charControl.c. Size: 0x20 bytes. */
typedef struct BoyMoodEvent {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} BoyMoodEvent;

/* Follows the mood events here and in charControl.c. Size: 0x10 bytes. */
typedef struct BoyUnkParams {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} BoyUnkParams;

/* The boy controls' view of ControlPlayer, which pads some of these fields. */
typedef struct BoyPlayer {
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
    /* 0x14C */ u8 pad14C[0x16C - 0x14C];
    /* 0x16C */ Object *ledgeObj; // NULL when the ledge belongs to the track
    /* 0x170 */ f32 ledgeStepX;
    /* 0x174 */ f32 ledgeStepZ;
    /* 0x178 */ f32 ledgeY;
    /* 0x17C */ s16 ledgeTurn;
    /* 0x17E */ u8 pad17E[0x184 - 0x17E];
    /* 0x184 */ s8 ledgeHeld;
    /* 0x185 */ s8 airTime;
    /* 0x186 */ s8 unk186;
    /* 0x187 */ u8 pad187;
    /* 0x188 */ u8 unk188;
    /* 0x189 */ s8 unk189; // Changes the speed, the jumps and the moves allowed in multiplayer
    /* 0x18A */ u8 drownTime;
    /* 0x18B */ s8 bubbleTime;
    /* 0x18C */ u8 pad18C;
    /* 0x18D */ u8 mudTime;
    /* 0x18E */ u8 pad18E[0x190 - 0x18E];
    /* 0x190 */ u8 fallDamage;
    /* 0x191 */ u8 pad191[0x194 - 0x191];
    /* 0x194 */ u8 gravityDisabled;
    /* 0x195 */ u8 pad195[0x198 - 0x195];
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
    /* 0x360 */ BoySurface *surface;
    /* 0x364 */ u8 pad364[0x484 - 0x364];
    /* 0x484 */ Vec3f points[8];
    /* 0x4E4 */ u8 pad4E4[0x510 - 0x4E4];
    /* 0x510 */ Object *platform; // Object the player stands on
    /* 0x514 */ u8 pad514[0x520 - 0x514];
    /* 0x520 */ s32 surfaceFlags; // Batch flags under any point
    /* 0x524 */ u8 pad524[0x532 - 0x524];
    /* 0x532 */ u8 pointsHit; // One bit per point
    /* 0x533 */ u8 headHit;
    /* 0x534 */ u8 squashed;
    /* 0x535 */ u8 pad535;
    /* 0x536 */ s16 damageTaken;
    /* 0x538 */ s8 unk538; // Time until the next shot
    /* 0x539 */ u8 pad539[0x53C - 0x539];
    /* 0x53C */ u8 unk53C;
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
    /* 0x578 */ s8 ledgeMoveTime;
    /* 0x579 */ s8 ledgeTurnTime;
    /* 0x57A */ s8 jumpDelay;
    /* 0x57B */ u8 jumpPower;
    /* 0x57C */ f32 groundY;
    /* 0x580 */ s32 hipYaw;
    /* 0x584 */ s8 roll;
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
    /* 0x5CA */ s16 submergedTime;
    /* 0x5CC */ Object *unk5CC;
    /* 0x5D0 */ u8 pad5D0[0x5D8 - 0x5D0];
    /* 0x5D8 */ SoundHandle engineSound;
    /* 0x5DC */ SoundHandle landSound;
    /* 0x5E0 */ u8 pad5E0[0x5EC - 0x5E0];
    /* 0x5EC */ u8 engineStopping;
    /* 0x5ED */ u8 engineVolume;
    /* 0x5EE */ u8 unk5EE;
} BoyPlayer;

/* Same layout as ControlModeKeys in charControl.c. */
typedef struct BoyModeKeys {
    /* 0x00 */ s32 fire;
    /* 0x04 */ s32 nextWeapon;
    /* 0x08 */ s32 previousWeapon;
    /* 0x0C */ s32 jump;
    /* 0x10 */ s32 crouch;
    /* 0x14 */ s32 strafeLeft;
    /* 0x18 */ s32 strafeRight;
    /* 0x1C */ s32 zoomIn;
    /* 0x20 */ s32 zoomOut;
} BoyModeKeys;

/* Entry of weaponTable. Same layout as WeaponDef in charControl.c. Size: 0x30 bytes. */
typedef struct BoyWeaponDef {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 range;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 yawAngle;
    /* 0x18 */ f32 pitchAngle;
    /* 0x1C */ f32 lockYawAngle;
    /* 0x20 */ f32 lockPitchAngle;
    /* 0x24 */ u8 pad24[0x30 - 0x24];
} BoyWeaponDef;

/* Same layout as HitSphere in hit.c. Size: 0x34 bytes. */
typedef struct BoyHitSphere {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
    /* 0x0C */ u8 padC[0x34 - 0xC];
} BoyHitSphere;

/* Same layout as ObjectShadow in objects.c. */
typedef struct BoyShadow {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ u8 unkE;
} BoyShadow;

/* Same layout as Wake and WakeRipple in fx.c. */
typedef struct BoyWake {
    /* 0x00 */ u8 flags;
} BoyWake;

typedef struct BoyRipple {
    /* 0x00 */ u8 pad0[0x75];
    /* 0x75 */ u8 visible;
    /* 0x76 */ u8 pad76[0x80 - 0x76];
    /* 0x80 */ f32 height;
    /* 0x84 */ BoyWake *wake;
} BoyRipple;

typedef struct BoyLevel {
    /* 0x00 */ u8 pad0[0xE2];
    /* 0xE2 */ u8 groundType;
} BoyLevel;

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
#define OBJ_SHADOW(obj) (*(BoyShadow **) &(obj)->pad4C[0])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])
#define OBJ_RIPPLE(obj) (*(BoyRipple **) &(obj)->pad4C[8])
#define OBJ_BLINK_MODE(obj) ((obj)->pad8C[0x13])

extern u8 invulnerabilityCheat;
extern u8 allweaponsCheat;
extern BoyModeKeys *controlModeKeys;
extern BoyWeaponDef weaponTable[];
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

extern s32 arithmeticSums[]; // Response of the CIC
extern u8 deformedchars;

void controlAttitude(Object *obj, ControlPlayer *player, f32 updateRate);
void controlHangOK(Object *obj, ControlPlayer *player, f32 speed, f32 yaw, f32 updateRate, BoyLedge *def);
void controlGrabOK(Object *obj, ControlPlayer *player, f32 speed, s16 yaw, f32 updateRate, BoyLedge *def);
void controlFireDummyShot(Object *obj, ControlPlayer *player);
s32 controlCeiling(f32 x, f32 y, f32 z, f32 height, f32 radius);
f32 controlMakeV(f32 from, f32 to, f32 *table, f32 time);
void controlSetTransition(Object *obj, ControlPlayer *player, BoySurface *surfaces, u8 index);

void boyUpdateWalkState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateCrouchState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateCrawlState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateJumpState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateCrouchAimState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateAimMoveState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateSwimState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateHangState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void boyUpdateLedgeGrabState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate);
// Also called through the import table.
extern s32 rl_boyCanFire(Object *obj, BoyPlayer *player);
void boySplashIntoWater(Object *obj, BoyPlayer *player, s32 updateRate);
void boyEmitWaterDroplets(Object *obj, BoyPlayer *player, f32 prevFrame, f32 speed);
void boyUpdateHitReactions(Object *obj, BoyPlayer *player, s32 updateRate);
void boyPoseAimJoints(s16 pitch, s16 yaw, s16 headPitch, s16 headYaw);
void boyUpdateHipYaw(Object *obj, BoyPlayer *player, s32 updateRate);
#if defined(VERSION_pal) || defined(VERSION_jpn)
void boyUpdateStrafeAndRoll(Object *obj, BoyPlayer *player, s32 mode, f32 forwardSpeed, f32 updateRate);
#else
void boyUpdateStrafeAndRoll(Object *obj, BoyPlayer *player, s32 mode, f32 updateRate);
#endif
s32 boySelectGroundMove(BoyPlayer *player);
void boySetAnimMove(Object *obj, BoyPlayer *player, s32 move, f32 frame);
void boyUpdateAnimation(Object *obj, BoyPlayer *player, f32 speed, f32 updateRate);
void boyUpdateMovement(Object *obj, BoyPlayer *player, f32 updateRate);
void boyUpdateAutoAimPose(Object *obj, BoyPlayer *player, s32 updateRate);
void boyUpdateDeadState(Object *obj, BoyPlayer *player, f32 speed, f32 yaw, f32 updateRate);
void boyUpdateLedgeReachState(Object *obj, BoyPlayer *player, f32 updateRate);
void boyUpdateClimbState(Object *obj, BoyPlayer *player, f32 updateRate);

BoyPoint gBoyPoints[18] = {
    { { 0.0f, 15.0f, 0.0f }, 15.0f, 2, TRUE },
    { { 0.0f, 30.0f, 0.0f }, 15.0f, 8, TRUE },
    { { 0.0f, 45.0f, 0.0f }, 15.0f, 8, TRUE },
    { { 0.0f, 61.0f, 0.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 34.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 34.0f, -32.0f }, 8.0f, 8, TRUE },
    { { 35.0f, 30.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 15.0f, 15.0f }, 15.0f, 2, TRUE },
    { { 0.0f, 15.0f, -15.0f }, 15.0f, 2, TRUE },
    { { 0.0f, 15.0f, 0.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 15.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 26.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 26.0f, -32.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 15.0f, 11.0f }, 15.0f, 2, TRUE },
    { { 0.0f, 30.0f, 11.0f }, 15.0f, 8, TRUE },
    { { 0.0f, 45.0f, 11.0f }, 15.0f, 8, TRUE },
    { { 0.0f, 61.0f, -7.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 34.0f, 11.0f }, 8.0f, 8, TRUE },
};

BoyPoint *gBoyPointLists[7][5] = {
    { &gBoyPoints[0], &gBoyPoints[1], &gBoyPoints[2], &gBoyPoints[3], &gBoyPoints[4] },
    { &gBoyPoints[0], &gBoyPoints[7], &gBoyPoints[8], &gBoyPoints[9], &gBoyPoints[10] },
    { &gBoyPoints[0], &gBoyPoints[1], &gBoyPoints[1], &gBoyPoints[9], &gBoyPoints[11] },
    { &gBoyPoints[0], &gBoyPoints[1], &gBoyPoints[2], &gBoyPoints[3], &gBoyPoints[5] },
    { &gBoyPoints[0], &gBoyPoints[1], &gBoyPoints[1], &gBoyPoints[9], &gBoyPoints[12] },
    { &gBoyPoints[13], &gBoyPoints[14], &gBoyPoints[15], &gBoyPoints[16], &gBoyPoints[17] },
    { &gBoyPoints[0], &gBoyPoints[1], &gBoyPoints[2], &gBoyPoints[3], &gBoyPoints[6] },
};

BoySurface gBoySurfaces[7] = {
    { gBoyPointLists[0], 24, 1, 8, 22, 5, 60.0f, 15.0f },
    { gBoyPointLists[1], 24, 7, 8, 16, 5, 30.0f, 60.0f },
    { gBoyPointLists[2], 28, 1, 8, 22, 5, 45.0f, 60.0f },
    { gBoyPointLists[3], 8, 1, 8, 22, 5, 60.0f, 45.0f },
    { gBoyPointLists[4], 12, 1, 8, 22, 5, 45.0f, 45.0f },
    { gBoyPointLists[5], 16, 1, 8, 22, 1, 60.0f, 26.0f },
    { gBoyPointLists[6], 8, 1, 8, 22, 5, 60.0f, 45.0f },
};

BoyMove gBoyMoves[52] = {
    { 0, 28, 36, 0, 3 }, { 1, 29, 35, 0, 3 }, { 2, 30, 34, 0, 3 }, { 3, 26, 3, 0, 3 }, { 44, 44, 4, 1, 1 },
    { 5, 5, 5, 0, 0 }, { 6, 6, 6, 0, 0 }, { 7, 7, 7, 0, 0 }, { 8, 8, 8, 0, 3 }, { 9, 31, 47, 0, 3 },
    { 10, 32, 48, 0, 3 }, { 11, 11, 11, 2, 4 }, { 12, 12, 12, 1, 1 }, { 13, 13, 13, 2, 4 }, { 14, 33, 14, 2, 4 },
    { 15, 15, 15, 0, 3 }, { 16, 27, 45, 0, 3 }, { 17, 27, 20, 0, 3 }, { 18, 27, 18, 0, 3 }, { 16, 27, 19, 0, 3 },
    { 17, 27, 20, 0, 3 }, { 21, 21, 21, 6, 6 }, { 22, 22, 22, 1, 4 }, { 23, 23, 23, 1, 1 }, { 24, 24, 24, 0, 0 },
    { 25, 25, 25, 0, 0 }, { 3, 26, 3, 0, 3 }, { 16, 27, 16, 0, 3 }, { 0, 28, 36, 0, 3 }, { 1, 29, 35, 0, 3 },
    { 2, 30, 34, 0, 3 }, { 9, 31, 47, 0, 3 }, { 10, 32, 48, 0, 3 }, { 14, 33, 14, 2, 4 }, { 2, 30, 34, 0, 3 },
    { 1, 29, 35, 0, 3 }, { 0, 28, 36, 0, 3 }, { 37, 37, 37, 0, 3 }, { 38, 38, 38, 0, 3 }, { 39, 39, 39, 0, 3 },
    { 40, 40, 40, 5, 5 }, { 41, 41, 41, 5, 5 }, { 42, 42, 42, 5, 5 }, { 43, 43, 43, 0, 0 }, { 44, 44, 4, 1, 1 },
    { 16, 27, 45, 0, 3 }, { 46, 46, 46, 3, 3 }, { 9, 31, 47, 0, 3 }, { 10, 32, 48, 0, 3 }, { 49, 49, 49, 2, 4 },
    { 50, 50, 50, 1, 1 }, { 51, 51, 51, 0, 3 },
};

/* One for each animation. */
#ifdef VERSION_pal
#define TIMING(ntsc, pal) pal
#else
#define TIMING(ntsc, pal) ntsc
#endif

f32 gBoyAnimSpeeds[52] = {
#ifdef VERSION_pal
    0.015f, 0.009f, 0.0075f, 0.014f, 0.0175f, 0.012f, 0.024f, 0.021f, 0.04f, 0.0115f, 0.0115f, 0.021f, 0.0336f,
    0.024f, 0.006f, 0.03f, 0.006f, 0.006f, 0.006f, 0.006f, 0.006f, 0.0204f, 0.006f, 0.012f, 0.012f, 0.04f, 0.014f,
    0.005f, 0.015f, 0.01f, 0.0075f, 0.0115f, 0.0115f, 0.06f, 0.0075f, 0.01f, 0.015f, 0.006f, 0.0048f, 0.012f, 0.0168f,
    0.03f, 0.024f, 0.0036f, 0.0175f, 0.006f, 0.0204f, 0.0115f, 0.0115f, 0.021f, 0.0336f, 0.012f,
#else
    0.015f, 0.009f, 0.0075f, 0.014f, 0.0175f, 0.01f, 0.02f, 0.0175f, 0.0334f, 0.0115f, 0.0115f, 0.0175f, 0.028f,
    0.02f, 0.005f, 0.025f, 0.005f, 0.005f, 0.005f, 0.005f, 0.005f, 0.017f, 0.005f, 0.01f, 0.01f, 0.0334f, 0.014f,
    0.005f, 0.015f, 0.01f, 0.0075f, 0.0115f, 0.0115f, 0.06f, 0.0075f, 0.01f, 0.015f, 0.006f, 0.004f, 0.01f, 0.014f,
    0.025f, 0.02f, 0.003f, 0.0175f, 0.005f, 0.017f, 0.0115f, 0.0115f, 0.0175f, 0.028f, 0.01f,
#endif
};

BoyLedge gBoyLedge = { TIMING(1.75f, 2.1f), TIMING(2.5f, 3.0f), 4.0f, 20.0f, 58.0f, 5, 5 };

/* Object::unk84 flags for each ground type. */
s32 gBoySkidTriggers[3] = { 2, 4, 2 };
s32 gBoyLandTriggers[3] = { 8, 16, 64 };

BoyMoodEvent gBoyMoodEvents[13] = {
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

BoyUnkParams D_overlay_16_00007C18[19] = {
    { 0.004f, 0.8f, 0, 0 }, { 0.007f, 0.85f, 0, 0 }, { 0.01f, 0.85f, 0, 0 },  { 0.004f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.004f, 0.5f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.84f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
};

s32 D_overlay_16_00007D48 = 1;

s32 gBoyRumbleTime;
s32 gBoyRumbleStrength;
s16 *gBoyJointList;
s16 gBoyThrowTime; // BoyPlayer::throwTime at the start of the update
s16 gBoyDummyShot;
s32 gBoyMoveChanges;
f32 gBoySpeedScale;

void boyControl(Object *obj, s32 updateRate) {
    s32 swimming;
    s32 thrown;
    f32 speed;
    f32 height;
    f32 scaleY;
    Vec3f up;
    s16 yaw;
    Vec3s rotation;
    s32 waterFlags;
    BoyWake *wake;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    MultiCharacter *character;
    BoyPlayer *player;
    BoyWeaponDef *def;
    s32 weapon;
    s32 i;
    Game *game;
    s32 pad44; // Unused

    gBoyMoveChanges = 0;
    player = (BoyPlayer *) obj->racer;
    obj->unk84 = 0;
    gBoyJointList = player->jointList;
    gBoyDummyShot = FALSE;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    if (player->state != STATE_JUMP) {
        player->landState = STATE_WALK;
    }
    player->unk19E = 0;
    player->unk11E = 0;
    player->lean = 0;
    gBoyRumbleTime = 0;
    gBoyRumbleStrength = 0;
    if (player->state == STATE_LEDGE_MOVE || player->state == STATE_HANG || player->state == STATE_CLIMB ||
        player->state == STATE_GRAB) {
        player->platform = player->ledgeObj;
    } else {
        player->ledgeObj = NULL;
    }
    controlPlatform(obj, (ControlPlayer *) player, updateRate);
    controlAttitude(obj, (ControlPlayer *) player, updateRate);
    controlSquashCheckPrior(obj, (ControlPlayer *) player, updateRate);
    gBoySpeedScale = TIMING(0.0625f, 0.075f);
    if (multiPlayerGame) {
        if (player->unk189 == 2 || player->unk189 == 7) {
            gBoySpeedScale = TIMING(0.075f, 0.09f);
        } else if (player->unk189 >= 4) {
            gBoySpeedScale = TIMING(0.05f, 0.06f);
        }
    }
#ifdef ANTI_TAMPER
    if (*(u16 *) ((s32) arithmeticSums + 4) != 0xDB4F) {
        gBoySpeedScale = 1.0f / 60.0f;
    }
#endif
    gBoyThrowTime = player->throwTime;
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
    if (player->sidekickPad || player->transformer) {
        controlDisableJoypad(1);
        if (OBJ_ANIM(obj) != MOVE_STILL) {
            boySetAnimMove(obj, player, MOVE_STILL, 0.0f);
        }
    }
#if defined(VERSION_pal) || defined(VERSION_jpn)
    if (player->unk1F9 >= 3) {
        player->unk1F9 = 0;
    }
#endif
    if (player->unk1FA >= 2) {
        player->unk1FA = 0;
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
    if (obj->segment.unk1C < -50.0f) {
        obj->segment.unk1C = -50.0f;
    }
    if (obj->segment.unk1C > 50.0f) {
        obj->segment.unk1C = 50.0f;
    }
    if (obj->segment.unk20 < -50.0f) {
        obj->segment.unk20 = -50.0f;
    }
    if (obj->segment.unk20 > 50.0f) {
        obj->segment.unk20 = 50.0f;
    }
    if (obj->segment.unk24 < -50.0f) {
        obj->segment.unk24 = -50.0f;
    }
    if (obj->segment.unk24 > 50.0f) {
        obj->segment.unk24 = 50.0f;
    }
    if (player->speed < -50.0f) {
        player->speed = -50.0f;
    }
    if (player->speed > 50.0f) {
        player->speed = 50.0f;
    }
    if (player->sideSpeed < -50.0f) {
        player->sideSpeed = -50.0f;
    }
    if (player->sideSpeed > 50.0f) {
        player->sideSpeed = 50.0f;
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
    speed *= gBoySpeedScale;
    if (speed != 0.0f) {
        yaw = Arctanf(controlXjoy, -controlYjoy) - controlcam->trans.rotation.x;
    } else {
        yaw = player->manualYaw;
    }
    if ((player->state == STATE_WALK || player->state == STATE_AIM || player->state == STATE_AIM_MOVE) &&
        !(player->surface->unk5 & player->pointsHit) && !player->sidekickPad && !player->transformer) {
        player->airTime += updateRate;
        if (player->airTime >= TIMING(16, 14)) {
            player->groundY = obj->segment.trans.y_position;
            boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->landState = player->state;
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    } else if ((player->state == STATE_CRAWL || player->state == STATE_CROUCH) &&
               !(player->surface->unk5 & player->pointsHit) && !(player->surface->unk6 & player->pointsHit) &&
               !(player->surface->unk7 & player->pointsHit)) {
        player->airTime += updateRate;
        if (player->airTime >= TIMING(16, 14)) {
            player->groundY = obj->segment.trans.y_position;
            boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->landState = player->state;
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
        if (player->armedTime) {
            player->unk1F8 -= updateRate;
            if (player->unk1F8 < 0) {
                player->unk1F8 = 0;
            }
        }
        player->armedTime = 1;
    }
    if (player->state != STATE_DEAD) {
#if defined(VERSION_pal) || defined(VERSION_jpn)
        if (player->zoom > 2.25f) {
            controlFadePlayer((ControlPlayer *) player, character, updateRate);
        } else {
            controlFadePlayer((ControlPlayer *) player, NULL, updateRate);
        }
#else
        controlFadePlayer((ControlPlayer *) player, NULL, updateRate);
#endif
    }
    swimming = FALSE;
    waterFlags =
        trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &player->waterY, 0x8000A000);
    if ((waterFlags & 0x80000000) && obj->segment.trans.y_position < player->waterY) {
        player->unk5EE = 1;
    }
    if ((waterFlags & 0x2000) && obj->segment.trans.y_position < player->waterY) {
        player->inWater = TRUE;
        player->mudTime = 0;
        player->waterDepth = player->waterY - obj->segment.trans.y_position;
        if (player->prevInWater != TRUE && player->fallSpeed < 0.0f) {
            boySplashIntoWater(obj, player, updateRate);
        }
        if (player->waterDepth > 48.5f) {
            swimming = TRUE;
        }
    } else if ((waterFlags & 0x8000) && obj->segment.trans.y_position < player->waterY &&
               player->waterY < obj->segment.trans.y_position + 50.0f) {
        player->inWater = FALSE;
        player->mudTime += updateRate;
        if (player->mudTime > 0x80) {
            player->mudTime = 0x80;
        }
        player->waterDepth = player->waterY - obj->segment.trans.y_position;
    } else {
        player->inWater = FALSE;
        player->waterDepth = 0.0f;
        if (player->mudTime > updateRate) {
            player->mudTime -= updateRate;
        } else {
            player->mudTime = 0;
        }
    }
    if ((player->state < STATE_SWIM || player->state == STATE_AIM_MOVE || player->state == STATE_AIM) && swimming) {
        player->state = STATE_SWIM;
        player->swimPitch = 0;
        player->swimRoll = 0;
        player->swimYaw = player->manualYaw;
        player->unk540_31 = FALSE;
        player->unk53D = 0;
        player->unk538 = 0;
        if (player->speed < -0.85f || player->speed > 0.85f || obj->segment.unk20 > 0.85f) {
            boySetAnimMove(obj, player, MOVE_SWIM_FORWARD, 0.0f);
        } else {
            boySetAnimMove(obj, player, MOVE_SWIM_IDLE, 0.0f);
        }
    }
    if (obj->unk4C->unk6 < 0x100 && player->state != STATE_DEAD) {
        if (invulnerabilityCheat) {
            obj->unk4C->unk6 = 0x2200;
        } else {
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
            player->gravityDisabled = FALSE;
            controlMakeGravity((ControlPlayer *) player);
            boySetAnimMove(obj, player, MOVE_DIE, 0.0f);
        }
    }
    if (player->state != STATE_WALK && player->state != STATE_CRAWL) {
        player->halfTurning = FALSE;
        if (player->state != STATE_CROUCH) {
            player->skidTime = 0;
        }
    }
    switch (player->state) {
        case STATE_WALK:
            boyUpdateWalkState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CROUCH:
            boyUpdateCrouchState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CRAWL:
            boyUpdateCrawlState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_JUMP:
            boyUpdateJumpState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM:
            boyUpdateCrouchAimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_LEDGE_MOVE:
            boyUpdateLedgeReachState(obj, player, updateRate);
            break;
        case STATE_HANG:
            boyUpdateHangState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CLIMB:
            boyUpdateClimbState(obj, player, updateRate);
            break;
        case STATE_SWIM:
            boyUpdateSwimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_DEAD:
            boyUpdateDeadState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM_MOVE:
            boyUpdateAimMoveState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_GRAB:
            boyUpdateLedgeGrabState(obj, player, speed, yaw, updateRate);
            break;
    }
    if (player->state != STATE_JUMP && player->jetFlames) {
        if (player->state != STATE_DEAD && player->state != STATE_SWIM) {
            player->lift = 0.0f;
        }
        player->jetFlames = 0;
    }
    if (player->state == STATE_SWIM) {
        player->unk53C = 1;
    } else if (player->state != STATE_JUMP) {
        player->unk53C = 0;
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
    boyUpdateAnimation(obj, player, speed, updateRate);
    boyUpdateMovement(obj, player, updateRate);
    controlSquashCheckPost(obj, (ControlPlayer *) player, updateRate);
    if (player->unk189 < 4) {
        if (player->state == STATE_WALK || player->state == STATE_AIM || player->state == STATE_AIM_MOVE) {
            controlHangOK(obj, (ControlPlayer *) player, speed, yaw, updateRate, &gBoyLedge);
        } else if (player->state == STATE_JUMP) {
            controlGrabOK(obj, (ControlPlayer *) player, speed, yaw, updateRate, &gBoyLedge);
        }
    }
    if (player->state != STATE_AIM && player->state != STATE_AIM_MOVE && player->state != STATE_JUMP &&
        player->state != STATE_HANG) {
        boyUpdateAutoAimPose(obj, player, updateRate);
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
    boyUpdateHitReactions(obj, player, updateRate);
    if (player->unk540_6) {
        ADD_JOINT(JOINT_SCALE | JOINT_X(6), 0x20);
        ADD_JOINT(JOINT_SCALE | JOINT_Y(6), 0x20);
        ADD_JOINT(JOINT_SCALE | JOINT_Z(6), 0x20);
    }
    boyUpdateHipYaw(obj, player, updateRate);
    if (deformedchars && player->unk189 != 2) {
        s32 joints[6] = { 0, 6, 9, 10, 14, 18 };
        f32 scales[6] = { 0.8f, 1.55f, 1.55f, 1.55f, 1.55f, 1.55f };
        s32 k;

        k = 5;
        do {
            ADD_JOINT(JOINT_X(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
            ADD_JOINT(JOINT_Y(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
            ADD_JOINT(JOINT_Z(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
        } while (k--);
    }
    *gBoyJointList = JOINT_LIST_END;
    gBoyJointList++;
    if (player->skidTime ||
        (player->unk188 && (player->pointsHit & player->surface->unk5) &&
         (obj->segment.unk1C < -1.0f || obj->segment.unk1C > 1.0f || obj->segment.unk24 < -1.0f ||
          obj->segment.unk24 > 1.0f))) {
        obj->unk84 |= gBoySkidTriggers[((BoyLevel *) levelGetLevel())->groundType];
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
        if (model->unk11 > 0) {
            objAnimTextures(obj, model, modInst, modInst->unkA);
        }
        modInst->unkA = 0;
        height = modInst->unk70[9].y + 4.0f - obj->segment.trans.y_position;
        if (height >= 64.0f) {
            height = 63.9f;
        }
        OBJ_SHADOW(obj)->unkE = (s32) (height * 4.0f);
    }
    thrown = controlUpdateWeapon(obj, (ControlPlayer *) player, updateRate);
    switch (controlThrowWeapon(thrown)) {
        case 1:
            if (OBJ_ANIM(obj) == MOVE_THROW) {
                objAnimSetMove(obj, MOVE_THROW, 0.0f);
            } else {
                boySetAnimMove(obj, player, MOVE_THROW, 0.0f);
            }
            player->throwTime = TIMING(40, 34);
            break;
        case 2:
            if (OBJ_ANIM(obj) == MOVE_THROW_2) {
                objAnimSetMove(obj, MOVE_THROW_2, 0.0f);
            } else {
                boySetAnimMove(obj, player, MOVE_THROW_2, 0.0f);
            }
            player->throwTime = TIMING(40, 34);
            break;
    }
    if (gBoyDummyShot) {
        controlFireDummyShot(obj, (ControlPlayer *) player);
    }
    controlUpdateJetFlames(obj, (ControlPlayer *) player, 0x100, 0x80, updateRate);
    OBJ_RIPPLE(obj)->height = player->waterY;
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
    if (player->jetFlames) {
        if (player->jetSound == NULL) {
            amSndPlay(0x9C, &player->jetSound);
        }
    } else if (player->jetSound != NULL) {
        amSndStop(player->jetSound);
    }
    controlSetRumble(player->playerIndex, gBoyRumbleTime, gBoyRumbleStrength, thrown,
                     player->damageTaken / updateRate);
    player->damageTaken = 0;
}

s32 boyCanFire(Object *obj, BoyPlayer *player) {
    s32 state;
    ModelInstance_JFG *modInst;

    if (!player->skidTime && !player->halfTurning && OBJ_ANIM(obj) != MOVE_STAND_UP) {
        state = player->state & ~0x20;
        if (state == STATE_WALK || state == STATE_AIM || state == STATE_AIM_MOVE || state == STATE_DEAD ||
            (state == STATE_JUMP && player->jetFlames)) {
            return TRUE;
        }
        modInst = ((ModelInstance_JFG **) obj->sprites)[0];
        if ((OBJ_ANIM(obj) == MOVE_THROW || OBJ_ANIM(obj) == MOVE_THROW_2) && player->unk53D) {
            return TRUE;
        }
        if ((OBJ_ANIM(obj) == MOVE_CROUCH_IDLE || OBJ_ANIM(obj) == 33) && modInst->unk5E == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Splashes into the water. */
void boySplashIntoWater(Object *obj, BoyPlayer *player, s32 updateRate) {
    s32 volume;
    s32 triggers;
    f32 speed;
    SplashEntry entry;
    Object *splash;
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
        entry.common.size = 0x10;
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
        rotationY = obj->segment.trans.rotation.y;
        rotationZ = obj->segment.trans.rotation.z;
        obj->segment.trans.y_position += player->waterDepth;
        obj->segment.trans.rotation.y = 0;
        obj->segment.trans.rotation.z = 0;
        obj->unk84 = 0x40;
        partUpdateTriggers(obj, updateRate);
        obj->segment.trans.rotation.z = rotationZ;
        obj->segment.trans.rotation.y = rotationY;
        obj->segment.trans.y_position -= player->waterDepth;
        obj->unk84 = triggers;
    }
}

/* Throws up drops of water when a foot comes down in it. */
void boyEmitWaterDroplets(Object *obj, BoyPlayer *player, f32 prevFrame, f32 speed) {
    s32 step;
    s32 counts[2];
    f32 start;
    f32 end;
    f32 sine;
    f32 cosine;
    f32 x;
    f32 z;
    f32 sides[2];
    f32 forwards[2];
    f32 scale;
    Vec3f velocity;
    s16 rotation[2]; // Yaw and pitch

    if (player->waterDepth != 0.0f) {
        step = 0;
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
        if (player->state == STATE_WALK && player->waterDepth > 0.0f && player->speed < -1.0f) {
            if (start < 0.4f && end >= 0.4f) {
                sides[step] = 4.0f;
                forwards[step] = 16.0f;
                counts[step] = 2 - (s32) (player->speed + 1.0f);
                step++;
            }
            if (start < 0.9f && end >= 0.9f) {
                sides[step] = -4.0f;
                forwards[step] = 16.0f;
                counts[step] = 2 - (s32) (player->speed + 1.0f);
                step++;
            }
        }
        if (player->state == STATE_SWIM && player->waterDepth >= 45.0f && player->waterDepth <= 48.5f &&
#if defined(VERSION_pal) || defined(VERSION_jpn)
            player->speed < -1.0f) {
            if (start < 0.4f && end >= 0.4f) {
                sides[0] = -6.0f;
                forwards[0] = -12.0f;
                counts[0] = 2 - (s32) (player->speed + 1.0f);
                step = 1;
            }
            if (start < 0.9f && end >= 0.9f) {
                sides[step] = 6.0f;
                forwards[step] = -12.0f;
                counts[step] = 2 - (s32) (player->speed + 1.0f);
                step++;
            }
#else
            player->speed < -1.0f && start < 0.875f && end >= 0.875f) {
            sides[0] = -6.0f;
            forwards[0] = -12.0f;
            counts[0] = 2 - (s32) (player->speed + 1.0f);
            sides[1] = 6.0f;
            forwards[1] = -12.0f;
            counts[1] = counts[0];
            step = 2;
#endif
        }
        while (step--) {
            sine = Sinf(obj->segment.trans.rotation.x);
            cosine = Cosf(obj->segment.trans.rotation.x);
            x = obj->segment.trans.x_position + (sides[step] * cosine + forwards[step] * sine);
            z = obj->segment.trans.z_position + (forwards[step] * cosine - sides[step] * sine);
            while (counts[step]--) {
                scale = mathRnd(50, 100) * 0.01f;
                rotation[0] = mathRnd(-0x2555, 0x2555) + obj->segment.trans.rotation.x;
                rotation[1] = mathRnd(0x2400, 0x3C00);
                velocity.z = mathRnd(12, 22) * -0.1f + player->speed * 0.25f;
                mathOneFloatPY((Vec3s *) rotation, &velocity);
                dropletAdd(scale, x, player->waterY, z, player->waterY, velocity.x, velocity.y, velocity.z);
            }
        }
    }
}

/* Reacts to hits, landings and other damage. */
void boyUpdateHitReactions(Object *obj, BoyPlayer *player, s32 updateRate) {
    s32 i;
    s32 hurt;
    u8 leftTime;
    s32 leftShift;
    u8 rightTime;
    s32 rightShift;
    s32 angle;
    BoyHitSphere *sphere;

    sphere = (BoyHitSphere *) obj->unk4C->unk40;
    for (i = 0, hurt = FALSE, leftTime = 0, rightTime = 0; i < obj->unk4C->unk32; i++) {
        if (sphere->flags & 0x40) {
            hurt = TRUE;
            switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                    gBoyRumbleTime |= 1;
                    gBoyRumbleStrength |= 1;
                    leftTime = 15;
                    leftShift = 5;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                    gBoyRumbleTime |= 1;
                    gBoyRumbleStrength |= 1;
                    leftTime = 15;
                    leftShift = 5;
                    break;
                case 8:
                    gBoyRumbleTime |= 2;
                    gBoyRumbleStrength |= 1;
                    rightTime = 15;
                    rightShift = 4;
                    break;
                default:
                    gBoyRumbleTime |= 4;
                    gBoyRumbleStrength |= 1;
                    rightTime = 15;
                    rightShift = 3;
                    break;
            }
        }
        sphere++;
    }
#if defined(VERSION_jpn)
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
        ADD_JOINT(JOINT_Y(1), angle);
        ADD_JOINT(JOINT_Y(3), -angle);
        if (player->leftHitTime > updateRate) {
            player->leftHitTime -= updateRate;
        } else {
            player->leftHitTime = 0;
        }
    }
    if (player->rightHitTime) {
        angle = mathSin(player->rightHitTime << 11) >> player->rightHitShift;
        ADD_JOINT(JOINT_X(1), angle >> 1);
        ADD_JOINT(JOINT_X(10), angle >> 1);
        if (player->rightHitTime > updateRate) {
            player->rightHitTime -= updateRate;
        } else {
            player->rightHitTime = 0;
        }
    }
    if (obj->unk4C->unk6 >= 0x100) {
        if (player->fallDamage == 0x80) {
            if (player->invulnerableTime == 0) {
                player->fallDamage = TIMING(60, 50);
                obj->unk4C->unk6 -= 0x100;
                gBoyRumbleTime |= 2;
                gBoyRumbleStrength |= 2;
                hurt = TRUE;
            }
        } else if (player->fallDamage == 0xC0) {
            if (player->invulnerableTime == 0) {
                player->fallDamage = TIMING(60, 50);
                obj->unk4C->unk6 -= 0x200;
                gBoyRumbleTime |= 4;
                gBoyRumbleStrength |= 2;
                hurt = TRUE;
            }
        }
        if (obj->unk4C->unk6 < 0x100) {
            obj->unk4C->unk6 = 0;
            if (multiPlayerGame) {
                hitPlayerKilledPlayer(obj, obj);
            }
        }
    }
    player->fallDamage &= 0x3F;
    if (player->fallDamage > updateRate) {
        player->fallDamage -= updateRate;
    } else {
        player->fallDamage = 0;
    }
    if (hurt && player->state != STATE_DEAD) {
        charSpeak(obj, 3);
        player->hurtTime = TIMING(8, 7);
    } else if (player->hurtTime > updateRate) {
        player->hurtTime -= updateRate;
    } else {
        player->hurtTime = 0;
    }
    if (player->hurtTime) {
        fxNightVisionSkip();
#if defined(VERSION_jpn)
        frontFlashScreen(NULL, player->playerIndex, 0xFF7F7FFF);
#else
        frontFlashScreen(NULL, player->playerIndex, 0xFF0000FF);
#endif
    }
}

/* Walking */
void boyUpdateWalkState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 halfTurnStarted;
    f32 absSpeed;
    s16 turn;

    if (player->skidTime) {
        player->skidTime -= (s32) updateRate;
        if (player->skidTime < 0) {
            player->skidTime = 0;
        }
    }
    if (OBJ_ANIM(obj) == MOVE_LAND && player->landTime == 0) {
        boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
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
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(5.0f, 6.0f), TIMING(3.0f, 3.6f));
#if defined(VERSION_pal) || defined(VERSION_jpn)
    if (!player->walkingBack) {
        absSpeed = -speed;
    } else {
        absSpeed = speed;
    }
    absSpeed = (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate)) * (absSpeed - player->speed) + player->speed;
    boyUpdateStrafeAndRoll(obj, player, 0, absSpeed, updateRate);
#else
    boyUpdateStrafeAndRoll(obj, player, 0, updateRate);
#endif
    if ((controlModeKeys->jump & controlDkeys) && !player->squashed) {
        absSpeed = player->speed;
        if (absSpeed < 0) {
            absSpeed = -absSpeed;
        }
        if (player->walkingBack) {
            player->jumpDelay = TIMING(7, 6);
            player->jumpPower = 0;
            boySetAnimMove(obj, player, MOVE_JUMP_BACK, 0.0f);
        } else if ((absSpeed > TIMING(1.25f, 1.5f) && speed != 0.0f) || player->strafing) {
            player->jumpDelay = 0;
            if (multiPlayerGame && player->unk189 == 7) {
                obj->segment.unk20 += TIMING(12.0f, 13.251f);
            } else {
                obj->segment.unk20 += TIMING(10.0f, 11.043f);
            }
            if (player->platform != NULL) {
                obj->segment.unk20 -= player->platform->segment.unk20;
            }
            boySetAnimMove(obj, player, MOVE_JUMP, 0.0f);
            charSpeak(obj, 0);
        } else {
            player->jumpDelay = TIMING(24, 20);
            player->jumpPower = 0;
            boySetAnimMove(obj, player, MOVE_CHARGE_JUMP, 0.0f);
        }
        player->groundY = obj->segment.trans.y_position;
        player->state = STATE_JUMP;
        player->hoverState = 0;
    } else if ((controlModeKeys->crouch & controlDkeys) && player->unk189 < 4) {
        absSpeed = player->speed;
        if (absSpeed < 0.0f) {
            absSpeed = -absSpeed;
        }
        if (absSpeed > TIMING(2.0f, 2.4f)) {
            player->state = STATE_CROUCH;
            player->submergedTime = 0;
            boySetAnimMove(obj, player, MOVE_SKID, 0.0f);
            player->skidTime = TIMING(40, 34);
        } else if (speed > 0.5f) {
            player->state = STATE_CRAWL;
            player->submergedTime = 0;
            boySetAnimMove(obj, player, MOVE_CRAWL, 0.0f);
        } else {
            player->state = STATE_CROUCH;
            player->submergedTime = 0;
            boySetAnimMove(obj, player, MOVE_CROUCH, 0.0f);
        }
        player->strafing = FALSE;
    }
    if (controlModeKeys->fire & controlKeys) {
        player->armedTime = 15;
    }
    if (!(player->surface->unk5 & player->pointsHit)) {
        player->armedTime = 0;
    }
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    controlHalfTurn(obj, (ControlPlayer *) player, &speed, &yaw, 0x6AAA, 0x71C, &halfTurnStarted, gBoySpeedScale,
                    updateRate);
    if (halfTurnStarted) {
        boySetAnimMove(obj, player, MOVE_SKID, 0.0f);
    }
    turn = player->manualYaw;
    if (lobbycamInuse() == NULL && staticcamInuse() == NULL) {
        if (player->unk540_16 && !frontGetTargetControl(player->playerIndex)) {
            player->turnRate += (TIMING(0.0333f, 0.0398f) - player->turnRate) * (1.0f - Powerf(TIMING(0.9f, 0.8812f), updateRate));
        } else {
            player->turnRate += (TIMING(0.075f, 0.0893f) - player->turnRate) * (1.0f - Powerf(TIMING(0.975f, 0.9701f), updateRate));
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
    absSpeed = 1.0f - ((player->turnRate - TIMING(0.005f, 0.006f)) * absSpeed + TIMING(0.005f, 0.006f));
    if (player->halfTurning) {
        absSpeed = TIMING(0.925f, 0.9107f);
    }
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(absSpeed, updateRate));
    absSpeed = player->speed;
    player->speed = (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate)) * (speed - player->speed) + player->speed;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    turn = mathDiffAngle(turn, player->manualYaw);
#else
    turn = player->manualYaw - turn;
#endif
    absSpeed -= player->speed;
    if (player->state == STATE_WALK && absSpeed < -TIMING(0.7f, 0.84f) && OBJ_ANIM(obj) != MOVE_THROW &&
        OBJ_ANIM(obj) != MOVE_THROW_2 && OBJ_ANIM(obj) != MOVE_LAND) {
        player->skidTime = 4;
        boySetAnimMove(obj, player, MOVE_SKID, 0.0f);
    }
    absSpeed = player->speed;
    if (player->speed < 0.0f) {
        absSpeed = -player->speed;
    }
    if (absSpeed > TIMING(3.0f, 3.6f)) {
        absSpeed = TIMING(3.0f, 3.6f);
    }
    player->lean = turn * absSpeed * TIMING(0.3333f, 0.2778f);
}

/* Crouching */
void boyUpdateCrouchState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 standUp;

    standUp = FALSE;
    if (player->waterDepth > 30.0f) {
        player->submergedTime += (s32) updateRate;
        if (player->submergedTime > TIMING(120, 100)) {
            standUp = TRUE;
        }
    } else {
        player->submergedTime = 0;
    }
    if ((standUp || (controlModeKeys->jump & controlKeys)) && !player->strafing &&
        controlCeiling(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                       60.0f, 15.0f)) {
        boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
        player->skidTime = 0;
    } else if (player->skidTime) {
        player->skidTime -= (s32) updateRate;
        player->strafeSpeed *= Powerf(TIMING(0.85f, 0.8228f), updateRate);
        if (player->skidTime <= 0) {
            player->skidTime = 0;
            player->speed = 0.0f;
            player->strafeSpeed = 0.0f;
            if (speed > 0.5f && !(controlKeys & R_TRIG)) {
                player->state = STATE_CRAWL;
                boySetAnimMove(obj, player, MOVE_CRAWL_IDLE, 0.0f);
            } else {
                boySetAnimMove(obj, player, MOVE_CROUCH_IDLE, 0.0f);
            }
        }
    }
    if (player->state == STATE_CROUCH && player->skidTime == 0) {
        if ((controlKeys & R_TRIG) && rl_boyCanFire(obj, player)) {
            player->state = STATE_AIM;
            player->manualYaw -= player->cameraYawOffset;
            player->cameraYawOffset = 0;
            player->manualPitch = 0;
            player->unk1E0 = 0;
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
#if defined(VERSION_pal) || defined(VERSION_jpn)
        boyUpdateStrafeAndRoll(obj, player, 1, player->speed, updateRate);
#else
        boyUpdateStrafeAndRoll(obj, player, 1, updateRate);
#endif
        if (OBJ_ANIM(obj) != 11 && OBJ_ANIM(obj) != 49) {
            if (controlModeKeys->fire & controlKeys) {
                player->armedTime = 15;
            }
            if (!(player->surface->unk5 & player->pointsHit)) {
                player->armedTime = 0;
            }
            if (speed > 0.5f) {
                boySetAnimMove(obj, player, MOVE_CRAWL_IDLE, 0.0f);
                player->state = STATE_CRAWL;
            }
        }
    }
    player->speed *= Powerf(TIMING(0.95f, 0.9403f), updateRate);
}

/* Crawling */
void boyUpdateCrawlState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 halfTurnStarted;
    s32 standUp;

    standUp = FALSE;
    if (player->waterDepth > 15) {
        player->submergedTime += (s32) updateRate;
        if (player->submergedTime > TIMING(120, 100)) {
            standUp = TRUE;
        }
    } else {
        player->submergedTime = 0;
    }
    if ((standUp || (controlModeKeys->jump & controlKeys)) && !player->strafing &&
        controlCeiling(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                       60.0f, 15.0f)) {
        boySetAnimMove(obj, player, MOVE_STAND_UP, 0.0f);
        player->state = STATE_WALK;
        return;
    }
#if defined(VERSION_pal) || defined(VERSION_jpn)
    boyUpdateStrafeAndRoll(obj, player, 2, player->speed, updateRate);
#else
    boyUpdateStrafeAndRoll(obj, player, 2, updateRate);
#endif
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(1.25f, 1.5f), TIMING(1.25f, 1.5f));
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    controlHalfTurn(obj, (ControlPlayer *) player, &speed, &yaw, 0x6AAA, 0x71C, &halfTurnStarted, TIMING(0.029166667f, 0.035f),
                    updateRate);
    player->speed = (1.0f - Powerf(TIMING(0.96f, 0.9522f), updateRate)) * (speed - player->speed) + player->speed;
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(TIMING(0.975f, 0.9701f), updateRate));
}

/* Jumping, falling and flying with the jets */
void boyUpdateJumpState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 i;
    s32 count;
    s32 fuel;
    f32 height;
    f32 rate;

    player->skidTime = 0;
    if (!(controlModeKeys->jump & controlKeys)) {
        player->hoverState = 1;
    }
    if ((player->surface->unk5 & player->pointsHit) && player->jumpDelay == 0) {
        player->jetFlames = 0;
        player->burnTime = 0;
        player->lift = 0.0f;
        player->state = player->landState;
        height = player->groundY - obj->segment.trans.y_position;
        if (player->character == CHARACTER_BOY) {
            if (height > 240.0f) {
                player->fallDamage = 0x80;
            } else if (height > 400.0f) {
                player->fallDamage = 0xC0;
            }
        } else if (height > 400.0f) {
            player->fallDamage = 0x80;
        }
        if (height > 120.0f) {
            boySetAnimMove(obj, player, MOVE_LAND, 0.0f);
            player->landTime = TIMING(30, 25);
            player->state = STATE_WALK;
        } else if (player->state == STATE_CRAWL) {
            boySetAnimMove(obj, player, MOVE_CRAWL, 0.0f);
        } else if (player->state == STATE_CROUCH) {
            boySetAnimMove(obj, player, MOVE_CROUCH, 0.0f);
        } else {
            boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
            player->state = STATE_WALK;
        }
        charSpeak(obj, 1);
        if (player->waterDepth < 1.0f) {
            obj->unk84 |= gBoyLandTriggers[((BoyLevel *) levelGetLevel())->groundType];
        }
    } else if (player->jumpDelay > 0) {
        player->jumpDelay -= (s32) updateRate;
        if (controlModeKeys->jump & controlKeys) {
            player->jumpPower += (s32) updateRate;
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
                obj->segment.unk20 += TIMING(10.0f, 11.043f);
            } else {
                if (player->jumpPower > TIMING(24, 20)) {
                    player->jumpPower = TIMING(24, 20);
                }
                if (multiPlayerGame && player->unk189 == 7) {
                    height = TIMING(15.0f, 16.564f);
                } else {
                    height = TIMING(12.0f, 13.251f);
                }
                obj->segment.unk20 += TIMING(6.0f, 6.6255f) + (height - TIMING(6.0f, 6.6255f)) * player->jumpPower / TIMING(24.0f, 20.0f);
            }
        }
        speed = 0.0f;
    } else if (player->jetFlames) {
        obj->segment.unk28 = 0.0f;
        player->groundY += (obj->segment.trans.y_position - player->groundY) * (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate));
        fuel = player->fuel;
        if ((controlModeKeys->crouch & controlKeys) && player->fuel > 0) {
            if (player->fuel > 0) {
                player->fuel -= (s32) updateRate;
            }
            player->hoverCount += (s32) updateRate * 2;
            rate = 1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate);
            player->lift += (Sinf(player->hoverCount << 8) * 0.125f + 1.0f - player->lift) * rate;
            obj->segment.unk20 *= Powerf(TIMING(0.925f, 0.9107f), updateRate);
            gBoyRumbleTime |= 1;
            gBoyRumbleStrength |= 1;
        } else if ((controlModeKeys->jump & controlKeys) && player->fuel > 0) {
            if (player->fuel > 0) {
                player->fuel -= (s32) updateRate * 2;
            }
            player->lift += (1.0f - player->lift) * (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate));
            obj->segment.unk20 += (TIMING(5.0f, 6.0f) - obj->segment.unk20) * (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate));
            gBoyRumbleTime |= 2;
            gBoyRumbleStrength |= 1;
        } else {
            player->lift *= Powerf(TIMING(0.96f, 0.9522f), updateRate);
            if (player->lift < 0.2f) {
                boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
                player->jetFlames = 0;
                player->lift = 0.0f;
            }
        }
        if (fuel != player->fuel) {
            player->fuelShownTime = TIMING(360, 300);
        }
        if (player->fuel <= TIMING(600, 500)) {
            for (i = 0, count = 0; i < 11; i++) {
                if (count >= player->fuel && count < fuel) {
                    amSndPlay(i + 0x15F, NULL);
                    break;
                }
                count += TIMING(60, 50);
            }
        }
        if (controlModeKeys->fire & controlKeys) {
            player->armedTime = 15;
        }
    } else if (obj->segment.trans.y_position < player->groundY - 120.0f && OBJ_ANIM(obj) != MOVE_FALL) {
        boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
    } else if (player->character == CHARACTER_BOY_JET && player->unk189 == 0 && player->hoverState != 0 &&
               player->fuel > 0) {
        if ((controlModeKeys->jump | controlModeKeys->crouch) & controlKeys) {
            boySetAnimMove(obj, player, MOVE_FLY, 0.0f);
            player->jetFlames = 1;
            player->swimYaw = player->manualYaw;
        }
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(5.0f, 6.0f), TIMING(3.0f, 3.6f));
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    rate = 1.0f - (player->lift * -TIMING(0.030000001f, 0.0357f) + TIMING(0.05f, 0.0597f));
    player->speed = (1.0f - Powerf(rate, updateRate)) * (speed - player->speed) + player->speed;
    rate = 1.0f - (player->lift * -TIMING(0.041f, 0.0486f) + TIMING(0.075f, 0.0893f));
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(rate, updateRate));
    if (player->jetFlames) {
        player->swimYaw = dAngle(player->swimYaw, player->manualYaw, 1.0f - Powerf(TIMING(0.975f, 0.9701f), updateRate));
    }
}

/* Turns the upper body and the head towards the aim. */
void boyPoseAimJoints(s16 pitch, s16 yaw, s16 headPitch, s16 headYaw) {
    s16 bodyPitch;

    if (pitch < -0x2AAA) {
        pitch = -0x2AAA;
    }
    if (headPitch > 0x2AAA) {
        headPitch = 0x2AAA;
    }
    if (headPitch < -0x2AAA) {
        headPitch = -0x2AAA;
    }
    bodyPitch = pitch * 0.5f;
    headPitch -= bodyPitch;
    headYaw -= yaw;
    ADD_JOINT(JOINT_X(1), bodyPitch);
    ADD_JOINT(JOINT_Y(1), yaw);
    ADD_JOINT(JOINT_X(3), pitch - bodyPitch);
    ADD_JOINT(JOINT_X(10), headPitch);
    ADD_JOINT(JOINT_Y(10), headYaw);
}

void boyNoOp1(void) {
}

void boyNoOp2(void) {
}

/* Aiming by hand while crouching */
void boyUpdateCrouchAimState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    MultiCharacter *character;
    f32 blend;
    s16 recoil;

    // Crouched aiming calls the same helper as standing aim and reserves a slot for the unused result.
    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->skidTime = 0;
    player->halfTurning = FALSE;
    if (!(controlKeys & R_TRIG) && gBoyThrowTime == 0) {
        player->state = STATE_CROUCH;
        player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
        return;
    }
    player->strafeSpeed *= Powerf(TIMING(0.85f, 0.8228f), updateRate);
    if (player->strafeSpeed > -TIMING(0.1f, 0.12f) && player->strafeSpeed < TIMING(0.1f, 0.12f)) {
        player->strafeSpeed = 0.0f;
    }
    player->speed *= Powerf(TIMING(0.95f, 0.9403f), updateRate);
    if (player->speed > -TIMING(0.1f, 0.12f) && player->speed < TIMING(0.1f, 0.12f)) {
        player->speed = 0.0f;
    }
    if (gBoyThrowTime == 0) {
        if (controlGetManualAim(obj, (ControlPlayer *) player, 0xE38, 0xE38, -0x2AAA, 0x2AAA, &aimYaw, &aimPitch,
                                updateRate)) {
            camSetZoom(player->playerIndex, player->zoom);
        }
    } else {
        aimYaw = player->neckYaw;
        aimPitch = player->neckPitch - player->manualPitch;
    }
    blend = 1.0f - Powerf(TIMING(0.8333f, 0.8035f), updateRate);
    if (player->manualPitch < -0xA80) {
        player->manualPitch = -0xA80;
    }
    if (player->manualPitch > 0x1555) {
        player->manualPitch = 0x1555;
    }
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
        recoil = (mathSin(player->recoilTime << 12) * player->recoil) >> 9;
    } else {
        recoil = 0;
    }
    ADD_JOINT(JOINT_X(1), aimPitch + recoil);
    ADD_JOINT(JOINT_Y(1), aimYaw);
    ADD_JOINT(JOINT_X(3), recoil);
    ADD_JOINT(JOINT_X(10), player->neckPitch - aimPitch);
    ADD_JOINT(JOINT_Y(10), player->neckYaw - aimYaw);
    if (player->waterDepth > 30.0f) {
        player->submergedTime += (s32) updateRate;
    } else {
        player->submergedTime = 0;
    }
    if ((frontGetTargetControl(player->playerIndex) &&
         ((controlModeKeys->zoomOut | controlModeKeys->zoomIn) & controlKeys)) ||
        (controlModeKeys->jump & controlDkeys) || player->submergedTime > TIMING(120, 100)) {
        player->state = STATE_AIM_MOVE;
        boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
    }
}

/* Aiming by hand while moving */
void boyUpdateAimMoveState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    f32 blend;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->skidTime = 0;
    player->halfTurning = FALSE;
    if (!(controlKeys & R_TRIG) && gBoyThrowTime == 0) {
        player->state = STATE_WALK;
        player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
        return;
    }
    if (frontGetTargetControl(player->playerIndex) && character->unk70 != 7 &&
        ((controlModeKeys->zoomOut | controlModeKeys->zoomIn) & controlKeys)) {
        if (controlModeKeys->zoomIn & controlKeys) {
            player->speed -= 0.2f * updateRate;
            if (player->speed < -(65.0f * gBoySpeedScale)) {
                player->speed = -(65.0f * gBoySpeedScale);
            }
        } else {
            player->speed += 0.2f * updateRate;
            if (player->speed > TIMING(3.0f, 3.6f)) {
                player->speed = TIMING(3.0f, 3.6f);
            }
        }
    } else {
        player->speed *= Powerf(TIMING(0.95f, 0.9403f), updateRate);
        if (player->speed > -TIMING(0.1f, 0.12f) && player->speed < TIMING(0.1f, 0.12f)) {
            player->speed = 0.0f;
        }
    }
#if defined(VERSION_pal) || defined(VERSION_jpn)
    boyUpdateStrafeAndRoll(obj, player, 0, player->speed, updateRate);
#else
    boyUpdateStrafeAndRoll(obj, player, 0, updateRate);
#endif
    if (gBoyThrowTime == 0) {
        if (controlGetManualAim(obj, (ControlPlayer *) player, 0xE38, 0xE38, -0x2AAA, 0x2AAA, &aimYaw, &aimPitch,
                                updateRate)) {
            camSetZoom(player->playerIndex, player->zoom);
        }
    } else {
        aimYaw = player->neckYaw;
        aimPitch = player->neckPitch - player->manualPitch;
    }
    blend = 1.0f - Powerf(TIMING(0.8333f, 0.8035f), updateRate);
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
    boyPoseAimJoints(aimPitch, aimYaw, player->neckPitch, player->neckYaw);
}

/* Turns the hips towards the direction of movement. */
void boyUpdateHipYaw(Object *obj, BoyPlayer *player, s32 updateRate) {
    f32 speed;
    f32 strafeSpeed;
    s32 angle;
    s32 i;

    speed = player->speed;
    strafeSpeed = player->strafeSpeed;
    if (speed < 0.0f) {
        speed = -speed;
    }
    if (strafeSpeed < 0.0f) {
        strafeSpeed = -strafeSpeed;
    }
    if (strafeSpeed < speed) {
        angle = -Arctanf(player->strafeSpeed, speed);
    } else {
        angle = 0;
    }
    i = updateRate;
    while (i--) {
        player->hipYaw += mathDiffAngle(player->hipYaw, angle) >> 4;
    }
    ADD_JOINT(JOINT_Y(11), player->hipYaw);
}

/* Speeds during a roll, spread evenly over the animation. */
f32 gBoyCrawlRollSpeeds[12] = {
    0.0f, 2.0f, 5.0f, 9.0f, 11.0f, 15.0f, 19.0f, 23.0f, 27.0f, 30.0f, 32.0f, 32.0f,
};
f32 gBoyRollSpeeds[12] = {
    0.0f, 1.5f, 5.0f, 10.0f, 15.0f, 20.0f, 25.0f, 30.0f, 35.0f, 40.0f, 44.0f, 44.0f,
};

/* Moves sideways with the left and right buttons. Rolls while crouching. */
#if defined(VERSION_pal) || defined(VERSION_jpn)
void boyUpdateStrafeAndRoll(Object *obj, BoyPlayer *player, s32 mode, f32 forwardSpeed, f32 updateRate) {
#else
void boyUpdateStrafeAndRoll(Object *obj, BoyPlayer *player, s32 mode, f32 updateRate) {
#endif
    s32 move;
    f32 speed;
    f32 strafeSpeed;
    f32 frame;
    f32 *speeds;
    f32 animSpeed;

    player->strafing = FALSE;
    switch (player->roll) {
        case ROLL_LEFT:
        case ROLL_RIGHT:
        case ROLL_CRAWL_LEFT:
        case ROLL_CRAWL_RIGHT:
            if (obj->segment.unk28 == 1.0f) {
                player->roll = ROLL_NONE;
                player->strafeSpeed = 0.0f;
            }
            break;
    }
    if (player->roll == ROLL_NONE) {
        if (mode == 2) {
            if (controlModeKeys->strafeLeft & controlKeys) {
                player->roll = ROLL_CRAWL_LEFT;
                boySetAnimMove(obj, player, MOVE_CRAWL_ROLL_LEFT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            } else if (controlModeKeys->strafeRight & controlKeys) {
                player->roll = ROLL_CRAWL_RIGHT;
                boySetAnimMove(obj, player, MOVE_CRAWL_ROLL_RIGHT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            }
        } else if (mode == 1) {
            if (controlModeKeys->strafeLeft & controlKeys) {
                player->roll = ROLL_LEFT;
                boySetAnimMove(obj, player, MOVE_ROLL_LEFT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            } else if (controlModeKeys->strafeRight & controlKeys) {
                player->roll = ROLL_RIGHT;
                boySetAnimMove(obj, player, MOVE_ROLL_RIGHT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            }
        } else {
            if (controlModeKeys->strafeLeft & controlKeys) {
                player->strafeSpeed -= TIMING(0.2f, 0.24f) * updateRate;
                if (player->strafeSpeed < -TIMING(2.5f, 3.0f)) {
                    player->strafeSpeed = -TIMING(2.5f, 3.0f);
                }
                move = MOVE_STRAFE_LEFT;
                player->strafing = TRUE;
            } else if (controlModeKeys->strafeRight & controlKeys) {
                player->strafeSpeed += TIMING(0.2f, 0.24f) * updateRate;
                if (player->strafeSpeed > TIMING(2.5f, 3.0f)) {
                    player->strafeSpeed = TIMING(2.5f, 3.0f);
                }
                move = MOVE_STRAFE_RIGHT;
                player->strafing = TRUE;
            }
            if (player->strafing) {
                strafeSpeed = player->strafeSpeed;
                if (strafeSpeed < 0.0f) {
                    strafeSpeed = -strafeSpeed;
                }
#if defined(VERSION_pal) || defined(VERSION_jpn)
                speed = forwardSpeed;
#else
                speed = player->speed;
#endif
                if (speed < 0.0f) {
                    speed = -speed;
                }
                if (strafeSpeed > speed) {
                    boySetAnimMove(obj, player, move, obj->segment.unk28);
                }
            }
        }
    }
    speeds = NULL;
    switch (player->roll) {
        case ROLL_CRAWL_LEFT:
            if (OBJ_ANIM(obj) == MOVE_CRAWL_ROLL_LEFT) {
                animSpeed = TIMING(0.028f, 0.0336f);
                speeds = gBoyCrawlRollSpeeds;
            }
            break;
        case ROLL_CRAWL_RIGHT:
            if (OBJ_ANIM(obj) == MOVE_CRAWL_ROLL_RIGHT) {
                animSpeed = TIMING(0.028f, 0.0336f);
                speeds = gBoyCrawlRollSpeeds;
            }
            break;
        case ROLL_LEFT:
            if (OBJ_ANIM(obj) == MOVE_ROLL_LEFT) {
                animSpeed = TIMING(0.0175f, 0.021f);
                speeds = gBoyRollSpeeds;
            }
            break;
        case ROLL_RIGHT:
            if (OBJ_ANIM(obj) == MOVE_ROLL_RIGHT) {
                animSpeed = TIMING(0.0175f, 0.021f);
                speeds = gBoyRollSpeeds;
            }
            break;
    }
    if (speeds != NULL) {
        frame = obj->segment.unk28 + animSpeed * updateRate;
        if (frame < 0.0f) {
            frame = 0.0f;
        }
        if (frame > 1.0f) {
            frame = 1.0f;
        }
        player->strafeSpeed = controlMakeV(obj->segment.unk28, frame, speeds, updateRate);
        if (player->roll == ROLL_CRAWL_LEFT || player->roll == ROLL_LEFT) {
            player->strafeSpeed = -player->strafeSpeed;
        }
        player->strafing = TRUE;
    }
    if (!player->strafing) {
        player->roll = ROLL_NONE;
        player->strafeSpeed *= Powerf(TIMING(0.85f, 0.8228f), updateRate);
        if (player->strafeSpeed > -TIMING(0.1f, 0.12f) && player->strafeSpeed < TIMING(0.1f, 0.12f)) {
            player->strafeSpeed = 0.0f;
        }
    }
}

/* Returns the move that suits the speed. */
s32 boySelectGroundMove(BoyPlayer *player) {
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
    if (maxSpeed < strafeSpeed) {
        maxSpeed = strafeSpeed;
    }
    if (maxSpeed < TIMING(0.1f, 0.12f)) {
        PICK_IDLE_MOVE(move);
    } else if (speed < strafeSpeed) {
        if (player->strafeSpeed < 0.0f) {
            move = MOVE_STRAFE_LEFT;
        } else {
            move = MOVE_STRAFE_RIGHT;
        }
    } else if (player->walkingBack) {
        move = MOVE_WALK_BACK;
    } else if (maxSpeed > TIMING(3.5f, 4.2f)) {
        move = MOVE_RUN;
    } else if (maxSpeed > TIMING(1.75f, 2.1f)) {
        move = MOVE_JOG;
    } else {
        move = MOVE_WALK;
    }
    return move;
}

void boySetAnimMove(Object *obj, BoyPlayer *player, s32 move, f32 frame) {
    u8 surface;

    if (player->unk5CC != NULL) {
        move = gBoyMoves[move].heavyAnim;
        surface = gBoyMoves[move].surface;
    } else if (player->armedTime && controlPlayerGunWeight((ControlPlayer *) player)) {
        move = gBoyMoves[move].armedAnim;
        surface = gBoyMoves[move].armedSurface;
    } else if (controlPlayerGunWeight((ControlPlayer *) player)) {
        move = gBoyMoves[move].heavyAnim;
        surface = gBoyMoves[move].surface;
    } else {
        move = gBoyMoves[move].anim;
        surface = gBoyMoves[move].surface;
    }
    if (move != OBJ_ANIM(obj)) {
        objAnimSetMove(obj, move, frame);
        gBoyMoveChanges++;
    }
    controlSetTransition(obj, (ControlPlayer *) player, gBoySurfaces, surface);
}

/* Animates the player. */
void boyUpdateAnimation(Object *obj, BoyPlayer *player, f32 speed, f32 updateRate) {
    f32 absSpeed;
    f32 strafeSpeed;
    f32 maxSpeed;
    f32 animSpeed;
    f32 frame;
    f32 prevFrame;
    s32 move;

    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    strafeSpeed = player->strafeSpeed;
    if (strafeSpeed < 0.0f) {
        strafeSpeed = -strafeSpeed;
    }
    maxSpeed = absSpeed;
    if (absSpeed < strafeSpeed) {
        maxSpeed = strafeSpeed;
    }
    move = OBJ_ANIM(obj);
    frame = obj->segment.unk28;
    prevFrame = obj->segment.unk28;
    animSpeed = gBoyAnimSpeeds[OBJ_ANIM(obj)];
    switch (OBJ_ANIM(obj)) {
        case 0:
        case 28:
        case 36:
            animSpeed *= maxSpeed;
            if (player->walkingBack) {
                move = MOVE_WALK_BACK;
            } else if (maxSpeed < TIMING(0.1f, 0.12f)) {
                PICK_IDLE_MOVE(move);
                frame = 0.0f;
            } else if (strafeSpeed > absSpeed) {
                if (player->strafeSpeed < 0.0f) {
                    move = MOVE_STRAFE_LEFT;
                } else {
                    move = MOVE_STRAFE_RIGHT;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            } else if (maxSpeed > TIMING(1.75f, 2.1f)) {
                move = MOVE_JOG;
            }
            break;
        case 1:
        case 29:
        case 35:
            animSpeed *= maxSpeed;
            if (strafeSpeed > absSpeed) {
                if (player->strafeSpeed < 0.0f) {
                    move = MOVE_STRAFE_LEFT;
                } else {
                    move = MOVE_STRAFE_RIGHT;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            } else if (maxSpeed < TIMING(1.75f, 2.1f)) {
                move = MOVE_WALK;
            } else if (maxSpeed > TIMING(3.5f, 4.2f)) {
                move = MOVE_RUN;
            }
            break;
        case 2:
        case 30:
        case 34:
            animSpeed *= maxSpeed;
            if (strafeSpeed > absSpeed) {
                if (player->strafeSpeed < 0.0f) {
                    move = MOVE_STRAFE_LEFT;
                } else {
                    move = MOVE_STRAFE_RIGHT;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            } else if (maxSpeed < TIMING(3.5f, 4.2f)) {
                move = MOVE_JOG;
            }
            break;
        case 3:
        case 26:
            animSpeed *= maxSpeed;
            if (maxSpeed < TIMING(0.1f, 0.12f) && player->speed >= speed) {
                PICK_IDLE_MOVE(move);
                frame = 0.0f;
            } else if (strafeSpeed > absSpeed) {
                if (player->strafeSpeed < 0.0f) {
                    move = MOVE_STRAFE_LEFT;
                } else {
                    move = MOVE_STRAFE_RIGHT;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            } else if (!player->walkingBack) {
                move = MOVE_WALK;
            }
            break;
        case 4:
        case 44:
            animSpeed *= maxSpeed;
            if (maxSpeed < TIMING(0.1f, 0.12f)) {
                move = MOVE_CRAWL_IDLE;
                frame = 0.0f;
            }
            break;
        case MOVE_CHARGE_JUMP:
            if (obj->segment.unk28 + animSpeed * updateRate > 0.75f) {
                obj->segment.unk28 = 0.75f;
                animSpeed = 0.0f;
            }
            break;
        case MOVE_STAND_UP:
            if (obj->segment.unk28 == 1.0f) {
                move = boySelectGroundMove(player);
                frame = 0.0f;
            }
            break;
        case 9:
        case 10:
        case 31:
        case 32:
        case 47:
        case 48:
            animSpeed *= strafeSpeed;
            if (maxSpeed < TIMING(0.1f, 0.12f) && !player->strafing) {
                PICK_IDLE_MOVE(move);
                frame = 0.0f;
            } else if (absSpeed > strafeSpeed) {
                if (player->walkingBack) {
                    move = MOVE_WALK_BACK;
                } else if (absSpeed < TIMING(1.75f, 2.1f)) {
                    move = MOVE_WALK;
                } else if (absSpeed < TIMING(3.5f, 4.2f)) {
                    move = MOVE_JOG;
                } else {
                    move = MOVE_RUN;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            }
            break;
        case MOVE_ROLL_RIGHT:
            if (player->roll != ROLL_RIGHT) {
                move = MOVE_CROUCH_IDLE;
                frame = 0.0f;
            }
            break;
        case MOVE_ROLL_LEFT:
            if (player->roll != ROLL_LEFT) {
                move = MOVE_CROUCH_IDLE;
                frame = 0.0f;
            }
            break;
        case MOVE_CRAWL_ROLL_RIGHT:
            if (player->roll != ROLL_CRAWL_RIGHT) {
                if (maxSpeed < TIMING(0.1f, 0.12f)) {
                    move = MOVE_CRAWL_IDLE;
                } else {
                    move = MOVE_CRAWL;
                }
                frame = 0.0f;
            }
            break;
        case MOVE_CRAWL_ROLL_LEFT:
            if (player->roll != ROLL_CRAWL_LEFT) {
                if (maxSpeed < TIMING(0.1f, 0.12f)) {
                    move = MOVE_CRAWL_IDLE;
                } else {
                    move = MOVE_CRAWL;
                }
                frame = 0.0f;
            }
            break;
        case MOVE_CROUCH:
            if (controlKeys & R_TRIG) {
                animSpeed *= 2.0f;
            }
            if (obj->segment.unk28 > 0.99f) {
                move = MOVE_CROUCH_IDLE;
            }
            frame = 0.0f;
            break;
        case 14:
        case 33:
            if (maxSpeed > TIMING(0.1f, 0.12f)) {
                move = MOVE_CRAWL;
                frame = 0.0f;
            }
            break;
        case MOVE_SKID:
            if (player->skidTime == 0) {
                move = boySelectGroundMove(player);
                frame = 0.0f;
            }
            break;
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 27:
        case 45:
            if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
                if (player->unk1FA) {
                    OBJ_ANIM(obj) = -1;
                    move = MOVE_IDLE;
                } else if (player->unk1F9 || player->armedTime) {
                    OBJ_ANIM(obj) = -1;
                    move = MOVE_IDLE_STILL;
                } else if (player->unk198) {
                    OBJ_ANIM(obj) = -1;
                    move = MOVE_IDLE_STILL;
                } else {
                    move = mathRnd(MOVE_IDLE, 19);
                }
                frame = 0.0f;
            }
            if (maxSpeed > TIMING(0.1f, 0.12f)) {
                if (!player->walkingBack) {
                    move = MOVE_WALK;
                } else {
                    move = MOVE_WALK_BACK;
                }
                frame = 0.25f;
            }
            break;
        case MOVE_THROW:
        case MOVE_THROW_2:
            if (obj->segment.unk28 > 0.98f) {
                if (player->state == STATE_CROUCH || player->state == STATE_AIM) {
                    move = MOVE_CROUCH_IDLE;
                    frame = 0.0f;
                } else {
                    move = boySelectGroundMove(player);
                    frame = 0.0f;
                }
            }
            break;
        case MOVE_CRAWL_IDLE:
            if (maxSpeed > TIMING(0.1f, 0.12f)) {
                move = MOVE_CRAWL;
                frame = 0.0f;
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
        case MOVE_DUMMY_SHOT:
            if (player->unk1FA == 0) {
                move = boySelectGroundMove(player);
                frame = 0.0f;
            } else if (obj->segment.unk28 < 0.53f && obj->segment.unk28 + animSpeed * updateRate >= 0.53f) {
                gBoyDummyShot = TRUE;
            }
            break;
        case MOVE_CLIMB:
            if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
                move = MOVE_FALL;
                frame = 0.0f;
            }
            break;
        case MOVE_GRAB:
            if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
                move = MOVE_HANG;
                frame = 0.0f;
            }
            break;
        case MOVE_STILL:
            if (!player->transformer && !player->sidekickPad) {
                move = boySelectGroundMove(player);
                frame = 0.0f;
            }
            break;
    }
    objAnimDframe(obj, animSpeed, updateRate);
    charAnimSoundTick(obj, prevFrame, animSpeed);
    boyEmitWaterDroplets(obj, player, prevFrame, animSpeed);
    boySetAnimMove(obj, player, move, frame);
}

/* Moves the player. */
void boyUpdateMovement(Object *obj, BoyPlayer *player, f32 updateRate) {
    f32 x;
    f32 z;
    f32 pad54; // Unused
    f32 pad50; // Unused
    Vec3f velocity;
    f32 temp; // Slope, time temp and speed differences
    f32 sine;
    f32 cosine;
    s32 blocked;
    s16 yaw;
    Vec3s rotation;

#if defined(VERSION_pal)
    obj->segment.unk20 -= (1.0f - player->lift) * (controlchr_gravity * updateRate * 1.2f);
#else
    obj->segment.unk20 -= (1.0f - player->lift) * (controlchr_gravity * updateRate);
#endif
    player->fallSpeed = obj->segment.unk20;
    if (player->state != STATE_CRAWL && player->state != STATE_DEAD) {
        if (player->upZ < 0.0f) {
            temp = -player->upZ - 0.3f;
            if (temp < 0.0f) {
                temp = 0.0f;
            }
            if (temp > 0.1f) {
                temp = 0.1f;
            }
            temp *= 35.0f;
        } else {
            temp = 0.0f;
        }
        player->speed += controlchr_gravity * (player->upZ / (4.0f - temp)) * updateRate;
    }
    player->sideSpeed = 0.0f;
    obj->segment.trans.rotation.x = player->manualYaw;
    if (player->state == STATE_SWIM || (player->state == STATE_JUMP && player->jetFlames)) {
        yaw = player->swimYaw;
    } else {
        yaw = player->manualYaw;
    }
    if (player->halfTurning) {
        yaw = player->halfTurnYaw;
    }
    sine = Sinf(yaw);
    cosine = Cosf(yaw);
    if (player->state != STATE_GRAB) {
        obj->segment.unk1C = player->speed * sine;
        obj->segment.unk24 = player->speed * cosine;
    }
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
    temp = 1.0f / updateRate;
    x = (obj->segment.trans.x_position - player->prevPos.x) * temp;
    z = (obj->segment.trans.z_position - player->prevPos.z) * temp;
    blocked = controlGroundHits(obj, (ControlPlayer *) player, updateRate);
    obj->segment.unk1C = (obj->segment.trans.x_position - player->prevPos.x) * temp;
    obj->segment.unk20 = (obj->segment.trans.y_position - player->prevPos.y) * temp;
    obj->segment.unk24 = (obj->segment.trans.z_position - player->prevPos.z) * temp;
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
        player->pushTime -= (s32) updateRate;
        if (player->pushTime < 0) {
            player->pushTime = 0;
        }
    } else {
        temp = player->speed - velocity.z;
        if (temp > 0.5f) {
            player->speed -= temp - 0.5f;
        }
        if (temp < -0.5f) {
            player->speed -= temp + 0.5f;
        }
        temp = player->sideSpeed - x;
        if (temp > 0.5f) {
            player->sideSpeed -= temp - 0.5f;
        }
        if (temp < -0.5f) {
            player->sideSpeed -= temp + 0.5f;
        }
    }
    if (blocked) {
        if (player->speed < -TIMING(2.0f, 2.4f)) {
            player->speed = -TIMING(2.0f, 2.4f);
        }
        if (player->speed > TIMING(2.0f, 2.4f)) {
            player->speed = TIMING(2.0f, 2.4f);
        }
        if (player->sideSpeed < -TIMING(2.0f, 2.4f)) {
            player->sideSpeed = -TIMING(2.0f, 2.4f);
        }
        if (player->sideSpeed > TIMING(2.0f, 2.4f)) {
            player->sideSpeed = TIMING(2.0f, 2.4f);
        }
        if (player->strafeSpeed < -TIMING(1.75f, 2.1f)) {
            player->strafeSpeed = -TIMING(1.75f, 2.1f);
        }
        if (player->strafeSpeed > TIMING(1.75f, 2.1f)) {
            player->strafeSpeed = TIMING(1.75f, 2.1f);
        }
        player->blocked = TRUE;
    } else {
        player->blocked = FALSE;
    }
}

/* Turns the upper body and the head when the player is not aiming by hand. */
void boyUpdateAutoAimPose(Object *obj, BoyPlayer *player, s32 updateRate) {
    s16 pitch;
    s16 i;
    s16 yaw;

    if (player->state != STATE_DEAD && player->state != STATE_CRAWL) {
        pitch = player->aimPitch - obj->segment.trans.rotation.y;
        if (pitch < -0x2AAA) {
            pitch = -0x2AAA;
        }
        if (pitch > 0x2AAA) {
            pitch = 0x2AAA;
        }
        yaw = player->aimYaw - obj->segment.trans.rotation.x;
        if (yaw < -0x1000) {
            yaw = -0x1000;
        }
        if (yaw > 0x1000) {
            yaw = 0x1000;
        }
    } else {
        pitch = 0;
        yaw = 0;
    }
    for (i = 0; i < updateRate; i++) {
        player->headPitch += (pitch - player->headPitch) >> 2;
        player->headYaw += (yaw - player->headYaw) >> 2;
    }
    if (player->state != STATE_DEAD && player->lookTime > 0) {
        pitch = player->lookPitch;
        player->lookTime -= updateRate;
        LIMIT(pitch, -14563.553f, 14563.553f);
        yaw = player->lookYaw;
        LIMIT(yaw, -3640.8882f, 3640.8882f);
    } else {
        pitch = 0;
        yaw = 0;
    }
    for (i = 0; i < updateRate; i++) {
        player->neckPitch += (pitch - player->neckPitch) >> 4;
        player->neckYaw += (yaw - player->neckYaw) >> 4;
    }
    if (player->armedTime) {
        yaw = player->headYaw;
        pitch = player->headPitch;
        if (player->recoilTime) {
            pitch += (player->recoil * mathSin(player->recoilTime << 12)) >> 8;
        }
        boyPoseAimJoints(pitch, yaw, player->neckPitch, player->neckYaw);
    }
}

/* Turning while swimming, for each unit of speed. */
#if defined(VERSION_pal)
f32 gBoySwimTurnRates[8] = { 0.006f, 0.0299f, 0.0359f, 0.0419f, 0.0478f, 0.0538f, 0.0597f, 0.0597f };
#else
f32 gBoySwimTurnRates[8] = { 0.005f, 0.025f, 0.03f, 0.035f, 0.04f, 0.045f, 0.05f, 0.05f };
#endif
#if defined(VERSION_pal)
f32 gBoySwimYawRates[8] = { 0.012f, 0.018f, 0.024f, 0.0299f, 0.0419f, 0.0538f, 0.0538f, 0.0538f };
#else
f32 gBoySwimYawRates[8] = { 0.01f, 0.015f, 0.02f, 0.025f, 0.035f, 0.045f, 0.045f, 0.045f };
#endif

/* Swimming */
void boyUpdateSwimState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 roll;
    s32 pitch;
    s32 index;
    f32 absSpeed;
    s16 prevYaw;
    f32 turnRate;
    f32 yawRate;

    player->unk540_16 = 0;
    if (!player->inWater || player->waterDepth < 45.0f) {
        player->groundY = obj->segment.trans.y_position;
        player->state = STATE_JUMP;
        player->hoverState = 0;
        player->lift = 0.0f;
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(5.0f, 6.0f), TIMING(3.0f, 3.6f));
    if (controlModeKeys->jump & controlDkeys) {
        player->jumpDelay = 0;
        player->groundY = obj->segment.trans.y_position;
        obj->segment.unk20 += TIMING(12.0f, 13.251f);
        if (obj->segment.unk20 > TIMING(12.0f, 13.251f)) {
            obj->segment.unk20 = TIMING(12.0f, 13.251f);
        }
        boySetAnimMove(obj, player, MOVE_JUMP, 0.0f);
        charSpeak(obj, 0);
    } else {
        obj->segment.unk20 = Powerf(TIMING(0.9f, 0.8812f), updateRate) * obj->segment.unk20;
    }
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    if (player->state == STATE_SWIM) {
        player->unk19E = 1;
        player->lift = player->waterDepth * (1.0f / 48.0f);
        if (player->lift > 1.5f) {
            player->lift = 1.5f;
        }
    }
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    index = absSpeed;
    turnRate = gBoySwimTurnRates[index] + (gBoySwimTurnRates[index + 1] - gBoySwimTurnRates[index]) * (absSpeed - index);
    prevYaw = player->manualYaw;
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(1.0f - turnRate, updateRate));
    player->speed = (1.0f - Powerf(TIMING(0.985f, 0.982f), updateRate)) * (speed - player->speed) + player->speed;
    player->strafeSpeed *= Powerf(TIMING(0.85f, 0.8228f), updateRate);
    if (player->strafeSpeed > -TIMING(0.1f, 0.12f) && player->strafeSpeed < TIMING(0.1f, 0.12f)) {
        player->strafeSpeed = 0.0f;
    }
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    index = absSpeed;
    yawRate = (absSpeed - index) * (gBoySwimYawRates[index + 1] - gBoySwimYawRates[index]) + gBoySwimYawRates[index];
    player->swimYaw = dAngle(player->swimYaw, player->manualYaw, 1.0f - Powerf(1.0f - yawRate, updateRate));
#if defined(VERSION_pal) || defined(VERSION_jpn)
    prevYaw = mathDiffAngle(prevYaw, player->manualYaw);
#else
    prevYaw = player->manualYaw - prevYaw;
#endif
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    roll = prevYaw * 1.5f * absSpeed;
    if (roll < -0x1000) {
        roll = -0x1000;
    }
    if (roll > 0x1000) {
        roll = 0x1000;
    }
    pitch = player->speed * 512.0f;
    if (pitch > 0) {
        pitch = 0;
    }
    if (pitch < -0x2000) {
        pitch = -0x2000;
    }
    player->swimRoll = dAngle(player->swimRoll, roll, 1.0f - Powerf(TIMING(0.925f, 0.9107f), updateRate));
    player->swimPitch = dAngle(player->swimPitch, pitch, 1.0f - Powerf(TIMING(0.925f, 0.9107f), updateRate));
    ADD_JOINT(JOINT_Z(0), player->swimRoll);
    ADD_JOINT(JOINT_X(0), player->swimPitch);
}

/* Dying */
void boyUpdateDeadState(Object *obj, BoyPlayer *player, f32 speed, f32 yaw, f32 updateRate) {
    f32 damping;
    Vec3f *point;
    Object *bubble;
    WaterbubbleEntry entry;
    s32 index;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    s32 pad30; // Unused

    if (numberOfPlayers == 1) {
        mainPauseDisable(10);
    }
    obj->unk4C->unk6 = 0;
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
        obj->segment.unk20 *= Powerf(TIMING(0.8f, 0.7651f), updateRate);
        if (player->drownTime < TIMING(240, 200)) {
            player->drownTime++;
        }
        if (player->bubbleTime <= (s32) updateRate) {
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
            player->bubbleTime -= (s32) updateRate;
        }
    }
    player->fade = 0;
    if (obj->segment.unk28 == 1.0f) {
        controlFrozen(obj, (ControlPlayer *) player);
    }
}

/* Turning around and moving to the edge before hanging from it */
void boyUpdateLedgeReachState(Object *obj, BoyPlayer *player, f32 updateRate) {
    s32 time;
    f32 moveTime;
    s32 rate;

    player->speed = 0.0f;
    player->strafeSpeed = 0.0f;
    player->sideSpeed = 0.0f;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk24 = 0.0f;
    rate = updateRate;
    if (player->ledgeTurnTime > 0) {
        time = player->ledgeTurnTime - (s32) updateRate;
        if (time >= 0) {
            player->manualYaw -= player->ledgeTurn * rate;
            player->ledgeTurnTime -= rate;
        } else if (time < 0) {
            player->manualYaw -= player->ledgeTurn * player->ledgeTurnTime;
            player->ledgeTurnTime = 0;
        }
        if (player->ledgeTurnTime == 0) {
            obj->segment.unk20 = 0.0f;
            player->gravityDisabled = TRUE;
            controlMakeGravity((ControlPlayer *) player);
            boySetAnimMove(obj, player, MOVE_HANG, 0.0f);
        }
    } else if (player->ledgeMoveTime > 0 && player->ledgeTurnTime == 0) {
        time = player->ledgeMoveTime - (s32) updateRate;
        if (time >= 0) {
            player->speed = player->ledgeStepX;
            player->strafeSpeed = player->ledgeStepZ;
            player->ledgeMoveTime -= (s32) updateRate;
        } else if (time < 0 && player->ledgeMoveTime > 0) {
            moveTime = player->ledgeMoveTime;
            player->speed = player->ledgeStepX * moveTime / updateRate;
            player->strafeSpeed = player->ledgeStepZ * moveTime / updateRate;
            player->ledgeMoveTime = 0;
        }
        if (player->ledgeMoveTime == 0) {
            player->gravityDisabled = FALSE;
            controlMakeGravity((ControlPlayer *) player);
        }
    }
    if (player->ledgeHeld == 0) {
        player->gravityDisabled = FALSE;
        controlMakeGravity((ControlPlayer *) player);
        player->groundY = obj->segment.trans.y_position;
        boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
        player->state = STATE_JUMP;
        player->hoverState = 0;
    } else if (player->ledgeMoveTime == 0 && (player->surface->unk5 & player->pointsHit)) {
        player->pushTime = 8;
        player->pushX = Sinf(player->manualYaw) * 2.0f;
        player->pushZ = Cosf(player->manualYaw) * 2.0f;
        boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
        player->hoverState = 0;
    } else if (player->ledgeMoveTime == 0 && (player->surface->unk6 & player->pointsHit)) {
        player->state = STATE_HANG;
    }
}

/* Hanging from an edge */
void boyUpdateHangState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 pad3C; // Unused
    f32 sinYaw;
    f32 sinFacing;
    f32 cosFacing;
    f32 cosYaw;

    player->speed = 0.0f;
    player->sideSpeed = 0.0f;
    player->strafeSpeed = 0.0f;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk24 = 0.0f;
    if (player->surface->unk5 & player->pointsHit) {
        player->pushTime = 8;
        player->pushX = Sinf(player->manualYaw) * 2.0f;
        player->pushZ = Cosf(player->manualYaw) * 2.0f;
        boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
    } else {
        if (speed == 0.0f) {
            player->ledgeMoveTime = 1;
        }
        cosYaw = Cosf(yaw);
        cosFacing = Cosf(player->manualYaw);
        sinFacing = Sinf(player->manualYaw);
        sinYaw = Sinf(yaw);
        if ((player->ledgeMoveTime && speed > 2.0f && sinYaw * sinFacing + cosFacing * cosYaw > 0.9f) || (controlModeKeys->jump & controlDkeys)) {
            obj->segment.unk20 = sqrtf(2.0f * controlchr_gravity * (player->ledgeY - obj->segment.trans.y_position)) +
                                 (1.0f + 0.5f * controlchr_gravity * updateRate);
            player->speed = -1.0f;
            boySetAnimMove(obj, player, MOVE_CLIMB, 0.0f);
            player->state = STATE_CLIMB;
        } else if ((player->ledgeMoveTime && speed > 2.0f && sinYaw * sinFacing + cosFacing * cosYaw < -0.9f) ||
                   (controlModeKeys->crouch & controlDkeys) || !(player->surface->unk6 & player->pointsHit)) {
            player->groundY = obj->segment.trans.y_position;
            boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    }
}

/* Climbing over the edge */
void boyUpdateClimbState(Object *obj, BoyPlayer *player, f32 updateRate) {
    if (player->surface->unk5 & player->pointsHit) {
        boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
    }
}

/* Moving to an edge caught during a jump */
void boyUpdateLedgeGrabState(Object *obj, BoyPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 time;
    f32 moveTime;
    s32 rate;

    rate = updateRate;
    player->speed = 0.0f;
    player->sideSpeed = 0.0f;
    player->strafeSpeed = 0.0f;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk24 = 0.0f;
    if (OBJ_ANIM(obj) != MOVE_HANG) {
        boySetAnimMove(obj, player, MOVE_HANG, 0.0f);
    }
    if (player->ledgeMoveTime != 0) {
        time = player->ledgeMoveTime - (s32) updateRate;
        if (time >= 0) {
            obj->segment.unk1C = player->ledgeStepX;
            obj->segment.unk24 = player->ledgeStepZ;
            player->manualYaw -= player->ledgeTurn * rate;
            player->ledgeMoveTime -= rate;
        } else if (time < 0 && player->ledgeMoveTime > 0) {
            moveTime = player->ledgeMoveTime;
            obj->segment.unk1C = player->ledgeStepX * moveTime / updateRate;
            obj->segment.unk24 = player->ledgeStepZ * moveTime / updateRate;
            player->manualYaw -= player->ledgeTurn * player->ledgeMoveTime;
            player->ledgeMoveTime = 0;
        }
    } else if (player->ledgeMoveTime == 0) {
        if (player->surface->unk6 & player->pointsHit) {
            boySetAnimMove(obj, player, MOVE_GRAB, 0.0f);
            player->state = STATE_HANG;
            player->groundY = player->ledgeY;
            obj->segment.unk20 = 0.0f;
            player->jetFlames = 0;
            player->burnTime = 0;
            player->lift = 0.0f;
        } else if (player->surface->unk5 & player->pointsHit) {
            player->state = STATE_WALK;
            boySetAnimMove(obj, player, boySelectGroundMove(player), 0.0f);
        } else if (player->points[3].y < player->ledgeY || player->headHit) {
            player->groundY = obj->segment.trans.y_position;
            boySetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    }
}
