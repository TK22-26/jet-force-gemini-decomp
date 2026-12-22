// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define piRomLoadSection rl_piRomLoadSection
#define viFrameRateReset rl_viFrameRateReset
#define texDPInit rl_texDPInit
#define Player rl_Player
#define Table rl_Table

#include "common.h"
#include "gameVi.h"
#include "memory.h"
#include "pi.h"
#include "textures.h"

#define FMV_PLAYER_COUNT 2
#define FMV_BUFFER_COUNT 4
#define FMV_ASSET 0x46
#define FMV_NONE -1

#define FMV_FLAG_REVERSE 0x01
#define FMV_FLAG_PING_PONG 0x02
#define FMV_FLAG_LOOP 0x04
#define FMV_FLAG_FIRST_UPDATE 0x80

typedef struct FmvEntry {
    /* 0x00 */ s16 width;
    /* 0x02 */ s16 height;
    /* 0x04 */ s16 frameCount;
    /* 0x06 */ u8 format;
    /* 0x07 */ u8 frameRate;
    /* 0x08 */ s32 offset;
    /* 0x0C */ s32 frameSize;
} FmvEntry;

typedef struct FmvPlayer {
    /* 0x00 */ s8 movie; // FMV_NONE when the player is free.
    /* 0x01 */ u8 size;  // G_IM_SIZ counted down from 32-bit.
    /* 0x02 */ u8 flags;
    /* 0x03 */ u8 brightness;
    /* 0x04 */ s32 time; // Frame number, 24.8.
    /* 0x08 */ s16 x;
    /* 0x0A */ s16 y;
    /* 0x0C */ u8 padC[2];
    /* 0x0E */ s8 current; // Buffer with the current frame.
    /* 0x0F */ s8 next;    // Buffer with the following frame.
    /* 0x10 */ s8 frames[FMV_BUFFER_COUNT];
    /* 0x14 */ void *buffers[FMV_BUFFER_COUNT];
} FmvPlayer;

extern FmvEntry *Table;
extern FmvPlayer Player[FMV_PLAYER_COUNT];

// Blend from the current frame to the next by the environment colour, then scale by the primitive colour.
Gfx gFmvDrawModes[2][5] = {
    {
        gsDPPipeSync(),
        gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
        gsDPSetCombineLERP(TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, COMBINED, 0,
                           PRIMITIVE, 0, COMBINED, 0, PRIMITIVE, 0),
        gsDPSetOtherMode(DKR_OMH_2CYC_POINT_NOPERSP, DKR_OML_COMMON | G_RM_NOOP | G_RM_OPA_SURF2),
        gsSPEndDisplayList(),
    },
    {
        gsDPPipeSync(),
        gsSPClearGeometryMode(G_ZBUFFER | G_FOG),
        gsDPSetCombineLERP(TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, TEXEL1, TEXEL0, ENVIRONMENT, TEXEL0, COMBINED, 0,
                           PRIMITIVE, 0, COMBINED, 0, PRIMITIVE, 0),
        gsDPSetOtherMode(DKR_OMH_COMMON | G_CYC_2CYCLE | G_TT_NONE | G_TF_BILERP | G_TP_NONE,
                         DKR_OML_COMMON | G_RM_NOOP | G_RM_AA_OPA_SURF2),
        gsSPEndDisplayList(),
    },
};

void rl_fmvStop(FmvPlayer *player); // The function below, reached through the import table.

FmvPlayer *fmvStart(s32 movie, s32 x, s32 y, s32 brightness, s32 flags) {
    FmvPlayer *player;
    FmvEntry *entry;
    s32 remaining;
    s32 i;
    s32 bits;
    s32 size;
    s32 offset;

    player = Player;
    remaining = FMV_PLAYER_COUNT;
    while (player->movie >= 0 && remaining--) {
        player++;
    }
    if (remaining < 0) {
        return NULL;
    }
    entry = &Table[movie];
    switch (entry->format) {
        case 0:
            bits = 32;
            player->size = 0;
            break;
        case 1:
            bits = 4;
            player->size = 3;
            break;
        case 2:
            bits = 8;
            player->size = 2;
            break;
        case 3:
            bits = 16;
            player->size = 1;
            break;
        default:
            bits = 0;
            player->size = 0;
            break;
    }
    size = (entry->width * bits * entry->height) >> 3;
    if (size) {
        player->movie = movie;
        player->flags = flags | FMV_FLAG_FIRST_UPDATE;
        player->brightness = brightness;
        player->time = 0;
        player->x = x;
        player->y = y;
        player->current = -1;
        player->next = -1;
        for (i = 0; i < FMV_BUFFER_COUNT; i++) {
            player->frames[i] = -1;
            player->buffers[i] = mmAlloc(size, -1);
        }
        if (player->buffers[0] == NULL || player->buffers[1] == NULL || player->buffers[2] == NULL ||
            player->buffers[3] == NULL) {
            rl_fmvStop(player);
            player = NULL;
        } else {
            offset = entry->offset;
            player->frames[0] = 0;
            piRomLoadSection(FMV_ASSET, player->buffers[0], offset, entry->frameSize);
            offset = entry->offset + entry->frameSize;
            player->frames[1] = 1;
            piRomLoadSection(FMV_ASSET, player->buffers[1], offset, entry->frameSize);
            viFrameRateReset();
        }
    }
    return player;
}

void fmvStop(FmvPlayer *player) {
    s32 i;

    if (player != NULL && player->movie != FMV_NONE) {
        player->movie = FMV_NONE;
        for (i = 0; i < FMV_BUFFER_COUNT; i++) {
            if (player->buffers[i] != NULL) {
                mmFree(player->buffers[i]);
                player->buffers[i] = NULL;
            }
        }
    }
}

void fmvUpdate(FmvPlayer *player, s32 updateRate) {
    s32 i;
    s32 end;
    s32 frame;
    s32 nextFrame;
    s32 current;
    s32 next;
    s32 step;
    s32 offset;
    FmvEntry *entry;

    if (player != NULL && player->movie != FMV_NONE) {
        entry = &Table[player->movie];
        if (player->flags & FMV_FLAG_LOOP) {
            end = (entry->frameCount << 8) - 1;
        } else {
            end = (entry->frameCount - 1) << 8;
        }
        if (player->flags & FMV_FLAG_FIRST_UPDATE) {
            player->flags &= ~FMV_FLAG_FIRST_UPDATE;
        } else {
#ifdef VERSION_pal
            step = ((entry->frameRate << 8) / 50) * updateRate;
#else
            step = ((entry->frameRate << 8) / 60) * updateRate;
#endif
            do {
                if (player->flags & FMV_FLAG_REVERSE) {
                    player->time -= step;
                    if (player->time < 0) {
                        if (player->flags & FMV_FLAG_LOOP) {
                            if (player->flags & FMV_FLAG_PING_PONG) {
                                player->time = -player->time;
                                player->flags &= ~FMV_FLAG_REVERSE;
                            } else {
                                player->time += end;
                            }
                        } else {
                            player->time = 0;
                        }
                    }
                } else {
                    player->time += step;
                    if (player->time > end) {
                        if (player->flags & FMV_FLAG_PING_PONG) {
                            player->time = (end - player->time) + end;
                            player->flags |= FMV_FLAG_REVERSE;
                        } else if (player->flags & FMV_FLAG_LOOP) {
                            player->time -= end;
                        } else {
                            player->time = end;
                        }
                    }
                }
            } while (player->time < 0 || player->time > end);
        }
        frame = player->time >> 8;
        nextFrame = frame + 1;
        if (nextFrame >= entry->frameCount) {
            nextFrame = 0;
        }
        current = -1;
        next = -1;
        i = FMV_BUFFER_COUNT;
        while (i--) {
            if (player->frames[i] == frame) {
                current = i;
            }
            if (player->frames[i] == nextFrame) {
                next = i;
            }
        }
        if (current < 0) {
            i = FMV_BUFFER_COUNT;
            while (i--) {
                if (i != next && i != player->current && i != player->next) {
                    current = i;
                    offset = entry->offset + (frame * entry->frameSize);
                    player->frames[i] = frame;
                    piRomLoadSection(FMV_ASSET, player->buffers[i], offset, entry->frameSize);
                    break;
                }
            }
        }
        if (next < 0) {
            i = FMV_BUFFER_COUNT;
            while (i--) {
                if (i != current && i != player->current && i != player->next) {
                    next = i;
                    offset = entry->offset + (nextFrame * entry->frameSize);
                    player->frames[i] = nextFrame;
                    piRomLoadSection(FMV_ASSET, player->buffers[i], offset, entry->frameSize);
                    break;
                }
            }
        }
        player->current = current;
        player->next = next;
    }
}

void fmvDraw(FmvPlayer *player, Gfx **dList, f32 scale) {
    s32 width;
    s32 height;
    u8 *current;
    u8 *next;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    s32 stripHeight;
    s32 lines;
    s32 texStep;
    s32 blend;
    s32 pitch;

    if (player != NULL && player->movie != FMV_NONE) {
        width = Table[player->movie].width;
        height = Table[player->movie].height;
        current = player->buffers[player->current];
        next = player->buffers[player->next];
        blend = player->time & 0xFF;
        if (scale == 1.0f) {
            gSPDisplayList((*dList)++, gFmvDrawModes[0]);
        } else {
            gSPDisplayList((*dList)++, gFmvDrawModes[1]);
        }
        gDPSetPrimColor((*dList)++, 0, 0, player->brightness, player->brightness, player->brightness, 255);
        gDPSetEnvColor((*dList)++, blend, blend, blend, blend);
        left = player->x << 2;
        top = player->y << 16;
        bottom = top;
        pitch = width * sizeof(u16);
        right = width * scale * 4.0f;
        right += left;
        texStep = 1024.0f / scale;
        scale *= 65536.0f;
        // Texture memory holds 0x800 bytes of each frame, so draw the picture in strips.
        stripHeight = (0x800 / pitch) & ~1;
        while (height) {
            if (stripHeight < height) {
                lines = stripHeight;
                height -= stripHeight;
            } else {
                lines = height;
                height = 0;
            }
            bottom += (s32) (lines * scale);
            gDPLoadMultiBlockS((*dList)++, next, 0x100, 1, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, lines, 0,
                               G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gDPLoadTextureBlockS((*dList)++, current, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, lines, 0, G_TX_CLAMP,
                                 G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle((*dList)++, left, top >> 14, right, bottom >> 14, 0, 0, 0, texStep, texStep);
            top = bottom;
            current += lines * pitch;
            next += lines * pitch;
        }
        texDPInit(dList);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
    }
}
