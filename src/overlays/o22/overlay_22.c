// RunLink resolves these imports on load. Keep the original header prototypes.
#define objSetupObject rl_objSetupObject
#define objFreeObject rl_objFreeObject
#define objGetPlayerNo rl_objGetPlayerNo
#define objGetObjList rl_objGetObjList
#define objAnimDframe rl_objAnimDframe
#define objMoveXYZ rl_objMoveXYZ
#define hitInitObjectHit rl_hitInitObjectHit
#define partUpdateTriggers rl_partUpdateTriggers
#define robotBorder rl_robotBorder
#define robotButton rl_robotButton
#define robotMission rl_robotMission
#define robotTime rl_robotTime
#define robotCollected rl_robotCollected
#define robotDestroyed rl_robotDestroyed
#define robotFlags rl_robotFlags
#define robottargetInit rl_robottargetInit
#define robotcollectableInit rl_robotcollectableInit
#define animswitchInit rl_animswitchInit
#define glassInit rl_glassInit
#define cooperativeGame rl_cooperativeGame
#define globalflags rl_globalflags
#define front_text rl_front_text
#define frontGetMode rl_frontGetMode
#define joyGetPressed rl_joyGetPressed
#define mainGetGameCharacter rl_mainGetGameCharacter
#define mainGetNextCharacter rl_mainGetNextCharacter
#define mainGetGame rl_mainGetGame
#define mainGetGameFlag rl_mainGetGameFlag
#define mainSetGameFlag rl_mainSetGameFlag
#define mainAnyoneHas rl_mainAnyoneHas
#define mainPlayerCollected rl_mainPlayerCollected
#define mainPauseDisable rl_mainPauseDisable
#define mainSetPauseMode rl_mainSetPauseMode
#define mainSetGameWindow rl_mainSetGameWindow
#define mainGameWindowChanging rl_mainGameWindowChanging
#define mainGameWindowSize rl_mainGameWindowSize
#define mainChangeLevel rl_mainChangeLevel
#define levelGetLevel rl_levelGetLevel
#define animseqStartNoisyFade rl_animseqStartNoisyFade
#define animseqSetupGroup rl_animseqSetupGroup
#define fadeA rl_fadeA
#define fadeCount rl_fadeCount
#define animTemp rl_animTemp
#define setupClearScreen rl_setupClearScreen
#define amSndPlay rl_amSndPlay
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndStopXYZ rl_amSndStopXYZ
#define amTuneGetSeqNo rl_amTuneGetSeqNo
#define amTuneSetFadeScaled rl_amTuneSetFadeScaled
#define amTuneSetVolume rl_amTuneSetVolume
#define amTunePlay rl_amTunePlay
#define amDittyPlay rl_amDittyPlay
#define viGetCurrentSize rl_viGetCurrentSize
#define camGetPtr rl_camGetPtr
#define camSetScissor rl_camSetScissor
#define camGetFOV rl_camGetFOV
#define camSetFOV rl_camSetFOV
#define camSetNo rl_camSetNo
#define camOverrideProjScales rl_camOverrideProjScales
#define camSetView rl_camSetView
#define camResetView rl_camResetView
#define camStandardPersp rl_camStandardPersp
#define camPushModelMtx rl_camPushModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define rcpClearZBuffer rl_rcpClearZBuffer
#define rcpTileWrite rl_rcpTileWrite
#define NullTextureOffsets rl_NullTextureOffsets
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define texDPInit rl_texDPInit
#define fontBackground rl_fontBackground
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define sprintf rl_sprintf
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define dAngle rl_dAngle

#include "common.h"
#include "anim.h"
#include "audio.h"
#include "camera.h"
#include "font.h"
#include "fx.h"
#include "gameVi.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "textures.h"
#include "overlays/animseq.h"

#define BEHAVIOR_GLASS 78
#define BEHAVIOR_SIDEKICK_PAD 93
#define BEHAVIOR_ANIM_SWITCH 96
#define BEHAVIOR_ROBOT_TARGET 102
#define BEHAVIOR_ROBOT_COLLECTABLE 103
#define BEHAVIOR_ROBOT_CHECK 104

#define OBJECT_PAD_LIGHTS 0x2C2

#define SOUND_PAD_HUM 0xFC
#define SOUND_MENU_SELECT 0x16B
#define SOUND_MENU_MOVE 0x16C

#define TUNE_ROBOT_MISSION 0x59
#define DITTY_MISSION_DONE 0xF
#define DITTY_MISSION_RECORD 0x2B

#ifdef VERSION_pal
#define ROBOT_TEXT(id) ((id) + 1)
#define ROBOT_FPS 50
#else
#define ROBOT_TEXT(id) (id)
#define ROBOT_FPS 60
#endif

#ifdef VERSION_jpn
#define OBJECTIVE_HEADING_Y 151
#define OBJECTIVE_FIRST_Y 168
#define OBJECTIVE_SPACING 12
#define MISSION_TITLE_Y 24
#define MISSION_PROMPT_Y 132
#define RANK_TIME(standard, japan) (japan)
#else
#define OBJECTIVE_HEADING_Y 158
#define OBJECTIVE_FIRST_Y 170
#define OBJECTIVE_SPACING 10
#define MISSION_TITLE_Y 26
#define MISSION_PROMPT_Y 134
#define RANK_TIME(standard, japan) (standard)
#endif

#define TEXT_NONE ROBOT_TEXT(0x157)
#define TEXT_SELECT_MISSION ROBOT_TEXT(0x1D5)
#define TEXT_PRIMARY_OBJECTIVES ROBOT_TEXT(0x1D6)
#define TEXT_SECONDARY_OBJECTIVES ROBOT_TEXT(0x1D7)
#define TEXT_COLLECTED ROBOT_TEXT(0x203)
#define TEXT_DESTROYED ROBOT_TEXT(0x204)

#define ROBOT_MISSION_COUNT 6
#define ROBOT_OBJECTIVE_TEXT_COUNT 20
#define ROBOT_RANK_COUNT 11
#define ROBOT_MENU_TEXT_COUNT 10

// Menu page shown beside the robot.
#define PAGE_PRIMARY 0
#define PAGE_SECONDARY 1
#define PAGE_COUNTERS 2

// Entries of gTimeFormat that write a character instead of a digit.
#define TIME_COLON -1
#define TIME_POINT -2

/* Named by diRcpTexDma in src/diRcp.c. Same definitions as src/objects.c. */
#define OBJ_ENTRY(obj) (*(LevelObjectEntryCommon **) &(obj)->segment.unk3C)

#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                       \
    {                                                                                  \
        Gfx *_g = (Gfx *) (pkt);                                                       \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);     \
        _g->words.w1 = (unsigned int) (vtxOffset);                                     \
    }
#define gSPLoadTextureOffsets(pkt, offsets, count) gDma1p(pkt, G_TEXDMA, offsets, (count) * 4, 0)
#define NUM_TEXTURE_OFFSETS 20

// Values passed to robotUpdateObjectives.
typedef enum RobotObjectiveType {
    ROBOT_OBJECTIVE_COLLECT,
    ROBOT_OBJECTIVE_TARGET,
    ROBOT_OBJECTIVE_CHECK
} RobotObjectiveType;

typedef enum SidekickPadState {
    PAD_IDLE,
    PAD_ENTER,
    PAD_OPEN_WINDOW,
    PAD_FADE,
    PAD_MENU,
    PAD_START,
    PAD_CANCEL,
    PAD_MISSION,
    PAD_RESULTS,
    PAD_RETRY,
    PAD_LEAVE,
    PAD_CHANGE_LEVEL
} SidekickPadState;

typedef struct RobotObjectiveEntry {
    /* 0x00 */ u8 text;
    /* 0x01 */ u8 type;
    /* 0x02 */ u16 value; // Count, or the check flags
} RobotObjectiveEntry;

typedef struct RobotRank {
    /* 0x00 */ u16 time; // Seconds
    /* 0x02 */ u8 collected;
    /* 0x03 */ u8 destroyed;
    /* 0x04 */ u16 flags;
} RobotRank;

/* Size: 0x40 bytes */
typedef struct RobotMissionDef {
    /* 0x00 */ u16 time;
    /* 0x02 */ u8 primaryCount;
    /* 0x03 */ u8 secondaryCount;
    /* 0x04 */ RobotObjectiveEntry primary[3];
    /* 0x10 */ RobotObjectiveEntry secondary[3];
    /* 0x1C */ RobotRank ranks[6];
} RobotMissionDef;

typedef struct SidekickPadEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 radius;
    /* 0x0B */ s8 minY;
    /* 0x0C */ s8 maxY;
    /* 0x0D */ u8 mission;
} SidekickPadEntry;

typedef struct RobotPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x104 - 0x2];
    /* 0x104 */ s16 cameraYaw;
    /* 0x106 */ u8 pad106[0x10D - 0x106];
    /* 0x10D */ u8 robotActive;
    /* 0x10E */ u8 pad10E[0x50C - 0x10E];
    /* 0x50C */ Object *robot;
    /* 0x510 */ u8 pad510[0x568 - 0x510];
    /* 0x568 */ u8 unk568;
    /* 0x569 */ u8 pad569[0x594 - 0x569];
    /* 0x594 */ f32 lift;
    /* 0x598 */ u8 pad598[0x5C8 - 0x598];
    /* 0x5C8 */ s16 invincibleTimer;
} RobotPlayer;

typedef struct Robot {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ u8 padC[0x1C - 0xC];
    /* 0x1C */ s16 missionTime;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ u8 pad20[0x60 - 0x20];
    /* 0x60 */ Vec3s rotation;
    /* 0x66 */ u8 pad66[0x90 - 0x66];
    /* 0x90 */ s16 unk90;
} Robot;

typedef struct SidekickPad {
    /* 0x00 */ f32 radius;
    /* 0x04 */ f32 minY;
    /* 0x08 */ f32 maxY;
    /* 0x0C */ RobotPlayer *player;
    /* 0x10 */ SoundMask *sound;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 mission;
    /* 0x16 */ u8 active;
    /* 0x17 */ u8 state;
    /* 0x18 */ u8 bobAngle;
    /* 0x19 */ s8 timer;
    /* 0x1A */ s8 tune; // -1 when the music stays the same
    /* 0x1B */ u8 createLights;
    /* 0x1C */ Object *lights;
} SidekickPad;

typedef struct RobotCheck {
    /* 0x00 */ u8 pad0[0x16];
    /* 0x16 */ s16 type; // 0 = where the robot starts
} RobotCheck;

// The header field that holds the assets loaded with an object.
typedef struct SidekickPadHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ void **assets;
} SidekickPadHeader;

// View of Object with the fields used to draw the prize.
typedef struct RobotPrize {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x54 - 0x18];
    /* 0x54 */ void *lighting;
    /* 0x58 */ u8 pad58[0x6C - 0x58];
    /* 0x6C */ ModelInstance_JFG **models;
    /* 0x70 */ u8 pad70[0x88 - 0x70];
    /* 0x88 */ s32 prevYaw;
    /* 0x8C */ s32 prevYaw2;
} RobotPrize;

/* Same layout as DrawTexture in src/rcpFast3d.c. */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

/* The same object is created by the transformer in overlay 129. */
typedef struct PadLight {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 unk2;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s8 unk4;
    /* 0x05 */ s8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 red;
    /* 0x08 */ u8 green;
    /* 0x09 */ u8 blue;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
} PadLight;

typedef struct PadLightsEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 count;
    /* 0x0B */ PadLight lights[8];
} PadLightsEntry;

typedef struct PadLights {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 brightness;
} PadLights;

s16 gMissionText[ROBOT_MISSION_COUNT] = {
    ROBOT_TEXT(0x1CF), ROBOT_TEXT(0x1D0), ROBOT_TEXT(0x1D1), ROBOT_TEXT(0x1D2), ROBOT_TEXT(0x1D3),
    ROBOT_TEXT(0x1D4),
};
s16 gObjectiveText[ROBOT_OBJECTIVE_TEXT_COUNT] = {
    ROBOT_TEXT(0x1D8), ROBOT_TEXT(0x1D9), ROBOT_TEXT(0x1DA), ROBOT_TEXT(0x1DB), ROBOT_TEXT(0x1DC),
    ROBOT_TEXT(0x1DD), ROBOT_TEXT(0x1DE), ROBOT_TEXT(0x1DF), ROBOT_TEXT(0x1E0), ROBOT_TEXT(0x1E1),
    ROBOT_TEXT(0x1E2), ROBOT_TEXT(0x1E3), ROBOT_TEXT(0x1E4), ROBOT_TEXT(0x1E5), ROBOT_TEXT(0x1E6),
    ROBOT_TEXT(0x1E7), ROBOT_TEXT(0x20D), ROBOT_TEXT(0x20E), ROBOT_TEXT(0x20F), ROBOT_TEXT(0x210),
};
s16 gRankText[ROBOT_RANK_COUNT] = {
    ROBOT_TEXT(0x1E8), ROBOT_TEXT(0x1E9), ROBOT_TEXT(0x1EA), ROBOT_TEXT(0x1EB), ROBOT_TEXT(0x1EC),
    ROBOT_TEXT(0x1ED), ROBOT_TEXT(0x205), ROBOT_TEXT(0x1EE), ROBOT_TEXT(0x1EF), ROBOT_TEXT(0x205),
    ROBOT_TEXT(0x1F0),
};
s16 gMenuText[ROBOT_MENU_TEXT_COUNT] = {
    ROBOT_TEXT(0x1F1), ROBOT_TEXT(0x1F2), ROBOT_TEXT(0x1F3), ROBOT_TEXT(0x1F4), ROBOT_TEXT(0x1F5),
    ROBOT_TEXT(0x1F6), ROBOT_TEXT(0x1F7), ROBOT_TEXT(0x1F8), ROBOT_TEXT(0x1F2), ROBOT_TEXT(0x1F5),
};
RobotMissionDef gMissions[ROBOT_MISSION_COUNT] = {
    {
        1500, 3, 2,
        { { 16, ROBOT_OBJECTIVE_COLLECT, 4 }, { 17, ROBOT_OBJECTIVE_TARGET, 4 }, { 0, ROBOT_OBJECTIVE_CHECK, 0x8000 } },
        { { 18, ROBOT_OBJECTIVE_COLLECT, 16 }, { 19, ROBOT_OBJECTIVE_TARGET, 10 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 150, 4, 4, 0x8000 }, { 90, 6, 5, 0x8000 }, { 75, 8, 6, 0x8000 },
          { RANK_TIME(62, 65), 12, 8, 0x8000 }, { RANK_TIME(57, 62), 16, 10, 0x8000 } },
    },
    {
        1500, 3, 3,
        { { 1, ROBOT_OBJECTIVE_COLLECT, 4 }, { 2, ROBOT_OBJECTIVE_CHECK, 0x300 }, { 3, ROBOT_OBJECTIVE_CHECK, 0x800 } },
        { { 4, ROBOT_OBJECTIVE_COLLECT, 8 }, { 5, ROBOT_OBJECTIVE_CHECK, 0x700 }, { 6, ROBOT_OBJECTIVE_CHECK, 0x1000 } },
        { { 150, 4, 2, 0xB00 }, { 90, 4, 2, 0xB00 }, { 75, 5, 3, 0xB00 }, { RANK_TIME(60, 65), 6, 4, 0x1F00 }, { RANK_TIME(55, 60), 8, 4, 0x1F00 } },
    },
    {
        1500, 2, 1,
        { { 7, ROBOT_OBJECTIVE_COLLECT, 15 }, { 8, ROBOT_OBJECTIVE_CHECK, 0x8000 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 9, ROBOT_OBJECTIVE_COLLECT, 50 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 150, 15, 0, 0x8000 }, { 90, 24, 0, 0x8000 }, { 80, 32, 0, 0x8000 }, { RANK_TIME(60, 65), 40, 0, 0x8000 }, { RANK_TIME(54, 60), 50, 0, 0x8000 } },
    },
    {
        1500, 2, 1,
        { { 10, ROBOT_OBJECTIVE_COLLECT, 8 }, { 11, ROBOT_OBJECTIVE_CHECK, 0x8000 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 12, ROBOT_OBJECTIVE_COLLECT, 24 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 150, 8, 0, 0x8000 }, { 90, 12, 0, 0x8000 }, { 80, 15, 0, 0x8000 }, { 70, 18, 0, 0x8000 }, { RANK_TIME(58, 65), 24, 0, 0x8000 } },
    },
    {
        600, 2, 0,
        { { 13, ROBOT_OBJECTIVE_COLLECT, 3 }, { 14, ROBOT_OBJECTIVE_CHECK, 0x100 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 601, 3, 0, 0x100 }, { 601, 3, 0, 0x100 }, { 601, 3, 0, 0x100 }, { 601, 3, 0, 0x100 }, { 600, 3, 0, 0x100 } },
    },
    {
        600, 1, 0,
        { { 15, ROBOT_OBJECTIVE_CHECK, 0x8000 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 }, { 0, ROBOT_OBJECTIVE_CHECK, 0 } },
        { { 601, 0, 0, 0x8000 }, { 601, 0, 0, 0x8000 }, { 601, 0, 0, 0x8000 }, { 601, 0, 0, 0x8000 }, { 600, 0, 0, 0x8000 } },
    },
};
s16 gPrizeObjects[ROBOT_RANK_COUNT] = {
    -1, 0x243, 0x242, 0x241, 0x240, 0x27, 3, 0x24D, 0x175, 3, 0x5E,
};
u8 gRankRed[ROBOT_RANK_COUNT] = { 255, 0, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
u8 gRankGreen[ROBOT_RANK_COUNT] = { 0, 255, 128, 255, 224, 192, 192, 192, 192, 192, 192 };
u8 gRankBlue[ROBOT_RANK_COUNT] = { 0, 0, 64, 255, 16, 64, 64, 64, 64, 64, 64 };
UnkScreenStruct gPadFadeIn = { 128, 0, 0, 0, 15, 65535 };
UnkScreenStruct gPadFadeOut = { 0, 0, 0, 0, 15, 0 };
s32 gMission = 0;
RobotMissionDef *gMissionDef = NULL;
s8 gRank = -1; // -1 while no mission has been completed
RobotPrize *gPrize = NULL;
s8 gRankResult = 0; // 1 = no better than before, 2 = new best
u8 gObjectivesDone = 0; // One bit for each objective, the secondary ones follow the primary ones
u8 gObjectivesShown = 0;
s16 gPadDelay = 0;
s16 gHudOpacity = 0;
s16 gHudFade = 0;
u8 gHudPage = PAGE_PRIMARY;
s8 gMenuFirst = 0;
s8 gMenuCount = 2;
s8 gMenuButton = 0;
PadLightsEntry gPadLights = {
    { OBJECT_PAD_LIGHTS, 0, 0, 0, 0, 0 },
    8,
    {
        { 0, 0x40, 0, 0, 45, 20, 0, 255, 255, 0, 10, 8, 9, 0 },
        { 0x61, 0, 0, 0, 20, 45, 0, 128, 255, 0, 10, 8, 10, 0 },
        { 0, 0xC0, 0, 0, -20, 45, 0, 0, 255, 0, 10, 8, 11, 0 },
        { 0x61, 0x80, 0, 0, -45, 20, 0, 0, 255, 128, 10, 8, 12, 0 },
        { 0, 0x40, 0, 0, -30, 25, 0, 0, 255, 255, 10, 8, 12, 0 },
        { 0x61, 0, 0, 0, 15, -25, 0, 0, 128, 255, 10, 8, 11, 0 },
        { 0, 0xC0, 0, 0, -30, 15, 0, 0, 0, 255, 10, 8, 10, 0 },
        { 0x61, 0x80, 0, 0, 25, 40, 0, 128, 128, 255, 10, 8, 9, 0 },
    },
};
Gfx gHudBackgroundDL[] = {
    gsDPPipeSync(),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
    gsDPSetCombineLERP(NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, 1, NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, 1),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_OPA_SURF | G_RM_OPA_SURF2),
    gsDPSetPrimColor(0, 0, 0, 16, 48, 255),
    gsDPSetEnvColor(0, 0, 16, 255),
    gsSPEndDisplayList(),
};
// Digits of a time in hundredths of a second. Zero ends the list.
s32 gTimeFormat[] = { 60000, 6000, TIME_COLON, 1000, 100, TIME_POINT, 10, 1, 0 };

f32 gPadCameraX;
f32 gPadCameraY;
f32 gPadCameraZ;
f32 gPadCameraDist;
f32 gPadCameraHeight;
s16 gPadCameraYaw;
s16 gPadCameraSpin;
s16 gPadCameraSmooth;

extern TextureHeader *rl_robotButton[3];
extern ModelInstance_JFG *robotBorder;
extern u8 robotMission;
extern s32 robotTime; // In video frames
extern u8 robotCollected;
extern u8 robotDestroyed;
extern u16 robotFlags;
extern u8 cooperativeGame;
extern char **front_text;
extern s16 fadeA;
extern s16 fadeCount;
extern s32 animTemp;
extern u32 NullTextureOffsets[NUM_TEXTURE_OFFSETS];

void objFreeObject(Object *obj);
Object *objGetPlayerNo(s32 playerNo);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void partUpdateTriggers(Object *obj, s32 updateRate);
void robottargetInit(Object *obj, void *entry);
void robotcollectableInit(Object *obj, void *entry);
void animswitchInit(Object *obj, void *entry);
void glassInit(Object *obj, void *entry);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainGetNextCharacter(void);
s32 mainGetGameFlag(s32 flag);
s32 mainAnyoneHas(s32 item);
void mainPlayerCollected(s32 playerIndex, s32 character, s32 item);
void mainPauseDisable(s32 arg0);
void mainSetPauseMode(s32 mode);
void mainSetGameWindow(s32 x1, s32 y1, s32 x2, s32 y2, s32 newX1, s32 newY1, s32 newX2, s32 newY2, s32 duration);
s16 mainGameWindowChanging(void);
void mainGameWindowSize(s32 *x1, s32 *y1, s32 *x2, s32 *y2);
void amTuneSetFadeScaled(f32 fade, u8 volume);
void amTuneSetVolume(u8 volume);
void amDittyPlay(u8 seqID);
f32 camGetFOV(void);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camStandardPersp(Gfx **dList, Mtx **mtx);
void rcpClearZBuffer(Gfx **dList, u32 width, u32 height, s32 x1, s32 y1, s32 x2, s32 y2);
// rcpFast3d.c takes the colours as u8. The code here passes full words.
void rcpTileWrite(Gfx **dList, DrawTexture *element, s32 xPos, s32 yPos, u8 red, u8 green, u8 blue, u8 alpha);
void lightObject(RobotPrize *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);

// These two exported functions are also called through the import table.
extern void rl_sidekickpadCameraInit(Object *obj, s32 yaw, s32 smooth);
extern void rl_sidekickpadCamera(Camera *camera, s32 updateRate);

void robotDrawHudBackground(Gfx **dList, s32 updateRate);
void robotDrawFrameAndPrize(Gfx **dList, Mtx **mtx, s32 updateRate);
void robotResetMission(s32 mission);
void robotStartMission(RobotPlayer *player);
void robotMoveToStart(Robot *robot);
void robotStopMission(RobotPlayer *player);
void robotAwardMissionRank(RobotPlayer *player);

// Create the lights around the pad and fade them with its state.
void sidekickpadUpdateLights(Object *obj, SidekickPad *pad, s32 updateRate) {
    PadLights *lights;

    if (pad->createLights) {
        gPadLights.common.x = obj->segment.trans.x_position;
        gPadLights.common.y = obj->segment.trans.y_position + 70.0f;
        gPadLights.common.z = obj->segment.trans.z_position;
        pad->createLights = FALSE;
        pad->lights = objSetupObject(&gPadLights.common, OBJECT_SPAWN_UNK01);
    }
    if (pad->lights != NULL) {
        lights = (PadLights *) pad->lights->racer;
        if (pad->state != PAD_IDLE) {
            lights->brightness += updateRate * 4;
            if (lights->brightness > 255) {
                lights->brightness = 255;
            }
        } else {
            lights->brightness -= updateRate * 16;
            if (lights->brightness < 0) {
                lights->brightness = 0;
            }
        }
    }
}

void sidekickpadInit(Object *obj, SidekickPadEntry *entry) {
    SidekickPad *pad;

    pad = (SidekickPad *) obj->racer;
    pad->radius = (u32) entry->radius;
    pad->minY = obj->segment.trans.y_position + entry->minY;
    pad->maxY = obj->segment.trans.y_position + entry->maxY;
    pad->player = NULL;
    pad->sound = NULL;
    pad->unk14 = 0;
    pad->mission = entry->mission;
    pad->active = FALSE;
    pad->state = PAD_IDLE;
    pad->timer = 0;
    pad->tune = -1;
    pad->createLights = TRUE;
    pad->lights = NULL;
    robotBorder = ((SidekickPadHeader *) obj->segment.header)->assets[0];
    robotButton[0] = ((SidekickPadHeader *) obj->segment.header)->assets[1];
    robotButton[1] = ((SidekickPadHeader *) obj->segment.header)->assets[2];
    robotButton[2] = ((SidekickPadHeader *) obj->segment.header)->assets[3];
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    obj->unk88 = 0;
}

void sidekickpadControl(Object *obj, s32 updateRate) {
    s32 pressed;
    s32 state;
    f32 dx;
    f32 y;
    f32 dz;
    Object *player;
    RobotPlayer *playerData;
    MultiCharacter *character;
    SidekickPad *pad;

    pad = (SidekickPad *) obj->racer;
    player = objGetPlayerNo(0);
    playerData = (RobotPlayer *) player->racer;
    character = mainGetGameCharacter(playerData->playerIndex, playerData->character);
    pressed = joyGetPressed(playerData->playerIndex);
    if (cooperativeGame) {
        pressed |= joyGetPressed(1);
    }
    pad->active = FALSE;
    obj->unk84 = 0;
    sidekickpadUpdateLights(obj, pad, updateRate);
    state = pad->state;
    switch (state) {
        case PAD_IDLE:
            dx = player->segment.trans.x_position - obj->segment.trans.x_position;
            y = player->segment.trans.y_position;
            dz = player->segment.trans.z_position - obj->segment.trans.z_position;
            if (dx * dx + dz * dz < 90000.0f) {
                pad->active = TRUE;
                if ((pressed & A_BUTTON) && playerData->robot != NULL && !playerData->unk568 &&
                    player->unk4C->unk6 >= 256 && (character->unk12 > 0 || pad->mission == 5) &&
                    dx * dx + dz * dz < pad->radius * pad->radius && y < pad->maxY && pad->minY < y) {
                    pad->player = playerData;
                    pad->state = PAD_ENTER;
                    playerData->robotActive = 2;
                    rl_sidekickpadCameraInit(obj, 0, TRUE);
                    mainPauseDisable(10);
                    robotResetMission(pad->mission);
                }
            }
            break;
        case PAD_ENTER:
            mainPauseDisable(10);
            gPadDelay -= updateRate;
            if (gPadDelay <= 0) {
                gHudFade = 0;
                gHudOpacity = 1;
                gMenuCount = 0;
                mainSetGameWindow(0, 0, 320, 240, 24, 30, 168, 138, 32);
                pad->state = PAD_OPEN_WINDOW;
            }
            break;
        case PAD_OPEN_WINDOW:
            mainPauseDisable(10);
            if (!mainGameWindowChanging()) {
                gHudFade = 1;
                gMenuFirst = 0;
                gMenuCount = 2;
                gMenuButton = 0;
                pad->state = PAD_FADE;
                animseqStartNoisyFade(0, 64, 255, 255, 20);
            }
            break;
        case PAD_FADE:
            mainPauseDisable(10);
            if (fadeA == 255) {
                animseqSetupGroup(1);
                fadeA = 255;
                pad->state = PAD_MENU;
            }
            break;
        case PAD_MENU:
            mainPauseDisable(10);
            gObjectivesShown = animTemp;
            if (pressed & (A_BUTTON | START_BUTTON)) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                if (amTuneGetSeqNo() != TUNE_ROBOT_MISSION) {
                    amTuneSetFadeScaled(0.25f, 0);
                    pad->timer = ROBOT_FPS / 4;
                    pad->tune = TUNE_ROBOT_MISSION;
                } else {
                    pad->timer = 0;
                    pad->tune = -1;
                }
                pad->state = PAD_START;
            } else if (pressed & B_BUTTON) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                if (amTuneGetSeqNo() != levelGetLevel()->seqNum) {
                    amTuneSetFadeScaled(0.25f, 0);
                    pad->timer = ROBOT_FPS / 4;
                    pad->tune = levelGetLevel()->seqNum;
                } else {
                    pad->timer = 0;
                    pad->tune = -1;
                }
                pad->state = PAD_CANCEL;
            }
            break;
        case PAD_START:
            mainPauseDisable(10);
            pad->timer -= updateRate;
            if (pad->timer <= 0) {
                robotStartMission(pad->player);
                animseqSetupGroup(0);
                setupClearScreen(&gPadFadeIn);
                mainSetGameWindow(24, 30, 168, 138, 0, 0, 320, 240, -1);
                gHudFade = 0;
                gHudOpacity = 0;
                pad->state = PAD_MISSION;
                if (pad->mission != 5) {
                    character->unk12--;
                }
                if (pad->tune != -1) {
                    amTunePlay(pad->tune);
                    amTuneSetVolume(127);
                    pad->tune = -1;
                }
            }
            break;
        case PAD_CANCEL:
            mainPauseDisable(10);
            pad->timer -= updateRate;
            if (pad->timer <= 0) {
                playerData = pad->player;
                playerData->robotActive = 4;
                rl_sidekickpadCameraInit(obj, playerData->cameraYaw, FALSE);
                rl_sidekickpadCamera(camGetPtr(), 2);
                animseqSetupGroup(0);
                setupClearScreen(&gPadFadeIn);
                mainSetGameWindow(24, 30, 168, 138, 0, 0, 320, 240, -1);
                gHudFade = 0;
                gHudOpacity = 0;
                pad->state = PAD_IDLE;
                if (pad->tune != -1) {
                    amTunePlay(pad->tune);
                    amTuneSetVolume(127);
                    pad->tune = -1;
                }
            }
            break;
        case PAD_MISSION:
            if (pad->player->robotActive == 0) {
                pad->state = PAD_IDLE;
            } else if (pad->player->robotActive == 5) {
                gMenuCount = 0;
                pad->state = PAD_RESULTS;
                gRank = 0;
                gHudPage = PAGE_COUNTERS;
            } else if (pad->player->robotActive == 3) {
                robotAwardMissionRank(pad->player);
                if (gMission == 5 && gRank != 0) {
                    pad->state = PAD_CHANGE_LEVEL;
                    mainChangeLevel(0x157, mainGetNextCharacter(), 0, frontGetMode(), 0, 0);
                } else if (gMission == 4 && gRank != 0) {
                    pad->state = PAD_CHANGE_LEVEL;
                    mainChangeLevel(0x134, mainGetNextCharacter(), 0, frontGetMode(), 0, 0);
                } else {
                    gMenuCount = 0;
                    gHudOpacity = 1;
                    gHudFade = 0;
                    pad->state = PAD_RESULTS;
                    gHudPage = PAGE_COUNTERS;
                    if (gRank != 0) {
                        animseqStartNoisyFade(0, 64, 255, 255, 60);
                        amTuneSetFadeScaled(0.5f, 40);
                        if (gRankResult == 2) {
                            amDittyPlay(DITTY_MISSION_RECORD);
                        } else {
                            amDittyPlay(DITTY_MISSION_DONE);
                        }
                    }
                    mainSetGameWindow(0, 0, 320, 240, 24, 30, 168, 138, 32);
                }
            }
            pad->active = TRUE;
            break;
        case PAD_RESULTS:
            mainPauseDisable(10);
            if (!mainGameWindowChanging()) {
                gHudFade = 1;
                if (character->unk12 > 0 || pad->mission == 5) {
                    gMenuFirst = 7;
                    gMenuCount = 3;
                    gMenuButton = 0;
                } else {
                    gMenuFirst = 8;
                    gMenuCount = 2;
                    gMenuButton = 1;
                }
                gObjectivesShown = 0;
                if ((pressed & (A_BUTTON | START_BUTTON)) && gMenuFirst == 7) {
                    amSndPlay(SOUND_MENU_SELECT, NULL);
                    pad->state = PAD_RETRY;
                    if (gRank == 0) {
                        animseqStartNoisyFade(0, 64, 255, 255, 20);
                    }
                    if (gPrize != NULL) {
                        objFreeObject((Object *) gPrize);
                        gPrize = NULL;
                    }
                    amTuneSetFadeScaled(1.0f, 127);
                } else if (pressed & B_BUTTON) {
                    amSndPlay(SOUND_MENU_SELECT, NULL);
                    amTuneSetFadeScaled(0.25f, 0);
                    pad->timer = ROBOT_FPS / 4;
                    pad->state = PAD_LEAVE;
                } else if (pressed & Z_TRIG) {
                    amSndPlay(SOUND_MENU_MOVE, NULL);
                    gHudPage++;
                    if (gHudPage > PAGE_COUNTERS) {
                        gHudPage = PAGE_PRIMARY;
                    }
                }
            }
            break;
        case PAD_RETRY:
            mainPauseDisable(10);
            if (fadeA == 255) {
                gMenuFirst = 0;
                gMenuCount = 2;
                gMenuButton = 0;
                animseqSetupGroup(1);
                fadeA = 255;
                pad->state = PAD_MENU;
                robotStopMission(playerData);
                playerData->robotActive = 2;
                robotResetMission(pad->mission);
            }
            break;
        case PAD_LEAVE:
            mainPauseDisable(10);
            pad->timer -= updateRate;
            if (pad->timer <= 0) {
                rl_sidekickpadCameraInit(obj, playerData->cameraYaw, FALSE);
                rl_sidekickpadCamera(camGetPtr(), 2);
                robotStopMission(playerData);
                setupClearScreen(&gPadFadeIn);
                mainSetGameWindow(24, 30, 168, 138, 0, 0, 320, 240, -1);
                gHudFade = 0;
                gHudOpacity = 0;
                fadeCount = 0;
                fadeA = 0;
                pad->state = PAD_IDLE;
                if (gPrize != NULL) {
                    objFreeObject((Object *) gPrize);
                    gPrize = NULL;
                }
                amTunePlay(levelGetLevel()->seqNum);
                amTuneSetVolume(127);
            }
            break;
        case PAD_CHANGE_LEVEL:
            mainPauseDisable(10);
            break;
    }
    state = pad->state;
    if (state != PAD_IDLE && playerData->invincibleTimer < 10) {
        playerData->invincibleTimer = 10;
    }
    if (pad->state != PAD_IDLE) {
        amSndPlayXYZ(SOUND_PAD_HUM, obj->segment.trans.x_position, obj->segment.trans.y_position,
                     obj->segment.trans.z_position, 1, &pad->sound);
    } else if (pad->sound != NULL) {
        amSndStopXYZ(pad->sound);
    }
    partUpdateTriggers(obj, updateRate);
}

void sidekickpadFree(Object *obj) {
    SidekickPad *pad;

    if (gPrize != NULL) {
        objFreeObject((Object *) gPrize);
        gPrize = NULL;
    }
    robotBorder = NULL;
    robotButton[0] = NULL;
    robotButton[1] = NULL;
    robotButton[2] = NULL;
    pad = (SidekickPad *) obj->racer;
    if (pad->sound != NULL) {
        amSndStopXYZ(pad->sound);
    }
}

// Fill the screen to the right of the game window and below it.
void robotDrawHudBackground(Gfx **dList, s32 updateRate) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    mainGameWindowSize(&x1, &y1, &x2, &y2);
    gSPDisplayList((*dList)++, gHudBackgroundDL);
    gDPSetScissor((*dList)++, G_SC_NON_INTERLACE, 0, 0, (u32) (width - 1), (u32) (height - 1));
    if (x2 < width) {
        gDPFillRectangle((*dList)++, x2, 0, width, y2);
    }
    if (y2 < height) {
        gDPFillRectangle((*dList)++, 0, y2, width, height);
    }
    gDPPipeSync((*dList)++);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
    camSetScissor(dList);
}

// Draw the frame around the game window, and the prize for the last mission.
void robotDrawFrameAndPrize(Gfx **dList, Mtx **mtx, s32 updateRate) {
    s32 i;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 width;
    s32 height;
    f32 scale;
    f32 fov;
    ObjectTransform trans;
    Gfx *modelDL;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    RobotPrize *prize;

    modInst = robotBorder;
    if (modInst != NULL) {
        model = modInst->objModel;
        if (model != NULL) {
            fov = camGetFOV();
            viGetCurrentSize(&width, &height);
            mainGameWindowSize(&x1, &y1, &x2, &y2);
            scale = (f32) (x2 - x1 - 144) / (f32) (width - 144);
            trans.rotation.y_rotation = -0x8000;
            trans.rotation.x_rotation = 0;
            trans.rotation.z_rotation = 0;
            trans.scale = 1.2222f * scale + 1.0f;
            trans.x_position = 360.0f * scale;
            trans.y_position = -240.0f * scale;
            trans.z_position = -520.0f;
            camSetNo(0);
            camOverrideProjScales(1.0f, 1.0f);
            camSetFOV(45.0f, TRUE);
            camSetView(dList, NULL);
            camResetView(dList);
            camStandardPersp(dList, mtx);
            rcpClearZBuffer(dList, width, height, x1, y1, x2, y2);
            gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
            camPushModelMtx(dList, mtx, &trans, 1.0f, 0.0f);
            gSPDmaOffsets((*dList)++, OS_K0_TO_PHYSICAL(modInst->unk10[modInst->unkB]),
                          OS_K0_TO_PHYSICAL(modInst->unk4));
            gSPLoadTextureOffsets((*dList)++, OS_K0_TO_PHYSICAL(NullTextureOffsets), NUM_TEXTURE_OFFSETS);
            gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->unk74));
            if (gRank >= 0 && (prize = gPrize) != NULL) {
                modInst = prize->models[0];
                model = modInst->objModel;
                prize->prevYaw2 = prize->prevYaw;
                prize->prevYaw = prize->trans.rotation.y_rotation;
                if (gRank == 10) {
                    prize->trans.scale += updateRate * 0.002f;
                    if (prize->trans.scale > 0.2f) {
                        prize->trans.scale = 0.2f;
                    }
                    objAnimDframe((Object *) prize, 0.01f, updateRate);
                    prize->trans.x_position = -80.0f;
                    prize->trans.y_position = 10.0f;
                    prize->trans.z_position = -106.0f;
                    modGenAnimMatrices(modInst, model, (Object *) prize, 1.0f, 0.0f);
                } else if (gRank == 8) {
                    prize->trans.scale += updateRate * 0.002f;
                    if (prize->trans.scale > 0.2f) {
                        prize->trans.scale = 0.2f;
                    }
                    trans.scale = prize->trans.scale;
                    trans.x_position = -168.0f;
                    trans.y_position = 102.0f;
                    trans.z_position = -500.0f;
                } else if (gRank == 7) {
                    prize->trans.scale += updateRate * 0.002f;
                    if (prize->trans.scale > 0.2f) {
                        prize->trans.scale = 0.2f;
                    }
                    objAnimDframe((Object *) prize, 0.01f, updateRate);
                    prize->trans.x_position = -132.0f;
                    prize->trans.y_position = 34.0f;
                    prize->trans.z_position = -350.0f;
                    modGenAnimMatrices(modInst, model, (Object *) prize, 1.0f, 0.0f);
                } else if (gRank == 6 || gRank == 9) {
                    prize->trans.scale += updateRate * 0.002f;
                    if (prize->trans.scale > 0.2f) {
                        prize->trans.scale = 0.2f;
                    }
                    trans.scale = prize->trans.scale;
                    trans.x_position = -42.0f;
                    trans.y_position = 6.0f;
                    trans.z_position = 88.0f;
                } else {
                    prize->trans.scale += updateRate * 0.01f;
                    if (prize->trans.scale > 1.25f) {
                        prize->trans.scale = 1.25f;
                    }
                    trans.scale = prize->trans.scale;
                    trans.x_position = -168.0f;
                    trans.y_position = 102.0f;
                    trans.z_position = -500.0f;
                }
                lightObject(prize, modInst, prize->lighting, NULL);
                if (gRank == 5) {
                    i = 3;
                    prize->trans.rotation.y_rotation += updateRate << 9;
                } else {
                    i = 1;
                    prize->trans.rotation.y_rotation += updateRate << 8;
                }
                gDPPipeSync((*dList)++);
                gSPDmaOffsets((*dList)++, OS_K0_TO_PHYSICAL(modInst->unk10[modInst->unkB]),
                              OS_K0_TO_PHYSICAL(modInst->unk4));
                while (i--) {
                    if (i == 2) {
                        modelDL = model->unk78;
                        trans.rotation.y_rotation = prize->prevYaw2;
                        gDPSetPrimColor((*dList)++, 0, 0, 255, 85, 85, 85);
                    } else if (i == 1) {
                        modelDL = model->unk78;
                        trans.rotation.y_rotation = prize->prevYaw;
                        gDPSetPrimColor((*dList)++, 0, 0, 255, 170, 170, 170);
                    } else {
                        modelDL = model->unk74;
                        trans.rotation.y_rotation = prize->trans.rotation.y_rotation;
                        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
                    }
                    if (!model->unk4E) {
                        camPushModelMtx(dList, mtx, &trans, 1.0f, 0.0f);
                    }
                    gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(modelDL));
                }
            }
            gSPDmaOffsets((*dList)++, 0, 0);
            camRestoreModelMtx(dList);
            texDPInit(dList);
            camSetFOV(fov, TRUE);
        }
    }
}

void robotDisplay(Gfx **dList, Mtx **mtx, s32 updateRate) {
    s32 page; // Also the first menu entry
    s32 i;
    s32 y;
    s32 bit;
    RobotObjectiveEntry *objective;
    char text[32];
    DrawTexture button[2];
    char timeText[20];
    char *out;
    s32 *format;
    s32 digit;
    s32 divisor;
    s32 time;

    if (gHudFade < 0) {
        gHudOpacity -= updateRate << 3;
        if (gHudOpacity < 0) {
            gHudOpacity = 0;
        }
    } else if (gHudFade > 0) {
        gHudOpacity += updateRate << 3;
        if (gHudOpacity > 255) {
            gHudOpacity = 255;
        }
    }
    if (gHudOpacity != 0) {
        fontBackground(0, 0, 0, 0);
        robotDrawHudBackground(dList, updateRate);
        if (gMenuCount > 0) {
            page = gMenuFirst;
            i = 0;
            y = 92 - gMenuCount * 10;
            button[0].frameOffset = 0;
            button[0].xOffset = -8;
            button[0].yOffset = -8;
            button[1].texture = NULL;
            fontUseFont(FONT_LARGE);
            fontColour(255, 255, 255, 255, gHudOpacity);
            for (; i < gMenuCount; i++) {
                button[0].texture = robotButton[i + gMenuButton];
                rcpTileWrite(dList, button, 200, y, 255, 255, 255, gHudOpacity);
                fontPrintXY(dList, 212, y, front_text[gMenuText[page++]], ALIGN_MIDDLE_LEFT);
                y += 20;
            }
        }
        bit = 1 << gMissionDef->primaryCount;
        page = gHudPage;
        if (gObjectivesShown != 0) {
            if (gObjectivesShown < bit) {
                page = PAGE_PRIMARY;
            } else {
                page = PAGE_SECONDARY;
            }
        }
        if (page == PAGE_COUNTERS) {
            fontUseFont(FONT_LARGE);
            fontColour(255, 255, 32, 255, gHudOpacity);
            fontPrintXY(dList, 160, 158, front_text[TEXT_COLLECTED], ALIGN_TOP_CENTER);
            fontPrintXY(dList, 160, 183, front_text[TEXT_DESTROYED], ALIGN_TOP_CENTER);
            fontColour(255, 255, 255, 255, gHudOpacity);
            sprintf(text, "%d", robotCollected);
            fontPrintXY(dList, 160, 168, text, ALIGN_TOP_CENTER);
            sprintf(text, "%d", robotDestroyed);
            fontPrintXY(dList, 160, 193, text, ALIGN_TOP_CENTER);
        } else {
            if (page == PAGE_PRIMARY) {
                y = TEXT_PRIMARY_OBJECTIVES;
                i = gMissionDef->primaryCount;
                objective = gMissionDef->primary;
                bit = 1;
            } else {
                y = TEXT_SECONDARY_OBJECTIVES;
                i = gMissionDef->secondaryCount;
                objective = gMissionDef->secondary;
            }
            fontUseFont(FONT_LARGE);
            fontColour(255, 255, 32, 255, gHudOpacity);
            fontPrintXY(dList, 160, OBJECTIVE_HEADING_Y, front_text[y], ALIGN_TOP_CENTER);
            y = 170;
            if (i == 0) {
                fontColour(255, 255, 255, 255, gHudOpacity);
                fontPrintXY(dList, 160, OBJECTIVE_FIRST_Y, front_text[TEXT_NONE], ALIGN_TOP_CENTER);
            } else {
                while (i--) {
                    if (gObjectivesShown & bit) {
                        fontColour(255, 255, 255, 255, gHudOpacity);
                    } else if (gObjectivesDone & bit) {
                        fontColour(64, 255, 0, 255, gHudOpacity);
                    } else {
                        fontColour(255, 64, 0, 255, gHudOpacity);
                    }
                    fontPrintXY(dList, 160, y + (OBJECTIVE_FIRST_Y - 170), front_text[gObjectiveText[objective->text]], ALIGN_TOP_CENTER);
                    objective++;
                    y += OBJECTIVE_SPACING;
                    bit <<= 1;
                }
            }
        }
        if (gRank >= 0) {
            if (gRank == 0) {
                fontUseFont(FONT_LARGE);
                y = 84;
            } else {
                fontUseFont(FONT_LARGE);
                y = 122;
            }
            fontColour(0, 0, 0, 255, gHudOpacity);
            fontPrintXY(dList, 97, y + 1, front_text[gRankText[gRank]], ALIGN_MIDDLE_CENTER);
            fontColour(gRankRed[gRank], gRankGreen[gRank], gRankBlue[gRank], 255, gHudOpacity);
            fontPrintXY(dList, 96, y, front_text[gRankText[gRank]], ALIGN_MIDDLE_CENTER);
        }
        robotDrawFrameAndPrize(dList, mtx, updateRate);
        fontUseFont(FONT_LARGE);
        fontColour(0, 0, 64, 255, gHudOpacity);
        fontPrintXY(dList, 160, MISSION_TITLE_Y, front_text[gMissionText[gMission]], ALIGN_TOP_CENTER);
        fontColour(0, 0, 64, 255, gHudOpacity);
        fontPrintXY(dList, 160, MISSION_PROMPT_Y, front_text[TEXT_SELECT_MISSION], ALIGN_TOP_CENTER);
        if (robotMission) {
            time = robotTime * 100 / ROBOT_FPS;
            format = gTimeFormat;
            out = timeText;
            do {
                divisor = *format++;
                if (divisor == TIME_COLON) {
                    *out++ = ':';
                } else if (divisor == TIME_POINT) {
                    *out++ = '.';
                } else if (divisor > 0) {
                    digit = time / divisor;
                    *out++ = digit + '0';
                    time -= digit * divisor;
                }
            } while (divisor != 0);
            *out = '\0';
            fontUseFont(FONT_LARGE);
            fontColour(0, 0, 0, 255, gHudOpacity);
            fontPrintXY(dList, 98, 44, timeText, ALIGN_TOP_CENTER);
            fontColour(224, 224, 255, 255, gHudOpacity);
            fontPrintXY(dList, 96, 42, timeText, ALIGN_TOP_CENTER);
        }
    }
}

// Clear the results and return the mission's objects to their starting state.
void robotResetMission(s32 mission) {
    s32 first;
    s32 last;
    Object *obj;
    Object **objList;

    robotCollected = 0;
    robotDestroyed = 0;
    robotFlags = 0;
    robotTime = 0;
    gObjectivesDone = 0;
    gObjectivesShown = 0;
    gHudPage = PAGE_PRIMARY;
    gMission = mission;
    gMissionDef = &gMissions[mission];
    gRank = -1;
    objList = objGetObjList(&first, &last);
    while (first < last) {
        obj = objList[first++];
        if (obj->behaviorId == BEHAVIOR_ROBOT_TARGET) {
            if (OBJ_ENTRY(obj) != NULL) {
                robottargetInit(obj, OBJ_ENTRY(obj));
            }
        } else if (obj->behaviorId == BEHAVIOR_ROBOT_COLLECTABLE) {
            if (OBJ_ENTRY(obj) != NULL) {
                robotcollectableInit(obj, OBJ_ENTRY(obj));
            }
        } else if (obj->behaviorId == BEHAVIOR_ANIM_SWITCH) {
            if (OBJ_ENTRY(obj) != NULL) {
                animswitchInit(obj, OBJ_ENTRY(obj));
            }
        } else if (obj->behaviorId == BEHAVIOR_GLASS) {
            if (obj->unk88 <= 0 && OBJ_ENTRY(obj) != NULL) {
                glassInit(obj, OBJ_ENTRY(obj));
                obj->segment.trans.flags &= ~0x400;
            }
        }
    }
}

// Hand control to the robot.
void robotStartMission(RobotPlayer *player) {
    Robot *robot;

    robotMission = TRUE;
    player->robotActive = 1;
    robot = (Robot *) player->robot->racer;
    robot->missionTime = gMissionDef->time;
    robot->unk1E = ROBOT_FPS / 10;
    robotMoveToStart(robot);
}

// Move the robot to the check where it starts.
void robotMoveToStart(Robot *robot) {
    s32 first;
    s32 last;
    Object *obj;
    Object **objList;
    RobotCheck *check;

    objList = objGetObjList(&first, &last);
    while (first < last) {
        obj = objList[first++];
        if (obj->behaviorId == BEHAVIOR_ROBOT_CHECK) {
            check = (RobotCheck *) obj->racer;
            if (check->type == 0) {
                robot->position.x = obj->segment.trans.x_position;
                robot->position.y = obj->segment.trans.y_position;
                robot->position.z = obj->segment.trans.z_position;
                robot->rotation.y_rotation = obj->segment.trans.rotation.y_rotation + 0x8000;
                robot->rotation.x_rotation = -obj->segment.trans.rotation.x_rotation;
                robot->rotation.z_rotation = 0;
            }
        }
    }
    robot->unk90 = 0;
}

void robotFinished(RobotPlayer *player) {
    player->robotActive = 3;
    gObjectivesShown = 0;
}

void robotStopMission(RobotPlayer *player) {
    Robot *robot;

    robotMission = FALSE;
    player->robotActive = 4;
    robot = (Robot *) player->robot->racer;
    robot->unk90 = 0;
}

void robotUpdateObjectives(s32 objective, s32 type) {
    s32 i;
    s32 count;
    s32 bit;
    RobotObjectiveEntry *entry;

    switch (type) {
        case ROBOT_OBJECTIVE_COLLECT:
            robotCollected++;
            break;
        case ROBOT_OBJECTIVE_TARGET:
            robotDestroyed++;
            break;
    }
    if (objective >= 0) {
        robotFlags |= 1 << objective;
    }
    gObjectivesDone = 0;
    bit = 1;
    count = gMissionDef->primaryCount;
    entry = gMissionDef->primary;
    i = 1;
    do {
        while (count--) {
            switch (entry->type) {
                case ROBOT_OBJECTIVE_COLLECT:
                    if (robotCollected >= entry->value) {
                        gObjectivesDone |= bit;
                    }
                    break;
                case ROBOT_OBJECTIVE_TARGET:
                    if (robotDestroyed >= entry->value) {
                        gObjectivesDone |= bit;
                    }
                    break;
                default:
                    if ((robotFlags & entry->value) == entry->value) {
                        gObjectivesDone |= bit;
                    }
                    break;
            }
            entry++;
            bit <<= 1;
        }
        count = gMissionDef->secondaryCount;
        entry = gMissionDef->secondary;
    } while (i--);
}

// Work out the rank for a finished mission and create its prize.
void robotAwardMissionRank(RobotPlayer *player) {
    LevelObjectEntryCommon entry;
    RobotRank *rank;
    Game *game;
    s32 objectId;

    gRank = 0;
    rank = gMissionDef->ranks;
    while (gRank < 5 && robotTime < rank->time * ROBOT_FPS && robotCollected >= rank->collected &&
           robotDestroyed >= rank->destroyed && (robotFlags & rank->flags) == rank->flags) {
        gRank++;
        rank++;
    }
    game = mainGetGame();
    if (game->unk28[gMission] < gRank) {
        game->unk28[gMission] = gRank;
        gRankResult = 2;
    } else if (gRank > 0) {
        gRankResult = 1;
    } else {
        gRankResult = 0;
    }
    if (gMission == 0 && gRank >= 4 && !(globalflags.unk6B & 1)) {
        gRank = 6;
        mainSetGameFlag(73, TRUE);
    } else if (gMission == 1 && gRank >= 4 && !mainAnyoneHas(26) && !mainGetGameFlag(SHIPPART_POWER_CELL)) {
        mainPlayerCollected(player->playerIndex, player->character, 26);
        gRank = 7;
    } else if (gMission == 2 && gRank >= 4 && !mainAnyoneHas(27)) {
        mainPlayerCollected(0, 0, 27);
        mainPlayerCollected(0, 1, 27);
        mainPlayerCollected(0, 2, 27);
        gRank = 8;
    } else if (gMission == 3 && gRank >= 4 && !(globalflags.unk6B & 4)) {
        gRank = 9;
        mainSetGameFlag(75, TRUE);
    } else if (game->unk28[0] == 5 && game->unk28[1] == 5 && game->unk28[2] == 5 && game->unk28[3] == 5 &&
               !(globalflags.unk64 & 0x20000)) {
        mainSetGameFlag(17, TRUE);
        gRank = 10;
    }
    objectId = gPrizeObjects[gRank];
    gPrize = NULL;
    entry.objectID = objectId;
    if (objectId >= 0) {
        entry.x = 0;
        entry.y = 0;
        entry.z = 0;
        gPrize = (RobotPrize *) objSetupObject(&entry, OBJECT_SPAWN_NONE);
    }
}

void robotPauseInit(void) {
    gHudPage = PAGE_COUNTERS;
    gObjectivesShown = 0;
    gHudFade = 0;
    gHudOpacity = 1;
    gMenuFirst = 2;
    gMenuCount = 3;
    gMenuButton = 0;
    mainSetGameWindow(0, 0, 320, 240, 24, 30, 168, 138, 32);
    mainSetPauseMode(1);
}

void robotPauseUpdate(void) {
    Object *player;
    s32 pressed;
    RobotPlayer *playerData;

    if (!mainGameWindowChanging()) {
        gHudFade = 1;
        pressed = joyGetPressed(0);
        if (cooperativeGame) {
            pressed |= joyGetPressed(1);
        }
        if (gMenuFirst == 2) {
            if (pressed & (A_BUTTON | START_BUTTON)) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                setupClearScreen(&gPadFadeIn);
                mainSetGameWindow(24, 30, 168, 138, 0, 0, 320, 240, -1);
                gHudFade = 0;
                gHudOpacity = 0;
                mainSetPauseMode(0);
            } else if (pressed & B_BUTTON) {
                amSndPlay(SOUND_MENU_SELECT, NULL);
                gMenuFirst = 5;
                gMenuCount = 2;
                gMenuButton = 0;
            } else if (pressed & Z_TRIG) {
                amSndPlay(SOUND_MENU_MOVE, NULL);
                gHudPage++;
                if (gHudPage > PAGE_COUNTERS) {
                    gHudPage = PAGE_PRIMARY;
                }
            }
        } else if (pressed & (A_BUTTON | START_BUTTON)) {
            amSndPlay(SOUND_MENU_SELECT, NULL);
            player = objGetPlayerNo(0);
            if (player != NULL) {
                playerData = (RobotPlayer *) player->racer;
                if (playerData != NULL) {
                    playerData->robotActive = 5;
                }
            }
            mainSetPauseMode(0);
        } else if (pressed & B_BUTTON) {
            amSndPlay(SOUND_MENU_SELECT, NULL);
            gMenuFirst = 2;
            gMenuCount = 3;
            gMenuButton = 0;
        }
    }
}

void sidekickpadCameraInit(Object *obj, s32 yaw, s32 smooth) {
    f32 dx;
    f32 dz;
    Camera *camera;

    camera = camGetPtr();
    gPadCameraX = obj->segment.trans.x_position;
    gPadCameraY = obj->segment.trans.y_position + 50.0f;
    gPadCameraZ = obj->segment.trans.z_position;
    dx = camera->trans.x_position - obj->segment.trans.x_position;
    dz = camera->trans.z_position - obj->segment.trans.z_position;
    gPadCameraDist = sqrtf(dx * dx + dz * dz);
    gPadCameraHeight = camera->trans.y_position - gPadCameraY;
    if (smooth) {
        gPadCameraYaw = 0x8000 - Arctanf(dx, dz);
    } else {
        gPadCameraYaw = yaw;
    }
    gPadCameraSpin = 0;
    gPadDelay = 5 * ROBOT_FPS;
    gPadCameraSmooth = smooth;
}

// Circle around the pad.
void sidekickpadCamera(Camera *camera, s32 updateRate) {
    s16 pitch;
    s16 yaw;
    f32 dx;
    f32 dz;
    f32 blend;

    if (gPadCameraSmooth) {
        blend = 1.0f - Powerf(0.95f, updateRate);
    } else {
        blend = 1.0f;
    }
    gPadCameraDist += (200.0f - gPadCameraDist) * blend;
    gPadCameraHeight += (75.0f - gPadCameraHeight) * blend;
    gPadCameraSpin += updateRate * 12;
    if (gPadCameraSpin > 192) {
        gPadCameraSpin = 192;
    }
    gPadCameraYaw += gPadCameraSpin * updateRate;
    dx = Sinf(gPadCameraYaw) * gPadCameraDist;
    dz = -Cosf(gPadCameraYaw) * gPadCameraDist;
    camera->trans.x_position = gPadCameraX + dx;
    camera->trans.y_position = gPadCameraY + gPadCameraHeight;
    camera->trans.z_position = gPadCameraZ + dz;
    yaw = 0x8000 - Arctanf(dx, dz);
    pitch = Arctanf(gPadCameraHeight, gPadCameraDist);
    if (gPadCameraSmooth) {
        blend = 1.0f - Powerf(0.875f, updateRate);
    } else {
        blend = 1.0f;
    }
    camera->trans.rotation.y_rotation = dAngle(camera->trans.rotation.y_rotation, yaw, blend);
    camera->trans.rotation.x_rotation = dAngle(camera->trans.rotation.x_rotation, pitch, blend);
    gPadCameraSmooth = TRUE;
}

// Float the player above the pad.
void sidekickpadMovePlayer(Object *obj, RobotPlayer *player, s32 updateRate) {
    f32 x;
    f32 y;
    f32 z;
    f32 blend;
    f32 maxY;
    s32 first;
    s32 last;
    Object *padObj;
    Object **objList;
    SidekickPad *pad;

    objList = objGetObjList(&first, &last);
    padObj = NULL;
    while (first < last) {
        if (objList[first++]->behaviorId == BEHAVIOR_SIDEKICK_PAD) {
            padObj = objList[first - 1];
        }
    }
    if (padObj != NULL) {
        pad = (SidekickPad *) padObj->racer;
        pad->bobAngle += updateRate;
        x = padObj->segment.trans.x_position;
        y = padObj->segment.trans.y_position + Sinf(pad->bobAngle << 8) * 8.0f;
        z = padObj->segment.trans.z_position;
        switch (player->character) {
            default:
                y += 47.5f;
                break;
            case JUNO:
                y += 45.0f;
                break;
            case LUPUS:
                y += 55.0f;
                break;
        }
        x -= obj->segment.trans.x_position;
        y -= obj->segment.trans.y_position;
        z -= obj->segment.trans.z_position;
        blend = Powerf(0.925f, updateRate);
        obj->segment.unk20 *= blend;
        player->lift += (1.0f - player->lift) * (1.0f - blend);
        blend = 1.0f - Powerf(0.98f, updateRate);
        x *= blend;
        y *= blend;
        z *= blend;
        maxY = updateRate * 0.075f;
        if (y > maxY) {
            y = maxY;
        }
        objMoveXYZ(obj, x, y, z);
    }
}

void robotMissionFree(void) {
    robotMission = FALSE;
    fadeA = 0;
    fadeCount = 0;
    gHudFade = 0;
    gHudOpacity = 0;
    if (gPrize != NULL) {
        objFreeObject((Object *) gPrize);
    }
    mainSetGameWindow(24, 30, 168, 138, 0, 0, 320, 240, -1);
}
