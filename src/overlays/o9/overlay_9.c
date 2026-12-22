// RunLink resolves these imports on load. Keep the original header prototypes.
#define pausePlayer rl_pausePlayer
#ifdef VERSION_jpn
#define D_800A317C rl_D_800A317C
#endif
#define runInOneFrame rl_runInOneFrame
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define frontendptrs rl_frontendptrs
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define runlinkFreeCode rl_runlinkFreeCode
#define starfieldInit rl_starfieldInit
#define starfieldFree rl_starfieldFree
#define starfieldDrawSP rl_starfieldDrawSP
#define starfieldMove rl_starfieldMove
#define currentobjects rl_currentobjects
#define mainGetGame rl_mainGetGame
#define mainGetGameFlag rl_mainGetGameFlag
#define mainResetRegion rl_mainResetRegion
#define mainValidateRestart rl_mainValidateRestart
#define mainChangeLevel rl_mainChangeLevel
#define levelGetWorld rl_levelGetWorld
#define levelGetRegionNo rl_levelGetRegionNo
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontvtx rl_frontvtx
#define camStandardOrtho rl_camStandardOrtho
#define camStandardPersp rl_camStandardPersp
#define camSetNo rl_camSetNo
#define camSetView rl_camSetView
#define camSetFOV rl_camSetFOV
#define camDo2DSprite rl_camDo2DSprite
#define camOverrideProjScales rl_camOverrideProjScales
#define camCopyOrthoMatrix rl_camCopyOrthoMatrix
#define objGetPlayerNo rl_objGetPlayerNo
#define objPrintObject rl_objPrintObject
#define joyGetPressed rl_joyGetPressed
#define frontJoyDx rl_frontJoyDx
#define frontJoyDy rl_frontJoyDy
#define allLevelCheat rl_allLevelCheat
#define racingCharacter rl_racingCharacter
#define amSndPlay rl_amSndPlay
#define amTuneStop rl_amTuneStop
#define pauseSetNewLevel rl_pauseSetNewLevel
#define pauseSetScreen rl_pauseSetScreen
#define pauseClearScreen rl_pauseClearScreen
#define rcpClearScreen rl_rcpClearScreen
#define rcpClearZBuffer rl_rcpClearZBuffer
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define pointListRPY rl_pointListRPY
#define matrixScale rl_matrixScale
#define matrixTranslate rl_matrixTranslate
#define mathMtxF2L rl_mathMtxF2L
#define mathRnd rl_mathRnd
#define viGetVideoMode rl_viGetVideoMode
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define frontGetWorldName rl_frontGetWorldName
#define frontGetSelectableCharacter rl_frontGetSelectableCharacter
#define frontDrawObj rl_frontDrawObj
#define lightObject rl_lightObject
#define sprintf rl_sprintf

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
#include "models.h"
#include "runLink.h"
#include "textures.h"

#define MODULE_STARFIELD 5

#define ICON_COUNT 11
#define ICON_POINTS 24
#define ICON_FACES (ICON_POINTS - 1)
#define ICON_ANGLE_STEP (0x10000 / ICON_FACES)
#define ICON_TEXEL 32

#define LIST_END 255
#define NO_PARENT -1
#define NO_LEVEL -1

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define SOUND_MAP_MOVE 0x16B
#define SOUND_MAP_SELECT 0x16D
#define SOUND_MAP_BLOCKED 0x16E

// Indices in frontendptrs and currentobjects.
#define FRONT_PTR_STARS 0x42
#define FRONT_PTR_CHARACTER 0x48
#define FRONT_PTR_SHIP 0x6A
#define FRONT_PTR_LIT_OBJECT 0x7F
#define FRONT_ITEM_CHARACTER 19
#define FRONT_ITEM_SHIP 32

#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])

typedef enum MapDirection {
    MAP_LEFT,
    MAP_RIGHT,
    MAP_UP,
    MAP_DOWN
} MapDirection;

typedef enum MapLocationType {
    LOCATION_ICON,
    LOCATION_OBJECT
} MapLocationType;

/* Size: 0x20 bytes. A front end item placed on screen, see menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Size: 0x30 bytes. Description of a planet drawn as a textured disc. */
typedef struct WorldIcon {
    /* 0x00 */ s16 texture;  // Index in frontendptrs
    /* 0x02 */ s16 overlay;  // Index in frontendptrs, -1 = none
    /* 0x04 */ u8 radius;
    /* 0x06 */ s16 x;
    /* 0x08 */ s16 y;
    /* 0x0A */ s8 scrollDelay;
    /* 0x0C */ s16 scrollU;
    /* 0x0E */ s16 scrollV;
    /* 0x10 */ s16 overlayScrollU;
    /* 0x12 */ s16 overlayScrollV;
    /* 0x14 */ u32 overlayColour;
    /* 0x18 */ s8 parent; // Icon that this one orbits
    /* 0x1C */ f32 orbitScale;
    /* 0x20 */ s16 orbitYaw;
    /* 0x22 */ s16 orbitPitch;
    /* 0x24 */ s16 orbitRoll;
    /* 0x26 */ s16 orbitSpeed;
    /* 0x28 */ s16 orbitRadius;
    /* 0x2A */ s16 orbitPitchSpeed;
    /* 0x2C */ s16 orbitRollSpeed;
} WorldIcon;

/* Size: 0x4E0 bytes. Model and state of a planet. */
typedef struct MapIcon {
    /* 0x000 */ Triangle triangles[ICON_FACES];
    /* 0x170 */ Vertex vertices[ICON_POINTS];
    /* 0x260 */ Triangle overlayTriangles[ICON_FACES];
    /* 0x3D0 */ Vertex overlayVertices[ICON_POINTS];
    /* 0x4C0 */ TextureHeader *texture;
    /* 0x4C4 */ TextureHeader *overlay;
    /* 0x4C8 */ WorldIcon *world;
    /* 0x4CC */ s16 x;
    /* 0x4CE */ s16 y;
    /* 0x4D0 */ s16 z;
    /* 0x4D2 */ s16 scrollTimer;
    /* 0x4D4 */ s16 orbitAngle;
    /* 0x4D6 */ s16 orbitPitch;
    /* 0x4D8 */ s16 orbitRoll;
    /* 0x4DA */ u8 visible;
    /* 0x4DC */ s32 unk4DC;
} MapIcon;

/* Size: 0x0C bytes. A place that can be selected on the map. */
typedef struct MapLocation {
    /* 0x00 */ u8 type;  // See MapLocationType, 255 = end of the list
    /* 0x01 */ u8 index; // Index in gMapIcons or currentobjects
    /* 0x02 */ u8 world;
    /* 0x03 */ u8 visible;
    /* 0x04 */ f32 scale;
    /* 0x08 */ s16 depth;
} MapLocation;

/* Size: 0x08 bytes. First level of a world for each character. */
typedef struct WorldLevels {
    /* 0x00 */ s16 world;
    /* 0x02 */ s16 levels[3];
} WorldLevels;

/* Size: 0x14 bytes. A route drawn between two locations. */
typedef struct MapRoute {
    /* 0x00 */ u8 from;
    /* 0x01 */ u8 to;
    /* 0x02 */ u8 fromDirection;
    /* 0x03 */ u8 toDirection;
    /* 0x04 */ s16 points[4][2]; // x = -1 ends the route
} MapRoute;

extern s32 pausePlayer;
#ifdef VERSION_jpn
extern s32 D_800A317C;
#endif

#ifdef VERSION_pal
#define MAP_MOVE_TICKS 12
#define MAP_CHARACTER_DELAY 6
#else
#define MAP_MOVE_TICKS 15
#define MAP_CHARACTER_DELAY 7
#endif
extern s32 runInOneFrame;
extern u8 allLevelCheat;
extern u8 racingCharacter;
extern s32 frontendptrs[180];
extern FrontEndObject currentobjects[54];
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern s8 frontJoyDx[4];
extern s8 frontJoyDy[4];

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void frontDrawObj(s32 index);
char *frontGetWorldName(s32 world);
s32 frontGetSelectableCharacter(s32 character, s32 direction);
void pauseSetScreen(s32 screen);
void pauseSetNewLevel(s32 level, s32 character, s32 setup, s32 flags);
void pauseClearScreen(void);
void starfieldInit(s32 count, s32 width, s32 height, s32 depth, u32 startColour, u32 endColour, s32 fadeRange);
void starfieldFree(void);
void starfieldDrawSP(Gfx **dList, f32 scale);
void starfieldMove(f32 velX, f32 velY, f32 velZ, s32 updateRate);
s32 mainGetGameFlag(s32 flag);
void mainResetRegion(void);
void mainValidateRestart(s32 *level, s32 *arg1, s32 *arg2);
void rcpClearScreen(Gfx **dList, Mtx **mtx, s32 drawBackground);
void rcpClearZBuffer(Gfx **dList, u32 width, u32 height, s32 x1, s32 y1, s32 x2, s32 y2);
void camStandardPersp(Gfx **dList, Mtx **mtx);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camCopyOrthoMatrix(Matrix dest);
void camDo2DSprite(Gfx **gfx, Mtx **mtx, Vertex **vtx, ObjectSegment *segment, Sprite *sprite, s32 flags, u8 opacity);
void matrixTranslate(f32 x, f32 y, f32 z, Matrix m);
Object *objGetPlayerNo(s32 playerNo);
void objPrintObject(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);

void frontMapSelectLocation(s32 index);
void frontMapScrollIconTextures(MapIcon *icon, s32 updateRate);
void frontMapFillClippedRect(s16 x1, s16 y1, s16 x2, s16 y2);
void frontMapDrawIconDisc(MapIcon *icon);
void frontMapUpdateCharacter(s32 updateRate);
void frontMapSetCharacterTexFrame(Object *obj, s32 frame, s32 frameCount);
void frontMapDrawLocationObject(s32 index);
void frontMapDrawCursor(void);
void frontMapBuildIconDisc(WorldIcon *world);

Triangle gMapMarkerTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 2, 1, 3 } }, { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } },
};
s8 gMarkerPoints[4][2] = { { -4, 0 }, { 4, 0 }, { -4, 1 }, { 4, 1 } };
u8 gIconShades[ICON_POINTS] = {
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0x76, 0x38, 0x38,
    0x0E, 0x0E, 0x00, 0x00, 0x0E, 0x0E, 0x38, 0x38, 0x76, 0xC0, 0xC0, 0xC0,
};
u8 gOverlayShades[ICON_POINTS] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xC0, 0x8B, 0x8B,
    0x67, 0x67, 0x5B, 0x5B, 0x67, 0x67, 0x8B, 0x8B, 0xC0, 0xFF, 0xFF, 0xFF,
};
s16 gMapLoadList[] = { FRONT_PTR_STARS, FRONT_PTR_CHARACTER, FRONT_PTR_SHIP, -1 };
s16 gIconLoadList[] = { 57, 58, 59, 60, 61, 62, 63, 64, 65, 71, 127, 128, 152, -1 };
s16 gMapSetupList[] = { FRONT_ITEM_CHARACTER, FRONT_ITEM_SHIP, -1 };
s16 gIconSetupList[] = { 14, 15, 16, 17, 18, 20, 43, 44, -1 };
s16 gStarPositions[] = { 50, 75, 100, 300, 400, 356, 246, 100, -1, -1 };
s16 gCursorEdges[8][4] = {
    { -2, 1, -2, 2 },   { -2, 2, -1, 2 },   { 1, 2, 2, 2 },   { 2, 1, 2, 2 },
    { -2, -2, -2, -1 }, { -2, -2, -1, -2 }, { 1, -2, 2, -2 }, { 2, -2, 2, -1 },
};
WorldIcon gWorldIcons[ICON_COUNT] = {
    { 58, 57, 17, 160, 120, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 58, -1, 8, 300, 45, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 60, 57, 20, 160, 320, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 61, -1, 18, 95, 620, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 62, -1, 20, 360, 520, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 59, 57, 15, 95, 520, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 60, 57, 8, 335, 170, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 58, 57, 10, 360, 720, 4, -4, 0, 1, 0, 0xFFFF00FF, NO_PARENT, 0.0f, 0, 0, 0, 0, 0, 0, 0 },
    { 63, -1, 8, 180, 150, 1, 4, 4, 1, 0, 0xFFFFFFFF, 0, 1.0f, 0, 0, 0x2000, 0x100, 40, 80, 144 },
    { 63, -1, 9, 100, 720, 1, 4, 4, 1, 0, 0xFFFFFFFF, 3, 1.0f, 0, 0, 0x1000, 0xD0, 40, 80, 64 },
    { 63, -1, 7, 60, 750, 1, -4, -4, 1, 0, 0xFFFFFFFF, 3, 1.0f, 0, 0, 0x1000, 0x120, 40, 64, 32 },
};
MapLocation gMapLocations[] = {
    { LOCATION_ICON, 0, 10, 0, 10.0f, 5000 },  { LOCATION_ICON, 1, 11, 0, 10.0f, 100 },
    { LOCATION_ICON, 2, 5, 0, 10.0f, -2000 },  { LOCATION_ICON, 3, 0, 0, 10.0f, 0 },
    { LOCATION_ICON, 4, 7, 0, 10.0f, -3000 },  { LOCATION_ICON, 5, 4, 0, 10.0f, -3000 },
    { LOCATION_ICON, 6, 14, 0, 10.0f, -3000 }, { LOCATION_ICON, 7, 13, 0, 10.0f, -3000 },
    { LOCATION_OBJECT, 44, 12, 0, 10.0f, 1000 }, { LOCATION_OBJECT, 16, 8, 0, 10.0f, 1000 },
    { LOCATION_OBJECT, 20, 2, 0, 10.0f, 1000 },  { LOCATION_OBJECT, 43, 1, 0, 10.0f, 1000 },
    { LOCATION_OBJECT, 14, 3, 0, 10.0f, 1000 },  { LOCATION_OBJECT, 18, 6, 0, 10.0f, 1000 },
    { LOCATION_OBJECT, 17, 9, 0, 10.0f, 1000 },  { LIST_END, 255, 0, 0, 0.0f, 0 },
};
WorldLevels gWorldLevels[] = {
    { 0, { 0x141, 0x141, 0x141 } },  { 1, { 0x14C, 0x14C, 0x14C } },  { 2, { 0x133, 0x133, 0x16F } },
    { 3, { 0x16A, 0x16A, 0x16A } },  { 4, { 0x14A, 0x14A, 0x14A } },  { 5, { 0x87, 0x87, 0x87 } },
    { 6, { 0x42, 0x42, 0x42 } },     { 7, { 0x170, 0x170, 0x170 } },  { 8, { 0x65, 0x65, 0x65 } },
    { 9, { 0x64, 0x64, 0x64 } },     { 10, { 0x5D, 0x5D, 0x5D } },    { 11, { 0x19B, 0x19B, 0x19B } },
    { 12, { 0x113, 0x113, 0x113 } }, { 13, { 0x156, 0x156, 0x156 } }, { 14, { 0xF, 0xF, 0xF } },
    { -1, { -1, -1, -1 } },
};
MapRoute gMapRoutes[] = {
    { 0, 1, MAP_RIGHT, MAP_DOWN, { { 190, 120 }, { 300, 120 }, { 300, 70 }, { -1, -1 } } },
    { 0, 8, MAP_LEFT, MAP_DOWN, { { 130, 120 }, { 45, 120 }, { 45, 90 }, { -1, -1 } } },
    { 0, 9, MAP_DOWN, MAP_UP, { { 160, 150 }, { 160, 190 }, { -1, -1 }, { -1, -1 } } },
    { 9, 6, MAP_RIGHT, MAP_DOWN, { { 190, 220 }, { 335, 220 }, { 335, 200 }, { -1, -1 } } },
    { 9, 2, MAP_DOWN, MAP_UP, { { 160, 250 }, { 160, 290 }, { -1, -1 }, { -1, -1 } } },
    { 2, 10, MAP_DOWN, MAP_UP, { { 160, 350 }, { 160, 390 }, { -1, -1 }, { -1, -1 } } },
    { 10, 11, MAP_LEFT, MAP_DOWN, { { 130, 420 }, { 5, 420 }, { 5, 390 }, { -1, -1 } } },
    { 10, 5, MAP_DOWN, MAP_UP, { { 95, 490 }, { 95, 470 }, { 160, 470 }, { 160, 450 } } },
    { 5, 3, MAP_DOWN, MAP_UP, { { 95, 550 }, { 95, 590 }, { -1, -1 }, { -1, -1 } } },
    { 3, 14, MAP_LEFT, MAP_RIGHT, { { -90, 620 }, { 65, 620 }, { -1, -1 }, { -1, -1 } } },
    { 10, 12, MAP_RIGHT, MAP_LEFT, { { 190, 420 }, { 330, 420 }, { -1, -1 }, { -1, -1 } } },
    { 12, 4, MAP_DOWN, MAP_UP, { { 360, 450 }, { 360, 490 }, { -1, -1 }, { -1, -1 } } },
    { 4, 13, MAP_DOWN, MAP_UP, { { 360, 550 }, { 360, 590 }, { -1, -1 }, { -1, -1 } } },
    { 13, 7, MAP_DOWN, MAP_UP, { { 360, 650 }, { 360, 690 }, { -1, -1 }, { -1, -1 } } },
    { LIST_END, 255, 255, 255, { { 255, 255 }, { 255, 255 }, { 255, 255 }, { 0, 0 } } },
};
s32 gMapLoaded = FALSE;
s32 gMapSelection = 0;
s32 gCharacterSpin = 0;
s32 gMapCharacter = 0;
s16 gCharacterDelay = 0;

MapIcon gMapIcons[16];
f32 gMapViewX;
f32 gMapViewY;
f32 gMapCursorX;
f32 gMapCursorY;
f32 gMapTargetX;
f32 gMapTargetY;
s32 gMapMoveTimer;
f32 gMapCursorScale;
s32 gMapLoadedStarfield;
s32 gMapIconCount;
s32 gMapUnused;
s32 gMapDepth;
s32 gMapFromPause;
s32 gMapPlayer;
s32 gMapLeaving;
s16 gCharacterAngle;

void frontInitMap(s32 fromPause) {
    s32 i;
    s32 found;
    s32 world;
    Game *game;
    MapLocation *location;
    WorldIcon *worldIcon;
    Object *ship;

    if (gMapLoaded) {
        return;
    }
    gMapFromPause = fromPause;
    if (gMapFromPause == TRUE) {
        gMapPlayer = pausePlayer;
    } else {
        gMapPlayer = 0;
    }
    runInOneFrame = TRUE;
    loadFrontEndList(gMapLoadList);
    loadFrontEndList(gIconLoadList);
    setupFrontEndList(gMapSetupList);
    setupFrontEndList(gIconSetupList);
    ship = (Object *) frontendptrs[FRONT_PTR_SHIP];
    OBJ_MODEL_INDEX(ship) = 0;
    gMapViewX = 0.0f;
    gMapViewY = 0.0f;
    gMapIconCount = 0;
    for (worldIcon = gWorldIcons, i = 0; i < ICON_COUNT; i++) {
        frontMapBuildIconDisc(worldIcon);
        worldIcon++;
    }
    if (runlinkIsModuleLoaded(MODULE_STARFIELD)) {
        gMapLoadedStarfield = FALSE;
    } else {
        gMapLoadedStarfield = TRUE;
    }
    starfieldInit(800, 400, 400, 300, 0xFFFFFFFF, 0xFF, 300);
    gMapMoveTimer = 0;
    gMapSelection = 0;
    if (gMapLocations[gMapSelection].type == LOCATION_ICON) {
        gMapCursorX = gMapIcons[gMapLocations[gMapSelection].index].x << 8;
        gMapCursorY = gMapIcons[gMapLocations[gMapSelection].index].y << 8;
    } else {
        gMapCursorX = currentobjects[gMapLocations[gMapSelection].index].trans.x_position * 256.0f;
        gMapCursorY = currentobjects[gMapLocations[gMapSelection].index].trans.y_position * 256.0f;
    }
    gMapTargetX = gMapCursorX;
    gMapTargetY = gMapCursorY;
    gMapCursorScale = gMapLocations[gMapSelection].scale;
    gMapDepth = gMapLocations[gMapSelection].depth;
    gMapUnused = 0;
    game = mainGetGame();
    if (mainGetGameFlag(0)) {
        game->characters[0].unk64 |= 0x40;
    }
    if (mainGetGameFlag(2)) {
        game->characters[2].unk64 |= 0x200;
    }
    gMapCharacter = game->unk0 & 3;
    frontMapSetCharacterTexFrame((Object *) frontendptrs[FRONT_PTR_CHARACTER], gMapCharacter << 8, 3);
    gMapLoaded = TRUE;
    world = levelGetWorld(game->characters[gMapCharacter].unk74.upper11);
    found = FALSE;
    i = 0;
    location = gMapLocations;
    while (location->type != LIST_END && !found) {
        if (location->world == world) {
            found = TRUE;
            frontMapSelectLocation(i);
            gMapCursorX = gMapTargetX;
            gMapCursorY = gMapTargetY;
            gMapViewX = gMapCursorX;
            gMapViewY = gMapCursorY - 120.0f;
        } else {
            i++;
            location++;
        }
    }
    gMapLeaving = FALSE;
}

void frontCleanupMap(void) {
    starfieldFree();
    if (gMapLoadedStarfield) {
        runlinkFreeCode(MODULE_STARFIELD);
    }
    freeFrontEndList(gMapLoadList);
    freeFrontEndList(gIconLoadList);
    runInOneFrame = FALSE;
    gMapLoaded = FALSE;
}

void frontMapInitWorldIcons(void) {
    s32 i;
    WorldIcon *worldIcon;

    loadFrontEndList(gIconLoadList);
    setupFrontEndList(gIconSetupList);
    gMapIconCount = 0;
    for (worldIcon = gWorldIcons, i = 0; i < ICON_COUNT; i++) {
        frontMapBuildIconDisc(worldIcon);
        worldIcon++;
    }
}

void frontMapDrawWorldIcon(s32 world, s32 x, s32 y, s32 updateRate) {
    MapLocation *location;
    s32 found;
    MapIcon *icon;

    gMapViewX = 0.0f;
    gMapViewY = 0.0f;
    location = gMapLocations;
    found = FALSE;
    while (location->type != LIST_END && !found) {
        if (world == location->world) {
            found = TRUE;
            if (location->type == LOCATION_ICON) {
                icon = &gMapIcons[location->index];
                icon->x = x;
                icon->y = y;
                camStandardOrtho(&frontgfx, &frontmtx);
                frontMapScrollIconTextures(icon, updateRate);
                frontMapDrawIconDisc(icon);
            } else {
                currentobjects[location->index].trans.x_position = x;
                currentobjects[location->index].trans.y_position = y;
                currentobjects[16].trans.rotation.y_rotation += updateRate * 256;
                currentobjects[17].trans.rotation.y_rotation += updateRate << 7;
                currentobjects[44].trans.rotation.y_rotation += updateRate << 7;
                currentobjects[18].trans.rotation.y_rotation -= updateRate * 160;
                currentobjects[14].trans.rotation.y_rotation += updateRate << 8;
                currentobjects[20].trans.rotation.y_rotation += updateRate << 8;
                currentobjects[43].trans.rotation.y_rotation += updateRate << 8;
                currentobjects[43].trans.rotation.x_rotation += updateRate << 5;
                currentobjects[15].trans.rotation.y_rotation += updateRate << 8;
                frontMapDrawLocationObject(location->index);
            }
        }
        location++;
    }
}

void frontMapCleanupWorldIcons(void) {
    freeFrontEndList(gIconLoadList);
}

void frontMap(s32 updateRate) {
    s32 left;
    s32 right;
    s32 up;
    s32 down;
    s32 i;
    s32 j;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 x3;
    s32 y3;
    MapLocation *location;
    MapIcon *icon;
    s8 *marker;
    s32 hit;
    s32 pad0[12];
    ObjectSegment segment;
    MultiCharacter *character;
    WorldLevels *worldLevels;
    s32 found;
    s32 setup;
    WorldIcon *world;
    s32 swapped;
    f32 aspect;
    s32 x;
    s32 y;
    s32 pad5;
    s32 depth;
    MapIcon *temp;
    f32 oldViewX;
    f32 oldViewY;
    s32 pad[8];
    s32 next;
    s32 level;
    s32 region;
    s32 pad2;
    Vec3f offset;
    Vec3s rotation;
    s32 pad3[3];
    MapIcon *sorted[ICON_COUNT];
#ifdef VERSION_jpn
    s32 pad4[2];
    MapRoute *route;
#else
    s32 pad4[3];
    MapRoute *route;
    char text[32];
#endif
    Game *game;

    left = FALSE;
    right = FALSE;
    up = FALSE;
    down = FALSE;
    if (!gMapLoaded) {
        return;
    }
    game = mainGetGame();
    objGetPlayerNo(0);
    if ((joyGetPressed(gMapPlayer) & A_BUTTON) && !gMapLeaving) {
        character = &game->characters[gMapCharacter];
        if ((character->unk64 & (1 << gMapLocations[gMapSelection].world)) || allLevelCheat) {
            level = NO_LEVEL;
#ifndef VERSION_jpn
            amSndPlay(SOUND_MAP_SELECT, NULL);
#endif
            if ((u8) character->unk71 == gMapLocations[gMapSelection].world) {
                amTuneStop();
                mainResetRegion();
                stubbed_printf("World Same\n");
            }
            if ((u8) character->unk71 == gMapLocations[gMapSelection].world && gMapFromPause == TRUE) {
                stubbed_printf("And Again\n");
                level = character->unk74.upper11;
                setup = character->unk74.lower5;
            } else {
                worldLevels = gWorldLevels;
                // The end marker reads back as -1, so it never equals 0xFFFF. Every map location is in the table.
                while (level == NO_LEVEL && worldLevels->world != 0xFFFF) {
                    if (worldLevels->world == gMapLocations[gMapSelection].world) {
                        level = worldLevels->levels[gMapCharacter];
                        setup = 0;
                    } else {
                        worldLevels++;
                    }
                }
            }
            if (level != NO_LEVEL) {
                stubbed_printf("Got level %d\n", level);
                if (levelGetRegionNo(level) != 0 || level != character->unk74.upper11) {
                    character->unk4.lower5 = 0;
                }
                region = character->unk4.lower5;
                mainValidateRestart(&level, &setup, &region);
                character->unk4.lower5 = region;
                stubbed_printf("Moving to %d\n", level);
                if (gMapFromPause == TRUE) {
                    if ((gMapCharacter & 3) == 3) {
                        gMapCharacter = racingCharacter;
                    }
                    pauseSetNewLevel(level, gMapCharacter, setup, 16);
                } else {
                    mainChangeLevel(level, gMapCharacter, 0, 16, 1, 0);
                }
#ifdef VERSION_jpn
                D_800A317C = 1;
#endif
            }
        }
    }
    oldViewX = gMapViewX;
    oldViewY = gMapViewY;
    rcpClearScreen(&frontgfx, &frontmtx, FALSE);
    pauseClearScreen();
    texDPInit(&frontgfx);
    gDkrDisableBillboard(frontgfx++);
    gSPClearGeometryMode(frontgfx++, G_ZBUFFER | G_CULL_FRONT);
    gDPSetFogColor(frontgfx++, 255, 255, 255, 255);
    gSPFogPosition(frontgfx++, 1018, 1023);
    gDPPipeSync(frontgfx++);
    camSetNo(0);
    camSetView(&frontgfx, NULL);
    camSetFOV(52.0f, TRUE);
    if (!gMapLeaving) {
        if (frontJoyDx[gMapPlayer] < -32) {
            left = TRUE;
        } else if (frontJoyDx[gMapPlayer] > 32) {
            right = TRUE;
        }
        if (frontJoyDy[gMapPlayer] < -32) {
            down = TRUE;
        } else if (frontJoyDy[gMapPlayer] > 32) {
            up = TRUE;
        }
    }
    if (gMapMoveTimer == 0) {
        route = gMapRoutes;
        hit = FALSE;
        while (route->from != LIST_END && !hit) {
            if (route->from == gMapSelection && gMapLocations[route->to].visible &&
                gMapLocations[route->from].visible &&
                ((left && route->fromDirection == MAP_LEFT) || (right && route->fromDirection == MAP_RIGHT) ||
                 (down && route->fromDirection == MAP_DOWN) || (up && route->fromDirection == MAP_UP))) {
                next = route->to;
                hit = TRUE;
            } else if (route->to == gMapSelection && gMapLocations[route->to].visible &&
                       gMapLocations[route->from].visible &&
                       ((left && route->toDirection == MAP_LEFT) || (right && route->toDirection == MAP_RIGHT) ||
                        (down && route->toDirection == MAP_DOWN) || (up && route->toDirection == MAP_UP))) {
                next = route->from;
                hit = TRUE;
            }
            route++;
        }
        if (hit) {
            amSndPlay(SOUND_MAP_MOVE, NULL);
            frontMapSelectLocation(next);
        } else if (left || right || up || down) {
            amSndPlay(SOUND_MAP_BLOCKED, NULL);
        }
    }
    if (gMapMoveTimer != 0) {
        gMapMoveTimer -= updateRate;
        if (gMapMoveTimer < 0) {
            gMapMoveTimer = 0;
        }
    } else {
        for (i = 0; i < updateRate; i++) {
            gMapViewX += (gMapCursorX - gMapViewX) * 0.125f;
            gMapViewY += ((gMapCursorY - 120.0f) - gMapViewY) * 0.125f;
            gMapCursorScale += (gMapLocations[gMapSelection].scale - gMapCursorScale) * 0.1f;
        }
    }
    for (i = 0; i < updateRate; i++) {
        gMapCursorX += (gMapTargetX - gMapCursorX) * 0.125f;
        gMapCursorY += (gMapTargetY - gMapCursorY) * 0.125f;
        gMapDepth += (gMapLocations[gMapSelection].depth - gMapDepth) >> 3;
    }
    i = 0;
    camStandardPersp(&frontgfx, &frontmtx);
    segment.trans.rotation.y_rotation = segment.trans.rotation.x_rotation = segment.trans.rotation.z_rotation = 0;
    segment.trans.scale = 0.5f;
    segment.trans.z_position = 0.0f;
    segment.unk28 = 0.0f;
    texDPInit(&frontgfx);
    gDPPipeSync(frontgfx++);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    while (gStarPositions[i] != -1) {
        segment.trans.x_position = gStarPositions[i++] - gMapViewX * 0.75f;
        segment.trans.y_position = 120.0f - (gStarPositions[i++] - gMapViewY * 0.75f);
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &segment, (Sprite *) frontendptrs[FRONT_PTR_STARS], 5, 255);
    }
    starfieldDrawSP(&frontgfx, 256.0f);
    camStandardPersp(&frontgfx, &frontmtx);
    location = gMapLocations;
    while (location->type != LIST_END) {
        if ((game->characters[gMapCharacter].unk64 & (1 << location->world)) || allLevelCheat) {
            location->visible = TRUE;
        } else {
            location->visible = FALSE;
        }
        if (location->world == 1 && mainGetGameFlag(0x5D)) {
            location->visible = FALSE;
        }
        if (location->type == LOCATION_OBJECT && location->visible) {
            frontMapDrawLocationObject(location->index);
        }
        location++;
    }
    location = gMapLocations;
    texDPInit(&frontgfx);
    icon = gMapIcons;
    for (i = 0; i < ICON_COUNT; i++) {
        s32 parent;

        world = icon->world;
        found = FALSE;
        if (world->parent != NO_PARENT) {
            offset.x = Sinf(icon->orbitAngle) * world->orbitRadius;
            offset.y = 0.0f;
            offset.z = Cosf(icon->orbitAngle) * world->orbitRadius * world->orbitScale;
            rotation.y_rotation = world->orbitYaw;
            rotation.x_rotation = icon->orbitPitch;
            rotation.z_rotation = icon->orbitRoll;
            pointListRPY(1, &rotation, (f32 *) &offset, (f32 *) &offset);
            icon->x = gMapIcons[world->parent].x + offset.x;
            icon->y = gMapIcons[world->parent].y + offset.y;
            icon->z = gMapIcons[world->parent].z + offset.z;
            icon->orbitAngle += world->orbitSpeed * updateRate;
            icon->orbitPitch += world->orbitPitchSpeed;
            icon->orbitRoll += world->orbitRollSpeed;
        }
        sorted[i] = icon;
        if (world->parent != NO_PARENT) {
            parent = world->parent;
        } else {
            parent = i;
        }
        while (!found && location->type != LIST_END) {
            if (location->type == LOCATION_ICON && parent == location->index &&
                (game->characters[gMapCharacter].unk64 & (1 << location->world))) {
                found = TRUE;
            }
            location++;
        }
        if (allLevelCheat) {
            found = TRUE;
        }
        icon->visible = found;
        location = gMapLocations;
        icon++;
    }
    do {
        swapped = FALSE;
        for (i = 0; i < ICON_COUNT - 1; i++) {
            if (sorted[i]->z < sorted[i + 1]->z) {
                icon = sorted[i];
                sorted[i] = sorted[i + 1];
                sorted[i + 1] = icon;
                swapped = TRUE;
            }
        }
    } while (swapped);
    segment.trans.scale = 1.0f;
    segment.unk28 = 0.0f;
    for (i = 0; i < ICON_COUNT; i++) {
        icon = sorted[i];
        frontMapScrollIconTextures(icon, updateRate);
        if (icon->visible) {
            camStandardOrtho(&frontgfx, &frontmtx);
            frontMapDrawIconDisc(icon);
        }
    }
    gDPPipeSync(frontgfx++);
    gDPSetCycleType(frontgfx++, G_CYC_1CYCLE);
    gDPSetCombineMode(frontgfx++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(frontgfx++, 0, 0, 0, 64, 0, 128);
    for (i = -3; i < 22; i++) {
        x1 = i * 50 - (s32) (gMapViewX * 1.5f);
        if (x1 < SCREEN_WIDTH && x1 + 50 > 0) {
            for (j = -2; j < 23; j++) {
                y1 = j * 50 - gMapViewY * 1.5f;
                if (y1 < SCREEN_HEIGHT && y1 + 50 > 0) {
                    frontMapFillClippedRect(x1, y1, x1 + 50, y1);
                    frontMapFillClippedRect(x1, y1, x1, y1 + 50);
                }
            }
        }
    }
    texDPInit(&frontgfx);
    gDPSetCycleType(frontgfx++, G_CYC_1CYCLE);
    gDPSetCombineMode(frontgfx++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(frontgfx++, 0, 0, 0, 255, 0, 128);
    route = gMapRoutes;
    if (viGetVideoMode() & 1) {
        aspect = 0.75f;
    } else {
        aspect = 1.0;
    }
    while (route->from != LIST_END) {
        if (gMapLocations[route->from].visible && gMapLocations[route->to].visible) {
            x1 = (s32) (route->points[0][0] * aspect) - (s32) (gMapViewX * aspect) + 160;
            y1 = route->points[0][1] - (s32) gMapViewY;
            x2 = (s32) (route->points[1][0] * aspect) - (s32) (gMapViewX * aspect) + 160;
            y2 = route->points[1][1] - (s32) gMapViewY;
            frontMapFillClippedRect(x1, y1, x2, y2);
            if (route->points[2][0] != -1) {
                x3 = (s32) (route->points[2][0] * aspect) - (s32) (gMapViewX * aspect) + 160;
                y3 = route->points[2][1] - (s32) gMapViewY;
                frontMapFillClippedRect(x2, y2, x3, y3);
                if (route->points[3][0] != -1) {
                    x1 = (s32) (route->points[3][0] * aspect) - (s32) (gMapViewX * aspect) + 160;
                    y1 = route->points[3][1] - (s32) gMapViewY;
                    frontMapFillClippedRect(x3, y3, x1, y1);
                }
            }
        }
        route++;
    }
    texDPTextureX(&frontgfx, NULL, 0, 0);
    camStandardOrtho(&frontgfx, &frontmtx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    while (location->type != LIST_END) {
        if (location->visible) {
            if (location->type == LOCATION_ICON) {
                x = gMapIcons[location->index].x - (s32) gMapViewX;
                y = 120 - gMapIcons[location->index].y + (s32) gMapViewY;
            } else {
                x = currentobjects[location->index].trans.x_position - (s32) gMapViewX;
                y = 120 - (currentobjects[location->index].trans.y_position - (s32) gMapViewY);
            }
            x -= 30;
            i = location->depth - gMapDepth;
            if (i > 5000) {
                i = 5000;
            }
            if (i < -5000) {
                i = -5000;
            }
            i >>= 8;
            if (i < 2 && i > 0) {
                i = 2;
            } else if (i > -2 && i < 0) {
                i = -2;
            }
            gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(frontvtx), 4, 0);
            marker = gMarkerPoints[0];
            for (j = 0; j < 4; j++) {
                frontvtx->x = x - *marker++;
                frontvtx->y = *marker++ * i + y;
                frontvtx->z = 0;
                frontvtx->r = 0;
                frontvtx->g = 160;
                frontvtx->b = 0;
                frontvtx->a = 255;
                frontvtx++;
            }
            gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gMapMarkerTriangles), 2, TRIN_ENABLE_TEXTURE);
        }
        location++;
    }
    location = gMapLocations;
    i = 0;
    while (location->type != LIST_END) {
        if (location->type == LOCATION_ICON) {
            x = gMapIcons[location->index].x;
            y = gMapIcons[location->index].y;
        } else {
            x = currentobjects[location->index].trans.x_position;
            y = currentobjects[location->index].trans.y_position;
        }
        x = x - (s32) gMapViewX + 160;
        y -= gMapViewY;
        fontUseFont(2);
        if (i == gMapSelection) {
            fontColour(255, 255, 0, 255, 255);
        } else {
            fontColour(0, 255, 0, 255, 255);
        }
        if (location->visible) {
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, x, y + 21, frontGetWorldName(location->world), 4);
#else
            fontPrintXY(&frontgfx, x + 30, y - 15, frontGetWorldName(location->world), 0);
#endif
            fontUseFont(3);
            if (i == gMapSelection) {
                fontColour(98, 98, 0, 255, 255);
            } else {
                fontColour(0, 98, 0, 255, 255);
            }
#ifndef VERSION_jpn
            sprintf(text, "(%03d, %03d)", x - 160, y - 120);
            fontPrintXY(&frontgfx, x + 27, y + 6, text, 0);
            sprintf(text, "%04d", location->depth - gMapLocations[gMapSelection].depth);
            fontPrintXY(&frontgfx, x + 27, y + 15, text, 0);
#endif
        }
        location++;
        i++;
    }
    frontMapDrawCursor();
    camSetView(&frontgfx, NULL);
    camStandardPersp(&frontgfx, &frontmtx);
    frontMapUpdateCharacter(updateRate);
    rcpClearZBuffer(&frontgfx, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, TRUE);
    camStandardPersp(&frontgfx, &frontmtx);
    frontDrawObj(FRONT_ITEM_CHARACTER);
    frontDrawObj(FRONT_ITEM_SHIP);
    camSetFOV(52.0f, TRUE);
    starfieldMove(0.5f - (gMapViewX - oldViewX), gMapViewY - oldViewY, 0.0f, updateRate);
    currentobjects[16].trans.rotation.y_rotation += updateRate * 256;
    currentobjects[17].trans.rotation.y_rotation += updateRate << 7;
    currentobjects[18].trans.rotation.y_rotation -= updateRate * 160;
    currentobjects[14].trans.rotation.y_rotation += updateRate << 8;
    currentobjects[44].trans.rotation.y_rotation += updateRate << 7;
    currentobjects[15].trans.rotation.y_rotation += updateRate << 8;
    currentobjects[20].trans.rotation.y_rotation += updateRate << 8;
    currentobjects[43].trans.rotation.y_rotation += updateRate << 8;
    currentobjects[43].trans.rotation.x_rotation += updateRate << 5;
    if (gMapFromPause == TRUE && (joyGetPressed(gMapPlayer) & B_BUTTON)) {
        pauseSetScreen(1);
        gMapLeaving = TRUE;
    }
}

void frontMapSelectLocation(s32 index) {
    MapLocation *location;

    location = &gMapLocations[index];
    gMapSelection = index;
    if (location->type == LOCATION_ICON) {
        gMapTargetX = gMapIcons[location->index].x;
        gMapTargetY = gMapIcons[location->index].y;
    } else {
        gMapTargetX = currentobjects[location->index].trans.x_position;
        gMapTargetY = currentobjects[location->index].trans.y_position;
    }
    if (gMapMoveTimer == 0) {
        gMapMoveTimer = MAP_MOVE_TICKS;
    }
}

void frontMapScrollIconTextures(MapIcon *icon, s32 updateRate) {
    s32 i;
    s32 scrollU;
    s32 scrollV;
    s32 maskU;
    s32 maskV;
    s32 u;
    s32 v;
    s32 u1;
    s32 v1;
    s32 u2;
    s32 v2;
    WorldIcon *world;
    Triangle *overlayTriangle;
    Triangle *triangle;

    world = icon->world;
    if (icon->overlay != NULL) {
        overlayTriangle = icon->overlayTriangles;
        scrollU = world->overlayScrollU * updateRate;
        scrollV = world->overlayScrollV * updateRate;
        maskU = (icon->overlay->width << 5) - 1;
        maskV = (icon->overlay->height << 5) - 1;
        for (i = 0; i < ICON_FACES; i++) {
            u = overlayTriangle->uv0.u;
            v = overlayTriangle->uv0.v;
            u1 = overlayTriangle->uv1.u - u;
            v1 = overlayTriangle->uv1.v - v;
            u2 = overlayTriangle->uv2.u - u;
            v2 = overlayTriangle->uv2.v - v;
            u = (u + scrollU) & maskU;
            v = (v + scrollV) & maskV;
            overlayTriangle->uv0.u = u;
            overlayTriangle->uv0.v = v;
            overlayTriangle->uv1.u = u1 + u;
            overlayTriangle->uv1.v = v1 + v;
            overlayTriangle->uv2.u = u2 + u;
            overlayTriangle->uv2.v = v2 + v;
            overlayTriangle++;
        }
    }
    icon->scrollTimer -= updateRate;
    if (icon->texture != NULL && icon->scrollTimer < 0) {
        triangle = icon->triangles;
        icon->scrollTimer += world->scrollDelay;
        scrollU = world->scrollU;
        scrollV = world->scrollV;
        maskU = (icon->texture->width << 5) - 1;
        maskV = (icon->texture->height << 5) - 1;
        for (i = 0; i < ICON_FACES; i++) {
            u = triangle->uv0.u;
            v = triangle->uv0.v;
            u1 = triangle->uv1.u - u;
            v1 = triangle->uv1.v - v;
            u2 = triangle->uv2.u - u;
            v2 = triangle->uv2.v - v;
            u = (u + scrollU) & maskU;
            v = (v + scrollV) & maskV;
            triangle->uv0.u = u;
            triangle->uv0.v = v;
            triangle->uv1.u = u1 + u;
            triangle->uv1.v = v1 + v;
            triangle->uv2.u = u2 + u;
            triangle->uv2.v = v2 + v;
            triangle++;
        }
    }
}

void frontMapFillClippedRect(s16 x1, s16 y1, s16 x2, s16 y2) {
    s32 temp;

    if (x2 < x1) {
        temp = x1;
        x1 = x2;
        x2 = temp;
    }
    if (y2 < y1) {
        temp = y1;
        y1 = y2;
        y2 = temp;
    }
    if (x2 == x1) {
        x2++;
    }
    y2++;
    if (x1 < 0) {
        x1 = 0;
    }
    if (x2 >= SCREEN_WIDTH) {
        x2 = SCREEN_WIDTH - 1;
    }
    if (y1 < 0) {
        y1 = 0;
    }
    if (y2 >= SCREEN_HEIGHT) {
        y2 = SCREEN_HEIGHT - 1;
    }
    if (x2 > 0 && x1 < SCREEN_WIDTH - 1 && y2 > 0 && y1 < SCREEN_HEIGHT - 1) {
        gDPFillRectangle(frontgfx++, x1, y1, x2, y2);
    }
}

void frontMapDrawIconDisc(MapIcon *icon) {
    WorldIcon *world;
    Matrix matrix;
    f32 scale;

    world = icon->world;
    scale = 1.0f - icon->z * 0.5f / 60.0f;
    camCopyOrthoMatrix(matrix);
    matrixScale(scale, scale, scale, matrix);
    matrixTranslate(icon->x - gMapViewX, 120.0f - (icon->y - gMapViewY), 0.0f, matrix);
    mathMtxF2L(matrix, frontmtx);
    gSPMatrixDKR(frontgfx++, OS_PHYSICAL_TO_K0(frontmtx), G_MTX_DKR_INDEX_0);
    frontmtx++;
    gSPVertexJFG(frontgfx++, OS_PHYSICAL_TO_K0(icon->vertices), ICON_POINTS, 0);
    texDPTextureX(&frontgfx, icon->texture, 1, 0);
    gSPPolygon(frontgfx++, OS_PHYSICAL_TO_K0(icon->triangles), 16, TRIN_ENABLE_TEXTURE);
    gSPPolygon(frontgfx++, OS_PHYSICAL_TO_K0(&icon->triangles[16]), ICON_FACES - 16, TRIN_ENABLE_TEXTURE);
    if (icon->overlay != NULL) {
        camCopyOrthoMatrix(matrix);
        matrixScale(scale, scale, scale, matrix);
        matrixTranslate(icon->x - gMapViewX, 120.0f - (icon->y - gMapViewY), 0.0f, matrix);
        mathMtxF2L(matrix, frontmtx);
        gSPMatrixDKR(frontgfx++, OS_PHYSICAL_TO_K0(frontmtx), G_MTX_DKR_INDEX_0);
        frontmtx++;
        gSPVertexJFG(frontgfx++, OS_PHYSICAL_TO_K0(icon->overlayVertices), ICON_POINTS, 0);
        gDPPipeSync(frontgfx++);
        texDPTextureX(&frontgfx, icon->overlay, 5, 0);
        gDPSetPrimColorRGBA(frontgfx++, world->overlayColour);
        gSPPolygon(frontgfx++, OS_PHYSICAL_TO_K0(icon->overlayTriangles), 16, TRIN_ENABLE_TEXTURE);
        gSPPolygon(frontgfx++, OS_PHYSICAL_TO_K0(&icon->overlayTriangles[16]), ICON_FACES - 16, TRIN_ENABLE_TEXTURE);
    }
}

void frontMapUpdateCharacter(s32 updateRate) {
    s32 oldAngle;
    s32 angle;
    s32 oldCharacter;
    s32 wrap;
    s32 changed;
    s32 i;
    s32 world;
    s32 found;
    Game *game;
    MapLocation *location;
    FrontEndObject *object;

    if (gCharacterDelay > updateRate) {
        gCharacterDelay -= updateRate;
    } else {
        gCharacterDelay = 0;
    }
    changed = FALSE;
    if ((joyGetPressed(gMapPlayer) & L_CBUTTONS) && gCharacterDelay == 0 && !gMapLeaving) {
        oldCharacter = gMapCharacter;
        gMapCharacter = frontGetSelectableCharacter(gMapCharacter, -1);
        if (oldCharacter != gMapCharacter) {
            gCharacterAngle -= 0x8000;
            gCharacterSpin = -1;
            gCharacterDelay = MAP_CHARACTER_DELAY;
            changed = TRUE;
        }
    } else if ((joyGetPressed(gMapPlayer) & R_CBUTTONS) && gCharacterDelay == 0 && !gMapLeaving) {
        oldCharacter = gMapCharacter;
        gMapCharacter = frontGetSelectableCharacter(gMapCharacter, 1);
        if (oldCharacter != gMapCharacter) {
            gCharacterAngle += 0x8000;
            gCharacterSpin = 1;
            gCharacterDelay = MAP_CHARACTER_DELAY;
            changed = TRUE;
        }
    }
    if (changed) {
        game = mainGetGame();
        world = levelGetWorld(game->characters[gMapCharacter].unk74.upper11);
        found = FALSE;
        i = 0;
        location = gMapLocations;
        while (location->type != LIST_END && !found) {
            if (world == location->world) {
                found = TRUE;
                frontMapSelectLocation(i);
            } else {
                i++;
                location++;
            }
        }
    }
    object = &currentobjects[FRONT_ITEM_CHARACTER];
    angle = object->trans.rotation.y_rotation;
    oldAngle = angle;
    if (gCharacterSpin == -1 && angle < gCharacterAngle) {
        angle += 0x10000;
        wrap = 1;
    } else if (gCharacterSpin == 1 && angle > gCharacterAngle) {
        angle -= 0x10000;
        wrap = 2;
    } else {
        wrap = 0;
    }
    for (i = 0; i < updateRate; i++) {
        angle += (gCharacterAngle - angle) >> 4;
    }
    object->trans.rotation.y_rotation = angle;
    if (wrap == 1) {
        angle -= 0x10000;
    } else if (wrap == 2) {
        angle += 0x10000;
    }
    if (angle < 0) {
        angle += 0x8000;
    }
    if (oldAngle < 0) {
        oldAngle += 0x8000;
    }
    if ((gCharacterSpin == 1 && oldAngle <= 0x4000 && angle > 0x4000) ||
        (gCharacterSpin == -1 && oldAngle > 0x4000 && angle <= 0x4000)) {
        frontMapSetCharacterTexFrame((Object *) frontendptrs[FRONT_PTR_CHARACTER], gMapCharacter << 8, 3);
    }
}

void frontMapSetCharacterTexFrame(Object *obj, s32 frame, s32 frameCount) {
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelTextureState *state;
    TextureHeader *texture;
    s16 *offsets;
    s32 i;
    s32 index;

    modInst = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
    model = modInst->objModel;
    state = modInst->unk74;
    frameCount <<= 8;
    if (state != NULL) {
        offsets = modInst->unk78[modInst->unkB];
        for (i = 0; i < model->unk2C; i++) {
            index = state->unk4 & 0xFF;
            texture = model->textures[index].texture;
            if ((state->unk4 & 0x10000) && texture->numOfTextures == frameCount) {
                state->unk0 = frame;
                if (state->unk2 >= 0) {
                    frame += 0x100;
                    if (frame >= texture->numOfTextures) {
                        frame -= 0x100;
                    }
                    state->unk2 = frame;
                }
            }
            index = state->unk2;
            if (index >= 0) {
                *offsets++ = (index >> 8) * texture->textureSize;
            }
            *offsets++ = (state->unk0 >> 8) * texture->textureSize;
            state++;
        }
    }
}

void frontMapDrawLocationObject(s32 index) {
    FrontEndObject *item;
    Object *obj;

    item = &currentobjects[index];
    obj = (Object *) frontendptrs[item->trans.flags];
    if (item->trans.flags == FRONT_PTR_LIT_OBJECT) {
        lightObject(obj, OBJ_MODELS(obj)[0], OBJ_LIGHTING(obj), NULL);
    }
    obj->segment.trans.x_position = item->trans.x_position - gMapViewX;
    obj->segment.trans.y_position = 120.0f - (item->trans.y_position - gMapViewY);
    obj->segment.trans.rotation.y_rotation = item->trans.rotation.y_rotation;
    obj->segment.trans.rotation.x_rotation = item->trans.rotation.x_rotation;
    obj->segment.trans.rotation.z_rotation = item->trans.rotation.z_rotation;
    OBJ_MODEL_INDEX(obj) = item->unk1C;
    obj->segment.trans.scale = item->trans.scale;
    objPrintObject(&frontgfx, &frontmtx, &frontvtx, obj);
}

void frontMapDrawCursor(void) {
    s32 i;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 cursorX;
    s32 cursorY;
    s32 viewX;
    s32 viewY;
    s16 *edge;

    edge = gCursorEdges[0];
    texDPInit(&frontgfx);
    gDPSetCycleType(frontgfx++, G_CYC_1CYCLE);
    gDPSetCombineMode(frontgfx++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(frontgfx++, 0, 0, 0, 255, 0, 128);
    cursorX = gMapCursorX;
    cursorY = gMapCursorY;
    viewX = gMapViewX;
    viewY = gMapViewY;
    for (i = 0; i < 8; i++) {
        x1 = *edge++ * gMapCursorScale + cursorX - viewX + 160.0f;
        y1 = *edge++ * gMapCursorScale + cursorY - viewY;
        x2 = *edge++ * gMapCursorScale + cursorX - viewX + 160.0f;
        y2 = *edge++ * gMapCursorScale + cursorY - viewY;
        if (x1 < 0) {
            x1 = 0;
        }
        if (y1 < 0) {
            y1 = 0;
        }
        if (x2 > SCREEN_WIDTH) {
            x2 = SCREEN_WIDTH;
        }
        if (y2 > SCREEN_HEIGHT) {
            y2 = SCREEN_HEIGHT;
        }
        if (x2 >= 0 && y2 >= 0 && x1 <= SCREEN_WIDTH && y1 <= SCREEN_HEIGHT) {
            gDPFillRectangle(frontgfx++, x1, y1, x2 + 1, y2 + 1);
        }
    }
    texDPInit(&frontgfx);
}

void frontMapBuildIconDisc(WorldIcon *world) {
    MapIcon *icon;
    s32 i;
    s32 angle;
    s32 size;
    s32 overlaySize;
    s32 u;
    s32 v;
    f32 sine;
    f32 cosine;
    f32 overlayRadius;
    Triangle *triangle;
    Triangle *overlayTriangle;
    Vertex *vertex;
    Vertex *overlayVertex;
    s32 nextAngle;
    s32 point;
    s32 nextPoint;

    icon = &gMapIcons[gMapIconCount++];
    icon->x = world->x;
    icon->y = world->y;
    icon->z = 0;
    icon->scrollTimer = 0;
    icon->texture = (TextureHeader *) frontendptrs[world->texture];
    if (world->overlay != -1) {
        icon->overlay = (TextureHeader *) frontendptrs[world->overlay];
    } else {
        icon->overlay = NULL;
    }
    icon->world = world;
    icon->orbitPitch = world->orbitPitch;
    icon->orbitRoll = world->orbitRoll;
    size = (icon->texture->width >> 1) - 1;
    if (icon->overlay != NULL) {
        overlaySize = (icon->overlay->width >> 1) - 1;
    }
    overlayRadius = world->radius + 3.0f;
    triangle = icon->triangles;
    overlayTriangle = icon->overlayTriangles;
    vertex = icon->vertices;
    overlayVertex = icon->overlayVertices;
    vertex->x = overlayVertex->x = 0;
    vertex->y = overlayVertex->y = 0;
    vertex->z = overlayVertex->z = 0;
    vertex->r = gIconShades[0];
    /* The overlay uses the fixed-point colour scale at unity. */
    overlayVertex->r = (gOverlayShades[0] * 256) >> 8;
    vertex->g = gIconShades[0];
    overlayVertex->g = (gOverlayShades[0] * 256) >> 8;
    vertex->b = gIconShades[0];
    overlayVertex->b = (gOverlayShades[0] * 256) >> 8;
    vertex->a = overlayVertex->a = 255;
    vertex++;
    overlayVertex++;
    angle = 0;
    u = mathRnd(0, 32) << 5;
    v = mathRnd(0, 32) << 5;
    for (i = 1; i < ICON_POINTS; i++) {
        sine = Sinf(angle);
        cosine = Cosf(angle);
        vertex->x = world->radius * sine;
        vertex->y = world->radius * cosine;
        vertex->z = overlayVertex->z = 0;
        overlayVertex->x = overlayRadius * sine;
        overlayVertex->y = overlayRadius * cosine;
        vertex->r = gIconShades[i];
        vertex->g = gIconShades[i];
        vertex->b = gIconShades[i];
        vertex->a = overlayVertex->a = 255;
        nextAngle = angle + ICON_ANGLE_STEP;
        overlayVertex->r = (gOverlayShades[i] * 256) >> 8;
        overlayVertex->g = (gOverlayShades[i] * 256) >> 8;
        overlayVertex->b = (gOverlayShades[i] * 256) >> 8;
        vertex++;
        overlayVertex++;
        point = i;
        nextPoint = i + 1;
        triangle->flags = overlayTriangle->flags = BACKFACE_DRAW;
        triangle->vi0 = overlayTriangle->vi0 = 0;
        triangle->vi1 = overlayTriangle->vi1 = point;
        triangle->vi2 = overlayTriangle->vi2 = nextPoint;
        triangle->uv0.u = (size + 1) << 5;
        triangle->uv0.v = (size + 1) << 5;
        triangle->uv1.u = ((size + 1) << 5) + (size << 5) * sine;
        triangle->uv1.v = ((size + 1) << 5) + (size << 5) * cosine;
        triangle->uv2.u = Sinf(nextAngle) * (size << 5) + ((size + 1) << 5);
        triangle->uv2.v = Cosf(nextAngle) * (size << 5) + ((size + 1) << 5);
        triangle++;
        overlayTriangle->uv0.u = ((overlaySize + 1) << 5) + u;
        overlayTriangle->uv0.v = ((overlaySize + 1) << 5) + v;
        overlayTriangle->uv1.u = ((overlaySize + 1) << 5) + (overlaySize << 3) * sine + u;
        overlayTriangle->uv1.v = ((overlaySize + 1) << 5) + (overlaySize << 5) * cosine + v;
        overlayTriangle->uv2.u = Sinf(nextAngle) * (overlaySize << 3) + ((overlaySize + 1) << 5) + u;
        overlayTriangle->uv2.v = Cosf(nextAngle) * (overlaySize << 5) + ((overlaySize + 1) << 5) + v;
        overlayTriangle++;
        angle += ICON_ANGLE_STEP;
    }
    overlayTriangle--;
    triangle--;
    overlayTriangle->vi2 = 1;
    triangle->vi2 = 1;
}
