// RunLink resolves these imports on load. Keep the original header prototypes.
#define frontvtx rl_frontvtx
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define frontendptrs rl_frontendptrs
#define currentobjects rl_currentobjects
#define frontDrawObj rl_frontDrawObj
#define frontTeleporterTick rl_frontTeleporterTick
#define menuCamGetObjPtr rl_menuCamGetObjPtr
#define viGetVideoMode rl_viGetVideoMode
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define texDPTextureX rl_texDPTextureX
#define texDPInit rl_texDPInit
#define objScrollTexture rl_objScrollTexture
#define objAnimDframe rl_objAnimDframe
#define amSndPlay rl_amSndPlay
#define amSndStop rl_amSndStop
#define amSndSetVol rl_amSndSetVol
#define rcpClearZBuffer rl_rcpClearZBuffer
#define camStandardPersp rl_camStandardPersp
#define fxFadeOn rl_fxFadeOn
#define fxInttostr rl_fxInttostr
#define fxTinyPrint rl_fxTinyPrint
#define mathRnd rl_mathRnd

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "gameVi.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "textures.h"

#define SOUND_BADGE_CLOSE 205
#define SOUND_BADGE_OPEN 206
#define SOUND_BADGE_STATIC 207

#define FRONT_ITEM_BADGE 11
#define FRONT_ITEM_BADGE_SMALL 49

#define BADGE_COLUMNS 3
#define BADGE_VERTICES 9
#define BADGE_PANELS 4
#define BADGE_NUMBERS 4
#define BADGE_NUMBER_LIMIT 30000
#define BADGE_SPEED 0.05f
#define BADGE_CLOSED 0.005f
#define BADGE_TEXT_TIME 6

typedef enum BadgeMode {
    BADGE_MODE_0,
    BADGE_MODE_COUNT,
    BADGE_MODE_SCROLL_BACK,
    BADGE_MODE_SCROLL_FORWARD,
    BADGE_MODE_OPEN
} BadgeMode;

/* Size: 0x20 bytes. A front end item placed on screen. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Data of the menu camera object. */
typedef struct MenuCamData {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u8 pad4[0x24];
    /* 0x28 */ f32 unk28;
    /* 0x2C */ u8 pad2C[0x25];
    /* 0x51 */ s8 character;
} MenuCamData;

#define OBJ_MODELS(obj) ((ModelInstance_JFG **) (obj)->sprites)
#define OBJ_MODEL_INDEX(obj) (((s8 *) (obj))[0x3A])
#define OBJ_LIGHTING(obj) (*(void **) &(obj)->pad4C[4])

/* Two for each panel, then two that cover the whole screen of the badge. */
Triangle gBadgeTriangles[10] = {
    { { { BACKFACE_DRAW, 0, 1, 3 } }, { { 0, 2016 } }, { { 992, 2016 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 1, 4, 3 } }, { { 992, 2016 } }, { { 992, 0 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 1, 2, 4 } }, { { 0, 2016 } }, { { 992, 2016 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 2, 5, 4 } }, { { 992, 2016 } }, { { 992, 0 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 3, 4, 6 } }, { { 0, 2016 } }, { { 992, 2016 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 4, 7, 6 } }, { { 992, 2016 } }, { { 992, 0 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 4, 5, 7 } }, { { 0, 2016 } }, { { 992, 2016 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 5, 8, 7 } }, { { 992, 2016 } }, { { 992, 0 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 0, 2, 6 } }, { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } },
    { { { BACKFACE_DRAW, 2, 8, 6 } }, { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } },
};
u8 gBadgeTextures[3] = { 32, 36, 40 }; // First front end item of each character's panels.
u16 gBadgeNumberSpeeds[BADGE_NUMBERS] = { 1, 10, 100, 25 };
s16 gBadgeNumberPositions[2][BADGE_NUMBERS][2] = {
    { { 240, 60 }, { 240, 103 }, { 286, 60 }, { 286, 103 } },
    { { 210, 60 }, { 210, 98 }, { 250, 60 }, { 250, 98 } },
};
char *gBadgeText[2] = { "01011101111000100", "010111011110101" };
s32 gBadgeTextLength[2] = { 16, 14 };
s32 gBadgeTextTimer = BADGE_TEXT_TIME;
s16 gBadgeMode = BADGE_MODE_OPEN;
#ifdef VERSION_pal
s16 gBadgeStaticTimer = 50;
#else
s16 gBadgeStaticTimer = 60;
#endif
s32 gBadgeFrame = 0;
ALSoundState *gBadgeStaticSound = NULL;
f32 gBadgeSpeed = BADGE_SPEED;
ALSoundState *gBadgeSound = NULL;

u16 gBadgeNumbers[BADGE_NUMBERS];
s16 gBadgeTimer;
s16 gBadgeNextMode;
s16 gBadgeStatic;
s16 gBadgeStaticSpeed;
Object *gBadgeCamObj;
MenuCamData *gBadgeCam;

extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern Vertex *frontvtx;
extern s32 frontendptrs[180];
extern FrontEndObject currentobjects[54];

void frontDrawObj(s32 index);
void frontTeleporterTick(s32 updateRate);
Object *menuCamGetObjPtr(void);
void lightObject(Object *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void objScrollTexture(Object *obj, s32 updateRate);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void amSndSetVol(u16 index, ALSoundState *handle, u8 volume);
void rcpClearZBuffer(Gfx **dList, u32 width, u32 height, s32 x0, s32 y0, s32 x1, s32 y1);
void camStandardPersp(Gfx **dList, Mtx **mtx);
s32 fxFadeOn(void);
void fxInttostr(char *text, s32 value, s32 decimals);
void fxTinyPrint(s16 x, s16 y, char *text);

// This exported function is also called through the import table.
extern void rl_frontDrawCharBadge(s32 small, s32 frame);

void frontDrawCharBadge(s32 small, s32 frame) {
    Vertex *vertices = frontvtx;
    Vertex *vertex;
    Object *obj;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    FrontEndObject *item;
    s32 index;
    TextureHeader *texture;
    s32 visible;
    Triangle *triangles;
    s32 midX;
    s32 midY;
    s32 midZ;
    s32 i;
    f32 scale;

    if (small == 0) {
        item = &currentobjects[FRONT_ITEM_BADGE];
    } else {
        item = &currentobjects[FRONT_ITEM_BADGE_SMALL];
    }
    obj = (Object *) frontendptrs[item->trans.flags];
    modInst = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
    model = modInst->objModel;
    if (viGetVideoMode() & 1) {
        scale = 0.8f;
    } else {
        scale = 1.0f;
    }
    if (modInst->unkA) {
        modGenAnimMatrices(modInst, model, obj, scale, 0.0f);
        lightObject(obj, modInst, OBJ_LIGHTING(obj), modInst->unk10[modInst->unkB]);
        modInst->unkA = 0;
    }
    visible = obj->segment.unk28 < 0.955f;
    if (visible) {
        midY = modInst->unk68[0].y + ((modInst->unk68[2].y - modInst->unk68[0].y) / 2);
        midX = modInst->unk68[0].x + ((modInst->unk68[1].x - modInst->unk68[0].x) / 2);
        midZ = modInst->unk68[0].z + ((modInst->unk68[1].z - modInst->unk68[0].z) / 2);
        frontvtx->x = modInst->unk68[0].x;
        frontvtx->y = modInst->unk68[0].y;
        frontvtx->z = modInst->unk68[0].z;
        frontvtx++;
        frontvtx->x = midX;
        frontvtx->y = modInst->unk68[0].y;
        frontvtx->z = midZ;
        frontvtx++;
        frontvtx->x = modInst->unk68[1].x;
        frontvtx->y = modInst->unk68[1].y;
        frontvtx->z = modInst->unk68[1].z;
        frontvtx++;
        frontvtx->x = modInst->unk68[0].x;
        frontvtx->y = midY;
        frontvtx->z = modInst->unk68[0].z;
        frontvtx++;
        frontvtx->x = midX;
        frontvtx->y = midY;
        frontvtx->z = midZ;
        frontvtx++;
        frontvtx->x = modInst->unk68[1].x;
        frontvtx->y = midY;
        frontvtx->z = modInst->unk68[1].z;
        frontvtx++;
        frontvtx->x = modInst->unk68[0].x;
        frontvtx->y = modInst->unk68[2].y;
        frontvtx->z = modInst->unk68[0].z;
        frontvtx++;
        frontvtx->x = midX;
        frontvtx->y = modInst->unk68[2].y;
        frontvtx->z = midZ;
        frontvtx++;
        frontvtx->x = modInst->unk68[3].x;
        frontvtx->y = modInst->unk68[3].y;
        frontvtx->z = modInst->unk68[3].z;
        frontvtx++;
        for (vertex = vertices; vertex != frontvtx; vertex++) {
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = 255;
        }
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(vertices), BADGE_VERTICES, 0);
        triangles = gBadgeTriangles;
        if (small == 0) {
            index = gBadgeTextures[OBJ_MODEL_INDEX(obj)];
            for (i = 0; i < BADGE_PANELS; i++) {
                texture = (TextureHeader *) frontendptrs[index++];
                texDPTextureX(&frontgfx, texture, 0, frame << 8);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(triangles), 2, TRIN_ENABLE_TEXTURE);
                triangles += 2;
            }
        } else {
            texture = (TextureHeader *) frontendptrs[currentobjects[FRONT_ITEM_BADGE_SMALL].trans.flags - 3];
            for (i = 0; i < BADGE_PANELS; i++) {
                texDPTextureX(&frontgfx, texture, 0, i << 16);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(triangles), 2, TRIN_ENABLE_TEXTURE);
                triangles += 2;
            }
        }
        texDPInit(&frontgfx);
    }
    if (small == 0) {
        frontDrawObj(FRONT_ITEM_BADGE);
    } else {
        frontDrawObj(FRONT_ITEM_BADGE_SMALL);
    }
    if (visible) {
        // Cover the screen with static.
        texDPTextureX(&frontgfx, NULL, 0, 0);
        gDPSetCycleType(frontgfx++, G_CYC_1CYCLE);
        gDPSetCombineLERP(frontgfx++, NOISE, 0, ENV_ALPHA, PRIMITIVE, 0, 0, 0, PRIMITIVE, NOISE, 0, ENV_ALPHA,
                          PRIMITIVE, 0, 0, 0, PRIMITIVE);
        gDPSetOtherMode(frontgfx++, DKR_OMH_1CYC_BILERP, DKR_OML_COMMON | G_RM_XLU_SURF | G_RM_XLU_SURF2);
        gDPSetEnvColor(frontgfx++, 0, 0, 0, gBadgeStatic >> 2);
        gDPSetPrimColor(frontgfx++, 0, 0, 0, 26, 0, gBadgeStatic);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(vertices), BADGE_VERTICES, 0);
        gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(&gBadgeTriangles[8]), 2, TRIN_ENABLE_TEXTURE);
        texDPInit(&frontgfx);
    }
}

void frontCharBadge(s32 small, s32 close, s32 updateRate) {
    s32 index;
    FrontEndObject *item;
    Object *obj;
    ModelInstance_JFG *modInst;
    f32 target;
    f32 speed;
    s32 turn;
    s32 facing;
    f32 distance;
    s32 i;
    char *str;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 scroll;
    s32 value;
    char *src;
    TextureHeader *texture;
    UNUSED s32 pad;
    s32 show;
    s32 counting;
    char text[16];
    s32 x;
    char *dest;
    char first;

    if (small == 0) {
        index = FRONT_ITEM_BADGE;
    } else {
        index = FRONT_ITEM_BADGE_SMALL;
    }
    item = &currentobjects[index];
    obj = (Object *) frontendptrs[item->trans.flags];
    if (gBadgeMode == BADGE_MODE_OPEN && obj->segment.unk28 < BADGE_CLOSED) {
        gBadgeNumbers[0] = 0;
        gBadgeNumbers[1] = 0;
        gBadgeNumbers[2] = 0;
        gBadgeNumbers[3] = 0;
        gBadgeTimer = 0;
        gBadgeMode = BADGE_MODE_COUNT;
        gBadgeNextMode = BADGE_MODE_SCROLL_FORWARD;
    } else if (obj->segment.unk28 > BADGE_CLOSED) {
        gBadgeMode = BADGE_MODE_OPEN;
    }
    if (gBadgeMode != BADGE_MODE_OPEN) {
        objScrollTexture(obj, updateRate);
    }
    modInst = OBJ_MODELS(obj)[OBJ_MODEL_INDEX(obj)];
    modInst->unkA = updateRate;
    if (small == 0) {
        if (gBadgeCamObj == NULL) {
            gBadgeCamObj = menuCamGetObjPtr();
        }
        if (gBadgeCamObj == NULL) {
            return;
        }
        gBadgeCam = (MenuCamData *) gBadgeCamObj->racer;
        if (gBadgeCam == NULL) {
            return;
        }
        if (gBadgeCam->unk28 <= 0.5f || (gBadgeCam->flags & 4)) {
            target = 240.0f;
        } else {
            target = 100.0f;
        }
        distance = item->trans.x_position - target;
        if (distance < 0.0f) {
            distance = -distance;
        }
        if ((gBadgeCam->flags & 2) && distance < 1.0f && target == 100.0f) {
            for (i = 0; i < updateRate; i++) {
                if (item->trans.rotation.y_rotation < 0) {
                    item->trans.rotation.y_rotation += 0x8000;
                }
                facing = 0x8000;
                turn = facing - item->trans.rotation.y_rotation;
                if (turn > 0x1600) {
                    turn = 0x1600;
                }
                item->trans.rotation.y_rotation += turn >> 4;
            }
            turn = facing - item->trans.rotation.y_rotation;
            if (turn < 0x800) {
                speed = -BADGE_SPEED;
            } else {
                speed = BADGE_SPEED;
            }
        } else {
            speed = BADGE_SPEED;
            item->trans.rotation.y_rotation += updateRate * 0x160;
        }
        for (i = 0; i < updateRate; i++) {
            item->trans.x_position += (target - item->trans.x_position) * 0.076f;
        }
        if (item->trans.x_position > 230.0f) {
            OBJ_MODEL_INDEX(obj) = gBadgeCam->character;
            if (gBadgeCam->flags & 4) {
                frontTeleporterTick(updateRate);
            }
        }
    } else {
        item->trans.rotation.y_rotation = 0;
        if (close) {
            speed = -BADGE_SPEED;
        } else {
            obj->segment.unk28 = 1.0f;
            speed = BADGE_SPEED;
        }
    }
    objAnimDframe(obj, speed, updateRate);
    if (speed != gBadgeSpeed) {
        if (gBadgeSound != NULL) {
            amSndStop(gBadgeSound);
        }
        if (speed == BADGE_SPEED) {
            amSndPlay(SOUND_BADGE_OPEN, (SoundHandle *) &gBadgeSound);
        } else {
            amSndPlay(SOUND_BADGE_CLOSE, (SoundHandle *) &gBadgeSound);
        }
    }
    if (obj->segment.unk28 > BADGE_CLOSED && (item->trans.x_position < 110.0f || small)) {
        gBadgeStatic = 255;
        gBadgeFrame = 0;
        gBadgeStaticSpeed = 3;
    }
    gBadgeSpeed = speed;
    if (small == 0) {
        x1 = item->trans.x_position - 56.0f + 160.0f;
        x2 = item->trans.x_position + 45.0f + 160.0f;
        y1 = 120.0f - item->trans.y_position - 142.0f;
        y2 = 120.0f - item->trans.y_position + 47.0f;
        rcpClearZBuffer(&frontgfx, 320, 240, x1, y1, x2, y2);
    }
    camStandardPersp(&frontgfx, &frontmtx);
    rl_frontDrawCharBadge(small, gBadgeFrame);
    if (obj->segment.unk28 < 0.995f) {
        if (gBadgeMode != BADGE_MODE_OPEN) {
            gBadgeTimer += updateRate;
            show = TRUE;
            counting = FALSE;
            scroll = 0;
            switch (gBadgeMode) {
                case BADGE_MODE_0:
                    show = FALSE;
                    break;
                case BADGE_MODE_COUNT:
                    if (gBadgeTimer > 120) {
                        gBadgeTimer = 0;
                        gBadgeMode = gBadgeNextMode;
                        gBadgeNumbers[0] = 0;
                        gBadgeNumbers[1] = 0;
                        gBadgeNumbers[2] = 0;
                        gBadgeNumbers[3] = 0;
                    } else {
                        counting = TRUE;
                    }
                    break;
                case BADGE_MODE_SCROLL_BACK:
                    scroll = -64;
                    if (gBadgeTimer > 60) {
                        gBadgeTimer = 0;
                        gBadgeMode = BADGE_MODE_COUNT;
                        gBadgeNextMode = BADGE_MODE_SCROLL_FORWARD;
                    }
                    break;
                case BADGE_MODE_SCROLL_FORWARD:
                    scroll = 64;
                    if (gBadgeTimer > 60) {
                        gBadgeTimer = 0;
                        gBadgeMode = BADGE_MODE_COUNT;
                        gBadgeNextMode = BADGE_MODE_SCROLL_BACK;
                    }
                    break;
            }
            if (small == 0) {
                texture = (TextureHeader *) frontendptrs[gBadgeTextures[OBJ_MODEL_INDEX(obj)]];
                gBadgeFrame += scroll * updateRate;
                if (gBadgeFrame < 0) {
                    gBadgeFrame = 0;
                }
                if (gBadgeFrame >= texture->numOfTextures) {
                    gBadgeFrame = texture->numOfTextures - 1;
                }
            }
            if (fxFadeOn() || small) {
                show = FALSE;
            }
            if (show) {
                for (i = 0; i < BADGE_NUMBERS; i++) {
                    fxInttostr(text, gBadgeNumbers[i] * 100, 0);
                    x = gBadgeNumberPositions[small][i][0];
                    if (i >= 2) {
                        for (dest = &text[1]; *dest != '\0'; dest++) {
                            x -= 4;
                        }
                    }
                    fxTinyPrint(x, gBadgeNumberPositions[small][i][1], text);
                    if (counting) {
                        gBadgeNumbers[i] += gBadgeNumberSpeeds[i] * updateRate;
                    }
                    if (gBadgeNumbers[i] > BADGE_NUMBER_LIMIT) {
                        gBadgeNumbers[i] = 0;
                    }
                }
                if (small == 0) {
                    fxTinyPrint(240, 137, gBadgeText[0]);
                } else {
                    fxTinyPrint(211, 134, gBadgeText[1]);
                }
                if (counting) {
                    gBadgeTextTimer -= updateRate;
                    while (gBadgeTextTimer < 0) {
                        str = gBadgeText[small];
                        dest = str;
                        src = str + 1;
                        first = *str;
                        for (i = 0; i < gBadgeTextLength[small]; i++) {
                            *dest++ = *src++;
                        }
                        *dest = first;
                        gBadgeTextTimer += BADGE_TEXT_TIME;
                    }
                }
            }
        }
        if (gBadgeStatic > 0) {
            if (gBadgeStaticSound == NULL) {
                amSndPlay(SOUND_BADGE_STATIC, (SoundHandle *) &gBadgeStaticSound);
            }
            value = gBadgeStatic >> 1;
            if (value > 127) {
                value = 127;
            }
            amSndSetVol(SOUND_BADGE_STATIC, gBadgeStaticSound, value);
        } else if (gBadgeStaticSound != NULL) {
            amSndStop(gBadgeStaticSound);
        }
        if (gBadgeStaticTimer < updateRate) {
            i = mathRnd(128, 255);
            if (gBadgeStatic < i) {
                gBadgeStatic = i;
                gBadgeStaticSpeed = mathRnd(1, 8);
            }
            gBadgeStaticTimer = mathRnd(160, 255);
        } else {
            gBadgeStaticTimer -= updateRate;
        }
        value = gBadgeStaticSpeed * updateRate;
        if (value < gBadgeStatic) {
            gBadgeStatic -= value;
        } else {
            gBadgeStatic = 0;
        }
    } else if (gBadgeStaticSound != NULL) {
        amSndStop(gBadgeStaticSound);
    }
}
