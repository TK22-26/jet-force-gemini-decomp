// RunLink resolves these imports on load. Keep the original header prototypes.
#define controlDisableJoypad rl_controlDisableJoypad
#define controlReadJoypad rl_controlReadJoypad
#define controlMakeGravity rl_controlMakeGravity
#define controlFSUvels rl_controlFSUvels
#define mathOneFloatYPR rl_mathOneFloatYPR
#define multiPlayerGame rl_multiPlayerGame
#define multiGameType rl_multiGameType
#define racingInGame rl_racingInGame
#define raceGameSingleScreen rl_raceGameSingleScreen
#define controlDkeys rl_controlDkeys
#define controlKeys rl_controlKeys
#define controlXjoy rl_controlXjoy
#define controlYjoy rl_controlYjoy
#define controlModeKeys rl_controlModeKeys
#define controlcam rl_controlcam
#define controlchr_gravity rl_controlchr_gravity
#define disablejoy rl_disablejoy
#define sprintAIJoypad rl_sprintAIJoypad
#define sprintAIPlayer rl_sprintAIPlayer
#define sprintPlayerFire rl_sprintPlayerFire
#define sprintPlayerBoost rl_sprintPlayerBoost
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define Powerf rl_Powerf
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define dAngle rl_dAngle
#define mathSin rl_mathSin
#define pointListRPY rl_pointListRPY
#define rumbleMax rl_rumbleMax
#define controlUpdatePlayerAim rl_controlUpdatePlayerAim
#define controlFadePlayer rl_controlFadePlayer
#define controlPlatform rl_controlPlatform
#define controlUpdateJetFlames rl_controlUpdateJetFlames
#define controlGetManualAim rl_controlGetManualAim
#define controlGroundHits rl_controlGroundHits
#define trackPolyHeight rl_trackPolyHeight
#define trackNearestIntersection rl_trackNearestIntersection
#define trackGetHeights rl_trackGetHeights
#define amSndPlay rl_amSndPlay
#define amSndSetPitchDirect rl_amSndSetPitchDirect
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define amSndSetPitchXYZ rl_amSndSetPitchXYZ
#define invincibilityShieldTransform rl_invincibilityShieldTransform
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define partUpdateTriggers rl_partUpdateTriggers
#define objMoveXYZ rl_objMoveXYZ
#define objAnimDframe rl_objAnimDframe
#define objAnimSetMove rl_objAnimSetMove
#define charSpeak rl_charSpeak
#define frontFlashScreen rl_frontFlashScreen
#define wakeUpdateRipple rl_wakeUpdateRipple
#define camSetFOV rl_camSetFOV

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "gameVi.h"
#include "math/math.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "saves.h"
#include "track.h"

/* HoverPlayer::state */
#define STATE_HOVER 0
#define STATE_FALL 3
#define STATE_AIM_5 5
#define STATE_DEAD 10
#define STATE_AIM 11

#define DEGREES 182.0444f // Angle units in one degree

#ifdef VERSION_pal
// Velocity limits, in units per tick
#define HOVER_MAX_SPEED 30.0f
#define HOVER_MAX_FALL_SPEED 24.0f
#define HOVER_MAX_RISE_SPEED 12.0f
#define HOVER_SOFT_RISE_SPEED 3.0f
#define HOVER_BLOCKED_SPEED 0.6f
#define HOVER_STOP_SPEED 0.06f
#define HOVER_AIM_STOP_SPEED 0.12f
#define HOVER_MOVING_SPEED 1.44f
#define HOVER_IDLE_SPEED 0.96f
// Speed for each unit of joystick movement
#define HOVER_SCALE (11.1f / 60.0f)
#define HOVER_BOOST_SCALE (16.62f / 60.0f)
#define HOVER_MULTI_SCALE (22.153f / 60.0f)
#define HOVER_MULTI_BOOST_SCALE (27.692f / 60.0f)
#define HOVER_ENGINE_PITCH_SCALE 0.029f
// Durations in ticks
#define HOVER_BOOST_TIME 350
#define HOVER_BOOST_END_TIME 250
#define HOVER_AIR_TIME 13
#define HOVER_FIRE_AIM_TIME 12
#define HOVER_HALF_TURN_TIME 50
#define HOVER_HIT_TIME 50
#define HOVER_FLASH_TIME 7
// Angle turned per tick during a half turn
#define HOVER_HALF_TURN_RATE 2626
// Fraction left after one tick. PAL uses the 60 Hz value to the power of 1.2.
#define HOVER_SCALE_DAMPING 0.958148f
#define HOVER_TILT_DAMPING 0.881234f
#define HOVER_HALF_TURN_DAMPING 0.910689f
#define HOVER_TURN_DAMPING 0.928439f
#define HOVER_BRAKE_DAMPING 0.95517f
#define HOVER_ACCEL_DAMPING 0.967091f
#define HOVER_COAST_DAMPING 0.982027f
#define HOVER_AIM_SPEED_DAMPING 0.940304f
#define HOVER_AIM_DAMPING 0.803455f
#define HOVER_RISE_DAMPING 0.881234f
#define HOVER_BLOCKED_DAMPING 0.940304f
#define HOVER_LIMIT_DAMPING 0.851941f
#define HOVER_LIFT_DAMPING 0.970075f
#define CAMERA_FAR_DAMPING 0.970076f
#define CAMERA_NEAR_DAMPING 0.881234f
#define CAMERA_TURN_END_DAMPING 0.803571f
#define CAMERA_MOVE_DAMPING 0.851941f
#define CAMERA_ROTATE_DAMPING 0.082469f
// Fraction covered in one tick when the camera turns towards the travel direction
#define CAMERA_TURN_RATE 0.148059f
#else
// Velocity limits, in units per tick
#define HOVER_MAX_SPEED 25.0f
#define HOVER_MAX_FALL_SPEED 20.0f
#define HOVER_MAX_RISE_SPEED 10.0f
#define HOVER_SOFT_RISE_SPEED 2.5f
#define HOVER_BLOCKED_SPEED (30.0f / 60.0f)
#define HOVER_STOP_SPEED 0.05f
#define HOVER_AIM_STOP_SPEED 0.1f
#define HOVER_MOVING_SPEED 1.2f
#define HOVER_IDLE_SPEED 0.8f
// Speed for each unit of joystick movement
#define HOVER_SCALE (9.25f / 60.0f)
#define HOVER_BOOST_SCALE (13.85f / 60.0f)
#define HOVER_MULTI_SCALE (18.461f / 60.0f)
#define HOVER_MULTI_BOOST_SCALE (23.077f / 60.0f)
#define HOVER_ENGINE_PITCH_SCALE 0.035f
// Durations in ticks
#define HOVER_BOOST_TIME 420
#define HOVER_BOOST_END_TIME 300
#define HOVER_AIR_TIME 16
#define HOVER_FIRE_AIM_TIME 15
#define HOVER_HALF_TURN_TIME 60
#define HOVER_HIT_TIME 60
#define HOVER_FLASH_TIME 8
// Angle turned per tick during a half turn
#define HOVER_HALF_TURN_RATE 2188
// Fraction left after one tick. PAL uses the 60 Hz value to the power of 1.2.
#define HOVER_SCALE_DAMPING 0.965f
#define HOVER_TILT_DAMPING 0.9f
#define HOVER_HALF_TURN_DAMPING 0.925f
#define HOVER_TURN_DAMPING 0.94f
#define HOVER_BRAKE_DAMPING 0.9625f
#define HOVER_ACCEL_DAMPING 0.9725f
#define HOVER_COAST_DAMPING 0.985f
#define HOVER_AIM_SPEED_DAMPING 0.95f
#define HOVER_AIM_DAMPING 0.8333f
#define HOVER_RISE_DAMPING 0.9f
#define HOVER_BLOCKED_DAMPING 0.95f
#define HOVER_LIMIT_DAMPING 0.875f
#define HOVER_LIFT_DAMPING 0.975f
#define CAMERA_FAR_DAMPING 0.975f
#define CAMERA_NEAR_DAMPING 0.9f
#define CAMERA_TURN_END_DAMPING 0.8334f
#define CAMERA_MOVE_DAMPING 0.875f
#define CAMERA_ROTATE_DAMPING 0.125f
// Fraction covered in one tick when the camera turns towards the travel direction
#define CAMERA_TURN_RATE 0.125f
#endif

/* The list of joint rotations holds pairs of a key and an angle. */
#define JOINT_X(joint) ((joint) * 6)
#define JOINT_Y(joint) ((joint) * 6 + 2)
#define JOINT_Z(joint) ((joint) * 6 + 4)
#define JOINT_LIST_END 0x1000
#define ADD_JOINT(key, value)         \
    {                                 \
        *gHovershipJointList = key;   \
        gHovershipJointList++;        \
        *gHovershipJointList = value; \
        gHovershipJointList++;        \
    }

/* The sprint overlay takes part in these games. */
#define IS_RACE ((multiPlayerGame && multiGameType == 4) || racingInGame)

/* Point of the ship tested against the track. Same layout as ControlPoint in charControl.c. */
typedef struct HoverPoint {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
    /* 0x11 */ u8 rotates;
} HoverPoint;

/* Same layout as ControlSurface in charControl.c. Size: 0x14 bytes. */
typedef struct HoverSurface {
    /* 0x00 */ HoverPoint **points;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ s32 time;
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 radius;
} HoverSurface;

/* Same layout as MoodEvent in charControl.c. Size: 0x20 bytes. */
typedef struct HoverMoodEvent {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} HoverMoodEvent;

/* Follows the mood events here and in charControl.c. Size: 0x10 bytes. */
typedef struct HoverUnkParams {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} HoverUnkParams;

/* The ship controls' view of ControlPlayer, which pads some of these fields. */
typedef struct HoverPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 unk2;
    /* 0x003 */ u8 unk3;
    /* 0x004 */ f32 speed;
    /* 0x008 */ f32 sideSpeed;
    /* 0x00C */ f32 maxSpeed;
    /* 0x010 */ f32 unk10;
    /* 0x014 */ f32 lift;
    /* 0x018 */ u8 pad18[0x3C - 0x18];
    /* 0x03C */ Vec3f prevPos;
    /* 0x048 */ f32 scaleY;
    /* 0x04C */ u8 pad4C[0x50 - 0x4C];
    /* 0x050 */ f32 slopeZ;
    /* 0x054 */ f32 slopeX;
    /* 0x058 */ f32 slopeY;
    /* 0x05C */ f32 waterY;
    /* 0x060 */ f32 waterDepth;
    /* 0x064 */ u8 pad64[0x6C - 0x64];
    /* 0x06C */ f32 pushX;
    /* 0x070 */ f32 pushZ;
    /* 0x074 */ u8 pad74[0xBC - 0x74];
    /* 0x0BC */ SoundMask *engineSound;
    /* 0x0C0 */ u8 padC0[0xCC - 0xC0];
    /* 0x0CC */ SoundHandle engineHandle;
    /* 0x0D0 */ u8 padD0[0x104 - 0xD0];
    /* 0x104 */ s16 cameraYaw;
    /* 0x106 */ u8 pad106[0x10A - 0x106];
    /* 0x10A */ s16 cameraYawOffset;
    /* 0x10C */ u8 pad10C;
    /* 0x10D */ u8 unk10D;
    /* 0x10E */ u8 pad10E[0x11C - 0x10E];
    /* 0x11C */ s16 manualYaw;
    /* 0x11E */ s16 tiltPitch;
    /* 0x120 */ s16 tiltRoll;
    /* 0x122 */ u8 pad122[0x128 - 0x122];
    /* 0x128 */ s16 moveYaw;
    /* 0x12A */ u8 pad12A[0x13C - 0x12A];
    /* 0x13C */ s16 halfTurnYaw;
    /* 0x13E */ u8 halfTurning;
    /* 0x13F */ u8 turnBias; // 8 = straight ahead
    /* 0x140 */ u8 pad140[0x148 - 0x140];
    /* 0x148 */ s8 flashTime;
    /* 0x149 */ s8 pushTime;
    /* 0x14A */ s8 unk14A; // One bit per jet flame
    /* 0x14B */ s8 unk14B;
    /* 0x14C */ u8 pad14C[0x185 - 0x14C];
    /* 0x185 */ s8 airTime;
    /* 0x186 */ u8 pad186[0x188 - 0x186];
    /* 0x188 */ u8 unk188;
    /* 0x189 */ u8 pad189[0x190 - 0x189];
    /* 0x190 */ u8 hitTime;
    /* 0x191 */ u8 pad191[0x193 - 0x191];
    /* 0x193 */ u8 unk193;
    /* 0x194 */ u8 pad194[0x198 - 0x194];
    /* 0x198 */ u8 unk198;
    /* 0x199 */ u8 pad199[0x19C - 0x199];
    /* 0x19C */ s8 fade;
    /* 0x19D */ u8 pad19D[0x1C6 - 0x19D];
    /* 0x1C6 */ s16 aimYaw;
    /* 0x1C8 */ s16 aimPitch;
    /* 0x1CA */ s16 aimPointYaw;
    /* 0x1CC */ s16 aimPointPitch;
    /* 0x1CE */ s16 unk1CE;
    /* 0x1D0 */ s16 unk1D0;
    /* 0x1D2 */ u8 pad1D2[0x1D8 - 0x1D2];
    /* 0x1D8 */ s16 unk1D8;
    /* 0x1DA */ s16 unk1DA;
    /* 0x1DC */ s16 unk1DC;
    /* 0x1DE */ s16 unk1DE;
    /* 0x1E0 */ s16 unk1E0;
    /* 0x1E2 */ s16 manualPitch;
    /* 0x1E4 */ f32 aimYawVel;
    /* 0x1E8 */ f32 aimPitchVel;
    /* 0x1EC */ u8 pad1EC[0x1F4 - 0x1EC];
    /* 0x1F4 */ s8 unk1F4;
    /* 0x1F5 */ s8 unk1F5;
    /* 0x1F6 */ s8 recoilTime;
    /* 0x1F7 */ s8 recoil;
    /* 0x1F8 */ u8 pad1F8;
    /* 0x1F9 */ u8 unk1F9;
    /* 0x1FA */ u8 unk1FA;
    /* 0x1FB */ u8 pad1FB[0x240 - 0x1FB];
    /* 0x240 */ s16 jointList[(0x340 - 0x240) / 2]; // Length unknown
    /* 0x340 */ u8 pad340[0x354 - 0x340];
    /* 0x354 */ f32 unk354;
    /* 0x358 */ f32 unk358;
    /* 0x35C */ f32 unk35C;
    /* 0x360 */ HoverSurface *surface;
    /* 0x364 */ u8 pad364[0x532 - 0x364];
    /* 0x532 */ u8 unk532;
    /* 0x533 */ u8 pad533[0x538 - 0x533];
    /* 0x538 */ u8 unk538;
    /* 0x539 */ u8 pad539[0x540 - 0x539];
    /* 0x540 */ u32 unk540_31 : 1;
    /*       */ u32 unk540_30 : 1;
    /*       */ u32 unk540_28 : 2;
    /*       */ u32 unk540_27 : 1;
    /*       */ u32 unk540_26 : 1;
    /*       */ u32 unk540_25 : 1;
    /*       */ u32 unk540_20 : 5;
    /*       */ u16 unk540_0 : 4;
    /* 0x542 */ u8 pad542[0x568 - 0x542];
    /* 0x568 */ u8 state;
    /* 0x569 */ u8 pad569;
    /* 0x56A */ u8 prevState;
    /* 0x56B */ u8 pad56B[0x574 - 0x56B];
    /* 0x574 */ u8 cameraSmooth;
    /* 0x575 */ u8 pad575;
    /* 0x576 */ s8 halfTurnTime;
    /* 0x577 */ u8 pad577[0x57C - 0x577];
    /* 0x57C */ f32 groundY;
    /* 0x580 */ u8 pad580[0x58C - 0x580];
    /* 0x58C */ s16 boostTime;
    /* 0x58E */ u8 pad58E[0x594 - 0x58E];
    /* 0x594 */ f32 buoyancy;
    /* 0x598 */ u8 pad598[0x5BC - 0x598];
    /* 0x5BC */ Object *shield;
    /* 0x5C0 */ u8 pad5C0[0x5E0 - 0x5C0];
    /* 0x5E0 */ SoundMask *unk5E0;
    /* 0x5E4 */ SoundMask *unk5E4;
    /* 0x5E8 */ SoundMask *unk5E8;
} HoverPlayer;

/* Start of ControlModeKeys in charControl.c. */
typedef struct HoverModeKeys {
    /* 0x00 */ s32 fire;
} HoverModeKeys;

/* Same layout as WakeRipple in fx.c. */
typedef struct HoverRipple {
    /* 0x00 */ u8 pad0[0x75];
    /* 0x75 */ u8 visible;
    /* 0x76 */ u8 pad76[0x80 - 0x76];
    /* 0x80 */ f32 height;
    /* 0x84 */ u8 *wake; // Starts with its flags
} HoverRipple;

/* Same layout as ObjectHitSphere, which pads the flags. Size: 0x34 bytes. */
typedef struct HoverHitSphere {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
    /* 0x0C */ u8 padC[0x34 - 0xC];
} HoverHitSphere;

/* Same layout as TrackIntersection in charControl.c. Size: 0x2C bytes. */
typedef struct HoverIntersection {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ u8 pad10[0x2C - 0x10];
} HoverIntersection;

typedef struct TrackHeight {
    /* 0x00 */ f32 y;
} TrackHeight;

#define OBJ_ANIM(obj) (((s8 *) (obj))[0x3B])
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])
#define OBJ_RIPPLE(obj) (*(HoverRipple **) &(obj)->pad4C[8])

extern s8 raceGameSingleScreen;
extern HoverModeKeys *controlModeKeys;

s32 sprintAIJoypad(s32 playerIndex, s32 *joyX, s32 *joyY, s32 *keys, s32 *dkeys);
s32 sprintAIPlayer(s32 playerIndex);
s32 sprintPlayerBoost(s32 playerIndex);
s32 sprintPlayerFire(Object *obj, s32 playerIndex);
s32 mathSin(s16 angle);
void controlUpdatePlayerAim(Object *obj, HoverPlayer *player, f32 range, f32 yawAngle, f32 pitchAngle, f32 lockYawAngle,
                            f32 lockPitchAngle, s32 updateRate);
void controlFadePlayer(HoverPlayer *player, MultiCharacter *character, s32 updateRate);
void controlPlatform(Object *obj, HoverPlayer *player, f32 updateRate);
void controlUpdateJetFlames(Object *obj, HoverPlayer *player, s32 burnTriggers, s32 startTriggers, s32 updateRate);
s32 controlGetManualAim(Object *obj, HoverPlayer *player, s16 yawRange, s16 pitchRange, s32 minPitch, s32 maxPitch,
                        s16 *yawOut, s16 *pitchOut, f32 updateRate);
s32 controlGroundHits(Object *obj, HoverPlayer *player, f32 updateRate);
s32 trackGetHeights(f32 x, f32 z, s32 ignoreFlags, TrackHeight ***heights);
void amSndSetPitchDirect(SoundHandle handle, f32 pitch);
void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch);
void invincibilityShieldTransform(Object *shield, f32 scale, f32 height, s32 opacity);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void partUpdateTriggers(Object *obj, s32 updateRate);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
void frontFlashScreen(Gfx **gfx, s32 player, s32 effect);
void wakeUpdateRipple(Object *obj, s32 updateRate);

void hovershipUpdateDriveState(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void hovershipUpdateAimState(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void hovershipUpdateDeathState(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate);
f32 hovershipUpdateHalfTurn(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate);
void hovershipUpdatePosition(Object *obj, HoverPlayer *player, f32 updateRate);
void hovershipUpdateHitReaction(Object *obj, HoverPlayer *player, s32 updateRate);
void hovershipUpdateWake(Object *obj, HoverPlayer *player, s32 updateRate);
void hovershipUpdateDriverAim(Object *obj, HoverPlayer *player, s32 updateRate);
void hovershipPostLightingStub(ObjectModel_JFG *model, ModelInstance_JFG *modInst, HoverPlayer *player,
                                      s32 updateRate);
void hovershipUpdateAnimation(Object *obj, HoverPlayer *player, f32 speed, f32 updateRate);
void hovershipClearShotDelay(Object *obj, HoverPlayer *player, s32 updateRate);
void hovershipCameraCollision(Vec3f *from, Vec3f *to, f32 height);

HoverPoint gHovershipPoints[2] = {
    { { 0.0f, 20.0f, -10.0f }, 20.0f, 2, TRUE },
    { { 0.0f, 20.0f, 10.0f }, 20.0f, 2, TRUE },
};

HoverPoint *gHovershipPointList[2] = { &gHovershipPoints[0], &gHovershipPoints[1] };

HoverSurface gHovershipSurface = { gHovershipPointList, 0, 3, 0, 0, 5, 40.0f, 0.0f };

s32 D_overlay_53_00003424[6] = { 2, 4, 2, 8, 16, 64 };

HoverMoodEvent gHovershipMoodEvents[13] = {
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

HoverUnkParams D_overlay_53_000035DC[19] = {
    { 0.004f, 0.8f, 0, 0 }, { 0.007f, 0.85f, 0, 0 }, { 0.01f, 0.85f, 0, 0 },  { 0.004f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.004f, 0.5f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.84f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
};

s16 *gHovershipJointList;
s16 gHovershipTargetPitch;
s16 gHovershipTargetRoll;
f32 gHovershipSpeedScale[4];  // One for each player
f32 gHovershipTurnCamera[4];  // Blend towards the travel direction
f32 gHovershipCameraReset[4]; // Blend towards the normal distance

void hovershipInit(s32 playerIndex) {
    gHovershipSpeedScale[playerIndex] = HOVER_SCALE;
    gHovershipTurnCamera[playerIndex] = 0.0f;
    gHovershipCameraReset[playerIndex] = 0.0f;
}

void hovershipControl(Object *obj, s32 updateRate) {
    HoverPlayer *player;
    s32 aiPlayer;
    f32 speed;
    f32 blend;
    s32 joyX;
    s32 joyY;
    Vec3f normal;
    f32 damping;
    f32 scale;
    s16 yaw;
    Vec3s rotation;
    f32 scaleY;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    s32 flags;
    f32 pitch;
    f32 y;

    player = (HoverPlayer *) obj->racer;
    obj->unk84 = 0;
    gHovershipJointList = player->jointList;
    if (player->state != STATE_FALL) {
        player->prevState = 0;
    }
    if (player->pushTime > 0) {
        controlDisableJoypad(2);
    }
    if (player->unk10D || player->unk1F9 || player->unk1FA || player->unk198 || player->unk188) {
        controlDisableJoypad(1);
    }
#if defined(VERSION_jpn) || defined(VERSION_pal)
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
    controlReadJoypad(player->playerIndex);
    controlMakeGravity((ControlPlayer *) player);
    if (obj->segment.unk1C < -HOVER_MAX_SPEED) {
        obj->segment.unk1C = -HOVER_MAX_SPEED;
    }
    if (obj->segment.unk1C > HOVER_MAX_SPEED) {
        obj->segment.unk1C = HOVER_MAX_SPEED;
    }
    if (obj->segment.unk20 < -HOVER_MAX_FALL_SPEED) {
        obj->segment.unk20 = -HOVER_MAX_FALL_SPEED;
    }
    if (obj->segment.unk20 > HOVER_MAX_RISE_SPEED) {
        obj->segment.unk20 = HOVER_MAX_RISE_SPEED;
    }
    if (obj->segment.unk24 < -HOVER_MAX_SPEED) {
        obj->segment.unk24 = -HOVER_MAX_SPEED;
    }
    if (obj->segment.unk24 > HOVER_MAX_SPEED) {
        obj->segment.unk24 = HOVER_MAX_SPEED;
    }
    if (player->speed < -HOVER_MAX_SPEED) {
        player->speed = -HOVER_MAX_SPEED;
    }
    if (player->speed > HOVER_MAX_SPEED) {
        player->speed = HOVER_MAX_SPEED;
    }
    if (player->sideSpeed < -HOVER_MAX_SPEED) {
        player->sideSpeed = -HOVER_MAX_SPEED;
    }
    if (player->sideSpeed > HOVER_MAX_SPEED) {
        player->sideSpeed = HOVER_MAX_SPEED;
    }
    controlFSUvels(obj->segment.trans.rotation.s, (ControlPlayer *) player);
    rotation.x = -player->manualYaw;
    rotation.y = -obj->segment.trans.rotation.y;
    rotation.z = -obj->segment.trans.rotation.z;
    normal.z = normal.x = 0.0f;
    normal.y = -1.0f;
    mathOneFloatYPR(&rotation, &normal);
    player->slopeX = normal.x;
    player->slopeY = normal.y;
    player->slopeZ = normal.z;
    gHovershipTargetPitch = 0;
    gHovershipTargetRoll = 0;
    if (IS_RACE) {
        aiPlayer = sprintAIJoypad(player->playerIndex, &controlXjoy, &controlYjoy, &controlKeys, &controlDkeys);
    } else {
        aiPlayer = FALSE;
    }
    joyX = controlXjoy;
    joyY = controlYjoy;
    speed = sqrtf((joyX * joyX) + (joyY * joyY));
    if (speed > 65.0f) {
        speed = 65.0f;
    }
    if (speed != 0.0f) {
        yaw = Arctanf(controlXjoy, -controlYjoy) - controlcam->trans.rotation.x;
    } else {
        yaw = player->manualYaw;
    }
    if (aiPlayer && speed != 0.0f) {
        yaw += controlcam->trans.rotation.x;
    }
    player->boostTime -= updateRate;
    if (player->boostTime > HOVER_BOOST_END_TIME) {
        player->unk14A = 3;
        damping = 0.0f;
        if (speed < 60) {
            speed = 60;
        }
        if ((multiPlayerGame || racingInGame) && !raceGameSingleScreen) {
            scale = HOVER_MULTI_BOOST_SCALE;
        } else {
            scale = HOVER_BOOST_SCALE;
        }
        if (!(multiPlayerGame || racingInGame) || !sprintAIPlayer(player->playerIndex)) {
            rumbleMax(player->playerIndex, 40, 0.2f);
        }
    } else {
        player->unk14A = 0;
        if ((multiPlayerGame || racingInGame) && !raceGameSingleScreen) {
            scale = HOVER_MULTI_SCALE;
        } else {
            scale = HOVER_SCALE;
        }
        damping = HOVER_SCALE_DAMPING;
    }
    gHovershipSpeedScale[player->playerIndex] +=
        (scale - gHovershipSpeedScale[player->playerIndex]) * (1.0f - Powerf(damping, updateRate));
    if (player->boostTime < 0) {
        player->boostTime = 0;
    }
    speed *= gHovershipSpeedScale[player->playerIndex];
    if ((player->state == STATE_HOVER || player->state == STATE_AIM_5 || player->state == STATE_AIM) &&
        !(player->surface->unk5 & player->unk532) && !player->unk188) {
        player->airTime += updateRate;
        if (player->airTime >= HOVER_AIR_TIME) {
            player->groundY = obj->segment.trans.y_position;
            player->prevState = player->state;
            player->state = STATE_FALL;
        }
    } else {
        player->airTime = 0;
    }
    if (player->surface->unk5 & player->unk532) {
        player->groundY = obj->segment.trans.y_position;
    }
    if (player->state != STATE_AIM_5 && player->state != STATE_AIM) {
        controlUpdatePlayerAim(obj, player, 1000.0f, 10.0f, 60.0f, 15.0f, 65.0f, updateRate);
    } else {
        player->unk1F4 = 1;
    }
    if (player->state != STATE_DEAD) {
        controlFadePlayer(player, NULL, updateRate);
    }
    flags = trackPolyHeight(obj->segment.trans.x_position, obj->segment.trans.z_position, &player->waterY, 0x2000);
    if ((flags & 0x2000) && obj->segment.trans.y_position - 16.0f < player->waterY) {
        player->waterDepth = player->waterY - (obj->segment.trans.y_position - 16.0f);
    } else {
        player->waterDepth = 0.0f;
    }
    if (obj->unk4C->unk6 < 0x100) {
        obj->unk4C->unk6 = 0x100;
    }
    speed = hovershipUpdateHalfTurn(obj, player, speed, yaw, updateRate);
    switch (player->state) {
        case STATE_HOVER:
        case STATE_FALL:
            hovershipUpdateDriveState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_AIM_5:
        case STATE_AIM:
            hovershipUpdateAimState(obj, player, speed, yaw, updateRate);
            break;
        case STATE_DEAD:
            hovershipUpdateDeathState(obj, player, speed, yaw, updateRate);
            break;
    }
    hovershipUpdateAnimation(obj, player, speed, updateRate);
    controlPlatform(obj, player, updateRate);
    hovershipUpdatePosition(obj, player, updateRate);
    if (raceGameSingleScreen) {
        if (player->engineHandle == NULL) {
            amSndPlay(398, &player->engineHandle);
        }
        if (player->engineHandle != NULL) {
            pitch = 0.3f - (player->speed * HOVER_ENGINE_PITCH_SCALE);
            if (pitch < 0.3f) {
                pitch = 0.3f;
            }
            if (pitch > 0.8f) {
                pitch = 0.8f;
            }
            amSndSetPitchDirect(player->engineHandle, pitch);
        }
    } else {
        if (player->engineSound == NULL) {
            amSndPlayXYZ(398, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 1, &player->engineSound);
        }
        if (player->engineSound != NULL) {
            pitch = 0.3f - (player->speed * HOVER_ENGINE_PITCH_SCALE);
            if (pitch < 0.3f) {
                pitch = 0.3f;
            }
            if (pitch > 0.8f) {
                pitch = 0.8f;
            }
            amSndSetXYZ(player->engineSound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                        obj->segment.trans.z_position);
            amSndSetPitchXYZ(player->engineSound, (s32) (pitch * 100.0f));
        }
    }
    if (player->state != STATE_AIM_5 && player->state != STATE_AIM) {
        hovershipUpdateDriverAim(obj, player, updateRate);
    }
    if (player->shield != NULL) {
        invincibilityShieldTransform(player->shield, 1.5f, 0.5f, 40);
    }
    hovershipUpdateHitReaction(obj, player, updateRate);
    blend = 1.0f - Powerf(HOVER_TILT_DAMPING, updateRate);
    player->tiltPitch = dAngle(player->tiltPitch, gHovershipTargetPitch, blend);
    player->tiltRoll = dAngle(player->tiltRoll, gHovershipTargetRoll, blend);
    ADD_JOINT(JOINT_Z(5), -(player->tiltRoll >> 1));
    ADD_JOINT(JOINT_X(5), player->tiltPitch * 2);
    ADD_JOINT(JOINT_Z(2), (s32) (player->lift * 23119.207f));
    ADD_JOINT(JOINT_Z(1), (s32) (player->lift * -23119.207f));
    *gHovershipJointList = JOINT_LIST_END;
    gHovershipJointList++;
    modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    if (modInst != NULL && modInst->unkA) {
        scaleY = player->scaleY;
        model = modInst->objModel;
        y = obj->segment.trans.y_position;
        obj->segment.trans.y_position = player->lift * 16.0f;
        if (obj->segment.trans.y_position > 20.0f) {
            obj->segment.trans.y_position = 20.0f;
        }
        obj->segment.trans.y_position += y;
        obj->segment.trans.rotation.y += player->tiltPitch;
        obj->segment.trans.rotation.z += player->tiltRoll;
        modGenAnimMatrices(modInst, model, obj, scaleY, 0.0f);
        player->unk540_26 = FALSE;
        lightObject(obj, modInst, OBJ_LIGHTING(obj), modInst->unk10[modInst->unkB]);
        hovershipPostLightingStub(model, modInst, player, modInst->unkA);
        modInst->unkA = 0;
        obj->segment.trans.y_position = y;
        obj->segment.trans.rotation.y -= player->tiltPitch;
        obj->segment.trans.rotation.z -= player->tiltRoll;
    }
    if (IS_RACE) {
        if (controlModeKeys->fire & controlDkeys) {
            sprintPlayerFire(obj, player->playerIndex);
        }
    } else {
        hovershipClearShotDelay(obj, player, updateRate);
    }
    controlUpdateJetFlames(obj, player, 0, 3, updateRate);
    hovershipUpdateWake(obj, player, updateRate);
    if (player->unk14B > 0) {
        player->unk14B -= updateRate;
        obj->unk84 |= 0x80;
    }
    partUpdateTriggers(obj, updateRate);
    if (player->unk5E0 != NULL) {
        amSndSetXYZ(player->unk5E0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                    obj->segment.trans.z_position);
    }
    if (player->unk5E4 != NULL) {
        amSndSetXYZ(player->unk5E4, obj->segment.trans.x_position, obj->segment.trans.y_position,
                    obj->segment.trans.z_position);
    }
    if (player->unk5E8 != NULL) {
        amSndSetXYZ(player->unk5E8, obj->segment.trans.x_position, obj->segment.trans.y_position,
                    obj->segment.trans.z_position);
    }
}

/* Hovering and falling */
void hovershipUpdateDriveState(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s32 rate;
    s16 diff;
    s16 turn;
    f32 tilt;
    f32 damping;

    player->buoyancy = 0.4f;
    if (!IS_RACE && (controlKeys & R_TRIG)) {
        player->manualPitch = 0;
        player->unk1E0 = 0;
        player->state = STATE_AIM;
        player->unk1CE = 0;
        player->unk1D0 = 0;
        player->aimYawVel = 0.0f;
        player->aimPitchVel = 0.0f;
        player->aimYaw = obj->segment.trans.rotation.x;
        player->aimPitch = obj->segment.trans.rotation.y;
        player->aimPointYaw = player->aimYaw;
        player->aimPointPitch = player->aimPitch;
        player->unk1DC = player->unk1CE;
        player->unk1DE = player->unk1D0;
        return;
    }
    if (controlDkeys & A_BUTTON) {
        if (IS_RACE) {
            if (sprintPlayerBoost(player->playerIndex)) {
                player->boostTime = HOVER_BOOST_TIME;
                if (raceGameSingleScreen) {
                    amSndPlay(399, NULL);
                } else {
                    amSndPlayXYZ(399, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                }
            }
        } else if (player->boostTime == 0) {
            player->boostTime = HOVER_BOOST_TIME;
            amSndPlay(399, NULL);
        }
    }
    if (!IS_RACE && (controlModeKeys->fire & controlKeys)) {
        player->unk1F4 = HOVER_FIRE_AIM_TIME;
    }
    if (player->halfTurning >= 2) {
        yaw = player->halfTurnYaw;
    }
    speed = -speed;
    rate = updateRate;
    if (player->halfTurning >= 2 && player->halfTurnTime) {
        turn = rate * HOVER_HALF_TURN_RATE;
        if (player->turnBias < 8) {
            player->manualYaw -= turn;
        } else {
            player->manualYaw += turn;
        }
        player->halfTurnTime -= rate;
        if (player->halfTurnTime < 0) {
            player->halfTurnTime = 0;
        }
    } else {
        if (player->halfTurning) {
            damping = HOVER_HALF_TURN_DAMPING;
        } else {
            damping = HOVER_TURN_DAMPING;
        }
        turn = dAngle(player->manualYaw, yaw, 1.0f - damping) - player->manualYaw;
        damping = 1.0f - Powerf(damping, updateRate);
        if (!player->halfTurning) {
            if (turn < -0x280) {
                if (player->turnBias > 0) {
                    player->turnBias--;
                }
            } else if (turn > 0x280) {
                if (player->turnBias < 16) {
                    player->turnBias++;
                }
            } else {
                player->turnBias = 8;
            }
        }
        player->manualYaw = dAngle(player->manualYaw, yaw, damping);
    }
    if (speed > 0.0f) {
        damping = 0.0f;
    } else {
        damping = 1.0f - Powerf((speed * 0.0075f) + 0.99f, updateRate);
    }
    player->moveYaw = dAngle(player->moveYaw, player->manualYaw, damping);
    diff = player->manualYaw - player->moveYaw;
    speed *= Cosf(diff);
    if (speed > 0.0f) {
        speed = 0.0f;
    }
    if (controlKeys & B_BUTTON) {
        damping = HOVER_BRAKE_DAMPING;
        speed = 0.0f;
    } else if (speed < player->speed) {
        damping = HOVER_ACCEL_DAMPING;
    } else {
        damping = HOVER_COAST_DAMPING;
    }
    tilt = (player->speed - speed) * (1.0f - damping);
    player->speed += (speed - player->speed) * (1.0f - Powerf(damping, updateRate));
    if (player->speed > -HOVER_STOP_SPEED && speed > -HOVER_STOP_SPEED) {
        player->speed = 0.0f;
    }
    gHovershipTargetPitch = tilt * 8192.0f;
    if (gHovershipTargetPitch < -0xC00) {
        gHovershipTargetPitch = -0xC00;
    }
    if (gHovershipTargetPitch > 0xE00) {
        gHovershipTargetPitch = 0xE00;
    }
    gHovershipTargetRoll = turn * 6.0f;
    if (gHovershipTargetRoll < -0x1100) {
        gHovershipTargetRoll = -0x1100;
    }
    if (gHovershipTargetRoll > 0x1100) {
        gHovershipTargetRoll = 0x1100;
    }
}

/* Aiming */
void hovershipUpdateAimState(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 aimYaw;
    s16 aimPitch;
    f32 blend;

    if (!(controlKeys & R_TRIG)) {
        player->state = STATE_HOVER;
        player->cameraYaw = 0x8000 - obj->segment.trans.rotation.x;
        return;
    }
    player->speed *= Powerf(HOVER_AIM_SPEED_DAMPING, updateRate);
    if (player->speed > -HOVER_AIM_STOP_SPEED && player->speed < HOVER_AIM_STOP_SPEED) {
        player->speed = 0.0f;
    }
    controlGetManualAim(obj, player, 0xE38, 0xE38, -0x2AAA, 0x2AAA, &aimYaw, &aimPitch, updateRate);
    blend = 1.0f - Powerf(HOVER_AIM_DAMPING, updateRate);
    player->unk1E0 = dAngle(player->unk1E0, aimPitch, blend);
    aimPitch += player->manualPitch;
    player->unk1DC = dAngle(player->unk1DC, aimYaw, blend);
    player->unk1DE = dAngle(player->unk1DE, aimPitch, blend);
    player->unk1CE = dAngle(player->unk1CE, aimYaw, blend);
    player->unk1D0 = dAngle(player->unk1D0, aimPitch, blend);
    player->aimYaw = player->unk1CE + obj->segment.trans.rotation.x;
    player->aimPitch = player->unk1D0 + obj->segment.trans.rotation.y;
    player->aimPointYaw = player->aimYaw;
    player->aimPointPitch = player->aimPitch;
    aimYaw = player->unk1CE;
    aimPitch = player->unk1D0;
    if (player->recoilTime) {
        aimPitch += (player->recoil * mathSin(player->recoilTime << 12)) >> 8;
    }
    ADD_JOINT(JOINT_X(6), player->unk1DE);
    ADD_JOINT(JOINT_Y(6), player->unk1DC);
    ADD_JOINT(JOINT_X(4), aimPitch);
    ADD_JOINT(JOINT_Y(4), aimYaw);
    ADD_JOINT(JOINT_X(3), aimPitch);
    ADD_JOINT(JOINT_Y(3), aimYaw);
}

/* Dead */
void hovershipUpdateDeathState(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    f32 blend;
    s32 fade;

    obj->unk4C->unk6 = 0;
    blend = Powerf(0.85f, updateRate);
    player->speed *= blend;
    player->unk10 *= blend;
    player->unk540_0 = 0;
    if (!player->unk2) {
        player->buoyancy *= blend;
    } else {
        player->buoyancy = player->waterDepth * 0.03125f;
        if (player->buoyancy > 1.5f) {
            player->buoyancy = 1.5f;
        }
        obj->segment.unk20 *= Powerf(0.95f, updateRate);
    }
    if (obj->segment.unk28 > 0.98f) {
        fade = player->fade + (s32) updateRate;
        if (fade > 127) {
            obj->segment.trans.flags |= 0x400;
            player->unk193 = TRUE;
        } else {
            player->fade = fade;
        }
    }
}

/* Starts and ends half turns. Returns the speed, 0 during the turn. */
f32 hovershipUpdateHalfTurn(Object *obj, HoverPlayer *player, f32 speed, s16 yaw, f32 updateRate) {
    s16 diff;

    if (player->state != STATE_HOVER && player->state != STATE_FALL) {
        player->halfTurning = 0;
        player->turnBias = 8;
        player->halfTurnTime = 0;
    } else if (!player->halfTurning) {
        diff = obj->segment.trans.rotation.x - yaw;
        if (diff < -0x7000 || diff > 0x7000) {
            player->halfTurnYaw = yaw;
            if (player->turnBias == 0 || player->turnBias == 16) {
                player->halfTurnTime = HOVER_HALF_TURN_TIME;
                player->halfTurning = 2;
            } else {
                player->halfTurnTime = 0;
                player->halfTurning = 1;
            }
        }
    } else {
        if (!(multiPlayerGame || racingInGame) || !sprintAIPlayer(player->playerIndex)) {
            rumbleMax(player->playerIndex, 40, 0.2f);
        }
        if (player->halfTurnTime == 0) {
            if (player->halfTurning >= 2) {
                diff = player->halfTurnYaw - obj->segment.trans.rotation.x;
                if (diff > -0x38E && diff < 0x38E) {
                    player->halfTurning = 0;
                }
            } else {
                diff = player->halfTurnYaw - yaw;
                if (diff > -0x7000 && diff < 0x7000) {
                    player->halfTurning = 0;
                }
                diff = yaw - obj->segment.trans.rotation.x;
                if (diff > -0x38E && diff < 0x38E) {
                    player->halfTurning = 0;
                }
            }
        }
        if (!player->halfTurning) {
            player->turnBias = 8;
            player->halfTurnTime = 0;
        } else {
            speed = 0.0f;
        }
    }
    return speed;
}

/* Moves the ship */
void hovershipUpdatePosition(Object *obj, HoverPlayer *player, f32 updateRate) {
    s32 hits;
    f32 dx;
    f32 dz;
    f32 side;
    f32 forward;
    Vec3f velocity;
    f32 temp;
    s16 yaw;
    Vec3s rotation;

    obj->segment.unk20 -= (1.0f - player->buoyancy) * (controlchr_gravity * updateRate);
    if (obj->segment.unk20 > HOVER_SOFT_RISE_SPEED) {
        obj->segment.unk20 +=
            (HOVER_SOFT_RISE_SPEED - obj->segment.unk20) * (1.0f - Powerf(HOVER_RISE_DAMPING, updateRate));
    }
    if (player->slopeZ < 0.0f) {
        temp = -player->slopeZ - 0.3f;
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
    player->sideSpeed = 0.0f;
    player->speed += controlchr_gravity * (player->slopeZ / (4.0f - temp)) * updateRate;
    obj->segment.trans.rotation.x = player->manualYaw;
    yaw = player->moveYaw;
    obj->segment.unk1C = Sinf(yaw) * player->speed;
    obj->segment.unk24 = Cosf(yaw) * player->speed;
    yaw = player->moveYaw;
    obj->segment.unk1C += player->unk10 * Cosf(yaw);
    obj->segment.unk24 -= player->unk10 * Sinf(yaw);
    dx = obj->segment.unk1C;
    dz = obj->segment.unk24;
    if (player->pushTime) {
        dx += player->pushX;
        dz += player->pushZ;
    }
    if (disablejoy == 1) {
        dx *= 0.65f;
        dz *= 0.65f;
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
    objMoveXYZ(obj, (dx * updateRate) + player->unk354, obj->segment.unk20 * updateRate,
               (dz * updateRate) + player->unk35C);
    temp = 1.0f / updateRate;
    dx = (obj->segment.trans.x_position - player->prevPos.x) * temp;
    dz = (obj->segment.trans.z_position - player->prevPos.z) * temp;
    hits = controlGroundHits(obj, player, updateRate);
    obj->segment.unk20 = (obj->segment.trans.y_position - player->prevPos.y) * temp;
    yaw = player->moveYaw;
    rotation.x = -yaw;
    rotation.y = -obj->segment.trans.rotation.y;
    rotation.z = -obj->segment.trans.rotation.z;
    velocity.x = dx;
    velocity.y = 0.0f;
    velocity.z = dz;
    mathOneFloatYPR(&rotation, &velocity);
    side = velocity.x;
    forward = velocity.z;
    if (player->pushTime) {
        player->pushTime -= (s32) updateRate;
        if (player->pushTime < 0) {
            player->pushTime = 0;
        }
    } else {
        temp = player->speed - forward;
        if (temp > 0.5f) {
            player->speed -= temp - 0.5f;
        }
        if (temp < -0.5f) {
            player->speed -= temp + 0.5f;
        }
        temp = player->sideSpeed - side;
        if (temp > 0.5f) {
            player->sideSpeed -= temp - 0.5f;
        }
        if (temp < -0.5f) {
            player->sideSpeed -= temp + 0.5f;
        }
    }
    if (hits & 3) {
        player->maxSpeed += (HOVER_BLOCKED_SPEED - player->maxSpeed) * (1.0f - Powerf(HOVER_BLOCKED_DAMPING, updateRate));
        if (player->speed < -player->maxSpeed) {
            player->speed = -player->maxSpeed;
        }
        if (player->speed > player->maxSpeed) {
            player->speed = player->maxSpeed;
        }
        if (player->sideSpeed < -player->maxSpeed) {
            player->sideSpeed = -player->maxSpeed;
        }
        if (player->sideSpeed > player->maxSpeed) {
            player->sideSpeed = player->maxSpeed;
        }
        if (!(multiPlayerGame || racingInGame) || !sprintAIPlayer(player->playerIndex)) {
            if (player->speed < -5.0f || player->speed > 5.0f) {
                rumbleMax(player->playerIndex, 50, 0.2f);
            }
        }
    } else {
        player->maxSpeed += (HOVER_MAX_SPEED - player->maxSpeed) * (1.0f - Powerf(HOVER_LIMIT_DAMPING, updateRate));
    }
}

/* Reacts to hits */
void hovershipUpdateHitReaction(Object *obj, HoverPlayer *player, s32 updateRate) {
    s32 hurt;
    s16 count;
    HoverHitSphere *sphere;

    hurt = FALSE;
    count = obj->unk4C->unk32;
    sphere = (HoverHitSphere *) obj->unk4C->unk40;
    while (count--) {
        if (sphere->flags & 0x40) {
            hurt = TRUE;
        }
        sphere++;
    }
    if (player->hitTime == 0x80) {
        player->hitTime = HOVER_HIT_TIME;
        obj->unk4C->unk6 -= 0x100;
        hurt = TRUE;
    } else {
        player->hitTime &= 0x7F;
        if (updateRate < player->hitTime) {
            player->hitTime -= updateRate;
        } else {
            player->hitTime = 0;
        }
    }
    if (hurt) {
        charSpeak(obj, 3);
        player->flashTime = HOVER_FLASH_TIME;
    } else {
        player->flashTime -= updateRate;
        if (player->flashTime < 0) {
            player->flashTime = 0;
        }
    }
    if (player->flashTime) {
#ifdef VERSION_jpn
        frontFlashScreen(NULL, player->playerIndex, 0xFF7F7FFF);
#else
        frontFlashScreen(NULL, player->playerIndex, 0xFF0000FF);
#endif
    }
}

/* Shows the ripple and the wake on water */
void hovershipUpdateWake(Object *obj, HoverPlayer *player, s32 updateRate) {
    u8 *wake;

    wake = OBJ_RIPPLE(obj)->wake;
    OBJ_RIPPLE(obj)->visible = FALSE;
    if (wake != NULL) {
        *wake &= ~2;
    }
    if (player->waterDepth > 0.0f) {
        OBJ_RIPPLE(obj)->height = player->waterY;
        OBJ_RIPPLE(obj)->visible = TRUE;
        if (wake != NULL && (player->speed < -HOVER_MOVING_SPEED || player->speed > HOVER_MOVING_SPEED)) {
            *wake |= 2;
        }
    }
    wakeUpdateRipple(obj, updateRate);
}

/* Turns the driver towards the aim */
void hovershipUpdateDriverAim(Object *obj, HoverPlayer *player, s32 updateRate) {
    s16 i;
    s16 pitch;
    s16 yaw;

    pitch = player->aimPitch - obj->segment.trans.rotation.y;
    CLAMP(pitch, -0x1800, 0x3000)
    yaw = player->aimYaw - obj->segment.trans.rotation.x;
    CLAMP(yaw, -0x1000, 0x1000)
    for (i = 0; i < updateRate; i++) {
        player->unk1D0 += (pitch - player->unk1D0) >> 2;
        player->unk1CE += (yaw - player->unk1CE) >> 2;
    }
    if (player->unk1F5 > 0) {
        pitch = player->unk1DA;
        yaw = player->unk1D8;
        player->unk1F5 -= updateRate;
    } else {
        pitch = 0;
        yaw = 0;
    }
    CLAMP(pitch, -80.0f * DEGREES, 80.0f * DEGREES)
    CLAMP(yaw, -20.0f * DEGREES, 20.0f * DEGREES)
    for (i = 0; i < updateRate; i++) {
        player->unk1DE += (pitch - player->unk1DE) >> 4;
        player->unk1DC += (yaw - player->unk1DC) >> 4;
    }
    if (player->unk1F4) {
        pitch = player->unk1D0;
        if (player->recoilTime) {
            pitch += (player->recoil * mathSin(player->recoilTime << 12)) >> 8;
        }
        ADD_JOINT(JOINT_X(6), player->unk1DE);
        ADD_JOINT(JOINT_Y(6), player->unk1DC);
        ADD_JOINT(JOINT_X(4), pitch);
        ADD_JOINT(JOINT_Y(4), yaw);
        ADD_JOINT(JOINT_X(3), pitch);
        ADD_JOINT(JOINT_Y(3), yaw);
    }
}

void hovershipPostLightingStub(ObjectModel_JFG *model, ModelInstance_JFG *modInst, HoverPlayer *player,
                                      s32 updateRate) {
}

/* Plays the animations */
void hovershipUpdateAnimation(Object *obj, HoverPlayer *player, f32 speed, f32 updateRate) {
    f32 blend;

    blend = 1.0f - Powerf(HOVER_LIFT_DAMPING, updateRate);
    switch (OBJ_ANIM(obj)) {
        case 0:
            objAnimDframe(obj, 0.005f, updateRate);
            if (player->speed < -HOVER_MOVING_SPEED || player->speed > HOVER_MOVING_SPEED) {
                objAnimSetMove(obj, 1, obj->segment.unk28);
            }
            player->lift += (0.0f - player->lift) * blend;
            break;
        case 1:
            objAnimDframe(obj, 0.01f, updateRate);
            if (player->speed > -HOVER_IDLE_SPEED && player->speed < HOVER_IDLE_SPEED) {
                objAnimSetMove(obj, 0, obj->segment.unk28);
            }
            if (player->boostTime > HOVER_BOOST_END_TIME) {
                player->lift += (2.0f - player->lift) * blend;
            } else {
                player->lift += (1.0f - player->lift) * blend;
            }
            break;
    }
}

void hovershipClearShotDelay(Object *obj, HoverPlayer *player, s32 updateRate) {
    player->unk538 = 0;
}

/* Keeps the camera inside the level. cameraResolveTrackCollision in charControl.c does the same. */
void hovershipCameraCollision(Vec3f *from, Vec3f *to, f32 height) {
    HoverIntersection hit;
    s32 i;
    s32 done;
    f32 minY;
    f32 maxY;
    f32 y;
    Vec3f pos;
    TrackHeight **heights;
    s32 mode;
    s32 count;
    f32 low;
    f32 high;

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
    count = trackGetHeights(to->x, to->z, 0xC00, &heights);
    while (count--) {
        maxY = heights[count]->y + 1.0f;
        minY = heights[count]->y;
        if (minY < to->y && to->y < maxY) {
            to->y = minY;
        }
    }
    count = trackGetHeights(to->x, to->z, 0xC00, &heights);
    while (count--) {
        high = heights[count]->y;
        low = heights[count]->y - 1.0f;
        if (low < to->y && to->y < high) {
            to->y = high;
        }
    }
    if (mode == 1) {
        count = trackGetHeights(to->x, to->z, 0xC00, &heights);
        if (count) {
            done = FALSE;
            // This search never sets done, so it has no effect.
            for (i = 0; i < count && !done; i++) {
                if (heights[i]->y > from->y) {
                    done = FALSE;
                }
            }
        }
        if (to->y < y) {
            to->y = y;
        }
    }
}

void hovershipCamera(Camera *camera, Object *obj, f32 updateRate) {
    HoverPlayer *player;
    s16 yaw;
    s16 pitch;
    s16 roll;
    s16 angle;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    f32 diff;
    f32 farDist;
    f32 nearDist;
    f32 dist;
    f32 blend;
    f32 turnBlend;
    Vec3f focus;
    Vec3f pos;
    f32 distSq;

    player = (HoverPlayer *) obj->racer;
    player->cameraYawOffset = 0;
    blend = 1.0f;
    turnBlend = 1.0f;
    camSetFOV(60.0f, FALSE);
    dx = camera->trans.x_position - obj->segment.trans.x_position;
    dz = camera->trans.z_position - obj->segment.trans.z_position;
    dist = sqrtf((dx * dx) + (dz * dz));
    if (dist > 225.0f || dist < 105.0f) {
        if (player->cameraSmooth) {
            blend = 1.0f - Powerf(CAMERA_FAR_DAMPING, updateRate);
        }
        gHovershipCameraReset[player->playerIndex] = gHovershipCameraReset[player->playerIndex] + ((1.0f - gHovershipCameraReset[player->playerIndex]) * blend);
    } else {
        if (player->cameraSmooth) {
            blend = 1.0f - Powerf(CAMERA_NEAR_DAMPING, updateRate);
        }
        gHovershipCameraReset[player->playerIndex] = gHovershipCameraReset[player->playerIndex] + ((0.0f - gHovershipCameraReset[player->playerIndex]) * blend);
        if (gHovershipCameraReset[player->playerIndex] < 0.025f) {
            gHovershipCameraReset[player->playerIndex] = 0.0f;
        }
    }
    angle = Arctanf(dx, dz) - obj->segment.trans.rotation.x - 0x8000;
    if (dist > 225.0f && (angle > 0x4000 || angle < -0x4000)) {
        if (player->cameraSmooth) {
            turnBlend = 1.0f - Powerf(CAMERA_FAR_DAMPING, updateRate);
        }
        gHovershipTurnCamera[player->playerIndex] = gHovershipTurnCamera[player->playerIndex] + ((1.0f - gHovershipTurnCamera[player->playerIndex]) * turnBlend);
    } else {
        if (player->cameraSmooth) {
            turnBlend = 1.0f - Powerf(CAMERA_TURN_END_DAMPING, updateRate);
        }
        gHovershipTurnCamera[player->playerIndex] = gHovershipTurnCamera[player->playerIndex] + ((0.0f - gHovershipTurnCamera[player->playerIndex]) * turnBlend);
        if (gHovershipTurnCamera[player->playerIndex] < 0.025f) {
            gHovershipTurnCamera[player->playerIndex] = 0.0f;
        }
    }
    if (gHovershipTurnCamera[player->playerIndex] > 0.0f) {
        angle = 0x8000 - player->moveYaw;
        if (player->cameraSmooth) {
            blend = 1.0f - Powerf(1.0f - (gHovershipTurnCamera[player->playerIndex] * CAMERA_TURN_RATE), updateRate);
        }
        player->cameraYaw = dAngle(player->cameraYaw, angle, blend);
    } else if (player->cameraSmooth) {
        player->cameraYaw = 0x8000 - Arctanf(dx, dz);
    }
    diff = 205.0f - dist;
    radius = diff;
    farDist = diff;
    if (dist > 205.0f) {
        farDist = -diff;
    }
    diff = 125.0f - dist;
    nearDist = diff;
    if (dist > 125.0f) {
        nearDist = -diff;
    }
    if (nearDist < farDist) {
        radius = diff;
    }
    radius = (gHovershipCameraReset[player->playerIndex] * radius) + dist;
    pos.x = (Sinf(player->cameraYaw) * radius) + obj->segment.trans.x_position;
    pos.y = obj->segment.trans.y_position + 60.0f;
    pos.z = obj->segment.trans.z_position - (Cosf(player->cameraYaw) * radius);
    hovershipCameraCollision(&obj->segment.trans.position, &pos, 60.0f);
    if (player->cameraSmooth) {
        blend = 1.0f - Powerf(CAMERA_MOVE_DAMPING, updateRate);
    }
    camera->trans.x_position = ((pos.x - controlcam->trans.x_position) * blend) + controlcam->trans.x_position;
    camera->trans.y_position = ((pos.y - controlcam->trans.y_position) * blend) + controlcam->trans.y_position;
    camera->trans.z_position = ((pos.z - controlcam->trans.z_position) * blend) + controlcam->trans.z_position;
    camera->cam_unk_18 = camera->trans.x_position;
    camera->boomLength = camera->trans.y_position;
    camera->unk20 = camera->trans.z_position;
    focus.x = 0.0f;
    focus.y = 40.0f;
    focus.z = 0.0f;
    pointListRPY(1, &obj->segment.trans.rotation, focus.f, focus.f);
    dx = camera->trans.x_position - (focus.x + obj->segment.trans.x_position);
    dy = camera->trans.y_position - (focus.y + obj->segment.trans.y_position);
    dz = camera->trans.z_position - (focus.z + obj->segment.trans.z_position);
    yaw = 0x8000 - Arctanf(dx, dz);
    pitch = Arctanf(dy, sqrtf((dx * dx) + (dz * dz)));
    roll = 0;
    if (player->cameraSmooth) {
        turnBlend = 1.0f - Powerf(CAMERA_ROTATE_DAMPING, updateRate);
    }
    camera->trans.rotation.x = dAngle(camera->trans.rotation.x, yaw, turnBlend);
    camera->trans.rotation.y = dAngle(camera->trans.rotation.y, pitch, turnBlend);
    camera->trans.rotation.z = dAngle(camera->trans.rotation.z, roll, turnBlend);
    dx = obj->segment.trans.x_position - camera->trans.x_position;
    dz = obj->segment.trans.z_position - camera->trans.z_position;
    distSq = (dx * dx) + (dz * dz);
    dist = sqrtf(distSq);
    if (distSq < 1024.0f) {
        if (distSq != 0.0f) {
            dist = 32.0f / sqrtf(distSq) - 1.0f;
            dx *= dist;
            dz *= dist;
        }
        objMoveXYZ(obj, dx, 0.0f, dz);
    }
}
