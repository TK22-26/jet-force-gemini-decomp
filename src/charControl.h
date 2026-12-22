#ifndef _CHARCONTROL_H
#define _CHARCONTROL_H

#include "common.h"
#include "audio.h"
#include "camera.h"

struct CamLight;
struct CameraFocus;
struct Cone;
struct Flamethrower;

/* Edge the player hangs from or climbs. Same layout as TrackLedge in track.c. Size: 0x20 bytes. */
typedef struct ControlLedge {
    /* 0x00 */ Vec3f start;
    /* 0x0C */ Vec3f end;
    /* 0x18 */ f32 position; // 0 = at the start, 1 = at the end
    /* 0x1C */ Vec4f *plane;
} ControlLedge;

typedef struct ControlPlayer {
    /* 0x000 */ union {
        u8 unk00;
        s8 playerIndex;
    };
    /* 0x001 */ union {
        s8 gravityType;
        s8 character;
        u8 characterId; // Same byte, unsigned
    };
    /* 0x002 */ u8 unk2;
    /* 0x003 */ u8 unk3; // unk2 in the previous update
    /* 0x004 */ f32 unk4;
    /* 0x008 */ u8 pad08[0x10 - 0x8];
    /* 0x010 */ f32 unk10;
    /* 0x014 */ f32 unk14;
    /* 0x018 */ Vec3f unk18;
    /* 0x024 */ u8 pad24[0x3C - 0x24];
    /* 0x03C */ Vec3f unk3C;
    /* 0x048 */ f32 unk48;
    /* 0x04C */ f32 unk4C;
    /* 0x050 */ u8 pad50[0x5C - 0x50];
    /* 0x05C */ f32 unk5C;
    /* 0x060 */ f32 unk60;
    /* 0x064 */ u8 pad64[0x6C - 0x64];
    /* 0x06C */ f32 unk6C;
    /* 0x070 */ f32 unk70;
    /* 0x074 */ u8 pad74[0xB8 - 0x74];
    /* 0x0B8 */ u16 lastSpeech;
    /* 0x0BA */ u8 padBA[0xBC - 0xBA];
    /* 0x0BC */ SoundMask *speechSound;
    /* 0x0C0 */ SoundHandle unkC0; // Sound of the weapon, unk53A is its number
    /* 0x0C4 */ u8 padC4[0xF0 - 0xC4];
    /* 0x0F0 */ SoundMask *unkF0;
    /* 0x0F4 */ Object *levelExit; // Its entry holds the next level. Cleared up to unk100
    /* 0x0F8 */ u8 padF8[0xFC - 0xF8];
    /* 0x0FC */ s32 unkFC; // Selects the boss versions of the character controls. Type unknown
    /* 0x100 */ u8 unk100[0x104 - 0x100];
    /* 0x104 */ s16 cameraYaw;
    /* 0x106 */ s16 prevManualYaw;
    /* 0x108 */ u8 turning;
    /* 0x109 */ u8 turnTimer;
    /* 0x10A */ s16 cameraYawOffset;
    /* 0x10C */ u8 cameraRecentre;
    /* 0x10D */ u8 unk10D;
    /* 0x10E */ s16 unk10E;
    /* 0x110 */ f32 cameraDistBlend;
    /* 0x114 */ f32 cameraFarBlend;
    /* 0x118 */ f32 cameraSideOffset;
    /* 0x11C */ s16 manualYaw;
    /* 0x11E */ s16 unk11E;
    /* 0x120 */ s16 unk120;
    /* 0x122 */ s16 unk122;
    /* 0x124 */ u8 pad124[0x126 - 0x124];
    /* 0x126 */ s16 unk126;
    /* 0x128 */ s16 unk128;
    /* 0x12A */ s16 unk12A;
    /* 0x12C */ s16 unk12C;
    /* 0x12E */ s8 breathTime;
    /* 0x12F */ u8 breathStarted;
    /* 0x130 */ f32 breathPhase;
    /* 0x134 */ f32 breathEffort;
    /* 0x138 */ u8 pad138[0x13C - 0x138];
    /* 0x13C */ s16 halfTurnYaw;
    /* 0x13E */ u8 halfTurning;
    /* 0x13F */ u8 halfTurnStop;
    /* 0x140 */ u8 pad140[0x149 - 0x140];
    /* 0x149 */ s8 unk149;
    /* 0x14A */ s8 unk14A; // One bit per jet flame
    /* 0x14B */ u8 pad14B;
    /* 0x14C */ ControlLedge ledge;
    /* 0x16C */ Object *ledgeObj; // NULL when the ledge belongs to the track
    /* 0x170 */ f32 ledgeStepX; // Moves the player to the ledge, see controlHangOK and controlGrabOK
    /* 0x174 */ f32 ledgeStepZ;
    /* 0x178 */ f32 ledgeY;
    /* 0x17C */ s16 ledgeTurn;
    /* 0x17E */ s16 ledgePitch;
    /* 0x180 */ s16 ledgeRoll;
    /* 0x182 */ s16 ledgeYaw;
    /* 0x184 */ s8 unk184;
    /* 0x185 */ u8 pad185;
    /* 0x186 */ s8 unk186;
    /* 0x187 */ u8 unk187;
    /* 0x188 */ u8 unk188;
    /* 0x189 */ u8 unk189;
    /* 0x18A */ u8 pad18A[0x18E - 0x18A];
    /* 0x18E */ u8 unk18E;
    /* 0x18F */ u8 pad18F[0x192 - 0x18F];
    /* 0x192 */ u8 unk192;
    /* 0x193 */ u8 pad193;
    /* 0x194 */ u8 gravityDisabled;
    /* 0x195 */ u8 pad195;
    /* 0x196 */ u8 unk196;
    /* 0x197 */ u8 pad197;
    /* 0x198 */ u8 unk198;
    /* 0x199 */ u8 pad199;
    /* 0x19A */ u8 unk19A;
    /* 0x19B */ u8 pad19B;
    /* 0x19C */ s8 unk19C; // Fade amount, see controlFadePlayer
    /* 0x19D */ u8 unk19D;
    /* 0x19E */ u8 unk19E;
    /* 0x19F */ u8 unk19F;
    /* 0x1A0 */ Object *unk1A0;
    /* 0x1A4 */ Object *aimTarget;
    /* 0x1A8 */ Object *aimLocks[6];
    /* 0x1C0 */ u8 pad1C0[0x1C6 - 0x1C0];
    /* 0x1C6 */ s16 aimYaw;
    /* 0x1C8 */ s16 aimPitch;
    /* 0x1CA */ s16 aimPointYaw;
    /* 0x1CC */ s16 aimPointPitch;
    /* 0x1CE */ s16 unk1CE;
    /* 0x1D0 */ u8 pad1D0[0x1D4 - 0x1D0];
    /* 0x1D4 */ Object *lookTarget;
    /* 0x1D8 */ s16 unk1D8;
    /* 0x1DA */ s16 unk1DA;
    /* 0x1DC */ u8 pad1DC[0x1E0 - 0x1DC];
    /* 0x1E0 */ s16 unk1E0;
    /* 0x1E2 */ s16 manualPitch;
    /* 0x1E4 */ f32 aimYawVel;
    /* 0x1E8 */ f32 aimPitchVel;
    /* 0x1EC */ f32 zoom;
    /* 0x1F0 */ f32 zoomVel;
    /* 0x1F4 */ s8 unk1F4;
    /* 0x1F5 */ s8 unk1F5;
    /* 0x1F6 */ s8 unk1F6;
    /* 0x1F7 */ u8 unk1F7;
    /* 0x1F8 */ s8 unk1F8;
    /* 0x1F9 */ u8 unk1F9;
    /* 0x1FA */ u8 unk1FA;
    /* 0x1FB */ u8 unk1FB;
    /* 0x1FC */ union {
        s16 splineNode[16]; // Negative when no spline is followed
        struct {
            /* 0x1FC */ s16 splineState; // -2 until the nearest node has been looked up
            /* 0x1FE */ s16 nearestNode;
            /* 0x200 */ s32 unk200;
            /* 0x204 */ f32 unk204;
            /* 0x208 */ Vec3f unk208;
        };
    };
    /* 0x21C */ union {
        u8 splineData[0x23C - 0x21C];
        struct {
            /* 0x21C */ s16 unk21C;
            /* 0x21E */ s16 unk21E;
            /* 0x220 */ s32 unk220;
            /* 0x224 */ f32 unk224;
        };
    };
    /* 0x23C */ struct CameraFocus *cameraFocus;
    /* 0x240 */ s16 tiltList[1]; // Ended by 0x1000. The full length is unknown
    /* 0x242 */ u8 pad242[0x340 - 0x242];
    /* 0x340 */ u8 unk340[0x344 - 0x340]; // Cleared up to unk364
    /* 0x344 */ u8 unk344;
    /* 0x345 */ u8 unk345;
    /* 0x346 */ s16 unk346;
    /* 0x348 */ s16 unk348;
    /* 0x34A */ s16 unk34A;
    /* 0x34C */ f32 unk34C;
    /* 0x350 */ f32 unk350;
    /* 0x354 */ f32 unk354;
    /* 0x358 */ f32 unk358;
    /* 0x35C */ f32 unk35C;
    /* 0x360 */ struct ControlSurface *surface;
    /* 0x364 */ Vec3f unk364[8]; // unk530 entries, copied from surface
    /* 0x3C4 */ Vec3f unk3C4[8];
    /* 0x424 */ Vec3f unk424[8]; // Change of unk364 for each update
    /* 0x484 */ Vec3f unk484[8];
    /* 0x4E4 */ u8 unk4E4[8]; // Surface type under each point
    /* 0x4EC */ s32 unk4EC[8]; // Batch flags under each point
    /* 0x50C */ Object *unk50C;
    /* 0x510 */ union {
        u8 unk510[4]; // Cleared up to unk550
        Object *platform; // Object the player stands on
    };
    /* 0x514 */ Object *unk514; // Object left out of the collision tests
    /* 0x518 */ u32 unk518;
    /* 0x51C */ u32 unk51C;
    /* 0x520 */ s32 unk520; // Batch flags under any point
    /* 0x524 */ Vec3f unk524;
    /* 0x530 */ s8 unk530;
    /* 0x531 */ u8 unk531;
    /* 0x532 */ u8 unk532;
    /* 0x533 */ u8 unk533;
    /* 0x534 */ u8 unk534;
    /* 0x535 */ s8 unk535; // Updates left in the change to another surface
    /* 0x536 */ s16 unk536;
    /* 0x538 */ s8 unk538; // Time until the next shot
    /* 0x539 */ u8 pad539;
    /* 0x53A */ u16 unk53A;
    /* 0x53C */ u8 pad53C;
    /* 0x53D */ s8 unk53D; // Time before the shot
    /* 0x53E */ s16 unk53E; // Charge
    /* 0x540 */ u32 unk540_31 : 1;
    /*       */ u32 unk540_30 : 1;
    /*       */ u32 unk540_28 : 2;
    /*       */ u32 unk540_27 : 1;
    /*       */ u32 unk540_26 : 1;
    /*       */ u32 unk540_25 : 1;
    /*       */ u32 unk540_20 : 5;
    /*       */ u16 unk540_0 : 4;
    /* 0x542 */ u32 unk542 : 8;
    /* 0x543 */ u8 unk543_7 : 1;
    /*       */ u8 unk543_0 : 7;
    /* 0x544 */ Vec3f unk544;
    /* 0x550 */ void *chargeEffect;
    /* 0x554 */ struct CamLight *chargeGlow;
    /* 0x558 */ UnkLight *unk558;
    /* 0x55C */ Object *unk55C;
    /* 0x560 */ Object *unk560;
    /* 0x564 */ struct Flamethrower *flamethrower;
    /* 0x568 */ u8 unk568;
    /* 0x569 */ u8 unk569;
    /* 0x56A */ u8 pad56A[0x56F - 0x56A];
    /* 0x56F */ s8 unk56F; // Damage left to take, one step each update
    /* 0x570 */ Object *attacker;
    /* 0x574 */ u8 cameraSmooth;
    /* 0x575 */ s8 gravityScaleIndex;
    /* 0x576 */ s8 unk576;
    /* 0x577 */ u8 pad577;
    /* 0x578 */ s8 unk578;
    /* 0x579 */ s8 unk579;
    /* 0x57A */ s8 unk57A;
    /* 0x57B */ u8 pad57B;
    /* 0x57C */ f32 groundY;
    /* 0x580 */ u8 pad580[0x585 - 0x580];
    /* 0x585 */ u8 unk585;
    /* 0x586 */ s16 unk586;
    /* 0x588 */ s16 unk588;
    /* 0x58A */ s16 unk58A;
    /* 0x58C */ s16 unk58C;
    /* 0x58E */ u8 pad58E[0x592 - 0x58E];
    /* 0x592 */ s16 unk592;
    /* 0x594 */ u8 pad594[0x598 - 0x594];
    /* 0x598 */ struct Cone *jetCones[4];
    /* 0x5A8 */ s8 jetPhase[4];
    /* 0x5AC */ u8 jetIntensity[4];
    /* 0x5B0 */ u8 jetPoint[4];
    /* 0x5B4 */ u8 jetMatrix[4];
    /* 0x5B8 */ u8 jetState[4];
    /* 0x5BC */ Object *unk5BC;
    /* 0x5C0 */ Object *cutCamera;
    /* 0x5C4 */ u8 pad5C4[0x5C8 - 0x5C4];
    /* 0x5C8 */ s16 unk5C8;
    /* 0x5CA */ s16 unk5CA;
    /* 0x5CC */ Object *unk5CC;
    /* 0x5D0 */ SoundHandle aimSound;
    /* 0x5D4 */ SoundHandle unk5D4;
    /* 0x5D8 */ u8 pad5D8[0x5EE - 0x5D8];
    /* 0x5EE */ u8 unk5EE;
} ControlPlayer;

extern Camera *controlcam;
extern s32 disablejoy;
extern s32 controlReleasedKeys;
extern s32 controlAbsXjoy;
extern s32 controlAbsYjoy;
extern s32 controlDkeys;
extern s32 controlKeys;
extern s32 controlXjoy;
extern s32 controlYjoy;
extern f32 controlchr_gravity;
extern f32 D_800A2DB4_A39B4[];

void charSpeak(Object *obj, u8 soundType);
void charPlaySoundEffect(Object *obj, u8 soundType);
void charAnimSoundTick(Object *obj, f32 prevFrame, f32 speed);
f32 cameraGetBlend(s32 playerIndex);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);
void controlDecapitatePlayer(s32 arg0);
void controlMakeGravity(ControlPlayer *player);
void controlFSUvels(s16 *rotation, ControlPlayer *player);
void controlDisableJoypad(s32 arg0);
void controlReadJoypad(s32 player);
s16 *controlPlayerTiltList(Object *obj);
s16 *controlSidekickTiltList(Object *obj);
void controlClearPlayerSetup(void);
void *controlGetWeaponDef(s32);

#endif
