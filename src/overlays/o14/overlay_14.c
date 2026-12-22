// RunLink resolves these imports on load. Keep the original header prototypes.
#define amSndPlay rl_amSndPlay
#define amSndStop rl_amSndStop
#define amTunePlay rl_amTunePlay
#define arcadeScreen rl_arcadeScreen
#define camCopyOrthoMatrix rl_camCopyOrthoMatrix
#define camProjectPoint rl_camProjectPoint
#define camSetScissor rl_camSetScissor
#define camStandardOrtho rl_camStandardOrtho
#define controlGetMaxCharge rl_controlGetMaxCharge
#define currentobjects rl_currentobjects
#define fontBackground rl_fontBackground
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define fontStringWidth rl_fontStringWidth
#define fontUseFont rl_fontUseFont
#define frB rl_frB
#define frR rl_frR
#define freeFrontEndItem rl_freeFrontEndItem
#define freeFrontEndList rl_freeFrontEndList
#define frontDrawObj rl_frontDrawObj
#define frontDrawRectangles rl_frontDrawRectangles
#ifdef VERSION_pal
#define frontGetLanguage rl_frontGetLanguage
#endif
#define frontGetWorldName rl_frontGetWorldName
#ifdef VERSION_jpn
#define frontGetHourTime rl_frontGetHourTime
#define frontPrintFixedWidthTime rl_frontPrintFixedWidthTime
#endif
#define frontInitTarget rl_frontInitTarget
#define frontPlayerTarget rl_frontPlayerTarget
#define frontPrintNum rl_frontPrintNum
#define front_text rl_front_text
#define frontendptrs rl_frontendptrs
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontvtx rl_frontvtx
#define fxDrawDigitalNumber rl_fxDrawDigitalNumber
#define fxDrawLine rl_fxDrawLine
#define fxDrawWindow rl_fxDrawWindow
#define fxTinyPrint rl_fxTinyPrint
#define gameInWindow rl_gameInWindow
#define hideinstruments rl_hideinstruments
#define initColourCycle rl_initColourCycle
#define instDrawHealth rl_instDrawHealth
#define instFreeHealthMeter rl_instFreeHealthMeter
#define instInitHealthMeter rl_instInitHealthMeter
#define instInitMsgQueues rl_instInitMsgQueues
#define instMsgQueueTick rl_instMsgQueueTick
#define instScreenToSpriteCoord rl_instScreenToSpriteCoord
#define instSpriteToScreenCoord rl_instSpriteToScreenCoord
#define levelGetLevel rl_levelGetLevel
#define loadFrontEndItem rl_loadFrontEndItem
#define loadFrontEndList rl_loadFrontEndList
#define mainGetGame rl_mainGetGame
#define mainGetGameCharacter rl_mainGetGameCharacter
#define mainGetGameFlag rl_mainGetGameFlag
#define mainGetPauseMode rl_mainGetPauseMode
#define mainSaveGame rl_mainSaveGame
#define mainSetGameFlag rl_mainSetGameFlag
#define mathMtxF2L rl_mathMtxF2L
#define matrixScale rl_matrixScale
#define matrixTranslate rl_matrixTranslate
#define msgQueues rl_msgQueues
#define objGetPlayerlist rl_objGetPlayerlist
#define objTvTimes rl_objTvTimes
#define objtrans rl_objtrans
#define pointListRPY rl_pointListRPY
#define rcpSetBorderColour rl_rcpSetBorderColour
#define setupFrontEndList rl_setupFrontEndList
#define sprSetTextureFilter rl_sprSetTextureFilter
#define sprintf rl_sprintf
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define tribaltable rl_tribaltable
#define updateColourCycle rl_updateColourCycle
#define viConvertXY rl_viConvertXY
#define viGetCurrentSize rl_viGetCurrentSize

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "f3ddkr.h"
#include "font.h"
#include "gameVi.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "objects.h"
#include "textures.h"

#define BAR_VERTEX_COUNT 8
#define WEAPON_COUNT 16
#define REGION_COUNT 31

#ifdef VERSION_pal
#define INST_TICKS_PER_SECOND 50
#define FRONT_TEXT(id) ((id) + 1) // One more string comes before the ones used here
#define LOCK_FADE_TIME 17
#define TARGET_FADE_TIME 75
#define BEAR_BAR_TIME 200
#define GAUGE_NOTCH_X 50
#define STATS_VALUE_X 150
#else
#define INST_TICKS_PER_SECOND 60
#define FRONT_TEXT(id) (id)
#define LOCK_FADE_TIME 20
#define TARGET_FADE_TIME 90
#define BEAR_BAR_TIME 240
#define GAUGE_NOTCH_X 30
#define STATS_VALUE_X 140
#endif
#define FUEL_GAUGE_MAX (60 * INST_TICKS_PER_SECOND)

#ifdef VERSION_jpn
#define TRIBAL_BAR_X 81.0f
#define TRIBAL_ICON_X -263.0f
#define TRIBAL_TEXT_X 175.0f
#define TRIBAL_SPACING 52
#else
#define TRIBAL_BAR_X 69.0f
#define TRIBAL_ICON_X -251.0f
#define TRIBAL_TEXT_X 180.0f
#define TRIBAL_SPACING 48
#endif

/* Front end items used here. */
#define FRONT_ITEM_WEAPONS 10 // One for each weapon
#define FRONT_ITEM_EDGE_TEXTURE 26
#define FRONT_ITEM_BAR_TEXTURE 27
#define FRONT_ITEM_CORNER_TEXTURE 29

/* Triangles read by DMA. Every list here starts on an 8-byte boundary. */
typedef union TriangleDma {
    Triangle triangle;
    long long int force_structure_alignment;
} TriangleDma;

/* Size: 0x0A bytes */
typedef struct SightLine {
    /* 0x00 */ s16 x1;
    /* 0x02 */ s16 y1;
    /* 0x04 */ s16 x2;
    /* 0x06 */ s16 y2;
    /* 0x08 */ s16 type;
} SightLine;

typedef struct LockLine {
    s8 x1;
    s8 y1;
    s8 x2;
    s8 y2;
} LockLine;

/* Same layout as FrontEndObject in menu.c. Size: 0x20 bytes */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ union {
        s8 unk1C[4];
        f32 scroll;
        s16 timer;
    } unk1C;
} FrontEndObject;

/* Centre of an object, seen by the sight. */
typedef struct SightHit {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
} SightHit;

/* Behaviour data of the object that draws the sight. */
typedef struct SightData {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ s16 health;
    /* 0x1E */ u8 pad1E[0x48 - 0x1E];
    /* 0x48 */ f32 x; // From the middle of the screen
    /* 0x4C */ f32 y;
    /* 0x50 */ Object *target;
    /* 0x54 */ s32 showLock;
    /* 0x58 */ u8 pad58[0x5C - 0x58];
    /* 0x5C */ u8 lockTime;
    /* 0x5D */ s8 unk5D; // 0 to 20
    /* 0x5E */ s16 unk5E; // 0 to 90
    /* 0x60 */ u8 pad60[0x94 - 0x60];
    /* 0x94 */ u32 active : 1;
    /*      */ u32 showTargetLines : 1;
} SightData;

/* Results of one region. Same data as GameUnk334. Size: 8 bytes */
typedef struct RegionStats {
    /* 0x00 */ u8 tribalsRescued;
    /* 0x01 */ u8 tribalsKilled;
    /* 0x02 */ u16 kills;
    /* 0x04 */ u32 time;
} RegionStats;

extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern FrontEndObject currentobjects[54];
extern s32 frontendptrs[180];
extern s32 objtrans;
extern u8 frR;
extern u8 frB;
extern char **front_text;
extern s8 *tribaltable; // Number of tribals in each region
extern u8 gameInWindow;
extern s32 arcadeScreen;

s32 frontInitTarget(void);
void frontPlayerTarget(Object *obj, ControlPlayer *player, s32 updateRate);
void rcpSetBorderColour(s32 red, s32 green, s32 blue);
void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void loadFrontEndItem(s32 item);
void freeFrontEndItem(s32 item);
void frontDrawObj(s32 index);
void frontPrintNum(s32 num, s32 x, s32 y, s32 font, s32 digits, u32 colour, u32 padColour);
char *frontGetWorldName(s32 world);
#ifdef VERSION_jpn
void frontGetHourTime(s32 time, char *hourText, char *minuteText, char *secondText, char *hundredthText);
void frontPrintFixedWidthTime(s32 x, s32 y, char *minutes, char *seconds, char *fraction, char separator);
#endif
void instInitHealthMeter(void);
void instFreeHealthMeter(void);
void instInitMsgQueues(void);
void instDrawHealth(Object *obj, s32 health, s32 maxHealth, s32 updateRate);
void instMsgQueueTick(ControlPlayer *player, s32 updateRate);
void instSpriteToScreenCoord(s32 *x, s32 *y);
void instScreenToSpriteCoord(s32 *x, s32 *y);
void fxDrawLine(s16 x1, s16 y1, s16 x2, s16 y2, u8 type);
void fxTinyPrint(s16 x, s16 y, char *text);
void fxDrawDigitalNumber(s32 x, s32 y, s32 value, s32 numDigits, s32 red);
void fxDrawWindow(Gfx **gfx, s32 style, s32 x, s32 y, s32 width, s32 height, s32 opacity);
void camCopyOrthoMatrix(Matrix dest);
void matrixTranslate(f32 x, f32 y, f32 z, Matrix m);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainGetGameFlag(s32 flag);
void mainSaveGame(s32 saveFileNum);
s32 controlGetMaxCharge(MultiCharacter *character, s32 weapon);
Object **objGetPlayerlist(s32 *count);

void instDrawAimTurnArrow(Object *obj, ControlPlayer *player, s32 updateRate);
void instDrawAimSight(Object *obj, s32 zoomed);
void instInitWeaponBar(void);
void instWeaponBarTick(s32 updateRate);
void instDrawWeaponBar(s32 updateRate);
void instFreeWeaponGraphics(void);
void instBearBarTick(s32 updateRate);
void instDrawBarsAndWeaponPanel(ControlPlayer *player, s32 updateRate);
void instDrawSelectedWeapon(s32 updateRate);
s32 frontDrawRegionStats(s32 updateRate);
void frontDrawRegionWeaponStat(s32 type, s32 weapon, s32 x, s32 y);
void instDrawSegmentedGauge(s32 value, s32 max, s32 x1, s32 y1, s32 x2, s32 y2, s32 opacity);

// Noise blended over the environment colour.
Gfx gInstNoiseMode[] = {
    gsDPSetCombineLERP(NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT, NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT),
    gsDPSetOtherMode(G_CYC_1CYCLE | G_TC_FILT | 0xF, G_RM_XLU_SURF | G_RM_XLU_SURF2),
};
Vertex gPanelVertices[20] = {
    { 0, 0, 0, 255, 255, 255, 255 },
    { 0, -4, 0, 255, 255, 255, 255 },
    { 0, -55, 0, 255, 255, 255, 255 },
    { 0, -59, 0, 255, 255, 255, 255 },
    { 4, 0, 0, 255, 255, 255, 255 },
    { 4, -4, 0, 255, 255, 255, 255 },
    { 4, -55, 0, 255, 255, 255, 255 },
    { 4, -59, 0, 255, 255, 255, 255 },
    { 36, -55, 0, 255, 255, 255, 255 },
    { 36, -59, 0, 255, 255, 255, 255 },
    { 43, -55, 0, 255, 255, 255, 255 },
    { 43, -59, 0, 255, 255, 255, 255 },
    { 55, 0, 0, 255, 255, 255, 255 },
    { 55, -4, 0, 255, 255, 255, 255 },
    { 55, -30, 0, 255, 255, 255, 255 },
    { 55, -37, 0, 255, 255, 255, 255 },
    { 59, 0, 0, 255, 255, 255, 255 },
    { 59, -4, 0, 255, 255, 255, 255 },
    { 59, -30, 0, 255, 255, 255, 255 },
    { 59, -37, 0, 255, 255, 255, 255 },
};
TriangleDma gPanelLeftTriangles[6] = {
    { { { { BACKFACE_DRAW, 0, 1, 4 } }, { 96, 96 }, { 96, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 1, 5, 4 } }, { 96, 0 }, { 0, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 3, 2, 7 } }, { 96, 96 }, { 96, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 2, 6, 7 } }, { 96, 0 }, { 0, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 12, 13, 16 } }, { 0, 96 }, { 0, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 13, 17, 16 } }, { 0, 0 }, { 96, 0 }, { 96, 96 } } },
};
TriangleDma gPanelRightTriangles[10] = {
    { { { { BACKFACE_DRAW, 1, 2, 5 } }, { 0, 96 }, { 96, 96 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 2, 6, 5 } }, { 96, 96 }, { 96, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 4, 5, 12 } }, { 0, 96 }, { 0, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 5, 13, 12 } }, { 0, 0 }, { 96, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 6, 7, 8 } }, { 96, 0 }, { 0, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 7, 9, 8 } }, { 0, 96 }, { 96, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 13, 14, 17 } }, { 96, 0 }, { 0, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 14, 18, 17 } }, { 0, 0 }, { 0, 96 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 8, 15, 14 } }, { 96, 0 }, { 0, 96 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 8, 10, 15 } }, { 96, 0 }, { 96, 96 }, { 0, 96 } } },
};
TriangleDma gPanelCornerTriangles[4] = {
    { { { { BACKFACE_DRAW, 8, 9, 10 } }, { 0, 192 }, { 96, 192 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 9, 11, 10 } }, { 96, 192 }, { 96, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 14, 15, 18 } }, { 0, 192 }, { 0, 0 }, { 96, 192 } } },
    { { { { BACKFACE_DRAW, 15, 19, 18 } }, { 0, 0 }, { 96, 0 }, { 96, 192 } } },
};
TriangleDma gPanelFillTriangles[3] = {
    { { { { BACKFACE_DRAW, 5, 6, 8 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 5, 8, 14 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 5, 14, 13 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
};
Vertex gBarVertices[8] = {
    { 0, 12, 0, 255, 255, 255, 255 },
    { 0, 8, 0, 255, 255, 255, 255 },
    { 0, -8, 0, 255, 255, 255, 255 },
    { 0, -12, 0, 255, 255, 255, 255 },
    { 1, 12, 0, 255, 255, 255, 255 },
    { 1, 8, 0, 255, 255, 255, 255 },
    { 1, -8, 0, 255, 255, 255, 255 },
    { 1, -12, 0, 255, 255, 255, 255 },
};
TriangleDma gBarEdgeTriangles[4] = {
    { { { { BACKFACE_DRAW, 0, 1, 4 } }, { 0, 0 }, { 0, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 1, 5, 4 } }, { 0, 96 }, { 96, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 2, 3, 6 } }, { 0, 96 }, { 0, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 3, 7, 6 } }, { 0, 0 }, { 96, 0 }, { 96, 96 } } },
};
TriangleDma gBarFillTriangles[2] = {
    { { { { BACKFACE_DRAW, 1, 2, 5 } }, { 0, 96 }, { 0, 96 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 2, 6, 5 } }, { 0, 96 }, { 96, 96 }, { 96, 96 } } },
};
Vertex gWeaponBarVertices[4] = {
    { -6, 0, 0, 255, 255, 255, 255 },
    { -6, 1, 0, 255, 255, 255, 255 },
    { 6, 0, 0, 255, 255, 255, 255 },
    { 6, 1, 0, 255, 255, 255, 255 },
};
TriangleDma gWeaponBarTriangles[2] = {
    { { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0 }, { 96, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 1, 3, 2 } }, { 96, 0 }, { 96, 96 }, { 0, 96 } } },
};
Vertex gGaugeVertices[24] = {
    { 0, 14, 0, 255, 255, 255, 255 },
    { 4, 14, 0, 255, 255, 255, 255 },
    { 116, 0, 0, 255, 255, 255, 255 },
    { 120, 0, 0, 255, 255, 255, 255 },
    { 0, 10, 0, 255, 255, 255, 255 },
    { 4, 10, 0, 255, 255, 255, 255 },
    { 116, -4, 0, 255, 255, 255, 255 },
    { 120, -4, 0, 255, 255, 255, 255 },
    { 0, -13, 0, 255, 255, 255, 255 },
    { 4, -13, 0, 255, 255, 255, 255 },
    { 116, -13, 0, 255, 255, 255, 255 },
    { 120, -13, 0, 255, 255, 255, 255 },
    { 0, -17, 0, 255, 255, 255, 255 },
    { 4, -17, 0, 255, 255, 255, 255 },
    { 116, -17, 0, 255, 255, 255, 255 },
    { 120, -17, 0, 255, 255, 255, 255 },
    { GAUGE_NOTCH_X, 14, 0, 255, 255, 255, 255 },
    { GAUGE_NOTCH_X + 4, 14, 0, 255, 255, 255, 255 },
    { GAUGE_NOTCH_X, 10, 0, 255, 255, 255, 255 },
    { GAUGE_NOTCH_X + 4, 10, 0, 255, 255, 255, 255 },
    { GAUGE_NOTCH_X, 0, 0, 255, 255, 255, 255 },
    { GAUGE_NOTCH_X + 4, 0, 0, 255, 255, 255, 255 },
    { 4, 0, 0, 255, 255, 255, 255 },
    { 4, -4, 0, 255, 255, 255, 255 },
};
TriangleDma gGaugeCapTriangles[10] = {
    { { { { BACKFACE_DRAW, 0, 1, 4 } }, { 96, 96 }, { 0, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 1, 5, 4 } }, { 0, 96 }, { 0, 0 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 2, 3, 6 } }, { 0, 96 }, { 96, 96 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 3, 7, 6 } }, { 96, 96 }, { 96, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 8, 9, 12 } }, { 96, 0 }, { 0, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 9, 13, 12 } }, { 0, 0 }, { 0, 96 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 10, 11, 14 } }, { 0, 0 }, { 96, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 11, 15, 14 } }, { 96, 0 }, { 96, 96 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 16, 17, 18 } }, { 0, 96 }, { 96, 96 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 17, 19, 18 } }, { 96, 96 }, { 96, 0 }, { 0, 0 } } },
};
TriangleDma gGaugeEdgeTriangles[12] = {
    { { { { BACKFACE_DRAW, 22, 2, 23 } }, { 0, 96 }, { 96, 96 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 2, 6, 23 } }, { 96, 96 }, { 96, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 4, 5, 8 } }, { 0, 96 }, { 0, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 5, 9, 8 } }, { 0, 0 }, { 96, 0 }, { 96, 96 } } },
    { { { { BACKFACE_DRAW, 6, 7, 10 } }, { 0, 0 }, { 0, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 7, 11, 10 } }, { 0, 96 }, { 96, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 9, 10, 13 } }, { 0, 0 }, { 96, 0 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 10, 14, 13 } }, { 96, 0 }, { 96, 96 }, { 0, 96 } } },
    { { { { BACKFACE_DRAW, 1, 16, 5 } }, { 0, 96 }, { 96, 96 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 16, 18, 5 } }, { 96, 96 }, { 96, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 18, 19, 20 } }, { 0, 0 }, { 0, 96 }, { 96, 0 } } },
    { { { { BACKFACE_DRAW, 19, 20, 21 } }, { 0, 96 }, { 96, 0 }, { 96, 96 } } },
};
TriangleDma gGaugeFillTriangles[4] = {
    { { { { BACKFACE_DRAW, 5, 18, 22 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 18, 20, 22 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 23, 6, 9 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 6, 10, 9 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
};
// Front end items, ending with -1.
s16 gInstLoadList[] = { 0, 1, 2, 3, 4, 7, 5, 9, 8, 26, 27, 28, 29, 45, 46, -1 };
s16 gInstSetupList[] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 12, 13, -1 };
FrontRectangle gAmmoRectangles[7] = {
    { 57, 21, 74, 44, 0x00000000 },
    { 67, 24, 71, 26, 0x00FF00FF },
    { 67, 27, 71, 29, 0x00FF00FF },
    { 66, 30, 71, 32, 0x00FF00FF },
    { 65, 33, 71, 35, 0x00FF00FF },
    { 63, 36, 71, 38, 0x00FF00FF },
    { 60, 39, 71, 41, 0x00FF00FF },
};
s32 D_overlay_14_000044D0 = 0; // Unused in this overlay
TriangleDma gTurnTriangle[1] = {
    { { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
};
Vertex gTurnLeftVertices[3] = {
    { -136, 0, 0, 255, 64, 8, 255 },
    { -120, -16, 0, 255, 64, 8, 255 },
    { -120, 16, 0, 255, 64, 8, 255 },
};
Vertex gTurnRightVertices[3] = {
    { 136, 0, 0, 255, 64, 8, 255 },
    { 120, 16, 0, 255, 64, 8, 255 },
    { 120, -16, 0, 255, 64, 8, 255 },
};
s32 gTurnTimer = 0;
SightLine gZoomLines[26] = {
    { 0, 119, 103, 119, 12 },
    { 104, 116, 104, 123, 13 },
    { 88, 100, 81, 107, 13 },
    { 80, 108, 80, 116, 13 },
    { 80, 123, 80, 131, 13 },
    { 81, 132, 88, 139, 13 },
    { 61, 107, 57, 111, 13 },
    { 56, 112, 56, 116, 13 },
    { 56, 123, 56, 127, 13 },
    { 57, 128, 61, 132, 13 },
    { 216, 119, 319, 119, 12 },
    { 214, 116, 214, 123, 13 },
    { 230, 100, 237, 107, 13 },
    { 238, 108, 238, 116, 13 },
    { 238, 123, 238, 131, 13 },
    { 237, 132, 230, 139, 13 },
    { 257, 107, 261, 111, 13 },
    { 262, 112, 262, 116, 13 },
    { 262, 123, 262, 127, 13 },
    { 261, 128, 257, 132, 13 },
    { 32, 80, 34, 80, 0 },
    { 34, 81, 34, 114, 0 },
    { 32, 115, 34, 115, 0 },
    { 287, 80, 285, 80, 0 },
    { 285, 81, 285, 114, 0 },
    { 287, 115, 285, 115, 0 },
};
SightLine gSightArcs[2] = {
    { 6, 6, 14, 14, 12 },
    { 13, 17, 17, 13, 12 },
};
SightLine gTargetLines[5] = {
    { 17, 8, 20, 5, 29 },
    { 17, -8, 20, -5, 29 },
    { 20, -4, 20, 4, 29 },
    { 22, 4, 25, 4, 28 },
    { 22, -5, 25, -5, 28 },
};
SightLine gScopeLines[22] = {
    { -22, 3, -22, 9, 13 },
    { -21, 10, -10, 21, 13 },
    { -9, 22, 9, 22, 0 },
    { -8, 21, 8, 21, 0 },
    { 9, 21, 20, 10, 13 },
    { 21, 9, 21, 3, 13 },
    { -16, 16, -18, 18, 12 },
    { 0, 25, 0, 23, 13 },
    { 16, 16, 18, 18, 12 },
    { -31, 0, -28, 0, 12 },
    { -25, 0, -18, 0, 12 },
    { 18, 0, 25, 0, 12 },
    { 28, 0, 31, 0, 12 },
    { -22, -2, -22, -8, 13 },
    { -21, -9, -10, -20, 13 },
    { -9, -21, 9, -21, 0 },
    { -8, -20, 8, -20, 0 },
    { 9, -20, 20, -9, 13 },
    { 21, -8, 21, -2, 13 },
    { -16, -16, -18, -18, 12 },
    { 0, -24, 0, -22, 13 },
    { 16, -16, 18, -18, 12 },
};
TriangleDma gSightTriangles[4] = {
    { { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 3, 4, 5 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 6, 7, 8 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    { { { { BACKFACE_DRAW, 9, 10, 11 } }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
};
// Coordinates of the corners.
s8 gSightPoints[12 * 2] = {
    -4, 14, 4, 14, 0, 4,
    14, 4, 14, -4, 4, 0,
    4, -14, -4, -14, 0, -4,
    -14, -4, -14, 4, -4, 0,
};
LockLine gLockLines[16] = {
    { -16, -16, 16, -16 },
    { 16, -16, 16, -10 },
    { 13, -10, 16, -10 },
    { 13, -13, 13, -10 },
    { -13, -13, 13, -13 },
    { -13, -13, -13, -10 },
    { -16, -10, -13, -10 },
    { -16, -16, -16, -10 },
    { -16, 16, 16, 16 },
    { 16, 10, 16, 16 },
    { 13, 10, 16, 10 },
    { 13, 10, 13, 13 },
    { -13, 13, 13, 13 },
    { -13, 10, -13, 13 },
    { -16, 10, -13, 10 },
    { -16, 10, -16, 16 },
};
s32 gTribalBarX[BAR_VERTEX_COUNT] = { 5, 5, -8, -12, 5, 5, -8, -10 };

SoundHandle gWeaponBarSound;
s16 gTribalBarTimer;
s16 gRegionStatsShown;
s16 gGaugeOpacity;
s32 gLastWeapon;
s32 gMostKillsWeapon;   // -1 when there is none
s32 gBestAccuracyWeapon;
s32 gMostShotsWeapon;
s32 gNewTribalRecord;
s32 gNewTimeRecord;

void frontInitInstruments(void) {
    frontInitTarget();
    rcpSetBorderColour(0, 0, 0);
    loadFrontEndList(gInstLoadList);
    setupFrontEndList(gInstSetupList);
    instInitWeaponBar();
    instInitHealthMeter();
    instInitMsgQueues();
    gTribalBarTimer = 0;
    gRegionStatsShown = FALSE;
    gGaugeOpacity = 0;
}

/* Arrow towards the aim when the player faces away from it. */
void instDrawAimTurnArrow(Object *obj, ControlPlayer *player, s32 updateRate) {
    s16 turn;

    gTurnTimer += updateRate;
    if (player->unk540_0 && (gTurnTimer & 0x10)) {
        turn = obj->segment.trans.rotation.y_rotation - player->aimPointYaw;
        if (turn < -0xA00 || turn > 0xA00) {
            texDPInit(&frontgfx);
            texDPTextureX(&frontgfx, NULL, 7, 0);
            gDPSetEnvColor(frontgfx++, 255, 255, 255, 0);
            gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 128);
            if (turn < -0x800) {
                gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gTurnLeftVertices), 3, 0);
            } else {
                gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gTurnRightVertices), 3, 0);
            }
            gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gTurnTriangle), 1, TRIN_DISABLE_TEXTURE);
            gDPPipeSync(frontgfx++);
            gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
        }
    }
}

/* Sight of the object the player controls. */
void instDrawAimSight(Object *obj, s32 zoomed) {
    SightData *sight;
    s16 sightX;
    s16 sightY;
    s16 centreX;
    s16 centreY;
    s32 i;
    SightLine *line;
    s32 x;
    s32 y;
    s32 j;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 red;
    s32 green;
    s32 blue;
    s32 alpha;
    Vertex *vertex;
    s32 fade;
    Object *target;
    SightHit *hit;
    s32 width;
    s32 height;
    s32 redStep;
    s32 greenStep;
    s32 blueStep;
    s32 alphaStep;
    LockLine *lock;
    s32 lockX;
    s32 lockY;
    s32 lockSize;
    s32 count;
    Vec3f pos;
    f32 screenX;
    f32 screenY;

    sight = (SightData *) obj->racer;
    sightX = sight->x;
    sightY = sight->y;
    viGetCurrentSize(&width, &height);
    centreX = ((u32) width >> 1) + sightX;
    centreY = ((u32) height >> 1) - sightY;
    for (i = 0; i < 4; i++) {
        line = gSightArcs;
        for (j = 0; j < 2; j++) {
            if (i & 1) {
                x1 = centreX - line->x1;
                x2 = centreX - line->x2;
            } else {
                x1 = centreX + line->x1;
                x2 = centreX + line->x2;
            }
            if (i & 2) {
                y1 = centreY - line->y1;
                y2 = centreY - line->y2;
            } else {
                y1 = centreY + line->y1;
                y2 = centreY + line->y2;
            }
            fxDrawLine(x1, y1, x2, y2, line->type);
            line++;
        }
    }
    if (zoomed) {
        line = gZoomLines;
        for (i = 0; i < 26; i++) {
            fxDrawLine(line->x1, line->y1, line->x2, line->y2, line->type);
            line++;
        }
        x = 272;
        y = 192;
        viConvertXY(&x, &y);
        line = gScopeLines;
        for (i = 0; i < 22; i++) {
            fxDrawLine(line->x1 + x, line->y1 + y, line->x2 + x, line->y2 + y,
                       line->type);
            line++;
        }
        fxDrawLine(52, 30, 268, 30, 0);
        for (i = 0, x = 52; i < 37; i++) {
            if (i == 0 || i == 18 || i == 36) {
                y = 24;
            } else if (i == 9 || i == 27) {
                y = 26;
            } else {
                y = 28;
            }
            fxDrawLine(x, y, x, 29, 0);
            x += 6;
        }
        fxTinyPrint(45, 17, "-180");
        fxTinyPrint(159, 17, "0");
        fxTinyPrint(264, 17, "180");
        x = (obj->segment.trans.rotation.y_rotation * 108) >> 15;
        x = 160 - x;
        fxDrawLine(x, 31, x, 36, 0);
        currentobjects[12].trans.x_position = 114.0f;
        currentobjects[12].trans.y_position = -72.0f;
        currentobjects[12].trans.rotation.z_rotation = -(obj->segment.trans.rotation.z_rotation * 2);
        frR = frB = 0;
        objtrans = 160;
        frontDrawObj(12);
        frR = frB = 255;
        objtrans = 255;
        i = FALSE;
        if (sight->health < 100 && (sight->health & 4)) {
            i = TRUE;
        }
        fxDrawDigitalNumber(32, 192, sight->health, 4, i);
    } else {
        texDPInit(&frontgfx);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
        texDPTextureX(&frontgfx, NULL, 21, 0);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(frontvtx), 12, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gSightTriangles), 4, TRIN_DISABLE_TEXTURE);
        gDPPipeSync(frontgfx++);
        if (sight->target != NULL) {
            if (sight->unk5D != 0) {
                fade = (sight->unk5D << 16) / LOCK_FADE_TIME;
                red = 255;
                green = 32;
                blue = 16;
                alpha = 192;
                redStep = -191;
                greenStep = 223;
                blueStep = 16;
                alphaStep = -64;
            } else {
                fade = (sight->unk5E << 16) / TARGET_FADE_TIME;
                red = 64;
                green = 255;
                blue = 32;
                alpha = 128;
                redStep = 191;
                greenStep = -223;
                blueStep = -16;
                alphaStep = 64;
            }
            red = ((redStep * fade) >> 16) + red;
            green = ((greenStep * fade) >> 16) + green;
            blue = ((blueStep * fade) >> 16) + blue;
            alpha = ((alphaStep * fade) >> 16) + alpha;
        } else {
            red = 64;
            green = 255;
            blue = 32;
            alpha = 128;
        }
        vertex = frontvtx;
        for (i = 0; i < 12; i++) {
            vertex->x = gSightPoints[i << 1] + sightX;
            vertex->y = gSightPoints[(i << 1) + 1] + sightY;
            vertex->z = 0;
            vertex->r = red;
            vertex->g = green;
            vertex->b = blue;
            vertex->a = alpha;
            vertex++;
        }
        frontvtx = vertex;
        if (sight->showTargetLines) {
            for (i = 0, line = gTargetLines; i < 5; i++) {
                if ((line->type & 0xF) == 13) {
                    j = -1;
                } else {
                    j = 0;
                }
                fxDrawLine(centreX + line->x1, centreY + line->y1, centreX + line->x2,
                           centreY + line->y2, line->type);
                fxDrawLine(centreX - line->x1 + j, centreY + line->y1,
                           centreX - line->x2 + j, centreY + line->y2, line->type);
                line++;
            }
        }
        if (sight->target != NULL && sight->showLock) {
            target = sight->target;
            hit = (SightHit *) target->unk4C;
            pos.x = hit->x * target->segment.trans.scale;
            pos.y = hit->y * target->segment.trans.scale;
            pos.z = hit->z * target->segment.trans.scale;
            pointListRPY(1, &target->segment.trans.rotation, (f32 *) &pos, (f32 *) &pos);
            pos.x += target->segment.trans.x_position;
            pos.y += target->segment.trans.y_position;
            pos.z += target->segment.trans.z_position;
            if (camProjectPoint(pos.x, pos.y, pos.z, &screenX, &screenY, TRUE)) {
                lockX = screenX;
                lockY = screenY;
                lockSize = 33 - sight->lockTime;
                lock = gLockLines;
                count = 16;
                while (count--) {
                    fxDrawLine(lock->x1 * lockSize + lockX, lock->y1 * lockSize + lockY, lock->x2 * lockSize + lockX,
                               lock->y2 * lockSize + lockY, 16);
                    lock++;
                }
            }
        }
    }
}

void frontSingleInstruments(Object *obj, s32 updateRate) {
    ControlPlayer *player;
    MultiCharacter *character;
    Matrix mtx;
    s32 x;
    s32 y;
    s32 value;

    if (gRegionStatsShown) {
        frontDrawRegionStats(updateRate);
    } else if (obj != NULL && !mainGetPauseMode() && !hideinstruments && !gameInWindow && !arcadeScreen) {
        player = (ControlPlayer *) obj->racer;
        if (player->unk568 == 5 || player->unk568 == 11 || player->unkFC != 0) {
            frontPlayerTarget(obj, player, updateRate);
        }
        camStandardOrtho(&frontgfx, &frontmtx);
        if (player->unk50C != NULL &&
            (player->unk10D == 1 || ((SightData *) player->unk50C->racer)->active)) {
            instDrawAimSight(player->unk50C, player->unk10D & 1);
        }
#ifdef VERSION_pal
        if (player->unk10D == 0 && player->unk1F9 == 0 && player->unk1FA == 0) {
#else
        if (player->unk10D == 0 && player->unk1F9 == 0) {
#endif
            if (player->unk568 != 5) {
                instDrawAimTurnArrow(obj, player, updateRate);
            }
            instWeaponBarTick(updateRate);
            instDrawSelectedWeapon(updateRate);
            if (player->unk592 > 0) {
                player->unk592 -= updateRate;
                gGaugeOpacity += updateRate * 2;
                if (gGaugeOpacity > 255) {
                    gGaugeOpacity = 255;
                }
            }
            if (gGaugeOpacity > 0) {
                if (player->unk592 <= 0) {
                    gGaugeOpacity -= updateRate * 2;
                    if (gGaugeOpacity < 0) {
                        gGaugeOpacity = 0;
                    }
                }
                texDPInit(&frontgfx);
                camCopyOrthoMatrix(mtx);
                matrixTranslate(-50.0f, -80.0f, 0.0f, mtx);
                mathMtxF2L(mtx, frontmtx);
                gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
                texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_EDGE_TEXTURE], 0, 0);
                gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, gGaugeOpacity);
                gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
                gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gGaugeVertices), 24, 0);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gGaugeCapTriangles), 10, TRIN_ENABLE_TEXTURE);
                texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_BAR_TEXTURE], 0, 0);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gGaugeEdgeTriangles), 12, TRIN_ENABLE_TEXTURE);
                texDPInit(&frontgfx);
                texDPTextureX(&frontgfx, NULL, 4, 0);
                gDPSetPrimColor(frontgfx++, 0, 0, 0, 40, 50, (gGaugeOpacity * 96) >> 8);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gGaugeFillTriangles), 4, TRIN_ENABLE_TEXTURE);
                gDPPipeSync(frontgfx++);
                texDPInit(&frontgfx);
                instDrawSegmentedGauge(player->unk58C, FUEL_GAUGE_MAX, -45, -86, 66, -92, gGaugeOpacity);
                camStandardOrtho(&frontgfx, &frontmtx);
#ifndef VERSION_jpn
                fontUseFont(2);
#endif
                fontColour(0, 255, 255, 255, gGaugeOpacity);
                x = -50;
                y = -80;
                instSpriteToScreenCoord(&x, &y);
                x += 5;
                y -= 10;
#ifdef VERSION_jpn
                fontPrintXY(&frontgfx, x - 1, y - 1, front_text[FRONT_TEXT(457)], 0);
#else
                fontPrintXY(&frontgfx, x, y, front_text[FRONT_TEXT(457)], 0);
#endif
                value = (player->unk58C * 100.0f) / (f32) FUEL_GAUGE_MAX;
                fxDrawDigitalNumber(x + 128, y + 9, value, 3, value < 10);
            }
            sprSetTextureFilter(0);
            character = mainGetGameCharacter(player->playerIndex, player->character);
            instDrawHealth(obj, obj->unk4C->unk6 >> 8, character->unk2, updateRate);
            sprSetTextureFilter(1);
            instMsgQueueTick(player, updateRate);
            instBearBarTick(updateRate);
        }
    }
}

void instInitWeaponBar(void) {
    gLastWeapon = 0;
    gWeaponBarSound = NULL;
    hideinstruments = FALSE;
}

/* Move the weapon bar after the player selects another weapon. */
void instWeaponBarTick(s32 updateRate) {
    s32 numPlayers;
    Object **players;
    FrontEndObject *bar;
    ControlPlayer *player;
    s32 timer;
    MultiCharacter *character;
    f32 y;
    FrontEndObject *item;

    players = objGetPlayerlist(&numPlayers);
    if (numPlayers > 0) {
        player = (ControlPlayer *) players[0]->racer;
        character = mainGetGameCharacter(player->playerIndex, player->character);
        bar = &currentobjects[4];
        item = &currentobjects[0];
        if (player->unk540_28 & 1) {
            bar->unk1C.timer = objTvTimes(240);
            item->unk1C.scroll -= 27.0f;
            if (gWeaponBarSound != NULL) {
                amSndStop(gWeaponBarSound);
            }
            amSndPlay(139, &gWeaponBarSound);
        }
        if (player->unk540_28 & 2) {
            bar->unk1C.timer = objTvTimes(240);
            item->unk1C.scroll += 27.0f;
            if (gWeaponBarSound != NULL) {
                amSndStop(gWeaponBarSound);
            }
            amSndPlay(139, &gWeaponBarSound);
        }
        item->unk1C.scroll *= 0.875f;
        if (bar->unk1C.timer != 0) {
            if (bar->trans.y_position > -30.0f) {
                bar->trans.y_position -= updateRate * 4;
            }
            if (bar->trans.y_position < -30.0f) {
                bar->trans.y_position = -30.0f;
            }
            bar->unk1C.timer = bar->unk1C.timer - updateRate;
            if (bar->unk1C.timer < 0) {
                bar->unk1C.timer = 0;
            }
        } else {
            if (bar->trans.y_position < 46.0f) {
                bar->trans.y_position += updateRate * 4;
                if (bar->trans.y_position > 46.0f) {
                    bar->trans.y_position = 46.0f;
                }
            }
        }
        gLastWeapon = character->unk70;
    }
}

/* Weapon bar. Also keeps the models of the weapons on it loaded. */
void instDrawWeaponBar(s32 updateRate) {
    FrontEndObject *object;
    s32 i;
    MultiCharacter *character;
    s32 count;
    s32 numPlayers;
    s32 middleY;
    f32 y;
    u16 needed;
    Object **players;
    Matrix mtx;
    f32 height;
    s16 itemY[8];
    s16 items[6];

    object = &currentobjects[4];
    players = objGetPlayerlist(&numPlayers);
    if (numPlayers == 1 && !(object->trans.y_position >= 46.0f)) {
        ControlPlayer *player;

        player = (ControlPlayer *) players[0]->racer;
        character = mainGetGameCharacter(player->playerIndex, player->character);
        height = 46.0f - object->trans.y_position;
        camCopyOrthoMatrix(mtx);
        matrixTranslate(-121.0f, object->trans.y_position + 2.0f, object->trans.z_position, mtx);
        matrixScale(1.0f, height, 1.0f, mtx);
        mathMtxF2L(mtx, frontmtx);
        texDPInit(&frontgfx);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
        texDPTextureX(&frontgfx, NULL, 0, 0);
        gDPSetEnvColor(frontgfx++, 0, 40, 50, 96);
        gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gInstNoiseMode), 2);
        gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gWeaponBarVertices), 4, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gWeaponBarTriangles), 2, TRIN_ENABLE_TEXTURE);
        gDPPipeSync(frontgfx++);
        camStandardOrtho(&frontgfx, &frontmtx);
        gDPSetScissor(frontgfx++, G_SC_NON_INTERLACE, object->trans.x_position + 160.0f - 16.0f, 72,
                      object->trans.x_position + 160.0f + 16.0f,
                      120.0f - object->trans.y_position);
        middleY = (currentobjects[0].unk1C.scroll + 12.0f) + (currentobjects[4].trans.y_position - -30.0f);
        object = &currentobjects[0];
        count = 0;
        needed = 1 << character->unk70;
        i = character->unk70;
        y = middleY;
        while (y > -46.0f) {
            if (character->unkA.half_unsigned & (1 << i)) {
                needed |= 1 << i;
                itemY[count] = y;
                items[count] = i;
                count++;
                y -= 27.0f;
            }
            if (i == 0) {
                i = 15;
            } else {
                i--;
            }
        }
        i = character->unk70 + 1;
        if (i >= 15) {
            i = 0;
        }
        y = middleY + 27;
        while (y < 62.0f) {
            if (character->unkA.half_unsigned & (1 << i)) {
                needed |= 1 << i;
                itemY[count] = y;
                items[count] = i;
                count++;
                y += 27.0f;
            }
            if (i == 15) {
                i = 0;
            } else {
                i++;
            }
        }
        for (i = 0; i < WEAPON_COUNT; i++) {
            if (needed & (1 << i)) {
                if (frontendptrs[FRONT_ITEM_WEAPONS + i] == 0) {
                    loadFrontEndItem(i + FRONT_ITEM_WEAPONS);
                }
            } else if (frontendptrs[FRONT_ITEM_WEAPONS + i] != 0) {
                freeFrontEndItem(i + FRONT_ITEM_WEAPONS);
            }
        }
        object->trans.scale = 1.0f;
        sprSetTextureFilter(0);
        objtrans = 255;
        for (i = 0; i < count; i++) {
            object->trans.y_position = itemY[i];
            object->trans.flags = items[i] + FRONT_ITEM_WEAPONS;
            frontDrawObj(0);
            object->trans.scale = 0.75f;
            objtrans = 160;
            sprSetTextureFilter(1);
        }
        objtrans = 255;
        sprSetTextureFilter(0);
        camSetScissor(&frontgfx);
    }
}

void instFreeWeaponGraphics(void) {
    s32 i;

    for (i = 0; i < WEAPON_COUNT; i++) {
        if (frontendptrs[FRONT_ITEM_WEAPONS + i] != 0) {
            freeFrontEndItem(i + FRONT_ITEM_WEAPONS);
        }
    }
}

void instShowBearBar(void) {
    gTribalBarTimer = BEAR_BAR_TIME;
}

void instBearBarTick(s32 updateRate) {
    if (gTribalBarTimer != 0) {
        if (currentobjects[6].trans.x_position < TRIBAL_BAR_X) {
            currentobjects[6].trans.x_position += updateRate * 8;
            if (currentobjects[6].trans.x_position > TRIBAL_BAR_X) {
                currentobjects[6].trans.x_position = TRIBAL_BAR_X;
            }
        }
        gTribalBarTimer -= updateRate;
        if (gTribalBarTimer < 0) {
            gTribalBarTimer = 0;
        }
    } else if (currentobjects[6].trans.x_position > -91.0f) {
        currentobjects[6].trans.x_position -= updateRate * 8;
        if (currentobjects[6].trans.x_position < -91.0f) {
            currentobjects[6].trans.x_position = -91.0f;
        }
    }
}

/* Message bar, tribals bar and the panel behind the weapon. */
void instDrawBarsAndWeaponPanel(ControlPlayer *player, s32 updateRate) {
    Matrix mtx;
    f32 width;
    f32 textX;
    f32 textY;
    s32 i;
    s32 visible;
    FrontEndObject *object;
    s32 x;
    s32 y;
    Vertex *vertex;
    char *text;
    f32 iconY;
    MsgQueue *queue;
    s32 right;
    s32 top;
    char buffer[12];
    Game *game;

    object = &currentobjects[5];
    game = mainGetGame();
    width = object->trans.x_position - -78.0f;
    camCopyOrthoMatrix(mtx);
    matrixTranslate(-82.0f, object->trans.y_position, object->trans.z_position, mtx);
    matrixScale(width, 1.0f, 1.0f, mtx);
    mathMtxF2L(mtx, frontmtx);
    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_BAR_TEXTURE], 0, 0);
    gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gBarVertices), BAR_VERTEX_COUNT, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gBarEdgeTriangles), 4, TRIN_ENABLE_TEXTURE);
    gDPPipeSync(frontgfx++);
    texDPTextureX(&frontgfx, NULL, 0, 0);
    gDPSetEnvColor(frontgfx++, 0, 40, 50, 96);
    gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
    gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gInstNoiseMode), 2);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gBarFillTriangles), 2, TRIN_ENABLE_TEXTURE);
    if (object->trans.x_position > -78.0f) {
        queue = &msgQueues[player->playerIndex];
        text = front_text[queue->lockedMsg];
        gDPPipeSync(frontgfx++);
        fontUseFont(2);
#ifdef VERSION_jpn
        textX = object->trans.x_position - 122.0f + 80.0f;
        textY = 120.0f - object->trans.y_position - 1.0f;
#else
        textX = object->trans.x_position - 122.0f + 90.0f;
        textY = 120.0f - object->trans.y_position;
#endif
        gDPSetScissor(frontgfx++, G_SC_NON_INTERLACE, 82, 120.0f - (object->trans.y_position + 8.0f),
                      object->trans.x_position + 160.0f,
                      120.0f - (object->trans.y_position - 8.0f));
        fontColour(0, 0, 0, 255, 255);
        fontPrintXY(&frontgfx, textX, textY, text, 8);
        fontColour(0, 255, 255, 255, 255);
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, textX + 1.0f, textY + 1, text, 8);
#else
        fontPrintXY(&frontgfx, textX + 1.0f, textY + 1.0f, text, 8);
#endif
        camSetScissor(&frontgfx);
    }
    visible = currentobjects[6].trans.x_position > -91.0f;
    if (visible) {
        camCopyOrthoMatrix(mtx);
        object = &currentobjects[6];
        width = object->trans.x_position - -91.0f;
        matrixTranslate(-91.0f, object->trans.y_position, object->trans.z_position, mtx);
        mathMtxF2L(mtx, frontmtx);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
        texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_BAR_TEXTURE], 0, 0);
        gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(frontvtx), BAR_VERTEX_COUNT, 0);
        vertex = gBarVertices;
        for (i = 0; i < BAR_VERTEX_COUNT; i++) {
            if (i < 4) {
                frontvtx->x = gTribalBarX[i];
            } else {
                frontvtx->x = gTribalBarX[i] + width;
            }
            frontvtx->y = vertex->y;
            frontvtx->z = vertex->z;
            frontvtx->r = vertex->r;
            frontvtx->g = vertex->g;
            frontvtx->b = vertex->b;
            frontvtx->a = vertex->a;
            frontvtx++;
            vertex++;
        }
        i = 69;
        right = object->trans.x_position - 5.0f + 160.0f;
        top = 120.0f - object->trans.y_position - 8.0f;
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gBarEdgeTriangles), 4, TRIN_ENABLE_TEXTURE);
        gDPPipeSync(frontgfx++);
        texDPTextureX(&frontgfx, NULL, 0, 0);
        gDPSetEnvColor(frontgfx++, 0, 40, 50, 96);
        gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gInstNoiseMode), 2);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gBarFillTriangles), 2, TRIN_ENABLE_TEXTURE);
        gDPSetScissor(frontgfx++, G_SC_NON_INTERLACE, i, top, right, top + 17);
        camStandardOrtho(&frontgfx, &frontmtx);
        iconY = 62.0f;
        object = &currentobjects[13];
        currentobjects[13].trans.x_position = currentobjects[6].trans.x_position - -91.0f + TRIBAL_ICON_X + 20.0f;
        currentobjects[13].trans.y_position = iconY;
        x = currentobjects[13].trans.x_position + TRIBAL_TEXT_X;
        currentobjects[13].frame = 1.0f;
        frontDrawObj(13);
        object->trans.x_position += (f32) TRIBAL_SPACING;
        object->frame = 2.0f;
        frontDrawObj(13);
        object->trans.x_position += (f32) TRIBAL_SPACING;
        object->frame = 0.0f;
        frontDrawObj(13);
        fontUseFont(2);
        fontColour(255, 255, 255, 255, 255);
        fontBackground(0, 0, 0, 0);
        sprintf(buffer, "%d", game->tribalsRescued);
#ifdef VERSION_jpn
        y = 115.0f - iconY;
        fontPrintXY(&frontgfx, x + 10, y, buffer, 4);
#else
        y = 117.0f - iconY;
        fontPrintXY(&frontgfx, x, y, buffer, 0);
#endif
        x += TRIBAL_SPACING;
        sprintf(buffer, "%d", game->tribalsKilled);
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, x + 10, y, buffer, 4);
#else
        fontPrintXY(&frontgfx, x, y, buffer, 0);
#endif
        x += TRIBAL_SPACING;
        sprintf(buffer, "%d", game->tribalsLeft);
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, x + 10, y, buffer, 4);
#else
        fontPrintXY(&frontgfx, x, y, buffer, 0);
#endif
        objtrans = 255;
        camSetScissor(&frontgfx);
    }
    camCopyOrthoMatrix(mtx);
    matrixTranslate(-141.0f, 107.0f, 0.0f, mtx);
    mathMtxF2L(mtx, frontmtx);
    gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_EDGE_TEXTURE], 0, 0);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gPanelVertices), 20, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gPanelLeftTriangles), 6, TRIN_ENABLE_TEXTURE);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_BAR_TEXTURE], 0, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gPanelRightTriangles), 10, TRIN_ENABLE_TEXTURE);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_CORNER_TEXTURE], 0, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gPanelCornerTriangles), 4, TRIN_ENABLE_TEXTURE);
    texDPTextureX(&frontgfx, NULL, 0, 0);
    gDPPipeSync(frontgfx++);
    gDPSetEnvColor(frontgfx++, 0, 40, 50, 96);
    gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
    gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gInstNoiseMode), 2);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gPanelFillTriangles), 3, TRIN_DISABLE_TEXTURE);
    instDrawWeaponBar(updateRate);
    camStandardOrtho(&frontgfx, &frontmtx);
    gDPPipeSync(frontgfx++);
    gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    sprSetTextureFilter(1);
    frontDrawObj(4);
    frontDrawObj(5);
    frontDrawObj(6);
}

/* Selected weapon with its ammo. */
void instDrawSelectedWeapon(s32 updateRate) {
    static s32 gInstWeaponItem = -5;
    s32 numPlayers;
    Object **players;
    s32 red;
    s32 green;
    s32 opacity;
    s32 ammo;
    s32 item;
    FrontEndObject *icon;
    s32 i;
    MultiCharacter *character;
    ControlPlayer *player;

    players = objGetPlayerlist(&numPlayers);
    player = (ControlPlayer *) players[0]->racer;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    item = character->unk70 + FRONT_ITEM_WEAPONS;
    if (gInstWeaponItem != character->unk70) {
        gInstWeaponItem = character->unk70;
        if (gInstWeaponItem != -5) {
            freeFrontEndItem(item);
        }
    }
    currentobjects[1].trans.flags = item;
    instDrawBarsAndWeaponPanel(player, updateRate);
    if (frontendptrs[item] == 0) {
        loadFrontEndItem(item);
    }
    sprSetTextureFilter(0);
    frontDrawObj(1);
    if (character->unk70 == 0) {
        ammo = player->unk542;
        opacity = 255;
    } else if (character->unk70 == 3 || character->unk70 == 6 || character->unk70 == 4) {
        i = controlGetMaxCharge(character, character->unk70);
        ammo = player->unk53E;
        if (character->unk70 == 3) {
            i -= 32;
            ammo -= 32;
        }
        ammo = 252 - (ammo * 252) / i;
        opacity = 255;
    } else {
        ammo = 0;
        opacity = 85;
    }
    icon = &currentobjects[7];
    i = 6;
    while (i--) {
        if (ammo >= 42) {
            red = 255;
            green = 0;
            ammo -= 42;
        } else {
            red = ammo * 6;
            green = 255 - red;
            ammo = 0;
        }
        gAmmoRectangles[6 - i].colour = (red << 24) | (green << 16) | opacity;
    }
    frontDrawRectangles(&frontgfx, 7, gAmmoRectangles, 0);
    if (currentobjects[4].trans.y_position < 46.0f) {
        icon->frame -= icon->frame * 0.125f;
    } else {
        icon->frame += (1.0f - icon->frame) * 0.125f;
    }
    frontDrawObj(7);
    sprSetTextureFilter(1);
    frontPrintNum(character->unk14[character->unk70], currentobjects[9].trans.x_position,
                  currentobjects[9].trans.y_position, 8, 3, 0xFFFF00A0, 0xFFFF0040);
    frontPrintNum(character->unk34[character->unk70], currentobjects[10].trans.x_position,
                  currentobjects[10].trans.y_position, 9, 3, 0xFFFFFFA0, 0xFFFFFF40);
}

void frontCleanupInstruments(void) {
    freeFrontEndList(gInstLoadList);
    instFreeWeaponGraphics();
    instFreeHealthMeter();
}

FrontRectangle gRegionStatsRectangle[1] = {
    { 0, 0, 320, 240, 0x000000A0 },
};
s32 gRegionStatsTimer = 0;
s32 gRegionStatsBlink = 0;

/* Region results, one line after another. */
s32 frontDrawRegionStats(s32 updateRate) {
    s32 lastTimer;
    char buffer[80];
    s32 x;
    s32 y;
    Game *game;
    s32 item;
    f32 time;
    s32 hours;
    s32 minutes;
    s32 seconds;
#ifdef VERSION_jpn
    s32 hundredths; // Not used. frontGetHourTime works out its own values.
    char hourText[4];
    char minuteText[4];
    char secondText[4];
    char hundredthText[4];
#endif

    game = mainGetGame();
    lastTimer = gRegionStatsTimer;
    if (gRegionStatsTimer < 300) {
        gRegionStatsTimer += updateRate;
    }
    if (lastTimer == 0 || (lastTimer < 30 && gRegionStatsTimer >= 30) ||
        (lastTimer < 60 && gRegionStatsTimer >= 60 && gMostKillsWeapon != -1) ||
        (lastTimer < 90 && gRegionStatsTimer >= 90 && gBestAccuracyWeapon != -1) ||
        (lastTimer < 120 && gRegionStatsTimer >= 120 && gMostShotsWeapon != -1) ||
        (lastTimer < 150 && gRegionStatsTimer >= 150)) {
        amSndPlay(400, NULL);
    }
    frontDrawRectangles(&frontgfx, 1, gRegionStatsRectangle, 0);
#ifndef VERSION_jpn
    fontUseFont(2);
#endif
    fontBackground(0, 0, 0, 0);
    fontColour(255, 255, 0, 255, 255);
    fontPrintXY(&frontgfx, 160, 33, front_text[FRONT_TEXT(509)], 12);
    camStandardOrtho(&frontgfx, &frontmtx);
    sprSetTextureFilter(0);
    gRegionStatsBlink -= updateRate;
    if (gRegionStatsBlink < 0) {
        gRegionStatsBlink += 90;
    }
    if (gRegionStatsTimer >= 30) {
        fontPrintXY(&frontgfx, 25, 50, front_text[FRONT_TEXT(387)], 0);
        fontColour(255, 255, 255, 255, 255);
#ifdef VERSION_jpn
        sprintf(buffer, "%d", game->tribalsRescued);
        fontPrintXY(&frontgfx, 73, 67, buffer, 4);
        sprintf(buffer, "%d", game->tribalsKilled);
        fontPrintXY(&frontgfx, 73, 87, buffer, 4);
        sprintf(buffer, "%d", game->tribalsLeft);
        fontPrintXY(&frontgfx, 73, 107, buffer, 4);
        fontPrintXY(&frontgfx, 82, 67, front_text[505], 0);
        fontPrintXY(&frontgfx, 82, 87, front_text[506], 0);
        fontPrintXY(&frontgfx, 82, 107, front_text[507], 0);
#else
#ifdef VERSION_pal
        if (frontGetLanguage() == 0) {
            fontPrintXY(&frontgfx, 85, 70, front_text[FRONT_TEXT(505)], 0);
            fontPrintXY(&frontgfx, 85, 90, front_text[FRONT_TEXT(506)], 0);
            fontPrintXY(&frontgfx, 85, 110, front_text[FRONT_TEXT(507)], 0);
        }
#else
        fontPrintXY(&frontgfx, 85, 70, front_text[FRONT_TEXT(505)], 0);
        fontPrintXY(&frontgfx, 85, 90, front_text[FRONT_TEXT(506)], 0);
        fontPrintXY(&frontgfx, 85, 110, front_text[FRONT_TEXT(507)], 0);
#endif
        sprintf(buffer, "%d", game->tribalsRescued);
        fontPrintXY(&frontgfx, 78, 70, buffer, 1);
        sprintf(buffer, "%d", game->tribalsKilled);
        fontPrintXY(&frontgfx, 78, 90, buffer, 1);
        sprintf(buffer, "%d", game->tribalsLeft);
        fontPrintXY(&frontgfx, 78, 110, buffer, 1);
        if (gNewTribalRecord && gRegionStatsBlink > 30) {
            fontColour(255, 255, 0, 255, 255);
            fontPrintXY(&frontgfx, 78, 80, front_text[FRONT_TEXT(508)], 0);
        }
#endif
        item = 13;
        x = 45;
        y = 72;
        instScreenToSpriteCoord(&x, &y);
        currentobjects[item].trans.x_position = x;
        currentobjects[item].trans.y_position = y;
        currentobjects[item].frame = 1.0f;
        frontDrawObj(item);
        currentobjects[item].trans.y_position -= 20.0f;
        currentobjects[item].frame = 2.0f;
        frontDrawObj(item);
        currentobjects[item].trans.y_position -= 20.0f;
        currentobjects[item].frame = 0.0f;
        frontDrawObj(item);
    }
    if (gRegionStatsTimer >= 60 && gMostKillsWeapon != -1) {
        frontDrawRegionWeaponStat(0, gMostKillsWeapon, 140, 50);
    }
    if (gRegionStatsTimer >= 90 && gBestAccuracyWeapon != -1) {
        frontDrawRegionWeaponStat(1, gBestAccuracyWeapon, 140, 110);
    }
    if (gRegionStatsTimer >= 120 && gMostShotsWeapon != -1) {
        frontDrawRegionWeaponStat(2, gMostShotsWeapon, 140, 170);
    }
    if (gRegionStatsTimer >= 150) {
        fontColour(255, 255, 0, 255, 255);
        fontPrintXY(&frontgfx, 25, 130, front_text[FRONT_TEXT(510)], 0);
        fontColour(255, 255, 255, 255, 255);
        time = (f32) game->unk514 / INST_TICKS_PER_SECOND;
        hours = (s32) time / 3600;
        time -= hours * 3600.0f;
        minutes = (s32) time / 60;
        time -= minutes * 60.0f;
        seconds = time;
#ifdef VERSION_jpn
        hundredths = (time - seconds) * 100.0f;
        frontGetHourTime(game->unk514, hourText, minuteText, secondText, hundredthText);
        frontPrintFixedWidthTime(38, 150, hourText, minuteText, secondText, ':');
#else
        sprintf(buffer, "%02d:%02d:%02d.%02d", hours, minutes, seconds, (s32) ((time - seconds) * 100.0f));
        fontPrintXY(&frontgfx, 25, 150, buffer, 0);
#endif
        if (gNewTimeRecord && gRegionStatsBlink > 30) {
            fontColour(255, 255, 0, 255, 255);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, 25, 170, front_text[FRONT_TEXT(508)], 0);
#else
            fontPrintXY(&frontgfx, 25, 140, front_text[FRONT_TEXT(508)], 0);
#endif
        }
    }
    sprSetTextureFilter(1);
    return TRUE;
}

/* One weapon of the region results: 0 = most kills, 1 = best accuracy, 2 = most shots. */
void frontDrawRegionWeaponStat(s32 type, s32 weapon, s32 x, s32 y) {
    f32 oldX;
    f32 oldY;
    f32 accuracy;
    s32 screenX;
    s32 screenY;
    char buffer[80];
    s32 item;
    Game *game;

    game = mainGetGame();
    fontColour(255, 255, 0, 255, 255);
    fontPrintXY(&frontgfx, x, y, front_text[FRONT_TEXT(459 + type)], 0);
    fontColour(255, 255, 255, 255, 255);
    switch (type) {
        case 0:
#ifndef VERSION_jpn
            fontPrintXY(&frontgfx, x + 40, y + 30, front_text[FRONT_TEXT(334)], 0);
#endif
            sprintf(buffer, "%d", game->weaponKills[weapon]);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, x + 98, y + 30, buffer, 4);
#else
            fontPrintXY(&frontgfx, x + STATS_VALUE_X, y + 30, buffer, 1);
#endif
            break;
        case 1:
#ifndef VERSION_jpn
            fontPrintXY(&frontgfx, x + 40, y + 30, front_text[178], 0);
#endif
            if (game->weaponShots[weapon] == 0) {
                accuracy = 0.0f;
            } else {
                accuracy = (f32) game->weaponHits[weapon] / (f32) game->weaponShots[weapon] * 100.0f;
            }
            sprintf(buffer, "%.2f%%", &accuracy);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, x + 98, y + 30, buffer, 4);
#else
            fontPrintXY(&frontgfx, x + STATS_VALUE_X, y + 30, buffer, 1);
#endif
            break;
        case 2:
#ifndef VERSION_jpn
            fontPrintXY(&frontgfx, x + 40, y + 30, front_text[FRONT_TEXT(462)], 0);
#endif
            sprintf(buffer, "%d", game->weaponShots[weapon]);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, x + 98, y + 30, buffer, 4);
#else
            fontPrintXY(&frontgfx, x + STATS_VALUE_X, y + 30, buffer, 1);
#endif
            break;
    }
    fontPrintXY(&frontgfx, x + 40, y + 13, front_text[57 + weapon], 0);
    if (frontendptrs[FRONT_ITEM_WEAPONS + weapon] == 0) {
        loadFrontEndItem(weapon + FRONT_ITEM_WEAPONS);
    }
    item = 0;
    currentobjects[item].trans.scale = 1.0f;
    objtrans = 255;
    oldX = currentobjects[item].trans.x_position;
    oldY = currentobjects[item].trans.y_position;
    screenX = x + 18;
    screenY = y + 24;
    instScreenToSpriteCoord(&screenX, &screenY);
    currentobjects[item].trans.x_position = screenX;
    currentobjects[item].trans.y_position = screenY;
    currentobjects[item].trans.flags = weapon + FRONT_ITEM_WEAPONS;
    frontDrawObj(item);
    currentobjects[item].trans.x_position = oldX;
    currentobjects[item].trans.y_position = oldY;
    objtrans = 255;
    sprSetTextureFilter(0);
}

void frontShowRegionStats(void) {
    s32 total;
    s32 mostKills;
    u32 mostShots;
    s32 changed;
    f32 accuracy;
    f32 bestAccuracy;
    s32 tribals;
    s32 rescued;
    s32 i;
    Game *game;
    LevelHeader *level;
    RegionStats *stats;

    game = mainGetGame();
    level = levelGetLevel();
    gRegionStatsShown = TRUE;
    mostKills = 0;
    mostShots = 0;
    bestAccuracy = 0.0f;
    gMostKillsWeapon = -1;
    gBestAccuracyWeapon = -1;
    gMostShotsWeapon = -1;
    total = 0;
    for (i = 0; i < WEAPON_COUNT; i++) {
        if (game->weaponShots[i] > mostShots) {
            mostShots = game->weaponShots[i];
            gMostShotsWeapon = i;
        }
        if (game->weaponHits[i] != 0) {
            accuracy = (f32) game->weaponHits[i] / (f32) game->weaponShots[i];
            if (accuracy > bestAccuracy) {
                bestAccuracy = accuracy;
                gBestAccuracyWeapon = i;
            }
        }
        if (game->weaponKills[i] > mostKills) {
            mostKills = game->weaponKills[i];
            gMostKillsWeapon = i;
        }
        total += game->weaponKills[i];
    }
    changed = FALSE;
    stats = (RegionStats *) &game->unk334[level->objectFlag];
    if (stats->kills < total) {
        stats->kills = total;
        changed = TRUE;
    }
    gNewTribalRecord = FALSE;
    gNewTimeRecord = FALSE;
    if (stats->tribalsRescued < game->tribalsRescued) {
        stats->tribalsRescued = game->tribalsRescued;
        stats->tribalsKilled = game->tribalsKilled;
        stats->time = game->unk514;
        gNewTribalRecord = TRUE;
        changed = TRUE;
        tribals = 0;
        rescued = 0;
        for (i = 0; i < REGION_COUNT; i++) {
            tribals += tribaltable[i];
            rescued += game->unk334[i].unk0;
        }
        if (tribals == rescued && !mainGetGameFlag(88)) {
            mainSetGameFlag(88, 1);
        }
    } else if (game->unk514 < stats->time && game->tribalsRescued >= stats->tribalsRescued) {
        stats->time = game->unk514;
        gNewTimeRecord = TRUE;
        changed = TRUE;
    }
    if (changed) {
        amTunePlay(42);
#ifndef VERSION_jpn
        mainSaveGame(game->saveFileNum);
#endif
    } else {
        amTunePlay(42);
    }
}

void frontDisplayRegion(Gfx **gfx, s32 region, s32 world, s32 continues, s32 opacity) {
    char buffer[32];
    char *text;
    s32 width;
    s32 textWidth;

    text = front_text[FRONT_TEXT(407 + region)];
    width = fontStringWidth(text, 2, 1) + 40;
    sprintf(buffer, "%d %s\n", continues, front_text[FRONT_TEXT(458)]);
    textWidth = fontStringWidth(buffer, 2, 1) + 40;
    if (width < textWidth) {
        width = textWidth;
    }
    fxDrawWindow(gfx, 0, 160 - (width >> 1), 51, width, 46, (opacity * 164) >> 8);
    fontUseFont(2);
    fontBackground(0, 0, 0, 0);
    fontColour(0, 192, 192, 255, opacity);
#ifdef VERSION_jpn
    fontPrintXY(gfx, 159, 61, frontGetWorldName(world), 12);
    fontColour(255, 255, 0, 255, opacity);
    fontPrintXY(gfx, 159, 74, text, 12);
#else
    fontPrintXY(gfx, 159, 61, text, 12);
    fontPrintXY(gfx, 159, 74, frontGetWorldName(world), 12);
#endif
    fontColour(192, 192, 192, 255, opacity);
    fontPrintXY(gfx, 159, 87, buffer, 12);
}

/* Row of thin rectangles that shows value out of max. */
void instDrawSegmentedGauge(s32 value, s32 max, s32 x1, s32 y1, s32 x2, s32 y2, s32 opacity) {
    s32 count;
    s32 x;
    s32 left;
    s32 end;
    s32 width;
    s32 alpha;
    FrontRectangle *rect;
    unkResetColourCycle cycle;
    FrontRectangle rectangles[64];
    s32 pad[2];

    count = 0;
    if (max != 0) {
        instSpriteToScreenCoord(&x1, &y1);
        instSpriteToScreenCoord(&x2, &y2);
        rect = rectangles;
        end = (((x2 - x1) * ((value << 16) / max)) >> 16) + x1;
        for (x = x1 + 4, width = x2 - x1; x < x2; x += 4) {
            left = x - 2;
            if (x < end) {
                alpha = 255;
            } else {
                alpha = 48;
            }
            alpha = (alpha * opacity) >> 8;
            initColourCycle(&cycle, 59);
            updateColourCycle(&cycle, (objTvTimes(60) * (left - x1)) / width);
            rect->x1 = left;
            rect->y1 = y1;
            rect->x2 = x;
            rect->y2 = y2;
            rect->colour = (cycle.unk8 << 24) | (cycle.unk9 << 16) | (cycle.unkA << 8) | alpha;
            rect++;
            count++;
        }
        frontDrawRectangles(&frontgfx, count, rectangles, 0);
    }
}
