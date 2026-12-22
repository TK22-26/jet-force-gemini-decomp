// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlPlatform rl_controlPlatform
#define controlAttitude rl_controlAttitude
#define controlSquashCheckPrior rl_controlSquashCheckPrior
#define multiPlayerGame rl_multiPlayerGame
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
#define Powerf rl_Powerf
#define trackPolyHeight rl_trackPolyHeight
#define invulnerabilityCheat rl_invulnerabilityCheat
#define amTunePlay rl_amTunePlay
#define objEnsureNotTargetted rl_objEnsureNotTargetted
#define controlKeys rl_controlKeys
#define controlDkeys rl_controlDkeys
#define controlEmptyPlayersHand rl_controlEmptyPlayersHand
#define controlClearAimlocks rl_controlClearAimlocks
#define controlUpdateBreathing rl_controlUpdateBreathing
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
#define amSndPlay rl_amSndPlay
#define charSpeak rl_charSpeak
#define objAnimSetMove rl_objAnimSetMove
#define hitPlayerKilledPlayer rl_hitPlayerKilledPlayer
#define invincibilityShieldTransform rl_invincibilityShieldTransform
#define deformedchars rl_deformedchars
#define levelGetLevel rl_levelGetLevel
#define amSndStop rl_amSndStop
#define modGenAnimMatrices rl_modGenAnimMatrices
#define objMakeGunMtx rl_objMakeGunMtx
#define lightObject rl_lightObject
#define controlUpdateWeapon rl_controlUpdateWeapon
#define controlThrowWeapon rl_controlThrowWeapon
#define objAnimSetFrame rl_objAnimSetFrame
#define controlFireDummyShot rl_controlFireDummyShot
#define controlUpdateJetFlames rl_controlUpdateJetFlames
#define wakeUpdateRipple rl_wakeUpdateRipple
#define partUpdateTriggers rl_partUpdateTriggers
#define controlSetRumble rl_controlSetRumble
#define blinkMode rl_blinkMode
#define texAnimateTexture rl_texAnimateTexture
#define amSndPlayXYZ rl_amSndPlayXYZ
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define dropletAdd rl_dropletAdd
#define dropletUpdate rl_dropletUpdate
#define amSndSetVol rl_amSndSetVol
#define objSetupObject rl_objSetupObject
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define mathSin rl_mathSin
#define fxNightVisionSkip rl_fxNightVisionSkip
#define frontFlashScreen rl_frontFlashScreen
#define lobbycamInuse rl_lobbycamInuse
#define staticcamInuse rl_staticcamInuse
#define controlWalkingBack rl_controlWalkingBack
#define controlHalfTurn rl_controlHalfTurn
#define frontGetTargetControl rl_frontGetTargetControl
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

/* GirlPlayer::state */
#define STATE_WALK 0
#define STATE_CROUCH 1
#define STATE_CRAWL 2
#define STATE_JUMP 3
#define STATE_SWIM 4
#define STATE_AIM 5
#define STATE_LEDGE_REACH 6
#define STATE_CLIMB 7
#define STATE_HANG 8
#define STATE_DEAD 10
#define STATE_AIM_MOVE 11
#define STATE_LEDGE_GRAB 12

/* How the girl moves sideways. She rolls out of the way unless she stands. */
#define STANCE_WALK 0
#define STANCE_CROUCH 1
#define STANCE_CRAWL 2

#define CHARACTER_GIRL 0
#define CHARACTER_GIRL_JET 4 // With the jet pack

/* Entries of gGirlMoves. */
#define MOVE_WALK 0
#define MOVE_JOG 1
#define MOVE_RUN 2
#define MOVE_WALK_BACK 3
#define MOVE_CRAWL 4
#define MOVE_CHARGE_JUMP 5
#define MOVE_JUMP 6
#define MOVE_JUMP_BACK 7
#define MOVE_CLIMB_UP 8
#define MOVE_STRAFE_LEFT 9
#define MOVE_STRAFE_RIGHT 10
#define MOVE_ROLL_RIGHT 11
#define MOVE_CRAWL_ROLL_RIGHT 12
#define MOVE_CROUCH_DOWN 13
#define MOVE_CROUCH 14
#define MOVE_SKID 15
#define MOVE_IDLE 16
#define MOVE_IDLE_LAST 21
#define MOVE_THROW 22
#define MOVE_CRAWL_IDLE 23
#define MOVE_DIE 24
#define MOVE_FALL 25
#define MOVE_LAND 26
#define MOVE_CROUCH_ARMED 34
#define MOVE_HANG 35
#define MOVE_LEDGE_JUMP 36
#define MOVE_HANG_START 37
#define MOVE_SWIM_IDLE 44
#define MOVE_SWIM_FORWARD 45
#define MOVE_FLY 46
#define MOVE_STILL 47
#define MOVE_DUMMY_SHOT 48
#define MOVE_THROW_2 49
#define MOVE_ROLL_LEFT 50
#define MOVE_CRAWL_ROLL_LEFT 51
#define MOVE_SWIM_UNDER 52

/* The list of joint rotations holds pairs of a key and an angle. */
#define JOINT_X(joint) ((joint) * 6)
#define JOINT_Y(joint) ((joint) * 6 + 2)
#define JOINT_Z(joint) ((joint) * 6 + 4)
#define JOINT_LIST_END 0x1000
#define JOINT_SCALE 0x4000
#define ADD_JOINT(key, value)   \
    {                           \
        *gGirlJointList = key;   \
        gGirlJointList++;        \
        *gGirlJointList = value; \
        gGirlJointList++;        \
    }

/* Constant for 60 frames per second, and for 50 in the European version. */
#ifdef VERSION_pal
#define TIMING(ntsc, pal) pal
#else
#define TIMING(ntsc, pal) ntsc
#endif

#define TEXTURE_STATE_INDEX 0xFF
#define TEXTURE_STATE_BLINK 0x20000

/* Point of the player tested against the track. Same layout as ControlPoint in charControl.c. */
typedef struct GirlPoint {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
    /* 0x11 */ u8 rotates;
} GirlPoint;

/* Same layout as ControlSurface in charControl.c. Size: 0x14 bytes. */
typedef struct GirlSurface {
    /* 0x00 */ GirlPoint **points;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5; // Points that count as standing on the ground
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ s32 time;
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 radius;
} GirlSurface;

/* Animations for one move. */
typedef struct GirlMove {
    /* 0x00 */ u8 anim;
    /* 0x01 */ u8 armedAnim;
    /* 0x02 */ u8 heavyAnim;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 unk4;
} GirlMove;

/* Same layout as LedgeDef in charControl.c. */
typedef struct GirlLedge {
    /* 0x00 */ f32 maxSpeed;
    /* 0x04 */ f32 maxSideSpeed;
    /* 0x08 */ f32 distance;
    /* 0x0C */ f32 endDistance;
    /* 0x10 */ f32 height;
    /* 0x14 */ s32 turnTime;
    /* 0x18 */ s32 moveTime;
} GirlLedge;

/* Same layout as MoodEvent in charControl.c. Size: 0x20 bytes. */
typedef struct GirlMoodEvent {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} GirlMoodEvent;

/* Follows the mood events here and in charControl.c. Size: 0x10 bytes. */
typedef struct GirlUnkParams {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} GirlUnkParams;

/* The dog controls' view of ControlPlayer, which pads some of these fields. */
typedef struct GirlPlayer {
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
    /* 0x0D8 */ u8 padD8[0xE8 - 0xD8];
    /* 0x0E8 */ SoundMask *surfaceSound;
    /* 0x0EC */ SoundMask *dripSound;
    /* 0x0F0 */ u8 padF0[0x104 - 0xF0];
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
    /* 0x12E */ s8 breathTime;
    /* 0x12F */ u8 breathStarted;
    /* 0x130 */ u8 pad130[0x138 - 0x130];
    /* 0x138 */ f32 swimBlend; // Moves the depths the girl swims at, see gGirlSwimDepth
    /* 0x13C */ s16 halfTurnYaw;
    /* 0x13E */ u8 halfTurning;
    /* 0x13F */ u8 pad13F[0x148 - 0x13F];
    /* 0x148 */ s8 hurtTime;
    /* 0x149 */ s8 pushTime;
    /* 0x14A */ s8 jetFlames; // One bit per jet flame
    /* 0x14B */ s8 burnTime;
    /* 0x14C */ ControlLedge ledge;
    /* 0x16C */ Object *ledgeObj;
    /* 0x170 */ f32 ledgeStepX;
    /* 0x174 */ f32 ledgeStepZ;
    /* 0x178 */ f32 ledgeY;
    /* 0x17C */ s16 ledgeTurn;
    /* 0x17E */ s16 ledgePitch;
    /* 0x180 */ s16 ledgeRoll;
    /* 0x182 */ s16 ledgeYaw;
    /* 0x184 */ s8 ledgeTime;
    /* 0x185 */ s8 airTime;
    /* 0x186 */ s8 unk186;
    /* 0x187 */ u8 pad187;
    /* 0x188 */ u8 unk188;
    /* 0x189 */ s8 unk189;
    /* 0x18A */ u8 drownTime;
    /* 0x18B */ s8 bubbleTime;
    /* 0x18C */ u8 pad18C[0x190 - 0x18C];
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
    /* 0x1FB */ u8 underCeiling;
    /* 0x1FC */ u8 pad1FC[0x240 - 0x1FC];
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
    /* 0x360 */ GirlSurface *surface;
    /* 0x364 */ u8 pad364[0x4AC - 0x364];
    /* 0x4AC */ f32 handY; // unk484[3].y in ControlPlayer
    /* 0x4B0 */ u8 pad4B0[0x510 - 0x4B0];
    /* 0x510 */ Object *platform; // Object the player stands on
    /* 0x514 */ u8 pad514[0x520 - 0x514];
    /* 0x520 */ s32 surfaceFlags; // Batch flags under any point
    /* 0x524 */ u8 pad524[0x532 - 0x524];
    /* 0x532 */ u8 pointsHit; // One bit per point
    /* 0x533 */ u8 prevPointsHit;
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
    /* 0x584 */ s8 rolling; // 1 = left, 2 = right, 3 and 4 while crawling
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
    /* 0x5C4 */ f32 prevHeadY;
    /* 0x5C8 */ s16 invulnerableTime;
    /* 0x5CA */ s16 wetTime;
    /* 0x5CC */ Object *unk5CC;
    /* 0x5D0 */ u8 pad5D0[0x5D8 - 0x5D0];
    /* 0x5D8 */ SoundHandle engineSound;
    /* 0x5DC */ SoundHandle landSound;
    /* 0x5E0 */ u8 pad5E0[0x5EC - 0x5E0];
    /* 0x5EC */ u8 engineStopping;
    /* 0x5ED */ u8 engineVolume;
    /* 0x5EE */ u8 unk5EE;
} GirlPlayer;

/* Same layout as ControlModeKeys in charControl.c. */
typedef struct GirlModeKeys {
    /* 0x00 */ s32 fire;
    /* 0x04 */ s32 nextWeapon;
    /* 0x08 */ s32 previousWeapon;
    /* 0x0C */ s32 jump;
    /* 0x10 */ s32 crouch;
    /* 0x14 */ s32 strafeLeft;
    /* 0x18 */ s32 strafeRight;
    /* 0x1C */ s32 zoomIn;
    /* 0x20 */ s32 zoomOut;
} GirlModeKeys;

/* Entry of weaponTable. Same layout as WeaponDef in charControl.c. Size: 0x30 bytes. */
typedef struct GirlWeaponDef {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 range;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 yawAngle;
    /* 0x18 */ f32 pitchAngle;
    /* 0x1C */ f32 lockYawAngle;
    /* 0x20 */ f32 lockPitchAngle;
    /* 0x24 */ u8 pad24[0x30 - 0x24];
} GirlWeaponDef;

/* Same layout as HitSphere in hit.c. Size: 0x34 bytes. */
typedef struct GirlHitSphere {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
    /* 0x0C */ u8 padC[0x34 - 0xC];
} GirlHitSphere;

/* Same layout as ObjectShadow in objects.c. */
typedef struct GirlShadow {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ u8 unkE;
} GirlShadow;

/* Same layout as Wake and WakeRipple in fx.c. */
typedef struct GirlWake {
    /* 0x00 */ u8 flags;
} GirlWake;

typedef struct GirlRipple {
    /* 0x00 */ u8 pad0[0x75];
    /* 0x75 */ u8 visible;
    /* 0x76 */ u8 pad76[0x80 - 0x76];
    /* 0x80 */ f32 height;
    /* 0x84 */ GirlWake *wake;
} GirlRipple;

typedef struct GirlLevel {
    /* 0x00 */ u8 pad0[0xE0];
    /* 0xE0 */ u8 unkE0;
    /* 0xE1 */ u8 padE1;
    /* 0xE2 */ u8 groundType;
} GirlLevel;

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
#define OBJ_SHADOW(obj) (*(GirlShadow **) &(obj)->pad4C[0])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])
#define OBJ_RIPPLE(obj) (*(GirlRipple **) &(obj)->pad4C[8])
#define OBJ_BLINK_MODE(obj) ((obj)->pad8C[0x13])

extern u8 invulnerabilityCheat;
extern u8 allweaponsCheat;
extern GirlModeKeys *controlModeKeys;
extern GirlWeaponDef weaponTable[];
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
void dropletUpdate(void *droplet, s32 updateRate);
void fxNightVisionSkip(void);
void frontFlashScreen(Gfx **gfx, s32 player, s32 effect);
void camSetZoom(s32 camNo, f32 zoom);
s32 mathSin(s16 angle);
void controlAttitude(Object *obj, ControlPlayer *player, f32 updateRate);
void controlUpdateBreathing(ControlPlayer *player, f32 updateRate);
void controlHangOK(Object *obj, ControlPlayer *player, f32 speed, f32 angle, f32 updateRate, GirlLedge *def);
void controlGrabOK(Object *obj, ControlPlayer *player, f32 speed, s16 angle, f32 updateRate, GirlLedge *def);
void controlFireDummyShot(Object *obj, ControlPlayer *player);
void controlSetTransition(Object *obj, ControlPlayer *player, GirlSurface *surfaces, u8 index);
s32 controlCeiling(f32 x, f32 y, f32 z, f32 height, f32 radius);
f32 controlMakeV(f32 from, f32 to, f32 *table, f32 time);
s32 objAnimSetFrame(Object *obj, f32 frame);
extern u8 deformedchars;
s32 girlCanFire(Object *obj, GirlPlayer *player);
extern s32 rl_girlCanFire(Object *obj, GirlPlayer *player); // Also called through the import table

void girlAnimateTextures(ObjectModel_JFG *model, ModelInstance_JFG *modInst, GirlPlayer *player, s32 updateRate);
void girlUpdateSurfacingEffects(Object *obj, GirlPlayer *player, s32 updateRate);
void girlSplashIntoWater(Object *obj, GirlPlayer *player, s32 updateRate);
void girlEmitFootstepDroplets(Object *obj, GirlPlayer *player, f32 prevFrame, f32 speed);
void girlUpdateHitReactions(Object *obj, GirlPlayer *player, s32 updateRate);
void girlUpdateWalkState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlUpdateCrouchState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlUpdateCrawlState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlUpdateJumpState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlPoseAimJoints(s16 pitch, s16 yaw, s16 headPitch, s16 headYaw);
void girlUpdateCrouchAimState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlUpdateAimMoveState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlUpdateHipYaw(Object *obj, GirlPlayer *player, s32 updateRate);
#if defined(VERSION_pal) || defined(VERSION_jpn)
void girlUpdateStrafeAndRoll(Object *obj, GirlPlayer *player, s32 stance, f32 speed, f32 updateRate);
#else
void girlUpdateStrafeAndRoll(Object *obj, GirlPlayer *player, s32 stance, f32 updateRate);
#endif
s32 girlSelectGroundMove(GirlPlayer *player);
void girlSetAnimMove(Object *obj, GirlPlayer *player, s32 move, f32 frame);
void girlUpdateAnimation(Object *obj, GirlPlayer *player, f32 speed, f32 updateRate);
void girlUpdateMovement(Object *obj, GirlPlayer *player, f32 updateRate);
void girlUpdateAutoAimPose(Object *obj, GirlPlayer *player, s32 updateRate);
void girlUpdateLedgeReachState(Object *obj, GirlPlayer *player, f32 updateRate);
void girlUpdateHangState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlUpdateClimbState(Object *obj, GirlPlayer *player, f32 updateRate);
void girlUpdateSwimDepths(GirlPlayer *player);
void girlUpdateSwimState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void girlEmitBreathBubble(Object *obj, GirlPlayer *player, f32 x, f32 y, f32 z, s32 updateRate);
void girlUpdateDeadState(Object *obj, GirlPlayer *player, f32 speed, f32 yaw, f32 updateRate);
void girlUpdateLedgeGrabState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate);

GirlPoint gGirlPoints[23] = {
    { { 0.0f, 13.0f, 0.0f }, 13.0f, 2, TRUE },
    { { 0.0f, 26.0f, 0.0f }, 13.0f, 8, TRUE },
    { { 0.0f, 39.0f, 0.0f }, 13.0f, 8, TRUE },
    { { 0.0f, 50.0f, 0.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 30.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 30.0f, -30.0f }, 8.0f, 8, TRUE },
    { { 35.0f, 30.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 13.0f, 13.0f }, 13.0f, 2, TRUE },
    { { 0.0f, 13.0f, -13.0f }, 13.0f, 2, TRUE },
    { { 0.0f, 10.0f, 0.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 13.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 26.0f, 0.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 26.0f, -30.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 13.0f, 7.0f }, 13.0f, 2, TRUE },
    { { 0.0f, 26.0f, 7.0f }, 13.0f, 8, TRUE },
    { { 0.0f, 39.0f, 7.0f }, 13.0f, 8, TRUE },
    { { 0.0f, 50.0f, -10.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 30.0f, 7.0f }, 8.0f, 8, TRUE },
    { { 0.0f, 13.0f, 7.0f }, 13.0f, 0x80, TRUE },
    { { 0.0f, 13.0f, 13.0f }, 13.0f, 0x80, TRUE },
    { { 0.0f, 13.0f, -13.0f }, 13.0f, 0x80, TRUE },
    { { 0.0f, 10.0f, 0.0f }, 3.0f, 4, TRUE },
    { { 0.0f, 13.0f, 0.0f }, 8.0f, 8, TRUE },
};

GirlPoint *gGirlPointLists[8][5] = {
    { &gGirlPoints[0], &gGirlPoints[1], &gGirlPoints[2], &gGirlPoints[3], &gGirlPoints[4] },
    { &gGirlPoints[0], &gGirlPoints[7], &gGirlPoints[8], &gGirlPoints[9], &gGirlPoints[10] },
    { &gGirlPoints[0], &gGirlPoints[1], &gGirlPoints[1], &gGirlPoints[9], &gGirlPoints[11] },
    { &gGirlPoints[0], &gGirlPoints[1], &gGirlPoints[2], &gGirlPoints[3], &gGirlPoints[5] },
    { &gGirlPoints[0], &gGirlPoints[1], &gGirlPoints[1], &gGirlPoints[9], &gGirlPoints[12] },
    { &gGirlPoints[13], &gGirlPoints[14], &gGirlPoints[15], &gGirlPoints[16], &gGirlPoints[17] },
    { &gGirlPoints[18], &gGirlPoints[19], &gGirlPoints[20], &gGirlPoints[21], &gGirlPoints[22] },
    { &gGirlPoints[0], &gGirlPoints[1], &gGirlPoints[2], &gGirlPoints[3], &gGirlPoints[6] },
};

GirlSurface gGirlSurfaces[9] = {
    { gGirlPointLists[0], 24, 1, 8, 22, 5, 52.0f, 13.0f },
    { gGirlPointLists[1], 24, 7, 8, 16, 5, 26.0f, 52.0f },
    { gGirlPointLists[2], 28, 1, 8, 22, 5, 39.0f, 13.0f },
    { gGirlPointLists[3], 8, 1, 8, 22, 5, 52.0f, 45.0f },
    { gGirlPointLists[4], 12, 1, 8, 22, 5, 39.0f, 45.0f },
    { gGirlPointLists[5], 16, 1, 8, 22, 1, 52.0f, 20.0f },
    { gGirlPointLists[6], 24, 7, 8, 16, 16, 52.0f, 52.0f },
    { gGirlPointLists[0], 24, 1, 8, 22, 16, 52.0f, 13.0f },
    { gGirlPointLists[7], 8, 1, 8, 22, 5, 52.0f, 45.0f },
};

GirlMove gGirlMoves[53] = {
    { 0, 29, 38, 0, 3 }, { 1, 30, 39, 0, 3 }, { 2, 31, 40, 0, 3 }, { 3, 27, 41, 0, 3 }, { 4, 4, 4, 1, 1 },
    { 5, 5, 5, 0, 0 }, { 6, 6, 6, 0, 0 }, { 7, 7, 7, 0, 0 }, { 8, 8, 8, 0, 3 }, { 9, 32, 42, 0, 3 },
    { 10, 33, 43, 0, 3 }, { 11, 11, 11, 2, 4 }, { 12, 12, 12, 1, 1 }, { 13, 13, 13, 2, 4 }, { 14, 34, 14, 2, 4 },
    { 15, 15, 15, 0, 3 }, { 16, 28, 16, 0, 3 }, { 17, 28, 17, 0, 3 }, { 16, 28, 18, 0, 3 }, { 16, 28, 16, 0, 3 },
    { 17, 28, 17, 0, 3 }, { 16, 28, 16, 0, 3 }, { 22, 22, 22, 8, 8 }, { 23, 23, 23, 1, 1 }, { 24, 24, 24, 1, 1 },
    { 25, 25, 25, 0, 0 }, { 26, 26, 26, 0, 0 }, { 3, 27, 41, 0, 3 }, { 16, 28, 21, 0, 3 }, { 0, 29, 38, 0, 3 },
    { 1, 30, 39, 0, 3 }, { 2, 31, 40, 0, 3 }, { 9, 32, 42, 0, 3 }, { 10, 33, 43, 0, 3 }, { 14, 34, 14, 2, 4 },
    { 35, 35, 35, 5, 5 }, { 36, 36, 36, 5, 5 }, { 37, 37, 37, 5, 5 }, { 0, 29, 38, 0, 3 }, { 1, 30, 39, 0, 3 },
    { 2, 31, 40, 0, 3 }, { 3, 27, 41, 0, 3 }, { 9, 32, 42, 0, 3 }, { 10, 33, 43, 0, 3 }, { 44, 44, 44, 7, 7 },
    { 45, 45, 45, 6, 6 }, { 46, 46, 46, 0, 3 }, { 47, 47, 47, 0, 0 }, { 48, 48, 48, 0, 0 }, { 49, 49, 49, 3, 3 },
    { 50, 50, 50, 2, 4 }, { 51, 51, 51, 1, 1 }, { 52, 52, 52, 6, 6 },
};

/* Speed of each animation. */
f32 gGirlAnimSpeeds[53] = {
#ifdef VERSION_pal
    0.014f, 0.011f, 0.008f, 0.014f, 0.014f, 0.0144f, 0.024f, 0.018f, 0.04f, 0.0115f,
    0.0115f, 0.024f, 0.0336f, 0.024f, 0.006f, 0.03f, 0.006f, 0.009f, 0.006f, 0.006f,
    0.006f, 0.006f, 0.021f, 0.006f, 0.012f, 0.012f, 0.04f, 0.014f, 0.006f, 0.014f,
    0.011f, 0.0085f, 0.0115f, 0.0115f, 0.006f, 0.0168f, 0.042f, 0.024f, 0.014f, 0.011f,
    0.0085f, 0.014f, 0.0115f, 0.0115f, 0.0072f, 0.006f, 0.012f, 0.012f, 0.0036f, 0.024f,
    0.024f, 0.0336f, 0.0072f,
#else
    0.014f, 0.011f, 0.008f, 0.014f, 0.014f, 0.012f, 0.02f, 0.015f, 0.0334f, 0.0115f,
    0.0115f, 0.02f, 0.028f, 0.02f, 0.005f, 0.025f, 0.005f, 0.0075f, 0.005f, 0.005f,
    0.005f, 0.005f, 0.0175f, 0.005f, 0.01f, 0.01f, 0.0334f, 0.014f, 0.005f, 0.014f,
    0.011f, 0.0085f, 0.0115f, 0.0115f, 0.005f, 0.014f, 0.035f, 0.02f, 0.014f, 0.011f,
    0.0085f, 0.014f, 0.0115f, 0.0115f, 0.006f, 0.006f, 0.01f, 0.01f, 0.003f, 0.02f,
    0.02f, 0.028f, 0.006f,
#endif
};

GirlLedge gGirlLedge = { TIMING(1.75f, 2.1f), TIMING(2.5f, 3.0f), 7.0f, 20.0f, 47.0f, 5, 5 };

/* Object::unk84 flags for each ground type. */
s32 gGirlSkidTriggers[3] = { 2, 4, 2 };
s32 gGirlLandTriggers[3] = { 8, 16, 64 };

GirlMoodEvent gGirlMoodEvents[13] = {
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

GirlUnkParams D_overlay_15_000084E4[19] = {
    { 0.004f, 0.8f, 0, 0 }, { 0.007f, 0.85f, 0, 0 }, { 0.01f, 0.85f, 0, 0 }, { 0.004f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 }, { 0.01f, 0.5f, 0, 0 }, { 0.01f, 0.5f, 0, 0 }, { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 }, { 0.01f, 0.5f, 0, 0 }, { 0.004f, 0.5f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.84f, 0, 0 }, { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },
};


s32 gGirlRumbleTime;
s32 gGirlRumbleStrength;
s16 *gGirlJointList;
s16 gGirlThrowTime; // GirlPlayer::throwTime at the start of the update
s16 gGirlDummyShot;
s32 gGirlMoveChanges;
f32 gGirlSpeedScale; // Speed for each unit of the control stick
f32 gGirlSurfaceDepth;
f32 gGirlSwimDepth;
f32 gGirlDiveDepth;
f32 gGirlBreatheDepth;

#define LIMIT(value, low, high) { if ((value) < (low)) { (value) = (low); } if ((value) > (high)) { (value) = (high); } }
#define SET_VECTOR(vector, vx, vy, vz) (vector).x = (vx); (vector).y = (vy); (vector).z = (vz)

void girlControl(Object *obj, s32 updateRate) {
    s32 swimming;
    s32 thrown;
    f32 speed;
    f32 height;
    f32 scaleY;
    Vec3f up;
    s32 pad172; // Unused
    s16 yaw;
    Vec3s rotation;
    s32 waterFlags;
    GirlWake *wake;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    MultiCharacter *character;
    GirlPlayer *player;
    GirlWeaponDef *def;
    s32 weapon;
    s32 i;
    Game *game;

    gGirlMoveChanges = 0;
    player = (GirlPlayer *) obj->racer;
    obj->unk84 = 0;
    gGirlJointList = player->jointList;
    gGirlDummyShot = FALSE;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    if (player->state != STATE_JUMP) {
        player->landState = STATE_WALK;
    }
    player->unk19E = 0;
    player->unk11E = 0;
    player->lean = 0;
    gGirlRumbleTime = 0;
    gGirlRumbleStrength = 0;
    if (player->state == STATE_LEDGE_REACH || player->state == STATE_HANG || player->state == STATE_CLIMB ||
        player->state == STATE_LEDGE_GRAB) {
        player->platform = player->ledgeObj;
    } else {
        player->ledgeObj = NULL;
    }
    controlPlatform(obj, (ControlPlayer *) player, updateRate);
    controlAttitude(obj, (ControlPlayer *) player, updateRate);
    controlSquashCheckPrior(obj, (ControlPlayer *) player, updateRate);
    gGirlSpeedScale = TIMING(0.0625f, 0.075f);
    if (multiPlayerGame) {
        if (player->unk189 == 2) {
            gGirlSpeedScale = TIMING(0.075f, 0.09f);
        } else if (player->unk189 >= 4) {
            gGirlSpeedScale = TIMING(0.05f, 0.06f);
        }
    }
    gGirlThrowTime = player->throwTime;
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
            girlSetAnimMove(obj, player, MOVE_STILL, 0.0f);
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
    speed *= gGirlSpeedScale;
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
            girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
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
            girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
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
    girlUpdateSwimDepths(player);
    if (player->state != STATE_SWIM || OBJ_ANIM(obj) != MOVE_SWIM_FORWARD) {
        player->swimBlend =
            (1.0f - Powerf(TIMING(0.925f, 0.911f), updateRate)) * (0.0f - player->swimBlend) + player->swimBlend;
    } else {
        player->swimBlend =
            (1.0f - Powerf(TIMING(0.925f, 0.911f), updateRate)) * (1.0f - player->swimBlend) + player->swimBlend;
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
            girlSplashIntoWater(obj, player, updateRate);
        }
        if (player->waterDepth > gGirlSwimDepth) {
            swimming = TRUE;
        }
    } else {
        player->inWater = FALSE;
        player->waterDepth = 0.0f;
    }
    if ((player->state < STATE_SWIM || player->state == STATE_AIM_MOVE || player->state == STATE_AIM) && swimming) {
        player->state = STATE_SWIM;
        player->swimYaw = player->manualYaw;
        player->swimPitch = 0;
        player->swimRoll = 0;
        player->unk540_31 = FALSE;
        player->unk53D = 0;
        player->unk538 = 0;
        if (player->speed > -0.5f && player->speed < 0.5f) {
            girlSetAnimMove(obj, player, MOVE_SWIM_IDLE, 0.0f);
        } else {
            girlSetAnimMove(obj, player, MOVE_SWIM_FORWARD, 0.0f);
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
            girlSetAnimMove(obj, player, MOVE_DIE, 0.0f);
        }
    }
    if (player->state != STATE_WALK && player->state != STATE_CRAWL) {
        player->halfTurning = FALSE;
        if (player->state != STATE_CROUCH) {
            player->skidTime = 0;
        }
    }
    controlUpdateBreathing((ControlPlayer *) player, updateRate);
    switch (player->state) {
        case STATE_WALK:
            girlUpdateWalkState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CROUCH:
            girlUpdateCrouchState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CRAWL:
            girlUpdateCrawlState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_JUMP:
            girlUpdateJumpState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM:
            girlUpdateCrouchAimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_LEDGE_REACH:
            girlUpdateLedgeReachState(obj, player, updateRate);
            break;
        case STATE_HANG:
            girlUpdateHangState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_CLIMB:
            girlUpdateClimbState(obj, player, updateRate);
            break;
        case STATE_SWIM:
            girlUpdateSwimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_DEAD:
            girlUpdateDeadState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM_MOVE:
            girlUpdateAimMoveState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_LEDGE_GRAB:
            girlUpdateLedgeGrabState(obj, player, speed, yaw, updateRate);
            break;
    }
    if (player->state != STATE_JUMP && player->jetFlames) {
        if (player->state != STATE_DEAD && player->state != STATE_SWIM && player->burnTime <= 0) {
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
    girlUpdateAnimation(obj, player, speed, updateRate);
    girlUpdateMovement(obj, player, updateRate);
    controlSquashCheckPost(obj, (ControlPlayer *) player, updateRate);
    if (player->unk189 < 4) {
        if (player->state == STATE_WALK || player->state == STATE_AIM || player->state == STATE_AIM_MOVE) {
            controlHangOK(obj, (ControlPlayer *) player, speed, yaw, updateRate, &gGirlLedge);
        } else if (player->state == STATE_JUMP) {
            controlGrabOK(obj, (ControlPlayer *) player, speed, yaw, updateRate, &gGirlLedge);
        }
    }
    if ((player->surfaceFlags & 0x8000) && player->state != STATE_DEAD && player->invulnerableTime == 0) {
        amSndPlay(0x214, &player->splashSound);
        charSpeak(obj, 3);
        obj->unk4C->unk6 -= 0x900;
        if (obj->unk4C->unk6 >= 0) {
            player->state = STATE_JUMP;
            obj->segment.unk20 = TIMING(6.0f, 6.6255f);
            player->lift = 0.7f;
            player->burnTime = 60;
            player->jumpDelay = 0;
            player->groundY = obj->segment.trans.y_position;
            gGirlRumbleTime |= 1;
            gGirlRumbleStrength |= 1;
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
        player->state != STATE_HANG && player->state != STATE_LEDGE_GRAB && player->state != STATE_LEDGE_REACH &&
        player->state != STATE_CLIMB) {
        girlUpdateAutoAimPose(obj, player, updateRate);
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
    girlUpdateHitReactions(obj, player, updateRate);
    if (player->unk540_6) {
        ADD_JOINT(JOINT_SCALE | JOINT_X(8), 0x20);
        ADD_JOINT(JOINT_SCALE | JOINT_Y(8), 0x20);
        ADD_JOINT(JOINT_SCALE | JOINT_Z(8), 0x20);
    }
    girlUpdateHipYaw(obj, player, updateRate);
    if (deformedchars && player->unk189 != 2) {
        s32 k;
        s32 joints[6] = { 0, 6, 9, 10, 18, 23 };
        f32 scales[6] = { 0.8f, 1.55f, 1.55f, 1.55f, 1.55f, 1.55f };

        k = 5;
        do {
            ADD_JOINT(JOINT_X(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
            ADD_JOINT(JOINT_Y(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
            ADD_JOINT(JOINT_Z(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
        } while (k--);
    }
    *gGirlJointList = JOINT_LIST_END;
    gGirlJointList++;
    if (player->skidTime ||
        (player->unk188 && (player->pointsHit & player->surface->unk5) &&
         (obj->segment.unk1C < -1.0f || obj->segment.unk1C > 1.0f || obj->segment.unk24 < -1.0f ||
          obj->segment.unk24 > 1.0f))) {
        obj->unk84 |= gGirlSkidTriggers[((GirlLevel *) levelGetLevel())->groundType];
        if (player->skidSound == NULL) {
            amSndPlay(28, &player->skidSound);
        }
    } else {
        obj->unk84 &= ~6;
        if (player->skidSound != NULL) {
            amSndStop(player->skidSound);
        }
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
            girlAnimateTextures(model, modInst, player, modInst->unkA);
        }
        modInst->unkA = 0;
        height = modInst->unk70[9].y + 4.0f - obj->segment.trans.y_position;
        if (height >= 64.0f) {
            height = 63.9f;
        }
        OBJ_SHADOW(obj)->unkE = (s32) (height * 4.0f);
    }
    if (player->state == STATE_SWIM) {
        girlUpdateSurfacingEffects(obj, player, updateRate);
    } else if (((GirlLevel *) levelGetLevel())->unkE0 && player->breathTime && player->character == CHARACTER_GIRL) {
        obj->unk84 |= 0x200;
    }
    thrown = controlUpdateWeapon(obj, (ControlPlayer *) player, updateRate);
    switch (controlThrowWeapon(thrown)) {
        case 1:
            if (OBJ_ANIM(obj) == MOVE_THROW) {
                objAnimSetFrame(obj, 0.0f);
            } else {
                girlSetAnimMove(obj, player, MOVE_THROW, 0.0f);
            }
            player->throwTime = TIMING(40, 34);
            break;
        case 2:
            if (OBJ_ANIM(obj) == MOVE_THROW_2) {
                objAnimSetFrame(obj, 0.0f);
            } else {
                girlSetAnimMove(obj, player, MOVE_THROW_2, 0.0f);
            }
            player->throwTime = TIMING(40, 34);
            break;
    }
    if (gGirlDummyShot) {
        controlFireDummyShot(obj, (ControlPlayer *) player);
    }
    controlUpdateJetFlames(obj, (ControlPlayer *) player, 0x800, 0x400, updateRate);
    OBJ_RIPPLE(obj)->visible = FALSE;
    wake = OBJ_RIPPLE(obj)->wake;
    if (wake != NULL) {
        wake->flags &= ~2;
    }
    if (player->inWater == TRUE && player->waterDepth < 50.0f) {
        OBJ_RIPPLE(obj)->height = player->waterY;
        OBJ_RIPPLE(obj)->visible = TRUE;
        if (wake != NULL && !player->prevPointsHit &&
            (player->speed < -1.0f || player->speed > 1.0f || player->strafeSpeed < -1.0f ||
             player->strafeSpeed > 1.0f)) {
            wake->flags |= 2;
        }
    }
    wakeUpdateRipple(obj, updateRate);
    partUpdateTriggers(obj, updateRate);
    obj->unk84 &= ~0x18;
    if (player->jetFlames) {
        if (player->jetSound == NULL) {
            amSndPlay(0x9C, &player->jetSound);
        }
    } else if (player->jetSound != NULL) {
        amSndStop(player->jetSound);
    }
    controlSetRumble(player->playerIndex, gGirlRumbleTime, gGirlRumbleStrength, thrown,
                     player->damageTaken / updateRate);
    player->damageTaken = 0;
}

s32 girlCanFire(Object *obj, GirlPlayer *player) {
    s32 state;
    s32 anim;
    ModelInstance_JFG *modInst;

    if (!player->skidTime && !player->halfTurning) {
        anim = OBJ_ANIM(obj);
        if (anim != MOVE_CLIMB_UP) {
            state = player->state & ~0x20;
            if (state == STATE_WALK || state == STATE_AIM || state == STATE_AIM_MOVE || state == STATE_DEAD ||
                (state == STATE_JUMP && player->jetFlames)) {
                return TRUE;
            }
            modInst = ((ModelInstance_JFG **) obj->sprites)[0];
            if ((anim == MOVE_THROW || anim == MOVE_THROW_2) && player->unk53D) {
                return TRUE;
            }
            if ((anim == MOVE_CROUCH || anim == MOVE_CROUCH_ARMED) && modInst->unk5E == 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/* Animates the eyes and the other textures. */
void girlAnimateTextures(ObjectModel_JFG *model, ModelInstance_JFG *modInst, GirlPlayer *player, s32 updateRate) {
    s32 textureIndex;
    s32 i;
    s32 frame;
    s16 *offsets;
    TextureHeader *texture;
    ModelTextureState *state;

    state = modInst->unk74;
    offsets = modInst->unk78[modInst->unkB];
    i = model->unk2C;
    while (i--) {
        textureIndex = state->unk4 & TEXTURE_STATE_INDEX;
        texture = model->textures[textureIndex].texture;
        if (texture->numOfTextures > 0x100) {
            frame = state->unk0;
            if (texture->frameAdvanceDelay) {
                if ((state->unk4 & TEXTURE_STATE_BLINK) &&
                    (player->sidekickPad || player->transformer || player->state == STATE_DEAD)) {
                    blinkMode = 3;
                }
                texAnimateTexture(texture, (u32 *) &state->unk4, &frame, updateRate);
            }
            state->unk0 = frame;
        }
        *offsets++ = (state->unk0 >> 8) * texture->textureSize;
        if (state->unk2 >= 0) {
            *offsets++ = (state->unk2 >> 8) * texture->textureSize;
        }
        state++;
    }
}

/* Comes up for air and shakes the water off. */
void girlUpdateSurfacingEffects(Object *obj, GirlPlayer *player, s32 updateRate) {
    ModelInstance_JFG *modInst;
    Vec3f *head;
    s32 i;
    f32 waterY;
    Vec3f velocity;
    f32 scale;
    void *droplet;
    s16 rotation[2]; // Yaw and pitch
    s32 triggers;

    waterY = player->waterY + 1.0f;
    modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    head = &modInst->unk68[1];
    if (player->prevHeadY < waterY && head->y > waterY) {
        charSpeak(obj, 11);
        amSndPlayXYZ(0xF7, obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                     4, &player->surfaceSound);
        player->wetTime = TIMING(20, 16);
    }
    player->prevHeadY = head->y;
    if (head->y < waterY) {
        player->wetTime = 0;
    }
    if (player->wetTime) {
        triggers = obj->unk84;
        obj->unk84 = 0x100;
        partUpdateTriggers(obj, updateRate);
        obj->unk84 = triggers;
        i = updateRate;
        while (i--) {
            scale = mathRnd(50, 100) * 0.01f;
            rotation[0] = obj->segment.trans.rotation.x + mathRnd(-0x800, 0x800);
            rotation[1] = mathRnd(0x1000, 0x2000) + 0x1000;
            velocity.z = -mathRnd(42, 52) * 0.075f;
            mathOneFloatPY((Vec3s *) rotation, &velocity);
            droplet = dropletAdd(scale, head->x, head->y, head->z, player->waterY, velocity.x, velocity.y, velocity.z);
            if (i > 0 && droplet != NULL) {
                dropletUpdate(droplet, i);
            }
        }
        if (player->wetTime < 15) {
            amSndPlayXYZ(0xF8, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, &player->dripSound);
        }
        if (player->wetTime > updateRate) {
            player->wetTime -= updateRate;
        } else {
            player->wetTime = 0;
        }
    }
}

/* Splashes into the water. */
void girlSplashIntoWater(Object *obj, GirlPlayer *player, s32 updateRate) {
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
void girlEmitFootstepDroplets(Object *obj, GirlPlayer *player, f32 prevFrame, f32 speed) {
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
void girlUpdateHitReactions(Object *obj, GirlPlayer *player, s32 updateRate) {
    s32 i;
    s32 hurt;
    u8 leftTime;
    s32 leftShift;
    u8 rightTime;
    s32 rightShift;
    s32 angle;
    s32 pad30; // Unused
    GirlHitSphere *sphere;

    sphere = (GirlHitSphere *) obj->unk4C->unk40;
    i = 0;
    hurt = FALSE;
    leftTime = 0;
    rightTime = 0;
    for (; i < obj->unk4C->unk32; i++) {
        if (sphere->flags & 0x40) {
            hurt = TRUE;
            switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                    gGirlRumbleTime |= 1;
                    gGirlRumbleStrength |= 1;
                    leftTime = 15;
                    leftShift = 5;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                    gGirlRumbleTime |= 1;
                    gGirlRumbleStrength |= 1;
                    leftTime = 15;
                    leftShift = 5;
                    break;
                case 8:
                    gGirlRumbleTime |= 2;
                    gGirlRumbleStrength |= 1;
                    rightTime = 15;
                    rightShift = 4;
                    break;
                default:
                    gGirlRumbleTime |= 4;
                    gGirlRumbleStrength |= 1;
                    rightTime = 15;
                    rightShift = 3;
                    break;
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
                gGirlRumbleTime |= 2;
                gGirlRumbleStrength |= 2;
                hurt = TRUE;
            }
        } else if (player->fallDamage == 0xC0) {
            if (player->invulnerableTime == 0) {
                player->fallDamage = TIMING(60, 50);
                obj->unk4C->unk6 -= 0x200;
                gGirlRumbleTime |= 4;
                gGirlRumbleStrength |= 2;
                hurt = TRUE;
            }
        } else if (player->unk56F) {
            if (!player->fallDamage) {
                player->fallDamage = TIMING(60, 50);
                gGirlRumbleTime |= 1;
                gGirlRumbleStrength |= 1;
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
#ifdef VERSION_jpn
        frontFlashScreen(NULL, player->playerIndex, 0xFF7F7FFF);
#else
        frontFlashScreen(NULL, player->playerIndex, 0xFF0000FF);
#endif
    }
}

/* Walking */
void girlUpdateWalkState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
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
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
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
    girlUpdateStrafeAndRoll(obj, player, STANCE_WALK, absSpeed, updateRate);
#else
    girlUpdateStrafeAndRoll(obj, player, STANCE_WALK, updateRate);
#endif
    absSpeed = player->speed;
    if (absSpeed < 0) {
        absSpeed = -absSpeed;
    }
    if ((controlModeKeys->jump & controlDkeys) && !player->squashed) {
        if (player->walkingBack) {
            player->jumpDelay = TIMING(20, 18);
            player->jumpPower = 0;
            girlSetAnimMove(obj, player, MOVE_JUMP_BACK, 0.0f);
        } else if ((absSpeed > TIMING(1.25f, 1.5f) && speed != 0.0f) || player->strafing) {
            player->jumpDelay = 0;
            obj->segment.unk20 += TIMING(10.0f, 11.043f);
            if (player->platform != NULL) {
                obj->segment.unk20 -= player->platform->segment.unk20;
            }
            girlSetAnimMove(obj, player, MOVE_JUMP, 0.0f);
            charSpeak(obj, 0);
        } else {
            player->jumpDelay = TIMING(24, 20);
            player->jumpPower = 0;
            girlSetAnimMove(obj, player, MOVE_CHARGE_JUMP, 0.0f);
        }
        player->groundY = obj->segment.trans.y_position;
        player->state = STATE_JUMP;
        player->hoverState = 0;
    } else if (controlModeKeys->crouch & controlDkeys) {
        absSpeed = player->speed;
        if (player->speed < 0.0f) {
            absSpeed = -player->speed;
        }
        if (absSpeed > TIMING(2.0f, 2.4f)) {
            player->state = STATE_CROUCH;
            girlSetAnimMove(obj, player, MOVE_SKID, 0.0f);
            player->skidTime = TIMING(40, 34);
        } else if (speed > TIMING(0.1f, 0.12f)) {
            player->state = STATE_CRAWL;
            girlSetAnimMove(obj, player, MOVE_CRAWL, 0.0f);
        } else {
            player->state = STATE_CROUCH;
            girlSetAnimMove(obj, player, MOVE_CROUCH_DOWN, 0.0f);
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
    controlHalfTurn(obj, (ControlPlayer *) player, &speed, &yaw, 0x6AAA, 0x38E, &halfTurnStarted, gGirlSpeedScale,
                    updateRate);
    if (halfTurnStarted) {
        girlSetAnimMove(obj, player, MOVE_SKID, 0.0f);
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
    if (player->state == STATE_WALK && absSpeed < TIMING(-0.5f, -0.6f) && OBJ_ANIM(obj) != MOVE_THROW &&
        OBJ_ANIM(obj) != MOVE_THROW_2 && OBJ_ANIM(obj) != MOVE_LAND) {
        player->skidTime = 4;
        girlSetAnimMove(obj, player, MOVE_SKID, 0.0f);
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
void girlUpdateCrouchState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    if ((controlModeKeys->jump & controlKeys) && !player->strafing &&
        controlCeiling(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                       52.0f, 13.0f)) {
        player->state = STATE_WALK;
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
        player->skidTime = 0;
    } else if (player->skidTime) {
        player->skidTime -= (s32) updateRate;
        player->strafeSpeed *= Powerf(TIMING(0.85f, 0.8228f), updateRate);
        if (player->skidTime <= 0) {
            player->skidTime = 0;
            player->speed = 0.0f;
            player->strafeSpeed = 0.0f;
            if (speed > TIMING(0.1f, 0.12f) && !(controlKeys & R_TRIG)) {
                player->state = STATE_CRAWL;
                girlSetAnimMove(obj, player, MOVE_CRAWL_IDLE, 0.0f);
            } else {
                girlSetAnimMove(obj, player, MOVE_CROUCH, 0.0f);
            }
        }
    }
    if (player->state == STATE_CROUCH && player->skidTime == 0) {
        if ((controlKeys & R_TRIG) && rl_girlCanFire(obj, player)) {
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
        girlUpdateStrafeAndRoll(obj, player, STANCE_CROUCH, player->speed, updateRate);
#else
        girlUpdateStrafeAndRoll(obj, player, STANCE_CROUCH, updateRate);
#endif
        if (OBJ_ANIM(obj) != MOVE_ROLL_RIGHT && OBJ_ANIM(obj) != MOVE_ROLL_LEFT) {
            if (controlModeKeys->fire & controlKeys) {
                player->armedTime = 15;
            }
            if (!(player->surface->unk5 & player->pointsHit)) {
                player->armedTime = 0;
            }
            if (speed > TIMING(0.1f, 0.12f)) {
                player->state = STATE_CRAWL;
                girlSetAnimMove(obj, player, MOVE_CRAWL_IDLE, 0.0f);
            }
        }
    }
    player->speed *= Powerf(TIMING(0.95f, 0.9403f), updateRate);
}

/* Crawling */
void girlUpdateCrawlState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 halfTurnStarted;

    if ((controlModeKeys->jump & controlKeys) && !player->strafing &&
        controlCeiling(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                       52.0f, 13.0f)) {
        girlSetAnimMove(obj, player, MOVE_CLIMB_UP, 0.0f);
        player->state = STATE_WALK;
        return;
    }
#if defined(VERSION_pal) || defined(VERSION_jpn)
    girlUpdateStrafeAndRoll(obj, player, STANCE_CRAWL, player->speed, updateRate);
#else
    girlUpdateStrafeAndRoll(obj, player, STANCE_CRAWL, updateRate);
#endif
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(1.25f, 1.5f), TIMING(1.25f, 1.5f));
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    controlHalfTurn(obj, (ControlPlayer *) player, &speed, &yaw, 0x6AAA, 0x38E, &halfTurnStarted, TIMING(0.029166667f, 0.035f),
                    updateRate);
    player->speed = (1.0f - Powerf(TIMING(0.96f, 0.9522f), updateRate)) * (speed - player->speed) + player->speed;
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(TIMING(0.975f, 0.9701f), updateRate));
}

/* Jumping, falling and flying with the jet pack */
void girlUpdateJumpState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 i;
    s32 count;
    s32 fuel;
    f32 fallHeight;
    f32 rate;

    player->skidTime = 0;
    if (!(controlModeKeys->jump & controlKeys)) {
        player->hoverState = 1;
    }
    if ((player->surface->unk5 & player->pointsHit) && player->jumpDelay == 0) {
        if (!(player->surfaceFlags & 0x8000) || player->invulnerableTime != 0) {
            player->jetFlames = 0;
            player->burnTime = 0;
            player->state = player->landState;
            player->lift = 0.0f;
            fallHeight = player->groundY - obj->segment.trans.y_position;
            if (player->character == CHARACTER_GIRL) {
                if (fallHeight > 240.0f) {
                    player->fallDamage = 0x80;
                } else if (fallHeight > 400.0f) {
                    player->fallDamage = 0xC0;
                }
            } else if (fallHeight > 400.0f) {
                player->fallDamage = 0x80;
            }
            if (fallHeight > 120.0f) {
                girlSetAnimMove(obj, player, MOVE_LAND, 0.0f);
                player->landTime = TIMING(30, 25);
                player->state = STATE_WALK;
            } else if (player->state == STATE_CRAWL) {
                girlSetAnimMove(obj, player, MOVE_CRAWL, 0.0f);
            } else if (player->state == STATE_CROUCH) {
                girlSetAnimMove(obj, player, MOVE_CROUCH_DOWN, 0.0f);
            } else {
                girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
                player->state = STATE_WALK;
            }
            charSpeak(obj, 1);
            if (player->waterDepth < 1.0f) {
                obj->unk84 |= gGirlLandTriggers[((GirlLevel *) levelGetLevel())->groundType];
            }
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
                obj->segment.unk20 += TIMING(6, (f32) 6.6255) + TIMING(6.0f, 6.6255f) * player->jumpPower / TIMING(24.0f, 20.0f);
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
            gGirlRumbleTime |= 1;
            gGirlRumbleStrength |= 1;
        } else if ((controlModeKeys->jump & controlKeys) && player->fuel > 0) {
            if (player->fuel > 0) {
                player->fuel -= (s32) updateRate * 2;
            }
            player->lift += (1.0f - player->lift) * (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate));
            obj->segment.unk20 += (TIMING(5.0f, 6.0f) - obj->segment.unk20) * (1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate));
            gGirlRumbleTime |= 2;
            gGirlRumbleStrength |= 1;
        } else {
            player->lift *= Powerf(TIMING(0.96f, 0.9522f), updateRate);
            if (player->lift < 0.2f) {
                girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
                player->lift = 0.0f;
                player->jetFlames = 0;
            }
        }
        if (fuel != player->fuel) {
            player->fuelShownTime = TIMING(360, 300);
        }
        if (player->fuel <= TIMING(600, 500)) {
            for (i = 0, count = 0; i < 11; i++, count += TIMING(60, 50)) {
                if (count >= player->fuel && count < fuel) {
                    amSndPlay(i + 0x15F, NULL);
                    break;
                }
            }
        }
        if (controlModeKeys->fire & controlKeys) {
            player->armedTime = 15;
        }
    } else if (player->character == CHARACTER_GIRL_JET && player->unk189 == 0 && player->hoverState != 0 &&
               player->fuel > 0 && ((controlModeKeys->jump | controlModeKeys->crouch) & controlKeys)) {
        girlSetAnimMove(obj, player, MOVE_FLY, 0.0f);
        player->burnTime = 0;
        player->swimYaw = player->manualYaw;
        player->jetFlames = 1;
    } else if (player->burnTime == 0) {
        if (obj->segment.trans.y_position < player->groundY - 120.0f && OBJ_ANIM(obj) != MOVE_FALL) {
            girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
        }
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(5.0f, 6.0f), TIMING(3.0f, 3.6f));
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    rate = 1.0f - (player->lift * TIMING(-0.030000001f, -0.0357f) + TIMING(0.05f, 0.0597f));
    player->speed = (1.0f - Powerf(rate, updateRate)) * (speed - player->speed) + player->speed;
    rate = 1.0f - (player->lift * TIMING(-0.041f, -0.0486f) + TIMING(0.075f, 0.0893f));
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(rate, updateRate));
    if (player->jetFlames) {
        player->swimYaw = dAngle(player->swimYaw, player->manualYaw, 1.0f - Powerf(TIMING(0.975f, 0.9701f), updateRate));
    }
}

/* Turns the upper body and the head towards the aim. */
void girlPoseAimJoints(s16 pitch, s16 yaw, s16 headPitch, s16 headYaw) {
    ADD_JOINT(JOINT_X(3), pitch >> 1);
    ADD_JOINT(JOINT_Y(3), yaw);
    ADD_JOINT(JOINT_X(1), pitch >> 1);
    ADD_JOINT(JOINT_X(10), headPitch - (pitch >> 1));
    ADD_JOINT(JOINT_Y(10), headYaw);
}

/* Aiming by hand while crouching */
void girlUpdateCrouchAimState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    s16 kick;
    f32 blend;
    MultiCharacter *character;

    // Crouched aiming calls the same helper as standing aim and reserves a slot for the unused result.
    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->skidTime = 0;
    player->halfTurning = FALSE;
    if (!(controlKeys & R_TRIG) && gGirlThrowTime == 0) {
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
    if (gGirlThrowTime == 0) {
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
        kick = (player->recoil * mathSin(player->recoilTime << 12)) >> 9;
    } else {
        kick = 0;
    }
    ADD_JOINT(JOINT_X(1), aimPitch + kick);
    ADD_JOINT(JOINT_Y(1), aimYaw);
    ADD_JOINT(JOINT_X(3), kick);
    ADD_JOINT(JOINT_X(10), player->neckPitch - aimPitch);
    ADD_JOINT(JOINT_Y(10), player->neckYaw - aimYaw);
    if ((frontGetTargetControl(player->playerIndex) &&
         ((controlModeKeys->zoomOut | controlModeKeys->zoomIn) & controlKeys)) ||
        (controlModeKeys->jump & controlDkeys)) {
        player->state = STATE_AIM_MOVE;
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
    }
}

/* Aiming by hand while standing or walking */
void girlUpdateAimMoveState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    f32 blend;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->skidTime = 0;
    player->halfTurning = FALSE;
    if (!(controlKeys & R_TRIG) && gGirlThrowTime == 0) {
        player->state = STATE_WALK;
        player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
        return;
    }
    if (frontGetTargetControl(player->playerIndex) && character->unk70 != 7 &&
        ((controlModeKeys->zoomOut | controlModeKeys->zoomIn) & controlKeys)) {
        if (controlModeKeys->zoomIn & controlKeys) {
            player->speed -= 0.2f * updateRate;
            if (player->speed < -(65.0f * gGirlSpeedScale)) {
                player->speed = -(65.0f * gGirlSpeedScale);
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
    girlUpdateStrafeAndRoll(obj, player, STANCE_WALK, player->speed, updateRate);
#else
    girlUpdateStrafeAndRoll(obj, player, STANCE_WALK, updateRate);
#endif
    if (gGirlThrowTime == 0) {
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
    girlPoseAimJoints(aimPitch, aimYaw, player->neckPitch, player->neckYaw);
}

/* Turns the hips towards the direction of movement. */
void girlUpdateHipYaw(Object *obj, GirlPlayer *player, s32 updateRate) {
    f32 absSpeed;
    f32 absStrafe;
    s32 yaw;
    s32 i;

    absSpeed = player->speed;
    absStrafe = player->strafeSpeed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    if (absStrafe < 0.0f) {
        absStrafe = -absStrafe;
    }
    if (absStrafe < absSpeed) {
        yaw = -Arctanf(player->strafeSpeed, absSpeed);
    } else {
        yaw = 0;
    }
    i = updateRate;
    while (i--) {
        player->hipYaw += mathDiffAngle(player->hipYaw, yaw) >> 4;
    }
    ADD_JOINT(JOINT_Y(14), player->hipYaw);
}

/* Distance rolled sideways at each step of the animation. */
f32 gGirlCrawlRollDistances[12] = { 0.0f, 2.0f, 5.0f, 9.0f, 11.0f, 15.0f, 19.0f, 23.0f, 27.0f, 30.0f, 32.0f, 32.0f };
f32 gGirlRollDistances[12] = { 0.0f, 1.5f, 5.0f, 10.0f, 15.0f, 20.0f, 25.0f, 30.0f, 35.0f, 40.0f, 44.0f, 44.0f };

/* Moves sideways with the left and right buttons. */
#if defined(VERSION_pal) || defined(VERSION_jpn)
void girlUpdateStrafeAndRoll(Object *obj, GirlPlayer *player, s32 stance, f32 speed, f32 updateRate) {
#else
void girlUpdateStrafeAndRoll(Object *obj, GirlPlayer *player, s32 stance, f32 updateRate) {
#endif
    s32 move;
    f32 absSpeed;
    f32 absStrafe;
    f32 frame;
    f32 *distances;
    f32 animSpeed;

    player->strafing = FALSE;
    switch (player->rolling) {
        case 1:
        case 2:
        case 3:
        case 4:
            if (obj->segment.unk28 == 1.0f) {
                player->rolling = 0;
                player->strafeSpeed = 0.0f;
            }
            break;
    }
    if (player->rolling == 0) {
        if (stance == STANCE_CRAWL) {
            if (controlModeKeys->strafeLeft & controlKeys) {
                player->rolling = 3;
                girlSetAnimMove(obj, player, MOVE_CRAWL_ROLL_LEFT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            } else if (controlModeKeys->strafeRight & controlKeys) {
                player->rolling = 4;
                girlSetAnimMove(obj, player, MOVE_CRAWL_ROLL_RIGHT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            }
        } else if (stance == STANCE_CROUCH) {
            if (controlModeKeys->strafeLeft & controlKeys) {
                player->rolling = 1;
                girlSetAnimMove(obj, player, MOVE_ROLL_LEFT, 0.0f);
                obj->segment.unk28 = 0.0f;
                player->strafing = TRUE;
            } else if (controlModeKeys->strafeRight & controlKeys) {
                player->rolling = 2;
                girlSetAnimMove(obj, player, MOVE_ROLL_RIGHT, 0.0f);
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
                absStrafe = player->strafeSpeed;
                if (absStrafe < 0.0f) {
                    absStrafe = -absStrafe;
                }
#if defined(VERSION_pal) || defined(VERSION_jpn)
                absSpeed = speed;
#else
                absSpeed = player->speed;
#endif
                if (absSpeed < 0.0f) {
                    absSpeed = -absSpeed;
                }
                if (absStrafe > absSpeed) {
                    girlSetAnimMove(obj, player, move, obj->segment.unk28);
                }
            }
        }
    }
    distances = NULL;
    switch (player->rolling) {
        case 3:
            if (OBJ_ANIM(obj) == MOVE_CRAWL_ROLL_LEFT) {
                animSpeed = TIMING(0.028f, 0.0336f);
                distances = gGirlCrawlRollDistances;
            }
            break;
        case 4:
            if (OBJ_ANIM(obj) == MOVE_CRAWL_ROLL_RIGHT) {
                animSpeed = TIMING(0.028f, 0.0336f);
                distances = gGirlCrawlRollDistances;
            }
            break;
        case 1:
            if (OBJ_ANIM(obj) == MOVE_ROLL_LEFT) {
                animSpeed = TIMING(0.02f, 0.024f);
                distances = gGirlRollDistances;
            }
            break;
        case 2:
            if (OBJ_ANIM(obj) == MOVE_ROLL_RIGHT) {
                animSpeed = TIMING(0.02f, 0.024f);
                distances = gGirlRollDistances;
            }
            break;
    }
    if (distances != NULL) {
        frame = obj->segment.unk28 + animSpeed * updateRate;
        if (frame < 0.0f) {
            frame = 0.0f;
        }
        if (frame > 1.0f) {
            frame = 1.0f;
        }
        player->strafeSpeed = controlMakeV(obj->segment.unk28, frame, distances, updateRate);
        if (player->rolling == 3 || player->rolling == 1) {
            player->strafeSpeed = -player->strafeSpeed;
        }
        player->strafing = TRUE;
    }
    if (!player->strafing) {
        player->rolling = 0;
        player->strafeSpeed *= Powerf(TIMING(0.85f, 0.8228f), updateRate);
        if (player->strafeSpeed > -TIMING(0.1f, 0.12f) && player->strafeSpeed < TIMING(0.1f, 0.12f)) {
            player->strafeSpeed = 0.0f;
        }
    }
}

/* Returns the move that suits the speed. */
s32 girlSelectGroundMove(GirlPlayer *player) {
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
    if (maxSpeed < TIMING(0.1f, 0.12f)) {
        if (player->unk1FA) {
            move = MOVE_IDLE;
        } else if (player->unk1F9) {
            move = MOVE_IDLE;
        } else if (player->unk198) {
            move = MOVE_IDLE;
        } else {
            move = mathRnd(MOVE_IDLE, MOVE_IDLE_LAST);
        }
    } else if (speed < strafeSpeed) {
        if (player->strafeSpeed < 0.0f) {
            move = MOVE_STRAFE_LEFT;
        } else {
            move = MOVE_STRAFE_RIGHT;
        }
    } else if (player->walkingBack) {
        move = MOVE_WALK_BACK;
    } else if (maxSpeed > TIMING(3.0f, 3.6f)) {
        move = MOVE_RUN;
    } else if (maxSpeed > TIMING(1.75f, 2.1f)) {
        move = MOVE_JOG;
    } else {
        move = MOVE_WALK;
    }
    return move;
}

/* Starts the version of a move that suits the weapon and changes the collision points with it. */
void girlSetAnimMove(Object *obj, GirlPlayer *player, s32 move, f32 frame) {
    u8 surface;

    if (player->unk5CC != NULL) {
        move = gGirlMoves[move].heavyAnim;
        surface = gGirlMoves[move].unk3;
    } else if (player->armedTime && controlPlayerGunWeight((ControlPlayer *) player)) {
        move = gGirlMoves[move].armedAnim;
        surface = gGirlMoves[move].unk4;
    } else if (controlPlayerGunWeight((ControlPlayer *) player)) {
        move = gGirlMoves[move].heavyAnim;
        surface = gGirlMoves[move].unk3;
    } else {
        move = gGirlMoves[move].anim;
        surface = gGirlMoves[move].unk3;
    }
    if (move != OBJ_ANIM(obj)) {
        objAnimSetMove(obj, move, frame);
        gGirlMoveChanges++;
    }
    controlSetTransition(obj, (ControlPlayer *) player, gGirlSurfaces, surface);
}

/* Animates the player. */
void girlUpdateAnimation(Object *obj, GirlPlayer *player, f32 speed, f32 updateRate) {
    f32 absSpeed;
    f32 absStrafe;
    f32 absRise;
    f32 maxSpeed;
    s32 move;
    f32 animSpeed;
    f32 frame;
    f32 prevFrame;
    ModelInstance_JFG *modInst;

    absSpeed = player->speed;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    if (absSpeed < 0) {
#else
    if (absSpeed < 0.0f) {
#endif
        absSpeed = -absSpeed;
    }
    absStrafe = player->strafeSpeed;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    if (absStrafe < 0) {
#else
    if (absStrafe < 0.0f) {
#endif
        absStrafe = -absStrafe;
    }
    absRise = obj->segment.unk20;
    if (absRise < 0.0f) {
        absRise = -absRise;
    }
    maxSpeed = absSpeed;
    if (absSpeed < absStrafe) {
        maxSpeed = absStrafe;
    }
    move = OBJ_ANIM(obj);
    frame = obj->segment.unk28;
    prevFrame = obj->segment.unk28;
    animSpeed = gGirlAnimSpeeds[OBJ_ANIM(obj)];
    switch (OBJ_ANIM(obj)) {
        case 0:
        case 29:
        case 38:
            animSpeed *= maxSpeed;
            if (player->walkingBack) {
                move = MOVE_WALK_BACK;
            } else if (maxSpeed < TIMING(0.1f, 0.12f)) {
                if (player->unk1FA) {
                    move = MOVE_IDLE;
                } else if (player->unk1F9) {
                    move = MOVE_IDLE;
                } else if (player->unk198) {
                    move = MOVE_IDLE;
                } else {
                    move = mathRnd(MOVE_IDLE, MOVE_IDLE_LAST);
                }
                frame = 0.0f;
            } else if (absSpeed < absStrafe) {
#if defined(VERSION_pal) || defined(VERSION_jpn)
                if (player->strafeSpeed < 0) {
#else
                if (player->strafeSpeed < 0.0f) {
#endif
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
        case 30:
        case 39:
            animSpeed *= maxSpeed;
            if (absSpeed < absStrafe) {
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
            } else if (maxSpeed > TIMING(3.0f, 3.6f)) {
                move = MOVE_RUN;
            }
            break;
        case 2:
        case 31:
        case 40:
            animSpeed *= maxSpeed;
            if (absSpeed < absStrafe) {
                if (player->strafeSpeed < 0.0f) {
                    move = MOVE_STRAFE_LEFT;
                } else {
                    move = MOVE_STRAFE_RIGHT;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            } else if (maxSpeed < TIMING(3.0f, 3.6f)) {
                move = MOVE_JOG;
            }
            break;
        case 3:
        case 27:
        case 41:
            animSpeed *= maxSpeed;
            if (maxSpeed < TIMING(0.1f, 0.12f) && speed <= player->speed) {
                if (player->unk1FA) {
                    move = MOVE_IDLE;
                } else if (player->unk1F9) {
                    move = MOVE_IDLE;
                } else if (player->unk198) {
                    move = MOVE_IDLE;
                } else {
                    move = mathRnd(MOVE_IDLE, MOVE_IDLE_LAST);
                }
                frame = 0.0f;
            } else if (absSpeed < absStrafe) {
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
            animSpeed *= maxSpeed;
            if (maxSpeed < TIMING(0.1f, 0.12f)) {
                move = MOVE_CRAWL_IDLE;
                frame = 0.0f;
            }
            break;
        case 5:
            if (obj->segment.unk28 + animSpeed * updateRate > 0.75f) {
                obj->segment.unk28 = 0.75f;
                animSpeed = 0.0f;
            }
            break;
        case 8:
            if (obj->segment.unk28 == 1.0f) {
                move = girlSelectGroundMove(player);
                frame = 0.0f;
            }
            break;
        case 9:
        case 10:
        case 32:
        case 33:
        case 42:
        case 43:
            animSpeed *= absStrafe;
            if (maxSpeed < TIMING(0.1f, 0.12f) && !player->strafing) {
                if (player->unk1FA) {
                    move = MOVE_IDLE;
                } else if (player->unk1F9) {
                    move = MOVE_IDLE;
                } else if (player->unk198) {
                    move = MOVE_IDLE;
                } else {
                    move = mathRnd(MOVE_IDLE, MOVE_IDLE_LAST);
                }
                frame = 0.0f;
            } else if (absStrafe < absSpeed) {
                if (player->walkingBack) {
                    move = MOVE_WALK_BACK;
                } else if (absSpeed < TIMING(1.75f, 2.1f)) {
                    move = MOVE_WALK;
                } else if (absSpeed < TIMING(3.0f, 3.6f)) {
                    move = MOVE_JOG;
                } else {
                    move = MOVE_RUN;
                }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                frame = 0.25f;
#endif
            }
            break;
        case 11:
            if (player->rolling != 2) {
                move = MOVE_CROUCH;
                frame = 0.0f;
            }
            break;
        case 50:
            if (player->rolling != 1) {
                move = MOVE_CROUCH;
                frame = 0.0f;
            }
            break;
        case 12:
            if (player->rolling != 4) {
                if (maxSpeed < TIMING(0.1f, 0.12f)) {
                    move = MOVE_CRAWL_IDLE;
                } else {
                    move = MOVE_CRAWL;
                }
                frame = 0.0f;
            }
            break;
        case 51:
            if (player->rolling != 3) {
                if (maxSpeed < TIMING(0.1f, 0.12f)) {
                    move = MOVE_CRAWL_IDLE;
                } else {
                    move = MOVE_CRAWL;
                }
                frame = 0.0f;
            }
            break;
        case 13:
            if (controlKeys & R_TRIG) {
                animSpeed *= 2.0f;
            }
            if (obj->segment.unk28 > 0.99f) {
                move = MOVE_CROUCH;
            }
            frame = 0.0f;
            break;
        case 14:
        case 34:
            if (maxSpeed > TIMING(0.1f, 0.12f)) {
                move = MOVE_CRAWL;
                frame = 0.0f;
            }
            break;
        case 15:
            if (player->skidTime == 0) {
                move = MOVE_WALK;
                frame = 0.0f;
            }
            break;
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 28:
            if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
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
                    OBJ_ANIM(obj) = -1;
                    move = mathRnd(MOVE_IDLE, MOVE_IDLE_LAST);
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
                    move = MOVE_CROUCH;
                    frame = 0.0f;
                } else {
                    move = girlSelectGroundMove(player);
                    frame = 0.0f;
                }
            }
            break;
        case 23:
            if (maxSpeed > TIMING(0.1f, 0.12f)) {
                move = MOVE_CRAWL;
                frame = 0.0f;
            }
            break;
        case MOVE_SWIM_IDLE:
            modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
            if ((maxSpeed > 0.85f || obj->segment.unk20 > 0.85f) && modInst->unk5E == 0) {
                move = MOVE_SWIM_FORWARD;
                frame = 0.0f;
            } else if (player->underCeiling) {
                move = MOVE_SWIM_UNDER;
                frame = 0.0f;
            } else if (absRise > 1.0f) {
                animSpeed *= absRise;
            }
            break;
        case MOVE_SWIM_UNDER:
            modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
            if ((maxSpeed > 0.85f || obj->segment.unk20 > 0.85f) && modInst->unk5E == 0) {
                move = MOVE_SWIM_FORWARD;
                frame = 0.0f;
            } else if (!player->underCeiling) {
                move = MOVE_SWIM_IDLE;
                frame = 0.0f;
            } else if (absRise > 1.0f) {
                animSpeed *= absRise;
            }
            break;
        case MOVE_SWIM_FORWARD:
            modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
            if (maxSpeed < 0.5f && obj->segment.unk20 < 0.5f && modInst->unk5E == 0) {
                if (!player->underCeiling) {
                    move = MOVE_SWIM_IDLE;
                } else {
                    move = MOVE_SWIM_UNDER;
                }
                frame = 0.0f;
            } else if (maxSpeed < absRise) {
                animSpeed *= absRise;
            } else {
                animSpeed *= maxSpeed;
            }
            break;
        case MOVE_LEDGE_JUMP:
            if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
                move = MOVE_FALL;
                frame = 0.0f;
            }
            break;
        case MOVE_HANG_START:
            if (obj->segment.unk28 + animSpeed * updateRate > 1.0f) {
                move = MOVE_HANG;
                frame = 0.0f;
            }
            break;
        case MOVE_STILL:
            if (!player->transformer && !player->sidekickPad) {
                move = girlSelectGroundMove(player);
                frame = 0.0f;
            }
            break;
        case MOVE_DUMMY_SHOT:
            if (!player->unk1FA) {
                move = girlSelectGroundMove(player);
                frame = 0.0f;
            } else if (obj->segment.unk28 < 0.53f && obj->segment.unk28 + animSpeed * updateRate >= 0.53f) {
                gGirlDummyShot = TRUE;
            }
            break;
    }
    objAnimDframe(obj, animSpeed, updateRate);
    charAnimSoundTick(obj, prevFrame, animSpeed);
    girlEmitFootstepDroplets(obj, player, prevFrame, animSpeed);
    girlSetAnimMove(obj, player, move, frame);
}

/* Moves the player. */
void girlUpdateMovement(Object *obj, GirlPlayer *player, f32 updateRate) {
    f32 x;
    f32 z;
    f32 pad54; // Unused
    f32 pad50; // Unused
    Vec3f velocity;
    f32 scale;
    f32 sine;
    f32 cosine;
    s32 blocked;
    s16 yaw;
    Vec3s rotation;

#ifdef VERSION_pal
    obj->segment.unk20 -= (1.0f - player->lift) * (controlchr_gravity * updateRate * 1.2f);
#else
    obj->segment.unk20 -= (1.0f - player->lift) * (controlchr_gravity * updateRate);
#endif
    player->fallSpeed = obj->segment.unk20;
    if (player->state != STATE_CRAWL && player->state != STATE_DEAD) {
        if (player->upZ < 0.0f) {
            scale = -player->upZ - 0.3f;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            if (scale > 0.1f) {
                scale = 0.1f;
            }
            scale *= 35.0f;
        } else {
            scale = 0.0f;
        }
        player->speed += controlchr_gravity * (player->upZ / (4.0f - scale)) * updateRate;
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
    if (player->state != STATE_LEDGE_GRAB) {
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
    objMoveXYZ(obj, x * updateRate + player->groundMoveX, obj->segment.unk20 * updateRate + player->groundMoveY,
               z * updateRate + player->groundMoveZ);
    if (player->state == STATE_SWIM && player->inWater &&
        player->waterY - gGirlSurfaceDepth < obj->segment.trans.y_position && obj->segment.unk20 < 4.0f) {
        objMoveXYZ(obj, 0.0f, player->waterY - gGirlSwimDepth - obj->segment.trans.y_position, 0.0f);
    }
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
    SET_VECTOR(velocity, x, 0.0f, z); mathOneFloatYPR(&rotation, &velocity);
    x = velocity.x;
    if (player->pushTime) {
        player->pushTime -= (s32) updateRate;
        if (player->pushTime < 0) {
            player->pushTime = 0;
        }
    } else {
        scale = player->speed - velocity.z;
        if (scale > 0.5f) {
            player->speed -= scale - 0.5f;
        }
        if (scale < -0.5f) {
            player->speed -= scale + 0.5f;
        }
        scale = player->sideSpeed - x;
        if (scale > 0.5f) {
            player->sideSpeed -= scale - 0.5f;
        }
        if (scale < -0.5f) {
            player->sideSpeed -= scale + 0.5f;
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

/* Turns the body and the head when the player is not aiming by hand. */
void girlUpdateAutoAimPose(Object *obj, GirlPlayer *player, s32 updateRate) {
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
    if (player->lookTime > 0 && player->state != STATE_DEAD) {
        pitch = player->lookPitch;
        LIMIT(pitch, -14563.553f, 14563.553f);
        yaw = player->lookYaw;
        LIMIT(yaw, -3640.8882f, 3640.8882f);
        player->lookTime -= updateRate;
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
        girlPoseAimJoints(pitch, yaw, player->neckPitch, player->neckYaw);
    }
}

/* Moves to the ledge the player hangs from. */
void girlUpdateLedgeReachState(Object *obj, GirlPlayer *player, f32 updateRate) {
    s32 timeLeft;
    f32 moveTime;
    s32 rate;

    player->speed = 0.0f;
    player->strafeSpeed = 0.0f;
    player->sideSpeed = 0.0f;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk24 = 0.0f;
    rate = updateRate;
    if (player->ledgeTurnTime > 0) {
        timeLeft = player->ledgeTurnTime - (s32) updateRate;
        if (timeLeft >= 0) {
            player->manualYaw -= player->ledgeTurn * rate;
            player->ledgeTurnTime -= rate;
        } else if (timeLeft < 0) {
            player->manualYaw -= player->ledgeTurn * player->ledgeTurnTime;
            player->ledgeTurnTime = 0;
        }
        if (player->ledgeTurnTime == 0) {
            obj->segment.unk20 = 0.0f;
            player->gravityDisabled = TRUE;
            controlMakeGravity((ControlPlayer *) player);
            girlSetAnimMove(obj, player, MOVE_HANG, 0.0f);
        }
    } else if (player->ledgeMoveTime > 0 && player->ledgeTurnTime == 0) {
        timeLeft = player->ledgeMoveTime - (s32) updateRate;
        if (timeLeft >= 0) {
            player->speed = player->ledgeStepX;
            player->strafeSpeed = player->ledgeStepZ;
            player->ledgeMoveTime -= (s32) updateRate;
        } else if (timeLeft < 0 && player->ledgeMoveTime > 0) {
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
    if (player->ledgeTime == 0) {
        player->gravityDisabled = FALSE;
        controlMakeGravity((ControlPlayer *) player);
        player->groundY = obj->segment.trans.y_position;
        girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
        player->state = STATE_JUMP;
        player->hoverState = 0;
    } else if (player->ledgeMoveTime == 0 && (player->surface->unk5 & player->pointsHit)) {
        player->pushTime = 8;
        player->pushX = Sinf(player->manualYaw) * 2.0f;
        player->pushZ = Cosf(player->manualYaw) * 2.0f;
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
        player->hoverState = 0;
    } else if (player->ledgeMoveTime == 0 && (player->surface->unk6 & player->pointsHit)) {
        player->state = STATE_HANG;
    }
}

/* Hanging from a ledge */
void girlUpdateHangState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 timeLeft; // Unused
    f32 sineYaw;
    f32 sinePlayer;
    f32 cosinePlayer;
    f32 cosineYaw;

    player->speed = 0.0f;
    player->strafeSpeed = 0.0f;
    player->sideSpeed = 0.0f;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk24 = 0.0f;
    if (player->surface->unk5 & player->pointsHit) {
        player->pushTime = 8;
        player->pushX = Sinf(player->manualYaw) * 2.0f;
        player->pushZ = Cosf(player->manualYaw) * 2.0f;
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
    } else {
        if (speed == 0.0f) {
            player->ledgeMoveTime = 1;
        }
        cosineYaw = Cosf(yaw);
        cosinePlayer = Cosf(player->manualYaw);
        sinePlayer = Sinf(player->manualYaw);
        sineYaw = Sinf(yaw);
        if ((player->ledgeMoveTime && speed > 2.0f && sineYaw * sinePlayer + cosinePlayer * cosineYaw > 0.9f) ||
            (controlModeKeys->jump & controlDkeys)) {
            obj->segment.unk20 =
                sqrtf(2.0f * controlchr_gravity * (player->ledgeY - obj->segment.trans.y_position)) +
                (1.0f + 0.5f * controlchr_gravity * updateRate);
            player->speed = -1.0f;
            girlSetAnimMove(obj, player, MOVE_LEDGE_JUMP, 0.0f);
            player->state = STATE_CLIMB;
        } else if ((player->ledgeMoveTime && speed > 2.0f &&
                    sineYaw * sinePlayer + cosinePlayer * cosineYaw < -0.9f) ||
                   (controlModeKeys->crouch & controlDkeys) || !(player->surface->unk6 & player->pointsHit)) {
            player->groundY = obj->segment.trans.y_position;
            girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    }
}

/* Climbing onto a ledge */
void girlUpdateClimbState(Object *obj, GirlPlayer *player, f32 updateRate) {
    if (player->surface->unk5 & player->pointsHit) {
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
    }
}

/* The girl floats higher while she swims forwards. */
void girlUpdateSwimDepths(GirlPlayer *player) {
    gGirlSurfaceDepth = player->swimBlend * -10.0f + 44.0f;
    gGirlSwimDepth = player->swimBlend * -10.0f + 44.5f;
    gGirlDiveDepth = player->swimBlend * -10.0f + 45.0f;
    gGirlBreatheDepth = player->swimBlend * -10.0f + 50.0f;
}

/* Turning while swimming, for each unit of speed. */
#ifdef VERSION_pal
f32 gGirlSwimTurnRates[8] = { 0.006f, 0.0299f, 0.0359f, 0.0419f, 0.0478f, 0.0538f, 0.0597f, 0.0597f };
f32 gGirlSwimYawRates[8] = { 0.012f, 0.018f, 0.024f, 0.0299f, 0.0419f, 0.0538f, 0.0538f, 0.0538f };
#else
f32 gGirlSwimTurnRates[8] = { 0.005f, 0.025f, 0.03f, 0.035f, 0.04f, 0.045f, 0.05f, 0.05f };
f32 gGirlSwimYawRates[8] = { 0.01f, 0.015f, 0.02f, 0.025f, 0.035f, 0.045f, 0.045f, 0.045f };
#endif

/* Swimming */
void girlUpdateSwimState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 index;
    s32 pad60; // Unused
    s16 prevYaw;
    s16 roll;
    s16 pitch;
    f32 absSpeed;
    f32 turnRate;
    f32 yawRate;
    f32 lift;
    f32 rise;
    ModelInstance_JFG *modInst;
    Vec3f *head;

    player->unk540_16 = 0;
    if (!controlCeiling(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                        52.0f, 13.0f)) {
        player->underCeiling = TRUE;
    } else {
        player->underCeiling = FALSE;
    }
    if (player->inWater && (player->waterDepth > gGirlSurfaceDepth || player->prevPointsHit)) {
        if (player->waterDepth < gGirlBreatheDepth) {
            player->unk19E = 1;
        }
        if ((controlModeKeys->jump & controlDkeys) && player->waterDepth < gGirlBreatheDepth &&
            !player->underCeiling) {
            player->jumpDelay = 0;
            player->groundY = obj->segment.trans.y_position;
            obj->segment.unk20 += TIMING(10.0f, 11.043f);
            if (player->platform != NULL) {
                obj->segment.unk20 -= player->platform->segment.unk20;
            }
            girlSetAnimMove(obj, player, MOVE_JUMP, 0.0f);
            player->state = STATE_JUMP;
            player->hoverState = 0;
            player->lift = 0.0f;
            charSpeak(obj, 0);
        } else {
            girlUpdateSwimDepths(player);
            if (controlModeKeys->crouch & controlKeys) {
                lift = 1.0f;
                rise = 0.0f;
            } else if (controlModeKeys->jump & controlKeys) {
                lift = 1.0f;
                if (player->waterDepth < gGirlDiveDepth) {
                    rise = 0.0f;
                } else {
                    rise = 2.5f;
                }
            } else {
                lift = 0.9f;
                rise = 0.0f;
            }
            turnRate = 1.0f - Powerf(TIMING(0.875f, 0.8519f), updateRate);
            player->lift += (lift - player->lift) * turnRate;
            turnRate = 1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate);
            obj->segment.unk20 += (rise - obj->segment.unk20) * turnRate;
            modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
            head = &modInst->unk68[1];
            if (head->y < player->waterY) {
                if ((s8) player->breathStarted) {
                    amSndPlayXYZ(mathRnd(0, 2) + 0xD4, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                }
                if (player->breathTime) {
                    girlEmitBreathBubble(obj, player, 0.0f, 36.5f, -5.0f, updateRate);
                }
            }
        }
    } else if (player->surface->unk5 & player->pointsHit) {
        girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
        player->state = STATE_WALK;
        player->lift = 0.0f;
        player->hoverState = 0;
    } else {
        player->state = STATE_JUMP;
        player->lift = 0.0f;
        player->hoverState = 0;
    }
    player->strafeSpeed *= Powerf(TIMING(0.975f, 0.9701f), updateRate);
    if (player->strafeSpeed > -0.1f && player->strafeSpeed < 0.1f) {
        player->strafeSpeed = 0.0f;
    }
    controlWalkingBack(obj, (ControlPlayer *) player, &speed, yaw, 0x5000, 0x6800, TIMING(5.0f, 6.0f), TIMING(3.0f, 3.6f));
    if (!player->walkingBack) {
        speed = -speed;
    } else {
        yaw += 0x8000;
    }
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    index = absSpeed;
    turnRate = gGirlSwimTurnRates[index] +
               (gGirlSwimTurnRates[index + 1] - gGirlSwimTurnRates[index]) * (absSpeed - index);
    prevYaw = player->manualYaw;
    player->manualYaw = dAngle(player->manualYaw, yaw, 1.0f - Powerf(1.0f - turnRate, updateRate));
    player->speed = (1.0f - Powerf(TIMING(0.985f, 0.982f), updateRate)) * (speed - player->speed) + player->speed;
    absSpeed = player->speed;
    if (absSpeed < 0.0f) {
        absSpeed = -absSpeed;
    }
    index = absSpeed;
    yawRate = (absSpeed - index) * (gGirlSwimYawRates[index + 1] - gGirlSwimYawRates[index]) + gGirlSwimYawRates[index];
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
    roll = prevYaw * (3.0f + absSpeed);
    if (roll < -0x2000) {
        roll = -0x2000;
    }
    if (roll > 0x2000) {
        roll = 0x2000;
    }
    player->swimRoll = dAngle(player->swimRoll, roll, 1.0f - Powerf(TIMING(0.975f, 0.9701f), updateRate));
    ADD_JOINT(JOINT_Z(0), player->swimRoll);
    pitch = 0;
    if (OBJ_ANIM(obj) == MOVE_SWIM_FORWARD) {
        pitch = Arctanf(obj->segment.unk20, absSpeed);
        if (pitch < -0x2000) {
            pitch = -0x2000;
        }
        if (pitch > 0x2000) {
            pitch = 0x2000;
        }
    }
    player->swimPitch = dAngle(player->swimPitch, pitch, 1.0f - Powerf(TIMING(0.95f, 0.9403f), updateRate));
    ADD_JOINT(JOINT_X(0), player->swimPitch);
}

/* Breathes out a bubble. */
void girlEmitBreathBubble(Object *obj, GirlPlayer *player, f32 x, f32 y, f32 z, s32 updateRate) {
    WaterbubbleEntry entry;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    Object *bubble;

    modInst = ((ModelInstance_JFG **) obj->sprites)[0];
    if (modInst != NULL) {
        model = modInst->objModel;
        if (model != NULL && model->unk2D >= 2 && modInst->unk68[1].y < player->waterY) {
            entry.common.objectID = 0xBA;
            entry.common.size = sizeof(WaterbubbleEntry);
            entry.common.flags = 0;
            entry.common.x = modInst->unk68[1].x;
            entry.common.y = modInst->unk68[1].y;
            entry.common.z = modInst->unk68[1].z;
            entry.angle = mathRnd(-0x8000, 0x7FFF);
            entry.speed = mathRnd(0, 35) * 0.01f;
            entry.surfaceY = player->waterY;
            bubble = objSetupObject(&entry.common, 1);
            if (bubble != NULL) {
                bubble->segment.unk3C = 0;
            }
        }
    }
}

/* Dying */
void girlUpdateDeadState(Object *obj, GirlPlayer *player, f32 speed, f32 yaw, f32 updateRate) {
    f32 damping;
    Vec3f *point;
    Object *bubble;
    WaterbubbleEntry entry;
    s32 index;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    s32 pad30;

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

/* Grabbing a ledge out of a jump */
void girlUpdateLedgeGrabState(Object *obj, GirlPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 timeLeft;
    f32 moveTime;
    s32 rate;

    rate = updateRate;
    player->speed = 0.0f;
    player->sideSpeed = 0.0f;
    player->strafeSpeed = 0.0f;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk24 = 0.0f;
    if (OBJ_ANIM(obj) != MOVE_HANG) {
        girlSetAnimMove(obj, player, MOVE_HANG, 0.0f);
    }
    if (player->ledgeMoveTime) {
        timeLeft = player->ledgeMoveTime - (s32) updateRate;
        if (timeLeft >= 0) {
            obj->segment.unk1C = player->ledgeStepX;
            obj->segment.unk24 = player->ledgeStepZ;
            player->manualYaw -= player->ledgeTurn * rate;
            player->ledgeMoveTime -= rate;
        } else if (timeLeft < 0 && player->ledgeMoveTime > 0) {
            moveTime = player->ledgeMoveTime;
            obj->segment.unk1C = player->ledgeStepX * moveTime / updateRate;
            obj->segment.unk24 = player->ledgeStepZ * moveTime / updateRate;
            player->manualYaw -= player->ledgeTurn * player->ledgeMoveTime;
            player->ledgeMoveTime = 0;
        }
    } else if (player->ledgeMoveTime == 0) {
        if (player->surface->unk6 & player->pointsHit) {
            girlSetAnimMove(obj, player, MOVE_HANG_START, 0.0f);
            player->state = STATE_HANG;
            player->groundY = player->ledgeY;
            obj->segment.unk20 = 0.0f;
            player->jetFlames = 0;
            player->burnTime = 0;
            player->lift = 0.0f;
        } else if (player->surface->unk5 & player->pointsHit) {
            player->state = STATE_WALK;
            girlSetAnimMove(obj, player, girlSelectGroundMove(player), 0.0f);
        } else if (player->handY < player->ledgeY || player->prevPointsHit) {
            player->groundY = obj->segment.trans.y_position;
            girlSetAnimMove(obj, player, MOVE_FALL, 0.0f);
            player->state = STATE_JUMP;
            player->hoverState = 0;
        }
    }
}
