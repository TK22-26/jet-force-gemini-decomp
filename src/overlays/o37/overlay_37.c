// RunLink resolves these imports on load. Keep the original header prototypes.
#define loadFrontEndList rl_loadFrontEndList
#define setupFrontEndList rl_setupFrontEndList
#define freeFrontEndList rl_freeFrontEndList
#define frontDrawObj rl_frontDrawObj
#define frontGetScreenMode rl_frontGetScreenMode
#define frontSetScreenMode rl_frontSetScreenMode
#define frontGetWideAdjust rl_frontGetWideAdjust
#define frontSetWideAdjust rl_frontSetWideAdjust
#define frontGetStereoMode rl_frontGetStereoMode
#define frontSetStereoMode rl_frontSetStereoMode
#define frontGetSfxVolume rl_frontGetSfxVolume
#define frontSetSfxVolume rl_frontSetSfxVolume
#define frontGetBgmVolume rl_frontGetBgmVolume
#define frontSetBgmVolume rl_frontSetBgmVolume
#define frontGet2PlayerSplit rl_frontGet2PlayerSplit
#define frontSet2PlayerSplit rl_frontSet2PlayerSplit
#define frontGetTargetControl rl_frontGetTargetControl
#define frontSetTargetControl rl_frontSetTargetControl
#define viGetCurrentSize rl_viGetCurrentSize
#define viNoClear rl_viNoClear
#define viChangeMode rl_viChangeMode
#define viNoZbufferRealloc rl_viNoZbufferRealloc
#define rcpClearScreen rl_rcpClearScreen
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define initColourCycle rl_initColourCycle
#define updateColourCycle rl_updateColourCycle
#define pauseClearScreen rl_pauseClearScreen
#define pauseSetScreen rl_pauseSetScreen
#define pauseSetNewLevel rl_pauseSetNewLevel
#define camSetNo rl_camSetNo
#define camOverrideProjScales rl_camOverrideProjScales
#define camSetFOV rl_camSetFOV
#define camSetView rl_camSetView
#define camSetScissor rl_camSetScissor
#define camStandardPersp rl_camStandardPersp
#define camStandardOrtho rl_camStandardOrtho
#define objAnimDframe rl_objAnimDframe
#define objTvTimes rl_objTvTimes
#define Sinf rl_Sinf
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define amSndPlay rl_amSndPlay
#define mainTitlePageInit rl_mainTitlePageInit
#define mainSaveGlobalFlags rl_mainSaveGlobalFlags
#define mainSaveGame rl_mainSaveGame
#define mainGetGame rl_mainGetGame
#define instScreenToSpriteCoord rl_instScreenToSpriteCoord
#define instSpriteToScreenCoord rl_instSpriteToScreenCoord
#define front_text rl_front_text
#define frontendptrs rl_frontendptrs
#define currentobjects rl_currentobjects
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontJoyPressed rl_frontJoyPressed
#define frontJoyHeld rl_frontJoyHeld
#define frontJoyDx rl_frontJoyDx
#define frontJoyDy rl_frontJoyDy
#define frontJoyDxRepeat rl_frontJoyDxRepeat
#define numberOfJoypads rl_numberOfJoypads
#define globalflags rl_globalflags
#define rainbowblood rl_rainbowblood
#define deformedchars rl_deformedchars
#define antsasmrpants rl_antsasmrpants

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "font.h"
#include "gameVi.h"
#include "main.h"
#include "math/math.h"
#include "menu.h"
#include "models.h"
#include "objects.h"
#include "textures.h"
#include "overlays/overlay37.h"

#ifdef VERSION_jpn
#define TEXT_ON 17
#define TEXT_OFF 18
#endif

#define SOUND_MOVE 363
#define SOUND_CHANGE 364
#define SOUND_SELECT 365
#define SOUND_INVALID 366

#define FRONT_ITEM_OPTIONS_MODEL 125

#define TEXT_SCREEN_NORMAL 153
#define TEXT_SCREEN_WIDE 154
#define TEXT_SPLIT_HORIZONTAL 157
#define TEXT_SPLIT_VERTICAL 158
#ifdef VERSION_pal
#define TEXT_CONTROL_1 304
#define TEXT_CONTROL_2 305
#define TEXT_SCREEN_UP 307
#define TEXT_SCREEN_DOWN 308
#define TEXT_OPTION_TITLES 309
#define TEXT_QUIT_CONFIRM 317
#define TEXT_YES 318
#define TEXT_NO 319
#define TEXT_SAVE_CONFIRM 530
#else
#define TEXT_CONTROL_1 303
#define TEXT_CONTROL_2 304
#define TEXT_SCREEN_UP 306
#define TEXT_SCREEN_DOWN 307
#define TEXT_OPTION_TITLES 308
#define TEXT_QUIT_CONFIRM 316
#define TEXT_YES 317
#define TEXT_NO 318
#define TEXT_SAVE_CONFIRM 529
#endif

// Text positions relative to the panel.
#ifdef VERSION_jpn
#define TITLE_Y 1
#define CONTROLLER_X 0
#define BUTTON_X 39
#define YES_X -27
#define NO_X 20
#else
#define TITLE_Y 3
#define CONTROLLER_X -32
#define BUTTON_X -45
#define YES_X -25
#define NO_X 25
#endif

// Noise scaled by PRIMITIVE over ENVIRONMENT, alpha from ENVIRONMENT
#define G_CC_NOISE_PRIM_ENV NOISE, 0, PRIMITIVE, ENVIRONMENT, 0, 0, 0, ENVIRONMENT

#define OPTION_COUNT 8
#define PAGE_EXIT_DELAY 30 // Updates before B may leave the page.
#define VOLUME_MAX 256

// The first eight are also the options on the menu.
typedef enum OptionsState {
    OPTIONS_STEREO,
    OPTIONS_CONTROLS,
    OPTIONS_MUSIC,
    OPTIONS_SPLIT,
    OPTIONS_SOUND,
    OPTIONS_SECRETS,
    OPTIONS_SCREEN,
    OPTIONS_QUIT,
    OPTIONS_MENU,
    OPTIONS_SAVE,
    OPTIONS_DONE
} OptionsState;

/* Size: 0x20 bytes. A front end item placed on screen, see menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Object fields used by the animated options model, see SetupObject in objects.c. */
typedef struct OptionsObject {
    /* 0x00 */ u8 pad0[0x6C];
    /* 0x6C */ ModelInstance_JFG **models;
} OptionsObject;

extern char **front_text;
extern s32 frontendptrs[180];
extern FrontEndObject currentobjects[54];
extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern s32 frontJoyPressed[4];
extern s32 frontJoyHeld[4];
extern s8 frontJoyDx[4];
extern s8 frontJoyDy[4];
extern s8 frontJoyDxRepeat[4];
extern s32 numberOfJoypads;
extern s32 viNoZbufferRealloc;
extern u8 rainbowblood;
extern u8 deformedchars;
extern u8 antsasmrpants;

void loadFrontEndList(s16 *list);
void setupFrontEndList(s16 *list);
void freeFrontEndList(s16 *list);
void frontDrawObj(s32 index);
s32 frontGet2PlayerSplit(void);
void frontSet2PlayerSplit(s32 split);
void rcpClearScreen(Gfx **dList, Mtx **mtx, s32 drawBackground);
void pauseClearScreen(void);
void pauseSetScreen(s32 screen);
void pauseSetNewLevel(s32 level, s32 character, s32 setup, s32 flags);
void camOverrideProjScales(f32 scaleX, f32 scaleY);
void camStandardPersp(Gfx **dList, Mtx **mtx);
s32 objAnimDframe(OptionsObject *obj, f32 speed, f32 updateRate);
void mainTitlePageInit(void);
void mainSaveGlobalFlags(void);
void mainSaveGame(s32 saveFileNum);
void instScreenToSpriteCoord(s32 *x, s32 *y);
void instSpriteToScreenCoord(s32 *x, s32 *y);

s32 frontAdjustVolumeBar(s32 volume, s32 x, s32 y);

Gfx gOptionsPanelDL[] = {
    gsDPSetCombineMode(G_CC_NOISE_PRIM_ENV, G_CC_NOISE_PRIM_ENV),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2),
};
Gfx gVolumeBarDL[] = {
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsDPSetOtherMode(DKR_OMH_1CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_OPA_SURF | G_RM_OPA_SURF2),
};
char *gControllerNames[] = { "1 - ", "2 - ", "3 - ", "4 - " };
s16 gOptionsItems[] = { 101, 124, 125, 126, -1 };
s16 gOptionsFrontItems[] = { 67, 68, -1 };
s16 gOptionsObjects[] = { 31, 39, 40, 41, 42, -1 };
#ifdef VERSION_jpn
char gButtonUpText[] = "\x83\xB7";
char gButtonDownText[] = "\x83\xB8";
#else
char gButtonUpText[] = "\x80\x42";
char gButtonDownText[] = "\x80\x44";
#endif
s8 gOptionTextures[OPTION_COUNT] = { 6, 0, -1, 7, -1, -1, 4, -1 };
s8 gOptionTextureFrames[OPTION_COUNT] = { 0, 0, 0, 0, 0, 0, 0, 0 };
s8 gStereoFrames[] = { 0, 1, 3, 2 };
s8 gSplitFrames[] = { 0, 1 };
s8 gOptionLimbs[OPTION_COUNT] = { 2, 7, 3, 8, 4, 9, 5, 10 };
s8 gPanelHeights[] = { 16, 44, 36, 16, 36, 36, 36, 36, 7 };
s32 gOptionsState = OPTIONS_MENU;
s16 gHighlightAngle = 0;
s16 gHighlightRed = 0;
u32 barcolours[] = { 0x00FF00FF, 0xFFFF00FF, 0xFF0000FF };

char *gStereoNames[4];
char *gControlNames[2];
char *gScreenNames[4];
char *gSplitNames[2];
s32 gQuitChoice;
s32 gSaveChoice;
s16 gPanelWidth;
s16 gHighlightSpeed;
f32 gPanelHeight;
s32 gOption;
s32 D_overlay_37_00000044; // Set to -1 and otherwise unused in this overlay
s32 gOptionsDisabled;
s32 gOptionsInGame;
s32 gController;
s32 gSecret;
s32 gOptionsTimer;
f32 gModelAnimSpeed;
f32 gOptionsLeaving;

// The volume bar reaches its colours through the import table.
extern u32 rl_barcolours[];

void frontInitOptionsPage(s32 inGame) {
    loadFrontEndList(gOptionsItems);
    setupFrontEndList(gOptionsObjects);
    if (inGame == 0) {
        loadFrontEndList(gOptionsFrontItems);
    }
    gModelAnimSpeed = 0.01f;
    gOption = 0;
    gSecret = 1;
    gController = 0;
    D_overlay_37_00000044 = -1;
    gPanelWidth = 54;
    gPanelHeight = 7.0f;
    gOptionsDisabled = 0;
    gStereoNames[0] = front_text[0];
    gStereoNames[1] = front_text[1];
    gStereoNames[2] = front_text[2];
    gStereoNames[3] = front_text[3];
    gControlNames[0] = front_text[TEXT_CONTROL_1];
    gControlNames[1] = front_text[TEXT_CONTROL_2];
    gScreenNames[0] = front_text[TEXT_SCREEN_NORMAL];
    gScreenNames[1] = front_text[TEXT_SCREEN_WIDE];
    gScreenNames[2] = front_text[TEXT_SCREEN_NORMAL];
    gScreenNames[3] = front_text[TEXT_SCREEN_WIDE];
    gSplitNames[0] = front_text[TEXT_SPLIT_HORIZONTAL];
    gSplitNames[1] = front_text[TEXT_SPLIT_VERTICAL];
    gOptionsInGame = inGame;
    gQuitChoice = 0;
    gHighlightSpeed = 10;
    gOptionsLeaving = 0.0f;
    gOptionsTimer = 0;
}

void frontCleanupOptionsPage(void) {
    freeFrontEndList(gOptionsItems);
    if (gOptionsInGame == 0) {
        freeFrontEndList(gOptionsFrontItems);
    }
}

void frontOptionsPage(s32 updateRate) {
    s32 previous;
    s32 mode;
    s32 k;
    s32 j;
    s32 count;
    ModelVertex *vertex;
    s16 *offsets;
#ifdef VERSION_jpn
    s32 limb;
#else
    s32 y;
#endif
    s32 colour;
    s32 left;
    s32 right;
    s32 up;
    s32 down;
    s32 accept;
    s32 back;
    s32 heldUp;
    s32 heldDown;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 textureIndex;
#ifdef VERSION_jpn
    s32 y;
#else
    s32 limb;
#endif
    s32 alpha;
    s32 i;
    s32 index;
    u32 width;
    u32 height;
    TextureHeader *texture;
    ModelTextureState *state;
    ModelBatch *batch;
    OptionsObject *obj;
    ModelInstance_JFG *modInst;
    f32 target;
    s32 cheats;
    ObjectModel_JFG *model;
    s32 stereo;
#ifdef VERSION_jpn
    char label[20]; // Two bytes for each glyph
#else
    s32 text;
#endif

    if (gOptionsDisabled == 0) {
        if (gOptionsTimer < PAGE_EXIT_DELAY) {
            gOptionsTimer += updateRate;
        }
        if (gOptionsState == OPTIONS_SCREEN && !(frontGetScreenMode() & 1)) {
            target = 16.0f;
        } else if (gOptionsState == OPTIONS_QUIT || gOptionsState == OPTIONS_SAVE) {
            target = 26.0f;
        } else {
            target = gPanelHeights[gOptionsState];
        }
        for (i = 0; i < updateRate; i++) {
            gPanelHeight += (target - gPanelHeight) * 0.25f;
        }
        viGetCurrentSize((s32 *) &width, (s32 *) &height);
        width >>= 1;
        height >>= 1;
        if (gOptionsLeaving == 0.0f) {
            accept = frontJoyPressed[0] & (A_BUTTON | START_BUTTON);
            back = frontJoyPressed[0] & B_BUTTON;
            heldUp = frontJoyHeld[0] & U_CBUTTONS;
            heldDown = frontJoyHeld[0] & D_CBUTTONS;
            up = frontJoyDy[0] > 0;
            down = frontJoyDy[0] < 0;
            right = frontJoyDx[0] > 0;
            left = frontJoyDx[0] < 0;
        } else {
            accept = FALSE;
            back = FALSE;
            heldUp = FALSE;
            heldDown = FALSE;
            up = FALSE;
            down = FALSE;
            right = FALSE;
            left = FALSE;
        }
        rcpClearScreen(&frontgfx, &frontmtx, 0);
        texDPInit(&frontgfx);
        gDPSetFogColor(frontgfx++, 255, 255, 255, 255);
        gSPFogPosition(frontgfx++, 1018, 1023);
        gDPPipeSync(frontgfx++);
        pauseClearScreen();
        camSetNo(0);
        camOverrideProjScales(1.0f, 1.0f);
        camSetFOV(52.0f, 1);
        camSetView(&frontgfx, NULL);
        x1 = width - gPanelWidth;
        y1 = height - (s32) gPanelHeight;
        x2 = width + gPanelWidth;
        y2 = height + (s32) gPanelHeight;

        obj = (OptionsObject *) frontendptrs[FRONT_ITEM_OPTIONS_MODEL];
        modInst = obj->models[0];
        model = modInst->objModel;
        modInst->unkA = updateRate;
        objAnimDframe(obj, gModelAnimSpeed, updateRate);
        if (frontGetScreenMode() & 1) {
            gOptionTextureFrames[OPTIONS_SCREEN] = 1;
            gOptionTextureFrames[OPTIONS_SPLIT] = 2;
        } else {
            gOptionTextureFrames[OPTIONS_SCREEN] = 0;
            gOptionTextureFrames[OPTIONS_SPLIT] = gSplitFrames[frontGet2PlayerSplit()];
        }
        gOptionTextureFrames[OPTIONS_STEREO] = gStereoFrames[frontGetStereoMode()];
        for (i = 0; i < OPTION_COUNT; i++) {
            state = modInst->unk74;
            offsets = modInst->unk78[modInst->unkB];
            for (k = 0; k < model->unk2C; k++) {
                textureIndex = state->unk4 & 0xFF;
                texture = model->textures[textureIndex].texture;
                if (textureIndex == gOptionTextures[i]) {
                    state->unk0 = gOptionTextureFrames[i] << 8;
                }
                *offsets++ = (state->unk0 >> 8) * texture->textureSize;
                if (state->unk2 >= 0) {
                    *offsets++ = (state->unk2 >> 8) * texture->textureSize;
                }
                state++;
            }
        }
        batch = model->batches;
        for (j = 0; j < model->numberOfBatches; j++, batch++) {
            limb = batch->matrixIndex[0];
            if (limb == gOptionLimbs[gOption]) {
                colour = (Sinf(gHighlightAngle) * 55.0f) + 200.0f;
                gHighlightAngle += updateRate << 10;
                alpha = 255;
            } else {
                colour = 96;
                if ((frontGetScreenMode() & 1) && gOption == OPTIONS_SPLIT) {
                    alpha = 112;
                } else {
                    alpha = 255;
                }
            }
            if (limb != 6 && limb != 1) {
                count = batch[1].verticesOffset - batch->verticesOffset;
                vertex = &modInst->unk18[modInst->unkB][batch->verticesOffset];
                while (count--) {
                    vertex->r = colour;
                    vertex->g = colour;
                    vertex->b = colour;
                    vertex->a = alpha;
                    vertex++;
                }
            }
        }
        camStandardPersp(&frontgfx, &frontmtx);
        frontDrawObj(41);
        frontDrawObj(31);
        currentobjects[39].trans.y_position = gPanelHeight;
        currentobjects[40].trans.y_position = -gPanelHeight;
        frontDrawObj(39);
        frontDrawObj(40);
        texDPTextureX(&frontgfx, NULL, 0, 0);
        gDPSetEnvColor(frontgfx++, 0, 0, 0, 160);
        gDPSetPrimColor(frontgfx++, 0, 0, 40, 40, 40, 0);
        gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gOptionsPanelDL), numberOfGfxCommands(gOptionsPanelDL));
        gDPFillRectangle(frontgfx++, x1, y1, x2, y2);
        gDPSetScissor(frontgfx++, G_SC_NON_INTERLACE, x1, y1, x2, y2);
        y = height - (s32) gPanelHeight + TITLE_Y;
        fontUseFont(FONT_LARGE);
        fontColour(0, 255, 255, 255, 255);
        gDPPipeSync(frontgfx++);
        fontPrintXY(&frontgfx, width, y, front_text[TEXT_OPTION_TITLES + gOption], 4);
        y += 15;
        switch (gOptionsState) {
            case OPTIONS_MENU:
                if (accept) {
                    gOptionsState = gOption;
                    amSndPlay(SOUND_SELECT, NULL);
                } else if (back) {
                    if (gOptionsInGame == 0 && gOptionsTimer >= PAGE_EXIT_DELAY) {
                        amSndPlay(SOUND_SELECT, NULL);
                        mainTitlePageInit();
                        mainSaveGlobalFlags();
                        gOptionsLeaving = 1.0f;
                    } else if (gOptionsInGame == 1) {
                        pauseSetScreen(1);
                        mainSaveGlobalFlags();
                        gOptionsLeaving = 1.0f;
                    }
                } else {
                    previous = gOption;
                    if (down) {
                        if (gOption == 6) {
                            gOption = 1;
                        } else {
                            gOption += 2;
                        }
                    }
                    if (up) {
                        if (gOption == 1) {
                            gOption = 6;
                        } else {
                            gOption -= 2;
                        }
                    }
                    if (left) {
                        gOption--;
                    }
                    if (right) {
                        gOption++;
                    }
                    if (gOption < 0) {
                        gOption = OPTION_COUNT - 1;
                    }
                    if (gOption >= OPTION_COUNT) {
                        gOption = 0;
                    }
                    // The split screen option is not available in widescreen.
                    if ((frontGetScreenMode() & 1) && gOption == OPTIONS_SPLIT) {
                        if (down) {
                            gOption = OPTIONS_SECRETS;
                        } else if (up) {
                            gOption = OPTIONS_CONTROLS;
                        } else if (right) {
                            gOption = OPTIONS_SOUND;
                        } else {
                            gOption = OPTIONS_MUSIC;
                        }
                    }
                    if (previous != gOption) {
                        amSndPlay(SOUND_MOVE, NULL);
                    }
                }
                break;
            case OPTIONS_STEREO:
                stereo = frontGetStereoMode();
                if (left) {
                    amSndPlay(SOUND_CHANGE, NULL);
                    stereo--;
                    if (stereo < 0) {
                        stereo = 3;
                    }
                }
                if (right) {
                    amSndPlay(SOUND_CHANGE, NULL);
                    stereo++;
                    if (stereo >= 4) {
                        stereo = 0;
                    }
                }
                frontSetStereoMode(stereo);
                fontPrintXY(&frontgfx, width, y, gStereoNames[frontGetStereoMode()], 4);
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            case OPTIONS_CONTROLS:
                if (up) {
                    if (gController > 0) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        gController--;
                    } else {
                        amSndPlay(SOUND_INVALID, NULL);
                    }
                }
                if (down) {
                    if (gController < numberOfJoypads - 1) {
                        amSndPlay(SOUND_CHANGE, NULL);
                        gController++;
                    } else {
                        amSndPlay(SOUND_INVALID, NULL);
                    }
                }
                if (gController < 0) {
                    gController = 0;
                }
                if (gController >= numberOfJoypads) {
                    gController = numberOfJoypads - 1;
                }
                if (left || right) {
                    amSndPlay(SOUND_CHANGE, NULL);
                    frontSetTargetControl(gController, (frontGetTargetControl(gController) ^ 1) & 1);
                }
                i = 0;
                y += 4;
                while (i < 4) {
                    if (i == gController) {
                        fontColour(255, 255, 255, 255, 255);
                    }
                    if (i >= numberOfJoypads) {
                        fontColour(0, 255, 255, 255, 98);
                    }
                    fontPrintXY(&frontgfx, width + CONTROLLER_X, y, gControllerNames[i], 1);
                    fontPrintXY(&frontgfx, width + CONTROLLER_X, y, gControlNames[frontGetTargetControl(i)], 0);
                    fontColour(0, 255, 255, 255, 255);
                    y += 15;
                    i++;
                }
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            case OPTIONS_MUSIC:
                frontSetBgmVolume(frontAdjustVolumeBar(frontGetBgmVolume(), 160, y));
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            case OPTIONS_SPLIT:
                if (left || right) {
                    amSndPlay(SOUND_CHANGE, NULL);
                    if (frontGet2PlayerSplit()) {
                        frontSet2PlayerSplit(0);
                    } else {
                        frontSet2PlayerSplit(1);
                    }
                }
                fontPrintXY(&frontgfx, width, y, gSplitNames[frontGet2PlayerSplit()], 4);
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            case OPTIONS_SOUND:
                frontSetSfxVolume(frontAdjustVolumeBar(frontGetSfxVolume(), 160, y));
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
#ifdef VERSION_jpn
            case OPTIONS_SECRETS: {
                u8 secretBits[] = { 0, 1, 2, 0 };
                char *secretNames[] = { NULL, "Rainbow Blood", "Jet Force Kids", NULL };

                // Every secret in the table is listed, whether or not it has been found.
                index = 1;
                while (secretBits[index]) {
                    if (index == gSecret) {
                        if (up) {
                            i = index;
                            while (secretBits[--i]) {
                                up = FALSE;
                                gSecret = i;
                                amSndPlay(SOUND_CHANGE, NULL);
                                break;
                            }
                        } else if (down) {
                            i = index;
                            while (secretBits[++i]) {
                                down = FALSE;
                                gSecret = i;
                                amSndPlay(SOUND_CHANGE, NULL);
                                break;
                            }
                        } else if (left || right) {
                            if (gSecret == 1) {
                                rainbowblood = (rainbowblood + 1) & 1;
                            }
                            if (gSecret == 2) {
                                deformedchars = (deformedchars + 1) & 1;
                            }
                            if (gSecret == 3) {
                                antsasmrpants = (antsasmrpants + 1) & 1;
                            }
                            amSndPlay(SOUND_CHANGE, NULL);
                        }
                        fontColour(255, 255, 255, 255, 255);
                    } else {
                        fontColour(0, 255, 255, 255, 255);
                    }
                    i = TEXT_OFF;
                    if ((index == 1 && rainbowblood) || (index == 2 && deformedchars) ||
                        (index == 3 && antsasmrpants)) {
                        i = TEXT_ON;
                    }
                    switch (index) {
                        default: // Ants as Pants, which is not in the table
                            label[0] = 0x80, label[1] = 0x90, label[2] = 0x80, label[3] = 0x4F, label[4] = 0x80, label[5] = 0x61, label[6] = 0x80, label[7] = 0x6E, label[8] = 0x80, label[9] = 0x4F;
                            label[10] = 0;
                            break;
                        case 1: // Rainbow Blood
                            label[0] = 0x80, label[1] = 0x79;
                            label[2] = 0x80, label[3] = 0x51;
                            label[4] = 0x80, label[5] = 0x4F;
                            label[6] = 0x80, label[7] = 0x8F;
                            label[8] = 0x80, label[9] = 0x3B;
                            label[10] = 0;
                            break;
                        case 2: // Jet Force Kids
                            label[0] = 0x80, label[1] = 0x56;
                            label[2] = 0x80, label[3] = 0x4A;
                            label[4] = 0x80, label[5] = 0x8A;
                            label[6] = 0;
                            break;
                    }
                    fontPrintXY(&frontgfx, width - 50, y, label, 0);
                    fontPrintXY(&frontgfx, width + 50, y, front_text[i], 1);
                    y += 15;
                    index++;
                }
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            }
#else
            case OPTIONS_SECRETS: {
                u8 secretBits[] = { 0, 1, 2, 4, 0 };
                char *secretNames[] = { NULL, "Rainbow Blood", "Jet Force Kids", "Ants as Pants", NULL };

                cheats = globalflags.bugHeadCheats[0];
                if (cheats) {
                    for (index = 1; secretBits[index]; index++) {
                        if (index == gSecret) {
                            if (up) {
                                i = index;
                                while (secretBits[--i]) {
                                    if (secretBits[i] & cheats) {
                                        gSecret = i;
                                        amSndPlay(SOUND_CHANGE, NULL);
                                        up = FALSE;
                                        break;
                                    }
                                }
                            } else if (down) {
                                i = index;
                                while (secretBits[++i]) {
                                    if (secretBits[i] & cheats) {
                                        gSecret = i;
                                        amSndPlay(SOUND_CHANGE, NULL);
                                        down = FALSE;
                                        break;
                                    }
                                }
                            } else if (left || right) {
                                if (gSecret == 1) {
                                    rainbowblood = (rainbowblood + 1) & 1;
                                }
                                if (gSecret == 2) {
                                    deformedchars = (deformedchars + 1) & 1;
                                }
                                if (gSecret == 3) {
                                    antsasmrpants = (antsasmrpants + 1) & 1;
                                }
                                amSndPlay(SOUND_CHANGE, NULL);
                            }
                            fontColour(255, 255, 255, 255, 255);
                        } else {
                            fontColour(0, 255, 255, 255, 255);
                        }
                        if (secretBits[index] & cheats) {
                            text = TEXT_NO;
                            if ((index == 1 && rainbowblood) || (index == 2 && deformedchars) ||
                                (index == 3 && antsasmrpants)) {
                                text = TEXT_YES;
                            }
                            fontPrintXY(&frontgfx, width - 50, y, secretNames[index], 0);
                            fontPrintXY(&frontgfx, width + 50, y, front_text[text], 1);
                            y += 15;
                        }
                    }
                }
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            }
#endif
            case OPTIONS_SCREEN:
                mode = frontGetScreenMode();
                if (left || right) {
                    mode ^= 1;
                    viNoClear();
                    viNoZbufferRealloc = TRUE;
                    viChangeMode(mode);
                    amSndPlay(SOUND_CHANGE, NULL);
                }
                frontSetScreenMode(mode);
                i = frontGetWideAdjust();
                if (heldUp) {
                    i--;
                }
                if (heldDown) {
                    i++;
                }
                frontSetWideAdjust(i);
                fontPrintXY(&frontgfx, width, y, gScreenNames[frontGetScreenMode() & 3], 4);
                y += 15;
#ifndef VERSION_jpn
                fontColour(255, 255, 0, 255, 255);
#endif
                fontPrintXY(&frontgfx, width + BUTTON_X, y, gButtonUpText, 4);
#ifndef VERSION_jpn
                fontColour(0, 255, 255, 255, 255);
#endif
                fontPrintXY(&frontgfx, width, y, front_text[TEXT_SCREEN_UP], 4);
                y += 15;
#ifndef VERSION_jpn
                fontColour(255, 255, 0, 255, 255);
#endif
                fontPrintXY(&frontgfx, width + BUTTON_X, y, gButtonDownText, 4);
#ifndef VERSION_jpn
                fontColour(0, 255, 255, 255, 255);
#endif
                fontPrintXY(&frontgfx, width, y, front_text[TEXT_SCREEN_DOWN], 4);
                if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                break;
            case OPTIONS_QUIT:
                if (accept) {
                    amSndPlay(SOUND_SELECT, NULL);
                    if (gQuitChoice == 0) {
                        gOptionsState = OPTIONS_MENU;
                    } else if (gOptionsInGame == 1) {
                        gSaveChoice = 0;
                        gOptionsState = OPTIONS_SAVE;
                    } else {
                        gOptionsState = OPTIONS_DONE;
                        mainTitlePageInit();
                    }
                } else if (back) {
                    gQuitChoice = 0;
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                if (left || right) {
                    gQuitChoice ^= 1;
                    amSndPlay(SOUND_CHANGE, NULL);
                }
                gHighlightRed += updateRate * gHighlightSpeed;
                if (gHighlightRed >= 256) {
                    gHighlightRed = 510 - gHighlightRed;
                    gHighlightSpeed = -gHighlightSpeed;
                } else if (gHighlightRed < 0) {
                    gHighlightRed = -gHighlightRed;
                    gHighlightSpeed = -gHighlightSpeed;
                }
                fontPrintXY(&frontgfx, width, y, front_text[TEXT_QUIT_CONFIRM], 4);
                y += 15;
                if (gQuitChoice == 0) {
                    fontColour(0, gHighlightRed, 255, 255, 255);
                }
                fontPrintXY(&frontgfx, width + NO_X, y, front_text[TEXT_NO], 4);
                if (gQuitChoice == 1) {
                    fontColour(0, gHighlightRed, 255, 255, 255);
                } else {
                    fontColour(0, 255, 255, 255, 255);
                }
                fontPrintXY(&frontgfx, width + YES_X, y, front_text[TEXT_YES], 4);
                break;
            case OPTIONS_SAVE:
                if (accept) {
                    amSndPlay(SOUND_SELECT, NULL);
                    if (gSaveChoice == 0) {
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                        amSndPlay(SOUND_SELECT, NULL);
                        amSndPlay(SOUND_SELECT, NULL);
#endif
                        mainSaveGlobalFlags();
                        mainSaveGame(mainGetGame()->saveFileNum);
                    }
                    pauseSetNewLevel(0, 0, 0, 3);
                    gOptionsState = OPTIONS_DONE;
                } else if (back) {
                    amSndPlay(SOUND_SELECT, NULL);
                    gOptionsState = OPTIONS_MENU;
                }
                if (left || right) {
                    gSaveChoice ^= 1;
                    amSndPlay(SOUND_CHANGE, NULL);
                }
                gHighlightRed += updateRate * gHighlightSpeed;
                if (gHighlightRed >= 256) {
                    gHighlightRed = 510 - gHighlightRed;
                    gHighlightSpeed = -gHighlightSpeed;
                } else if (gHighlightRed < 0) {
                    gHighlightRed = -gHighlightRed;
                    gHighlightSpeed = -gHighlightSpeed;
                }
                fontPrintXY(&frontgfx, width, y, front_text[TEXT_SAVE_CONFIRM], 4);
                y += 15;
                if (gSaveChoice == 1) {
                    fontColour(0, gHighlightRed, 255, 255, 255);
                }
                fontPrintXY(&frontgfx, width + NO_X, y, front_text[TEXT_NO], 4);
                if (gSaveChoice == 0) {
                    fontColour(0, gHighlightRed, 255, 255, 255);
                } else {
                    fontColour(0, 255, 255, 255, 255);
                }
                fontPrintXY(&frontgfx, width + YES_X, y, front_text[TEXT_YES], 4);
                break;
        }
        camSetScissor(&frontgfx);
    }
}

// Adjust a volume with the stick and draw its bar. Returns the new volume.
s32 frontAdjustVolumeBar(s32 volume, s32 x, s32 y) {
    s32 barX;
    s32 barY;
    s32 i;
    s32 width;
    s32 count;
    s32 top;
    unkResetColourCycle cycle;

    barY = y;
    barX = 160;
    if (frontJoyDxRepeat[0] < 0) {
        volume -= 8;
        if (volume < 0) {
            volume = 0;
        }
    }
    if (frontJoyDxRepeat[0] > 0) {
        volume += 8;
        if (volume > VOLUME_MAX) {
            volume = VOLUME_MAX;
        }
    }
    instScreenToSpriteCoord(&barX, &barY);
    currentobjects[42].trans.y_position = barY - 23;
    camStandardOrtho(&frontgfx, &frontmtx);
    frontDrawObj(42);
    width = (volume * 38.0f) / 256.0f;
    texDPTextureX(&frontgfx, NULL, 0, 0);
    gDkrDmaDisplayList(frontgfx++, OS_K0_TO_PHYSICAL(gVolumeBarDL), numberOfGfxCommands(gVolumeBarDL));
    barX -= 18;
    barY -= 25;
    instSpriteToScreenCoord(&barX, &barY);
    for (i = 0; i < width; i += 3) {
        initColourCycle(&cycle, 57);
        updateColourCycle(&cycle, (objTvTimes(60) * i) / 38);
        gDPSetPrimColor(frontgfx++, 0, 0, cycle.unk8, cycle.unk9, cycle.unkA, 255);
        gDPFillRectangle(frontgfx++, barX, barY - 8, barX + 1, barY - 3);
        barX += 3;
    }
    barX = 178;
    barY += 16;
    count = (volume * 21.0f) / 256.0f;
    for (i = 0; i < 3 && count > 0; i++) {
        gDPSetPrimColorRGBA(frontgfx++, rl_barcolours[i]);
        if (count >= 8) {
            top = barY - 7;
        } else {
            top = barY - count;
        }
        gDPFillRectangle(frontgfx++, barX + 1, top, barX + 2, barY);
        count -= 7;
        barX += 4;
    }
    return volume;
}
