// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetGameCharacter rl_mainGetGameCharacter
#define controlDisableJoypad rl_controlDisableJoypad
#define controlReadJoypad rl_controlReadJoypad
#define controlMakeGravity rl_controlMakeGravity
#define invulnerabilityCheat rl_invulnerabilityCheat
#define amTunePlay rl_amTunePlay
#define controlKeys rl_controlKeys
#define controlDkeys rl_controlDkeys
#define frontSetInstrumentsHide rl_frontSetInstrumentsHide
#define controlEmptyPlayersHand rl_controlEmptyPlayersHand
#define controlClearAimlocks rl_controlClearAimlocks
#define allweaponsCheat rl_allweaponsCheat
#define disablejoy rl_disablejoy
#define controlSelectWeapon rl_controlSelectWeapon
#define controlModeKeys rl_controlModeKeys
#define controlSelectNextWeapon rl_controlSelectNextWeapon
#define controlSelectPreviousWeapon rl_controlSelectPreviousWeapon
#define mainGetGame rl_mainGetGame
#define quickWeaponKey rl_quickWeaponKey
#define invincibilityShieldTransform rl_invincibilityShieldTransform
#define deformedchars rl_deformedchars
#define modGenAnimMatrices rl_modGenAnimMatrices
#define objMakeGunMtx rl_objMakeGunMtx
#define lightObject rl_lightObject
#define objAnimTextures rl_objAnimTextures
#define controlUpdateWeapon rl_controlUpdateWeapon
#define controlThrowWeapon rl_controlThrowWeapon
#define objAnimSetFrame rl_objAnimSetFrame
#define partUpdateTriggers rl_partUpdateTriggers
#define charSpeak rl_charSpeak
#define Powerf rl_Powerf
#define controlGetManualAim rl_controlGetManualAim
#define camSetZoom rl_camSetZoom
#define dAngle rl_dAngle
#define mathSin rl_mathSin
#define mainPauseDisable rl_mainPauseDisable
#define controlFrozen rl_controlFrozen
#define controlPlayerGunWeight rl_controlPlayerGunWeight
#define objAnimSetMove rl_objAnimSetMove
#define objAnimDframe rl_objAnimDframe
#define charAnimSoundTick rl_charAnimSoundTick
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define controlchr_gravity rl_controlchr_gravity
#define objMoveXYZ rl_objMoveXYZ
#define sqrtf rl_sqrtf
#define hitGetHeights rl_hitGetHeights
#define trackGetHeights rl_trackGetHeights

#include "common.h"
#include "audio.h"
#include "charControl.h"
#include "main.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"

/* ControlPlayer::unk568. */
#include "overlays/boss_motion.h"

#ifdef VERSION_pal
#define BOSS_AIM_DAMPING 0.8035f
#else
#define BOSS_AIM_DAMPING 0.8333f
#endif

#define STATE_WALK 0x0
#define STATE_JUMP 0x3
#define STATE_DEAD 0xA
#define STATE_BOSS 0x20 // Added to the state in the boss arenas

/* Entries of gGirlBossMoves. */
#define MOVE_JUMP 6
#define MOVE_THROW 22
#define MOVE_DIE 24
#define MOVE_FALL 25
#define MOVE_LAND 26
#define MOVE_IDLE 28
#define MOVE_LEFT 32
#define MOVE_RIGHT 33
#define MOVE_THROW_2 49

/* The list of joint rotations holds pairs of a key and an angle. */
#define JOINT_X(joint) ((joint) * 6)
#define JOINT_Y(joint) ((joint) * 6 + 2)
#define JOINT_Z(joint) ((joint) * 6 + 4)
#define JOINT_SCALE 0x4000 // Scale instead of angle, 0x8000 = 1.0
#define JOINT_LIST_END 0x1000
#define ADD_JOINT(key, value)        \
    {                                \
        *gGirlBossJointList = key;   \
        gGirlBossJointList++;        \
        *gGirlBossJointList = value; \
        gGirlBossJointList++;        \
    }

/* Point of the player tested against the track. Same layout as ControlPoint in charControl.c. */
typedef struct BossPoint {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
    /* 0x11 */ u8 rotates;
} BossPoint;

/* Same layout as ControlSurface in charControl.c. Size: 0x14 bytes. */
typedef struct BossSurface {
    /* 0x00 */ BossPoint **points;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ s32 time;
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 radius;
} BossSurface;

/* Animations for one move. */
typedef struct BossMove {
    /* 0x00 */ u8 anim;
    /* 0x01 */ u8 armedAnim;
    /* 0x02 */ u8 unk2;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 unk4;
} BossMove;

/* Same layout as LedgeDef in charControl.c. */
typedef struct BossLedge {
    /* 0x00 */ f32 maxSpeed;
    /* 0x04 */ f32 maxSideSpeed;
    /* 0x08 */ f32 distance;
    /* 0x0C */ f32 endDistance;
    /* 0x10 */ f32 height;
    /* 0x14 */ s32 turnTime;
    /* 0x18 */ s32 moveTime;
} BossLedge;

/* Same layout as MoodEvent in charControl.c. Size: 0x20 bytes. */
typedef struct BossMoodEvent {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ char name[26];
} BossMoodEvent;

/* Follows the mood events here and in charControl.c. Size: 0x10 bytes. */
typedef struct BossUnkParams {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} BossUnkParams;

/* The boss controls' view of ControlPlayer, which pads some of these fields. */
typedef struct BossPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x4 - 0x2];
    /* 0x004 */ f32 unk4;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ u8 padC[0x10 - 0xC];
    /* 0x010 */ f32 speed;
    /* 0x014 */ u8 pad14[0x78 - 0x14];
    /* 0x078 */ Matrix gunMtx;
    /* 0x0B8 */ u8 padB8[0xFC - 0xB8];
    /* 0x0FC */ Object *arena;
    /* 0x100 */ u8 pad100[0x11C - 0x100];
    /* 0x11C */ s16 manualYaw;
    /* 0x11E */ u8 pad11E[0x13E - 0x11E];
    /* 0x13E */ u8 halfTurning;
    /* 0x13F */ u8 pad13F[0x14A - 0x13F];
    /* 0x14A */ s8 unk14A; // One bit per jet flame
    /* 0x14B */ u8 pad14B[0x18E - 0x14B];
    /* 0x18E */ u8 unk18E;
    /* 0x18F */ u8 pad18F[0x19C - 0x18F];
    /* 0x19C */ s8 fade;
    /* 0x19D */ u8 pad19D[0x1A8 - 0x19D];
    /* 0x1A8 */ Object *aimLocks[6];
    /* 0x1C0 */ u8 pad1C0[0x1C6 - 0x1C0];
    /* 0x1C6 */ s16 aimYaw;
    /* 0x1C8 */ s16 aimPitch;
    /* 0x1CA */ s16 aimPointYaw;
    /* 0x1CC */ s16 aimPointPitch;
    /* 0x1CE */ s16 unk1CE;
    /* 0x1D0 */ s16 unk1D0;
    /* 0x1D2 */ u8 pad1D2[0x1DC - 0x1D2];
    /* 0x1DC */ s16 unk1DC;
    /* 0x1DE */ s16 unk1DE;
    /* 0x1E0 */ s16 unk1E0;
    /* 0x1E2 */ s16 manualPitch;
    /* 0x1E4 */ u8 pad1E4[0x1EC - 0x1E4];
    /* 0x1EC */ f32 zoom;
    /* 0x1F0 */ u8 pad1F0[0x1F4 - 0x1F0];
    /* 0x1F4 */ s8 unk1F4;
    /* 0x1F5 */ u8 pad1F5;
    /* 0x1F6 */ s8 recoilTime;
    /* 0x1F7 */ s8 recoil;
    /* 0x1F8 */ s8 unk1F8;
    /* 0x1F9 */ u8 pad1F9[0x240 - 0x1F9];
    /* 0x240 */ s16 jointList[(0x340 - 0x240) / 2]; // Length unknown
    /* 0x340 */ u8 pad340[0x538 - 0x340];
    /* 0x538 */ u8 unk538;
    /* 0x539 */ u8 pad539[0x53D - 0x539];
    /* 0x53D */ u8 unk53D;
    /* 0x53E */ u8 pad53E[0x540 - 0x53E];
    /* 0x540 */ u32 unk540_30 : 2;
    /*       */ u32 unk540_28 : 2;
    /*       */ u32 unk540_27 : 1;
    /*       */ u32 unk540_26 : 1;
    /*       */ u32 unk540_0 : 26;
    /* 0x544 */ Vec3f gunPos;
    /* 0x550 */ u8 pad550[0x568 - 0x550];
    /* 0x568 */ u8 state;
    /* 0x569 */ u8 pad569[0x56B - 0x569];
    /* 0x56B */ s8 landTime;
    /* 0x56C */ u8 pad56C[0x576 - 0x56C];
    /* 0x576 */ s8 unk576;
    /* 0x577 */ s8 throwTime;
    /* 0x578 */ u8 pad578[0x57C - 0x578];
    /* 0x57C */ f32 groundY;
    /* 0x580 */ u8 pad580[0x585 - 0x580];
    /* 0x585 */ s8 weapon;
    /* 0x586 */ u8 pad586[0x5BC - 0x586];
    /* 0x5BC */ Object *shield;
} BossPlayer;

/* Entry of BossPlayer::arena. */
typedef struct BossArenaEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ u16 radius;
} BossArenaEntry;

/* Same layout as ControlModeKeys in charControl.c. */
typedef struct BossModeKeys {
    /* 0x00 */ s32 fire;
    /* 0x04 */ s32 nextWeapon;
    /* 0x08 */ s32 previousWeapon;
    /* 0x0C */ s32 jump;
} BossModeKeys;

/* Same layout as ObjectShadow in objects.c. */
typedef struct BossShadow {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ u8 unkE;
} BossShadow;

typedef struct TrackHeight {
    /* 0x00 */ f32 y;
} TrackHeight;

#define OBJ_ANIM(obj) (((s8 *) (obj))[0x3B])
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_SHADOW(obj) (*(BossShadow **) &(obj)->pad4C[0])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])
#define OBJ_AIM_LOCKED(obj) (&(obj)->pad8C[7]) // One byte per player

extern u8 invulnerabilityCheat;
extern u8 allweaponsCheat;
extern u8 deformedchars;
extern BossModeKeys *controlModeKeys;
extern s32 quickWeaponKey[4];

MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void frontSetInstrumentsHide(s32 hide);
void controlEmptyPlayersHand(Object *obj);
void controlClearAimlocks(ControlPlayer *player);
s32 controlSelectWeapon(Object *obj, ControlPlayer *player, s32 weapon);
void controlSelectNextWeapon(Object *obj, ControlPlayer *player);
void controlSelectPreviousWeapon(Object *obj, ControlPlayer *player);
s32 controlUpdateWeapon(Object *obj, ControlPlayer *player, f32 updateRate);
s32 controlThrowWeapon(s32 weapon);
void controlFrozen(Object *obj, ControlPlayer *player);
s32 controlPlayerGunWeight(ControlPlayer *player);
s32 controlGetManualAim(Object *obj, ControlPlayer *player, s16 yawRange, s16 pitchRange, s32 minPitch, s32 maxPitch,
                        s16 *yawOut, s16 *pitchOut, f32 updateRate);
void invincibilityShieldTransform(Object *shield, f32 scale, f32 height, s32 opacity);
s32 objMakeGunMtx(Object *obj, ModelInstance_JFG *modInst, ObjectModel_JFG *model, s32 weapon, Matrix mtx, f32 *x,
                  f32 *y, f32 *z);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void objAnimTextures(Object *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);
s32 objAnimSetFrame(Object *obj, f32 frame);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void partUpdateTriggers(Object *obj, s32 updateRate);
void camSetZoom(s32 camNo, f32 zoom);
s32 mathSin(s16 angle);
void mainPauseDisable(s32 arg0);
s32 hitGetHeights(f32 x, f32 z, s32 flags, TrackHeight ***heights);
s32 trackGetHeights(f32 x, f32 z, s32 flags, TrackHeight ***heights);

void girlBossUpdateGroundState(Object *obj, BossPlayer *player, f32 updateRate);
void girlBossUpdateJumpState(Object *obj, BossPlayer *player, f32 updateRate);
void girlBossUpdateDeathState(Object *obj, BossPlayer *player, f32 updateRate);
void girlBossAddAimJoints(s16 pitch, s16 yaw, s16 headPitch, s16 headYaw);
s32 girlBossGetGroundMove(BossPlayer *player);
void girlBossSetMove(Object *obj, BossPlayer *player, s32 move, f32 frame);
void girlBossUpdateAnimation(Object *obj, BossPlayer *player, f32 updateRate);
void girlBossUpdatePosition(Object *obj, BossPlayer *player, f32 updateRate);

BossPoint gGirlBossPoints[23] = {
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

BossPoint *gGirlBossPointLists[8][5] = {
    { &gGirlBossPoints[0], &gGirlBossPoints[1], &gGirlBossPoints[2], &gGirlBossPoints[3], &gGirlBossPoints[4] },
    { &gGirlBossPoints[0], &gGirlBossPoints[7], &gGirlBossPoints[8], &gGirlBossPoints[9], &gGirlBossPoints[10] },
    { &gGirlBossPoints[0], &gGirlBossPoints[1], &gGirlBossPoints[1], &gGirlBossPoints[9], &gGirlBossPoints[11] },
    { &gGirlBossPoints[0], &gGirlBossPoints[1], &gGirlBossPoints[2], &gGirlBossPoints[3], &gGirlBossPoints[5] },
    { &gGirlBossPoints[0], &gGirlBossPoints[1], &gGirlBossPoints[1], &gGirlBossPoints[9], &gGirlBossPoints[12] },
    { &gGirlBossPoints[13], &gGirlBossPoints[14], &gGirlBossPoints[15], &gGirlBossPoints[16], &gGirlBossPoints[17] },
    { &gGirlBossPoints[18], &gGirlBossPoints[19], &gGirlBossPoints[20], &gGirlBossPoints[21], &gGirlBossPoints[22] },
    { &gGirlBossPoints[0], &gGirlBossPoints[1], &gGirlBossPoints[2], &gGirlBossPoints[3], &gGirlBossPoints[6] },
};

BossSurface gGirlBossSurfaces[9] = {
    { gGirlBossPointLists[0], 24, 1, 8, 22, 5, 52.0f, 13.0f },
    { gGirlBossPointLists[1], 24, 7, 8, 16, 5, 26.0f, 52.0f },
    { gGirlBossPointLists[2], 28, 1, 8, 22, 5, 39.0f, 13.0f },
    { gGirlBossPointLists[3], 8, 1, 8, 22, 5, 52.0f, 45.0f },
    { gGirlBossPointLists[4], 12, 1, 8, 22, 5, 39.0f, 45.0f },
    { gGirlBossPointLists[5], 16, 1, 8, 22, 1, 52.0f, 20.0f },
    { gGirlBossPointLists[6], 24, 7, 8, 16, 16, 52.0f, 52.0f },
    { gGirlBossPointLists[0], 24, 1, 8, 22, 16, 52.0f, 13.0f },
    { gGirlBossPointLists[7], 8, 1, 8, 22, 5, 52.0f, 45.0f },
};

BossMove gGirlBossMoves[53] = {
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

/* One for each animation. */
f32 gGirlBossAnimSpeeds[53] = {
#ifdef VERSION_pal
    0.014f, 0.011f, 0.008f, 0.014f, 0.014f, 0.0144f, 0.024f, 0.018f, 0.04f, 0.0115f,
    0.0115f, 0.024f, 0.0336f, 0.024f, 0.006f, 0.03f, 0.006f, 0.009f, 0.006f, 0.006f,
    0.006f, 0.006f, 0.021f, 0.006f, 0.012f, 0.012f, 0.04f, 0.014f, 0.006f, 0.014f,
    0.011f, 0.0085f, 0.0115f, 0.0115f, 0.006f, 0.0168f, 0.042f, 0.024f, 0.014f, 0.011f,
    0.0085f, 0.014f, 0.0115f, 0.0115f, 0.0072f, 0.006f, 0.012f, 0.012f, 0.0036f, 0.024f,
    0.024f, 0.0336f, 0.0072f,
#else
    0.014f, 0.011f, 0.008f, 0.014f, 0.014f, 0.012f, 0.02f, 0.015f, 0.0334f, 0.0115f, 0.0115f, 0.02f, 0.028f, 0.02f,
    0.005f, 0.025f, 0.005f, 0.0075f, 0.005f, 0.005f, 0.005f, 0.005f, 0.0175f, 0.005f, 0.01f, 0.01f, 0.0334f,
    0.014f, 0.005f, 0.014f, 0.011f, 0.0085f, 0.0115f, 0.0115f, 0.005f, 0.014f, 0.035f, 0.02f, 0.014f, 0.011f,
    0.0085f, 0.014f, 0.0115f, 0.0115f, 0.006f, 0.006f, 0.01f, 0.01f, 0.003f, 0.02f, 0.02f, 0.028f, 0.006f,
#endif
};

#ifdef VERSION_pal
BossLedge gGirlBossLedge = { 2.1f, 3.0f, 7.0f, 20.0f, 47.0f, 5, 5 };
#else
BossLedge gGirlBossLedge = { 1.75f, 2.5f, 7.0f, 20.0f, 47.0f, 5, 5 };
#endif

s32 D_overlay_52_0000203C[6] = { 2, 4, 2, 8, 16, 64 };

BossMoodEvent gGirlBossMoodEvents[13] = {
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

BossUnkParams D_overlay_52_000021F4[19] = {
    { 0.004f, 0.8f, 0, 0 }, { 0.007f, 0.85f, 0, 0 }, { 0.01f, 0.85f, 0, 0 },  { 0.004f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },   { 0.01f, 0.5f, 0, 0 },
    { 0.01f, 0.5f, 0, 0 },  { 0.01f, 0.5f, 0, 0 },   { 0.004f, 0.5f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.84f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
    { 0.004f, 0.8f, 0, 0 }, { 0.004f, 0.8f, 0, 0 },  { 0.004f, 0.8f, 0, 0 },
};

s16 *gGirlBossJointList;
s16 gGirlBossThrowTime; // BossPlayer::throwTime at the start of the update

void girlBossControl(Object *obj, s32 updateRate) {
    BossPlayer *player;
    Object *target;
    f32 height;
    s32 j;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    MultiCharacter *character;
    s32 weapon;
    s32 i;
    Game *game;
    s32 pad; // Unused, but the stack frame needs it

    player = (BossPlayer *) obj->racer;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    gGirlBossJointList = player->jointList;
    obj->unk84 = 0;
    player->unk1F4 = 15;
    player->unk1F8 = 0;
    if (player->unk18E || player->state == (STATE_BOSS | STATE_DEAD)) {
        controlDisableJoypad(1);
    }
    if (player->state != (STATE_BOSS | STATE_DEAD)) {
        player->state |= STATE_BOSS;
        if (player->manualPitch < -0x800) {
            player->fade += updateRate * 8;
            if (player->fade > 40) {
                player->fade = 40;
            }
        } else if (player->manualPitch > 0x800) {
            player->fade += updateRate * 8;
            if (player->fade > 40) {
                player->fade = 40;
            }
        } else {
            player->fade -= updateRate * 8;
            if (player->fade < 0) {
                player->fade = 0;
            }
        }
    } else {
        player->manualPitch -= player->manualPitch >> 2;
        player->fade -= updateRate * 8;
        if (player->fade < 0) {
            player->fade = 0;
        }
    }
    if (player->state != (STATE_BOSS | STATE_JUMP)) {
        player->groundY = obj->segment.trans.y_position;
    }
    gGirlBossThrowTime = player->throwTime;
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
    controlReadJoypad(player->playerIndex);
    controlMakeGravity((ControlPlayer *) player);
    if (player->unk4 != 0.0f) {
        player->unk4 = 0.0f;
    }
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
    if (player->unk8 < -20.0f) {
        player->unk8 = -20.0f;
    }
    if (player->unk8 > 20.0f) {
        player->unk8 = 20.0f;
    }
    if (obj->unk4C->unk6 < 0x100 && player->state != (STATE_BOSS | STATE_DEAD)) {
        if (invulnerabilityCheat) {
            obj->unk4C->unk6 = 0x2200;
        } else {
            obj->unk4C->unk6 = 0;
            amTunePlay(56);
            player->state = STATE_BOSS | STATE_DEAD;
            controlKeys = 0;
            controlDkeys = 0;
            player->unk53D = 0;
            frontSetInstrumentsHide(TRUE);
            controlEmptyPlayersHand(obj);
            controlClearAimlocks((ControlPlayer *) player);
            girlBossSetMove(obj, player, MOVE_DIE, 0.0f);
        }
        player->fade = 0;
    }
    switch (player->state & ~STATE_BOSS) {
        case STATE_WALK:
            girlBossUpdateGroundState(obj, player, updateRate);
            break;
        case STATE_JUMP:
            girlBossUpdateJumpState(obj, player, updateRate);
            break;
        case STATE_DEAD:
            girlBossUpdateDeathState(obj, player, updateRate);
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
    girlBossUpdateAnimation(obj, player, updateRate);
    girlBossUpdatePosition(obj, player, updateRate);
    if (player->shield != NULL) {
        if ((player->state & ~STATE_BOSS) == 1) {
            invincibilityShieldTransform(player->shield, 1.0f, 0.75f, 120);
        } else {
            invincibilityShieldTransform(player->shield, 1.0f, 1.0f, 120);
        }
    }
    if (deformedchars) {
        s32 joints[6] = { 0, 6, 9, 10, 18, 23 };
        f32 scales[6] = { 0.8f, 1.55f, 1.55f, 1.55f, 1.55f, 1.55f };
        s32 k;

        k = 5;
        do {
            ADD_JOINT(JOINT_X(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
            ADD_JOINT(JOINT_Y(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
            ADD_JOINT(JOINT_Z(joints[k]) | JOINT_SCALE, (u32) (scales[k] * 32768.0f));
        } while (k--);
    }
    *gGirlBossJointList = JOINT_LIST_END;
    gGirlBossJointList++;
    modInst = ((ModelInstance_JFG **) obj->sprites)[OBJ_MODEL_INDEX(obj)];
    if (modInst != NULL && modInst->unkA) {
        model = modInst->objModel;
        modGenAnimMatrices(modInst, model, obj, 1.0f, 0.0f);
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
    switch (controlThrowWeapon(controlUpdateWeapon(obj, (ControlPlayer *) player, updateRate))) {
        case 1:
            if (OBJ_ANIM(obj) == MOVE_THROW) {
                objAnimSetFrame(obj, 0.0f);
            } else {
                girlBossSetMove(obj, player, MOVE_THROW, 0.0f);
            }
            player->throwTime = BOSS_THROW_TIME;
            break;
        case 2:
            if (OBJ_ANIM(obj) == MOVE_THROW_2) {
                objAnimSetFrame(obj, 0.0f);
            } else {
                girlBossSetMove(obj, player, MOVE_THROW_2, 0.0f);
            }
            player->throwTime = BOSS_THROW_TIME;
            break;
    }
    partUpdateTriggers(obj, updateRate);
    if (controlDkeys & R_TRIG) {
        j = 5;
        if (player->aimLocks[5] != NULL) {
            do {
                target = player->aimLocks[j];
                if (target != NULL) {
                    OBJ_AIM_LOCKED(target)[player->playerIndex] = FALSE;
                    player->aimLocks[j] = NULL;
                }
            } while (j--);
        }
    }
}

/* Walking */
void girlBossUpdateGroundState(Object *obj, BossPlayer *player, f32 updateRate) {
    s32 newYaw;
    s32 yaw;
    s16 aimYaw;
    s16 aimPitch;
    f32 blend;
    MultiCharacter *character;

    character = mainGetGameCharacter(player->playerIndex, player->character);
    player->unk576 = 0;
    player->halfTurning = FALSE;
    if (character->unk70 != 7 && (controlModeKeys->jump & controlDkeys)) {
        player->groundY = obj->segment.trans.y_position;
        player->state = STATE_BOSS | STATE_JUMP;
        obj->segment.unk20 += BOSS_JUMP_SPEED;
        girlBossSetMove(obj, player, MOVE_JUMP, 0.0f);
        charSpeak(obj, 0);
    } else if (controlKeys & L_CBUTTONS) {
        player->speed -= BOSS_ACCELERATION * updateRate;
        if (player->speed < -BOSS_WALK_SPEED) {
            player->speed = -BOSS_WALK_SPEED;
        }
    } else if (controlKeys & R_CBUTTONS) {
        player->speed += BOSS_ACCELERATION * updateRate;
        if (player->speed > BOSS_WALK_SPEED) {
            player->speed = BOSS_WALK_SPEED;
        }
    } else {
        player->speed *= Powerf(BOSS_DAMPING, updateRate);
        if (player->speed > -BOSS_STOP_SPEED && player->speed < BOSS_STOP_SPEED) {
            player->speed = 0.0f;
        }
    }
    yaw = player->manualYaw & 0xFFFF;
    player->manualYaw = obj->segment.trans.rotation.x;
    if (gGirlBossThrowTime == 0) {
        if (controlGetManualAim(obj, (ControlPlayer *) player, 0xE38, 0xE38, -0x2AAA, 0x2AAA, &aimYaw, &aimPitch,
                                updateRate)) {
            camSetZoom(player->playerIndex, player->zoom);
        }
    } else {
        aimYaw = player->unk1DC;
        aimPitch = player->unk1DE - player->manualPitch;
    }
    newYaw = player->manualYaw & 0xFFFF;
    player->manualYaw = yaw;
    if (newYaw < yaw && yaw - newYaw >= 0x8000) {
        newYaw += 0x10000;
    }
    if (yaw < newYaw && newYaw - yaw >= 0x8000) {
        yaw += 0x10000;
    }
    if (yaw < newYaw) {
        if (newYaw - yaw > 0x2800) {
            newYaw = yaw + 0x2800;
        }
    } else {
        if (yaw - newYaw > 0x2800) {
            newYaw = yaw - 0x2800;
        }
    }
    obj->segment.trans.rotation.x = newYaw;
    blend = 1.0f - Powerf(BOSS_AIM_DAMPING, updateRate);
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
    girlBossAddAimJoints(aimPitch, aimYaw, player->unk1DE, player->unk1DC);
}

/* Jumping and falling */
void girlBossUpdateJumpState(Object *obj, BossPlayer *player, f32 updateRate) {
    if (obj->segment.unk20 < 0.0f && obj->segment.trans.y_position < player->groundY) {
        player->speed *= Powerf(BOSS_DAMPING, updateRate);
        if (player->speed > -BOSS_STOP_SPEED && player->speed < BOSS_STOP_SPEED) {
            player->speed = 0.0f;
        }
    }
}

/* Dying */
void girlBossUpdateDeathState(Object *obj, BossPlayer *player, f32 updateRate) {
    obj->unk4C->unk6 = 0;
    mainPauseDisable(10);
    player->speed *= Powerf(0.85f, updateRate);
    player->fade = 0;
    if (obj->segment.unk28 == 1.0f) {
        controlFrozen(obj, (ControlPlayer *) player);
    }
}

/* Turns the upper body and the head towards the aim. */
void girlBossAddAimJoints(s16 pitch, s16 yaw, s16 headPitch, s16 headYaw) {
    ADD_JOINT(JOINT_X(3), pitch >> 1);
    ADD_JOINT(JOINT_Y(3), yaw);
    ADD_JOINT(JOINT_X(1), pitch >> 1);
    ADD_JOINT(JOINT_X(10), headPitch - (pitch >> 1));
    ADD_JOINT(JOINT_Y(10), headYaw);
}

/* Returns the move that suits the speed. */
s32 girlBossGetGroundMove(BossPlayer *player) {
    if (player->speed < 0.0f) {
        return MOVE_LEFT;
    }
    if (player->speed > 0.0f) {
        return MOVE_RIGHT;
    }
    return MOVE_IDLE;
}

void girlBossSetMove(Object *obj, BossPlayer *player, s32 move, f32 frame) {
    if (OBJ_ANIM(obj) != MOVE_DIE) {
        if (controlPlayerGunWeight((ControlPlayer *) player)) {
            move = gGirlBossMoves[move].armedAnim;
        } else {
            move = gGirlBossMoves[move].anim;
        }
        if (move != OBJ_ANIM(obj)) {
            objAnimSetMove(obj, move, frame);
        }
    }
}

void girlBossUpdateAnimation(Object *obj, BossPlayer *player, f32 updateRate) {
    f32 speed;
    f32 frame;
    f32 prevFrame;
    f32 nextFrame;
    s32 move;

    move = OBJ_ANIM(obj);
    speed = gGirlBossAnimSpeeds[OBJ_ANIM(obj)];
    prevFrame = obj->segment.unk28;
    frame = obj->segment.unk28;
    nextFrame = speed * updateRate + obj->segment.unk28;
    switch (OBJ_ANIM(obj)) {
        case 16:
        case MOVE_IDLE:
            move = girlBossGetGroundMove(player);
            if (player->speed != 0.0f) {
                frame = 0.25f;
            }
            break;
        case 9:
        case MOVE_LEFT:
            speed *= -player->speed;
            move = girlBossGetGroundMove(player);
            if (player->speed == 0.0f) {
                frame = 0.0f;
            }
            break;
        case 10:
        case MOVE_RIGHT:
            speed *= player->speed;
            move = girlBossGetGroundMove(player);
            if (player->speed == 0.0f) {
                frame = 0.0f;
            }
            break;
        case MOVE_THROW:
        case MOVE_THROW_2:
            if (nextFrame >= 1.0f) {
                move = girlBossGetGroundMove(player);
                frame = 0.0f;
            }
            break;
        case MOVE_FALL:
            if (nextFrame > 1.0f) {
                speed = (1.0f - frame) / updateRate;
            }
            break;
        case MOVE_LAND:
            if (nextFrame > 1.0f) {
                speed = (1.0f - frame) / updateRate;
            }
            if (player->landTime == 0) {
                move = girlBossGetGroundMove(player);
                frame = 0.0f;
            }
            break;
    }
    objAnimDframe(obj, speed, updateRate);
    charAnimSoundTick(obj, prevFrame, speed);
    girlBossSetMove(obj, player, move, frame);
}

/* Moves the player, keeps it inside the arena and on the ground. */
void girlBossUpdatePosition(Object *obj, BossPlayer *player, f32 updateRate) {
    s32 i;
    s32 numTracks;
    s32 numHits;
    f32 dx;
    f32 y;
    f32 dz;
    f32 radius;
    f32 trackY;
    f32 height;
    f32 hitY;
    f32 dist;
    BossArenaEntry *entry;
    TrackHeight **trackHeights;
    TrackHeight **hitHeights;

    y = obj->segment.trans.y_position + 0.1f;
    obj->segment.unk1C = Cosf(player->manualYaw) * player->speed;
#ifdef VERSION_pal
    obj->segment.unk20 -= controlchr_gravity * updateRate * 1.2f;
#else
    obj->segment.unk20 -= controlchr_gravity * updateRate;
#endif
    obj->segment.unk24 = Sinf(player->manualYaw) * -player->speed;
    objMoveXYZ(obj, obj->segment.unk1C * updateRate, obj->segment.unk20 * updateRate, obj->segment.unk24 * updateRate);
    if (player->arena != NULL) {
        entry = (BossArenaEntry *) player->arena->segment.unk3C;
        dx = entry->common.x - obj->segment.trans.x_position;
        dz = entry->common.z - obj->segment.trans.z_position;
        radius = entry->radius;
        dist = sqrtf(dx * dx + dz * dz);
        if (dist > radius && dist > 0.0f) {
            dist = dist / radius - 1.0f;
            objMoveXYZ(obj, dx * dist, 0.0f, dz * dist);
        }
    }
    numHits = hitGetHeights(obj->segment.trans.x_position, obj->segment.trans.z_position, 0x800, &hitHeights);
    numTracks = trackGetHeights(obj->segment.trans.x_position, obj->segment.trans.z_position, 0x800, &trackHeights);
    if (numTracks != 0 || numHits != 0) {
        if (numTracks != 0) {
            for (i = 0; i < numTracks; i++) {
                if (trackHeights[i]->y < y) {
                    break;
                }
            }
            if (i >= numTracks) {
                i = numTracks - 1;
            }
            trackY = trackHeights[i]->y;
        } else {
            trackY = -32000.0f;
        }
        if (numHits != 0) {
            for (i = 0; i < numHits; i++) {
                if (hitHeights[i]->y < y) {
                    break;
                }
            }
            if (i >= numHits) {
                i = numHits - 1;
            }
            hitY = hitHeights[i]->y;
        } else {
            hitY = -32000.0f;
        }
        if (hitY > trackY) {
            height = obj->segment.trans.y_position - hitY;
        } else {
            height = obj->segment.trans.y_position - trackY;
        }
        if (height <= 0.0f) {
            if (player->state == (STATE_BOSS | STATE_JUMP) && OBJ_ANIM(obj) == MOVE_FALL) {
                player->landTime = BOSS_LAND_TIME;
                girlBossSetMove(obj, player, MOVE_LAND, 0.0f);
            } else if (player->state != (STATE_BOSS | STATE_WALK)) {
                girlBossSetMove(obj, player, girlBossGetGroundMove(player), 0.0f);
            }
            if (player->state != (STATE_BOSS | STATE_DEAD)) {
                player->state = STATE_BOSS | STATE_WALK;
            }
            obj->segment.unk20 = 0.0f;
            objMoveXYZ(obj, 0.0f, -height, 0.0f);
        } else if (OBJ_ANIM(obj) == MOVE_JUMP && obj->segment.trans.y_position < player->groundY && height > 25.0f) {
            girlBossSetMove(obj, player, MOVE_FALL, 0.0f);
        } else if (height > 25.0f) {
            if (player->state != (STATE_BOSS | STATE_JUMP)) {
                if (player->state != (STATE_BOSS | STATE_DEAD)) {
                    player->state = STATE_BOSS | STATE_JUMP;
                }
                girlBossSetMove(obj, player, MOVE_FALL, 0.0f);
            }
        }
    }
}
