// RunLink resolves these imports on load. Keep the original header prototypes.
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define amDittyPlay rl_amDittyPlay
#define amSndPlay rl_amSndPlay
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndStopXYZ rl_amSndStopXYZ
#define amTunePlay rl_amTunePlay
#define amTuneSetFade rl_amTuneSetFade
#define amTuneSetFadeScaled rl_amTuneSetFadeScaled
#define currentGameTime rl_currentGameTime
#define fontBackground rl_fontBackground
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define fontUseFont rl_fontUseFont
#define frontDrawRectangle rl_frontDrawRectangle
#define frontDrawRectangles rl_frontDrawRectangles
#define frontGet2PlayerSplit rl_frontGet2PlayerSplit
#define front_text rl_front_text
#define fxDrawDigitalNumber rl_fxDrawDigitalNumber
#define fxScreenEffect rl_fxScreenEffect
#define gameoverFade rl_gameoverFade
#define globalflags rl_globalflags
#define joyGetPressed rl_joyGetPressed
#define mainChangeCameras rl_mainChangeCameras
#define mainChangeLevel rl_mainChangeLevel
#define mainFrontInit rl_mainFrontInit
#define mainGetGameFlag rl_mainGetGameFlag
#define mainPauseDisable rl_mainPauseDisable
#define mainRefreshMultiPlayer rl_mainRefreshMultiPlayer
#define mainSaveGlobalFlags rl_mainSaveGlobalFlags
#define mainSetGameFlag rl_mainSetGameFlag
#define mathRnd rl_mathRnd
#define multiFinished rl_multiFinished
#define multiPlayer rl_multiPlayer
#define numberOfAI rl_numberOfAI
#define numberOfPlayers rl_numberOfPlayers
#define objGetObjList rl_objGetObjList
#define objGetPlayerNo rl_objGetPlayerNo
#define objGetPlayerlist rl_objGetPlayerlist
#define objSetupObject rl_objSetupObject
#define otherScreen rl_otherScreen
#define raceGameIDNumber rl_raceGameIDNumber
#define raceGameLaps rl_raceGameLaps
#define raceGamePickups rl_raceGamePickups
#define raceGameSingleScreen rl_raceGameSingleScreen
#define raceGameStartBoost rl_raceGameStartBoost
#define raceGameStoredLaps rl_raceGameStoredLaps
#define raceGameStoredPickups rl_raceGameStoredPickups
#define raceGameStoredStartBoost rl_raceGameStoredStartBoost
#define raceGameStoredType rl_raceGameStoredType
#define raceGameTime rl_raceGameTime
#define raceGameType rl_raceGameType
#define racingCharacter rl_racingCharacter
#define racingInGame rl_racingInGame
#define racingReturnLevel rl_racingReturnLevel
#define racingReturnSetup rl_racingReturnSetup
#define rcpTileWrite rl_rcpTileWrite
#define rcpTileWriteX rl_rcpTileWriteX
#define rumbleMax rl_rumbleMax
#define sprintf rl_sprintf
#define sqrtf rl_sqrtf
#define texFreeTexture rl_texFreeTexture
#define texLoadTexture rl_texLoadTexture
#define trackGetHeights rl_trackGetHeights
#define viGetCurrentSize rl_viGetCurrentSize
#define viGetVideoMode rl_viGetVideoMode

#include "common.h"
#include "audio.h"
#include "font.h"
#include "gameVi.h"
#include "joy.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "objects.h"
#include "saves.h"
#include "textures.h"

#define MAX_RACERS 4
#define MAX_CHECKPOINTS 256
#define MAX_PICKUP_SPOTS 32
#ifdef VERSION_pal
#define SPRINT_FPS 50
#define SPRINT_SPEED_SCALE 0.717f
#define SPRINT_BAR_SCALE 20.834f
#define SPRINT_PLACE_TEXT 385
#else
#define SPRINT_FPS 60
#define SPRINT_SPEED_SCALE 0.86f
#define SPRINT_BAR_SCALE 25.0f
#define SPRINT_PLACE_TEXT 384
#endif

#if defined(VERSION_pal) || defined(VERSION_jpn)
#define SPRINT_TEXTURE(id) ((id) + 1)
#else
#define SPRINT_TEXTURE(id) (id)
#endif

#ifdef VERSION_jpn
#define SPRINT_BOOST_LIMIT 9
#define SPRINT_SECOND_COURSE_TIME 4300
#else
#define SPRINT_BOOST_LIMIT 100
#define SPRINT_SECOND_COURSE_TIME 4000
#endif
#define SPEED_BAR_COUNT 20
#define RACE_TIME_COUNT 5

#define BEHAVIOR_CHECKPOINT 0x79
#define OBJECT_SHOT_BOMB_SINGLE 0x1FB
#define OBJECT_PICKUP_SPOT 0x274
#define OBJECT_PICKUP_OIL 0x275
#define OBJECT_PICKUP_BOMB 0x276
#define OBJECT_PICKUP_BOOST 0x277
#define OBJECT_OBSTACLE_OIL 0x278
#define OBJECT_OBSTACLE_BOMB 0x279

#define SOUND_DROP_BOMB 533
#define SOUND_DROP_OIL 534
#define SOUND_HIT 540

// globalflags holds the five best times for each course ahead of the unlock bits.
#define RACE_TIMES ((RaceTime (*)[RACE_TIME_COUNT]) globalflags.pad0)

typedef enum SprintPickup {
    SPRINT_PICKUP_NONE,
    SPRINT_PICKUP_OIL,
    SPRINT_PICKUP_BOMB
} SprintPickup;

/* Size: 4 bytes. Time in hundredths of a second, with three initials where A is 0. */
typedef struct RaceTime {
    u32 time : 14;
    u32 initial1 : 6;
    u32 initial2 : 6;
    u32 initial3 : 6;
} RaceTime;

/* Size: 0x40 bytes */
typedef struct Checkpoint {
    /* 0x00 */ u8 index;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 unk2; // Lets a leading computer racer change lane
    /* 0x04 */ s32 pad4;
    /* 0x08 */ f32 speed;
    /* 0x0C */ f32 radiusSquared;
    /* 0x10 */ Vec3f normal;
    /* 0x1C */ f32 planeDistance;
    /* 0x20 */ Vec2f lanes[4];
} Checkpoint;

typedef struct CheckpointEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 index;
    /* 0x0B */ u8 speed;
    /* 0x0C */ u8 yaw;
    /* 0x0D */ u8 radius;
    /* 0x0E */ s8 lanes[4];
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
} CheckpointEntry;

/* Size: 0x28 bytes */
typedef struct SprintRacer {
    /* 0x00 */ Object *previous;
    /* 0x04 */ Object *next;
    /* 0x08 */ s32 laps;
    /* 0x0C */ s32 checkpoints;
    /* 0x10 */ f32 distance; // To the plane of the next checkpoint
    /* 0x14 */ u8 behindStart;
    /* 0x15 */ u8 isAI;
    /* 0x16 */ u8 skill;
    /* 0x17 */ u8 lane;
    /* 0x18 */ u8 rank;
    /* 0x19 */ u8 boosts;
    /* 0x1A */ u8 pickup;
    /* 0x1B */ s8 boostTimer;
    /* 0x1C */ s16 rankTime;
    /* 0x1E */ u8 score; // Set on finishing. 4 for first place, 1 for last
    /* 0x1F */ s8 recordRank;
    /* 0x20 */ RaceTime *records;
    /* 0x24 */ s32 stuckTime;
} SprintRacer;

// Fields of the player data used by the races.
typedef struct SprintPlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x004 */ f32 speed;
    /* 0x008 */ u8 pad8[0x11C - 0x8];
    /* 0x11C */ s16 manualYaw;
    /* 0x11E */ u8 pad11E[0x13C - 0x11E];
    /* 0x13C */ s16 halfTurnYaw;
    /* 0x13E */ u8 halfTurning;
    /* 0x13F */ u8 pad13F[0x354 - 0x13F];
    /* 0x354 */ f32 slideX;
    /* 0x358 */ f32 unk358;
    /* 0x35C */ f32 slideZ;
    /* 0x360 */ u8 pad360[0x576 - 0x360];
    /* 0x576 */ s8 spinTimer;
    /* 0x577 */ u8 pad577[0x5E0 - 0x577];
    /* 0x5E0 */ SoundMask *hitSound;
    /* 0x5E4 */ SoundMask *unk5E4;
    /* 0x5E8 */ SoundMask *speechSound;
} SprintPlayer;

typedef struct SprintPickupEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 seconds;
} SprintPickupEntry;

typedef struct SprintObstacleEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 timer;
    /* 0x0C */ Object *owner;
} SprintObstacleEntry;

typedef struct TrackHeight {
    /* 0x00 */ f32 y;
} TrackHeight;

/* Size: 0x0C bytes. Texture list for rcpTileWrite, which stops at a NULL texture. */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

/* Size: 4 bytes */
typedef struct HudPoint {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
} HudPoint;

// Points of the layout for a quarter of the screen.
typedef enum HudQuarterPoint {
    QUARTER_RANK,
    QUARTER_LAPS,
#ifdef VERSION_jpn
    QUARTER_BOOSTS,
    QUARTER_BOOST_ICON,
#else
    QUARTER_BOOST_ICON,
    QUARTER_BOOSTS,
#endif
    QUARTER_PICKUP,
    QUARTER_POINTS
} HudQuarterPoint;

// Points of the layout for half of the screen.
typedef enum HudHalfPoint {
    HALF_LAPS,
    HALF_BOOSTS,
    HALF_RANK,
    HALF_PICKUP,
    HALF_POINTS
} HudHalfPoint;

extern u8 multiFinished;
extern u8 numberOfAI;
extern s8 raceGameType;
extern s8 raceGameTime;
extern s8 raceGameLaps;
extern s8 raceGamePickups;
extern s8 raceGameStartBoost;
extern s8 raceGameSingleScreen;
extern u8 raceGameIDNumber;
extern s8 raceGameStoredType;
extern s8 raceGameStoredLaps;
extern s8 raceGameStoredPickups;
extern s8 raceGameStoredStartBoost;
extern s32 currentGameTime;
extern s16 racingReturnLevel;
extern u8 racingReturnSetup;
extern u8 racingCharacter;
extern s32 *otherScreen;
extern char **front_text;

void amDittyPlay(u8 seqID);
void amTuneSetFade(f32 fade, u8 volume);
void amTuneSetFadeScaled(f32 fade, u8 volume);
s32 frontGet2PlayerSplit(void);
void frontDrawRectangle(Gfx **gfx, s32 x1, s32 y1, s32 x2, s32 y2, u32 colour);
void fxDrawDigitalNumber(s32 x, s32 y, s32 value, s32 numDigits, s32 red);
void fxScreenEffect(Gfx **dList, s32 *screen, s32 width, s32 height, s32 x1, s32 y1, s32 x2, s32 y2, s32 colour);
void mainChangeCameras(s32 arg0);
s32 mainGetGameFlag(s32 flag);
void mainPauseDisable(s32 arg0);
void mainRefreshMultiPlayer(void);
void mainSaveGlobalFlags(void);
Object *objGetPlayerNo(s32 playerNo);
Object **objGetPlayerlist(s32 *count);
void rcpTileWrite(Gfx **dList, DrawTexture *element, s32 xPos, s32 yPos, u8 red, u8 green, u8 blue, u8 alpha);
void rcpTileWriteX(Gfx **dList, DrawTexture *element, f32 xPos, f32 yPos, f32 xScale, f32 yScale, u32 colour,
                   s32 flags);
int sprintf(char *s, const char *format, ...);
s32 trackGetHeights(f32 x, f32 z, s32 flags, TrackHeight ***heights);

// These exported functions are also called through the import table.
extern s32 rl_sprintAIPlayer(s32 playerNo);
extern void rl_drawGlowingText(Gfx **gfx, s32 x, s32 y, char *text, AlignmentFlags alignment, s32 red, s32 green,
                               s32 blue, s32 opacity, s32 glow);
extern void rl_racecheckRefresh(void);
extern Object *rl_racecheckFindNearest(f32 x, f32 y, f32 z, s32 ignoreHeight);
extern Object *rl_racecheckFindPrevious(s32 index);
extern Object *rl_racecheckFindNext(s32 index);
extern s32 rl_racecheckStatus(Object *checkpoint, f32 x, f32 y, f32 z, s32 ignoreHeight);
extern f32 rl_racecheckDistance(Object *checkpoint, f32 x, f32 y, f32 z, s32 ignoreHeight);
extern s32 rl_sprintCountdown(void);

void sprintUpdateRaceState(s32 count, s32 updateRate);
void sprintUpdatePickupSpawns(s32 updateRate);
void sprintUpdateResults(s32 playerNo, s32 updateRate);
void sprintDrawResults(Gfx **gfx, s32 playerNo);
void sprintDrawSpeedometer(Gfx **gfx, Object *obj);
RaceTime *sprintInsertBestTime(u32 time, s8 *rank);

char *gSprintPickupNames[] = { "NONE", "OIL", "BOMB" };

s16 gSprintBoosts[] = {
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOOST,
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOOST,
};
s16 gSprintOils[] = {
    OBJECT_PICKUP_OIL, OBJECT_PICKUP_OIL, OBJECT_PICKUP_OIL, OBJECT_PICKUP_OIL,
    OBJECT_PICKUP_OIL, OBJECT_PICKUP_OIL, OBJECT_PICKUP_OIL, OBJECT_PICKUP_OIL,
};
s16 gSprintBoostsOils[] = {
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_OIL,
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_OIL,
};
s16 gSprintBombs[] = {
    OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOMB,
    OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOMB,
};
s16 gSprintBoostsBombs[] = {
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOMB,
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_BOMB,
};
s16 gSprintOilsBombs[] = {
    OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOMB,
    OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOMB,
};
s16 gSprintAllPickups[] = {
    OBJECT_PICKUP_BOOST, OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOOST,
    OBJECT_PICKUP_OIL, OBJECT_PICKUP_BOMB, OBJECT_PICKUP_BOOST, OBJECT_PICKUP_OIL,
};
// One table for each combination of the raceGamePickups bits.
s16 *gSprintPickupTables[] = {
    gSprintBoosts, gSprintOils, gSprintBoostsOils, gSprintBombs,
    gSprintBoostsBombs, gSprintOilsBombs, gSprintAllPickups,
};

u8 gSprintColours[MAX_RACERS][4] = {
    { 192, 192, 255, 255 },
    { 128, 255, 128, 255 },
    { 255, 128, 128, 255 },
    { 255, 255, 128, 255 },
};

// Four rows for each racer, for one to four racers. Unused.
HudPoint gSprintColumns1[] = { { 160, 14 }, { 160, 24 }, { 160, 34 }, { 160, 44 } };
HudPoint gSprintColumns2[] = {
    { 128, 14 }, { 128, 24 }, { 128, 34 }, { 128, 44 },
    { 192, 14 }, { 192, 24 }, { 192, 34 }, { 192, 44 },
};
HudPoint gSprintColumns3[] = {
    { 96, 14 }, { 96, 24 }, { 96, 34 }, { 96, 44 },
    { 160, 14 }, { 160, 24 }, { 160, 34 }, { 160, 44 },
    { 224, 14 }, { 224, 24 }, { 224, 34 }, { 224, 44 },
};
HudPoint gSprintColumns4[] = {
    { 64, 14 }, { 64, 24 }, { 64, 34 }, { 64, 44 },
    { 128, 14 }, { 128, 24 }, { 128, 34 }, { 128, 44 },
    { 192, 14 }, { 192, 24 }, { 192, 34 }, { 192, 44 },
    { 256, 14 }, { 256, 24 }, { 256, 34 }, { 256, 44 },
};
HudPoint *gSprintColumns[] = { gSprintColumns1, gSprintColumns2, gSprintColumns3, gSprintColumns4 };

#ifdef VERSION_jpn
HudPoint gSprintQuarters[MAX_RACERS][QUARTER_POINTS] = {
    { { 32, 26 }, { 48, 21 }, { 99, 21 }, { 96, 21 }, { 32, 43 } },
    { { 288, 26 }, { 199, 21 }, { 248, 21 }, { 246, 21 }, { 288, 43 } },
    { { 32, 213 }, { 48, 208 }, { 99, 208 }, { 96, 208 }, { 32, 195 } },
    { { 288, 213 }, { 199, 208 }, { 248, 208 }, { 246, 208 }, { 288, 195 } },
};
HudPoint gSprintWideQuarters[MAX_RACERS][QUARTER_POINTS] = {
    { { 32, 18 }, { 48, 13 }, { 99, 13 }, { 96, 13 }, { 32, 35 } },
    { { 288, 18 }, { 199, 13 }, { 248, 13 }, { 246, 13 }, { 288, 35 } },
    { { 32, 221 }, { 48, 216 }, { 99, 216 }, { 96, 216 }, { 32, 203 } },
    { { 288, 221 }, { 199, 216 }, { 248, 216 }, { 246, 216 }, { 288, 203 } },
};
#else
HudPoint gSprintQuarters[MAX_RACERS][QUARTER_POINTS] = {
    { { 32, 24 }, { 40, 16 }, { 80, 16 }, { 96, 16 }, { 32, 40 } },
    { { 288, 24 }, { 246, 16 }, { 210, 16 }, { 226, 16 }, { 288, 40 } },
    { { 32, 216 }, { 40, 216 }, { 80, 216 }, { 96, 216 }, { 32, 200 } },
    { { 288, 216 }, { 246, 216 }, { 210, 216 }, { 226, 216 }, { 288, 200 } },
};
#endif
HudPoint gSprintSideBySide[2][HALF_POINTS] = {
    { { 30, 16 }, { 136, 28 }, { 38, 204 }, { 37, 36 } },
    { { 172, 16 }, { 278, 28 }, { 180, 204 }, { 179, 36 } },
};
HudPoint *gSprintSideBySideLayouts[2] = { gSprintSideBySide[0], gSprintSideBySide[1] };
HudPoint gSprintStacked[2][HALF_POINTS] = {
    { { 32, 16 }, { 284, 91 }, { 40, 100 }, { 39, 36 } },
    { { 32, 128 }, { 284, 203 }, { 40, 212 }, { 39, 148 } },
};
HudPoint *gSprintStackedLayouts[2] = { gSprintStacked[0], gSprintStacked[1] };

DrawTexture gSprintBoostIcon[2] = { { NULL, 0, 0, 0 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintBoostDial[2] = { { NULL, 0, -12, -12 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintNoPickupIcon[1] = { { NULL, 0, 0, 0 } };
DrawTexture gSprintOilIcon[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintBombIcon[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintNumber1[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintNumber2[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintNumber3[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintNumber4[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSprintGo[2] = { { NULL, 0, -16, -8 }, { NULL, 0, 0, 0 } };
DrawTexture *gSprintPickupIcons[] = { gSprintNoPickupIcon, gSprintOilIcon, gSprintBombIcon };
DrawTexture *gSprintNumbers[] = { gSprintNumber1, gSprintNumber2, gSprintNumber3, gSprintNumber4 };
char *gSprintOrdinals[] = { "st", "nd", "rd", "th" };
char *gSprintPlaces[] = { "1st", "2nd", "3rd", "4th" };
char *gSprintWinners[] = { "Player 1 WINS", "Player 2 WINS", "Player 3 WINS", "Player 4 WINS" };
// Indexed by the countdown in half seconds. GO flashes at the end.
DrawTexture *gSprintCountdownIcons[] = {
    NULL, gSprintGo, NULL, gSprintGo, gSprintNumber1, gSprintNumber1, gSprintNumber2,
    gSprintNumber2, gSprintNumber3, gSprintNumber3, NULL, NULL, NULL,
};

s32 gCheckpointCount = 0;
s32 gPickupSpotCount = 0;
s32 gLastPickupSpot = -1;
s32 gPickupTimer = 0;
s32 gResultsOpen = 0; // 256 when the panel is fully open
s32 gResultsLine = -1;
s32 gResultsSave = FALSE;
s32 gResultsSecret = FALSE;
// First and last speech sound for each racing character.
s16 gSprintSpeech[] = { 53, 59, 78, 84, 101, 107 };
#ifdef VERSION_jpn
// In the Japanese game font, two bytes select a glyph.
char gSprintSecret[] = "\x80\x8F\x80\x3B\x80\x64\x80\x5C\x80\x5B\x80\x5C\x80\x62\x80\x70\x81\x92\x81\xC2";
#define SPRINT_TIME_FORMAT "%02d:%02d.%02d"
#define SPRINT_SECRET gSprintSecret
#define SPRINT_PROMPT "Press A"
#else
#define SPRINT_TIME_FORMAT "Time: %02d:%02d.%02d"
#define SPRINT_SECRET "WON Multiplay SECRET"
#define SPRINT_PROMPT "Press the A button"
#endif
s32 gSpeedBarFlicker[SPEED_BAR_COUNT] = {
    13, 51, 113, 200, 56, 189, 93, 15, 212, 177, 156, 154, 164, 189, 225, 15, 67, 128, 192, 255,
};
FrontRectangle gSpeedBarEdges[SPEED_BAR_COUNT] = {
    { 200, 203, 203, 204, 0x00FF0055 },
    { 204, 203, 207, 204, 0x00FF0055 },
    { 208, 203, 211, 204, 0x20FF0055 },
    { 212, 203, 215, 204, 0x40FF0055 },
    { 216, 202, 219, 203, 0x60FF0055 },
    { 220, 202, 223, 203, 0x80FF0055 },
    { 224, 201, 227, 202, 0xA0FF0055 },
    { 228, 200, 231, 201, 0xC0FF0055 },
    { 232, 200, 235, 201, 0xE0FF0055 },
    { 236, 199, 239, 200, 0xFFFF0055 },
    { 240, 198, 243, 199, 0xFFFF0055 },
    { 244, 197, 247, 198, 0xFFE00055 },
    { 248, 196, 251, 197, 0xFFC00055 },
    { 252, 195, 255, 196, 0xFFA00055 },
    { 256, 194, 259, 195, 0xFF800055 },
    { 260, 192, 263, 193, 0xFF600055 },
    { 264, 191, 268, 192, 0xFF400055 },
    { 269, 190, 274, 191, 0xFF200055 },
    { 275, 189, 281, 190, 0xFF000055 },
    { 282, 188, 290, 189, 0xFF000055 },
};
FrontRectangle gSpeedBars[SPEED_BAR_COUNT] = {
    { 200, 204, 203, 220, 0x00FF0055 },
    { 204, 204, 207, 220, 0x00FF0055 },
    { 208, 204, 211, 220, 0x20FF0055 },
    { 212, 204, 215, 220, 0x40FF0055 },
    { 216, 203, 219, 220, 0x60FF0055 },
    { 220, 203, 223, 220, 0x80FF0055 },
    { 224, 202, 227, 220, 0xA0FF0055 },
    { 228, 201, 231, 220, 0xC0FF0055 },
    { 232, 201, 235, 220, 0xE0FF0055 },
    { 236, 200, 239, 220, 0xFFFF0055 },
    { 240, 199, 243, 220, 0xFFFF0055 },
    { 244, 198, 247, 220, 0xFFE00055 },
    { 248, 197, 251, 220, 0xFFC00055 },
    { 252, 196, 255, 220, 0xFFA00055 },
    { 256, 195, 259, 220, 0xFF800055 },
    { 260, 193, 263, 220, 0xFF600055 },
    { 264, 192, 268, 220, 0xFF400055 },
    { 269, 191, 274, 220, 0xFF200055 },
    { 275, 190, 281, 220, 0xFF000055 },
    { 282, 189, 290, 220, 0xFF000055 },
};

s32 gSprintUnused;
s32 gSprintCountdown;
Object *gCheckpoints[MAX_CHECKPOINTS];
Object *gPickupSpots[MAX_PICKUP_SPOTS];
s32 gResultsGlow[4];
SprintRacer gSprintRacers[MAX_RACERS];

s32 sprintAIPlayer(s32 playerNo) {
    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        if (gSprintRacers[playerNo].isAI) {
            return TRUE;
        }
    }
    return FALSE;
}

void drawGlowingText(Gfx **gfx, s32 x, s32 y, char *text, AlignmentFlags alignment, s32 red, s32 green, s32 blue,
                     s32 opacity, s32 glow) {
    s32 white;

    if (glow != 0) {
        if (glow >= 256) {
            fontColour(red, green, blue, 255, opacity);
        } else if (glow < 128) {
            white = glow * 2;
            fontColour(red, green, blue, 255, (opacity * white) >> 8);
        } else {
            if (glow < 192) {
                white = glow - 128;
                white <<= 2;
            } else {
                white = 256 - glow;
                white <<= 2;
            }
            glow = (opacity * white) >> 8;
            fontColour(255, 255, 255, 255, glow);
            fontPrintXY(gfx, x - 1, y, text, alignment);
            fontPrintXY(gfx, x, y + 1, text, alignment);
            fontPrintXY(gfx, x + 1, y, text, alignment);
            fontPrintXY(gfx, x, y - 1, text, alignment);
            fontColour((((255 - red) * white) >> 8) + red, (((255 - green) * white) >> 8) + green,
                       (((255 - blue) * white) >> 8) + blue, 255, glow);
        }
        fontPrintXY(gfx, x, y, text, alignment);
    }
}

void racecheckRefresh(void) {
    s32 i;
    s32 first;
    s32 last;
    Object **objects;
    Object *obj;
    Checkpoint *checkpoint;

    i = MAX_CHECKPOINTS;
    while (i--) {
        gCheckpoints[i] = NULL;
    }
    gCheckpointCount = 0;
    gPickupSpotCount = 0;
    gLastPickupSpot = -1;
    gPickupTimer = 0;
    objects = objGetObjList(&first, &last);
    i = last - first;
    objects = &objects[first];
    while (i--) {
        obj = *objects++;
        if (obj->behaviorId == BEHAVIOR_CHECKPOINT) {
            checkpoint = (Checkpoint *) obj->racer;
            gCheckpoints[checkpoint->index] = obj;
            gCheckpointCount++;
        } else if (obj->unk4A == OBJECT_PICKUP_SPOT) {
            gPickupSpots[gPickupSpotCount++] = obj;
        }
    }
}

void racecheckInit(Object *obj, CheckpointEntry *entry) {
    f32 sinYaw;
    f32 cosYaw;
    Checkpoint *checkpoint;
    f32 offset;

    checkpoint = (Checkpoint *) obj->racer;
    obj->segment.trans.scale = entry->radius * 0.04f;
    obj->segment.trans.rotation.x = entry->yaw << 10;
    obj->segment.trans.rotation.y = 0;
    obj->segment.trans.rotation.z = 0;
    checkpoint->index = entry->index;
    checkpoint->unk1 = entry->unk12;
    checkpoint->unk2 = entry->unk13;
    checkpoint->speed = entry->speed * 0.01f;
    checkpoint->radiusSquared = entry->radius << 2;
    checkpoint->radiusSquared *= checkpoint->radiusSquared;
    sinYaw = Sinf(obj->segment.trans.rotation.x);
    cosYaw = Cosf(obj->segment.trans.rotation.x);
    checkpoint->normal.x = Sinf(obj->segment.trans.rotation.x);
    checkpoint->normal.y = 0.0f;
    checkpoint->normal.z = Cosf(obj->segment.trans.rotation.x);
    checkpoint->planeDistance = -(checkpoint->normal.x * obj->segment.trans.x_position +
                                  checkpoint->normal.z * obj->segment.trans.z_position);
    offset = entry->lanes[0] << 3;
    checkpoint->lanes[0].x = obj->segment.trans.x_position + offset * cosYaw;
    checkpoint->lanes[0].y = obj->segment.trans.z_position - offset * sinYaw;
    offset = entry->lanes[1] << 3;
    checkpoint->lanes[1].x = obj->segment.trans.x_position + offset * cosYaw;
    checkpoint->lanes[1].y = obj->segment.trans.z_position - offset * sinYaw;
    offset = entry->lanes[2] << 3;
    checkpoint->lanes[2].x = obj->segment.trans.x_position + offset * cosYaw;
    checkpoint->lanes[2].y = obj->segment.trans.z_position - offset * sinYaw;
    offset = entry->lanes[3] << 3;
    checkpoint->lanes[3].x = obj->segment.trans.x_position + offset * cosYaw;
    checkpoint->lanes[3].y = obj->segment.trans.z_position - offset * sinYaw;
}

Object *racecheckFindNearest(f32 x, f32 y, f32 z, s32 ignoreHeight) {
    Object **checkpoints;
    Object *obj;
    Object *nearest;
    f32 nearestDistance;
    f32 distance;
    f32 dx;
    f32 dz;
    f32 dy;
    s32 i;

    nearestDistance = 1000000.0f;
    checkpoints = gCheckpoints;
    nearest = NULL;
    i = MAX_CHECKPOINTS;
    while (i--) {
        obj = *checkpoints++;
        if (obj != NULL) {
            dx = obj->segment.trans.x_position - x;
            dz = obj->segment.trans.z_position - z;
            distance = dx * dx + dz * dz;
            if (!ignoreHeight) {
                dy = obj->segment.trans.y_position - y;
                distance += dy;
            }
            if (nearest == NULL || distance < nearestDistance) {
                nearest = obj;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

Object *racecheckFindPrevious(s32 index) {
    s32 i;
    Object *obj;

    i = index;
    do {
        i--;
        if (i < 0) {
            i = MAX_CHECKPOINTS - 1;
        }
        obj = gCheckpoints[i];
    } while (i != index && obj == NULL);
    return obj;
}

Object *racecheckFindNext(s32 index) {
    s32 i;
    Object *obj;

    i = index;
    do {
        i++;
        if (i >= MAX_CHECKPOINTS) {
            i = 0;
        }
        obj = gCheckpoints[i];
    } while (i != index && obj == NULL);
    return obj;
}

// 1 when the position is in front of the checkpoint, -1 behind it and 0 out of range.
s32 racecheckStatus(Object *obj, f32 x, f32 y, f32 z, s32 ignoreHeight) {
    Checkpoint *checkpoint;
    f32 dx;
    f32 dz;
    f32 distance;

    if (obj != NULL) {
        checkpoint = (Checkpoint *) obj->racer;
        dx = obj->segment.trans.x_position - x;
        dz = obj->segment.trans.z_position - z;
        distance = dx * dx + dz * dz;
        if (!ignoreHeight) {
            dx = obj->segment.trans.y_position - y;
            distance = dx * dx;
        }
        if (distance < checkpoint->radiusSquared) {
            dx = checkpoint->normal.x * x + checkpoint->normal.y * y + checkpoint->normal.z * z +
                 checkpoint->planeDistance;
            if (dx < 0.0f) {
                return 1;
            }
            return -1;
        }
    }
    return 0;
}

f32 racecheckDistance(Object *obj, f32 x, f32 y, f32 z, UNUSED s32 ignoreHeight) {
    Checkpoint *checkpoint;
    f32 distance;

    distance = 32768.0f;
    if (obj != NULL) {
        checkpoint = (Checkpoint *) obj->racer;
        distance = checkpoint->normal.x * x + checkpoint->normal.y * y + checkpoint->normal.z * z +
                   checkpoint->planeDistance;
    }
    return distance;
}

void sprintInit(void) {
    s32 i;
    s32 status;
    s32 count;
    SprintRacer *racer;
    Object *nearest;
    Object **players;
    Checkpoint *checkpoint;
    Object *player;

    rl_racecheckRefresh();
    players = objGetPlayerlist(&count);
    for (i = 0, racer = gSprintRacers; i < count; i++, racer++) {
        player = *players++;
        status = 0;
        if (player != NULL) {
            nearest = rl_racecheckFindNearest(player->segment.trans.x_position, player->segment.trans.y_position,
                                              player->segment.trans.z_position, TRUE);
            status = rl_racecheckStatus(nearest, player->segment.trans.x_position, player->segment.trans.y_position,
                                        player->segment.trans.z_position, TRUE);
            if (nearest != NULL) {
                checkpoint = (Checkpoint *) nearest->racer;
            }
        }
        switch (status) {
            case -1:
                racer->previous = rl_racecheckFindPrevious(checkpoint->index);
                racer->next = nearest;
                break;
            case 1:
                racer->previous = nearest;
                racer->next = rl_racecheckFindNext(checkpoint->index);
                break;
            default:
                racer->previous = NULL;
                racer->next = NULL;
                break;
        }
        racer->laps = 0;
        racer->checkpoints = 0;
        racer->distance = rl_racecheckDistance(racer->next, player->segment.trans.x_position,
                                               player->segment.trans.y_position, player->segment.trans.z_position,
                                               TRUE);
        racer->behindStart = FALSE;
        racer->isAI = i >= count - numberOfAI;
        racer->skill = i - 1;
        racer->lane = i - 1;
        racer->rank = i;
        racer->boosts = raceGameStartBoost;
        racer->pickup = SPRINT_PICKUP_NONE;
        racer->boostTimer = 0;
        racer->rankTime = 0;
        racer->score = 0;
        racer->stuckTime = 0;
    }
    gSprintCountdown = (6 * SPRINT_FPS);
    if (racingInGame && !raceGameSingleScreen) {
        gSprintCountdown += (5 * SPRINT_FPS);
    }
    gResultsOpen = 0;
    gResultsLine = -1;
    gResultsGlow[0] = 0;
    gResultsGlow[1] = 0;
    gResultsGlow[2] = 0;
    gResultsGlow[3] = 0;
    gResultsSave = FALSE;
    gResultsSecret = FALSE;
}

void sprintUpdate(s32 updateRate) {
    s32 i;
    s32 j;
    s32 rank;
    s32 status;
    s32 count;
    s32 oldCountdown;
    f32 change;
    Checkpoint *checkpoint;
    Object **players;
    Object *player;
    SprintRacer *racer;
    SprintRacer *other;
    UNUSED s32 pad[2];

    players = objGetPlayerlist(&count);
    if (count <= 0) {
        return;
    }
    for (i = 0, racer = gSprintRacers; i < count; i++, racer++) {
        player = *players++;
        if (racer->previous != NULL && racer->next != NULL) {
            status = rl_racecheckStatus(racer->previous, player->segment.trans.x_position,
                                        player->segment.trans.y_position, player->segment.trans.z_position, TRUE);
            stubbed_printf("%d) Check %08x, State %d\n", i, racer->previous, status);
            if (rl_racecheckStatus(racer->next, player->segment.trans.x_position, player->segment.trans.y_position,
                                   player->segment.trans.z_position, TRUE) == 1) {
                checkpoint = (Checkpoint *) racer->next->racer;
                racer->previous = racer->next;
                racer->next = rl_racecheckFindNext(checkpoint->index);
                racer->checkpoints++;
                if (racer->checkpoints >= gCheckpointCount) {
                    if (!racer->behindStart && racer->score == 0) {
                        racer->laps++;
                    }
                    racer->checkpoints -= gCheckpointCount;
                    racer->behindStart = FALSE;
                }
            } else if (status == -1) {
                checkpoint = (Checkpoint *) racer->previous->racer;
                racer->next = racer->previous;
                racer->previous = rl_racecheckFindPrevious(checkpoint->index);
                racer->checkpoints--;
                if (racer->checkpoints < 0) {
                    racer->behindStart = TRUE;
                    racer->checkpoints += gCheckpointCount;
                }
            }
            change = racer->distance;
            racer->distance = rl_racecheckDistance(racer->next, player->segment.trans.x_position,
                                                   player->segment.trans.y_position,
                                                   player->segment.trans.z_position, TRUE);
            change = racer->distance - change;
            if (gSprintCountdown <= 0 && change > -0.075f && change < 0.075f) {
                racer->stuckTime += updateRate;
            } else {
                racer->stuckTime = 0;
            }
        }
        if (racer->boostTimer > 0) {
            racer->boostTimer -= updateRate;
        }
    }
    for (i = 0, racer = gSprintRacers; i < count; i++, racer++) {
        rank = 0;
        j = 0;
        other = gSprintRacers;
        for (; j < count; j++, other++) {
            if (j != i) {
                if (racer->laps < other->laps || racer->score < other->score) {
                    rank++;
                } else if (racer->laps == other->laps) {
                    if (racer->behindStart && !other->behindStart) {
                        rank++;
                    } else if (racer->behindStart == other->behindStart) {
                        if (racer->checkpoints < other->checkpoints) {
                            rank++;
                        } else if (racer->checkpoints == other->checkpoints &&
                                   racer->distance > other->distance) {
                            rank++;
                        }
                    }
                }
            }
        }
        if (racer->rank == rank) {
            racer->rankTime += updateRate;
        } else {
            racer->rankTime = 0;
        }
        racer->rank = rank;
        if (racer->isAI) {
            checkpoint = (Checkpoint *) racer->previous->racer;
            if (racer->skill == 0 && checkpoint->unk2) {
                if (racer->rank == 0 && racer->rankTime >= (6 * SPRINT_FPS)) {
                    racer->lane = 1;
                } else if (racer->rank != 0 || racer->rankTime < (6 * SPRINT_FPS)) {
                    racer->lane = 0;
                }
            }
        }
    }
    if (gSprintCountdown > 0) {
        oldCountdown = gSprintCountdown;
        gSprintCountdown -= updateRate;
        if (oldCountdown >= (5 * SPRINT_FPS) && gSprintCountdown < (5 * SPRINT_FPS)) {
            amSndPlay(356, NULL);
        } else if (oldCountdown >= (4 * SPRINT_FPS) && gSprintCountdown < (4 * SPRINT_FPS)) {
            amSndPlay(354, NULL);
        } else if (oldCountdown >= (3 * SPRINT_FPS) && gSprintCountdown < (3 * SPRINT_FPS)) {
            amSndPlay(352, NULL);
        } else if (oldCountdown >= (2 * SPRINT_FPS) && gSprintCountdown < (2 * SPRINT_FPS)) {
            amSndPlay(218, NULL);
        }
    }
    if (gSprintCountdown < (2 * SPRINT_FPS)) {
        sprintUpdatePickupSpawns(updateRate);
        sprintUpdateRaceState(count, updateRate);
    }
    if (racingInGame && gSprintRacers[0].score != 0) {
        sprintUpdateResults(0, updateRate);
    }
}

// Run the race clocks, find the finishers and leave the race.
void sprintUpdateRaceState(s32 count, s32 updateRate) {
    s32 i;
    s32 limit;
    s32 finished;
    SprintRacer *racer;

    switch (multiFinished) {
        case 0:
            limit = raceGameTime * (60 * SPRINT_FPS);
            currentGameTime += updateRate;
            for (i = 0; i < count; i++) {
                if (gSprintRacers[i].score == 0) {
                    multiPlayer[i].unk90 += updateRate;
                    if (raceGameType != 0 && (u32) multiPlayer[i].unk90 > (u32) limit) {
                        multiPlayer[i].unk90 = limit;
                    }
                }
            }
            i = 0;
            gSprintUnused = -1;
            racer = gSprintRacers;
            if (raceGameType == 0) {
                for (; i < count; i++, racer++) {
                    if (racer->laps >= raceGameLaps && racer->score == 0) {
                        racer->score = 4 - racer->rank;
                        if (!racer->isAI) {
                            racer->isAI = TRUE;
                            racer->lane = mathRnd(0, 2);
                        }
                    }
                }
            } else if (currentGameTime >= limit) {
                currentGameTime = limit;
                for (; i < count; i++, racer++) {
                    racer->score = 4 - racer->rank;
                    if (!racer->isAI) {
                        racer->isAI = TRUE;
                        racer->lane = mathRnd(0, 2);
                    }
                }
            }
            finished = TRUE;
            racer = gSprintRacers;
            i = count;
            while (i--) {
                if (racer->score == 0 && !racer->isAI) {
                    finished = FALSE;
                }
                racer++;
            }
            if (finished) {
                i = count;
                while (i--) {
                    multiPlayer[i].pad14 = 5 - gSprintRacers[i].score;
                }
                multiFinished = 1;
                if (raceGameSingleScreen) {
                    amDittyPlay(78);
                    amTuneSetFadeScaled(0.34f, 32);
                } else if (!racingInGame || gSprintRacers[0].score == 4) {
                    amTunePlay(87);
                } else {
                    amTunePlay(88);
                }
            }
            break;
        case 1:
            gameoverFade[0] += updateRate;
            if (gameoverFade[0] >= 256) {
                gameoverFade[0] = 255;
                multiFinished = 2;
                if (raceGameSingleScreen) {
                    amTuneSetFadeScaled(2.0f, 127);
                }
            }
            break;
        case 2:
            for (i = 0; i < count; i++) {
                if (joyGetPressed(i) & (A_BUTTON | START_BUTTON)) {
                    if (gResultsSave) {
                        mainSaveGlobalFlags();
                    }
                    if (racingInGame) {
                        if (raceGameSingleScreen) {
                            mainChangeLevel(racingReturnLevel, racingCharacter, racingReturnSetup, 16, 1, 0);
                        } else if (gSprintRacers[0].score == 4 && !mainGetGameFlag(37)) {
                            mainChangeLevel(394, 3, 0, 16, 1, 0);
                        } else {
                            mainChangeLevel(285, 3, 0, 16, 1, 0);
                        }
                        multiFinished = 3;
                    } else {
                        amTuneSetFade(0.5f, 0);
                        mainChangeCameras(1);
                        mainFrontInit(21, 0, 0);
                        multiFinished = 3;
                    }
                    break;
                }
            }
            break;
    }
    if (multiFinished) {
        mainPauseDisable(10);
    }
}

s32 sprintAIJoypad(s32 playerNo, s32 *stickX, s32 *stickY, s32 *buttons, s32 *pressed) {
    f32 dx;
    f32 dz;
    f32 speed;
    f32 length;
    Object *player;
    Object *next;
    Checkpoint *checkpoint;
    SprintRacer *racer;

    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        racer = &gSprintRacers[playerNo];
        if (racer->isAI) {
            if (!rl_sprintCountdown()) {
                player = objGetPlayerNo(playerNo);
                if (racer->stuckTime > SPRINT_FPS / 3 && raceGameIDNumber == 2 && racer->checkpoints >= 15 &&
                    racer->checkpoints < 17) {
                    racer->next = rl_racecheckFindNext(39);
                    racer->previous = rl_racecheckFindPrevious(40);
                    racer->checkpoints = 39;
                    racer->behindStart = TRUE;
                    racer->stuckTime = 0;
                }
                next = racer->next;
                checkpoint = (Checkpoint *) next->racer;
                switch (racer->lane) {
                    case 0:
                        dx = checkpoint->lanes[0].x;
                        dz = checkpoint->lanes[0].y;
                        speed = 65.0f;
                        break;
                    default:
                        dx = checkpoint->lanes[2].x;
                        dz = checkpoint->lanes[2].y;
                        speed = 62.5f;
                        break;
                    case 2:
                        dx = checkpoint->lanes[1].x;
                        dz = checkpoint->lanes[1].y;
                        speed = 60.0f;
                        break;
                    case 3:
                        dx = checkpoint->lanes[3].x;
                        dz = checkpoint->lanes[3].y;
                        speed = 62.5f;
                        break;
                }
                dx = player->segment.trans.x_position - dx;
                dz = dz - player->segment.trans.z_position;
                length = sqrtf(dx * dx + dz * dz);
                if (length > 0.0f) {
                    length = checkpoint->speed * speed / length;
                }
                *stickX = dx * length;
                *stickY = dz * length;
                *buttons = 0;
                *pressed = 0;
                switch (racer->skill) {
                    case 0:
                        if (racer->rank != 0 && racer->boostTimer <= 0 && racer->boosts > 0) {
                            racer->boostTimer = (2 * SPRINT_FPS);
                            *pressed = A_BUTTON;
                        }
                        if (racer->rank != 3 && racer->pickup != SPRINT_PICKUP_NONE && mathRnd(1, 1000) > 975) {
                            *pressed |= Z_TRIG;
                        }
                        break;
                    case 1:
                        if (racer->rank != 0 && racer->boostTimer <= 0 && racer->boosts > 0 &&
                            mathRnd(1, 1000) > 990) {
                            racer->boostTimer = (2 * SPRINT_FPS);
                            *pressed = A_BUTTON;
                        }
                        if (racer->rank != 3 && racer->pickup != SPRINT_PICKUP_NONE && mathRnd(1, 1000) > 995) {
                            *pressed |= Z_TRIG;
                        }
                        break;
                }
            } else {
                *stickX = 0;
                *stickY = 0;
                *buttons = 0;
                *pressed = 0;
            }
            return TRUE;
        }
    }
    return FALSE;
}

void sprintPickedUpBoost(s32 playerNo) {
    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        if (gSprintRacers[playerNo].boosts < SPRINT_BOOST_LIMIT) {
            gSprintRacers[playerNo].boosts++;
        }
    }
}

void sprintPickedUpOil(s32 playerNo) {
    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        gSprintRacers[playerNo].pickup = SPRINT_PICKUP_OIL;
    }
}

void sprintPickedUpBomb(s32 playerNo) {
    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        gSprintRacers[playerNo].pickup = SPRINT_PICKUP_BOMB;
    }
}

s32 sprintPlayerBoost(s32 playerNo) {
    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        if (gSprintRacers[playerNo].boosts > 0) {
            gSprintRacers[playerNo].boosts--;
            return TRUE;
        }
    }
    return FALSE;
}

s32 sprintPlayerFire(Object *obj, s32 playerNo) {
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 distance;
    f32 nearest;
#endif
    Object *shot;
    SprintObstacleEntry entry;
    s32 count;
    TrackHeight **heights;

    if (playerNo >= 0 && playerNo < MAX_RACERS) {
        if (gSprintRacers[playerNo].pickup != SPRINT_PICKUP_NONE) {
            entry.common.x = obj->segment.trans.x_position;
            entry.common.y = obj->segment.trans.y_position;
            entry.common.z = obj->segment.trans.z_position;
            count = trackGetHeights(obj->segment.trans.x_position, obj->segment.trans.z_position, 0, &heights);
            if (count != 0) {
#if defined(VERSION_pal) || defined(VERSION_jpn)
                if (raceGameSingleScreen) {
                    nearest = 32767.0f;
                    while (count--) {
                        distance = heights[count]->y - obj->segment.trans.y_position;
                        if (distance < 0.0f) {
                            distance = -distance;
                        }
                        if (distance < nearest) {
                            entry.common.y = heights[count]->y;
                            nearest = distance;
                        }
                    }
                } else
#endif
                {
                    while (count--) {
                        if (heights[count]->y < obj->segment.trans.y_position) {
                            entry.common.y = heights[count]->y;
                            break;
                        }
                    }
                }
            }
            entry.owner = obj;
            if (gSprintRacers[playerNo].pickup == SPRINT_PICKUP_BOMB) {
                entry.common.objectID = OBJECT_OBSTACLE_BOMB;
                entry.timer = SPRINT_FPS * 8;
                if (raceGameSingleScreen) {
                    amSndPlay(SOUND_DROP_BOMB, NULL);
                } else {
                    amSndPlayXYZ(SOUND_DROP_BOMB, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                }
            } else {
                if (!raceGameSingleScreen) {
                    entry.common.objectID = OBJECT_OBSTACLE_OIL;
                    amSndPlayXYZ(SOUND_DROP_OIL, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, NULL);
                } else {
                    entry.common.objectID = OBJECT_SHOT_BOMB_SINGLE;
                    amSndPlay(SOUND_DROP_OIL, NULL);
                }
                entry.timer = SPRINT_FPS * 10;
            }
            shot = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
            if (shot != NULL) {
                shot->segment.unk3C = 0;
            }
            gSprintRacers[playerNo].pickup = SPRINT_PICKUP_NONE;
            return TRUE;
        }
    }
    return FALSE;
}

s32 sprintCountdown(void) {
    if (gSprintCountdown >= (2 * SPRINT_FPS)) {
        return TRUE;
    }
    return FALSE;
}

void sprintHitOilSlick(Object *obj) {
    SprintPlayer *player;

    player = (SprintPlayer *) obj->racer;
    if (player != NULL) {
        player->halfTurnYaw = player->manualYaw;
        player->spinTimer = 30;
        player->halfTurning = 2;
        if (raceGameSingleScreen) {
            amSndPlay(SOUND_HIT, NULL);
        } else {
            if (player->hitSound != NULL) {
                amSndStopXYZ(player->hitSound);
            }
            if (player->speechSound != NULL) {
                amSndStopXYZ(player->speechSound);
            }
            amSndPlayXYZ(SOUND_HIT, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, &player->hitSound);
            if (player->playerIndex == 0 && numberOfPlayers - numberOfAI == 1) {
                amSndPlayXYZ(mathRnd(gSprintSpeech[racingCharacter * 2], gSprintSpeech[racingCharacter * 2 + 1]),
                             obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, &player->speechSound);
            } else {
                amSndPlayXYZ(mathRnd(160, 169), obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, &player->speechSound);
            }
        }
        if (!rl_sprintAIPlayer(player->playerIndex)) {
            rumbleMax(player->playerIndex, 40, 0.2f);
        }
    }
}

void sprintHitBomb(Object *obj) {
    SprintPlayer *player;

    player = (SprintPlayer *) obj->racer;
    if (player != NULL) {
        player->halfTurnYaw = player->manualYaw;
        player->spinTimer = 60;
        player->halfTurning = 2;
        if (raceGameSingleScreen) {
            amSndPlay(SOUND_HIT, NULL);
        } else {
            if (player->hitSound != NULL) {
                amSndStopXYZ(player->hitSound);
            }
            if (player->speechSound != NULL) {
                amSndStopXYZ(player->speechSound);
            }
            amSndPlayXYZ(SOUND_HIT, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, &player->hitSound);
            if (player->playerIndex == 0 && numberOfPlayers - numberOfAI == 1) {
                amSndPlayXYZ(mathRnd(gSprintSpeech[racingCharacter * 2], gSprintSpeech[racingCharacter * 2 + 1]),
                             obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, &player->speechSound);
            } else {
                amSndPlayXYZ(mathRnd(160, 169), obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, &player->speechSound);
            }
        }
        if (!rl_sprintAIPlayer(player->playerIndex)) {
            rumbleMax(player->playerIndex, 75, 0.2f);
        }
    }
}

// Place a random pickup at one of the free spots.
void sprintUpdatePickupSpawns(s32 updateRate) {
    s32 spot;
    Object *obj;
    SprintPickupEntry entry;
    s16 *table;
    s32 type;
    UNUSED s32 pad;

    if (gPickupSpotCount > 0 && raceGamePickups != 0) {
        gPickupTimer -= updateRate;
        if (gPickupTimer <= 0) {
            if (gPickupSpotCount > 1) {
                do {
                    spot = mathRnd(0, gPickupSpotCount - 1);
                } while (spot == gLastPickupSpot);
            } else {
                spot = 0;
            }
            type = mathRnd(0, 7);
            table = gSprintPickupTables[raceGamePickups - 1];
            obj = gPickupSpots[spot];
            entry.common.objectID = table[type];
            entry.common.x = obj->segment.trans.x_position;
            entry.common.y = obj->segment.trans.y_position;
            entry.common.z = obj->segment.trans.z_position;
            entry.seconds = 10;
            obj = objSetupObject(&entry.common, OBJECT_SPAWN_UNK01);
            if (obj != NULL) {
                obj->segment.unk3C = 0;
            }
            gLastPickupSpot = spot;
            gPickupTimer = mathRnd(0, SPRINT_FPS * 3) + SPRINT_FPS * 5;
        }
    }
}

void sprintInitInstruments(void) {
    gSprintBoostIcon[0].texture = texLoadTexture(SPRINT_TEXTURE(614));
    gSprintBoostDial[0].texture = texLoadTexture(SPRINT_TEXTURE(617));
    gSprintOilIcon[0].texture = texLoadTexture(SPRINT_TEXTURE(615));
    gSprintBombIcon[0].texture = texLoadTexture(SPRINT_TEXTURE(616));
    gSprintNumber1[0].texture = texLoadTexture(SPRINT_TEXTURE(618));
    gSprintNumber2[0].texture = texLoadTexture(SPRINT_TEXTURE(619));
    gSprintNumber3[0].texture = texLoadTexture(SPRINT_TEXTURE(620));
    gSprintNumber4[0].texture = texLoadTexture(SPRINT_TEXTURE(621));
    gSprintGo[0].texture = texLoadTexture(SPRINT_TEXTURE(622));
}

// Record the time, award the unlocks and open the results panel.
void sprintUpdateResults(s32 playerNo, s32 updateRate) {
    if (playerNo >= 0 && playerNo < numberOfPlayers) {
        if (gResultsOpen == 0) {
            gSprintRacers[playerNo].records = sprintInsertBestTime(multiPlayer[playerNo].unk90 * 100 / SPRINT_FPS,
                                                              &gSprintRacers[playerNo].recordRank);
            if (gSprintRacers[playerNo].records != NULL) {
                if (raceGameIDNumber == 0) {
                    if (gSprintRacers[playerNo].score == 4 && !(globalflags.unk6A & 1)) {
                        mainSetGameFlag(66, TRUE);
                        gResultsSecret = TRUE;
                    }
                } else if (raceGameIDNumber == 1) {
                    if (gSprintRacers[playerNo].score == 4 && !(globalflags.unk6A & 2)) {
                        mainSetGameFlag(67, TRUE);
                        gResultsSecret = TRUE;
                    }
                } else if (raceGameIDNumber == 2) {
                    if (gSprintRacers[playerNo].score == 4 && !(globalflags.unk6A & 4)) {
                        mainSetGameFlag(68, TRUE);
                        gResultsSecret = TRUE;
                    }
                }
                if (!(globalflags.unk6A & 0x10) && RACE_TIMES[1][0].time < 3000 && RACE_TIMES[2][0].time < SPRINT_SECOND_COURSE_TIME) {
                    mainSetGameFlag(70, TRUE);
                    gResultsSecret = TRUE;
                }
                gResultsSave = TRUE;
            }
        }
        if (gResultsOpen < 256) {
            gResultsOpen += updateRate * 4;
            if (gResultsOpen >= 256) {
                gResultsOpen = 256;
                gResultsLine = 0;
            }
        } else if (gResultsLine >= 0 && gResultsLine < 4) {
            gResultsGlow[gResultsLine] += updateRate * 8;
            if (gResultsGlow[gResultsLine] > 256) {
                gResultsGlow[gResultsLine++] = 256;
            }
        }
    }
}

void sprintDrawResults(Gfx **gfx, s32 playerNo) {
    s32 centreY;
    s32 height;
    s32 halfWidth;
    s32 halfHeight;
    s32 time;
    s32 minutes;
    s32 seconds;
    s32 second;
    s32 minute;
    char text[24];
    s32 y;

    if (playerNo >= 0 && playerNo < numberOfPlayers) {
        if (raceGameSingleScreen) {
            centreY = 120;
            height = 22;
            y = 120;
            if (gResultsSecret) {
                y = 112;
                height = 30;
            }
        } else {
            centreY = 38;
            height = 22;
            y = 38;
            if (gResultsSecret) {
                centreY = 46;
                height = 30;
            }
        }
        time = gResultsOpen;
        halfWidth = (time * 64) >> 8;
        halfHeight = (height * time) >> 8;
        frontDrawRectangle(gfx, 160 - halfWidth, centreY - halfHeight, halfWidth + 160, halfHeight + centreY, 160);
        second = SPRINT_FPS;
        minute = (60 * SPRINT_FPS);
        time = multiPlayer[playerNo].unk90;
        minutes = time / minute;
        time -= minutes * minute;
        if (minutes > 99) {
            minutes = 99;
        }
        seconds = time / second;
        time -= seconds * second;
        time = time * 100 / second;
        sprintf(text, SPRINT_TIME_FORMAT, minutes, seconds, time);
        fontUseFont(FONT_LARGE);
        y -= 19;
        rl_drawGlowingText(gfx, 160, y, gSprintPlaces[4 - gSprintRacers[playerNo].score], ALIGN_TOP_CENTER, 0, 128, 255,
                           255, gResultsGlow[0]);
        y += 13;
        rl_drawGlowingText(gfx, 160, y, text, ALIGN_TOP_CENTER, 0, 128, 255, 255, gResultsGlow[1]);
        if (gResultsSecret) {
            y += 15;
            rl_drawGlowingText(gfx, 160, y, SPRINT_SECRET, ALIGN_TOP_CENTER, 255, 255, 64, 255,
                               gResultsGlow[2]);
        }
        y += 15;
        rl_drawGlowingText(gfx, 160, y, SPRINT_PROMPT, ALIGN_TOP_CENTER, 255, 85, 0, 255, gResultsGlow[3]);
    }
}

void sprintDrawSpeedometer(Gfx **gfx, Object *obj) {
    SprintPlayer *player;
    s32 speed;
    s32 i;
    u32 colour;
    FrontRectangle *bar;
    FrontRectangle *edge;
    s32 *flicker;

    if (obj != NULL) {
        player = (SprintPlayer *) obj->racer;
        if (player != NULL) {
            speed = player->speed * SPRINT_SPEED_SCALE;
            if (speed < 0) {
                speed = -speed;
            }
            i = 0;
            bar = gSpeedBars;
            edge = gSpeedBarEdges;
            flicker = gSpeedBarFlicker;
            for (; i < SPEED_BAR_COUNT; i++) {
                colour = bar->colour & ~0xFF;
                if (i < speed) {
                    bar->colour = colour | 170;
                    edge->colour = ((*flicker * 170) >> 8) | colour;
                } else {
                    bar->colour = colour | 85;
                    edge->colour = ((*flicker * 85) >> 8) | colour;
                }
                flicker++;
                bar++;
                edge++;
            }
            speed = player->speed * SPRINT_BAR_SCALE;
            if (speed < 0) {
                speed = -speed;
            }
            fxDrawDigitalNumber(168, 204, speed, 3, speed > 500);
        }
    }
    frontDrawRectangles(gfx, SPEED_BAR_COUNT, gSpeedBars, 0);
    frontDrawRectangles(gfx, SPEED_BAR_COUNT, gSpeedBarEdges, 0);
}

void sprintDrawInstruments(Gfx **gfx, UNUSED Mtx **mtx, UNUSED Vertex **vtx, s32 numPlayers) {
    s32 i;
    s32 x;
    s32 rank;
    SprintRacer *racer;
    HudPoint *points;
    s32 width;
    s32 height;
    char laps[16];
    char boosts[16];
    AlignmentFlags alignment;
    s32 fade;
    u8 *colour;

    if (numPlayers > 0) {
        fontBackground(0, 0, 0, 0);
        if (multiFinished > 0 && multiFinished < 10) {
            fontUseFont(FONT_COLOURFUL);
            viGetCurrentSize(&width, &height);
            fade = ((255 - gameoverFade[0]) << 24) | 0xFFFF00;
            fxScreenEffect(gfx, otherScreen, width, height, 0, 0, width, height, fade);
        }
        if (racingInGame && !raceGameSingleScreen) {
            racer = gSprintRacers;
            if (racer->score != 0) {
                rank = 4 - racer->score;
            } else {
                rank = racer->rank;
            }
            sprintDrawSpeedometer(gfx, objGetPlayerNo(0));
#ifdef VERSION_jpn
            laps[0] = '0' + gSprintRacers[0].laps / 10;
            laps[1] = '0' + gSprintRacers[0].laps % 10;
            laps[2] = 0x83;
            laps[3] = 0xB1;
            laps[4] = 0;
            sprintf(boosts, "%02d", racer->boosts);
#else
            sprintf(laps, "laps %02d", gSprintRacers[0].laps);
            sprintf(boosts, "%02d", gSprintRacers[0].boosts);
#endif
            fontUseFont(FONT_LARGE);
            fontColour(0, 0, 0, 255, 255);
            fontPrintXY(gfx, 31, 17, laps, ALIGN_TOP_LEFT);
            fontPrintXY(gfx, 279, 43, boosts, ALIGN_TOP_CENTER);
            fontPrintXY(gfx, 57, 193, gSprintOrdinals[rank], ALIGN_TOP_LEFT);
            fontColour(0, 255, 128, 255, 255);
            fontPrintXY(gfx, 30, 16, laps, ALIGN_TOP_LEFT);
            fontPrintXY(gfx, 278, 42, boosts, ALIGN_TOP_CENTER);
            fontPrintXY(gfx, 56, 192, gSprintOrdinals[rank], ALIGN_TOP_LEFT);
            rcpTileWrite(gfx, gSprintPickupIcons[gSprintRacers[0].pickup], 38, 34, 255, 255, 255, 255);
            rcpTileWrite(gfx, gSprintBoostDial, 278, 28, 255, 255, 255, 255);
            rcpTileWriteX(gfx, gSprintNumbers[rank], 43.0f, 209.0f, 1.5f, 1.5f, 0x000000FE, 1);
            rcpTileWriteX(gfx, gSprintNumbers[rank], 42.0f, 208.0f, 1.5f, 1.5f, 0x00FF80FE, 1);
            if (gSprintRacers[0].score != 0) {
                sprintDrawResults(gfx, 0);
            }
        } else if (raceGameSingleScreen || numPlayers >= 3) {
            racer = gSprintRacers;
            i = 0;
#ifdef VERSION_jpn
            if (!raceGameSingleScreen || !(viGetVideoMode() & 1)) {
                points = gSprintQuarters[0];
            } else {
                points = gSprintWideQuarters[0];
            }
#else
            points = gSprintQuarters[0];
#endif
            for (; i < numPlayers; points += QUARTER_POINTS, racer++, i++) {
                colour = gSprintColours[i];
                if (racer->score == 0) {
#ifdef VERSION_jpn
                    laps[0] = '0' + racer->laps / 10;
                    laps[1] = '0' + racer->laps % 10;
                    laps[2] = 0x83;
                    laps[3] = 0xB1;
                    laps[4] = 0;
                    sprintf(boosts, "%2d", racer->boosts);
                    fontColour(0, 0, 0, 255, 255);
                    fontPrintXY(gfx, points[QUARTER_LAPS].x + 1, points[QUARTER_LAPS].y + 1, laps, ALIGN_TOP_LEFT);
                    fontPrintXY(gfx, points[QUARTER_BOOSTS].x + 1, points[QUARTER_BOOSTS].y + 1, boosts, ALIGN_TOP_LEFT);
                    rcpTileWrite(gfx, gSprintBoostIcon, points[QUARTER_BOOST_ICON].x + 1, points[QUARTER_BOOST_ICON].y + 1, 0, 0, 0,
                                 255);
                    fontColour(colour[0], colour[1], colour[2], 255, 255);
                    fontPrintXY(gfx, points[QUARTER_LAPS].x, points[QUARTER_LAPS].y, laps, ALIGN_TOP_LEFT);
                    fontPrintXY(gfx, points[QUARTER_BOOSTS].x, points[QUARTER_BOOSTS].y, boosts, ALIGN_TOP_LEFT);
                    rcpTileWrite(gfx, gSprintBoostIcon, points[QUARTER_BOOST_ICON].x, points[QUARTER_BOOST_ICON].y, 255, 255, 255, 255);
#else
                    sprintf(laps, "lap %02d", racer->laps);
                    sprintf(boosts, "%02d", racer->boosts);
                    fontColour(0, 0, 0, 255, 255);
                    fontUseFont(FONT_LARGE);
                    fontPrintXY(gfx, points[QUARTER_LAPS].x + 1, points[QUARTER_LAPS].y + 1, laps, ALIGN_TOP_LEFT);
                    rcpTileWrite(gfx, gSprintBoostIcon, points[QUARTER_BOOST_ICON].x + 1, points[QUARTER_BOOST_ICON].y + 1, 0, 0, 0,
                                 255);
                    fontPrintXY(gfx, points[QUARTER_BOOSTS].x + 1, points[QUARTER_BOOSTS].y + 1, boosts, ALIGN_TOP_LEFT);
                    fontColour(colour[0], colour[1], colour[2], 255, 255);
                    fontUseFont(FONT_LARGE);
                    fontPrintXY(gfx, points[QUARTER_LAPS].x, points[QUARTER_LAPS].y, laps, ALIGN_TOP_LEFT);
                    rcpTileWrite(gfx, gSprintBoostIcon, points[QUARTER_BOOST_ICON].x, points[QUARTER_BOOST_ICON].y, 255, 255, 255, 255);
                    fontPrintXY(gfx, points[QUARTER_BOOSTS].x, points[QUARTER_BOOSTS].y, boosts, ALIGN_TOP_LEFT);
#endif
                    rcpTileWrite(gfx, gSprintPickupIcons[racer->pickup], points[QUARTER_PICKUP].x, points[QUARTER_PICKUP].y, 255, 255,
                                 255, 255);
                    rcpTileWrite(gfx, gSprintNumbers[racer->rank], points[QUARTER_RANK].x + 1, points[QUARTER_RANK].y + 1, 0, 0, 0,
                                 255);
                    rcpTileWrite(gfx, gSprintNumbers[racer->rank], points[QUARTER_RANK].x, points[QUARTER_RANK].y,
                                 colour[0], colour[1], colour[2], 255);
                } else {
                    sprintf(laps, "%s %s", front_text[SPRINT_PLACE_TEXT], gSprintPlaces[4 - racer->score]);
                    if (i & 1) {
                        alignment = ALIGN_TOP_RIGHT;
                        x = 288;
                    } else {
                        alignment = ALIGN_TOP_LEFT;
                        x = 32;
                    }
#ifndef VERSION_jpn
                    fontUseFont(FONT_LARGE);
#endif
                    fontColour(0, 0, 0, 255, 255);
                    fontPrintXY(gfx, x + 1, points[QUARTER_LAPS].y + 1, laps, alignment);
                    fontColour(colour[0], colour[1], colour[2], 255, 255);
                    fontPrintXY(gfx, x, points[QUARTER_LAPS].y, laps, alignment);
                }

            }
            if (racingInGame && gSprintRacers[0].score != 0) {
                sprintDrawResults(gfx, 0);
            }
        } else {
            for (i = 0, racer = gSprintRacers; i < numPlayers; racer++, i++) {
                if ((viGetVideoMode() & 1) || frontGet2PlayerSplit()) {
                    points = gSprintSideBySideLayouts[i];
                } else {
                    points = gSprintStackedLayouts[i];
                }
                if (racer->score != 0) {
                    rank = 4 - racer->score;
#ifdef VERSION_jpn
                    sprintf(laps, "%s %s", front_text[SPRINT_PLACE_TEXT], gSprintPlaces[rank]);
                    colour = gSprintColours[i];
                    if (i & 1) {
                        alignment = ALIGN_TOP_RIGHT;
                        x = 288;
                    } else {
                        alignment = ALIGN_TOP_LEFT;
                        x = 32;
                    }
                    fontColour(0, 0, 0, 255, 255);
                    fontPrintXY(gfx, x + 1, points[HALF_BOOSTS].y + 1, laps, alignment);
                    fontColour(colour[0], colour[1], colour[2], 255, 255);
                    fontPrintXY(gfx, x, points[HALF_BOOSTS].y, laps, alignment);
#endif
                } else {
                    rank = racer->rank;
#ifdef VERSION_jpn
                    laps[0] = '0' + racer->laps / 10;
                    laps[1] = '0' + racer->laps % 10;
                    laps[2] = 0x83;
                    laps[3] = 0xB1;
                    laps[4] = 0;
                    sprintf(boosts, "%02d", racer->boosts);
#else
                }
                sprintf(laps, "laps %02d", racer->laps);
                sprintf(boosts, "%02d", racer->boosts);
                fontUseFont(FONT_LARGE);
#endif
                fontColour(0, 0, 0, 255, 255);
                fontPrintXY(gfx, points[HALF_LAPS].x + 1, points[HALF_LAPS].y + 1, laps, ALIGN_TOP_LEFT);
                fontPrintXY(gfx, points[HALF_BOOSTS].x + 1, points[HALF_BOOSTS].y + 15, boosts, ALIGN_TOP_CENTER);
                fontPrintXY(gfx, points[HALF_RANK].x + 15, points[HALF_RANK].y - 15, gSprintOrdinals[rank], ALIGN_TOP_LEFT);
                fontColour(0, 255, 128, 255, 255);
                fontPrintXY(gfx, points[HALF_LAPS].x, points[HALF_LAPS].y, laps, ALIGN_TOP_LEFT);
                fontPrintXY(gfx, points[HALF_BOOSTS].x, points[HALF_BOOSTS].y + 14, boosts, ALIGN_TOP_CENTER);
                fontPrintXY(gfx, points[HALF_RANK].x + 14, points[HALF_RANK].y - 16, gSprintOrdinals[rank], ALIGN_TOP_LEFT);
                rcpTileWrite(gfx, gSprintBoostDial, points[HALF_BOOSTS].x, points[HALF_BOOSTS].y, 255, 255, 255, 255);
                rcpTileWriteX(gfx, gSprintNumbers[rank], points[HALF_RANK].x + 1, points[HALF_RANK].y + 1, 1.5f, 1.5f, 0x000000FE, 1);
                rcpTileWriteX(gfx, gSprintNumbers[rank], points[HALF_RANK].x, points[HALF_RANK].y, 1.5f, 1.5f, 0x00FF80FE, 1);
                rcpTileWrite(gfx, gSprintPickupIcons[racer->pickup], points[HALF_PICKUP].x, points[HALF_PICKUP].y, 255, 255, 255,
                             255);
#ifdef VERSION_jpn
                }
#endif
            }
        }
        if (gSprintCountdown > 0 && gSprintCountdown <= (6 * SPRINT_FPS)) {
            i = gSprintCountdown / (SPRINT_FPS / 2);
            if (gSprintCountdownIcons[i] != NULL) {
                rcpTileWrite(gfx, gSprintCountdownIcons[i], 161, 121, 0, 0, 0, 255);
                rcpTileWrite(gfx, gSprintCountdownIcons[i], 159, 119, 255, 255, 0, 255);
            }
        }
    }
}

void sprintFreeInstruments(void) {
    texFreeTexture(gSprintBombIcon[0].texture);
    gSprintBombIcon[0].texture = NULL;
    texFreeTexture(gSprintOilIcon[0].texture);
    gSprintOilIcon[0].texture = NULL;
    texFreeTexture(gSprintBoostIcon[0].texture);
    gSprintBoostIcon[0].texture = NULL;
    texFreeTexture(gSprintBoostDial[0].texture);
    gSprintBoostDial[0].texture = NULL;
    texFreeTexture(gSprintNumber1[0].texture);
    gSprintNumber1[0].texture = NULL;
    texFreeTexture(gSprintNumber2[0].texture);
    gSprintNumber2[0].texture = NULL;
    texFreeTexture(gSprintNumber3[0].texture);
    gSprintNumber3[0].texture = NULL;
    texFreeTexture(gSprintNumber4[0].texture);
    gSprintNumber4[0].texture = NULL;
    texFreeTexture(gSprintGo[0].texture);
    gSprintGo[0].texture = NULL;
}

void racingInGameStart(s32 singleScreen) {
    s32 i;
    s32 character;

    mainRefreshMultiPlayer();
    character = racingCharacter;
    for (i = 0; i < MAX_RACERS; i++) {
        gameoverFade[i] = 0;
        multiPlayer[i].playerCharacter = 3;
        multiPlayer[i].character.unk4.lower5 = character;
        character = (character + 1) & 3;
    }
    raceGameStoredType = raceGameType;
    raceGameStoredLaps = raceGameLaps;
    raceGameStoredPickups = raceGamePickups;
    raceGameStoredStartBoost = raceGameStartBoost;
    raceGameType = 0;
    raceGameLaps = 3;
    raceGamePickups = 7;
    raceGameStartBoost = 3;
    raceGameSingleScreen = singleScreen;
    currentGameTime = 0;
    multiFinished = 0;
    numberOfAI = 3;
    numberOfPlayers = 4;
    racingInGame = TRUE;
}

void racingInGameEnd(void) {
    raceGameType = raceGameStoredType;
    raceGameLaps = raceGameStoredLaps;
    raceGamePickups = raceGameStoredPickups;
    raceGameStartBoost = raceGameStoredStartBoost;
    numberOfPlayers = 1;
    racingInGame = FALSE;
}

// Insert a time in the table for the current course. The initials are VEL or JUN.
RaceTime *sprintInsertBestTime(u32 time, s8 *rank) {
    RaceTime *times;
    s32 i;
    s32 j;

    switch (raceGameIDNumber) {
        default:
            times = RACE_TIMES[4];
            break;
        case 0:
            times = RACE_TIMES[0];
            break;
        case 1:
            times = RACE_TIMES[1];
            break;
        case 2:
            times = RACE_TIMES[2];
            break;
        case 3:
            times = RACE_TIMES[3];
            break;
    }
    i = RACE_TIME_COUNT;
    while (i > 0 && time < times[i - 1].time) {
        i--;
    }
    if (i != RACE_TIME_COUNT) {
        j = RACE_TIME_COUNT - 1;
        while (j > i) {
            times[j].time = times[j - 1].time;
            times[j].initial1 = times[j - 1].initial1;
            times[j].initial2 = times[j - 1].initial2;
            times[j].initial3 = times[j - 1].initial3;
            j--;
        }
        times[i].time = time;
        if (racingCharacter & 3) {
            times[i].initial1 = 'J' - 'A';
            times[i].initial2 = 'U' - 'A';
            times[i].initial3 = 'N' - 'A';
        } else {
            times[i].initial1 = 'V' - 'A';
            times[i].initial2 = 'E' - 'A';
            times[i].initial3 = 'L' - 'A';
        }
    } else {
        times = NULL;
    }
    *rank = i;
    return times;
}

void sprintShipCollision(Object *obj, Object *other) {
    ObjectHit *hit;
    ObjectHit *otherHit;
    ObjectHitSphere *sphere;
    ObjectHitSphere *otherSphere;
    SprintPlayer *player;
    SprintPlayer *otherPlayer;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 radius;
    f32 distance;
    f32 overlap;
    f32 scale;
    s32 i;
    s32 j;
    s32 bumped;

    hit = obj->unk4C;
    player = (SprintPlayer *) obj->racer;
    otherHit = other->unk4C;
    otherPlayer = (SprintPlayer *) other->racer;
    bumped = FALSE;
    sphere = hit->unk40;
    i = hit->unk32;
    while (i--) {
        otherSphere = otherHit->unk40;
        j = otherHit->unk32;
        while (j--) {
            dx = (sphere->unkC + player->slideX) - (otherSphere->unkC + otherPlayer->slideX);
            dy = sphere->unk10 - otherSphere->unk10;
            dz = (sphere->unk14 + player->slideZ) - (otherSphere->unk14 + otherPlayer->slideZ);
            radius = sphere->unk24 + otherSphere->unk24;
            distance = sqrtf(dx * dx + dz * dz);
            if (dy > -radius && dy < radius && distance < radius) {
                overlap = radius - distance;
                if (distance != 0.0f) {
                    scale = overlap / (2.0f * distance);
                    dx *= scale;
                    dz *= scale;
                } else {
                    dx = 0.0f;
                    dz = distance * -0.5f;
                }
                player->slideX += dx;
                player->slideZ += dz;
                otherPlayer->slideX -= dx;
                otherPlayer->slideZ -= dz;
                if (overlap > 5.0f) {
                    bumped = TRUE;
                }
            }
            otherSphere++;
        }
        sphere++;
    }
    if (bumped) {
        if (!rl_sprintAIPlayer(player->playerIndex)) {
            rumbleMax(player->playerIndex, 50, 0.2f);
        }
        if (!rl_sprintAIPlayer(otherPlayer->playerIndex)) {
            rumbleMax(player->playerIndex, 50, 0.2f);
        }
    }
}
