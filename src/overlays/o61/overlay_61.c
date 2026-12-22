// RunLink resolves these imports on load. Keep the original header prototypes.
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define currentobjects rl_currentobjects
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define instInitHealthMeter rl_instInitHealthMeter
#define initColourCycle rl_initColourCycle
#define instInitMsgQueues rl_instInitMsgQueues
#define texLoadTexture rl_texLoadTexture
#define freeFrontEndList rl_freeFrontEndList
#define instFreeHealthMeter rl_instFreeHealthMeter
#define texFreeTexture rl_texFreeTexture
#define viGetVideoMode rl_viGetVideoMode
#define viGetCurrentSize rl_viGetCurrentSize
#define camGetMode rl_camGetMode
#define camGetNo rl_camGetNo
#define camSetMode rl_camSetMode
#define camSetNo rl_camSetNo
#define frontgfx rl_frontgfx
#define camSetScissor rl_camSetScissor
#define frontmtx rl_frontmtx
#define camStandardOrtho rl_camStandardOrtho
#define fontBackground rl_fontBackground
#define multiFinished rl_multiFinished
#define multiGameType rl_multiGameType
#define multiGameTime rl_multiGameTime
#define multiPlayer rl_multiPlayer
#define multiGameTarget rl_multiGameTarget
#define mainPauseDisable rl_mainPauseDisable
#define instMsgQueueTick rl_instMsgQueueTick
#define mainGetGameCharacter rl_mainGetGameCharacter
#define numberOfPlayers rl_numberOfPlayers
#define frontGet2PlayerSplit rl_frontGet2PlayerSplit
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define texDPInit rl_texDPInit
#define instGetPos rl_instGetPos
#define frontDrawObj rl_frontDrawObj
#define frontPrintNum rl_frontPrintNum
#define instDrawHealth rl_instDrawHealth
#define gameoverFade rl_gameoverFade
#define frontFlashScreen rl_frontFlashScreen
#define frontPlayerScreenLimits rl_frontPlayerScreenLimits
#define fontPrintXY rl_fontPrintXY
#define rcpTileWriteX rl_rcpTileWriteX
#define amSndStop rl_amSndStop
#define amSndPlay rl_amSndPlay
#define mainSetPauseMode rl_mainSetPauseMode
#define frontJoyPressed rl_frontJoyPressed
#define mainChangeCameras rl_mainChangeCameras
#define mainFrontInit rl_mainFrontInit
#define frontPlayerTarget rl_frontPlayerTarget
#define orderedPlayers rl_orderedPlayers
#define instGetBarY rl_instGetBarY
#define instGetBarWidth rl_instGetBarWidth
#define msgQueues rl_msgQueues
#define camCopyOrthoMatrix rl_camCopyOrthoMatrix
#define numberOfCameras rl_numberOfCameras
#define front_text rl_front_text
#define sprintf rl_sprintf
#define frontvtx rl_frontvtx
#define texDPTextureX rl_texDPTextureX
#define frontendptrs rl_frontendptrs
#define camDo2DSprite rl_camDo2DSprite
#define instSpriteToScreenCoord rl_instSpriteToScreenCoord
#define fontWindowUseFont rl_fontWindowUseFont
#define fontWindowFlushStrings rl_fontWindowFlushStrings
#define fontWindowSize rl_fontWindowSize
#define fontWindowColour rl_fontWindowColour
#define fontWindowFontBackground rl_fontWindowFontBackground
#define fontStringWidth rl_fontStringWidth
#define fontWindowFontColour rl_fontWindowFontColour
#define fontWindowAddStringXY rl_fontWindowAddStringXY
#define fontWindowDraw rl_fontWindowDraw
#define camGetListPtr rl_camGetListPtr
#define sqrtf rl_sqrtf
#define radarMode rl_radarMode
#define Arctanf rl_Arctanf
#define matrixTranslate rl_matrixTranslate
#define mathMtxF2L rl_mathMtxF2L
#define frontDrawRectangle rl_frontDrawRectangle
#define matrixRoll rl_matrixRoll
#define mainGetPauseMode rl_mainGetPauseMode
#define currentGameTime rl_currentGameTime
#define resetColourCycle rl_resetColourCycle
#define updateColourCycle rl_updateColourCycle
#define frontpol rl_frontpol
#define amTuneSetFade rl_amTuneSetFade

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "charControl.h"
#include "font.h"
#include "gameVi.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "objects.h"
#include "textures.h"
#include "overlays/overlay61.h"

#define PLAYER_COUNT 4

#define GAME_TYPE_MASK 0x30
#define GAME_TYPE_TIME 0x10
#define GAME_TYPE_KILLS 0x20
#define GAME_TYPE_LIVES 0x30

#ifdef VERSION_pal
#define MULTI_FPS 50
#else
#define MULTI_FPS 60
#endif
#define GAME_TIME_LIMIT (6000 * MULTI_FPS - 1)

#if defined(VERSION_pal) || defined(VERSION_jpn)
#define FIRST_PLACE_TEXTURE 619
#else
#define FIRST_PLACE_TEXTURE 618
#endif

#ifdef VERSION_jpn
#define MESSAGE_Y (-1)
#define RANK_TEXT_SHIFT 5
#else
#define MESSAGE_Y 1
#define RANK_TEXT_SHIFT 0
#endif

#define MESSAGE_KILLS 159 // front_text entry that is followed by the kills

#define FRONT_ITEM_WEAPON 0
#define FRONT_ITEM_BAR_END 4
#define FRONT_ITEM_CLOCK_DIAL 47
#define FRONT_ITEM_CLOCK_SHINE 48
#define FRONT_ITEM_CLOCK_FACE 49
#define FRONT_ITEM_RADAR_SWEEP 50
#define FRONT_ITEM_RADAR 51

#define DIAL_STEPS 16
#define DIAL_STEP_ANGLE (0x10000 / DIAL_STEPS)
#define DIAL_RADIUS 17.0f
#define DIAL_SHADOW_RADIUS 15.0f

#define RADAR_RANGE 15.0f
#define RADAR_SCALE 100.0f
#define RADAR_HEIGHT_RANGE 30.0f

#define TEXT_WINDOW 1

typedef enum MultiFinished {
    MULTI_PLAYING,
    MULTI_FADING,
    MULTI_WAITING,
    MULTI_LEAVING
} MultiFinished;

/* Size: 0x20 bytes. Same layout as FrontEndObject in menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Same layout as MsgQueue in menu.h, with the text and its scroll position named. Size: 0x50 bytes */
typedef struct InstMsgQueue {
    /* 0x00 */ s16 timer;
    /* 0x02 */ s16 msg;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 writeIndex;
    /* 0x06 */ u8 readIndex;
    /* 0x07 */ u8 locked;
    /* 0x08 */ s16 msgs[5];
    /* 0x12 */ char text[0x4E - 0x12];
    /* 0x4E */ s16 scroll;
} InstMsgQueue;

/* Size: 0x0C bytes. Texture list for rcpTileWriteX, which stops at a NULL texture. */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

/* Triangles read by DMA. The lists here start on an 8-byte boundary. */
typedef union TriangleDma {
    Triangle triangle;
    long long int force_structure_alignment;
} TriangleDma;

/* Size: 4 bytes. One player as seen on the radar of another. */
typedef struct RadarBlip {
    /* 0x00 */ s8 x;
    /* 0x01 */ s8 y;
    /* 0x02 */ u8 opacity;
    /* 0x03 */ u8 height; // 0 = below, 1 = level, 2 = above
} RadarBlip;

extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern Triangle *frontpol;
extern s32 frontJoyPressed[4];
extern s32 frontendptrs[180];
extern FrontEndObject currentobjects[54];
extern char **front_text;
extern s32 currentGameTime;
extern u8 radarMode;
extern s32 multiGameTime;
extern u16 multiGameTarget;
extern u8 multiFinished;

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void frontDrawObj(s32 index);
void frontPrintNum(s32 num, s32 x, s32 y, s32 font, s32 digits, u32 colour, u32 padColour);
void frontDrawRectangle(Gfx **gfx, s32 x1, s32 y1, s32 x2, s32 y2, u32 colour);
void frontFlashScreen(Gfx **gfx, s32 player, s32 effect);
void frontPlayerScreenLimits(s32 player, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
s32 frontGet2PlayerSplit(void);
void frontPlayerTarget(Object *obj, ControlPlayer *player, s32 updateRate);
void instInitHealthMeter(void);
void instFreeHealthMeter(void);
void instDrawHealth(Object *obj, s32 health, s32 maxHealth, s32 updateRate);
void instGetPos(s32 item, s32 playerIndex, s32 *x, s32 *y);
void instSpriteToScreenCoord(s32 *x, s32 *y);
void instInitMsgQueues(void);
s8 *instGetBarY(void);
s16 *instGetBarWidth(void);
void instMsgQueueTick(ControlPlayer *player, s32 updateRate);
void rcpTileWriteX(Gfx **dList, DrawTexture *element, f32 xPos, f32 yPos, f32 xScale, f32 yScale, u32 colour,
                   s32 flags);
void camCopyOrthoMatrix(Matrix dest);
void camDo2DSprite(Gfx **gfx, Mtx **mtx, Vertex **vtx, ObjectSegment1 *segment, Sprite *sprite, s32 flags, u8 opacity);
Camera *camGetListPtr(void);
s32 camSetMode(s32 mode);
void matrixTranslate(f32 x, f32 y, f32 z, Matrix m);
void matrixRoll(s16 angle, Matrix mtx);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void mainPauseDisable(s32 arg0);
void mainSetPauseMode(s32 mode);
void mainChangeCameras(s32 arg0);
void amTuneSetFade(f32 fade, u8 volume);

// The overlay also reaches its own exported functions through RunLink.
void rl_sortByKills(void);
void rl_sortPlayers(s32 order);
void rl_frontEndDeathMatch(s32 numPlayers, Object **players);

void frontDrawMessageBar(ControlPlayer *player, s32 updateRate);
void frontUpdateRadar(Object **players, s32 updateRate);
void frontDrawRadar(Object *obj, Object **players, s32 updateRate);
s32 frontMatchClockTick(s32 numPlayers, s32 limit, s32 updateRate);

// The first vertex slot is carried in the length field, as in textures.c and models.c.
#define gSPVertexSlotJFG(pkt, v, n, v0) \
    gDma1p(pkt, G_VTX, v, ((((n) << 3) + ((n) << 1)) + 8) | ((v0) << 9), ((n) << 3) | (((u32) (v)) & 6))

#define TRI(v0, v1, v2, s0, t0, s1, t1, s2, t2) \
    { { { { BACKFACE_DRAW, v0, v1, v2 } }, { s0, t0 }, { s1, t1 }, { s2, t2 } } }

#define CC_NOISE_PRIM_ENV NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT
#define CC_TEXEL0_ENV TEXEL0, 0, ENVIRONMENT, 0, TEXEL0, 0, ENVIRONMENT, 0
#define CC_NOISE_PRIM_COMBINED NOISE, 0, PRIMITIVE, COMBINED, 0, 0, 0, COMBINED

// Border and centre of a stretched panel, and a small square. Unused in this overlay.
TriangleDma D_overlay_61_00002FA0[18] = {
    TRI(0, 1, 4, 96, 96, 0, 96, 96, 0),
    TRI(1, 5, 4, 0, 96, 0, 0, 96, 0),
    TRI(2, 3, 6, 0, 96, 96, 96, 0, 0),
    TRI(3, 7, 6, 96, 96, 96, 0, 0, 0),
    TRI(8, 9, 12, 96, 0, 0, 0, 96, 96),
    TRI(9, 13, 12, 0, 0, 0, 96, 96, 96),
    TRI(10, 11, 14, 0, 0, 96, 0, 0, 96),
    TRI(11, 15, 14, 96, 0, 96, 96, 0, 96),
    TRI(1, 2, 5, 0, 96, 96, 96, 0, 0),
    TRI(2, 6, 5, 96, 96, 96, 0, 0, 0),
    TRI(4, 5, 8, 0, 96, 0, 0, 96, 96),
    TRI(5, 9, 8, 0, 0, 0, 0, 96, 96),
    TRI(6, 7, 10, 96, 0, 96, 96, 96, 0),
    TRI(7, 11, 10, 96, 96, 0, 96, 96, 0),
    TRI(9, 10, 13, 0, 0, 96, 0, 0, 96),
    TRI(10, 14, 13, 96, 0, 96, 96, 0, 96),
    TRI(5, 6, 9, 0, 0, 0, 0, 0, 0),
    TRI(6, 10, 9, 0, 0, 0, 0, 0, 0),
};
Vertex D_overlay_61_000030C0[16] = {
    { -60, -10, 0, 255, 255, 255, 255 },
    { -57, -10, 0, 255, 255, 255, 255 },
    { 27, -10, 0, 255, 255, 255, 255 },
    { 30, -10, 0, 255, 255, 255, 255 },
    { -60, -7, 0, 255, 255, 255, 255 },
    { -57, -7, 0, 255, 255, 255, 255 },
    { 27, -7, 0, 255, 255, 255, 255 },
    { 30, -7, 0, 255, 255, 255, 255 },
    { -60, 7, 0, 255, 255, 255, 255 },
    { -57, 7, 0, 255, 255, 255, 255 },
    { 27, 7, 0, 255, 255, 255, 255 },
    { 30, 7, 0, 255, 255, 255, 255 },
    { -60, 10, 0, 255, 255, 255, 255 },
    { -57, 10, 0, 255, 255, 255, 255 },
    { 27, 10, 0, 255, 255, 255, 255 },
    { 30, 10, 0, 255, 255, 255, 255 },
};
Vertex D_overlay_61_00003160[4] = {
    { -1, 1, 0, 255, 255, 255, 255 },
    { 1, 1, 0, 255, 255, 255, 255 },
    { -1, -1, 0, 255, 255, 255, 255 },
    { 1, -1, 0, 255, 255, 255, 255 },
};
TriangleDma gMsgBarTriangles[2] = {
    TRI(0, 1, 2, 0, 0, 0, 0, 0, 0),
    TRI(1, 3, 2, 0, 0, 0, 0, 0, 0),
};
Vertex gClockVertices[4] = {
    { -16, 16, 0, 255, 255, 255, 255 },
    { 16, 16, 0, 255, 255, 255, 255 },
    { -16, -16, 0, 255, 255, 255, 255 },
    { 16, -16, 0, 255, 255, 255, 255 },
};
TriangleDma gClockTriangles[2] = {
    TRI(0, 1, 2, 0, 992, 992, 992, 0, 0),
    TRI(1, 3, 2, 992, 992, 992, 0, 0, 0),
};
TriangleDma gDialTriangles[DIAL_STEPS] = {
    TRI(0, 1, 2, 0, 0, 0, 0, 0, 0),
    TRI(0, 2, 3, 0, 0, 0, 0, 0, 0),
    TRI(0, 3, 4, 0, 0, 0, 0, 0, 0),
    TRI(0, 4, 5, 0, 0, 0, 0, 0, 0),
    TRI(0, 5, 6, 0, 0, 0, 0, 0, 0),
    TRI(0, 6, 7, 0, 0, 0, 0, 0, 0),
    TRI(0, 7, 8, 0, 0, 0, 0, 0, 0),
    TRI(0, 8, 9, 0, 0, 0, 0, 0, 0),
    TRI(0, 9, 10, 0, 0, 0, 0, 0, 0),
    TRI(0, 10, 11, 0, 0, 0, 0, 0, 0),
    TRI(0, 11, 12, 0, 0, 0, 0, 0, 0),
    TRI(0, 12, 13, 0, 0, 0, 0, 0, 0),
    TRI(0, 13, 14, 0, 0, 0, 0, 0, 0),
    TRI(0, 14, 15, 0, 0, 0, 0, 0, 0),
    TRI(0, 15, 16, 0, 0, 0, 0, 0, 0),
    TRI(0, 16, 1, 0, 0, 0, 0, 0, 0),
};
TriangleDma gRadarTriangles[8] = {
    TRI(0, 1, 3, 0, 480, 0, 0, 480, 480),
    TRI(1, 4, 3, 0, 0, 480, 0, 480, 0),
    TRI(1, 2, 4, 0, 0, 0, 480, 480, 0),
    TRI(2, 5, 4, 0, 480, 480, 480, 480, 0),
    TRI(3, 4, 6, 480, 480, 480, 0, 0, 480),
    TRI(4, 7, 6, 480, 0, 0, 0, 0, 480),
    TRI(4, 5, 7, 480, 0, 480, 480, 0, 0),
    TRI(5, 8, 7, 480, 480, 0, 480, 0, 0),
};
Vertex gRadarVertices[9] = {
    { -15, 15, 0, 255, 255, 255, 255 },
    { -15, 0, 0, 255, 255, 255, 255 },
    { -15, -15, 0, 255, 255, 255, 255 },
    { 0, 15, 0, 255, 255, 255, 255 },
    { 0, 0, 0, 255, 255, 255, 255 },
    { 0, -15, 0, 255, 255, 255, 255 },
    { 15, 15, 0, 255, 255, 255, 255 },
    { 15, 0, 0, 255, 255, 255, 255 },
    { 15, -15, 0, 255, 255, 255, 255 },
};
TriangleDma gSweepTriangles[2] = {
    TRI(0, 1, 2, 160, 0, 160, 480, 480, 480),
    TRI(0, 2, 3, 160, 0, 480, 480, 480, 0),
};
Vertex gSweepVertices[4] = {
    { -10, 0, 0, 255, 255, 255, 255 },
    { -10, 15, 0, 255, 255, 255, 255 },
    { 0, 15, 0, 255, 255, 255, 255 },
    { 0, 0, 0, 255, 255, 255, 255 },
};
s16 gSweepAngle = 0;
s32 gSweepLastAngle = 0;
Gfx gMsgBarDrawMode[2] = {
    gsDPSetCombineMode(CC_NOISE_PRIM_ENV, CC_NOISE_PRIM_ENV),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2),
};
Gfx gRadarDrawMode[2] = {
    gsDPSetCombineMode(CC_TEXEL0_ENV, CC_NOISE_PRIM_COMBINED),
    gsDPSetOtherMode(DKR_OMH_2CYC_POINT, DKR_OML_COMMON | G_RM_NOOP | G_RM_XLU_SURF2),
};
Gfx gSweepDrawMode[2] = {
    gsDPSetCombineMode(G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT, DKR_OML_COMMON | G_RM_CLD_SURF | G_RM_CLD_SURF2),
};
s16 gMultiItems[] = {
    0,  1,  2,  3,  4,  7,  5,  6,  9,  8,  26, 27, 28, 29, 46, 10, 11, 12, 13, 14,
    15, 16, 17, 51, 50, 18, 19, 20, 21, 22, 23, 24, 25, 47, 48, 49, 4,  73, -1,
};
s16 gMultiObjects[] = { 0, 4, 5, 6, 7, 8, 10, -1 };
// Screen positions for each player. Unused in this overlay.
s16 D_overlay_61_000034B0[2][3][4][2] = {
    {
        { { 16, 16 }, { 16, 128 }, { 0, 0 }, { 0, 0 } },
        { { 16, 16 }, { 168, 16 }, { 16, 128 }, { 0, 0 } },
        { { 16, 16 }, { 168, 16 }, { 16, 128 }, { 168, 128 } },
    },
    {
        { { 16, 16 }, { 168, 16 }, { 0, 0 }, { 0, 0 } },
        { { 16, 16 }, { 168, 16 }, { 16, 128 }, { 0, 0 } },
        { { 16, 16 }, { 168, 16 }, { 16, 128 }, { 168, 128 } },
    },
};
s32 D_overlay_61_00003510[6] = { 0, 0, 0, 0, 0, 0 }; // Unused in this overlay, type unknown
DrawTexture gFirstIcon[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gSecondIcon[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gThirdIcon[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture gFourthIcon[2] = { { NULL, 0, -8, -8 }, { NULL, 0, 0, 0 } };
DrawTexture *gRankIcons[PLAYER_COUNT] = { gFirstIcon, gSecondIcon, gThirdIcon, gFourthIcon };
char *gMultiRankText[PLAYER_COUNT] = { "st", "nd", "rd", "th" };
u32 gRankColours[PLAYER_COUNT] = { 0xFFFF00FF, 0xFFFFFFFF, 0xFF8000FF, 0xFF0000FF };
u32 gRadarColours[3] = { 0x0000FF00, 0xFFFFFF00, 0x00FFFF00 }; // For each blip height

Vertex gDialVertices[DIAL_STEPS + 1];
Vertex gDialShadowVertices[DIAL_STEPS + 1];
unkResetColourCycle gClockColours;
unkResetColourCycle gClockWarningColours;
f32 gClockWarning; // Share of the warning colours in the clock face, 0 to 1
RadarBlip gRadarBlips[PLAYER_COUNT][PLAYER_COUNT];
SoundHandle gMultiSound;

void frontInitMultiInstruments(void) {
    s32 angle;
    s32 i;
    s32 j;
    f32 sine;
    f32 cosine;
    Vertex *vertex;
    Vertex *shadow;
    TriangleDma *triangle;

    loadFrontEndList(gMultiItems);
    setupFrontEndList(gMultiObjects);
    currentobjects[FRONT_ITEM_WEAPON].trans.scale *= 0.75f;
    vertex = gDialVertices;
    shadow = gDialShadowVertices;
    angle = 0;
    vertex->x = 0;
    vertex->y = 0;
    vertex->z = 0;
    vertex++;
    shadow->x = 0;
    shadow->y = 0;
    shadow->z = 0;
    shadow->r = 255;
    shadow->g = 255;
    shadow->b = 255;
    shadow->a = 255;
    shadow++;
    triangle = gDialTriangles;
    for (i = 1; i != DIAL_STEPS + 1; i++) {
        sine = Sinf(angle);
        cosine = Cosf(angle);
        vertex->x = DIAL_RADIUS * sine;
        vertex->y = DIAL_RADIUS * cosine;
        vertex->z = 0;
        vertex++;
        shadow->x = DIAL_SHADOW_RADIUS * sine;
        shadow->y = DIAL_SHADOW_RADIUS * cosine;
        shadow->z = 0;
        shadow->r = 255;
        shadow->g = 255;
        shadow->b = 255;
        shadow->a = 255;
        shadow++;
        triangle->triangle.uv0.u = 544;
        triangle->triangle.uv0.v = 544;
        triangle->triangle.uv1.u = (512.0f * sine) + 544.0f;
        triangle->triangle.uv1.v = (512.0f * cosine) + 544.0f;
        triangle->triangle.uv2.u = (Sinf(angle + DIAL_STEP_ANGLE) * 512.0f) + 544.0f;
        triangle->triangle.uv2.v = (Cosf(angle + DIAL_STEP_ANGLE) * 512.0f) + 544.0f;
        triangle++;
        angle += DIAL_STEP_ANGLE;
    }
    for (i = 0; i < PLAYER_COUNT; i++) {
        for (j = 0; j < PLAYER_COUNT; j++) {
            gRadarBlips[i][j].x = 0;
            gRadarBlips[i][j].y = 0;
        }
    }
    instInitHealthMeter();
    initColourCycle(&gClockColours, 41);
    initColourCycle(&gClockWarningColours, 42);
    gClockWarning = 0.0f;
    instInitMsgQueues();
    gFirstIcon[0].texture = texLoadTexture(FIRST_PLACE_TEXTURE);
    gSecondIcon[0].texture = texLoadTexture(FIRST_PLACE_TEXTURE + 1);
    gThirdIcon[0].texture = texLoadTexture(FIRST_PLACE_TEXTURE + 2);
    gFourthIcon[0].texture = texLoadTexture(FIRST_PLACE_TEXTURE + 3);
    gMultiSound = NULL;
}

void frontCleanupMultiInstruments(void) {
    freeFrontEndList(gMultiItems);
    instFreeHealthMeter();
    texFreeTexture(gFirstIcon[0].texture);
    texFreeTexture(gSecondIcon[0].texture);
    texFreeTexture(gThirdIcon[0].texture);
    texFreeTexture(gFourthIcon[0].texture);
}

void frontDeathMatchScores(s32 numPlayers, Object **players, s32 updateRate) {
    s32 i;
    s32 opacity;
    s32 count;
    s32 x;
    s32 y;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 centreX;
    s32 centreY;
    s32 colour;
    s32 camMode;
    s32 videoMode;
    s32 camNo;
    s32 mode;
    s32 playSound;
    MultiPlayer *multi;
    s32 width;
    s32 height;
    ControlPlayer *player;
    Object *obj;
    MultiCharacter *character;
    s32 index;

    playSound = FALSE;
    frontUpdateRadar(players, updateRate);
    videoMode = viGetVideoMode();
    viGetCurrentSize(&width, &height);
    camMode = camGetMode();
    camNo = camGetNo();
    camSetMode(0);
    camSetNo(0);
    camSetScissor(&frontgfx);
    camStandardOrtho(&frontgfx, &frontmtx);
    fontBackground(0, 0, 0, 0);
    if (!multiFinished) {
        switch (multiGameType & GAME_TYPE_MASK) {
            case GAME_TYPE_TIME:
                if (frontMatchClockTick(numPlayers, multiGameTime, updateRate)) {
                    rl_sortByKills();
                    rl_frontEndDeathMatch(numPlayers, players);
                }
                break;
            case GAME_TYPE_LIVES:
                count = 0;
                multi = multiPlayer;
                i = numPlayers;
                while (i--) {
                    if ((s8) multi->unk13 != 0) {
                        count++;
                    }
                    multi++;
                }
                multi = multiPlayer;
                i = numPlayers;
                while (i--) {
                    if ((s8) multi->unk13 == 0) {
                        if (multi->unk15 == 0) {
                            multi->pad14 = count + 1;
                            multi->unk15 = TRUE;
                        }
                    } else {
                        multi->unk90 += updateRate;
                        if ((u32) multi->unk90 > GAME_TIME_LIMIT) {
                            multi->unk90 = GAME_TIME_LIMIT;
                        }
                        multi->pad14 = 1;
                    }
                    multi++;
                }
                if (count < 2) {
                    rl_sortPlayers(4);
                    rl_frontEndDeathMatch(numPlayers, players);
                }
                break;
            default:
                for (i = 0, count = 0; i < numPlayers; i++) {
                    multi = &multiPlayer[i];
                    if (multi->unk10 >= multiGameTarget) {
                        count++;
                    }
                }
                if (count != 0) {
                    for (i = 0; i < numPlayers; i++) { multiPlayer[i].unk15 = TRUE; }
                    rl_sortByKills();
                    rl_frontEndDeathMatch(numPlayers, players);
                }
                break;
        }
    }
    if (multiFinished != MULTI_PLAYING) {
        mainPauseDisable(10);
    }
    for (i = 0; i < numPlayers; i++) {
        obj = players[i];
        if (obj != NULL) {
            player = (ControlPlayer *) obj->racer;
            multi = &multiPlayer[i];
            instMsgQueueTick(player, updateRate);
            frontDrawMessageBar(player, updateRate);
            character = mainGetGameCharacter(player->playerIndex, player->character);
            index = numberOfPlayers;
            if ((videoMode & 1) || (numberOfPlayers == 2 && frontGet2PlayerSplit())) {
                index += 4;
            }
            fontUseFont(FONT_LARGE);
            fontColour(255, 255, 255, 255, 255);
            camStandardOrtho(&frontgfx, &frontmtx);
            texDPInit(&frontgfx);
            // Inferred, as it emits no code. Comparing the game type twice here, once with GAME_TYPE_KILLS, explains a
            // skipped temporary and a constant left out of a saved register. The other type and the branch body are
            // unknown.
            if ((multiGameType & GAME_TYPE_MASK) == GAME_TYPE_TIME ||
                (multiGameType & GAME_TYPE_MASK) == GAME_TYPE_KILLS) {
            }
            currentobjects[FRONT_ITEM_WEAPON].trans.flags = character->unk70 + 10;
            if ((player->unk540_28 & 2) || (player->unk540_28 & 1)) {
                playSound = TRUE;
            }
            instGetPos(1, player->playerIndex, &x, &y);
            currentobjects[FRONT_ITEM_WEAPON].trans.x_position = x;
            currentobjects[FRONT_ITEM_WEAPON].trans.y_position = y;
            frontDrawObj(FRONT_ITEM_WEAPON);
            frontPrintNum(character->unk14[character->unk70], x + 12, y - 9, 9, 3, 0xFFFF00FF, 0xFFFF0080);
#ifdef VERSION_jpn
            instDrawHealth(obj, (obj->unk4C->unk6 * 12) / 0x700, 12, updateRate);
#else
            instDrawHealth(obj, obj->unk4C->unk6 >> 8, 12, updateRate);
#endif
            if ((multiGameType & GAME_TYPE_MASK) == GAME_TYPE_LIVES) {
                instGetPos(0, player->playerIndex, &x, &y);
                frontPrintNum((s8) multiPlayer[i].unk13, x + 5, y + 3, 9, 1, 0xFFFF00FF, 0xFFFF0080);
            }
            frontDrawRadar(obj, players, updateRate);
            if ((multiFinished > 0 && multiFinished < 10) || multi->unk15) {
                gameoverFade[i] += updateRate * 2;
                if (gameoverFade[i] > 255) {
                    gameoverFade[i] = 255;
                }
                colour = 255 - gameoverFade[i];
                colour = (colour << 24) | (colour << 16) | (colour << 8);
                colour |= gRankColours[multi->pad14 - 1];
                frontFlashScreen(&frontgfx, i, colour);
                frontPlayerScreenLimits(i, &x1, &y1, &x2, &y2);
                centreX = ((x1 + x2) >> 1) + 10;
                centreY = ((y1 + y2) >> 1) - 13;
                fontUseFont(FONT_LARGE);
                fontColour(0, 0, 0, 255, gameoverFade[i]);
                fontPrintXY(&frontgfx, centreX + RANK_TEXT_SHIFT, centreY, gMultiRankText[multi->pad14 - 1], 12);
                fontColour(0, 255, 128, 255, gameoverFade[i]);
                fontPrintXY(&frontgfx, centreX + RANK_TEXT_SHIFT - 1, centreY - 1, gMultiRankText[multi->pad14 - 1], 12);
                opacity = gameoverFade[i];
                if (opacity == 255) {
                    opacity = 254;
                }
                rcpTileWriteX(&frontgfx, gRankIcons[multi->pad14 - 1], centreX - 20, centreY + 7, 1.5f, 1.5f, opacity,
                              1);
                rcpTileWriteX(&frontgfx, gRankIcons[multi->pad14 - 1], centreX - 19, centreY + 6, 1.5f, 1.5f,
                              opacity | 0xFF8000, 1);
            }
        }
    }
    if (playSound) {
        if (gMultiSound != NULL) {
            amSndStop(gMultiSound);
        }
        amSndPlay(139, &gMultiSound);
    }
    switch (multiFinished) {
        case MULTI_FADING:
            count = 0;
            for (i = 0; i < numPlayers; i++) {
                if (gameoverFade[i] >= 255) {
                    count++;
                }
            }
            if (count == numPlayers) {
                multiFinished = MULTI_WAITING;
                mainSetPauseMode(2);
            }
            break;
        case MULTI_WAITING:
            for (i = 0; i < numPlayers && multiFinished == MULTI_WAITING; i++) {
                if (frontJoyPressed[i] & (START_BUTTON | A_BUTTON)) {
                    mainChangeCameras(1);
                    switch (multiGameType & GAME_TYPE_MASK) {
                        default:
                            mode = 20;
                            break;
                        case GAME_TYPE_TIME:
                            mode = 19;
                            break;
                        case GAME_TYPE_KILLS:
                            mode = 18;
                            break;
                    }
                    mainFrontInit(mode, 0, 0);
                    multiFinished = MULTI_LEAVING;
                }
            }
            break;
    }
    camSetMode(camMode);
    camSetNo(camNo);
    for (i = 0; i < numPlayers; i++) {
        obj = players[i];
        if (obj != NULL) {
            player = (ControlPlayer *) obj->racer;
            if (player->unk568 == 5 || player->unk568 == 11) {
                frontPlayerTarget(obj, player, updateRate);
            }
        }
    }
    if (multiFinished == MULTI_LEAVING) {
        camSetMode(0);
        camSetNo(0);
        camSetScissor(&frontgfx);
        camSetMode(camMode);
        camSetNo(camNo);
    }
}

void sortByKills(void) {
    s32 i;
    s32 sorted;
    s32 rank;
    MultiPlayer *a;
    MultiPlayer *b;

    for (i = 0; i < numberOfPlayers; i++) {
        orderedPlayers[i] = &multiPlayer[i];
    }
    do {
        sorted = TRUE;
        i = numberOfPlayers - 1;
        while (i--) {
            a = orderedPlayers[i];
            b = orderedPlayers[i + 1];
            if (a->unk10 < b->unk10 ||
                (b->unk10 == a->unk10 && (u16) b->unk0[b->unk8C] < (u16) a->unk0[a->unk8C])) {
                orderedPlayers[i] = b;
                orderedPlayers[i + 1] = a;
                sorted = FALSE;
            }
        }
    } while (!sorted);
    i = 0;
    b = NULL;
    while (i < numberOfPlayers) {
        a = orderedPlayers[i];
        i++;
        if (b == NULL) {
            rank = i;
        } else if (b->unk10 != a->unk10 || (u16) b->unk0[b->unk8C] != (u16) a->unk0[a->unk8C]) {
            rank = i;
        }
        a->pad14 = rank;
        b = a;
    }
}

void sortPlayers(s32 order) {
    s32 i;
    s32 sorted;
    MultiPlayer *a;
    MultiPlayer *b;

    for (i = 0; i < numberOfPlayers; i++) {
        orderedPlayers[i] = &multiPlayer[i];
    }
    do {
        sorted = TRUE;
        for (i = 0; i < numberOfPlayers - 1; i++) {
            a = orderedPlayers[i];
            b = orderedPlayers[i + 1];
            if ((order == 0 && a->unk10 < b->unk10) ||
                (order == 1 && (u32) a->unk90 < (u32) b->unk90) ||
                (order == 2 && (u32) b->unk90 < (u32) a->unk90) ||
                (order == 3 && (u16) a->unk9C < (u16) b->unk9C) ||
                (order == 4 && b->pad14 < a->pad14)) {
                orderedPlayers[i] = b;
                orderedPlayers[i + 1] = a;
                sorted = FALSE;
            }
        }
    } while (!sorted);
}

void frontDrawMessageBar(ControlPlayer *player, s32 updateRate) {
    Matrix mtx;
    s32 x;
    s32 y;
    s32 x1;
    s32 x2;
    s32 y1;
    s32 y2;
    s32 textWidth;
    s32 i;
    s32 j;
    s32 textX;
    InstMsgQueue *queue;
    s32 pad[34];
    ObjectSegment1 segment;
    s8 *barY;
    Vertex *vertex;
    s16 *barWidth;

    barY = instGetBarY();
    barWidth = instGetBarWidth();
    queue = (InstMsgQueue *) &msgQueues[player->playerIndex];
    if (queue->timer == 0 && barY[player->playerIndex] == 75) {
        return;
    }
    camCopyOrthoMatrix(mtx);
    switch (numberOfCameras) {
        case 2:
            if ((viGetVideoMode() & 1) || frontGet2PlayerSplit()) {
                if (player->playerIndex == 0) {
                    x = -94;
                } else {
                    x = 66;
                }
            } else {
                x = 0;
                if (player->playerIndex == 0) {
                    y = barY[player->playerIndex] + 60;
                } else {
                    y = barY[player->playerIndex] - 60;
                }
                break;
            }
        case 3:
        case 4:
            if (player->playerIndex == 0 || player->playerIndex == 2) {
                x = -94;
            } else {
                x = 66;
            }
            if (player->playerIndex == 0 || player->playerIndex == 1) {
                y = barY[player->playerIndex] + 60;
            } else {
                y = barY[player->playerIndex] - 60;
            }
            break;
    }
    switch (queue->msg) {
        case MESSAGE_KILLS:
            sprintf(queue->text, "%s%d", front_text[MESSAGE_KILLS], multiPlayer[player->playerIndex].unk10);
            break;
        case -1:
            break;
        default:
            sprintf(queue->text, "%s", front_text[queue->msg]);
            break;
    }
    camSetMode(numberOfCameras - 1);
    camSetNo(player->playerIndex);
    camSetScissor(&frontgfx);
    camStandardOrtho(&frontgfx, &frontmtx);
    if (barWidth[player->playerIndex] >= 2) {
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(frontvtx), 4, 0);
        vertex = frontvtx;
        vertex->x = x - (barWidth[player->playerIndex] >> 1);
        vertex->y = y + 6;
        vertex++;
        vertex->x = (barWidth[player->playerIndex] >> 1) + x;
        vertex->y = y + 6;
        vertex++;
        vertex->x = x - (barWidth[player->playerIndex] >> 1);
        vertex->y = y - 7;
        vertex++;
        vertex->x = (barWidth[player->playerIndex] >> 1) + x;
        vertex->y = y - 7;
        vertex++;
        do {
            frontvtx->z = 0;
            frontvtx->r = 255;
            frontvtx->g = 255;
            frontvtx->b = 255;
            frontvtx->a = 255;
            frontvtx++;
        } while (frontvtx < vertex);
        texDPTextureX(&frontgfx, NULL, 0, 0);
        gDPPipeSync(frontgfx++);
        gDPSetEnvColor(frontgfx++, 0, 40, 50, 96);
        gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gMsgBarDrawMode), 2);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gMsgBarTriangles), 2, TRIN_ENABLE_TEXTURE);
    }
    segment.trans.x_position = (barWidth[player->playerIndex] >> 1) + x + 2;
    segment.trans.y_position = y;
    segment.trans.z_position = 0.0f;
    segment.trans.rotation.z = 0;
    segment.trans.rotation.y = 0;
    segment.trans.rotation.x = 0;
    segment.unk28 = 0;
    segment.trans.scale = 0.5f;
    texDPInit(&frontgfx);
    gDPSetPrimColorRGBA(frontgfx++, -1);
    camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &segment, (Sprite *) frontendptrs[FRONT_ITEM_BAR_END], 0, 255);
    segment.trans.rotation.x = -0x8000;
    segment.trans.x_position = x - (barWidth[player->playerIndex] >> 1) - 2;
    camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &segment, (Sprite *) frontendptrs[FRONT_ITEM_BAR_END], 0, 255);
    x1 = x - (barWidth[player->playerIndex] >> 1);
    x2 = barWidth[player->playerIndex] + x1;
    y1 = y + 5;
    y2 = y - 6;
    instSpriteToScreenCoord(&x1, &y1);
    instSpriteToScreenCoord(&x2, &y2);
    fontWindowUseFont(TEXT_WINDOW, FONT_LARGE);
    fontWindowFlushStrings(TEXT_WINDOW);
    fontWindowSize(TEXT_WINDOW, x1, y1, x2, y2);
    fontWindowColour(TEXT_WINDOW, 0, 0, 0, 0);
    fontWindowFontBackground(TEXT_WINDOW, 0, 0, 0, 0);
    textWidth = fontStringWidth(queue->text, FONT_LARGE, TRUE);
    if (queue->scroll < textWidth) {
        queue->scroll += updateRate;
    }
    textX = x2 - x1 - queue->scroll - 5;
    fontWindowFlushStrings(TEXT_WINDOW);
    fontWindowFontColour(TEXT_WINDOW, 0, 255, 255, 255, 255);
    fontWindowAddStringXY(TEXT_WINDOW, textX, MESSAGE_Y, queue->text, 1, 0);
    fontWindowFontColour(TEXT_WINDOW, 0, 0, 128, 255, 255);
    fontWindowAddStringXY(TEXT_WINDOW, textX + 1, MESSAGE_Y + 1, queue->text, 1, 0);
    fontWindowDraw(&frontgfx, &frontmtx, &frontvtx, TEXT_WINDOW);
    fontWindowFlushStrings(TEXT_WINDOW);
    camSetMode(0);
    camSetNo(0);
    camSetScissor(&frontgfx);
}

void frontUpdateRadar(Object **players, s32 updateRate) {
    s32 i;
    s32 j;
    s32 visible;
    s32 opacity;
    s32 height;
    s32 end;
    s32 start;
    s32 angle;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 scale;
    f32 radarX;
    f32 radarY;
    ControlPlayer *player;
    Object *other;
    Object *obj;
    ControlPlayer *otherPlayer;
    Camera *cameras;

    cameras = camGetListPtr();
    gSweepLastAngle = gSweepAngle;
    gSweepAngle -= updateRate << 10;
    if (gSweepAngle > 20000 && gSweepLastAngle < 20000) {
        gSweepLastAngle += 0x10000;
    }
    end = gSweepAngle;
    if (end < 0) {
        end = -end;
    } else {
        end = 0x10000 - end;
    }
    start = gSweepLastAngle;
    if (start < 0) {
        start = -start;
    } else {
        start = 0x10000 - start;
    }
    if (end < start) {
        start -= 0x10000;
    }
    gSweepAngle += updateRate << 9;
    for (i = 0; i < numberOfPlayers; i++) {
        obj = players[i];
        player = (ControlPlayer *) obj->racer;
        for (j = 0; j < numberOfPlayers; j++) {
            other = players[j];
            otherPlayer = (ControlPlayer *) other->racer;
            dx = (other->segment.trans.x_position - obj->segment.trans.x_position) / RADAR_SCALE;
            dy = other->segment.trans.y_position - obj->segment.trans.y_position;
            dz = (other->segment.trans.z_position - obj->segment.trans.z_position) / RADAR_SCALE;
            scale = sqrtf((dx * dx) + (dz * dz));
            if (scale > RADAR_RANGE) {
                scale = RADAR_RANGE / scale;
                dx *= scale;
                dz *= scale;
            }
            if (scale == 0.0f) {
                gRadarBlips[player->playerIndex][j].x = 0;
                gRadarBlips[player->playerIndex][j].y = 0;
            } else {
                if (dy < -RADAR_HEIGHT_RANGE) {
                    height = 0;
                } else if (dy > RADAR_HEIGHT_RANGE) {
                    height = 2;
                } else {
                    height = 1;
                }
                visible = FALSE;
                angle = 0x8000 - cameras[player->playerIndex].trans.rotation.x;
                dz = -dz;
                radarX = (dx * Cosf(angle)) + (Sinf(angle) * dz);
                radarY = (dz * Cosf(angle)) - (Sinf(angle) * dx);
                switch (radarMode) {
                    default:
                        break;
                    case 1:
                        opacity = gRadarBlips[player->playerIndex][j].opacity;
                        angle = Arctanf(radarX, radarY);
                        if (end >= angle && angle >= start) {
                            opacity = 255;
                            visible = TRUE;
                        } else if (updateRate * 8 < opacity) {
                            opacity -= updateRate * 8;
                        } else {
                            opacity = 0;
                        }
                        break;
                    case 0:
                        visible = TRUE;
                        opacity = 255;
                        break;
                }
                if (visible) {
                    gRadarBlips[player->playerIndex][j].x = radarX;
                    gRadarBlips[player->playerIndex][j].y = radarY;
                    gRadarBlips[player->playerIndex][j].height = height;
                }
                if (otherPlayer->unk10E != 0 || other->unk4C->unk6 < 256) {
                    gRadarBlips[player->playerIndex][j].opacity = 0;
                } else {
                    gRadarBlips[player->playerIndex][j].opacity = opacity;
                }
            }
        }
    }
}

void frontDrawRadar(Object *obj, Object **players, s32 updateRate) {
    s32 i;
    s32 x;
    s32 y;
    s32 screenX;
    s32 screenY;
    Matrix mtx;
    u32 colour;
    RadarBlip *blip;
    ControlPlayer *player;
    TextureHeader *texture;

    player = (ControlPlayer *) obj->racer;
    instGetPos(3, player->playerIndex, &x, &y);
    camCopyOrthoMatrix(mtx);
    matrixTranslate(x, y, 0.0f, mtx);
    mathMtxF2L(mtx, frontmtx);
    texture = (TextureHeader *) frontendptrs[FRONT_ITEM_RADAR];
    gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(texture->cmd), 7);
    gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
    gDPPipeSync(frontgfx++);
    gDPSetEnvColor(frontgfx++, 0, 40, 50, 96);
    gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
    gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gRadarDrawMode), 2);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gRadarVertices), 9, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gRadarTriangles), 8, TRIN_ENABLE_TEXTURE);
    camStandardOrtho(&frontgfx, &frontmtx);
    texDPInit(&frontgfx);
    blip = gRadarBlips[player->playerIndex];
    for (i = 0; i < numberOfPlayers; i++) {
        if (i != player->playerIndex || blip->opacity != 0) {
            colour = gRadarColours[blip->height] | blip->opacity;
            screenX = blip->x + x;
            screenY = blip->y + y;
            instSpriteToScreenCoord(&screenX, &screenY);
            frontDrawRectangle(&frontgfx, screenX - 1, screenY - 1, screenX + 1, screenY + 1, colour);
        }
        blip++;
    }
    if (radarMode == 1) {
        matrixRoll(gSweepAngle, mtx);
        mathMtxF2L(mtx, frontmtx);
        gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
        texture = (TextureHeader *) frontendptrs[FRONT_ITEM_RADAR_SWEEP];
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gSweepDrawMode), 2);
        gDPSetPrimColor(frontgfx++, 0, 0, 0, 255, 255, 255);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(texture->cmd), 7);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gSweepVertices), 4, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gSweepTriangles), 2, TRIN_ENABLE_TEXTURE);
        camStandardOrtho(&frontgfx, &frontmtx);
        texDPInit(&frontgfx);
    }
    screenX = x;
    screenY = y;
    instSpriteToScreenCoord(&screenX, &screenY);
    frontDrawRectangle(&frontgfx, screenX - 1, screenY - 1, screenX + 1, screenY + 1, 0xFFFF00FF);
    gDPSetPrimColorRGBA(frontgfx++, -1);
}

s32 frontMatchClockTick(s32 numPlayers, s32 limit, s32 updateRate) {
    s32 finished;
    s32 angle;
    s32 pad1;
    s32 i;
    s32 red;
    s32 green;
    s32 blue;
    s32 count;
    s32 lastAngle;
    s32 pad2;
    s32 pad3;
    Matrix mtx;
    f32 sine;
    f32 cosine;
    f32 pad4;
    f32 x;
    f32 y;

    if (!mainGetPauseMode()) {
        currentGameTime += updateRate;
    }
    if (currentGameTime >= limit) {
        currentGameTime = limit;
        finished = TRUE;
    } else {
        finished = FALSE;
    }
    camCopyOrthoMatrix(mtx);
    x = 0;
    y = 0;
    if (numPlayers == 2) {
        if (!(viGetVideoMode() & 1) && !frontGet2PlayerSplit()) {
            x = 100.0f;
        } else {
            y = -85.0f;
        }
    }
    matrixTranslate(x, y, 0.0f, mtx);
    mathMtxF2L(mtx, frontmtx);
    gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
    angle = ((f32) (limit - currentGameTime) * 65536.0f) / (f32) limit;
    resetColourCycle(&gClockColours);
    updateColourCycle(&gClockColours, ((0x10000 - angle) * MULTI_FPS) / 0x10000);
    if (limit - currentGameTime <= 20 * MULTI_FPS) {
        updateColourCycle(&gClockWarningColours, updateRate);
        for (i = 0; i < updateRate; i++) {
            gClockWarning += (1 - gClockWarning) * 0.02f;
        }
    }
    red = (gClockColours.unk8 * (1 - gClockWarning)) + (gClockWarning * gClockWarningColours.unk8);
    green = (gClockColours.unk9 * (1 - gClockWarning)) + (gClockWarning * gClockWarningColours.unk9);
    blue = (gClockColours.unkA * (1 - gClockWarning)) + (gClockWarning * gClockWarningColours.unkA);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_CLOCK_FACE], 0x205, 0);
    gDPSetPrimColor(frontgfx++, 0, 0, red, green, blue, 45.0f + (100.0f * gClockWarning));
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gClockVertices), 4, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gClockTriangles), 2, TRIN_ENABLE_TEXTURE);
    if (!finished) {
        camCopyOrthoMatrix(mtx);
        matrixTranslate(x + 1.0f, y + 1.0f, 0.0f, mtx);
        mathMtxF2L(mtx, frontmtx);
        gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
        texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_CLOCK_DIAL], 5, 0);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 192);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gDialShadowVertices), DIAL_STEPS + 1, 0);
        count = angle / DIAL_STEP_ANGLE;
        if (count != 0) {
            gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gDialTriangles), count, TRIN_ENABLE_TEXTURE);
        }
        lastAngle = count * DIAL_STEP_ANGLE;
        if (angle - lastAngle != 0) {
            sine = Sinf(angle);
            cosine = Cosf(angle);
            gSPVertexSlotJFG(frontgfx++, OS_K0_TO_PHYSICAL(frontvtx), 1, DIAL_STEPS + 1);
            frontvtx->x = DIAL_SHADOW_RADIUS * sine;
            frontvtx->y = DIAL_SHADOW_RADIUS * cosine;
            frontvtx->z = 0;
            frontvtx->r = 255;
            frontvtx->g = 255;
            frontvtx->b = 255;
            frontvtx->a = 255;
            frontvtx++;
            frontpol->flags = BACKFACE_DRAW;
            frontpol->vi0 = 0;
            frontpol->vi1 = count + 1;
            frontpol->vi2 = DIAL_STEPS + 1;
            frontpol->uv0.u = 544;
            frontpol->uv0.v = 544;
            frontpol->uv1.u = (Sinf(lastAngle) * 512.0f) + 544.0f;
            frontpol->uv1.v = (Cosf(lastAngle) * 512.0f) + 544.0f;
            frontpol->uv2.u = (512.0f * sine) + 544.0f;
            frontpol->uv2.v = (512.0f * cosine) + 544.0f;
            gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(frontpol), 1, TRIN_ENABLE_TEXTURE);
            frontpol++;
        }
    }
    camCopyOrthoMatrix(mtx);
    matrixTranslate(x, y, 0.0f, mtx);
    mathMtxF2L(mtx, frontmtx);
    gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_CLOCK_SHINE], 0, 0);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gClockVertices), 4, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gClockTriangles), 2, TRIN_ENABLE_TEXTURE);
    return finished;
}

void frontEndDeathMatch(s32 numPlayers, Object **players) {
    s32 i;
    ControlPlayer *player;

    multiFinished = MULTI_FADING;
    for (i = 0; i < numPlayers; i++) {
        if (players[i] != NULL) {
            player = (ControlPlayer *) players[i]->racer;
            player->unk5C8 = 4 * MULTI_FPS;
        }
    }
    amTuneSetFade(2.0f, 0);
}
