// RunLink resolves these imports on load. Keep the original header prototypes.
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define rcpClearScreen rl_rcpClearScreen
#define texDPInit rl_texDPInit
#define camSetNo rl_camSetNo
#define camSetFOV rl_camSetFOV
#define camSetView rl_camSetView
#define camStandardPersp rl_camStandardPersp
#define objGetPlayerNo rl_objGetPlayerNo
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define frontMapInitWorldIcons rl_frontMapInitWorldIcons
#define mainGetGame rl_mainGetGame
#define currentobjects rl_currentobjects
#define freeFrontEndList rl_freeFrontEndList
#define frontMapCleanupWorldIcons rl_frontMapCleanupWorldIcons
#define levelGetLevel rl_levelGetLevel
#define camOverrideProjScales rl_camOverrideProjScales
#define frontDrawObj rl_frontDrawObj
#define frontMapDrawWorldIcon rl_frontMapDrawWorldIcon
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define frontGetWorldName rl_frontGetWorldName
#define fontPrintXY rl_fontPrintXY
#define pausePlayer rl_pausePlayer
#define frontJoyDx rl_frontJoyDx
#define mainGetGameFlag rl_mainGetGameFlag
#define amSndPlay rl_amSndPlay
#define camStandardOrtho rl_camStandardOrtho
#define levelGetWorldRegions rl_levelGetWorldRegions
#define tribaltable rl_tribaltable
#define front_text rl_front_text
#define sprintf rl_sprintf
#define frontGetHourTime rl_frontGetHourTime
#define joyGetPressed rl_joyGetPressed
#define pauseSetScreen rl_pauseSetScreen
#define freeFrontEndItem rl_freeFrontEndItem
#define loadFrontEndItem rl_loadFrontEndItem
#define mainGetGameCharacter rl_mainGetGameCharacter
#define frontGetScreenMode rl_frontGetScreenMode
#define viFrameRateReset rl_viFrameRateReset
#define frontendptrs rl_frontendptrs
#define partUpdateTriggers rl_partUpdateTriggers
#define mathRnd rl_mathRnd
#define objAnimDframe rl_objAnimDframe
#define objtrans rl_objtrans
#define joyGetButtons rl_joyGetButtons
#define sprSetTextureFilter rl_sprSetTextureFilter
#define frontvtx rl_frontvtx
#define camDo2DSprite rl_camDo2DSprite
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define lightSetObjectLight rl_lightSetObjectLight
#define objSetupObject rl_objSetupObject
#define runlinkFreeCode rl_runlinkFreeCode
#define mmAlloc rl_mmAlloc
#define objFreeObject rl_objFreeObject
#define objDoFrees rl_objDoFrees
#define mmFree rl_mmFree
#define frontJoyDy rl_frontJoyDy
#define modSetTextureFrame rl_modSetTextureFrame
#define objAnimSetMove rl_objAnimSetMove
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define objMakeGunMtx rl_objMakeGunMtx
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define camDoSprite rl_camDoSprite
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride
#define viGetVideoMode rl_viGetVideoMode
#define mainSaveGame rl_mainSaveGame
#define rcpTileWrite rl_rcpTileWrite
#define pauseGetPauseCharacter rl_pauseGetPauseCharacter
#define amTuneStop rl_amTuneStop
#define levelGetRegionNo rl_levelGetRegionNo
#define mainValidateRestart rl_mainValidateRestart
#define pauseSetNewLevel rl_pauseSetNewLevel
#define objAnimTextures rl_objAnimTextures
#define NullTextureOffsets rl_NullTextureOffsets
#define matrixScale rl_matrixScale
#define camPushFloatModelMtx rl_camPushFloatModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define frontCharBadge rl_frontCharBadge
#define texDPTextureX rl_texDPTextureX
#define camSetUserView rl_camSetUserView
#define camEnableUserView rl_camEnableUserView
#define camUserViewTick rl_camUserViewTick
#define camGetPtr rl_camGetPtr
#define camSetUserViewSpecial rl_camSetUserViewSpecial
#define camDisableUserView rl_camDisableUserView
#define dAngle rl_dAngle
#define camSetScissor rl_camSetScissor
#define camProjectPoint rl_camProjectPoint
#define frontDrawRectangles rl_frontDrawRectangles
#define mmSetDelay rl_mmSetDelay
#define mainPlayerHas rl_mainPlayerHas
#ifdef VERSION_jpn
#define frontPrintFixedWidthTime rl_frontPrintFixedWidthTime
#define D_800FDEF0 rl_D_800FDEF0
#endif

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "f3ddkr.h"
#include "font.h"
#include "gameVi.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "math/math.h"
#include "memory.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "runLink.h"
#include "textures.h"

#define MODULE_LIGHT_FX 20
#define MODULE_SHIP_FX 43

#define SOUND_MENU_MOVE 0x16B
#define SOUND_HEALTH_BAR 0x16C
#define SOUND_MENU_SELECT 0x16D
#define SOUND_MENU_BLOCKED 0x16E
#define SOUND_CHARACTER_CHANGE 0x221

#define PAUSESCREEN_MENU 1
#define PAUSESCREEN_EXIT 10

// Indices in frontendptrs.
#define FRONT_PTR_WEAPON 74
#define FRONT_PTR_PODIUM 93
#define FRONT_PTR_CHARACTER 94
#define FRONT_PTR_SHIP_PART 111
#define FRONT_PTR_SHIP 123
#define FRONT_PTR_HEALTH_CELLS 135
#define FRONT_PTR_HEALTH_BARS 136
#define FRONT_PTR_ITEMS 145
#define FRONT_PTR_DPAD 153
#define FRONT_PTR_CHARACTER_ALT 154
#define FRONT_PTR_SPARKLE 157
#define FRONT_PTR_BUTTON 159
#define FRONT_PTR_KEYS 160

// Indices in currentobjects.
#define FRONT_ITEM_TRIBAL 13
#define FRONT_ITEM_WEAPON 24
#define FRONT_ITEM_PODIUM 25
#define FRONT_ITEM_CHARACTER 26
#define FRONT_ITEM_BACKGROUND 31
#define FRONT_ITEM_FRAME 33
#define FRONT_ITEM_SHIP_PART 37
#define FRONT_ITEM_SHIP 38
#define FRONT_ITEM_HEALTH_CELLS 47
#define FRONT_ITEM_HEALTH_BARS 48
#define FRONT_ITEM_BADGE 49
#define FRONT_ITEM_INVENTORY 50
#define FRONT_ITEM_CLOCK 53

#ifdef VERSION_pal
#define TICKS_PER_SECOND 50
// The last ship part has an extra line of text, which moves the later entries.
#define SHIP_LAST_PART_LINES 4
#define TEXT_OFFSET 1
#else
#define TICKS_PER_SECOND 60
#define SHIP_LAST_PART_LINES 3
#define TEXT_OFFSET 0
#endif

#define TEXT_WEAPON_NAME 57
#define TEXT_WEAPON_AMMO 175
#define TEXT_WEAPON_CAPACITY 176
#define TEXT_WEAPON_KILLS 177
#define TEXT_WEAPON_ACCURACY 178
#define TEXT_WEAPON_INFO 179
#define TEXT_CHARACTER_NAME (394 + TEXT_OFFSET)
#define TEXT_HEALTH_NAME (397 + TEXT_OFFSET)
#define TEXT_HEALTH_STATE (400 + TEXT_OFFSET)
#define TEXT_REGION (407 + TEXT_OFFSET)
#define TEXT_INVENTORY (438 + TEXT_OFFSET)
#define TEXT_KEYS (441 + TEXT_OFFSET)
#define TEXT_SAVE (530 + TEXT_OFFSET)
#define TEXT_SAVED (531 + TEXT_OFFSET)

#define WORLD_COUNT 15
#define WEAPON_COUNT 15
#define DPAD_COUNT 4
#define MENU_OPTION_COUNT 8
#define SPARKLE_COUNT 40
#define SHIP_PART_COUNT 12
#define SHIP_MARKER_COUNT 3
#define NUM_TEXTURE_OFFSETS 20

#ifdef VERSION_jpn
#define TRIBAL_REGION(index, sorted) (sorted)
#define TRIBAL_COUNT_ALIGN ALIGN_TOP_CENTER
#define TRIBAL_REMAINING_X 128
#define TRIBAL_RESCUED_X 158
#define TRIBAL_KILLED_X 188
#define TRIBAL_TOTALS_X 174
#define TRIBAL_TOTALS_Y 64
#else
#define TRIBAL_REGION(index, sorted) (index)
#define TRIBAL_COUNT_ALIGN ALIGN_TOP_RIGHT
#define TRIBAL_REMAINING_X 150
#define TRIBAL_RESCUED_X 180
#define TRIBAL_KILLED_X 210
#define TRIBAL_TOTALS_X 175
#define TRIBAL_TOTALS_Y 72
#endif

#ifdef VERSION_jpn
#define WEAPON_AMMO_Y 34
#define WEAPON_CAPACITY_Y 63
#define WEAPON_AMMO_COUNT_Y 47
#define WEAPON_CAPACITY_COUNT_Y 76
#define WEAPON_STAT_Y 92
#define WEAPON_STAT_COUNT_Y 105
#define WEAPON_INFO_X 57
#define WEAPON_INFO_Y 146
#define WEAPON_INFO_LINE 12
#define SHIP_TEXT_X 64
#define SHIP_TEXT_Y 162
#define SHIP_TEXT_LINE 12
#define INVENTORY_TITLE_Y 31
#define INVENTORY_KEYS_Y 58
#define MENU_FADE_SHIFT 4
#define MENU_TEXT_Y 174
#else
#define WEAPON_AMMO_Y 45
#define WEAPON_CAPACITY_Y 75
#define WEAPON_AMMO_COUNT_Y 58
#define WEAPON_CAPACITY_COUNT_Y 88
#define WEAPON_STAT_Y 105
#define WEAPON_STAT_COUNT_Y 118
#define WEAPON_INFO_X 55
#define WEAPON_INFO_Y 150
#define WEAPON_INFO_LINE 10
#define SHIP_TEXT_X 60
#define SHIP_TEXT_Y 160
#define SHIP_TEXT_LINE 10
#define INVENTORY_TITLE_Y 33
#define INVENTORY_KEYS_Y 60
#define MENU_FADE_SHIFT 3
#define MENU_TEXT_Y 176
#endif

#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                         \
    {                                                                                    \
        Gfx *_g = (Gfx *) (pkt);                                                         \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);       \
        _g->words.w1 = (unsigned int) (vtxOffset);                                       \
    }

#define gSPLoadTextureOffsets(pkt, offsets, count)                                       \
    {                                                                                    \
        Gfx *_g = (Gfx *) (pkt);                                                         \
        _g->words.w0 = _SHIFTL(G_TEXDMA, 24, 8) | _SHIFTL((count) * sizeof(u32), 0, 24); \
        _g->words.w1 = (unsigned int) (offsets);                                         \
    }

/* Size: 0x20 bytes. A front end item placed on screen, see menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

typedef struct FrontObjectHeader {
    /* 0x00 */ u8 pad0[0x90];
    /* 0x90 */ f32 lightMax;
    /* 0x94 */ f32 lightMin;
    /* 0x98 */ u8 pad98[4];
    /* 0x9C */ s16 lightPitch;
    /* 0x9E */ s16 lightYaw;
    /* 0xA0 */ s16 lightShift;
} FrontObjectHeader;

typedef struct FrontObjectLighting {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s32 lights[1];
} FrontObjectLighting;

typedef struct FrontObjectAttachments {
    /* 0x00 */ s32 count;
    /* 0x04 */ struct FrontObject *objects[1];
} FrontObjectAttachments;

/* The Object fields used for a front end model. */
typedef struct FrontObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x28 - 0x18];
    /* 0x28 */ f32 frame;
    /* 0x2C */ u8 pad2C[0x3A - 0x2C];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ s8 animIndex;
    /* 0x3C */ u8 pad3C[4];
    /* 0x40 */ FrontObjectHeader *header;
    /* 0x44 */ u8 pad44[0x54 - 0x44];
    /* 0x54 */ FrontObjectLighting *lighting;
    /* 0x58 */ u8 pad58[8];
    /* 0x60 */ FrontObjectAttachments *attachments;
    /* 0x64 */ u8 pad64[4];
    /* 0x68 */ f32 *gunMatrix; // Followed by the gun position
    /* 0x6C */ ModelInstance_JFG **models;
    /* 0x70 */ u8 pad70[0x84 - 0x70];
    /* 0x84 */ s32 triggers;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ u8 pad90[0xA1 - 0x90];
    /* 0xA1 */ s8 unkA1;
} FrontObject;

typedef struct PausePlayer {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0x585 - 2];
    /* 0x585 */ u8 weapon;
} PausePlayer;

/* Size: 0x08 bytes */
typedef struct MenuOption {
    /* 0x00 */ s32 text;
    /* 0x04 */ u8 screen;
    /* 0x05 */ u8 frame;
    /* 0x06 */ s16 opacity;
} MenuOption;

/* Size: 0x1C bytes */
typedef struct Sparkle {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ s16 velY;
    /* 0x08 */ u32 colour;
    /* 0x0C */ f32 scale;
    /* 0x10 */ s16 timer; // -1 = free
    /* 0x12 */ s16 life;
    /* 0x14 */ s16 angle;
    /* 0x16 */ s16 spin;
    /* 0x18 */ s8 fade;
} Sparkle;

/* Size: 0x0C bytes. Texture list for rcpTileWrite, which stops at a NULL texture. */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

/* Size: 0x08 bytes. A pulsing square drawn around a place on the ship. */
typedef struct ShipMarker {
    /* 0x00 */ s8 active;
    /* 0x01 */ s8 size[3];
    /* 0x04 */ Vec3f *position;
} ShipMarker;


typedef struct ItemPosition {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
} ItemPosition;

typedef union TriangleDma {
    Triangle triangle;
    long long int force_structure_alignment;
} TriangleDma;

#define FRONT_OBJECT(index) ((FrontObject *) frontendptrs[index])

extern s32 pausePlayer;
extern s32 frontendptrs[180];
extern FrontEndObject currentobjects[54];
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern s8 frontJoyDx[4];
extern s8 frontJoyDy[4];
extern char **front_text;
extern s32 objtrans;
extern s8 *tribaltable; // Number of tribals in each region
extern u32 NullTextureOffsets[NUM_TEXTURE_OFFSETS];

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void loadFrontEndItem(s32 item);
void freeFrontEndItem(s32 item);
void frontDrawObj(s32 index);
char *frontGetWorldName(s32 world);
void frontGetHourTime(s32 time, char *hourText, char *minuteText, char *secondText, char *hundredthText);
void frontCharBadge(s32 small, s32 close, s32 updateRate);
void frontMapInitWorldIcons(void);
void frontMapCleanupWorldIcons(void);
void frontMapDrawWorldIcon(s32 world, s32 x, s32 y, s32 updateRate);
void pauseSetScreen(s32 screen);
void pauseSetNewLevel(s32 level, s32 character, s32 setup, s32 flags);
s32 pauseGetPauseCharacter(void);
s32 mainGetGameFlag(s32 flag);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void mainSaveGame(s32 saveFileNum);
void mainValidateRestart(s32 *level, s32 *arg1, s32 *arg2);
s16 dAngle(s16 arg0, s16 arg1, f32 arg2);
#ifdef VERSION_jpn
extern s32 D_800FDEF0; // Set after a save
void frontPrintFixedWidthTime(s32 x, s32 y, char *minutes, char *seconds, char *fraction, char separator);
#endif
void rcpClearScreen(Gfx **dList, Mtx **mtx, s32 drawBackground);
void rcpTileWrite(Gfx **dList, DrawTexture *element, s32 xPos, s32 yPos, u8 red, u8 green, u8 blue, u8 alpha);
void camStandardPersp(Gfx **dList, Mtx **mtx);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camDo2DSprite(Gfx **gfx, Mtx **mtx, Vertex **vtx, ObjectSegment1 *segment, Sprite *sprite, s32 flags, u8 opacity);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix mf);
void camSetUserView(s32 camNo, s32 x1, s32 y1, s32 x2, s32 y2);
void camSetUserViewSpecial(s32 camNo, s32 x, s32 y, s32 width, s32 height);
Object *objGetPlayerNo(s32 playerNo);
void objFreeObject(FrontObject *obj);
void objDoFrees(void);
s32 objAnimSetMove(FrontObject *obj, s32 move, f32 frame);
s32 objAnimDframe(FrontObject *obj, f32 speed, f32 updateRate);
void objAnimTextures(FrontObject *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);
s32 objMakeGunMtx(FrontObject *obj, ModelInstance_JFG *modInst, ObjectModel_JFG *model, s32 weapon, f32 *mtx, f32 *x,
                  f32 *y, f32 *z);
void partUpdateTriggers(FrontObject *obj, s32 updateRate);
void lightObject(FrontObject *obj, ModelInstance_JFG *modInst, FrontObjectLighting *lighting, f32 *joints);
void lightSetObjectLight(s32 *light, s32 min, s32 max, s16 pitch, s16 yaw, s32 shift);

// These exported functions are also called through the import table.
extern void rl_weaponScreenSetupDpad(void);
extern void rl_weaponScreenFreeDpad(void);
extern s32 rl_frontGetSelectableCharacter(s32 character, s32 direction);

s32 pauseScreenGetCharacterIndex(PausePlayer *player);
void weaponScreenLoadModel(s32 weapon);
void weaponScreenFreeModel(void);
void weaponScreenSelectNext(MultiCharacter *character);
void weaponScreenSelectPrevious(MultiCharacter *character);
void pauseScreenSlideFrame(f32 updateRate, s32 item);
void menuScreenDrawIcon(s32 option, s32 updateRate);
void shipScreenClearMarkers(void);
void shipScreenAddMarker(Vec3f *position);
void shipScreenDisableFirstMarker(Vec3f *position);
void shipScreenDrawFirstMarker(s32 updateRate);
void shipScreenDrawOutline(s32 x, s32 y, s32 width, s32 height, u32 colour);

Gfx gShipPanelMode[] = {
    gsDPSetCombineLERP(NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT, NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0,
                       0, ENVIRONMENT),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2),
};
s32 gMenuExiting = FALSE;
#ifdef VERSION_jpn
// Three vertices for each inventory page, then the left and right arrows of the tribal screen
Vertex gPageArrowVertices[] = {
    { 128, -4, 1, 192, 160, 0, 255 },    { 112, 12, 1, 192, 160, 0, 255 },  { 112, -20, 1, 192, 160, 0, 255 },
    { -128, -4, 1, 192, 160, 0, 255 }, { -112, -20, 1, 192, 160, 0, 255 }, { -112, 12, 1, 192, 160, 0, 255 },
    { -20, 54, 1, 192, 160, 0, 255 },    { -36, 38, 1, 192, 160, 0, 255 },  { -36, 70, 1, 192, 160, 0, 255 },
    { -128, 54, 1, 192, 160, 0, 255 },   { -112, 38, 1, 192, 160, 0, 255 }, { -112, 70, 1, 192, 160, 0, 255 },
};
s16 gInventoryLoadList[] = { 146, -1 };
s16 gInventorySetupList[] = { FRONT_ITEM_INVENTORY, FRONT_ITEM_BACKGROUND, -1 };
// 0, 0, x, y starts a row. The other records are model, scale, width, item, count.
s16 gInventoryItems[] = {
    0,  0,  -106, 38,  // First row
    0,  40, 34,   0,  1,
    1,  40, 34,   9,  1,
    2,  40, 34,   1,  1,
    3,  40, 34,   3,  1,
    4,  40, 34,   2,  1,
    0,  0,  -106, -10, // Second row
    5,  12, 37,   21, 1,
    7,  12, 40,   26, 1,
    6,  12, 40,   20, 1,
    14, 36, 40,   16, 1,
    9,  8,  36,   23, 1,
    8,  7,  36,   17, 1,
    16, 5,  36,   27, 1,
    17, 20, 34,   22, 1,
    -1, -1,
};
TriangleDma gPageArrowTriangle = { { { { BACKFACE_DRAW, 0, 1, 2 } }, { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } } };
s32 gKeyModels[] = { 9, 8, 7, 6, 5, 9 };
s16 D_overlay_18_000069E8[] = { 63, 123 };
s16 gInventoryPagePtrs[] = { FRONT_PTR_ITEMS, FRONT_PTR_KEYS };
#endif
s16 gTribalLoadList[] = { 144, 158, -1 };
s16 gTribalSetupList[] = { FRONT_ITEM_TRIBAL, FRONT_ITEM_BACKGROUND, FRONT_ITEM_CLOCK, -1 };
s16 gWeaponLoadList[] = { 107, 108, 109, 110, FRONT_PTR_DPAD, -1 };
s16 gWeaponSetupList[] = {
    FRONT_ITEM_WEAPON, FRONT_ITEM_FRAME, FRONT_ITEM_FRAME + 1, FRONT_ITEM_FRAME + 2, FRONT_ITEM_FRAME + 3, -1,
};
u8 gWeaponPtr = 0;
u8 gWeapon = 0;
f32 gWeaponAnimSpeeds[] = {
    0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f,
    0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f, 0.008f,
};
u16 gWeaponBits[] = {
    1 << 0, 1 << 1, 1 << 2,  1 << 3,  1 << 4,  1 << 5,  1 << 6,  1 << 7,
    1 << 8, 1 << 9, 1 << 10, 1 << 11, 1 << 12, 1 << 13, 1 << 14, 1 << 11,
};
s16 gMenuLoadList[] = { FRONT_PTR_PODIUM, 101, FRONT_PTR_SPARKLE, FRONT_PTR_BUTTON, -1 };
s16 gMenuSetupList[] = { FRONT_ITEM_PODIUM, FRONT_ITEM_CHARACTER, FRONT_ITEM_BACKGROUND, -1 };
f32 gCharacterAnimSpeeds[][3] = {
    { 0.005f, 0.0075f, 0.005f },
    { 0.005f, 0.0075f, 0.005f },
    { 0.005f, 0.0075f, 0.005f },
    { 0.005f, 0.0075f, 0.005f },
};
f32 gCharacterScales[] = { 0.45f, 0.36f, 0.36f, 0.45f };
u8 gMenuOptionTextures[MENU_OPTION_COUNT] = { 1, 3, 4, 5, 8, 6, 17, 18 };
MenuOption gMenuOptions[MENU_OPTION_COUNT] = {
    { 386 + TEXT_OFFSET, 8, 6, 0 }, { 390 + TEXT_OFFSET, 2, 5, 0 }, { 393 + TEXT_OFFSET, 6, 3, 0 },
    { 389 + TEXT_OFFSET, 7, 4, 0 }, { 388 + TEXT_OFFSET, 5, 0, 0 }, { 387 + TEXT_OFFSET, 3, 2, 0 },
    { 325 + TEXT_OFFSET, 4, 1, 0 }, { 391 + TEXT_OFFSET, 9, 7, 0 },
};
s8 gCharacterSelect = FALSE;
f32 gItemScale = 1.0f;
s8 gCharacterFrames[] = { 2, 0, 4 };
s8 gCharacterTextures[] = { 20, 21, 19 };
s16 gSaveTextOpacity = 0;
u32 gSparkleColours[] = { 0x0000FFFF, 0x00FF00FF, 0x00FFFFFF, 0xFF0000FF, 0xFF00FFFF, 0xFFFF00FF };
s16 gHealthLoadList[] = { 143, FRONT_PTR_HEALTH_CELLS, FRONT_PTR_HEALTH_BARS, -1 };
s16 gHealthSetupList[] = {
    FRONT_ITEM_BACKGROUND, FRONT_ITEM_HEALTH_CELLS, FRONT_ITEM_HEALTH_BARS, FRONT_ITEM_BADGE, -1,
};
s16 gHealthBadgeLists[] = { 137, 140, -1, 138, 141, -1, 139, 142, -1 };
s8 gHealthBarTextures[4] = { 1, 3, 4, 2 };
s32 D_overlay_18_0000680C = 0;
s16 gShipLoadList[] = { FRONT_PTR_SHIP, 107, 108, 109, 110, -1 };
s16 gShipSetupList[] = {
    FRONT_ITEM_SHIP, FRONT_ITEM_SHIP_PART, FRONT_ITEM_FRAME, FRONT_ITEM_FRAME + 1, FRONT_ITEM_FRAME + 2,
    FRONT_ITEM_FRAME + 3, -1,
};
// Three angles for each part. Only the first is used.
s16 gShipAngles[] = {
    0x7580,  0x280,  0,      // 0
    -0x4600, 0x660,  0x1AE0, // 1
    -0x3E20, -0x780, 0xDC0,  // 2
    0x1960,  -0x8C0, -0x960, // 3
    -0x2120, -0x6E0, 0,      // 4
    -0x6B80, 0x5A0,  0,      // 5
    -0x2620, -0xA00, 0x280,  // 6
    0x45A0,  0x3C0,  -0xE60, // 7
    -0x4920, 0x820,  0xDC0,  // 8
    -0x7140, 0x1680, 0,      // 9
    0x52C0,  0x640,  -0x640, // 10
    0x4740,  0x5A0,  -0x1A40, // 11
};
s8 gShipPartOrder[SHIP_PART_COUNT] = { 0, 10, 11, 7, 3, 4, 6, 1, 2, 8, 5, 9 };
s16 gShipDistances[SHIP_PART_COUNT] = { -121, -121, -121, -105, -89, -121, -121, -121, -137, -121, -105, -121 };
s8 gShipMoves[SHIP_PART_COUNT][2] = {
    { 7, -1 }, { 8, -1 }, { -1, -1 }, { 12, 11 }, { -1, -1 }, { 6, -1 },
    { 0, -1 }, { 2, -1 }, { 4, -1 },  { -1, -1 }, { -1, -1 }, { 9, -1 },
};
// First text index and number of lines for each part
s16 gShipText[] = {
    259, 4, 263, 4, 267, 4, 271, 4, 275, 3, 278, 3, 281, 2, 283, 2, 285, 2, 287, 3, 290, 3, 293, SHIP_LAST_PART_LINES,
};
f32 gShipAnimSpeeds[] = {
    0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f, 0.015f,
};
s8 gShipPartViewY[SHIP_PART_COUNT] = { 88, 102, 82, 82, 83, 83, 83, 83, 83, 104, 82, 82 };
s8 gShipPartPoints[SHIP_PART_COUNT] = { 11, 8, 9, 0, 4, 10, 1, 3, 2, 7, 6, 5 };
#ifndef VERSION_jpn
s16 gInventoryLoadList[] = { 146, -1 };
s16 gInventorySetupList[] = { FRONT_ITEM_INVENTORY, FRONT_ITEM_BACKGROUND, -1 };
// 0, 0, x, y starts a row. The other records are model, scale, width, item, count.
s16 gInventoryItems[] = {
    0,  0,  -106, 38,  // First row
    0,  40, 34,   0,  1,
    1,  40, 34,   9,  1,
    2,  40, 34,   1,  1,
    3,  40, 34,   3,  1,
    4,  40, 34,   2,  1,
    0,  0,  -106, -10, // Second row
    5,  12, 37,   21, 1,
    7,  12, 40,   26, 1,
    6,  12, 40,   20, 1,
    14, 36, 40,   16, 1,
    9,  8,  36,   23, 1,
    8,  7,  36,   17, 1,
    16, 5,  36,   27, 1,
    17, 20, 34,   22, 1,
    -1, -1,
};
s32 gKeyModels[] = { 9, 8, 7, 6, 5, 9 };
s16 D_overlay_18_000069E8[] = { 63, 123 };
s16 gInventoryPagePtrs[] = { FRONT_PTR_ITEMS, FRONT_PTR_KEYS };
// Three vertices for each page
Vertex gPageArrowVertices[] = {
    { 128, -4, 1, 192, 160, 0, 255 },    { 112, 12, 1, 192, 160, 0, 255 },  { 112, -20, 1, 192, 160, 0, 255 },
    { -128, -4, 1, 192, 160, 0, 255 }, { -112, -20, 1, 192, 160, 0, 255 }, { -112, 12, 1, 192, 160, 0, 255 },
};
TriangleDma gPageArrowTriangle = { { { { BACKFACE_DRAW, 0, 1, 2 } }, { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } } };
#endif

s16 gPodiumTiltList[14];
#ifdef VERSION_jpn
s16 gHealthTimer;
#endif
s32 gFrameOpen;
#ifdef VERSION_jpn
s8 gHealthCellsShown;
s8 gHealthBarsShown;
ItemPosition gItemPositions[20];
s32 gInventoryPage;
s32 gInventoryFade;
s32 gInventoryOpacity;
s32 gInventoryTimer;
s32 D_overlay_18_00006C70;
s32 gInventoryPtr;
s32 gInventoryReload;
s32 gInventoryHiddenFrames;
s32 D_overlay_18_00006C80;
s32 gInventoryExiting;
#endif
s8 gShipPart;
s8 gShownShipPart;
s8 gShipDirection;
s8 gShipPartIndex;
s8 gShipTurnTimer;
s8 gShipBlinkTimer;
s8 gShipPanelOpacity;
s16 gShipAngle;
s32 gTribalWorld;
s16 gShipMove;
s32 gTribalExiting;
s16 gShipBlink;
f32 gShipDistance;
f32 gShipAnimSpeed;
u8 gShipPartOpacity;
u8 gShipFxLoaded;
u8 gShipExiting;
ShipMarker gShipMarkers[SHIP_MARKER_COUNT];
#ifndef VERSION_jpn
ItemPosition gItemPositions[20];
s32 gInventoryPage;
s32 gInventoryFade;
s32 gInventoryOpacity;
s32 gInventoryTimer;
s32 D_overlay_18_00006C70;
s32 gInventoryPtr;
s32 gInventoryReload;
s32 gInventoryHiddenFrames;
s32 D_overlay_18_00006C80;
s32 gInventoryExiting;
#endif
s32 gWeaponOpacity;
s32 gDpadOpacity;
s32 gDpadTimer;
s32 gWeaponExiting;
s16 gDpadItems[DPAD_COUNT];
f32 gWeaponAnimSpeed;
f32 gWeaponNextSpeed;
s16 gWeaponAnimDelay;
FrontObject *gMenuIcons[MENU_OPTION_COUNT];
f32 gMenuIconOffsets[MENU_OPTION_COUNT];
f32 gPodiumSpeed;
f32 gMenuSpread;
u8 gCharacterPtr;
s32 D_overlay_18_00006CFC;
s32 D_overlay_18_00006D00;
s8 gMenuOption;
s8 gMenuSelected;
s8 gMenuTimer;
s8 gNextCharacter;
s8 gCharacterFreed;
s8 gCharacterChanged;
s16 gCharacterNamesOpacity;
s16 gCharacterOpacity;
s16 gPodiumAngle;
Sparkle *gSparkles;
s16 gSaveTimer;
#ifndef VERSION_jpn
s16 gSavedTextTimer;
s16 gHealthTimer;
s8 gHealthCellsShown;
s8 gHealthBarsShown;
#endif

void pauseScreenSetupDraw(void) {
    rcpClearScreen(&frontgfx, &frontmtx, 0);
    texDPInit(&frontgfx);
    gDPSetFogColor(frontgfx++, 255, 255, 255, 255);
    gSPFogPosition(frontgfx++, 1018, 1023);
    gDPPipeSync(frontgfx++);
    camSetNo(0);
    camSetFOV(52.0f, TRUE);
    camSetView(&frontgfx, NULL);
    camStandardPersp(&frontgfx, &frontmtx);
}

void tribalScreenInit(void) {
    Object *playerObj;
    PausePlayer *player;
    MultiCharacter *gameCharacter;
    s32 character;

    playerObj = objGetPlayerNo(0);
    player = (PausePlayer *) playerObj->racer;
    character = pauseScreenGetCharacterIndex(player);
    loadFrontEndList(gTribalLoadList);
    setupFrontEndList(gTribalSetupList);
    frontMapInitWorldIcons();
    gTribalWorld = (u8) mainGetGame()->characters[character].unk71;
    currentobjects[FRONT_ITEM_BACKGROUND].trans.flags = 144;
    gTribalExiting = FALSE;
}

void tribalScreenCleanup(void) {
    freeFrontEndList(gTribalLoadList);
    frontMapCleanupWorldIcons();
}

void tribalScreen(s32 updateRate) {
    s32 i;
    s32 j;
    s32 left;
#ifdef VERSION_jpn
    s32 previous;
#else
    s32 right;
#endif
    s32 found;
    s32 world;
    FrontEndObject *tribal;
    FrontEndObject *clock;
    u8 regions[24];
    s32 x;
    s32 y;
    s32 time;
    s32 regionCount;
    s32 remaining;
    s32 rescuedTotal;
    s32 remainingTotal;
    s32 killedTotal;
    s32 count;
#ifdef VERSION_jpn
    s32 next;
    s32 right;
    char text[24];
#else
    char text[32];
#endif
    Game *game;
    char hours[4];
    char minutes[4];
    char seconds[4];
    char hundredths[4];
    GameUnk334 *region;
    s32 total;
    LevelHeader *level;
    f32 scale;

    time = 0;
    rescuedTotal = 0;
    remainingTotal = 0;
    killedTotal = 0;
    level = levelGetLevel();
    pauseScreenSetupDraw();
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_BACKGROUND);
    switch (gTribalWorld) {
        case 1:
        case 2:
        case 3:
        case 6:
        case 8:
        case 9:
        case 12:
            frontMapDrawWorldIcon(gTribalWorld, -85, 60, updateRate);
            break;
        default:
            frontMapDrawWorldIcon(gTribalWorld, -70, 60, updateRate);
            break;
    }
#ifdef VERSION_jpn
    fontColour(255, 255, 255, 255, 255);
    fontPrintXY(&frontgfx, 86, 87, frontGetWorldName(gTribalWorld), ALIGN_TOP_CENTER);
#else
    fontUseFont(2);
    fontColour(255, 255, 255, 255, 255);
    fontPrintXY(&frontgfx, 90, 90, frontGetWorldName(gTribalWorld), ALIGN_TOP_CENTER);
#endif
    game = mainGetGame();
    if (gTribalExiting) {
        right = left = FALSE;
    } else {
        right = frontJoyDx[pausePlayer] > 32;
        left = frontJoyDx[pausePlayer] < -32;
    }
#ifdef VERSION_jpn
    world = gTribalWorld;
    // Blink the arrows when there is another world to show.
    gInventoryTimer += updateRate;
    do {
        gTribalWorld--;
        if (gTribalWorld < 0) {
            gTribalWorld = WORLD_COUNT - 1;
        }
        if (world != gTribalWorld) {
            if ((game->characters[1].unk64 & (1 << gTribalWorld)) ||
                (mainGetGameFlag(VELA) && (game->characters[0].unk64 & (1 << gTribalWorld))) ||
                (mainGetGameFlag(LUPUS) && (game->characters[2].unk64 & (1 << gTribalWorld)))) {
                if (gInventoryTimer & 0x20) {
                    camStandardOrtho(&frontgfx, &frontmtx);
                    texDPTextureX(&frontgfx, NULL, 0, 0);
                    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(&gPageArrowVertices[6]), 3, 0);
                    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(&gPageArrowTriangle), 1, TRIN_DISABLE_TEXTURE);
                    gDPPipeSync(frontgfx++);
                    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(&gPageArrowVertices[9]), 3, 0);
                    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(&gPageArrowTriangle), 1, TRIN_DISABLE_TEXTURE);
                    gDPPipeSync(frontgfx++);
                    break;
                }
            }
        }
    } while (world != gTribalWorld);
    gTribalWorld = world;
#endif
    world = gTribalWorld;
    if (left) {
        found = FALSE;
        do {
            gTribalWorld--;
            if (gTribalWorld < 0) {
                gTribalWorld = WORLD_COUNT - 1;
            }
            if ((game->characters[1].unk64 & (1 << gTribalWorld)) ||
                (mainGetGameFlag(VELA) && (game->characters[0].unk64 & (1 << gTribalWorld))) ||
                (mainGetGameFlag(LUPUS) && (game->characters[2].unk64 & (1 << gTribalWorld)))) {
                found = TRUE;
            }
        } while (!found);
        if (world != gTribalWorld) {
            amSndPlay(SOUND_MENU_MOVE, NULL);
        } else {
            amSndPlay(SOUND_MENU_BLOCKED, NULL);
        }
    }
    if (right) {
        found = FALSE;
        do {
            gTribalWorld++;
            if (gTribalWorld >= WORLD_COUNT) {
                gTribalWorld = 0;
            }
            if ((game->characters[1].unk64 & (1 << gTribalWorld)) ||
                (mainGetGameFlag(VELA) && (game->characters[0].unk64 & (1 << gTribalWorld))) ||
                (mainGetGameFlag(LUPUS) && (game->characters[2].unk64 & (1 << gTribalWorld)))) {
                found = TRUE;
            }
        } while (!found);
        if (world != gTribalWorld) {
            amSndPlay(SOUND_MENU_MOVE, NULL);
        } else {
            amSndPlay(SOUND_MENU_BLOCKED, NULL);
        }
    }
    camStandardOrtho(&frontgfx, &frontmtx);
    tribal = &currentobjects[FRONT_ITEM_TRIBAL];
    clock = &currentobjects[FRONT_ITEM_CLOCK];
    currentobjects[FRONT_ITEM_TRIBAL].trans.x_position = 13.0f;
    currentobjects[FRONT_ITEM_TRIBAL].trans.y_position = 68.0f;
    currentobjects[FRONT_ITEM_TRIBAL].frame = 0.0f;
    frontDrawObj(FRONT_ITEM_TRIBAL);
    tribal->frame = 1.0f;
    tribal->trans.x_position += 41.0f;
    frontDrawObj(FRONT_ITEM_TRIBAL);
    tribal->frame = 2.0f;
    tribal->trans.x_position += 41.0f;
    frontDrawObj(FRONT_ITEM_TRIBAL);
    scale = tribal->trans.scale;
#ifdef VERSION_jpn
    tribal->trans.x_position = -33.0f;
#else
    tribal->trans.x_position = -13.0f;
#endif
    tribal->trans.y_position = -5.0f;
    tribal->frame = 0.0f;
    tribal->trans.scale *= 0.75f;
    frontDrawObj(FRONT_ITEM_TRIBAL);
    tribal->frame = 1.0f;
    tribal->trans.x_position += 30.0f;
    frontDrawObj(FRONT_ITEM_TRIBAL);
    tribal->frame = 2.0f;
    tribal->trans.x_position += 30.0f;
    frontDrawObj(FRONT_ITEM_TRIBAL);
    tribal->trans.scale = scale;
#ifdef VERSION_jpn
    currentobjects[FRONT_ITEM_CLOCK].trans.x_position = 24.0f;
#else
    currentobjects[FRONT_ITEM_CLOCK].trans.x_position = 18.0f;
#endif
    currentobjects[FRONT_ITEM_CLOCK].trans.y_position = 28.0f;
    frontDrawObj(FRONT_ITEM_CLOCK);
    scale = clock->trans.scale;
    clock->trans.scale *= 0.75f;
#ifdef VERSION_jpn
    clock->trans.x_position = 80.0f;
#else
    clock->trans.x_position = 90.0f;
#endif
    clock->trans.y_position = -5.0f;
    frontDrawObj(FRONT_ITEM_CLOCK);
    clock->trans.scale = scale;
    regionCount = levelGetWorldRegions(gTribalWorld, regions);
    y = 136;
    for (i = 0; i < regionCount; i++) {
#ifdef VERSION_jpn
        s32 sorted;

        // The first two regions of this world are shown in reverse order.
        sorted = i;
        if (gTribalWorld == 4) {
            if (i == 0) {
                sorted = 1;
            } else if (i == 1) {
                sorted = 0;
            }
        }
#endif
        region = &game->unk334[regions[TRIBAL_REGION(i, sorted)]];
        rescuedTotal += region->unk0;
        killedTotal += region->unk1;
        remaining = tribaltable[regions[TRIBAL_REGION(i, sorted)]] - region->unk0 - region->unk1;
        remainingTotal += remaining;
        time += region->unk4;
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, 102, y, front_text[TEXT_REGION + regions[sorted]], ALIGN_TOP_RIGHT);
#else
        fontPrintXY(&frontgfx, 130, y, front_text[TEXT_REGION + regions[i]], ALIGN_TOP_RIGHT);
#endif
        sprintf(text, "%d", remaining);
        fontPrintXY(&frontgfx, TRIBAL_REMAINING_X, y, text, TRIBAL_COUNT_ALIGN);
        sprintf(text, "%d", region->unk0);
        fontPrintXY(&frontgfx, TRIBAL_RESCUED_X, y, text, TRIBAL_COUNT_ALIGN);
        sprintf(text, "%d", region->unk1);
        fontPrintXY(&frontgfx, TRIBAL_KILLED_X, y, text, TRIBAL_COUNT_ALIGN);
        frontGetHourTime(region->unk4, hours, minutes, seconds, hundredths);
#ifdef VERSION_jpn
        frontPrintFixedWidthTime(222, y, hours, minutes, seconds, ':');
#else
        sprintf(text, "%s:%s:%s", hours, minutes, seconds);
        fontPrintXY(&frontgfx, 270, y, text, ALIGN_TOP_RIGHT);
#endif
        y += 14;
    }
    if (gTribalWorld == level->unk20 && level->objectFlag != 255 && level->objectFlag != 0) {
        fontColour(0, 255, 0, 255, 255);
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, 102, y, front_text[TEXT_REGION + level->objectFlag], ALIGN_TOP_RIGHT);
#else
        fontPrintXY(&frontgfx, 130, y, front_text[TEXT_REGION + level->objectFlag], ALIGN_TOP_RIGHT);
#endif
        sprintf(text, "%d", game->tribalsLeft);
        fontPrintXY(&frontgfx, TRIBAL_REMAINING_X, y, text, TRIBAL_COUNT_ALIGN);
        sprintf(text, "%d", game->tribalsRescued);
        fontPrintXY(&frontgfx, TRIBAL_RESCUED_X, y, text, TRIBAL_COUNT_ALIGN);
        sprintf(text, "%d", game->tribalsKilled);
        fontPrintXY(&frontgfx, TRIBAL_KILLED_X, y, text, TRIBAL_COUNT_ALIGN);
        frontGetHourTime(game->unk514, hours, minutes, seconds, hundredths);
#ifdef VERSION_jpn
        frontPrintFixedWidthTime(222, y, hours, minutes, seconds, ':');
#else
        sprintf(text, "%s:%s:%s", hours, minutes, seconds);
        fontPrintXY(&frontgfx, 270, y, text, ALIGN_TOP_RIGHT);
#endif
        fontColour(255, 255, 255, 255, 255);
    }
    sprintf(text, "%d", remainingTotal);
    fontPrintXY(&frontgfx, TRIBAL_TOTALS_X, TRIBAL_TOTALS_Y, text, ALIGN_TOP_CENTER);
    sprintf(text, "%d", rescuedTotal);
    fontPrintXY(&frontgfx, TRIBAL_TOTALS_X + 41, TRIBAL_TOTALS_Y, text, ALIGN_TOP_CENTER);
    sprintf(text, "%d", killedTotal);
    fontPrintXY(&frontgfx, TRIBAL_TOTALS_X + 82, TRIBAL_TOTALS_Y, text, ALIGN_TOP_CENTER);
    frontGetHourTime(time, hours, minutes, seconds, hundredths);
#ifdef VERSION_jpn
    frontPrintFixedWidthTime(206, 87, hours, minutes, seconds, ':');
#else
    sprintf(text, "%s:%s:%s", hours, minutes, seconds);
    fontPrintXY(&frontgfx, 240, 90, text, ALIGN_TOP_RIGHT);
#endif
    if (joyGetPressed(pausePlayer) & B_BUTTON) {
        pauseSetScreen(PAUSESCREEN_MENU);
        gTribalExiting = TRUE;
    }
}

void weaponScreenSetupDpad(void) {
    s32 i;
    s32 loadedCount;
    s32 neededCount;
    s32 j;
    s32 item;
    s32 found;
    s16 loaded[DPAD_COUNT];
    s16 needed[DPAD_COUNT];
    Game *game;

    game = mainGetGame();
    loadedCount = 0;
    for (i = 0; i < DPAD_COUNT; i++) {
        item = gDpadItems[i];
        if (item != -1) {
            for (j = 0, found = FALSE; j < loadedCount;) {
                if (item == loaded[j++]) {
                    found = TRUE;
                }
            }
            if (!found) {
                loaded[loadedCount++] = item;
            }
        }
    }
    neededCount = 0;
    for (i = 0; i < DPAD_COUNT; i++) {
        item = game->unk534[i] + 10;
        gDpadItems[i] = item;
        for (j = 0, found = FALSE; j < neededCount;) {
            if (item == needed[j++]) {
                found = TRUE;
            }
        }
        if (!found) {
            needed[neededCount++] = item;
        }
    }
    stubbed_printf("In Memory : ");
    stubbed_printf("%d ");
    stubbed_printf("\n");
    stubbed_printf("Needed : ");
    stubbed_printf("%d ");
    stubbed_printf("\n");
    for (i = 0; i < loadedCount; i++) {
        item = loaded[i];
        for (j = 0, found = FALSE; j < neededCount;) {
            if (item == needed[j++]) {
                found = TRUE;
            }
        }
        if (!found) {
            stubbed_printf("Free %d\n", item);
            freeFrontEndItem(item);
        }
    }
    for (i = 0; i < neededCount; i++) {
        item = needed[i];
        for (j = 0, found = FALSE; j < loadedCount;) {
            if (item == loaded[j++]) {
                found = TRUE;
            }
        }
        if (!found) {
            stubbed_printf("Load %d\n", item);
            loadFrontEndItem(item);
        }
    }
}

void weaponScreenFreeDpad(void) {
    s32 i;
    s32 j;
    s32 item;

    stubbed_printf("**************\n");
    i = 0;
    while (i < DPAD_COUNT) {
        item = gDpadItems[i++];
        if (item != -1) {
            freeFrontEndItem(item);
            stubbed_printf("FREED %d\n", item);
            for (j = i; j < DPAD_COUNT; j++) {
                if (item == gDpadItems[j]) {
                    gDpadItems[j] = -1;
                }
            }
        }
    }
    stubbed_printf("**************\n");
}

void weaponScreenInit(void) {
    Object *playerObj;
    PausePlayer *player;
    MultiCharacter *character;

    playerObj = objGetPlayerNo(0);
    player = (PausePlayer *) playerObj->racer;
    loadFrontEndList(gWeaponLoadList);
    setupFrontEndList(gWeaponSetupList);
    character = mainGetGameCharacter(player->playerIndex, pauseScreenGetCharacterIndex(player));
    weaponScreenLoadModel(character->unk70);
    gWeaponAnimSpeed = 0.0f;
    gWeaponNextSpeed = gWeaponAnimSpeeds[character->unk70];
    gWeaponAnimDelay = 30;
    gFrameOpen = FALSE;
    if (frontGetScreenMode() & 1) {
        currentobjects[FRONT_ITEM_WEAPON].trans.x_position *= 1.33f;
    }
    gWeaponOpacity = 255;
    gDpadOpacity = 0;
    gDpadTimer = 0;
    gDpadItems[0] = -1;
    gDpadItems[1] = -1;
    gDpadItems[2] = -1;
    gDpadItems[3] = -1;
    gWeaponExiting = FALSE;
}

void weaponScreenCleanup(void) {
    Object *playerObj;
    PausePlayer *player;

    rl_weaponScreenFreeDpad();
    playerObj = objGetPlayerNo(0);
    if (playerObj != NULL) {
        player = (PausePlayer *) playerObj->racer;
        player->weapon = gWeapon;
    }
    freeFrontEndList(gWeaponLoadList);
    weaponScreenFreeModel();
}

void weaponScreenLoadModel(s32 weapon) {
    gWeaponPtr = FRONT_PTR_WEAPON + weapon;
    gWeapon = weapon;
    loadFrontEndItem(gWeaponPtr);
    currentobjects[FRONT_ITEM_WEAPON].trans.flags = gWeaponPtr;
    viFrameRateReset();
}

void weaponScreenFreeModel(void) {
    if (gWeaponPtr) {
        freeFrontEndItem(gWeaponPtr);
        gWeaponPtr = 0;
    }
}

void weaponScreenSelectNext(MultiCharacter *character) {
    s32 weapon;

    weapon = gWeapon;
    do {
        weapon++;
        if (weapon >= WEAPON_COUNT) {
            weapon = 0;
        }
    } while (!(gWeaponBits[weapon] & character->unkA.half_unsigned));
    if (weapon != gWeapon) {
        weaponScreenFreeModel();
        weaponScreenLoadModel(weapon);
    }
}

void weaponScreenSelectPrevious(MultiCharacter *character) {
    s32 weapon;

    weapon = gWeapon;
    do {
        weapon--;
        if (weapon < 0) {
            weapon = WEAPON_COUNT - 1;
        }
    } while (!(gWeaponBits[weapon] & character->unkA.half_unsigned));
    if (weapon != gWeapon) {
        weaponScreenFreeModel();
        weaponScreenLoadModel(weapon);
    }
}

void weaponScreen(s32 updateRate) {
    s32 characterIndex;
    s32 button;
    s32 oldWeapon;
    s32 pressed;
    char text[12];
    s32 weapon;
    f32 accuracy;
    MultiCharacter *character;
    PausePlayer *player;
    Object *playerObj;
    FrontObject *obj;
    ModelInstance_JFG *modInst;
    Game *game;
    ObjectSegment1 sprite;

    game = mainGetGame();
    pressed = joyGetPressed(pausePlayer);
    pauseScreenSetupDraw();
    pauseScreenSlideFrame(updateRate, FRONT_ITEM_FRAME);
    if (gWeaponPtr != 0 && gFrameOpen) {
        playerObj = objGetPlayerNo(0);
        player = (PausePlayer *) playerObj->racer;
        characterIndex = pauseScreenGetCharacterIndex(player);
        character = mainGetGameCharacter(player->playerIndex, characterIndex);
        oldWeapon = gWeapon;
        if (frontJoyDx[pausePlayer] < -32 && !gWeaponExiting) {
            weaponScreenSelectPrevious(character);
        }
        if (frontJoyDx[pausePlayer] > 32 && !gWeaponExiting) {
            weaponScreenSelectNext(character);
        }
        if (oldWeapon != gWeapon) {
            amSndPlay(SOUND_MENU_MOVE, NULL);
            gWeaponOpacity = 255;
            gDpadOpacity = 0;
            gDpadTimer = 0;
        }
        currentobjects[FRONT_ITEM_WEAPON].trans.rotation.y_rotation += updateRate << 8;
        obj = FRONT_OBJECT(gWeaponPtr);
        modInst = obj->models[0];
        if (gWeapon == 10) {
            if (obj->frame > 0.1f) {
                currentobjects[FRONT_ITEM_WEAPON].trans.rotation.z_rotation +=
                    (0x3000 - currentobjects[FRONT_ITEM_WEAPON].trans.rotation.z_rotation) >> 2;
            } else {
                currentobjects[FRONT_ITEM_WEAPON].trans.rotation.z_rotation +=
                    -currentobjects[FRONT_ITEM_WEAPON].trans.rotation.z_rotation >> 2;
            }
        } else {
            obj->triggers = 0;
            partUpdateTriggers(obj, updateRate);
            currentobjects[FRONT_ITEM_WEAPON].trans.rotation.z_rotation +=
                -currentobjects[FRONT_ITEM_WEAPON].trans.rotation.z_rotation >> 2;
        }
        if (gWeaponAnimDelay > 0) {
            if (updateRate < gWeaponAnimDelay) {
                gWeaponAnimDelay -= updateRate;
            } else {
                gWeaponAnimDelay = 0;
                gWeaponAnimSpeed = gWeaponNextSpeed;
            }
        } else if (obj->frame == 0.0f && gWeaponAnimSpeed < 0.0f) {
            gWeaponAnimDelay = mathRnd(120, 300);
            gWeaponNextSpeed = gWeaponAnimSpeeds[gWeapon];
        } else if (obj->frame == 1.0f && gWeaponAnimSpeed > 0.0f) {
            gWeaponAnimDelay = mathRnd(120, 300);
            gWeaponNextSpeed = -gWeaponAnimSpeeds[gWeapon];
        }
        if (gDpadTimer > 0) {
            gWeaponOpacity -= updateRate << 5;
            gDpadOpacity += updateRate << 5;
            if (gWeaponOpacity < 0) {
                gWeaponOpacity = 0;
            }
            if (gDpadOpacity > 255) {
                gDpadOpacity = 255;
            }
            gDpadTimer -= updateRate;
        } else if (gWeaponOpacity != 255) {
            gWeaponOpacity += updateRate << 5;
            gDpadOpacity -= updateRate << 5;
            if (gWeaponOpacity > 255) {
                gWeaponOpacity = 255;
            }
            if (gDpadOpacity < 0) {
                gDpadOpacity = 0;
            }
        }
        objAnimDframe(obj, gWeaponAnimSpeed, updateRate);
        modInst->unkA = updateRate;
        if (gWeaponOpacity > 0) {
            objtrans = gWeaponOpacity;
            frontDrawObj(FRONT_ITEM_WEAPON);
            objtrans = 255;
        }
#ifndef VERSION_jpn
        fontUseFont(2);
#endif
        fontColour(255, 255, 255, 255, 255);
        fontPrintXY(&frontgfx, 82, WEAPON_AMMO_Y, front_text[TEXT_WEAPON_AMMO], ALIGN_TOP_CENTER);
        fontPrintXY(&frontgfx, 82, WEAPON_CAPACITY_Y, front_text[TEXT_WEAPON_CAPACITY], ALIGN_TOP_CENTER);
        fontColour(255, 255, 0, 255, 255);
        weapon = gWeapon;
        sprintf(text, "%03d", character->unk14[weapon]);
        fontPrintXY(&frontgfx, 82, WEAPON_AMMO_COUNT_Y, text, ALIGN_TOP_CENTER);
        sprintf(text, "%03d", character->unk34[weapon]);
        fontPrintXY(&frontgfx, 82, WEAPON_CAPACITY_COUNT_Y, text, ALIGN_TOP_CENTER);
        fontColour(255, 255, 255, 255, 255);
        if (gWeapon == 0 || gWeapon == 1 || gWeapon == 5 || gWeapon == 2 || gWeapon == 3 || gWeapon == 7) {
            fontColour(255, 255, 255, 255, 255);
            fontPrintXY(&frontgfx, 82, WEAPON_STAT_Y, front_text[TEXT_WEAPON_ACCURACY], ALIGN_TOP_CENTER);
            fontColour(255, 255, 0, 255, 255);
            if (game->weaponHits[gWeapon] == 0) {
                accuracy = 0.0f;
            } else {
                accuracy = (100.0f * game->weaponHits[gWeapon]) / game->weaponShots[gWeapon];
            }
            sprintf(text, "%02.2f%%", &accuracy);
            fontPrintXY(&frontgfx, 82, WEAPON_STAT_COUNT_Y, text, ALIGN_TOP_CENTER);
        } else {
            fontColour(255, 255, 255, 255, 255);
            fontPrintXY(&frontgfx, 82, WEAPON_STAT_Y, front_text[TEXT_WEAPON_KILLS], ALIGN_TOP_CENTER);
            fontColour(255, 255, 0, 255, 255);
            sprintf(text, "%03d", game->weaponKills[weapon]);
            fontPrintXY(&frontgfx, 82, WEAPON_STAT_COUNT_Y, text, ALIGN_TOP_CENTER);
        }
        fontPrintXY(&frontgfx, WEAPON_INFO_X, WEAPON_INFO_Y, front_text[TEXT_WEAPON_INFO + gWeapon * 5], ALIGN_TOP_LEFT);
        fontPrintXY(&frontgfx, WEAPON_INFO_X, WEAPON_INFO_Y + WEAPON_INFO_LINE, front_text[TEXT_WEAPON_INFO + 1 + gWeapon * 5], ALIGN_TOP_LEFT);
        fontPrintXY(&frontgfx, WEAPON_INFO_X, WEAPON_INFO_Y + WEAPON_INFO_LINE * 2, front_text[TEXT_WEAPON_INFO + 2 + gWeapon * 5], ALIGN_TOP_LEFT);
        fontPrintXY(&frontgfx, WEAPON_INFO_X, WEAPON_INFO_Y + WEAPON_INFO_LINE * 3, front_text[TEXT_WEAPON_INFO + 3 + gWeapon * 5], ALIGN_TOP_LEFT);
        fontPrintXY(&frontgfx, WEAPON_INFO_X, WEAPON_INFO_Y + WEAPON_INFO_LINE * 4, front_text[TEXT_WEAPON_INFO + 4 + gWeapon * 5], ALIGN_TOP_LEFT);
        fontColour(255, 255, 255, 255, gWeaponOpacity);
        fontPrintXY(&frontgfx, 210, 38, front_text[TEXT_WEAPON_NAME + gWeapon], ALIGN_TOP_CENTER);
    }
    button = -1;
    if (!gWeaponExiting) {
        if (pressed & B_BUTTON) {
            pauseSetScreen(PAUSESCREEN_MENU);
            gWeaponExiting = TRUE;
        } else if (pressed & U_JPAD) {
            button = 0;
        } else if (pressed & R_JPAD) {
            button = 1;
        } else if (pressed & D_JPAD) {
            button = 2;
        } else if (pressed & L_JPAD) {
            button = 3;
        }
    }
    if (button >= 0 && button < DPAD_COUNT) {
        game->unk534[button] = gWeapon;
        amSndPlay(SOUND_MENU_SELECT, NULL);
        gDpadTimer = TICKS_PER_SECOND * 5;
        rl_weaponScreenSetupDpad();
    }
    if ((joyGetButtons(pausePlayer) & Z_TRIG) && !gWeaponExiting) {
        if (gDpadTimer == 0) {
            rl_weaponScreenSetupDpad();
        }
        gDpadTimer = TICKS_PER_SECOND;
    }
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_FRAME);
    frontDrawObj(FRONT_ITEM_FRAME + 1);
    frontDrawObj(FRONT_ITEM_FRAME + 2);
    frontDrawObj(FRONT_ITEM_FRAME + 3);
    camSetFOV(52.0f, TRUE);
    if (gFrameOpen && gDpadOpacity > 0) {
        camStandardOrtho(&frontgfx, &frontmtx);
        sprSetTextureFilter(0);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, gDpadOpacity);
        sprite.trans.rotation.y_rotation = 0;
        sprite.trans.rotation.x_rotation = 0;
        sprite.trans.rotation.z_rotation = 0;
        sprite.trans.scale = 1.0f;
        sprite.trans.z_position = 1.0f;
        sprite.unk28 = 0.0f;
        sprite.trans.x_position = 46.0f;
        sprite.trans.y_position = 40.0f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite, (Sprite *) frontendptrs[FRONT_PTR_DPAD], 0, 255);
        sprite.trans.x_position = 46.0f;
        sprite.trans.y_position = 70.0f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite, (Sprite *) frontendptrs[gDpadItems[0]], 0, 255);
        sprite.trans.x_position = 80.0f;
        sprite.trans.y_position = 40.0f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite, (Sprite *) frontendptrs[gDpadItems[1]], 0, 255);
        sprite.trans.x_position = 46.0f;
        sprite.trans.y_position = 10.0f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite, (Sprite *) frontendptrs[gDpadItems[2]], 0, 255);
        sprite.trans.x_position = 12.0f;
        sprite.trans.y_position = 40.0f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite, (Sprite *) frontendptrs[gDpadItems[3]], 0, 255);
        sprSetTextureFilter(0);
        gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    }
}

s32 pauseScreenGetCharacterIndex(PausePlayer *player) {
    s32 character;

    character = player->character & 3;
    if (character == 3) {
        return mainGetGame()->characters[3].unk4.lower5 & 3;
    }
    return character;
}

void menuScreenInit(void) {
    s32 i;
    s32 character;
    Object *playerObj;
    PausePlayer *player;
    s32 loaded;
    FrontObject *obj;
    FrontObjectHeader *header;
    LevelObjectEntryCommon entry;

    loaded = runlinkIsModuleLoaded(MODULE_LIGHT_FX);
    playerObj = objGetPlayerNo(0);
    player = (PausePlayer *) playerObj->racer;
    character = pauseScreenGetCharacterIndex(player);
    if (player->character & 4) {
        gCharacterPtr = FRONT_PTR_CHARACTER_ALT + character;
    } else {
        gCharacterPtr = FRONT_PTR_CHARACTER + character;
    }
    D_overlay_18_00006CFC = 0;
    D_overlay_18_00006D00 = 0;
    loadFrontEndItem(gCharacterPtr);
    loadFrontEndList(gMenuLoadList);
    setupFrontEndList(gMenuSetupList);
    obj = FRONT_OBJECT(101);
    obj->modelIndex = 0;
    currentobjects[FRONT_ITEM_CHARACTER].trans.flags = gCharacterPtr;
    currentobjects[FRONT_ITEM_CHARACTER].trans.scale = gCharacterScales[character];
    obj = FRONT_OBJECT(gCharacterPtr);
    if (obj->lighting != NULL) {
        lightSetObjectLight(obj->lighting->lights, obj->header->lightMin * 255.0f, obj->header->lightMax * 255.0f,
                            obj->header->lightPitch, obj->header->lightYaw, obj->header->lightShift);
        obj->unkA1 = 1;
    }
    obj->unk8C = 0;
    entry.objectID = 432;
    entry.size = 10;
    entry.x = 0;
    entry.y = 0;
    entry.z = 0;
    for (i = 0; i < MENU_OPTION_COUNT; i++) {
        gMenuIcons[i] = (FrontObject *) objSetupObject(&entry, 0);
        gMenuIcons[i]->modelIndex = i & 1;
        gMenuIconOffsets[i] = 0.0f;
        gMenuOptions[i].opacity = 0;
    }
    if (!loaded) {
        runlinkFreeCode(MODULE_LIGHT_FX);
    }
    gMenuOption = 0;
    gMenuSelected = -1;
    gPodiumSpeed = 0.01f;
    gMenuSpread = 0.0f;
    gNextCharacter = -1;
    gCharacterNamesOpacity = 0;
    gCharacterOpacity = 255;
    gCharacterFreed = FALSE;
    gCharacterChanged = FALSE;
    gPodiumAngle = currentobjects[FRONT_ITEM_CHARACTER].trans.rotation.y_rotation;
    gSparkles = (Sparkle *) mmAlloc(SPARKLE_COUNT * sizeof(Sparkle), COLOUR_TAG_WHITE);
    for (i = 0; i < SPARKLE_COUNT; i++) {
        gSparkles[i].timer = -1;
    }
    gSaveTimer = 0;
#ifdef VERSION_jpn
    D_800FDEF0 = FALSE;
#else
    gSavedTextTimer = 0;
#endif
    gMenuExiting = FALSE;
}

void menuScreenCleanup(void) {
    s32 i;

    freeFrontEndItem(gCharacterPtr);
    freeFrontEndList(gMenuLoadList);
    for (i = 0; i < MENU_OPTION_COUNT; i++) {
        objFreeObject(gMenuIcons[i]);
    }
    objDoFrees();
    mmFree(gSparkles);
}

void menuScreen(s32 updateRate) {
    Object *playerObj;
    PausePlayer *player;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    s32 i;
    FrontObject *obj;
    s32 flags;
    s16 *list;
    s32 oldOption;
    Sparkle *sparkle;
    s32 frame;
    s32 x1;
    s32 x2;
    s32 alpha;
    s32 character;
    s32 spawned;
    MenuOption *option;
    s32 previous;
    s32 next;
    s32 frames[3];
    f32 updateRateF;
    char text[140];
    ObjectSegment1 sprite;
    f32 *gun;
    DrawTexture button[2];
    MultiCharacter *gameCharacter;
    FrontObject *gunObj;
    ModelInstance_JFG *gunInst;
    s32 level;
    s32 setup;
    s32 start;

    player = (PausePlayer *) objGetPlayerNo(0)->racer;
    updateRateF = updateRate;
    flags = player->character & 4;
    if (flags) {
        character = gCharacterPtr - FRONT_PTR_CHARACTER_ALT;
    } else {
        character = gCharacterPtr - FRONT_PTR_CHARACTER;
    }
    previous = rl_frontGetSelectableCharacter(character, -1);
    next = rl_frontGetSelectableCharacter(character, 1);
    if (gNextCharacter != -1) {
        gCharacterOpacity -= updateRate << 3;
        if (gCharacterOpacity <= 0) {
            gCharacterOpacity = 0;
            if (!gCharacterFreed) {
                freeFrontEndItem(gCharacterPtr);
                gCharacterFreed = TRUE;
            } else {
                player->character = gNextCharacter | flags;
                mainGetGame()->unk0 = player->character;
                if (flags) {
                    gCharacterPtr = FRONT_PTR_CHARACTER_ALT + gNextCharacter;
                } else {
                    gCharacterPtr = FRONT_PTR_CHARACTER + gNextCharacter;
                }
                loadFrontEndItem(gCharacterPtr);
                gCharacterFreed = FALSE;
                currentobjects[FRONT_ITEM_CHARACTER].trans.flags = gCharacterPtr;
                currentobjects[FRONT_ITEM_CHARACTER].trans.scale = gCharacterScales[gNextCharacter & 3];
                obj = FRONT_OBJECT(gCharacterPtr);
                if (obj->lighting != NULL) {
                    lightSetObjectLight(obj->lighting->lights, obj->header->lightMin * 255.0f,
                                        obj->header->lightMax * 255.0f, obj->header->lightPitch, obj->header->lightYaw,
                                        obj->header->lightShift);
                    obj->unkA1 = 1;
                }
                obj->unk8C = 0;
                gNextCharacter = -1;
            }
        }
    } else {
        gCharacterOpacity += updateRate << 3;
        if (gCharacterOpacity > 255) {
            gCharacterOpacity = 255;
        }
        if (gCharacterSelect) {
            if (flags) {
                character = gCharacterPtr - FRONT_PTR_CHARACTER_ALT;
            } else {
                character = gCharacterPtr - FRONT_PTR_CHARACTER;
            }
            if (frontJoyDx[pausePlayer] < -32) {
                character = previous;
                gNextCharacter = character;
                amSndPlay(SOUND_CHARACTER_CHANGE, NULL);
            } else if (frontJoyDx[pausePlayer] > 32) {
                character = next;
                gNextCharacter = character;
                amSndPlay(SOUND_CHARACTER_CHANGE, NULL);
            }
        }
    }
    if (gCharacterSelect) {
        obj = FRONT_OBJECT(FRONT_PTR_PODIUM);
        if (obj->frame >= 0.98f) {
            gCharacterNamesOpacity += updateRate << 2;
            if (gCharacterNamesOpacity > 255) {
                gCharacterNamesOpacity = 255;
            }
        }
    } else {
        gCharacterNamesOpacity -= updateRate << 2;
        if (gCharacterNamesOpacity < 0) {
            gCharacterNamesOpacity = 0;
        }
        if (gMenuSelected == -1 && gSaveTimer == 0) {
            oldOption = gMenuOption;
            if (frontJoyDy[pausePlayer] < -32 && !gMenuExiting) {
                if (gMenuOption == 6) {
                    if (mainGetGameFlag(100)) {
                        gMenuOption = 3;
                    } else {
                        gMenuOption = 1;
                    }
                } else if (gMenuOption == 5 && !mainGetGameFlag(JETPACK)) {
                    gMenuOption = 0;
                } else {
                    gMenuOption += 2;
                }
            }
            if (frontJoyDy[pausePlayer] > 32 && !gMenuExiting) {
                if (gMenuOption == 1) {
                    gMenuOption = 6;
                } else if (gMenuOption == 3 && mainGetGameFlag(100)) {
                    gMenuOption = 6;
                } else if (gMenuOption == 0 && !mainGetGameFlag(JETPACK)) {
                    gMenuOption = 5;
                } else {
                    gMenuOption -= 2;
                }
            }
            if (frontJoyDx[pausePlayer] < -32 && !gMenuExiting) {
                if (gMenuOption == 0 && !mainGetGameFlag(JETPACK)) {
                    gMenuOption = 6;
                } else if (gMenuOption == 2 && mainGetGameFlag(100)) {
                    gMenuOption = 0;
                } else {
                    gMenuOption--;
                }
            }
            if (frontJoyDx[pausePlayer] > 32 && !gMenuExiting) {
                if (gMenuOption == 6 && !mainGetGameFlag(JETPACK)) {
                    gMenuOption = 0;
                } else if (gMenuOption == 0 && mainGetGameFlag(100)) {
                    gMenuOption = 2;
                } else {
                    gMenuOption++;
                }
            }
            if (gMenuOption < 0) {
                gMenuOption = MENU_OPTION_COUNT - 1;
            }
            if (gMenuOption >= MENU_OPTION_COUNT) {
                gMenuOption = 0;
            }
            if (oldOption != gMenuOption) {
                amSndPlay(SOUND_MENU_MOVE, NULL);
                D_overlay_18_00006D00 = 255;
                D_overlay_18_00006CFC = 0;
            }
        }
    }
    pauseScreenSetupDraw();
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_BACKGROUND);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    if (gCharacterPtr == FRONT_PTR_CHARACTER + 2 || gCharacterPtr == FRONT_PTR_CHARACTER_ALT + 2) {
        currentobjects[FRONT_ITEM_CHARACTER].trans.rotation.y_rotation = -0x8000;
    } else {
        currentobjects[FRONT_ITEM_CHARACTER].trans.rotation.y_rotation += updateRate << 7;
        gPodiumAngle = currentobjects[FRONT_ITEM_CHARACTER].trans.rotation.y_rotation;
    }
    obj = FRONT_OBJECT(FRONT_PTR_PODIUM);
    modInst = obj->models[0];
    modInst->unkA = updateRate;
    objAnimDframe(obj, gPodiumSpeed, updateRateF);
    if (gMenuSelected != -1) {
        if ((joyGetPressed(pausePlayer) & A_BUTTON) && !gMenuExiting) {
            gMenuTimer = 0;
        }
        if (updateRate < gMenuTimer) {
            gMenuTimer -= updateRate;
        } else if (gMenuTimer != -100) {
            pauseSetScreen(gMenuOptions[gMenuSelected].screen);
            gMenuTimer = -100;
        }
    }
    if ((joyGetPressed(pausePlayer) & A_BUTTON) && gMenuSelected == -1 && gSaveTimer == 0 && !gMenuExiting) {
        if (!gCharacterSelect) {
            amSndPlay(SOUND_MENU_SELECT, NULL);
        }
        if (gMenuOption == 0) {
            gCharacterSelect = TRUE;
        } else {
            gPodiumSpeed = -gPodiumSpeed;
            gMenuSelected = gMenuOption;
            gMenuTimer = TICKS_PER_SECOND;
        }
    }
    if (gMenuSelected != -1) {
        for (i = 0; i < updateRate; i++) {
            gMenuSpread += (22.0f - gMenuSpread) * 0.125f;
        }
    }
    option = gMenuOptions;
    for (i = 0; i < MENU_OPTION_COUNT; i++) {
        if (i == gMenuOption) {
            frame = 0x100;
            if (obj->frame > 0.98f) {
                option->opacity += updateRate << MENU_FADE_SHIFT;
                if (option->opacity > 255) {
                    option->opacity = 255;
                }
            }
        } else {
            frame = 0;
            option->opacity -= updateRate << MENU_FADE_SHIFT;
            if (option->opacity < 0) {
                option->opacity = 0;
            }
        }
        modSetTextureFrame(modInst, gMenuOptionTextures[i], frame);
        option++;
    }
    frames[0] = gCharacterFrames[previous] << 8;
    frames[1] = gCharacterFrames[next] << 8;
    if (gCharacterSelect) {
        frames[0] += 0x100;
        frames[1] += 0x100;
        frames[2] = 0x100;
    } else {
        frames[2] = 0;
    }
    for (i = 0; i < 3; i++) {
        modSetTextureFrame(modInst, gCharacterTextures[i], frames[i]);
    }
    list = gPodiumTiltList;
    *list++ = 0x2008, *list++ = gPodiumAngle;
    *list++ = 0x200E, *list++ = gPodiumAngle;
    if (!mainGetGameFlag(JETPACK)) {
        *list++ = 0x203E, *list++ = 0x4000;
    }
    if (mainGetGameFlag(100)) {
        *list++ = 0x201A, *list++ = 0x4000;
    }
    if (gMenuSelected != -1) {
        *list++ = (gMenuSelected * 6 + 0x14) | 0x2000;
        *list++ = 0;
    }
    *list = 0x1000;
    frontDrawObj(FRONT_ITEM_PODIUM);
    if (!gCharacterFreed) {
        obj = FRONT_OBJECT(gCharacterPtr);
        modInst = obj->models[0];
        modInst->unkA = updateRate;
        model = modInst->objModel;
        objAnimDframe(obj, gCharacterAnimSpeeds[character][obj->animIndex], updateRateF);
        if (obj->frame == 1.0f) {
            objAnimSetMove(obj, mathRnd(0, 2), 0.0f);
        }
        modInst->unkA = updateRate;
        modGenAnimMatrices(modInst, model, (Object *) obj, 1.0f, 0.0f);
        lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
        if (gCharacterPtr != FRONT_PTR_CHARACTER + 2 && gCharacterPtr != FRONT_PTR_CHARACTER_ALT + 2) {
            gunObj = obj->attachments->objects[0];
            gunInst = gunObj->models[0];
            gunInst->unkA = updateRate;
            gun = obj->gunMatrix;
            objMakeGunMtx(obj, modInst, model, 0, gun, &gun[16], &gun[17], &gun[18]);
            if (gCharacterPtr == FRONT_PTR_CHARACTER + 1 || gCharacterPtr == FRONT_PTR_CHARACTER_ALT + 1) {
                if (model->unk2D != 0) {
                    gun[12] = modInst->unk68[0].x;
                    gun[13] = modInst->unk68[0].y;
                    gun[14] = modInst->unk68[0].z;
                }
            }
        }
        modInst->unkA = 0;
        objtrans = gCharacterOpacity;
        frontDrawObj(FRONT_ITEM_CHARACTER);
        objtrans = 255;
    }
    spawned = 0;
    sprite.trans.rotation.y_rotation = 0;
    sprite.trans.rotation.x_rotation = 0;
    sprite.unk28 = 0.0f;
    for (i = 0, sparkle = gSparkles; i < SPARKLE_COUNT; i++, sparkle++) {
        if (spawned <= 0 && sparkle->timer < 0 && gCharacterOpacity != 255) {
            sparkle->timer = 0;
            sparkle->colour = gSparkleColours[mathRnd(0, 5)];
            sparkle->x = mathRnd(-30, 30);
            sparkle->y = 74;
            sparkle->z = mathRnd(-40, 20);
            sparkle->velY = mathRnd(-2, -1);
            sparkle->scale = mathRnd(0, 100) * 0.01f + 0.4f;
            sparkle->angle = mathRnd(-0x8000, 0x8000);
            sparkle->spin = mathRnd(-0x200, 0x200);
            sparkle->life = mathRnd(0, 2) + 20;
            sparkle->fade = mathRnd(5, 10);
            spawned++;
        }
        if (sparkle->timer >= 0) {
            sparkle->timer += updateRate;
            sparkle->y += sparkle->velY * updateRate;
            sparkle->angle += sparkle->spin * updateRate;
            if (sparkle->timer > sparkle->life) {
                alpha = sparkle->colour & 0xFF;
                alpha -= sparkle->fade * updateRate;
                if (alpha < 0) {
                    sparkle->timer = -1;
                    alpha = 0;
                }
                sparkle->colour &= ~0xFF;
                sparkle->colour |= alpha;
            }
            sprite.trans.x_position = sparkle->x;
            sprite.trans.y_position = sparkle->y;
            sprite.trans.z_position = sparkle->z;
            sprite.trans.rotation.z_rotation = sparkle->angle;
            sprite.trans.scale = sparkle->scale;
            sprSetIA2ColOverride(255, 255, 255, (sparkle->colour >> 24) & 0xFF, (sparkle->colour >> 16) & 0xFF,
                                 (sparkle->colour >> 8) & 0xFF);
            camDoSprite(&frontgfx, &frontmtx, &frontvtx, &sprite, (Sprite *) frontendptrs[FRONT_PTR_SPARKLE], 6,
                        sparkle->colour & 0xFF);
            sprClearIA2ColOverride();
        }
    }
    if (mainGetGameFlag(JETPACK)) {
        menuScreenDrawIcon(7, updateRate);
    }
    if (!mainGetGameFlag(100)) {
        menuScreenDrawIcon(1, updateRate);
    }
    menuScreenDrawIcon(0, updateRate);
    for (i = 2; i < 7; i++) {
        menuScreenDrawIcon(i, updateRate);
    }
#ifndef VERSION_jpn
    fontUseFont(2);
#endif
    if (gMenuSelected == -1) {
        for (i = 0, option = gMenuOptions; i < MENU_OPTION_COUNT; i++, option++) {
            if (option->opacity > 0) {
                fontColour(0, 0, 128, 255, option->opacity);
                fontPrintXY(&frontgfx, 160, MENU_TEXT_Y, front_text[option->text], ALIGN_TOP_CENTER);
            }
        }
    }
    if (gCharacterNamesOpacity > 0) {
        fontColour(0, 0, 128, 255, gCharacterNamesOpacity);
        if (viGetVideoMode() & 1) {
            x1 = 109;
            x2 = 211;
        } else {
            x1 = 86;
            x2 = 234;
        }
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, x1 - 11, 186, front_text[TEXT_CHARACTER_NAME + previous], ALIGN_TOP_CENTER);
        fontPrintXY(&frontgfx, x2 + 12, 186, front_text[TEXT_CHARACTER_NAME + next], ALIGN_TOP_CENTER);
#else
        fontPrintXY(&frontgfx, x1, 186, front_text[TEXT_CHARACTER_NAME + previous], ALIGN_TOP_RIGHT);
        fontPrintXY(&frontgfx, x2, 186, front_text[TEXT_CHARACTER_NAME + next], ALIGN_TOP_LEFT);
#endif
    }
    if (gSaveTimer == -1) {
        gSaveTimer = 0;
    }
#ifdef VERSION_jpn
    if ((joyGetPressed(pausePlayer) & Z_TRIG) && gSaveTimer == 0 && !D_800FDEF0 && !gCharacterSelect &&
        gMenuSelected == -1) {
        gSaveTimer = 20;
    }
#else
    if ((joyGetPressed(pausePlayer) & Z_TRIG) && gSaveTimer == 0 && gSavedTextTimer == 0 && !gCharacterSelect) {
        gSaveTimer = 20;
        gSavedTextTimer = 60;
    }
#endif
    if (gSaveTimer > 0) {
        gSaveTimer -= updateRate;
        if (gSaveTimer <= 0) {
            mainSaveGame(mainGetGame()->saveFileNum);
            gSaveTimer = -1;
        }
    }
    if (gCharacterSelect) {
        gSaveTextOpacity -= updateRate << 2;
        if (gSaveTextOpacity < 0) {
            gSaveTextOpacity = 0;
        }
    } else {
        gSaveTextOpacity += updateRate << 2;
        if (gSaveTextOpacity > 255) {
            gSaveTextOpacity = 255;
        }
    }
#ifdef VERSION_jpn
    if (!D_800FDEF0) {
#else
    if (gSavedTextTimer == 0) {
#endif
        fontColour(255, 255, 255, 255, gSaveTextOpacity);
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, 138, 191, front_text[TEXT_SAVE], ALIGN_TOP_LEFT);
#elif defined(VERSION_pal)
        fontPrintXY(&frontgfx, 140, 194, front_text[TEXT_SAVE], ALIGN_TOP_LEFT);
#else
        fontPrintXY(&frontgfx, 170, 194, front_text[TEXT_SAVE], ALIGN_TOP_CENTER);
#endif
        button[0].texture = (TextureHeader *) frontendptrs[FRONT_PTR_BUTTON];
        button[1].texture = NULL;
        button[0].frameOffset = 0;
        button[0].xOffset = -8;
        button[0].yOffset = -8;
#ifdef VERSION_jpn
        rcpTileWrite(&frontgfx, button, 128, 198, 255, 255, 255, gSaveTextOpacity);
#else
        rcpTileWrite(&frontgfx, button, 130, 198, 255, 255, 255, gSaveTextOpacity);
#endif
    } else {
#ifdef VERSION_jpn
        fontColour(255, 255, 255, 255, gSaveTextOpacity);
        fontPrintXY(&frontgfx, 160, 192, front_text[TEXT_SAVED], ALIGN_TOP_CENTER);
#else
        gSavedTextTimer -= updateRate;
        if (gSavedTextTimer <= 0) {
            gSavedTextTimer = 1;
        }
        fontColour(255, 255, 255, 255, gSaveTextOpacity);
        fontPrintXY(&frontgfx, 160, 194, front_text[TEXT_SAVED], ALIGN_TOP_CENTER);
#endif
    }
    if ((joyGetPressed(pausePlayer) & (B_BUTTON | START_BUTTON)) && !gMenuExiting) {
        if (gCharacterSelect) {
            gCharacterSelect = FALSE;
        } else if (gNextCharacter == -1) {
            gMenuExiting = TRUE;
            if (pauseGetPauseCharacter() != player->character) {
                gameCharacter = mainGetGameCharacter(player->playerIndex, player->character);
                amTuneStop();
                if (levelGetRegionNo(gameCharacter->unk74.upper11)) {
                    gameCharacter->unk4.lower5 = 0;
                }
                level = gameCharacter->unk74.upper11;
                setup = gameCharacter->unk74.lower5;
                start = gameCharacter->unk4.lower5;
                mainValidateRestart(&level, &setup, &start);
                gameCharacter->unk74.upper11 = level;
                gameCharacter->unk74.lower5 = setup;
                gameCharacter->unk4.lower5 = start;
                pauseSetNewLevel(gameCharacter->unk74.upper11, player->character, gameCharacter->unk74.lower5, 0x10);
                gCharacterChanged = TRUE;
                player->character = pauseGetPauseCharacter();
            } else if (!gCharacterChanged) {
                pauseSetScreen(PAUSESCREEN_EXIT);
            }
        }
    }
}

s32 frontGetSelectableCharacter(s32 character, s32 direction) {
    do {
        character += direction;
        if (character < 0) {
            character = 2;
        }
        if (character >= 3) {
            character = 0;
        }
    } while (!mainGetGameFlag(character) || mainGetGameFlag(DISABLE_VELA_SELECT + character));
    return character;
}

void menuScreenDrawIcon(s32 option, s32 updateRate) {
    FrontObject *podium;
    FrontObject *icon;
    s32 i;
    ModelInstance_JFG *podiumInst;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    u32 *offsets;
    f32 *joint;
#ifndef VERSION_jpn
    ObjectModel_JFG *podiumModel;
    s32 k;
    Vec3f position;
#endif
    Matrix mtx;
#ifdef VERSION_jpn
    ObjectModel_JFG *podiumModel;
#endif
    f32 target;
    s32 shade;
#ifndef VERSION_jpn
    s32 j;
#endif

    podium = FRONT_OBJECT(FRONT_PTR_PODIUM);
    podiumInst = podium->models[0];
    podiumModel = podiumInst->objModel;
    joint = &podiumInst->unk10[podiumInst->unkB][podiumModel->unk30[option].matrixIndex * 16];
    if (option == gMenuSelected) {
        target = 15.0f;
    } else if (option == gMenuOption) {
        target = 30.0f;
    } else {
        target = 0.0f;
    }
    for (i = 0; i < updateRate; i++) {
        gMenuIconOffsets[option] += (target - gMenuIconOffsets[option]) * 0.125f;
    }
    for (i = 0; i < 16; i++) {
        if (i == 15) {
            ((f32 *) mtx)[i] = 1.0f;
        } else if ((i & 3) == 3) {
            ((f32 *) mtx)[i] = 0.0f;
        } else {
            ((f32 *) mtx)[i] = joint[i];
        }
    }
    icon = gMenuIcons[option];
    modInst = icon->models[icon->modelIndex];
    model = modInst->objModel;
    if (modInst != NULL) {
        modSetTextureFrame(modInst, 0, gMenuOptions[option].frame << 8);
        if (option == gMenuOption) {
            shade = 255;
        } else {
            shade = 98;
        }
        for (i = 0; i < model->numberOfVertices; i++) {
            modInst->unk4[i].r = shade;
            modInst->unk4[i].g = shade;
            modInst->unk4[i].b = shade;
        }
        modInst->unkA = updateRate;
        if (modInst->unkA != 0) {
            lightObject(icon, modInst, podium->lighting, (f32 *) mtx);
            if (modInst->objModel->unk11 != 0) {
                objAnimTextures(podium, modInst->objModel, modInst, modInst->unkA);
            }
            modInst->unkA = 0;
        }
        if (modInst->objModel->unk11 != 0) {
            offsets = (u32 *) modInst->unk78[modInst->unkB];
        } else {
            offsets = NullTextureOffsets;
        }
        mtx[3][0] = podiumInst->unk68[option].x;
        mtx[3][1] = podiumInst->unk68[option].y;
        mtx[3][2] = podiumInst->unk68[option].z + gMenuIconOffsets[option];
        if (option == gMenuSelected) {
            if (option & 1) {
                mtx[3][0] -= gMenuSpread;
            } else {
                mtx[3][0] += gMenuSpread;
            }
        }
        matrixScale(0.9f, 0.9f, 0.9f, mtx);
        camPushFloatModelMtx(&frontgfx, &frontmtx, mtx);
        gSPDmaOffsets(frontgfx++, OS_K0_TO_PHYSICAL(modInst->unk10[modInst->unkB]), OS_K0_TO_PHYSICAL(modInst->unk4));
        gSPLoadTextureOffsets(frontgfx++, OS_K0_TO_PHYSICAL(offsets), NUM_TEXTURE_OFFSETS);
        gSPDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(modInst->objModel->unk74));
        gSPDmaOffsets(frontgfx++, 0, 0);
        camRestoreModelMtx(&frontgfx);
        texDPInit(&frontgfx);
    }
}

s16 *frontMenuPodiumGetTiltList(void) {
    return gPodiumTiltList;
}

void pauseScreenSlideFrame(f32 updateRate, s32 item) {
    s32 i;
    s32 j;
    s32 value;
    f32 move;
    FrontObject *obj;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelTextureState *state;
    s16 *offsets;
    TextureHeader *texture;
    FrontEndObject *left;
    FrontEndObject *right;
    FrontEndObject *top;
    FrontEndObject *bottom;

    if (!gFrameOpen) {
        move = updateRate * 10.0f;
        left = &currentobjects[item];
        right = &currentobjects[item + 1];
        top = &currentobjects[item + 2];
        bottom = &currentobjects[item + 3];
        left->trans.x_position += move;
        if (left->trans.x_position > 0.0f) {
            left->trans.x_position = 0.0f;
        }
        right->trans.x_position -= move;
        if (right->trans.x_position < 0.0f) {
            right->trans.x_position = 0.0f;
            top->trans.y_position += move;
            if (top->trans.y_position > 0.0f) {
                top->trans.y_position = 0.0f;
            }
            bottom->trans.y_position -= move;
            if (bottom->trans.y_position < 0.0f) {
                bottom->trans.y_position = 0.0f;
                gFrameOpen = TRUE;
            }
        }
    }
    if (gFrameOpen) {
        for (i = 0; i < 4; i++) {
            obj = FRONT_OBJECT(currentobjects[i + item].trans.flags);
            modInst = obj->models[0];
            model = modInst->objModel;
            state = modInst->unk74;
            offsets = modInst->unk78[modInst->unkB];
            for (j = 0; j < model->unk2C; j++) {
                value = state->unk4 & 0xFF;
                texture = model->textures[value].texture;
                if (texture->flags & 0x10000) {
                    value = 0x100;
                    state->unk0 = value;
                    if (state->unk2 >= 0) {
                        value += 0x100;
                        if (value >= texture->numOfTextures) {
                            value -= 0x100;
                        }
                        state->unk2 = value;
                    }
                }
                *offsets++ = (state->unk0 >> 8) * texture->textureSize;
                value = state->unk2;
                if (value >= 0) {
                    *offsets++ = (value >> 8) * texture->textureSize;
                }
                state++;
            }
        }
    }
}

void healthScreenInit(void) {
    Object *playerObj;
    PausePlayer *player;
    s32 character;

    loadFrontEndList(gHealthLoadList);
    setupFrontEndList(gHealthSetupList);
    gFrameOpen = FALSE;
    objAnimSetMove(FRONT_OBJECT(FRONT_PTR_HEALTH_CELLS), 0, 0.0f);
    objAnimSetMove(FRONT_OBJECT(FRONT_PTR_HEALTH_BARS), 0, 0.0f);
    playerObj = objGetPlayerNo(0);
    player = (PausePlayer *) playerObj->racer;
    character = pauseScreenGetCharacterIndex(player);
    loadFrontEndList(&gHealthBadgeLists[character * 3]);
    currentobjects[FRONT_ITEM_BADGE].trans.flags = gHealthBadgeLists[character * 3 + 1];
    currentobjects[FRONT_ITEM_BACKGROUND].trans.flags = 143;
    gHealthTimer = 0;
    gHealthCellsShown = 0;
    gHealthBarsShown = 0;
}

void healthScreenCleanup(void) {
    Object *playerObj;
    PausePlayer *player;
    s32 character;

    playerObj = objGetPlayerNo(0);
    player = (PausePlayer *) playerObj->racer;
    character = pauseScreenGetCharacterIndex(player);
    freeFrontEndList(gHealthLoadList);
    freeFrontEndList(&gHealthBadgeLists[character * 3]);
}

void healthScreen(s32 updateRate) {
    s32 i;
    s32 health;
    s32 character;
    s32 cellCount;
    s32 cellsShown;
    s32 barsShown;
    PausePlayer *player;
    MultiCharacter *gameCharacter;
    FrontObject *obj;
    ModelInstance_JFG *modInst;
    s32 cells;
    s32 bars;
    char text[76];

    pauseScreenSetupDraw();
    player = (PausePlayer *) objGetPlayerNo(0)->racer;
    character = pauseScreenGetCharacterIndex(player);
    gameCharacter = mainGetGameCharacter(player->playerIndex, character);
    health = gameCharacter->unk0 >> 8;
    cellCount = gameCharacter->unk2;
    currentobjects[FRONT_ITEM_HEALTH_CELLS].trans.rotation.y_rotation += updateRate << 8;
    currentobjects[FRONT_ITEM_HEALTH_BARS].trans.rotation.y_rotation -= updateRate << 8;
    obj = FRONT_OBJECT(FRONT_PTR_HEALTH_BARS);
    modInst = obj->models[0];
    modInst->unkA = updateRate;
    cells = health % (cellCount + 1);
    bars = health / (cellCount + 1);
    cellsShown = cells;
    barsShown = bars;
    if (gHealthTimer < 360) {
        if (cells == 0 && gHealthTimer < 240) {
            gHealthTimer = 240;
        } else {
            gHealthTimer += updateRate;
        }
    }
    if (cells != gHealthCellsShown) {
        i = gHealthTimer;
        i /= 12;
        if (i < cells) {
            cellsShown = i;
        } else {
            gHealthTimer = 240;
        }
    }
    if (gHealthCellsShown < cellsShown) {
        amSndPlay(SOUND_MENU_MOVE, NULL);
    }
    gHealthCellsShown = cellsShown;
    if (gHealthTimer > 240) {
        i = gHealthTimer - 240;
        if (bars != gHealthBarsShown) {
            i /= 12;
            if (i < bars) {
                barsShown = i;
            }
        }
        if (barsShown == bars) {
            gHealthTimer = 480;
        }
    } else {
        barsShown = 0;
    }
    if (gHealthBarsShown < barsShown) {
        amSndPlay(SOUND_HEALTH_BAR, NULL);
    }
    gHealthBarsShown = barsShown;
    modSetTextureFrame(modInst, 0, (4 - barsShown) << 8);
    for (i = 0; i < 4; i++) {
        if (barsShown != 0) {
            modSetTextureFrame(modInst, gHealthBarTextures[i], 0);
            barsShown--;
        } else {
            modSetTextureFrame(modInst, gHealthBarTextures[i], 0x100);
        }
    }
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_HEALTH_CELLS);
    obj = FRONT_OBJECT(FRONT_PTR_HEALTH_CELLS);
    modInst = obj->models[0];
    modInst->unkA = updateRate;
    for (i = 0; i < 6; i++) {
        if (cellsShown != 0) {
            cellsShown--;
            modSetTextureFrame(modInst, i, 0);
        } else {
            modSetTextureFrame(modInst, i, 0x100);
        }
    }
    for (i = 6; i < cellCount; i++) {
        obj->modelIndex++;
        modInst = obj->models[obj->modelIndex];
        if (cellsShown != 0) {
            cellsShown--;
            modSetTextureFrame(modInst, 0, 0);
        } else {
            modSetTextureFrame(modInst, 0, 0x100);
        }
        frontDrawObj(FRONT_ITEM_HEALTH_CELLS);
    }
    obj->modelIndex = 0;
    frontDrawObj(FRONT_ITEM_HEALTH_BARS);
    frontDrawObj(FRONT_ITEM_BACKGROUND);
    frontCharBadge(TRUE, gHealthTimer > 360, updateRate);
#ifdef VERSION_jpn
    fontColour(255, 255, 255, 255, 255);
#else
    fontUseFont(2);
    fontColour(255, 255, 255, 255, 255);
    fontPrintXY(&frontgfx, 44, 160, front_text[TEXT_HEALTH_NAME + character], ALIGN_TOP_LEFT);
#endif
    fontColour(255, 255, 0, 255, 255);
    i = health / 8;
    if (i > 7) {
        i = 7;
    }
#ifdef VERSION_jpn
    sprintf(text, "%s", front_text[TEXT_HEALTH_NAME + character]);
    fontPrintXY(&frontgfx, 107, 152, text, ALIGN_TOP_CENTER);
    sprintf(text, "%s", front_text[TEXT_HEALTH_STATE + i]);
    fontPrintXY(&frontgfx, 107, 170, text, ALIGN_TOP_CENTER);
    sprintf(text, "(%d/%d)", health, cellCount * 5 + 4);
    fontPrintXY(&frontgfx, 107, 188, text, ALIGN_TOP_CENTER);
#else
    sprintf(text, "%s    (%d/%d)", front_text[TEXT_HEALTH_STATE + i], health, cellCount * 5 + 4);
    fontPrintXY(&frontgfx, 62, 175, text, ALIGN_TOP_LEFT);
#endif
    if (joyGetPressed(pausePlayer) & B_BUTTON) {
        pauseSetScreen(PAUSESCREEN_MENU);
    }
}

void shipScreenInit(void) {
    s32 loaded;
    ModelInstance_JFG *modInst;
    FrontObject *ship;

    loaded = runlinkIsModuleLoaded(MODULE_LIGHT_FX);
    gShipFxLoaded = runlinkIsModuleLoaded(MODULE_SHIP_FX);
    loadFrontEndList(gShipLoadList);
    setupFrontEndList(gShipSetupList);
    gFrameOpen = FALSE;
    if (!loaded) {
        runlinkFreeCode(MODULE_LIGHT_FX);
    }
    shipScreenClearMarkers();
    ship = FRONT_OBJECT(FRONT_PTR_SHIP);
    modInst = ship->models[0];
    gShipPart = gShownShipPart = gShipPartOrder[gShipPartIndex = 0];
    loadFrontEndItem(FRONT_PTR_SHIP_PART);
    currentobjects[FRONT_ITEM_SHIP_PART].trans.flags = FRONT_PTR_SHIP_PART;
    shipScreenAddMarker(&modInst->unk68[gShipPartPoints[gShipPart]]);
    currentobjects[FRONT_ITEM_SHIP_PART].trans.x_position = 0.0f;
    currentobjects[FRONT_ITEM_SHIP_PART].trans.y_position = 0.0f;
    currentobjects[FRONT_ITEM_SHIP].trans.rotation.y_rotation = gShipAngle = gShipAngles[gShownShipPart * 3];
    gShipDirection = 0;
    gShipDistance = -281.0f;
    if ((gShipMove = gShipMoves[gShipPart][0]) == -1) {
        gShipMove = 0;
        gShipAnimSpeed = 0.0f;
    } else {
        gShipAnimSpeed = gShipAnimSpeeds[gShipMove];
    }
    objAnimSetMove(FRONT_OBJECT(FRONT_PTR_SHIP), gShipMove, 0.0f);
    gShipTurnTimer = TICKS_PER_SECOND * 2;
    gShipBlink = 0x100;
    gShipBlinkTimer = TICKS_PER_SECOND / 2;
    gShipPanelOpacity = 0;
    gShipPartOpacity = 0;
    gShipExiting = FALSE;
}

void shipScreen(s32 updateRate) {
    s32 j;
    FrontObject *ship;
    FrontObject *obj;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    ModelInstance_JFG *partInst;
    s32 i;
    s32 y;
    s32 lines;
    s32 text;
    s32 k;
    f32 distance;
    f32 x_position;
    f32 y_position;
    f32 z_position;
    f32 yaw;
    f32 pitch;
    f32 roll;
    Camera *camera;
    ModelTextureState *state;
    TextureHeader *texture;
    s16 *offsets;
    s8 hasShown;
    s8 hasPart;

    pauseScreenSlideFrame(updateRate, FRONT_ITEM_FRAME);
    pauseScreenSetupDraw();
    ship = FRONT_OBJECT(FRONT_PTR_SHIP);
    modInst = ship->models[0];
    model = modInst->objModel;
    modInst->unkA = updateRate;
    objAnimDframe(ship, gShipAnimSpeed, updateRate);
    hasPart = mainGetGameFlag(SHIPPART_POWER_CELL + gShipPart);
    hasShown = mainGetGameFlag(SHIPPART_POWER_CELL + gShownShipPart);
    if (frontJoyDx[pausePlayer] < -32 && !gShipExiting) {
        shipScreenDisableFirstMarker(&modInst->unk68[gShipPartPoints[gShipPart]]);
        gShipPartIndex--;
        if (gShipPartIndex < 0) {
            gShipPartIndex = SHIP_PART_COUNT - 1;
        }
        gShipPart = gShipPartOrder[gShipPartIndex];
        shipScreenAddMarker(&modInst->unk68[gShipPartPoints[gShipPart]]);
        gShipDirection = 1;
        gShipTurnTimer = TICKS_PER_SECOND * 2;
        amSndPlay(SOUND_MENU_MOVE, NULL);
    } else if (frontJoyDx[pausePlayer] > 32 && !gShipExiting) {
        shipScreenDisableFirstMarker(&modInst->unk68[gShipPartPoints[gShipPart]]);
        gShipPartIndex++;
        if (gShipPartIndex >= SHIP_PART_COUNT) {
            gShipPartIndex = 0;
        }
        gShipPart = gShipPartOrder[gShipPartIndex];
        shipScreenAddMarker(&modInst->unk68[gShipPartPoints[gShipPart]]);
        gShipDirection = 2;
        gShipTurnTimer = TICKS_PER_SECOND * 2;
        amSndPlay(SOUND_MENU_MOVE, NULL);
    }
    if (gFrameOpen) {
        gShipPanelOpacity += updateRate;
        if (gShipPanelOpacity > 96) {
            gShipPanelOpacity = 96;
        }
        texDPTextureX(&frontgfx, NULL, 0, 0);
        gDPSetEnvColor(frontgfx++, 0, 40, 50, gShipPanelOpacity);
        gDPSetPrimColor(frontgfx++, 0, 0, 0, 30, 90, 0);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gShipPanelMode), 2);
        gDPFillRectangle(frontgfx++, 39, 31, 123, 133);
        camSetNo(0);
        camSetUserView(0, 136, 32, 278, 132);
        camEnableUserView(0, TRUE);
        camUserViewTick();
        camera = camGetPtr();
        x_position = camera->trans.x_position;
        y_position = camera->trans.y_position;
        z_position = camera->trans.z_position;
        roll = camera->trans.rotation.z_rotation;
        pitch = camera->trans.rotation.x_rotation;
        yaw = camera->trans.rotation.y_rotation;
        camera->trans.rotation.z_rotation = 0;
        camera->trans.rotation.x_rotation = 0;
        camera->trans.rotation.y_rotation = 0;
        camera->trans.x_position = 0.0f;
        camera->trans.y_position = 30.0f;
        camera->trans.z_position = gShipDistance;
        camSetView(&frontgfx, &frontmtx);
        modGenAnimMatrices(modInst, model, (Object *) ship, 1.0f, 0.0f);
        lightObject(ship, modInst, ship->lighting, modInst->unk10[modInst->unkB]);
        modInst->unkA = 0;
        state = modInst->unk74;
        offsets = modInst->unk78[modInst->unkB];
        if (mainGetGameFlag(SHIPPART_FUSE)) {
            if (updateRate < gShipBlinkTimer) {
                gShipBlinkTimer -= updateRate;
            } else {
                gShipBlinkTimer += TICKS_PER_SECOND / 2;
                gShipBlink ^= 0x100;
            }
        } else {
            gShipBlink = 0x100;
        }
        for (i = 0; i < model->unk2C; i++) {
            j = state->unk4 & 0xFF;
            texture = model->textures[j].texture;
            if (j == 2 || j == 12 || j == 13) {
                state->unk0 = gShipBlink;
            }
            *offsets++ = (state->unk0 >> 8) * texture->textureSize;
            if (state->unk2 >= 0) {
                *offsets++ = (state->unk2 >> 8) * texture->textureSize;
            }
            state++;
        }
        frontDrawObj(FRONT_ITEM_SHIP);
        shipScreenDrawFirstMarker(updateRate);
        if (frontendptrs[FRONT_PTR_SHIP_PART + gShownShipPart] == 0) {
            currentobjects[FRONT_ITEM_SHIP_PART].trans.flags = FRONT_PTR_SHIP_PART + gShownShipPart;
            currentobjects[FRONT_ITEM_SHIP_PART].trans.y_position = 0.0f;
            loadFrontEndItem(currentobjects[FRONT_ITEM_SHIP_PART].trans.flags);
        }
        camera->trans.x_position = x_position;
        camera->trans.y_position = y_position;
        camera->trans.z_position = z_position;
        camera->trans.rotation.y_rotation = yaw;
        camera->trans.rotation.x_rotation = pitch;
        camera->trans.rotation.z_rotation = roll;
        camSetNo(1);
        camera = camGetPtr();
        camSetUserViewSpecial(1, 81, gShipPartViewY[gShownShipPart], 0x8000, 0x8000);
        camEnableUserView(1, TRUE);
        camUserViewTick();
        camera->trans.x_position = 0.0f;
        camera->trans.y_position = 0.0f;
        camera->trans.z_position = -281.0f;
        camera->trans.rotation.z_rotation = 0;
        camera->trans.rotation.x_rotation = 0;
        camera->trans.rotation.y_rotation = 0;
        camSetView(&frontgfx, &frontmtx);
        gDPSetScissor(frontgfx++, G_SC_NON_INTERLACE, 40, 20, 122, 132);
        obj = FRONT_OBJECT(currentobjects[FRONT_ITEM_SHIP_PART].trans.flags);
        partInst = obj->models[0];
        partInst->unkA = updateRate;
        lightObject(obj, partInst, obj->lighting, NULL);
        partInst->unkA = 0;
        if (!hasShown) {
            gDPSetFogColor(frontgfx++, 0, 96, 0, 255);
            gSPFogFactor(frontgfx++, 0x500, 0x500);
        }
        objtrans = gShipPartOpacity;
        frontDrawObj(FRONT_ITEM_SHIP_PART);
        objtrans = 255;
        gSPFogFactor(frontgfx++, 4, 4);
        camDisableUserView(0, TRUE);
        camDisableUserView(1, TRUE);
        camStandardPersp(&frontgfx, &frontmtx);
        camSetView(&frontgfx, NULL);
        if (gShownShipPart != gShipPart) {
            if (gShipPartOpacity > updateRate * 8) {
                gShipPartOpacity -= updateRate * 8;
            } else {
                gShipPartOpacity = 0;
                freeFrontEndItem(FRONT_PTR_SHIP_PART + gShownShipPart);
                gShownShipPart = gShipPart;
            }
            gShipAngle = gShipAngles[gShownShipPart * 3];
            gShipMove = gShipMoves[gShipPart][0];
            if (gShipMove == -1 || !hasPart) {
                gShipMove = 0;
                gShipAnimSpeed = 0.0f;
            } else {
                gShipAnimSpeed = gShipAnimSpeeds[gShipMove];
            }
            objAnimSetMove(ship, gShipMove, 0.0f);
        } else {
            if (gShipPartOpacity < 255 - updateRate * 4) {
                gShipPartOpacity += updateRate * 4;
            } else {
                gShipPartOpacity = 255;
            }
        }
        distance = gShipDistances[gShipPart];
        if (gShipTurnTimer > 0) {
            gShipTurnTimer -= updateRate;
        }
        i = updateRate;
        while (i--) {
            currentobjects[FRONT_ITEM_SHIP_PART].trans.x_position +=
                (0.0f - currentobjects[FRONT_ITEM_SHIP_PART].trans.x_position) * 0.25f;
            if (gShipTurnTimer > 0) {
                currentobjects[FRONT_ITEM_SHIP].trans.rotation.y_rotation =
                    dAngle(currentobjects[FRONT_ITEM_SHIP].trans.rotation.y_rotation, gShipAngle, 0.0325f);
            }
            gShipDistance += (distance - gShipDistance) * 0.125f;
        }
        if (gShipTurnTimer <= 0) {
            currentobjects[FRONT_ITEM_SHIP].trans.rotation.y_rotation += updateRate * 0x70;
        }
        currentobjects[FRONT_ITEM_SHIP_PART].trans.rotation.y_rotation += updateRate * 0xC0;
        camSetScissor(&frontgfx);
#ifndef VERSION_jpn
        fontUseFont(2);
#endif
        y = SHIP_TEXT_Y;
        lines = gShipText[gShipPart * 2 + 1];
        fontColour(255, 255, 0, 255, 255);
        text = gShipText[gShipPart * 2];
        fontPrintXY(&frontgfx, SHIP_TEXT_X, 150, front_text[text++], ALIGN_TOP_LEFT);
        fontColour(255, 255, 255, 255, 255);
        for (i = 1; i < lines; i++) {
            fontPrintXY(&frontgfx, SHIP_TEXT_X, y, front_text[text++], ALIGN_TOP_LEFT);
            y += SHIP_TEXT_LINE;
        }
    }
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_FRAME);
    frontDrawObj(FRONT_ITEM_FRAME + 1);
    frontDrawObj(FRONT_ITEM_FRAME + 2);
    frontDrawObj(FRONT_ITEM_FRAME + 3);
    camSetFOV(52.0f, TRUE);
    if (joyGetPressed(pausePlayer) & B_BUTTON) {
        pauseSetScreen(PAUSESCREEN_MENU);
        gShipExiting = TRUE;
    }
}

void shipScreenCleanup(void) {
    freeFrontEndList(gShipLoadList);
    freeFrontEndItem(FRONT_PTR_SHIP_PART + gShownShipPart);
    if (!gShipFxLoaded) {
        runlinkFreeCode(MODULE_SHIP_FX);
    }
}

void shipScreenClearMarkers(void) {
    s32 i;
    ShipMarker *marker;

    marker = gShipMarkers;
    i = SHIP_MARKER_COUNT;
    while (i--) {
        marker->active = FALSE;
        marker++;
    }
}

void shipScreenAddMarker(Vec3f *position) {
    s32 i;
    ShipMarker *marker;

    marker = gShipMarkers;
    i = SHIP_MARKER_COUNT;
    while (i--) {
        if (!marker->active) {
            marker->active = TRUE;
            marker->size[0] = 30;
            marker->size[1] = 30;
            marker->size[2] = 30;
            marker->position = position;
            return;
        }
        marker++;
    }
}

// The marker is not advanced here or in the next function, so only the first one is used.
void shipScreenDisableFirstMarker(Vec3f *position) {
    s32 i;
    ShipMarker *marker;

    marker = gShipMarkers;
    i = SHIP_MARKER_COUNT;
    while (i--) {
        if (marker->position == position) {
            marker->active = FALSE;
            return;
        }
    }
}

void shipScreenDrawFirstMarker(s32 updateRate) {
    s32 i;
    s32 j;
    s32 size;
    s32 lastSize;
    s32 opacity;
    ShipMarker *marker;
    Vec3f *position;
    s8 *sizes;
    f32 x;
    f32 y;

    marker = gShipMarkers;
    i = SHIP_MARKER_COUNT;
    while (i--) {
        if (marker->active) {
            marker->size[2] = marker->size[1];
            marker->size[1] = marker->size[0];
            marker->size[0] -= updateRate;
        }
        if (marker->size[0] < 0) {
            marker->size[0] = 0;
        }
        position = marker->position;
        if (camProjectPoint(position->x, position->y, position->z, &x, &y, TRUE)) {
            sizes = marker->size;
            opacity = 160;
            lastSize = -1;
            j = 3;
            while (j--) {
                if (marker->active) {
                    size = *sizes * 2 + 8;
                    if (size != lastSize) {
                        shipScreenDrawOutline((s32) x - size, (s32) y - size, size * 2, size * 2, 0xFF0000 | opacity);
                        lastSize = size;
                    }
                }
                opacity -= 52;
                sizes++;
            }
        }
    }
}

void shipScreenDrawOutline(s32 x, s32 y, s32 width, s32 height, u32 colour) {
    s32 right;
    s32 bottom;
    FrontRectangle *rect;
    FrontRectangle rects[8];

    right = x + width;
    bottom = y + height;
    rect = rects;
    rect->x1 = x - 2;
    rect->y1 = y - 2;
    rect->x2 = right + 2;
    rect->y2 = y + 3;
    rect->colour = 0;
    rect++;
    rect->x1 = x;
    rect->y1 = y;
    rect->x2 = right + 1;
    rect->y2 = y + 1;
    rect->colour = colour;
    rect++;
    rect->x1 = x - 2;
    rect->y1 = y - 2;
    rect->x2 = x + 3;
    rect->y2 = bottom + 2;
    rect->colour = 0;
    rect++;
    rect->x1 = x;
    rect->y1 = y + 1;
    rect->x2 = x + 1;
    rect->y2 = bottom;
    rect->colour = colour;
    rect++;
    rect->x1 = right - 2;
    rect->y1 = y - 2;
    rect->x2 = right + 3;
    rect->y2 = bottom + 2;
    rect->colour = 0;
    rect++;
    rect->x1 = right;
    rect->y1 = y + 1;
    rect->x2 = right + 1;
    rect->y2 = bottom;
    rect->colour = colour;
    rect++;
    rect->x1 = x - 2;
    rect->y1 = bottom - 2;
    rect->x2 = right + 2;
    rect->y2 = bottom + 3;
    rect->colour = 0;
    rect++;
    rect->x1 = x;
    rect->y1 = bottom;
    rect->x2 = right + 1;
    rect->y2 = bottom + 1;
    rect->colour = colour;
    frontDrawRectangles(&frontgfx, 8, rects, 0);
}

void inventoryScreenInit(void) {
    loadFrontEndList(gInventoryLoadList);
    loadFrontEndItem(FRONT_PTR_ITEMS);
    gInventoryPtr = FRONT_PTR_ITEMS;
    setupFrontEndList(gInventorySetupList);
    currentobjects[FRONT_ITEM_BACKGROUND].trans.flags = 146;
    gInventoryPage = 0;
    D_overlay_18_00006C70 = 0;
    gInventoryOpacity = 255;
    gInventoryFade = 0;
    gInventoryTimer = 0;
    gInventoryReload = FALSE;
    D_overlay_18_00006C80 = 0;
    gInventoryHiddenFrames = 0;
    gInventoryExiting = FALSE;
}

void inventoryScreenCleanup(void) {
    freeFrontEndList(gInventoryLoadList);
    freeFrontEndItem(gInventoryPtr);
}

void inventoryScreen(s32 updateRate) {
    s32 i;
    s32 character;
    PausePlayer *player;
    FrontObject *obj;
    s16 *item;
    ItemPosition *position;
    s32 parts;
#ifdef VERSION_jpn
    char text[92];
#else
    char text[96];
#endif
    MultiCharacter *gameCharacter;
    s32 count;
    s32 id;
    s32 width;
    Game *game;
    s16 model;

    player = (PausePlayer *) objGetPlayerNo(0)->racer;
    character = pauseScreenGetCharacterIndex(player);
    gameCharacter = mainGetGameCharacter(player->playerIndex, character);
    game = mainGetGame();
    pauseScreenSetupDraw();
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_BACKGROUND);
#ifndef VERSION_jpn
    fontUseFont(2);
#endif
    fontColour(0, 0, 255, 255, gInventoryOpacity);
    objtrans = gInventoryOpacity;
    currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation += updateRate << 8;
    position = gItemPositions;
    if (gInventoryReload) {
        mmSetDelay(0);
        freeFrontEndItem(gInventoryPtr);
        mmSetDelay(2);
        gInventoryPtr = gInventoryPagePtrs[gInventoryPage];
        loadFrontEndItem(gInventoryPtr);
        gInventoryReload = FALSE;
    }
    if (gInventoryOpacity > 0) {
        gInventoryHiddenFrames = 0;
        switch (gInventoryPage) {
            case 0:
                fontPrintXY(&frontgfx, 160, INVENTORY_TITLE_Y, front_text[TEXT_INVENTORY], ALIGN_TOP_CENTER);
                fontPrintXY(&frontgfx, 160, INVENTORY_TITLE_Y + 60, front_text[TEXT_INVENTORY + 1], ALIGN_TOP_CENTER);
#ifndef VERSION_jpn
                fontPrintXY(&frontgfx, 160, 152, front_text[TEXT_INVENTORY + 2], ALIGN_TOP_CENTER);
#endif
                obj = FRONT_OBJECT(FRONT_PTR_ITEMS);
                currentobjects[FRONT_ITEM_INVENTORY].trans.flags = FRONT_PTR_ITEMS;
                item = gInventoryItems;
                while (*item != -1) {
                    if (*item == 0) {
                        currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = item[2];
                        currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = item[3];
                        item += 4;
                    }
                    model = *item++;
                    gItemScale = *item++ / 128.0f;
                    width = *item++;
                    id = *item++;
                    item++;
                    position->x = currentobjects[FRONT_ITEM_INVENTORY].trans.x_position;
                    position->y = currentobjects[FRONT_ITEM_INVENTORY].trans.y_position;
                    position++;
                    if (id == 23) {
                        count = mainPlayerHas(player->playerIndex, character, 23) +
                                mainPlayerHas(player->playerIndex, character, 24) +
                                mainPlayerHas(player->playerIndex, character, 25);
                        if (count != 0) {
                            obj->modelIndex = model + count - 1;
                            currentobjects[FRONT_ITEM_INVENTORY].trans.scale = gItemScale;
                            frontDrawObj(FRONT_ITEM_INVENTORY);
                        }
                        currentobjects[FRONT_ITEM_INVENTORY].trans.x_position += width;
                    } else if (mainPlayerHas(player->playerIndex, character, id)) {
                        obj->modelIndex = model;
                        currentobjects[FRONT_ITEM_INVENTORY].trans.scale = gItemScale;
                        frontDrawObj(FRONT_ITEM_INVENTORY);
                        currentobjects[FRONT_ITEM_INVENTORY].trans.x_position += width;
                    }
                }
#ifndef VERSION_jpn
                i = currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation;
                currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation = -0x8000;
                obj->modelIndex = 15;
                currentobjects[FRONT_ITEM_INVENTORY].trans.scale = 0.38f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = -30.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = -75.0f;
                frontDrawObj(FRONT_ITEM_INVENTORY);
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = 90.0f;
                frontDrawObj(FRONT_ITEM_INVENTORY);
                currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation = i;
                obj->modelIndex = 13;
                currentobjects[FRONT_ITEM_INVENTORY].trans.scale = 0.12f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = -101.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = -82.0f;
                frontDrawObj(FRONT_ITEM_INVENTORY);
                sprintf(text, "%d", (u16) gameCharacter->unk8);
                fontPrintXY(&frontgfx, 134, 183, text, ALIGN_TOP_CENTER);
                obj->modelIndex = 12;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = 35.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = -82.0f;
                frontDrawObj(FRONT_ITEM_INVENTORY);
                sprintf(text, "%d", (u16) gameCharacter->unk6);
                fontPrintXY(&frontgfx, 242, 183, text, ALIGN_TOP_CENTER);
#endif
                break;
            case 1:
                fontPrintXY(&frontgfx, 160, INVENTORY_TITLE_Y, front_text[TEXT_KEYS], ALIGN_TOP_CENTER);
                fontPrintXY(&frontgfx, 160, INVENTORY_TITLE_Y + 60, front_text[TEXT_KEYS + 1], ALIGN_TOP_CENTER);
                fontPrintXY(&frontgfx, 160, INVENTORY_TITLE_Y + 119, front_text[TEXT_KEYS + 2], ALIGN_TOP_CENTER);
                obj = FRONT_OBJECT(FRONT_PTR_KEYS);
                currentobjects[FRONT_ITEM_INVENTORY].trans.flags = FRONT_PTR_KEYS;
                obj->modelIndex = 10;
                currentobjects[FRONT_ITEM_INVENTORY].trans.scale = 0.38f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = 0.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = 61.0f;
                i = currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation;
                currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation = -0x8000;
                frontDrawObj(FRONT_ITEM_INVENTORY);
                currentobjects[FRONT_ITEM_INVENTORY].trans.rotation.y_rotation = i;
                sprintf(text, "%d", gameCharacter->unk12);
                fontPrintXY(&frontgfx, 160, INVENTORY_KEYS_Y, text, ALIGN_TOP_CENTER);
                obj->modelIndex = 0;
                currentobjects[FRONT_ITEM_INVENTORY].trans.scale = 0.25f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = -70.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = 58.0f;
                frontDrawObj(FRONT_ITEM_INVENTORY);
                currentobjects[FRONT_ITEM_INVENTORY].trans.scale = 0.135f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = -100.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = -6.0f;
                for (i = 0; i < 5; i++) {
                    if (game->unk28[i] != 0) {
                        obj->modelIndex = gKeyModels[game->unk28[i]];
                        frontDrawObj(FRONT_ITEM_INVENTORY);
                    }
                    currentobjects[FRONT_ITEM_INVENTORY].trans.x_position += 48.0f;
                }
                currentobjects[FRONT_ITEM_INVENTORY].trans.scale = 0.6f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.x_position = 0.0f;
                currentobjects[FRONT_ITEM_INVENTORY].trans.y_position = -83.0f;
                parts = game->unk8[1] & 0x10;
                parts |= mainGetGameFlag(ROBOT_COMPONENT_RIGHT) | mainGetGameFlag(ROBOT_COMPONENT_LEFT) | mainGetGameFlag(ROBOT_COMPONENT_TOP);
                if (mainGetGameFlag(ROBOT_COMPONENT_RIGHT)) {
                    obj->modelIndex = 2;
                    frontDrawObj(FRONT_ITEM_INVENTORY);
                }
                if (mainGetGameFlag(ROBOT_COMPONENT_LEFT)) {
                    obj->modelIndex = 3;
                    frontDrawObj(FRONT_ITEM_INVENTORY);
                }
                if (parts) {
                    obj->modelIndex = 1;
                    frontDrawObj(FRONT_ITEM_INVENTORY);
                }
                if (mainGetGameFlag(ROBOT_COMPONENT_TOP)) {
                    obj->modelIndex = 4;
                    frontDrawObj(FRONT_ITEM_INVENTORY);
                }
                break;
        }
    } else if (gInventoryHiddenFrames < 3) {
        gInventoryHiddenFrames++;
    }
    switch (gInventoryFade) {
        case 1:
            gInventoryOpacity += updateRate << 4;
            gInventoryHiddenFrames = 0;
            if (gInventoryOpacity >= 255) {
                gInventoryOpacity = 255;
                gInventoryFade = 0;
            }
            break;
        case 2:
            gInventoryOpacity -= updateRate << 4;
            if (gInventoryHiddenFrames == 2) {
                gInventoryOpacity = 0;
                gInventoryPage ^= 1;
                gInventoryReload = TRUE;
                gInventoryFade = 1;
            }
            gInventoryTimer = 0;
            break;
        default:
            gInventoryTimer += updateRate;
            if (gInventoryTimer & 0x20) {
                camStandardOrtho(&frontgfx, &frontmtx);
                texDPTextureX(&frontgfx, NULL, 0, 0);
                gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(&gPageArrowVertices[gInventoryPage * 3]), 3, 0);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(&gPageArrowTriangle), 1, TRIN_DISABLE_TEXTURE);
                gDPPipeSync(frontgfx++);
            }
            if (joyGetPressed(pausePlayer) & B_BUTTON) {
                pauseSetScreen(PAUSESCREEN_MENU);
                gInventoryExiting = TRUE;
            } else if (gInventoryPage == 0 && frontJoyDx[pausePlayer] > 32 && !gInventoryExiting) {
                amSndPlay(SOUND_MENU_MOVE, NULL);
                gInventoryFade = 2;
            } else if (gInventoryPage == 1 && frontJoyDx[pausePlayer] < -32 && !gInventoryExiting) {
                amSndPlay(SOUND_MENU_MOVE, NULL);
                gInventoryFade = 2;
            }
            break;
    }
    objtrans = 255;
}
