// RunLink resolves these imports on load. Keep the original header prototypes.
#define rcpSetBorderColour rl_rcpSetBorderColour
#define rcpTileWrite rl_rcpTileWrite
#define rcpTileWriteX rl_rcpTileWriteX
#define joyResetMap rl_joyResetMap
#define loadFrontEndList rl_loadFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define amTunePlay rl_amTunePlay
#define amTuneSetVolume rl_amTuneSetVolume
#define amTuneSetFade rl_amTuneSetFade
#define amSndPlay rl_amSndPlay
#define mainGetGame rl_mainGetGame
#define mainSetDefaultGame rl_mainSetDefaultGame
#define mainToggleDebug rl_mainToggleDebug
#define mainChangeLevel rl_mainChangeLevel
#define mainFrontInit rl_mainFrontInit
#define viGetVideoMode rl_viGetVideoMode
#define camStandardOrtho rl_camStandardOrtho
#define camGetListPtr rl_camGetListPtr
#define camDo2DSprite rl_camDo2DSprite
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define sprSetTextureFilter rl_sprSetTextureFilter
#define fontUseFont rl_fontUseFont
#define fontBackground rl_fontBackground
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define objFreeObject rl_objFreeObject
#define Sinf rl_Sinf
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontvtx rl_frontvtx
#define frontendptrs rl_frontendptrs
#define frontJoyPressed rl_frontJoyPressed
#define frontJoyDx rl_frontJoyDx
#define playStatus rl_playStatus
#define startscreenOption rl_startscreenOption
#define disable rl_disable
#define multiPlayerGame rl_multiPlayerGame
#define cooperativeGame rl_cooperativeGame
#define numberOfPlayers rl_numberOfPlayers
#define numberOfCameras rl_numberOfCameras
#define numberOfJoypads rl_numberOfJoypads

#if defined(VERSION_pal) || defined(VERSION_jpn)
#define front_text rl_front_text
#endif
#ifdef VERSION_pal
#define frontGetLanguage rl_frontGetLanguage
#define frontSetLanguage rl_frontSetLanguage
#endif

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "font.h"
#include "gameVi.h"
#include "joy.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "textures.h"
#include "overlays/overlay63.h"

#define FRONT_ITEM_TITLE 102
#define FRONT_ITEM_OPTIONS 103
#define FRONT_ITEM_PLAY 104
#define FRONT_ITEM_MULTI 105
#define FRONT_ITEM_BACKGROUND 147
#define FRONT_ITEM_GLOW 148

#define START_OPTION_PLAY 0
#define START_OPTION_MULTI 1
#define START_OPTION_OPTIONS 2
#ifdef VERSION_jpn
#define START_TITLE_Y(y) ((y) - 8)
#else
#define START_TITLE_Y(y) (y)
#endif
#ifdef VERSION_pal
#define START_OPTION_LANGUAGE 3
#define FRONT_ITEM_LANGUAGE 161
#define START_TITLE_TIME 300
#else
#define START_TITLE_TIME 360
#endif

typedef enum StartScreenState {
    START_SCREEN_FADE_IN,
    START_SCREEN_PRESS_START,
    START_SCREEN_MENU,
    START_SCREEN_MULTI,
    START_SCREEN_LEAVING
} StartScreenState;

typedef enum StartScreenDrawMode {
    START_DRAW_TITLE,
    START_DRAW_MENU,
    START_DRAW_NONE = 3
} StartScreenDrawMode;

/* Size: 0x0C bytes. Texture list for rcpTileWrite, which stops at a NULL texture. */
typedef struct DrawTexture {
    /* 0x00 */ TextureHeader *texture;
    /* 0x04 */ s32 frameOffset;
    /* 0x08 */ s16 xOffset;
    /* 0x0A */ s16 yOffset;
} DrawTexture;

/* Triangles read by DMA. Both lists here start on an 8-byte boundary. */
typedef union TriangleDma {
    Triangle triangle;
    long long int force_structure_alignment;
} TriangleDma;

/* Size: 0x0C bytes */
typedef struct StartOption {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ DrawTexture *icon;
    /* 0x08 */ char *text;
} StartOption;

extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern s32 frontendptrs[180];
extern s32 frontJoyPressed[4];
extern s8 frontJoyDx[4];
extern u8 startscreenOption;
extern u8 disable;
extern u8 cooperativeGame;
extern s32 numberOfJoypads;

void rcpSetBorderColour(s32 red, s32 green, s32 blue);
void rcpTileWrite(Gfx **dList, DrawTexture *element, s32 xPos, s32 yPos, u8 red, u8 green, u8 blue, u8 alpha);
void rcpTileWriteX(Gfx **dList, DrawTexture *element, f32 xPos, f32 yPos, f32 xScale, f32 yScale, u32 colour,
                   s32 flags);
void loadFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void amTuneSetVolume(u8 volume);
void amTuneSetFade(f32 fade, u8 volume);
void mainSetDefaultGame(Game *game);
void mainToggleDebug(void);
Camera *camGetListPtr(void);
void camDo2DSprite(Gfx **gfx, Mtx **mtx, Vertex **vtx, ObjectSegment1 *segment, Sprite *sprite, s32 flags, u8 opacity);
void objFreeObject(Object *obj);

#if defined(VERSION_pal) || defined(VERSION_jpn)
extern char **front_text;
#else
char gStartPressText[] = "PRESS START";
char gStartNewGameText[] = "NEW GAME";
char gStartContinueText[] = "CONTINUE EXISTING GAME";
#endif
s16 D_overlay_63_00000C90[] = { 0x80, 0x180, 0x280, 0x380, 0x480, 0x580, -1 };
Object *gStartObject = NULL;
s16 gStartItems[] = {
    FRONT_ITEM_TITLE, FRONT_ITEM_OPTIONS, FRONT_ITEM_PLAY, FRONT_ITEM_MULTI,
#ifdef VERSION_pal
    FRONT_ITEM_LANGUAGE,
#endif
    FRONT_ITEM_BACKGROUND, FRONT_ITEM_GLOW, -1,
};
DrawTexture gStartTitle[2] = { { NULL, -22, -22, 0 }, { NULL, 0, 0, 0 } };
DrawTexture gStartPlayIcon[2] = { { NULL, -22, -22, 0 }, { NULL, 0, 0, 0 } };
DrawTexture gStartMultiIcon[2] = { { NULL, -22, -22, 0 }, { NULL, 0, 0, 0 } };
DrawTexture gStartOptionsIcon[2] = { { NULL, -22, -22, 0 }, { NULL, 0, 0, 0 } };
#ifdef VERSION_pal
DrawTexture gStartLanguageIcon[2] = { { NULL, -22, -22, 0 }, { NULL, 0, 0, 0 } };
#endif
StartOption *gStartMenu = NULL;
// Full-screen background split into four quadrants that mirror one texture.
Vertex gStartVertices[9] = {
    { -160, 120, 1, 0, 0, 0, 255 },
    { 0, 120, 1, 0, 0, 0, 255 },
    { 160, 120, 1, 0, 0, 0, 255 },
    { -160, 0, 1, 0, 0, 0, 255 },
    { 0, 0, 1, 0, 0, 0, 255 },
    { 160, 0, 1, 0, 0, 0, 255 },
    { -160, -120, 1, 0, 0, 0, 255 },
    { 0, -120, 1, 0, 0, 0, 255 },
    { 160, -120, 1, 0, 0, 0, 255 },
};
TriangleDma gStartTriangles[8] = {
    { { { { BACKFACE_CULL, 0, 3, 1 } }, { 2528, 1888 }, { 2528, 0 }, { 0, 1888 } } },
    { { { { BACKFACE_CULL, 1, 3, 4 } }, { 0, 1888 }, { 2528, 0 }, { 0, 0 } } },
    { { { { BACKFACE_CULL, 1, 4, 2 } }, { 0, 1888 }, { 0, 0 }, { 2528, 1888 } } },
    { { { { BACKFACE_CULL, 2, 4, 5 } }, { 2528, 1888 }, { 0, 0 }, { 2528, 0 } } },
    { { { { BACKFACE_CULL, 3, 6, 4 } }, { 2528, 0 }, { 2528, 1888 }, { 0, 0 } } },
    { { { { BACKFACE_CULL, 4, 6, 7 } }, { 0, 0 }, { 2528, 1888 }, { 0, 1888 } } },
    { { { { BACKFACE_CULL, 4, 7, 5 } }, { 0, 0 }, { 0, 1888 }, { 2528, 0 } } },
    { { { { BACKFACE_CULL, 5, 7, 8 } }, { 2528, 0 }, { 0, 1888 }, { 2528, 1888 } } },
};
// Unused in this overlay.
Vertex D_overlay_63_00000DF8[6] = {
    { 0, 0, 0, 255, 64, 0, 160 }, { 0, 0, 0, 255, 64, 0, 160 }, { 0, 0, 0, 255, 64, 0, 160 },
    { 0, 0, 0, 255, 64, 0, 160 }, { 0, 0, 0, 255, 64, 0, 160 }, { 0, 0, 0, 255, 64, 0, 160 },
};
TriangleDma D_overlay_63_00000E38[2] = {
    { { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0 }, { 0 }, { 0 } } },
    { { { { BACKFACE_DRAW, 3, 4, 5 } }, { 0 }, { 0 }, { 0 } } },
};
#ifdef VERSION_pal
StartOption gStartOptions[4] = {
    { 61, 172, gStartPlayIcon, NULL },
    { 127, 172, gStartMultiIcon, NULL },
    { 193, 172, gStartOptionsIcon, NULL },
    { 259, 172, gStartLanguageIcon, NULL },
};
#elif defined(VERSION_jpn)
StartOption gStartOptions[3] = {
    { 88, 172, gStartPlayIcon, NULL },
    { 160, 172, gStartMultiIcon, NULL },
    { 232, 172, gStartOptionsIcon, NULL },
};
#else
char gStartPlayText[] = "PLAY";
char gStartMultiText[] = "MULTI";
char gStartOptionsText[] = "OPTIONS";
StartOption gStartOptions[3] = {
    { 88, 172, gStartPlayIcon, gStartPlayText },
    { 160, 172, gStartMultiIcon, gStartMultiText },
    { 232, 172, gStartOptionsIcon, gStartOptionsText },
};

#endif

s32 gStartLastOption;
s32 gStartSkip;
s32 D_overlay_63_00000EC8; // Unused in this overlay
s32 gStartState;
s32 gStartDrawMode;
s32 gStartGlowAngle;
s32 gStartTimer;
s32 gStartFade;
s32 gStartTitleTimer;
s32 D_overlay_63_00000EE4; // Unused in this overlay
s32 gStartTitleFade;
s32 gStartTitleFadeSpeed;
#ifdef VERSION_pal
s32 gStartLanguage;
#endif

void frontInitStartScreen(void) {
    s32 i;

    rcpSetBorderColour(0, 0, 0);
    joyResetMap();
    for (i = 0; i < 4; i++) {
        playStatus[i] = 0;
    }
#ifdef VERSION_pal
    gStartLastOption = START_OPTION_LANGUAGE;
#else
    gStartLastOption = START_OPTION_OPTIONS;
#endif
    gStartMenu = gStartOptions;
    gStartState = START_SCREEN_FADE_IN;
    gStartDrawMode = START_DRAW_NONE;
    gStartSkip = FALSE;
    startscreenOption = START_OPTION_PLAY;
    gStartGlowAngle = 0xC000;
    gStartFade = 0;
    gStartTitleFade = 0;
    gStartTitleFadeSpeed = 4;
    gStartTitleTimer = START_TITLE_TIME;
    loadFrontEndList(gStartItems);
    gStartTitle[0].texture = (TextureHeader *) frontendptrs[FRONT_ITEM_TITLE];
    gStartPlayIcon[0].texture = (TextureHeader *) frontendptrs[FRONT_ITEM_PLAY];
    gStartMultiIcon[0].texture = (TextureHeader *) frontendptrs[FRONT_ITEM_MULTI];
    gStartOptionsIcon[0].texture = (TextureHeader *) frontendptrs[FRONT_ITEM_OPTIONS];
    amTunePlay(11);
    amTuneSetVolume(127);
    multiPlayerGame = FALSE;
    cooperativeGame = FALSE;
    numberOfPlayers = 1;
    mainSetDefaultGame(mainGetGame());
#ifdef VERSION_pal
    gStartLanguageIcon[0].texture = (TextureHeader *) frontendptrs[FRONT_ITEM_LANGUAGE];
    gStartLanguage = frontGetLanguage();
    gStartLanguageIcon[0].frameOffset = gStartLanguage << 16;
    gStartOptions[START_OPTION_LANGUAGE].text = front_text[24];
    gStartOptions[START_OPTION_PLAY].text = front_text[534];
    gStartOptions[START_OPTION_MULTI].text = front_text[535];
    gStartOptions[START_OPTION_OPTIONS].text = front_text[25];
#elif defined(VERSION_jpn)
    gStartOptions[START_OPTION_PLAY].text = front_text[533];
    gStartOptions[START_OPTION_MULTI].text = front_text[534];
    gStartOptions[START_OPTION_OPTIONS].text = front_text[25];
#endif
}

void frontStartScreen(s32 updateRate) {
    s32 i;
    s32 start;
    s32 back;
    s32 alpha;
    s32 hiRes;
    s32 yPos;
    s32 colour;
#ifndef VERSION_jpn
    s32 buttons;
    Game *game;
#endif
    ObjectSegment1 segment;

#ifdef VERSION_jpn
    mainGetGame();
#else
    // US and PAL reserve a slot for the unused result.
    game = mainGetGame();
#endif
    hiRes = viGetVideoMode() & 1;
    if (hiRes) {
        yPos = 176;
    } else {
        yPos = 172;
    }
    start = 0;
    back = 0;
    if (!disable) {
        i = 1;
        while (i--) {
#ifdef VERSION_jpn
            start |= frontJoyPressed[i] & (A_BUTTON | START_BUTTON);
            back |= frontJoyPressed[i] & B_BUTTON;
#else
            buttons = frontJoyPressed[i];
            start |= buttons & (A_BUTTON | START_BUTTON);
            back |= buttons & B_BUTTON;
#endif
        }
        mainToggleDebug();
    }

    switch (gStartState) {
        case START_SCREEN_FADE_IN:
            if (start) {
                gStartSkip = TRUE;
            }
            if (gStartSkip) {
                gStartTimer += updateRate * 8;
                if (gStartTimer > 255) {
                    gStartTimer = 255;
                }
                if (gStartTimer >= 192) {
                    gStartFade += updateRate * 16;
                    gStartDrawMode = START_DRAW_MENU;
                    if (gStartFade >= 255) {
                        gStartFade = 255;
                        gStartState = START_SCREEN_MENU;
                    }
                }
            } else {
                gStartTimer += updateRate;
                if (gStartTimer > 255) {
                    gStartTimer = 255;
                }
                if (gStartTimer >= 192) {
                    gStartFade += updateRate * 2;
                    gStartDrawMode = START_DRAW_TITLE;
                    if (gStartFade >= 255) {
                        gStartFade = 255;
                        gStartState = START_SCREEN_PRESS_START;
                    }
                }
            }
            break;
        case START_SCREEN_PRESS_START:
            gStartGlowAngle += updateRate << 10;
            if (gStartTitleTimer != 0) {
                gStartTitleTimer -= updateRate;
                if (gStartTitleTimer <= 0) {
                    gStartTitleTimer = 0;
                }
            } else {
                gStartTitleFade += gStartTitleFadeSpeed * updateRate;
                if (gStartTitleFade >= 255) {
                    gStartTitleTimer = START_TITLE_TIME;
                    gStartTitleFade = 255;
                    gStartTitleFadeSpeed = -4;
                } else if (gStartTitleFade <= 0) {
                    gStartTitleTimer = START_TITLE_TIME;
                    gStartTitleFade = 0;
                    gStartTitleFadeSpeed = 4;
                }
            }
            if (start) {
                gStartState = START_SCREEN_MENU;
                gStartDrawMode = START_DRAW_MENU;
            }
            break;
        case START_SCREEN_MENU:
            if (start) {
                if (startscreenOption == START_OPTION_MULTI) {
                    i = 1;
                    while (i--) {
                        if (frontJoyPressed[i] & (A_BUTTON | START_BUTTON)) {
                            playStatus[i] = 1;
                        }
                    }
                    gStartState = START_SCREEN_MULTI;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                } else if (startscreenOption == START_OPTION_OPTIONS) {
#else
                } else if (startscreenOption == gStartLastOption) {
#endif
                    mainChangeLevel(0, 0, 0, 4, 1, 0);
                    amTuneSetFade(1.0f, 0);
                    gStartState = START_SCREEN_LEAVING;
#ifdef VERSION_pal
                } else if (startscreenOption == START_OPTION_LANGUAGE) {
                    gStartLanguage++;
                    gStartLanguage &= 3;
                    gStartLanguageIcon[0].frameOffset = gStartLanguage << 16;
                    frontSetLanguage(gStartLanguage);
                    gStartOptions[START_OPTION_PLAY].text = front_text[534];
                    gStartOptions[START_OPTION_MULTI].text = front_text[535];
                    gStartOptions[START_OPTION_OPTIONS].text = front_text[25];
                    gStartOptions[START_OPTION_LANGUAGE].text = front_text[24];
#endif
                } else {
                    multiPlayerGame = FALSE;
                    numberOfPlayers = 1;
                    numberOfCameras = 1;
                    mainFrontInit(24, 0, 0);
                    gStartState = START_SCREEN_LEAVING;
                }
                amSndPlay(365, NULL);
            } else if (!disable) {
                i = 1;
                while (i--) {
                    if (frontJoyDx[i] > 0) {
                        if (startscreenOption < gStartLastOption) {
                            startscreenOption++;
                            amSndPlay(363, NULL);
                        } else {
                            amSndPlay(366, NULL);
                        }
                        if (startscreenOption == START_OPTION_MULTI && numberOfJoypads < 2) {
                            startscreenOption = START_OPTION_OPTIONS;
                        }
                    } else if (frontJoyDx[i] < 0) {
                        if (startscreenOption > 0) {
                            startscreenOption--;
                            amSndPlay(363, NULL);
                        } else {
                            amSndPlay(366, NULL);
                        }
                    }
                }
                if (startscreenOption == START_OPTION_MULTI && numberOfJoypads < 2) {
                    startscreenOption = START_OPTION_PLAY;
                }
            }
            break;
        case START_SCREEN_MULTI:
            gStartTimer = 0;
            if (gStartTimer <= 0) {
                numberOfPlayers = 0;
                i = 4;
                while (i--) {
                    if (playStatus[i] == 1) {
                        numberOfPlayers++;
                    }
                }
                multiPlayerGame = TRUE;
                cooperativeGame = FALSE;
                numberOfCameras = 1;
                mainChangeLevel(161, 0, 0, 6, 1, 0);
                gStartState = START_SCREEN_LEAVING;
            }
            break;
        case START_SCREEN_LEAVING:
            break;
    }

    camStandardOrtho(&frontgfx, &frontmtx);
    texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[FRONT_ITEM_BACKGROUND], 4, 0);
    gDPSetOtherMode(frontgfx++, DKR_OMH_1CYC_BILERP, DKR_OML_COMMON | G_RM_CLD_SURF | G_RM_CLD_SURF2);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gStartVertices), 9, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gStartTriangles), 8, TRIN_ENABLE_TEXTURE);
    texDPInit(&frontgfx);
    fontBackground(0, 0, 0, 0);
    fontUseFont(FONT_LARGE);

    switch (gStartDrawMode) {
        case START_DRAW_TITLE:
            if (gStartTitleFade != 255) {
                if (!hiRes) {
                    sprSetTextureFilter(0);
                }
                segment.trans.rotation.y_rotation = 0;
                segment.trans.rotation.x_rotation = 0;
                segment.trans.rotation.z_rotation = -camGetListPtr()->trans.rotation.z_rotation;
#ifdef VERSION_jpn
                segment.trans.x_position = -5.0f;
#else
                segment.trans.x_position = -4.0f;
#endif
                segment.trans.y_position = 100 - START_TITLE_Y(yPos);
                segment.trans.z_position = 1.0f;
                segment.trans.scale = 1.0f;
                segment.unk28 = 0.0f;
                alpha = ((255 - gStartTitleFade) * gStartFade) / 255;
                gDPPipeSync(frontgfx++);
                gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, alpha);
                camDo2DSprite(&frontgfx, &frontmtx, &frontvtx, &segment, (Sprite *) frontendptrs[FRONT_ITEM_GLOW], 0,
                              alpha);
                gDPPipeSync(frontgfx++);
                gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
                sprSetTextureFilter(1);
            }
            if (gStartTitleFade != 0) {
                alpha = (gStartTitleFade * gStartFade) / 255;
                if (!hiRes) {
                    rcpTileWrite(&frontgfx, gStartTitle, 160, START_TITLE_Y(yPos), 255, 255, 255, alpha);
                } else {
                    rcpTileWriteX(&frontgfx, gStartTitle, 160.0f, START_TITLE_Y(yPos), 0.75f, 1.0f, alpha | 0xFFFFFF00, 0);
                }
                fontColour(255, 128, 128, 255, (((s32) (Sinf(gStartGlowAngle) * 127.0f) + 128) * alpha) / 255);
#ifdef VERSION_pal
                fontPrintXY(&frontgfx, 160, yPos + 52, front_text[533], ALIGN_MIDDLE_CENTER);
#elif defined(VERSION_jpn)
                fontPrintXY(&frontgfx, 160, yPos + 44, front_text[532], ALIGN_MIDDLE_CENTER);
#else
                fontPrintXY(&frontgfx, 160, yPos + 52, gStartPressText, ALIGN_MIDDLE_CENTER);
#endif
            }
            break;
        case START_DRAW_MENU:
            i = gStartLastOption + 1;
            while (i--) {
                if (i == startscreenOption) {
                    colour = 255;
                } else if (i == START_OPTION_MULTI && numberOfJoypads < 2) {
                    colour = 64;
                } else {
                    colour = 128;
                }
                if (!hiRes) {
                    rcpTileWrite(&frontgfx, gStartMenu[i].icon, gStartMenu[i].x, gStartMenu[i].y, colour, colour,
                                 colour, gStartFade);
                } else {
                    rcpTileWriteX(&frontgfx, gStartMenu[i].icon, gStartMenu[i].x, gStartMenu[i].y, 0.75f, 1.0f,
                                  (colour << 24) | (colour << 16) | (colour << 8) | gStartFade, 0);
                }
                fontColour(colour, colour, 255, 255, gStartFade);
#ifdef VERSION_jpn
                fontPrintXY(&frontgfx, gStartMenu[i].x, gStartMenu[i].y - 8, gStartMenu[i].text, ALIGN_MIDDLE_CENTER);
#else
                fontPrintXY(&frontgfx, gStartMenu[i].x, gStartMenu[i].y + 52, gStartMenu[i].text, ALIGN_MIDDLE_CENTER);
#endif
            }
            break;
        case START_DRAW_NONE:
            break;
    }
}

void frontCleanupStartScreen(void) {
    freeFrontEndList(gStartItems);
    if (gStartObject != NULL) {
        objFreeObject(gStartObject);
        gStartObject = NULL;
    }
}
