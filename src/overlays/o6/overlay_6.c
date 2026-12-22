// RunLink resolves these imports on load. Keep the original header prototypes.
#define objTvTimes rl_objTvTimes
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX
#define camCopyOrthoMatrix rl_camCopyOrthoMatrix
#define camStandardOrtho rl_camStandardOrtho
#define viGetCurrentSize rl_viGetCurrentSize
#define viGetVideoMode rl_viGetVideoMode
#define viConvertXY rl_viConvertXY
#define viFramesPerSecond rl_viFramesPerSecond
#define numberOfPlayers rl_numberOfPlayers
#define currentobjects rl_currentobjects
#define frontendptrs rl_frontendptrs
#define objtrans rl_objtrans
#define frontDrawObj rl_frontDrawObj
#define frontGet2PlayerSplit rl_frontGet2PlayerSplit
#define msgQueues rl_msgQueues
#define hideinstruments rl_hideinstruments
#define matrixTranslate rl_matrixTranslate
#define matrixScale rl_matrixScale
#define mathMtxF2L rl_mathMtxF2L
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define bzero rl_bzero
#define sprintf rl_sprintf

#include "common.h"
#include "camera.h"
#include "gameVi.h"
#include "math/math.h"
#include "memory.h"
#include "objects.h"
#include "textures.h"

#define INST_PLAYER_COUNT 4
#define INST_SEGMENT_COUNT 12
#define INST_HEALTH_PER_SEGMENT 5
#define INST_ROW_VERTEX_COUNT 14
#define INST_BAR_Y_HIDDEN 75
#define INST_BAR_Y_SHOWN 30
#define INST_BAR_WIDTH_SHOWN 86
#define INST_MSG_X_HIDDEN -78.0f
#define INST_MSG_X_SHOWN 122.0f
#define INST_MSG_COUNT 5

/* Front end items used by the single player instruments. */
#define FRONT_ITEM_HEALTH 2
#define FRONT_ITEM_MESSAGE 5

/* Size: 0x20 bytes. Same layout as FrontEndObject in menu.c. */
typedef struct FrontEndObject {
    /* 0x00 */ ObjectTransform trans; // trans.flags is the front end item number
    /* 0x18 */ f32 frame;
    /* 0x1C */ s8 unk1C;
    /* 0x1D */ s8 unk1D;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ s8 unk1F;
} FrontEndObject;

/* Same layout as MsgQueue in menu.h, with the counter at 0x4E. Size: 0x50 bytes */
typedef struct InstMsgQueue {
    /* 0x00 */ s16 timer;
    /* 0x02 */ s16 msg;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 writeIndex;
    /* 0x06 */ u8 readIndex;
    /* 0x07 */ u8 locked;
    /* 0x08 */ s16 msgs[INST_MSG_COUNT];
    /* 0x12 */ u8 pad12[0x4E - 0x12];
    /* 0x4E */ s16 unk4E;
} InstMsgQueue;

typedef struct InstPlayer {
    /* 0x00 */ s8 playerIndex;
} InstPlayer;

typedef struct InstObject {
    /* 0x00 */ u8 pad0[0x68];
    /* 0x68 */ InstPlayer *player;
} InstObject;

extern Gfx *frontgfx;
extern Mtx *frontmtx;
extern s32 viFramesPerSecond;
extern u8 numberOfPlayers;
extern u8 hideinstruments;
extern FrontEndObject currentobjects[54];
extern s32 frontendptrs[180];
extern s32 objtrans;
extern InstMsgQueue msgQueues[INST_PLAYER_COUNT];

void camCopyOrthoMatrix(Matrix dest);
void matrixTranslate(f32 x, f32 y, f32 z, Matrix m);
void frontDrawObj(s32 index);
s32 frontGet2PlayerSplit(void);

// The overlay also reaches its own exported symbols through RunLink.
extern Triangle rl_insthealthmeterpolys[INST_SEGMENT_COUNT];
extern Vertex *rl_insthealthmetervtxs;
extern s16 rl_fourplayercoordinates[];
extern s16 rl_twoplayercoordinates[];
extern s16 rl_twoplayerwidecoordinates[];
extern s16 rl_playeroffsets[];
void rl_instGetPos(s32 item, s32 playerIndex, s32 *x, s32 *y);

#define METER_POLYS(n)                                                                    \
    { { { BACKFACE_DRAW, n, n + 1, n + 2 } }, { 0x260, 0x1E0 }, { 0x200, 0 }, { 0, 0x1E0 } }, \
    { { { BACKFACE_DRAW, n + 1, n + 3, n + 2 } }, { 0x200, 0 }, { 0x60, 0 }, { 0, 0x1E0 } }

Triangle insthealthmeterpolys[INST_SEGMENT_COUNT] = {
    METER_POLYS(0), METER_POLYS(2), METER_POLYS(4), METER_POLYS(6), METER_POLYS(8), METER_POLYS(10),
};
Vertex *insthealthmetervtxs = NULL;
#ifdef VERSION_jpn
s32 gInstFlashTimers[INST_PLAYER_COUNT] = { 0, 0, 0, 0 }; // Low health flash
#endif
s16 fourplayercoordinates[] = { -40, -25, 50, -25, -50, 35, 50, 25 };
s16 twoplayercoordinates[] = { -100, -25, 100, -25, -100, 35, 100, 25 };
s16 twoplayerwidecoordinates[] = { -40, -85, 50, -85, -50, 95, 50, 85 };
s16 playeroffsets[] = {
    0, 60, 0, -60,                       // Two players, one above the other
    -80, 0, 80, 0,                       // Two players side by side
    -80, 60, 80, 60, -80, -60, 80, -60, // Three or four players
};

s8 gInstBarY[INST_PLAYER_COUNT];
s16 gInstBarWidth[INST_PLAYER_COUNT];
s32 gInstSegmentColours[INST_PLAYER_COUNT][INST_SEGMENT_COUNT]; // 16.16 position in the segment texture
s16 gInstHealthTimers[INST_PLAYER_COUNT];
s16 gInstLastHealth[INST_PLAYER_COUNT];
u8 gInstHealthAlpha[INST_PLAYER_COUNT];

void instDrawHealth(InstObject *obj, s32 health, s32 maxHealth, s32 updateRate) {
    s32 count;
    s32 i;
    s32 remaining;
    s32 opacity;
    s32 x;
    s32 y;
    InstPlayer *player;
    FrontEndObject *item;
    Triangle *polys;
    s32 polyCount;
    s32 colour;
    s32 target;
#ifdef VERSION_jpn
    s32 lowHealth;
    s32 pad[2]; // Unused, needed for the original stack frame
#else
    s32 pad[4]; // Unused, needed for the original stack frame
#endif
    Matrix mtx;
    u32 width;
    u32 height;

#ifdef VERSION_jpn
    if (health <= 0) {
#else
    if (health < 0) {
#endif
        health = 0;
    }
    player = obj->player;
    polys = rl_insthealthmeterpolys;
    polyCount = INST_SEGMENT_COUNT;
#ifdef VERSION_jpn
    if (gInstLastHealth[player->playerIndex] != health || (health < maxHealth && health != 0)) {
#else
    if (gInstLastHealth[player->playerIndex] != health) {
#endif
        gInstLastHealth[player->playerIndex] = health;
        gInstHealthTimers[player->playerIndex] = objTvTimes(900);
    }
#ifdef VERSION_jpn
    if (numberOfPlayers == 1) {
        lowHealth = maxHealth >> 1;
    } else {
        lowHealth = 15;
    }
    if (health != 0 && health < lowHealth) {
        gInstFlashTimers[player->playerIndex] += updateRate;
        if ((gInstFlashTimers[player->playerIndex] & 0x1F) < 8) {
            return;
        }
    } else {
        gInstFlashTimers[player->playerIndex] = 0;
    }
#endif
    if (gInstHealthTimers[player->playerIndex] > updateRate) {
        gInstHealthTimers[player->playerIndex] -= updateRate;
        if (gInstHealthTimers[player->playerIndex] > 700) {
            for (i = 0; i < updateRate; i++) {
                gInstHealthAlpha[player->playerIndex] += (255 - gInstHealthAlpha[player->playerIndex]) / 8;
            }
        } else if (gInstHealthTimers[player->playerIndex] < 200) {
            for (i = 0; i < updateRate; i++) {
                gInstHealthAlpha[player->playerIndex] -= gInstHealthAlpha[player->playerIndex] / 8;
            }
        }
        item = &currentobjects[FRONT_ITEM_HEALTH];
        texDPInit(&frontgfx);
        camCopyOrthoMatrix(mtx);
        viGetCurrentSize((s32 *) &width, (s32 *) &height);
        mtx[3][3] = width >> 1;
        if (numberOfPlayers == 1) {
            matrixTranslate(currentobjects[FRONT_ITEM_HEALTH].trans.x_position + 1.0f,
                            currentobjects[FRONT_ITEM_HEALTH].trans.y_position - 2.0f, 0.0f, mtx);
        } else {
            rl_instGetPos(0, player->playerIndex, &x, &y);
            matrixTranslate(x, y, 0.0f, mtx);
            matrixScale(0.4f, 0.4f, 1.0f, mtx);
        }
        mathMtxF2L(mtx, frontmtx);
        gSPMatrixDKR(frontgfx++, OS_K0_TO_PHYSICAL(frontmtx++), G_MTX_DKR_INDEX_0);
        gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(rl_insthealthmetervtxs), INST_ROW_VERTEX_COUNT, 0);
        if (numberOfPlayers != 1) {
            count = ((maxHealth * INST_HEALTH_PER_SEGMENT) + (INST_HEALTH_PER_SEGMENT - 1)) / INST_HEALTH_PER_SEGMENT;
            remaining = health;
            for (i = 0; i < count; i++) {
                if (remaining < INST_HEALTH_PER_SEGMENT) {
                    opacity = (gInstHealthAlpha[player->playerIndex] *
                               (((remaining * 92) / INST_HEALTH_PER_SEGMENT) + 100)) >> 8;
                    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, opacity);
                    gInstSegmentColours[player->playerIndex][i] =
                        (((INST_HEALTH_PER_SEGMENT - remaining) << 16) / INST_HEALTH_PER_SEGMENT) + (i << 17);
                } else {
                    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255,
                                    (gInstHealthAlpha[player->playerIndex] * 192) >> 8);
                }
                colour = gInstSegmentColours[player->playerIndex][i];
                colour = (((i << 17) - colour) / 8) + colour;
                gInstSegmentColours[player->playerIndex][i] = colour;
                if (remaining > INST_HEALTH_PER_SEGMENT) {
                    remaining -= INST_HEALTH_PER_SEGMENT;
                } else {
                    remaining = 0;
                }
                texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[2], 5, colour);
                gDPPipeSync(frontgfx++);
                opacity = (colour >> 8) & 0xFF;
                gDPSetEnvColor(frontgfx++, opacity, opacity, opacity, opacity);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(polys), 2, TRIN_ENABLE_TEXTURE);
                polyCount -= 2;
                polys += 2;
                if (polyCount == 0 && i != count - 1) {
                    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(&rl_insthealthmetervtxs[INST_ROW_VERTEX_COUNT]),
                                 INST_ROW_VERTEX_COUNT, 0);
                    polys = rl_insthealthmeterpolys;
                    polyCount = INST_SEGMENT_COUNT;
                }
            }
        } else {
            gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, (gInstHealthAlpha[player->playerIndex] * 192) >> 8);
            remaining = health % (maxHealth + 1);
            for (i = 0; i < maxHealth; i++) {
                target = i << 17;
                if (remaining <= 0) {
                    target += 0x10000;
                    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255,
                                    (gInstHealthAlpha[player->playerIndex] * 128) >> 8);
                }
                gInstSegmentColours[player->playerIndex][i] +=
                    (target - gInstSegmentColours[player->playerIndex][i]) >> 2;
                colour = gInstSegmentColours[player->playerIndex][i];
                texDPTextureX(&frontgfx, (TextureHeader *) frontendptrs[2], 5, colour);
                gDPPipeSync(frontgfx++);
                opacity = (colour >> 8) & 0xFF;
                gDPSetEnvColor(frontgfx++, opacity, opacity, opacity, opacity);
                gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(polys), 2, TRIN_ENABLE_TEXTURE);
                polyCount -= 2;
                polys += 2;
                if (polyCount == 0 && i != INST_SEGMENT_COUNT - 1) {
                    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(&rl_insthealthmetervtxs[INST_ROW_VERTEX_COUNT]),
                                 INST_ROW_VERTEX_COUNT, 0);
                    polys = rl_insthealthmeterpolys;
                    polyCount = INST_SEGMENT_COUNT;
                }
                remaining--;
            }
            camStandardOrtho(&frontgfx, &frontmtx);
            if (currentobjects[FRONT_ITEM_HEALTH].frame == -1000.0f) {
                item->frame = health / (maxHealth + 1);
            } else {
                for (i = 0; i < updateRate; i++) {
                    item->frame +=
                        ((health / (maxHealth + 1)) - item->frame) * 0.125f;
                }
            }
            objtrans = (gInstHealthAlpha[player->playerIndex] * 164) >> 8;
            frontDrawObj(FRONT_ITEM_HEALTH);
            objtrans = 255;
        }
    }
}

void instInitHealthMeter(void) {
    s16 angle;
    s32 i;
    s32 j;
    s32 colour;
    f32 outerRadius;
    f32 innerRadius;
    Vertex *vertex;

    rl_insthealthmetervtxs = (Vertex *) mmAlloc(2 * INST_ROW_VERTEX_COUNT * sizeof(Vertex), COLOUR_TAG_WHITE);
    if (rl_insthealthmetervtxs != NULL) {
        angle = 0;
        vertex = rl_insthealthmetervtxs;
        if (numberOfPlayers == 1) {
            innerRadius = 20.0f;
        } else {
            innerRadius = 14.0f;
        }
        outerRadius = 38.0f;
        for (i = 0; i < INST_ROW_VERTEX_COUNT; i++) {
            vertex->x = Sinf(angle) * outerRadius;
            vertex->y = Cosf(angle) * outerRadius;
            vertex->z = 0;
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = 255;
            vertex++;
            vertex->x = Sinf(angle) * innerRadius;
            vertex->y = Cosf(angle) * innerRadius;
            vertex->z = 0;
            vertex->r = 255;
            vertex->g = 255;
            vertex->b = 255;
            vertex->a = 255;
            vertex++;
            if (i != 6) {
                angle -= 0x10000 / INST_SEGMENT_COUNT;
            }
        }
        for (j = 0; j < INST_PLAYER_COUNT; j++) {
            colour = 0x10000;
            for (i = 0; i < INST_SEGMENT_COUNT; i++) {
                gInstSegmentColours[j][i] = colour;
                colour += 0x20000;
            }
            gInstHealthAlpha[j] = 255;
            gInstHealthTimers[j] = objTvTimes(900);
            gInstLastHealth[j] = 60;
        }
    }
}

void instFreeHealthMeter(void) {
    if (rl_insthealthmetervtxs != NULL) {
        mmFree(rl_insthealthmetervtxs);
        rl_insthealthmetervtxs = NULL;
    }
}

void instGetPos(s32 item, s32 playerIndex, s32 *x, s32 *y) {
    s32 mode;
    s32 itemX;
    s32 itemY;
    s32 offsetX;
    s32 offsetY;
    s16 *coordinates;

    mode = viGetVideoMode();
    item *= 2;
    if (numberOfPlayers == 2) {
        if ((mode & 1) || frontGet2PlayerSplit()) {
            offsetX = rl_playeroffsets[playerIndex * 2 + 4];
            offsetY = rl_playeroffsets[playerIndex * 2 + 5];
            coordinates = rl_twoplayerwidecoordinates;
        } else {
            offsetX = rl_playeroffsets[playerIndex * 2];
            offsetY = rl_playeroffsets[playerIndex * 2 + 1];
            coordinates = rl_twoplayercoordinates;
        }
    } else {
        offsetX = rl_playeroffsets[playerIndex * 2 + 8];
        offsetY = rl_playeroffsets[playerIndex * 2 + 9];
        coordinates = rl_fourplayercoordinates;
    }
    viConvertXY(&offsetX, &offsetY);
    itemX = coordinates[item];
    itemY = coordinates[item + 1];
    viConvertXY(&itemX, &itemY);
    *x = itemX + offsetX;
    *y = itemY + offsetY;
}

void instSpriteToScreenCoord(s32 *x, s32 *y) {
    u32 width;
    u32 height;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    *x = *x + (width >> 1);
    *y = (height >> 1) - *y;
}

void instScreenToSpriteCoord(s32 *x, s32 *y) {
    u32 width;
    u32 height;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    *x = *x - (width >> 1);
    *y = (height >> 1) - *y;
}

void instInitMsgQueues(void) {
    s32 i;

    InstMsgQueue *queue;

    queue = msgQueues;
    for (i = 0; i < INST_PLAYER_COUNT; i++, queue++) {
        bzero(queue, sizeof(InstMsgQueue));
        queue->msg = -1;
        gInstBarY[i] = INST_BAR_Y_HIDDEN;
        gInstBarWidth[i] = 0;
    }
}

s8 *instGetBarY(void) {
    return gInstBarY;
}

s16 *instGetBarWidth(void) {
    return gInstBarWidth;
}

void instQueueMsg(InstPlayer *player, s32 msg) {
    InstMsgQueue *queue;

    queue = &msgQueues[player->playerIndex];
    if (queue->count == INST_MSG_COUNT) {
        if (++queue->readIndex >= INST_MSG_COUNT) {
            queue->readIndex = 0;
        }
        queue->count--;
    }
    queue->msgs[queue->writeIndex] = msg;
    if (++queue->writeIndex >= INST_MSG_COUNT) {
        queue->writeIndex = 0;
    }
    queue->count++;
}

void instLockMsg(InstPlayer *player, s32 msg) {
    InstMsgQueue *queue;

    queue = &msgQueues[player->playerIndex];
    queue->locked = TRUE;
    queue->msg = msg;
}

void instUnlockMsg(InstPlayer *player) {
    InstMsgQueue *queue;

    queue = &msgQueues[player->playerIndex];
    queue->locked = FALSE;
}

void instMsgQueueTick(InstPlayer *player, s32 updateRate) {
    InstMsgQueue *queue;
    s32 locked;

    queue = &msgQueues[player->playerIndex];
    if (queue->timer != 0 || queue->count != 0 || queue->locked) {
        if (numberOfPlayers == 1) {
            if (currentobjects[FRONT_ITEM_MESSAGE].trans.x_position < INST_MSG_X_SHOWN) {
                currentobjects[FRONT_ITEM_MESSAGE].trans.x_position += updateRate * 8;
                if (currentobjects[FRONT_ITEM_MESSAGE].trans.x_position > INST_MSG_X_SHOWN) {
                    currentobjects[FRONT_ITEM_MESSAGE].trans.x_position = INST_MSG_X_SHOWN;
                }
            }
            locked = queue->locked;
        } else {
            if (gInstBarY[player->playerIndex] > INST_BAR_Y_SHOWN) {
                gInstBarY[player->playerIndex] -= updateRate * 2;
                if (gInstBarY[player->playerIndex] < INST_BAR_Y_SHOWN) {
                    gInstBarY[player->playerIndex] = INST_BAR_Y_SHOWN;
                }
            } else {
                gInstBarWidth[player->playerIndex] += updateRate * 4;
                if (gInstBarWidth[player->playerIndex] > INST_BAR_WIDTH_SHOWN) {
                    gInstBarWidth[player->playerIndex] = INST_BAR_WIDTH_SHOWN;
                }
            }
            locked = queue->locked;
        }
        if (!locked) {
            if (numberOfPlayers == 1 ||
                (numberOfPlayers != 1 && gInstBarY[player->playerIndex] == INST_BAR_Y_SHOWN)) {
                queue->timer -= updateRate;
            }
            if (queue->timer < 0) {
                if (queue->count == 0) {
                    queue->timer = 0;
                } else {
#ifdef VERSION_jpn
                    queue->timer += objTvTimes(200);
#else
                    queue->timer += objTvTimes(120);
#endif
                    queue->msg = queue->msgs[queue->readIndex];
                    queue->readIndex++;
                    queue->unk4E = 0;
                    if (queue->readIndex >= INST_MSG_COUNT) {
                        queue->readIndex = 0;
                    }
                    queue->count--;
                }
            }
        }
    } else if (numberOfPlayers == 1) {
        currentobjects[FRONT_ITEM_MESSAGE].trans.x_position -= updateRate * 8;
        if (currentobjects[FRONT_ITEM_MESSAGE].trans.x_position < INST_MSG_X_HIDDEN) {
            currentobjects[FRONT_ITEM_MESSAGE].trans.x_position = INST_MSG_X_HIDDEN;
        }
    } else {
        gInstBarWidth[player->playerIndex] -= updateRate * 4;
        if (gInstBarWidth[player->playerIndex] < 0) {
            gInstBarWidth[player->playerIndex] = 0;
            gInstBarY[player->playerIndex] += updateRate * 2;
            if (gInstBarY[player->playerIndex] > INST_BAR_Y_HIDDEN) {
                gInstBarY[player->playerIndex] = INST_BAR_Y_HIDDEN;
            }
        }
    }
}

void frontSetInstrumentsHide(s32 hide) {
    hideinstruments = hide;
}

void frontGetTime(s32 time, char *minuteText, char *secondText, char *hundredthText) {
    s32 minutes;
    s32 seconds;
    s32 hundredths;

#if defined(VERSION_jpn)
    minutes = time / 3600;
    time -= minutes * 3600;
    seconds = time / 60;
    time -= seconds * 60;
    hundredths = (time * 100) / 60;
    if (minutes >= 100) {
        minutes = 99;
        seconds = 59;
        hundredths = 99;
    }
#elif defined(VERSION_pal)
    minutes = time / 3000;
    time -= minutes * 3000;
    seconds = time / 50;
    time -= seconds * 50;
#else
    if (viFramesPerSecond == 50) {
        time = (f32) time * 1.2;
    }
    minutes = time / 3600;
#endif
    if (minutes < 10) {
        sprintf(minuteText, "0%d", minutes);
    } else {
        sprintf(minuteText, "%d", minutes);
    }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
    seconds = (time - (minutes * 3600)) / 60;
#endif
    if (seconds < 10) {
        sprintf(secondText, "0%d", seconds);
    } else {
        sprintf(secondText, "%d", seconds);
    }
#if defined(VERSION_pal)
    hundredths = (time * 100) / 50;
#elif !defined(VERSION_jpn)
    hundredths = ((time - (seconds * 60) - (minutes * 3600)) * 100) / 60;
#endif
    if (hundredths < 10) {
        sprintf(hundredthText, "0%d", hundredths);
    } else {
        sprintf(hundredthText, "%d", hundredths);
    }
}

void frontGetHourTime(s32 time, char *hourText, char *minuteText, char *secondText, char *hundredthText) {
    s32 minutes;
    s32 seconds;
    s32 hundredths;
    s32 hours;

#if defined(VERSION_jpn)
    minutes = time / 3600;
    time -= minutes * 3600;
    seconds = time / 60;
    time -= seconds * 60;
    hundredths = (time * 100) / 60;
    hours = minutes / 60;
    minutes %= 60;
    if (hours >= 100) {
        hours = 99;
        minutes = 59;
        seconds = 59;
        hundredths = 99;
    }
    if (minutes < 10) {
        sprintf(minuteText, "0%d", minutes);
    } else {
        sprintf(minuteText, "%d", minutes);
    }
#elif defined(VERSION_pal)
    minutes = time / 3000;
    time -= minutes * 3000;
    seconds = time / 50;
    time -= seconds * 50;
    hours = minutes / 60;
    minutes %= 60;
    if (minutes < 10) {
        sprintf(minuteText, "0%d", minutes);
    } else {
        sprintf(minuteText, "%d", minutes);
    }
#else
    if (viFramesPerSecond == 50) {
        time = (f32) time * 1.2;
    }
    minutes = time / 3600;
    hours = minutes % 60;
    if (hours < 10) {
        sprintf(minuteText, "0%d", hours);
    } else {
        sprintf(minuteText, "%d", hours);
    }
    seconds = (time - (minutes * 3600)) / 60;
#endif
    if (seconds < 10) {
        sprintf(secondText, "0%d", seconds);
    } else {
        sprintf(secondText, "%d", seconds);
    }
#if defined(VERSION_pal)
    hundredths = (time * 100) / 50;
#elif !defined(VERSION_jpn)
    hundredths = ((time - (seconds * 60) - (minutes * 3600)) * 100) / 60;
#endif
    if (hundredths < 10) {
        sprintf(hundredthText, "0%d", hundredths);
    } else {
        sprintf(hundredthText, "%d", hundredths);
    }
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
    hours = minutes / 60;
#endif
    sprintf(hourText, "%d", hours);
}
