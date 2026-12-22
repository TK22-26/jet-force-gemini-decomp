// RunLink resolves these imports on load. Keep the original header prototypes.
/* PAL uses the 50 Hz delays and a different layout for the localized text. */
#ifdef VERSION_pal
#define STATS_REGION(ntsc, pal) (pal)
#define STATS_TEXT(id) ((id) + 1)
#else
#define STATS_REGION(ntsc, pal) (ntsc)
#define STATS_TEXT(id) (id)
#endif

#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define frontGetMode rl_frontGetMode
#define frontDrawObj rl_frontDrawObj
#define sortByKills rl_sortByKills
#define sortPlayers rl_sortPlayers
#define objAnimSetMove rl_objAnimSetMove
#define objAnimDframe rl_objAnimDframe
#define camStandardOrtho rl_camStandardOrtho
#define camStandardPersp rl_camStandardPersp
#define camSetNo rl_camSetNo
#define camSetView rl_camSetView
#define camSetFOV rl_camSetFOV
#define camOverrideProjScales rl_camOverrideProjScales
#define camDo2DSprite rl_camDo2DSprite
#define pauseClearScreen rl_pauseClearScreen
#define texDPInit rl_texDPInit
#define amSndPlay rl_amSndPlay
#define mainChangeLevel rl_mainChangeLevel
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define joyGetPressed rl_joyGetPressed
#define instScreenToSpriteCoord rl_instScreenToSpriteCoord
#define instSpriteToScreenCoord rl_instSpriteToScreenCoord
#define frontGetTime rl_frontGetTime
#define sprintf rl_sprintf
#ifdef VERSION_jpn
#define frontPrintFixedWidthTime rl_frontPrintFixedWidthTime
#endif
#define numberOfPlayers rl_numberOfPlayers
#define orderedPlayers rl_orderedPlayers
#define multiPlayer rl_multiPlayer
#define frontendptrs rl_frontendptrs
#define runInOneFrame rl_runInOneFrame
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontvtx rl_frontvtx
#define front_text rl_front_text

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "font.h"
#include "joy.h"
#include "main.h"
#include "models.h"
#include "textures.h"
#include "overlays/overlay40.h"

#define STATS_PLAYER_COUNT 4
#define STATS_MAX_SCORE 50000
#ifdef VERSION_jpn
#define STATS_MAX_PIPS 60
#define STATS_MAX_COLUMNS 15
#define STATS_COLUMN_WIDTH 5
#else
#define STATS_MAX_PIPS 20
#define STATS_MAX_COLUMNS 5
#define STATS_COLUMN_WIDTH 9
#endif

// Columns slide between these x positions when the page changes.
#define STATS_COLUMN_LEFT_HIDDEN -220
#define STATS_COLUMN_RIGHT_HIDDEN 380
#define STATS_COLUMN_X 80

#define STATS_ROW_Y 100
#define STATS_TABLE_ROW_Y 110
#define STATS_ROW_HEIGHT 26

// frontGetMode values for the multiplayer result screens.
#define STATS_MODE_18 18
#define STATS_MODE_19 19
#define STATS_MODE_20 20
#define STATS_MODE_21 21
#define STATS_MODE_22 22

#define FRONT_ITEM_PLACE 130
#define FRONT_ITEM_PLAYER 131
#define FRONT_ITEM_BAR 132
#define FRONT_ITEM_PIP 133
#define FRONT_ITEM_STAR 134

#define BAR_TEXTURE 4
#define BAR_FULL_TURN 0x10000
#define BAR_FLIP_ANGLE 0xB700

typedef enum StatsPage {
    STATS_PAGE_NONE,
    STATS_PAGE_RESULTS,
    STATS_PAGE_KILLS,
    STATS_PAGE_PLACES,
    STATS_PAGE_TOTALS,
    STATS_PAGE_EXIT
} StatsPage;

/* MultiPlayer with the unsigned counters used by this screen. Size: 0xA0 bytes */
typedef struct StatsPlayer {
    /* 0x00 */ u16 kills[STATS_PLAYER_COUNT];
    /* 0x08 */ s16 unk8[4];
    /* 0x10 */ s16 points;
    /* 0x12 */ u8 playerCharacter;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ u8 place; // Starts from 1
    /* 0x15 */ u8 unk15;
    /* 0x16 */ MultiCharacter character;
    /* 0x8C */ u8 playerNo;
    /* 0x8D */ u8 pad8D[3];
    /* 0x90 */ s32 time;
    /* 0x94 */ u16 places[STATS_PLAYER_COUNT];
    /* 0x9C */ u16 score;
    /* 0x9E */ u8 pad9E[2];
} StatsPlayer;

/* A sprite is drawn from a whole object header. objects.c gives its size as 0xB4 bytes. */
typedef struct StatsSprite {
    /* 0x00 */ Object obj;
    /* 0xA4 */ u8 padA4[0xB4 - 0xA4];
} StatsSprite;

extern StatsPlayer multiPlayer[4];
extern StatsPlayer *orderedPlayers[4];
extern u8 numberOfPlayers;
extern s32 frontendptrs[180];
extern s32 runInOneFrame;
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern char **front_text;

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
s32 frontGetMode(void);
void frontDrawObj(s32 index);
void sortByKills(void);
void sortPlayers(s32 mode);
void pauseClearScreen(void);
s32 objAnimSetMove(Object *obj, s32 move, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void camStandardPersp(Gfx **dList, Mtx **mtx);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camDo2DSprite(Gfx **gfx, Mtx **mtx, Vertex **vtx, ObjectSegment *segment, Sprite *sprite, s32 flags, u8 opacity);
void instScreenToSpriteCoord(s32 *x, s32 *y);
void instSpriteToScreenCoord(s32 *x, s32 *y);
void frontGetTime(s32 time, char *minuteText, char *secondText, char *hundredthText);
int sprintf(char *s, const char *format, ...);
#ifdef VERSION_jpn
void frontPrintFixedWidthTime(s32 x, s32 y, char *minutes, char *seconds, char *fraction, char separator);
#endif

s16 gStatsBarItems[] = { 67, 68, -1 };
s16 gStatsObjects[] = { 31, 46, -1 };
s16 gStatsItems[] = {
    101, FRONT_ITEM_PLACE, FRONT_ITEM_PLAYER, FRONT_ITEM_BAR, FRONT_ITEM_PIP, FRONT_ITEM_STAR, -1,
};
// One colour for each column of pips, starting from the right.
u32 gStatsPipColours[] = {
#ifdef VERSION_jpn
    0xFFFFFFFF, 0xF7F7F7FF, 0xEFEFEFFF, 0xE7E7E7FF, 0xDFDFDFFF, 0xD7D7D7FF, 0xCFCFCFFF,
    0xB7B7B7FF, 0xBFBFBFFF, 0xA7A7A7FF, 0x9F9F9FFF, 0x979797FF, 0x8F8F8FFF, 0x777777FF,
    0x7F7F7FFF, 0x676767FF, 0x5F5F5FFF, 0x575757FF, 0x4F4F4FFF, 0x474747FF,
#else
    0xFFFFFFFF, 0xDFDFDFFF, 0xBFBFBFFF, 0x9F9F9FFF, 0x7F7F7FFF, 0x5F5F5FFF,
#endif
};
// Points awarded for each place.
s8 gStatsPlacePoints[] = { 4, 2, 1, 0 };

s16 gStatsColumnX[2];
s8 gStatsPage;
s8 gStatsNextPage;
s16 gStatsTitles[8];
u8 gStatsTitleFade[8];
s16 gStatsStartDelay;
s16 gStatsBarTiltList[12];
s32 gStatsBarAngle;
s32 gStatsBarTarget;
s8 gStatsBarFrame;
s8 gStatsBarNextFrame;
s16 gStatsPipDelay;
u16 gStatsPips[STATS_PLAYER_COUNT];
s32 gStatsMode;

void frontMultiStatsPointsPage(s32 updateRate);
void frontMultiStatsKillsPage(s32 updateRate);
void frontMultiStatsTimesPage(s32 updateRate);
void frontMultiStatsPlacesPage(s32 updateRate);
void frontMultiStatsTotalsPage(s32 updateRate);

void frontInitMultiStats(void) {
    s32 i;
    s32 score;
    s32 place;

    loadFrontEndList(gStatsItems);
    setupFrontEndList(gStatsObjects);
    loadFrontEndList(gStatsBarItems);
    gStatsTitles[STATS_PAGE_NONE] = -1;
    gStatsTitles[STATS_PAGE_EXIT] = -1;
    gStatsPage = STATS_PAGE_RESULTS;
    gStatsNextPage = STATS_PAGE_NONE;
    gStatsColumnX[0] = STATS_COLUMN_LEFT_HIDDEN;
    gStatsColumnX[1] = STATS_COLUMN_RIGHT_HIDDEN;
    gStatsStartDelay = STATS_REGION(30, 25);
    switch (frontGetMode()) {
        case STATS_MODE_18:
        case STATS_MODE_19:
            sortByKills();
            break;
        case STATS_MODE_20:
            sortPlayers(4);
            break;
        case STATS_MODE_21:
            sortPlayers(4);
            break;
        case STATS_MODE_22:
            sortPlayers(4);
            break;
    }
    for (i = 0; i < numberOfPlayers; i++) {
        place = (orderedPlayers[i]->place - 1) & 3;
        score = orderedPlayers[i]->score + gStatsPlacePoints[place];
        if (score > STATS_MAX_SCORE) {
            score = STATS_MAX_SCORE;
        }
        orderedPlayers[i]->score = score;
        orderedPlayers[i]->places[place]++;
    }
    objAnimSetMove((Object *) frontendptrs[FRONT_ITEM_BAR], 0, 1.0f);
    runInOneFrame = TRUE;
}

void frontMultiStats(s32 updateRate) {
    s32 i;
    s32 finished;
    s32 lastPage;
    s32 lastNextPage;
    s32 lastAngle;
    s32 index;
    Object *obj;
    s16 *offsets;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelTextureState *state;
    TextureHeader *tex;
    s32 j; // Unused, but it has a stack slot

    finished = FALSE;
    camStandardOrtho(&frontgfx, &frontmtx);
    pauseClearScreen();
    texDPInit(&frontgfx);
    gStatsMode = frontGetMode();
    if (gStatsStartDelay >= 0) {
        gStatsStartDelay -= updateRate;
        if (gStatsStartDelay < 0) {
            amSndPlay(452, NULL);
        }
    } else {
        lastPage = gStatsPage;
        lastNextPage = gStatsNextPage;
        switch (gStatsPage) {
            case STATS_PAGE_RESULTS:
                switch (gStatsMode) {
                    case STATS_MODE_18:
                    case STATS_MODE_19:
                        gStatsBarNextFrame = 0;
                        sortByKills();
                        frontMultiStatsPointsPage(updateRate);
                        break;
                    case STATS_MODE_20:
                        gStatsBarNextFrame = 0;
                        sortPlayers(4);
                        frontMultiStatsTimesPage(updateRate);
                        break;
                    case STATS_MODE_21:
                        gStatsBarNextFrame = 1;
                        sortPlayers(4);
                        frontMultiStatsTimesPage(updateRate);
                        break;
                    case STATS_MODE_22:
                        gStatsBarNextFrame = 2;
                        sortPlayers(4);
                        frontMultiStatsPointsPage(updateRate);
                        break;
                }
                break;
            case STATS_PAGE_KILLS:
                gStatsBarNextFrame = 0;
                frontMultiStatsKillsPage(updateRate);
                break;
            case STATS_PAGE_PLACES:
                gStatsBarNextFrame = 4;
                frontMultiStatsPlacesPage(updateRate);
                break;
            case STATS_PAGE_TOTALS:
                gStatsBarNextFrame = 6;
                sortPlayers(3);
                frontMultiStatsTotalsPage(updateRate);
                if (gStatsPage >= STATS_PAGE_EXIT) {
                    finished = TRUE;
                }
                break;
        }
        if (gStatsNextPage != STATS_PAGE_NONE && lastNextPage != gStatsNextPage) {
            amSndPlay(452, NULL);
        }
        if (lastPage != gStatsPage) {
            amSndPlay(452, NULL);
            gStatsPipDelay = STATS_REGION(12, 10);
            gStatsBarTarget = BAR_FULL_TURN;
            if (gStatsBarAngle >= BAR_FLIP_ANGLE) {
                gStatsBarAngle -= BAR_FULL_TURN;
            }
        }
    }

    lastAngle = gStatsBarAngle;
    gStatsBarAngle += (gStatsBarTarget - gStatsBarAngle) >> 3;
    if (gStatsBarAngle >= BAR_FLIP_ANGLE && lastAngle < BAR_FLIP_ANGLE) {
        gStatsBarFrame = gStatsBarNextFrame;
    }
    camSetNo(0);
    camSetView(&frontgfx, NULL);
    camOverrideProjScales(1.0f, 1.0f);
    camSetFOV(52.0f, 1);
    camStandardPersp(&frontgfx, &frontmtx);
    gStatsBarTiltList[0] = 0x2006;
    gStatsBarTiltList[1] = gStatsBarAngle;
    gStatsBarTiltList[2] = 0x1000;
    obj = (Object *) frontendptrs[FRONT_ITEM_BAR];
    objAnimDframe(obj, -0.02f, updateRate);
    modInst = (ModelInstance_JFG *) obj->sprites[0];
    modInst->unkA = updateRate;
    model = modInst->objModel;
    state = modInst->unk74;
    offsets = modInst->unk78[modInst->unkB];
    for (i = 0; i < model->unk2C; i++) {
        index = state->unk4 & 0xFF;
        tex = model->textures[index].texture;
        if (index == BAR_TEXTURE) {
            state->unk0 = gStatsBarFrame << 8;
        }
        *offsets++ = (state->unk0 >> 8) * tex->textureSize;
        if (state->unk2 >= 0) {
            *offsets++ = (state->unk2 >> 8) * tex->textureSize;
        }
        state++;
    }
    frontDrawObj(46);
    frontDrawObj(31);
    camSetFOV(52.0f, 1);

    for (i = 0; i < 8 && gStatsStartDelay < 0; i++) {
        if (i == gStatsPage) {
            if (gStatsTitleFade[i] < 255 - updateRate * 8) {
                gStatsTitleFade[i] += updateRate * 8;
            } else {
                gStatsTitleFade[i] = 255;
            }
        } else {
            if (gStatsTitleFade[i] < updateRate * 8) {
                gStatsTitleFade[i] = 0;
            } else {
                gStatsTitleFade[i] -= updateRate * 8;
            }
        }
        if (gStatsTitles[i] != -1 && gStatsTitleFade[i] > 0) {
            fontColour(0, 0, 128, 255, gStatsTitleFade[i]);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, 181, 46, front_text[gStatsTitles[i]], ALIGN_TOP_CENTER);
#else
            fontPrintXY(&frontgfx, STATS_REGION(125, 119), 49, front_text[gStatsTitles[i]], ALIGN_TOP_LEFT);
#endif
        }
    }
    fontColour(255, 255, 255, 255, 255);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    if (finished) {
        mainChangeLevel(0, 0, 0, 8, 1, 0);
    }
}

void frontCleanupMultiStats(void) {
    freeFrontEndList(gStatsItems);
    runInOneFrame = FALSE;
}

void frontMultiStatsPointsPage(s32 updateRate) {
    s32 i;
    s32 j;
    s32 place;
    s32 points;
    s32 x;
    s32 y;
    s32 spriteY;
    s32 leaving;
    s32 addPip;
    StatsSprite sprite;
    StatsPlayer *player;
    char text[256];

    sprite.obj.segment.trans.rotation.z_rotation = 0;
    sprite.obj.segment.trans.rotation.x_rotation = 0;
    sprite.obj.segment.trans.rotation.y_rotation = 0;
    sprite.obj.segment.trans.z_position = 0.0f;
    switch (frontGetMode()) {
        default:
            gStatsTitles[gStatsPage] = STATS_TEXT(379);
            break;
        case STATS_MODE_20:
            gStatsTitles[gStatsPage] = STATS_TEXT(380);
            break;
        case STATS_MODE_22:
            gStatsTitles[gStatsPage] = STATS_TEXT(382);
            break;
    }
    leaving = FALSE;
    if (gStatsNextPage != STATS_PAGE_NONE) {
        gStatsColumnX[0] -= updateRate * 16;
        gStatsColumnX[1] += updateRate * 16;
        if (gStatsColumnX[0] < STATS_COLUMN_LEFT_HIDDEN) {
            gStatsPage = gStatsNextPage;
            leaving = TRUE;
            gStatsNextPage = STATS_PAGE_NONE;
        }
    } else {
        gStatsColumnX[0] += updateRate * 16;
        if (gStatsColumnX[0] > STATS_COLUMN_X) {
            gStatsColumnX[0] = STATS_COLUMN_X;
        }
        gStatsColumnX[1] -= updateRate * 16;
        if (gStatsColumnX[1] < STATS_COLUMN_X) {
            gStatsColumnX[1] = STATS_COLUMN_X;
        } else {
            gStatsPips[0] = 0;
            gStatsPips[1] = 0;
            gStatsPips[2] = 0;
            gStatsPips[3] = 0;
        }
    }

    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
#ifndef VERSION_jpn
    fontUseFont(FONT_LARGE);
#endif
    addPip = FALSE;
    y = STATS_ROW_Y;
    if (gStatsPips[0] < gStatsPlacePoints[0] && gStatsColumnX[0] == STATS_COLUMN_X &&
        gStatsColumnX[1] == STATS_COLUMN_X) {
        gStatsPipDelay -= updateRate;
        if (gStatsPipDelay < 0) {
            gStatsPipDelay += STATS_REGION(12, 10);
            amSndPlay(451, NULL);
            addPip = TRUE;
        }
    }
    for (i = 0; i < numberOfPlayers; i++) {
        player = orderedPlayers[i];
        points = player->points;
        place = (player->place - 1) & 3;
        if (addPip && gStatsPips[i] < gStatsPlacePoints[place]) {
            gStatsPips[i]++;
        }
        x = gStatsColumnX[i & 1];
        spriteY = y;
        instScreenToSpriteCoord(&x, &spriteY);
#ifdef VERSION_jpn
        sprite.obj.segment.trans.x_position = x - 12;
        sprite.obj.segment.trans.y_position = spriteY - 1;
#else
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
#endif
        sprite.obj.segment.unk28 = place;
        sprite.obj.segment.trans.scale = 0.75f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLACE], 0, 255);
#ifdef VERSION_jpn
        sprite.obj.segment.trans.x_position = x + 25;
        sprite.obj.segment.trans.y_position += 3.0f;
#else
        sprite.obj.segment.trans.x_position += 40.0f;
#endif
        sprite.obj.segment.unk28 = player->playerNo;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLAYER], 0, 255);
        instSpriteToScreenCoord(&x, &spriteY);
#ifdef VERSION_jpn
        sprintf(text, "%d%s", points, front_text[334]);
        fontPrintXY(&frontgfx, x + 122, y - 2, text, ALIGN_TOP_RIGHT);
        sprintf(text, "+%d", gStatsPips[i]);
        fontPrintXY(&frontgfx, x + 158, y - 2, text, ALIGN_TOP_LEFT);
        spriteY = y + 7;
        instScreenToSpriteCoord(&x, &spriteY);
        sprite.obj.segment.trans.x_position = x + 150;
        sprite.obj.segment.trans.y_position = spriteY + 3;
#else
        x += STATS_REGION(88, 83);
        sprintf(text, "%d", points);
        fontPrintXY(&frontgfx, x - 2, y, text, ALIGN_TOP_RIGHT);
        fontPrintXY(&frontgfx, x + STATS_REGION(2, 8), y, front_text[STATS_TEXT(334)], ALIGN_TOP_LEFT);
        x += STATS_REGION(42, 58);
        sprintf(text, "+%d", gStatsPips[i]);
        fontPrintXY(&frontgfx, x, y, text, ALIGN_TOP_LEFT);
        x += 28;
        spriteY = y + 5;
        instScreenToSpriteCoord(&x, &spriteY);
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
#endif
        sprite.obj.segment.unk28 = 0.0f;
        sprite.obj.segment.trans.scale = 1;
        for (j = 0; j < gStatsPips[i]; j++) {
            if (j == gStatsPips[i] - 1) {
                sprite.obj.segment.unk28 = 1.0f;
            }
            camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PIP], 0, 255);
            sprite.obj.segment.trans.y_position += 4.0f;
        }
        if (!leaving) {
            if (joyGetPressed(player->playerNo) & A_BUTTON) {
                if (gStatsMode == STATS_MODE_22) {
                    gStatsNextPage = STATS_PAGE_PLACES;
                } else {
                    gStatsNextPage = STATS_PAGE_KILLS;
                }
            }
        }
        y += STATS_ROW_HEIGHT;
    }
}

void frontMultiStatsKillsPage(s32 updateRate) {
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 spriteY;
    s32 leaving;
    StatsSprite sprite;
    StatsPlayer *player;
    char text[256];

    gStatsTitles[gStatsPage] = STATS_TEXT(385);
    sprite.obj.segment.trans.rotation.z_rotation = 0;
    sprite.obj.segment.trans.rotation.x_rotation = 0;
    sprite.obj.segment.trans.rotation.y_rotation = 0;
    sprite.obj.segment.trans.z_position = 0.0f;
    sprite.obj.segment.trans.scale = 0.75f;
    leaving = FALSE;
    if (gStatsNextPage != STATS_PAGE_NONE) {
        gStatsColumnX[0] -= updateRate * 16;
        gStatsColumnX[1] += updateRate * 16;
        if (gStatsColumnX[0] < STATS_COLUMN_LEFT_HIDDEN) {
            gStatsPage = gStatsNextPage;
            leaving = TRUE;
            gStatsNextPage = STATS_PAGE_NONE;
        }
    } else {
        gStatsColumnX[0] += updateRate * 16;
        if (gStatsColumnX[0] > STATS_COLUMN_X) {
            gStatsColumnX[0] = STATS_COLUMN_X;
        }
        gStatsColumnX[1] -= updateRate * 16;
        if (gStatsColumnX[1] < STATS_COLUMN_X) {
            gStatsColumnX[1] = STATS_COLUMN_X;
        }
    }

    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
#ifdef VERSION_jpn
    x = gStatsColumnX[1] + 53;
#else
    x = gStatsColumnX[1] + 80;
#endif
    spriteY = 84;
    instScreenToSpriteCoord(&x, &spriteY);
    sprite.obj.segment.trans.y_position = spriteY;
    for (i = 0; i < numberOfPlayers; i++) {
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.unk28 = i;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLAYER], 0, 255);
        x += 30;
    }
    y = STATS_TABLE_ROW_Y;
#ifndef VERSION_jpn
    fontUseFont(FONT_LARGE);
#endif
    for (i = 0; i < numberOfPlayers; i++) {
        player = &multiPlayer[i];
#ifdef VERSION_jpn
        x = gStatsColumnX[i & 1] + 17;
#else
        x = gStatsColumnX[i & 1] - 12;
#endif
        spriteY = y;
        instScreenToSpriteCoord(&x, &spriteY);
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
        sprite.obj.segment.unk28 = player->playerNo;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLAYER], 0, 255);
        instSpriteToScreenCoord(&x, &spriteY);
#ifdef VERSION_jpn
        x += 30;
        x += 60;
#else
        x += 30;
        fontPrintXY(&frontgfx, x, y, front_text[STATS_TEXT(334)], ALIGN_TOP_LEFT);
        x += 60;
#endif
        for (j = 0; j < numberOfPlayers; j++) {
            if (i == j) {
                fontColour(255, 64, 0, 255, 255);
            } else {
                fontColour(255, 255, 255, 255, 255);
            }
            sprintf(text, "%d", player->kills[j]);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, x - 52, y, text, ALIGN_TOP_CENTER);
#else
            fontPrintXY(&frontgfx, x, y, text, ALIGN_TOP_CENTER);
#endif
            x += 30;
        }
        if (!leaving) {
            if (joyGetPressed(player->playerNo) & A_BUTTON) {
                gStatsNextPage = STATS_PAGE_PLACES;
            }
            if (joyGetPressed(player->playerNo) & B_BUTTON) {
                gStatsNextPage = STATS_PAGE_RESULTS;
            }
        }
        y += STATS_ROW_HEIGHT;
    }
}

void frontMultiStatsTimesPage(s32 updateRate) {
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 spriteY;
    s32 leaving;
    StatsSprite sprite;
    StatsPlayer *player;
    char text[256];
#ifdef VERSION_jpn
    char minuteText[8];
    char secondText[8];
    char hundredthText[8];
#else
    char minuteText[4];
    char minuteUnit[4];
    char secondText[4];
    char secondUnit[4];
    char hundredthText[4];
    char hundredthUnit[4];
#endif

    if (gStatsMode == STATS_MODE_20) {
        gStatsTitles[gStatsPage] = STATS_TEXT(380);
    } else {
        gStatsTitles[gStatsPage] = STATS_TEXT(381);
    }
    sprite.obj.segment.trans.rotation.z_rotation = 0;
    sprite.obj.segment.trans.rotation.x_rotation = 0;
    sprite.obj.segment.trans.rotation.y_rotation = 0;
    sprite.obj.segment.trans.z_position = 0.0f;
    leaving = FALSE;
    if (gStatsNextPage != STATS_PAGE_NONE) {
        gStatsColumnX[0] -= updateRate * 16;
        gStatsColumnX[1] += updateRate * 16;
        if (gStatsColumnX[0] < STATS_COLUMN_LEFT_HIDDEN) {
            gStatsPage = gStatsNextPage;
            leaving = TRUE;
            gStatsNextPage = STATS_PAGE_NONE;
        }
    } else {
        gStatsColumnX[0] += updateRate * 16;
        if (gStatsColumnX[0] > STATS_COLUMN_X) {
            gStatsColumnX[0] = STATS_COLUMN_X;
        }
        gStatsColumnX[1] -= updateRate * 16;
        if (gStatsColumnX[1] < STATS_COLUMN_X) {
            gStatsColumnX[1] = STATS_COLUMN_X;
        } else {
            gStatsPips[0] = 0;
            gStatsPips[1] = 0;
            gStatsPips[2] = 0;
            gStatsPips[3] = 0;
        }
    }

    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    y = STATS_ROW_Y;
    if (gStatsPips[0] < gStatsPlacePoints[0] && gStatsColumnX[0] == STATS_COLUMN_X &&
        gStatsColumnX[1] == STATS_COLUMN_X) {
        gStatsPipDelay -= updateRate;
        if (gStatsPipDelay < 0) {
            gStatsPipDelay += STATS_REGION(12, 10);
            for (i = 0; i < numberOfPlayers; i++) {
                if (gStatsPips[i] < gStatsPlacePoints[i]) {
                    gStatsPips[i]++;
                }
            }
            amSndPlay(451, NULL);
        }
    }
#ifndef VERSION_jpn
    fontUseFont(FONT_LARGE);
#endif
    for (i = 0; i < numberOfPlayers; i++) {
        player = orderedPlayers[i];
        x = gStatsColumnX[i & 1];
        spriteY = y;
        instScreenToSpriteCoord(&x, &spriteY);
#ifdef VERSION_jpn
        sprite.obj.segment.trans.x_position = x - 15;
        sprite.obj.segment.trans.y_position = spriteY - 1;
#else
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
#endif
        sprite.obj.segment.unk28 = i;
        sprite.obj.segment.trans.scale = 0.75f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLACE], 0, 255);
#ifdef VERSION_jpn
        sprite.obj.segment.trans.x_position = x + 17;
        sprite.obj.segment.trans.y_position += 3.0f;
#else
        sprite.obj.segment.trans.x_position += 40.0f;
#endif
        sprite.obj.segment.unk28 = player->playerNo;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLAYER], 0, 255);
        instSpriteToScreenCoord(&x, &spriteY);
#ifdef VERSION_jpn
        frontGetTime(player->time, minuteText, secondText, hundredthText);
        frontPrintFixedWidthTime(x + 70, y - 2, minuteText, secondText, hundredthText, '.');
        sprintf(text, "+%d", gStatsPips[i]);
        fontPrintXY(&frontgfx, x + 159, y - 2, text, ALIGN_TOP_LEFT);
        x += 141;
        spriteY = y + 7;
#else
        x += 70;
        frontGetTime(player->time, minuteText, secondText, hundredthText);
        // Print each digit separately to keep the columns aligned.
        minuteUnit[0] = minuteText[1];
        minuteUnit[1] = '\0';
        minuteText[1] = '\0';
        secondUnit[0] = secondText[1];
        secondUnit[1] = '\0';
        secondText[1] = '\0';
        hundredthUnit[0] = hundredthText[1];
        hundredthUnit[1] = '\0';
        hundredthText[1] = '\0';
        fontPrintXY(&frontgfx, x, y, minuteText, ALIGN_TOP_CENTER);
        x += 8;
        fontPrintXY(&frontgfx, x, y, minuteUnit, ALIGN_TOP_CENTER);
        x += 6;
        fontPrintXY(&frontgfx, x, y, ":", ALIGN_TOP_CENTER);
        x += 6;
        fontPrintXY(&frontgfx, x, y, secondText, ALIGN_TOP_CENTER);
        x += 8;
        fontPrintXY(&frontgfx, x, y, secondUnit, ALIGN_TOP_CENTER);
        x += 6;
        fontPrintXY(&frontgfx, x, y, ".", ALIGN_TOP_CENTER);
        x += 6;
        fontPrintXY(&frontgfx, x, y, hundredthText, ALIGN_TOP_CENTER);
        x += 8;
        fontPrintXY(&frontgfx, x, y, hundredthUnit, ALIGN_TOP_CENTER);
        x += 34;
        sprintf(text, "+%d", gStatsPips[i]);
        fontPrintXY(&frontgfx, x, y, text, ALIGN_TOP_LEFT);
        x += 28;
        spriteY = y + 5;
#endif
        instScreenToSpriteCoord(&x, &spriteY);
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
        sprite.obj.segment.unk28 = 0.0f;
        sprite.obj.segment.trans.scale = 1;
        for (j = 0; j < gStatsPips[i]; j++) {
            if (j == gStatsPips[i] - 1) {
                sprite.obj.segment.unk28 = 1.0f;
            }
            camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PIP], 0, 255);
            sprite.obj.segment.trans.y_position += 4.0f;
        }
        if (!leaving) {
            if (joyGetPressed(player->playerNo) & A_BUTTON) {
                if (gStatsMode == STATS_MODE_21) {
                    gStatsNextPage = STATS_PAGE_PLACES;
                } else {
                    gStatsNextPage = STATS_PAGE_KILLS;
                }
            }
        }
        y += STATS_ROW_HEIGHT;
    }
}

void frontMultiStatsPlacesPage(s32 updateRate) {
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 spriteY;
    s32 leaving;
    StatsSprite sprite;
    StatsPlayer *player;
    char text[256];

    gStatsTitles[gStatsPage] = 23;
    sprite.obj.segment.trans.rotation.z_rotation = 0;
    sprite.obj.segment.trans.rotation.x_rotation = 0;
    sprite.obj.segment.trans.rotation.y_rotation = 0;
    sprite.obj.segment.trans.z_position = 0.0f;
    sprite.obj.segment.trans.scale = 0.75f;
    leaving = FALSE;
    if (gStatsNextPage != STATS_PAGE_NONE) {
        gStatsColumnX[0] -= updateRate * 16;
        gStatsColumnX[1] += updateRate * 16;
        if (gStatsColumnX[0] < STATS_COLUMN_LEFT_HIDDEN) {
            gStatsPage = gStatsNextPage;
            leaving = TRUE;
            gStatsNextPage = STATS_PAGE_NONE;
        }
    } else {
        gStatsColumnX[0] += updateRate * 16;
        if (gStatsColumnX[0] > STATS_COLUMN_X) {
            gStatsColumnX[0] = STATS_COLUMN_X;
        }
        gStatsColumnX[1] -= updateRate * 16;
        if (gStatsColumnX[1] < STATS_COLUMN_X) {
            gStatsColumnX[1] = STATS_COLUMN_X;
        }
    }

    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    x = gStatsColumnX[1] + 41;
    spriteY = 84;
    instScreenToSpriteCoord(&x, &spriteY);
    sprite.obj.segment.trans.y_position = spriteY;
    for (i = 0; i < numberOfPlayers; i++) {
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.unk28 = i;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLACE], 0, 255);
        x += 40;
    }
    y = STATS_TABLE_ROW_Y;
#ifndef VERSION_jpn
    fontUseFont(FONT_LARGE);
#endif
    for (i = 0; i < numberOfPlayers; i++) {
        player = &multiPlayer[i];
        x = gStatsColumnX[i & 1];
        spriteY = y;
        instScreenToSpriteCoord(&x, &spriteY);
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
        sprite.obj.segment.unk28 = player->playerNo;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLAYER], 0, 255);
        instSpriteToScreenCoord(&x, &spriteY);
        x += 40;
        for (j = 0; j < numberOfPlayers; j++) {
            sprintf(text, "%d", player->places[j]);
#ifdef VERSION_jpn
            fontPrintXY(&frontgfx, x, y, text, ALIGN_TOP_CENTER);
#else
            fontPrintXY(&frontgfx, x, STATS_REGION(y - 6, y), text, ALIGN_TOP_CENTER);
#endif
            x += 40;
        }
        if (!leaving) {
            if (joyGetPressed(player->playerNo) & A_BUTTON) {
                gStatsNextPage = STATS_PAGE_TOTALS;
            }
            if (joyGetPressed(player->playerNo) & B_BUTTON) {
                if (gStatsMode == STATS_MODE_21 || gStatsMode == STATS_MODE_22) {
                    gStatsNextPage = STATS_PAGE_RESULTS;
                } else {
                    gStatsNextPage = STATS_PAGE_KILLS;
                }
            }
        }
        y += STATS_ROW_HEIGHT;
    }
}

void frontMultiStatsTotalsPage(s32 updateRate) {
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 spriteY;
    s32 rank;
    s32 leaving;
    s32 columns;
    s32 pips;
    s32 filled;
    StatsSprite sprite;
    StatsPlayer *player;
    char text[256];

    gStatsTitles[gStatsPage] = 23;
    sprite.obj.segment.trans.rotation.z_rotation = 0;
    sprite.obj.segment.trans.rotation.x_rotation = 0;
    sprite.obj.segment.trans.rotation.y_rotation = 0;
    sprite.obj.segment.trans.z_position = 0.0f;
    sprite.obj.segment.trans.scale = 0.75f;
    leaving = FALSE;
    if (gStatsNextPage != STATS_PAGE_NONE) {
        gStatsColumnX[0] -= updateRate * 16;
        gStatsColumnX[1] += updateRate * 16;
        if (gStatsColumnX[0] < STATS_COLUMN_LEFT_HIDDEN) {
            gStatsPage = gStatsNextPage;
            leaving = TRUE;
            gStatsNextPage = STATS_PAGE_NONE;
        }
    } else {
        gStatsColumnX[0] += updateRate * 16;
        if (gStatsColumnX[0] > STATS_COLUMN_X) {
            gStatsColumnX[0] = STATS_COLUMN_X;
        }
        gStatsColumnX[1] -= updateRate * 16;
        if (gStatsColumnX[1] < STATS_COLUMN_X) {
            gStatsColumnX[1] = STATS_COLUMN_X;
        } else {
            gStatsPips[0] = 0;
            gStatsPips[1] = 0;
            gStatsPips[2] = 0;
            gStatsPips[3] = 0;
        }
    }

    filled = FALSE;
    if (gStatsPips[0] < orderedPlayers[0]->score && gStatsColumnX[0] == STATS_COLUMN_X &&
        gStatsColumnX[1] == STATS_COLUMN_X) {
        gStatsPipDelay -= updateRate;
        if (gStatsPipDelay < 0) {
            gStatsPipDelay += STATS_REGION(7, 6);
            for (i = 0; i < numberOfPlayers; i++) {
                if (gStatsPips[i] < orderedPlayers[i]->score) {
                    gStatsPips[i]++;
                    if (gStatsPips[i] > STATS_MAX_PIPS) {
                        gStatsPips[i] = orderedPlayers[i]->score;
                        filled = TRUE;
                    }
                }
            }
            amSndPlay(451, NULL);
        }
        if (filled) {
            amSndPlay(71, NULL);
        }
    }

    texDPInit(&frontgfx);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
#ifndef VERSION_jpn
    fontUseFont(FONT_LARGE);
#endif
    y = STATS_ROW_Y;
    rank = 0;
    i = 0;
    while (i < numberOfPlayers) {
        player = orderedPlayers[i];
#ifdef VERSION_jpn
        x = gStatsColumnX[i & 1];
#else
        x = gStatsColumnX[i & 1] + 30;
#endif
        spriteY = y;
        instScreenToSpriteCoord(&x, &spriteY);
#ifdef VERSION_jpn
        sprite.obj.segment.trans.x_position = x - 15;
        sprite.obj.segment.trans.y_position = spriteY - 1;
#else
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
#endif
        sprite.obj.segment.unk28 = rank;
        sprite.obj.segment.trans.scale = 0.75f;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLACE], 0, 255);
#ifdef VERSION_jpn
        sprite.obj.segment.trans.x_position = x + 17;
        sprite.obj.segment.trans.y_position += 3.0f;
#else
        x += 30;
        sprite.obj.segment.trans.x_position = x;
#endif
        sprite.obj.segment.unk28 = player->playerNo;
        camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PLAYER], 0, 255);
        instSpriteToScreenCoord(&x, &spriteY);
#ifndef VERSION_jpn
        x += STATS_REGION(15, 25);
#endif
        sprintf(text, "%d", gStatsPips[i]);
#ifdef VERSION_jpn
        fontPrintXY(&frontgfx, x + 43, y - 2, text, ALIGN_TOP_LEFT);
#else
        fontPrintXY(&frontgfx, x, y, text, ALIGN_TOP_LEFT);
#endif
        columns = player->score / 4;
        if (player->score % 4) {
            columns++;
        }
        if (columns > STATS_MAX_COLUMNS) {
            columns = STATS_MAX_COLUMNS;
#ifdef VERSION_jpn
            x += 5;
#else
            x += 35;
#endif
        }
        pips = gStatsPips[i];
#ifdef VERSION_jpn
        x += columns * STATS_COLUMN_WIDTH + 101;
        spriteY = y + 7;
#else
        x += columns * STATS_COLUMN_WIDTH + 21;
        spriteY = y + 5;
#endif
        instScreenToSpriteCoord(&x, &spriteY);
        sprite.obj.segment.trans.x_position = x;
        sprite.obj.segment.trans.y_position = spriteY;
        sprite.obj.segment.trans.scale = 1;
        while (columns != 0) {
            gDPSetPrimColorRGBA(frontgfx++, gStatsPipColours[columns]);
            sprite.obj.segment.trans.y_position = spriteY;
            sprite.obj.segment.unk28 = 0.0f;
            for (j = 0; j < 4 && pips > 0; j++) {
                if (j == 3 || pips == 1) {
                    sprite.obj.segment.unk28 = 1.0f;
                }
                camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_PIP], 0, 255);
                sprite.obj.segment.trans.y_position += 4.0f;
                pips--;
            }
#ifdef VERSION_jpn
            sprite.obj.segment.trans.x_position -= 5.0f;
#else
            sprite.obj.segment.trans.x_position -= 9.0f;
#endif
            columns--;
        }
        if (gStatsPips[i] > STATS_MAX_PIPS) {
            sprite.obj.segment.trans.y_position -= 10.0f;
            sprite.obj.segment.trans.x_position -= 4.0f;
            sprite.obj.segment.trans.scale = 0.87f;
            camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &sprite.obj.segment, (Sprite *) frontendptrs[FRONT_ITEM_STAR], 0, 255);
        }
        if (!leaving) {
            if (joyGetPressed(player->playerNo) & A_BUTTON) {
                gStatsNextPage = STATS_PAGE_EXIT;
            }
            if (joyGetPressed(player->playerNo) & B_BUTTON) {
                gStatsNextPage = STATS_PAGE_PLACES;
            }
        }
        i++;
        if (i < numberOfPlayers && player->score != orderedPlayers[i]->score) {
            rank = i;
        }
        y += STATS_ROW_HEIGHT;
    }
}

s16 *frontMultiStatsBarGetTiltList(void) {
    return gStatsBarTiltList;
}
