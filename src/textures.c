#include "textures.h"
#include "common.h"
#include "math/math.h"
#include "objects.h"

const char D_800ADD40[] = "Error: Texture no %x out of range on load. !!\n";
const char D_800ADD70[] = "Restore to %x\n";
const char D_800ADD80[] = "Restore1 to %x\n";
const char D_800ADD90[] = "TEX Error: Palette memory overflow!!\n";
const char D_800ADDB8[] = "TEX Error: TexTab overflow!!\n";
const char D_800ADDD8[] = "texFreeTexture: NULL tex!!\n";
const char D_800ADDF4[] = "TEX Error: Tryed to deallocate non-existent texture!!\n";
const char D_800ADE2C[] = "SRPBUF overflow!!\n";
const char D_800ADE40[] = "Error: Sprite table overflow!!\n";
const char D_800ADE60[] = "texFreeSprite: NULL sprite!!\n";
const char D_800ADE80[] = "TEXSPR Error: Tryed to deallocate non-existent sprite!!\n";

enum TriangleBatchFlags {
    BATCH_FLAGS_NONE = 0,
    BATCH_FLAGS_BIT0 = (1 << 0),
    BATCH_FLAGS_BIT1 = (1 << 1),
    BATCH_FLAGS_BIT2 = (1 << 2),
    BATCH_FLAGS_BIT3 = (1 << 3),
    BATCH_FLAGS_BIT4 = (1 << 4),
    BATCH_FLAGS_BIT5 = (1 << 5),
    BATCH_FLAGS_BIT6 = (1 << 6),
    BATCH_FLAGS_BIT7 = (1 << 7),
    BATCH_FLAGS_BIT8 = (1 << 8),
    BATCH_FLAGS_BIT9 = (1 << 9),
    BATCH_FLAGS_BIT10 = (1 << 10),
    BATCH_FLAGS_BIT11 = (1 << 11),
    BATCH_FLAGS_BIT12 = (1 << 12),
    BATCH_FLAGS_BIT13 = (1 << 13),
    BATCH_FLAGS_BIT14 = (1 << 14),
    BATCH_FLAGS_BIT15 = (1 << 15),
    BATCH_FLAGS_BIT16 = (1 << 16),
    BATCH_FLAGS_BIT17 = (1 << 17),
    BATCH_FLAGS_BIT18 = (1 << 18),
    BATCH_FLAGS_BIT19 = (1 << 19),
    BATCH_FLAGS_BIT20 = (1 << 20),
    BATCH_FLAGS_BIT21 = (1 << 21),
    BATCH_FLAGS_BIT22 = (1 << 22),
    BATCH_FLAGS_BIT23 = (1 << 23),
    BATCH_FLAGS_BIT24 = (1 << 24),
    BATCH_FLAGS_BIT25 = (1 << 25),
    BATCH_FLAGS_BIT26 = (1 << 26),
    BATCH_FLAGS_BIT27 = (1 << 27),
    BATCH_FLAGS_BIT28 = (1 << 28),
    BATCH_FLAGS_BIT29 = (1 << 29),
    BATCH_FLAGS_BIT30 = (1 << 30),
    BATCH_FLAGS_BIT31 = (1 << 31)
};

void texFreeTexture(TextureHeader *tex); // Non Matching

#include "fx.h"
#include "memory.h"
#include "pi.h"
#include "rzip.h"

#define MAX_TEXTURES 700
#define MAX_SPRITES 100
#define PALETTE_MEMORY_SIZE 0x280
#define SPRITE_BUFFER_SIZE 0x200
#define MAX_TEXTURES_PER_BATCH 5

// Vertex 0 holds the billboard anchor, so sprite vertices are loaded from index 1.
#define gSPVertexSprite(pkt, v, n, v0) \
    gDma1p(pkt, G_VTX, v, ((((n) << 3) + ((n) << 1)) + 8) | ((v0) << 9), ((n) << 3) | ((u32) (v) &6))

/* Sprite as stored in the cartridge. */
typedef struct SpriteAsset {
    /* 0x00 */ s16 baseTextureId;
    /* 0x02 */ s16 numberOfFrames;
    /* 0x04 */ s16 anchorX;
    /* 0x06 */ s16 anchorY;
    /* 0x08 */ u8 primR;
    /* 0x09 */ u8 primG;
    /* 0x0A */ u8 primB;
    /* 0x0B */ u8 envR;
    /* 0x0C */ u8 envG;
    /* 0x0D */ u8 envB;
    /* 0x0E */ s16 flags;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ u8 frameTextures[1]; // First texture of each frame. The entry after the last frame is the total.
} SpriteAsset;

typedef struct ColourCycleFrame {
    /* 0x00 */ u8 red;
    /* 0x01 */ u8 green;
    /* 0x02 */ u8 blue;
    /* 0x03 */ u8 alpha;
    /* 0x04 */ s32 time;
} ColourCycleFrame;

typedef struct ColourCycleTable {
    /* 0x00 */ s32 numberFrames;
    /* 0x04 */ s32 totalTime;
    /* 0x08 */ ColourCycleFrame frames[1];
} ColourCycleTable;

extern s32 mmColourTagUnk1;
extern DrawMode D_800A48E0_A54E0[]; // Textured
extern DrawMode D_800A4BE0_A57E0[]; // Untextured
extern DrawMode D_800A4CE0_A58E0[]; // Sprites
extern u8 D_800A4E70_A5A70;
extern s32 *D_800FECE8_B9528; // Texture cache. See ASSETCACHE_ID and ASSETCACHE_PTR
extern s32 *D_800FECEC_B952C;
extern s32 D_800FECF0_B9530;
extern s32 D_800FECF8_B9538[2];
extern s32 D_800FED00_B9540;
extern s32 D_800FED04_B9544;
extern s32 *D_800FED08_B9548;
extern s32 *D_800FED0C_B954C; // Sprite cache. See ASSETCACHE_ID and ASSETCACHE_PTR
extern SpriteAsset *D_800FED10_B9550;
extern s32 D_800FED18_B9558;
extern s32 D_800FED1C_B955C;
extern Vertex *D_800FED20_B9560;
extern Gfx *D_800FED24_B9564;
extern Triangle *D_800FED28_B9568;
extern TextureHeader *D_800FED2C_B956C;

void texBuildSpriteFrame(SpriteAsset *asset, TextureSprite *sprite, s32 frame);
void fxCpuTextureRequired(s32 id, TextureHeader *texture);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);

void texInitTextures(void) {
    s32 i;

    D_800FECE8_B9528 = (s32 *) mmAlloc(MAX_TEXTURES * 2 * sizeof(s32), COLOUR_TAG_MAGENTA);
    D_800FECEC_B952C = (s32 *) mmAlloc(PALETTE_MEMORY_SIZE, COLOUR_TAG_MAGENTA);
    D_800FECF0_B9530 = 0;
    D_800FED00_B9540 = 0;
    D_800FECE0_B9520[0] = (s32 *) piRomLoad(3);
    D_800FECE0_B9520[1] = (s32 *) piRomLoad(1);
    for (i = 0; D_800FECE0_B9520[0][i] != -1; i++) {}
    D_800FECF8_B9538[0] = --i;
    for (i = 0; D_800FECE0_B9520[1][i] != -1; i++) {}
    D_800FECF8_B9538[1] = --i;
    D_800FED0C_B954C = (s32 *) mmAlloc(MAX_SPRITES * 2 * sizeof(s32), COLOUR_TAG_MAGENTA);
    D_800FED10_B9550 = (SpriteAsset *) mmAlloc(SPRITE_BUFFER_SIZE, COLOUR_TAG_MAGENTA);
    D_800FED18_B9558 = 0;
    D_800FED08_B9548 = (s32 *) piRomLoad(0x16);
    D_800FED14_B9554 = 0;
    while (D_800FED08_B9548[D_800FED14_B9554] != -1) {
        D_800FED14_B9554++;
    }
    D_800FED14_B9554--;
    D_800FED2C_B956C = (TextureHeader *) mmAlloc(0x28, COLOUR_TAG_MAGENTA);
    D_800FED04_B9544 = 0;
}

void texDisableModes(s32 flags) {
    D_800A4E68_A5A68 |= flags;
}

void texEnableModes(s32 flags) {
    D_800A4E68_A5A68 &= ~flags;
}

void texModelTextureLoad(u8 arg0) {
    D_800A4E6C_A5A6C = arg0;
}

TextureHeader *texLoadTexture(s32 arg0) {
    s32 i;
    s32 assetIndex;
    s32 assetTable;
    s32 slot;
    s32 assetOffset;
    s32 assetSize;
    TextureHeader *tex;
    s32 assetSection;
    u8 *compressed;
    Gfx *gfx;
    s32 uncompressedSize;
    s32 bufferSize;

    arg0 &= 0xFFFF;
    assetIndex = arg0;
    assetSection = 2;
    assetTable = 0;
    if (arg0 & 0x8000) {
        assetTable = 1;
        assetIndex = arg0 & 0x7FFF;
        assetSection = 0;
    }
    if (assetIndex >= D_800FECF8_B9538[assetTable] || assetIndex < 0) {
        arg0 = 0;
    }
    for (i = 0; i < D_800FECF0_B9530; i++) {
        if (arg0 == D_800FECE8_B9528[ASSETCACHE_ID(i)]) {
            tex = (TextureHeader *) D_800FECE8_B9528[ASSETCACHE_PTR(i)];
            tex->numberOfInstances++;
            return tex;
        }
    }
    assetOffset = D_800FECE0_B9520[assetTable][assetIndex];
    assetSize = D_800FECE0_B9520[assetTable][assetIndex + 1] - assetOffset;
    mmColourTagUnk1 = arg0;
    piRomLoadSection(assetSection, D_800FED2C_B956C, assetOffset, 0x28);
    if (!D_800FED2C_B956C->unk19) {
        if (D_800A4E7C_A5A7C) {
            tex = mmAllocAtAddr(assetSize + 0x90, D_800A4E7C_A5A7C, D_800A4E60_A5A60);
        } else {
            tex = (TextureHeader *) mmAlloc2(assetSize + 0x90, D_800A4E60_A5A60);
        }
        mmColourTagUnk1 = -1;
        if (tex == NULL) {
            return NULL;
        }
        piRomLoadSection(assetSection, tex, assetOffset, assetSize);
    } else {
        uncompressedSize = rzipUncompressSize((u8 *) (D_800FED2C_B956C + 1));
        if (uncompressedSize < assetSize) {
            bufferSize = assetSize;
        } else {
            bufferSize = uncompressedSize;
        }
        bufferSize += 0x20;
        if (D_800A4E7C_A5A7C) {
            tex = mmAllocAtAddr(bufferSize + 0x90, D_800A4E7C_A5A7C, D_800A4E60_A5A60);
        } else {
            tex = (TextureHeader *) mmAlloc2(bufferSize + 0x90, D_800A4E60_A5A60);
        }
        mmColourTagUnk1 = -1;
        if (tex == NULL) {
            return NULL;
        }
        compressed = (u8 *) tex + bufferSize - assetSize;
        compressed -= (s32) compressed % 16;
        piRomLoadSection(assetSection, compressed, assetOffset, assetSize);
        rzipUncompress(compressed + 0x20, (u8 *) tex);
        assetSize = uncompressedSize;
    }
    slot = -1;
    for (i = 0; i < D_800FECF0_B9530; i++) {
        if (D_800FECE8_B9528[ASSETCACHE_ID(i)] == -1) {
            slot = i;
        }
    }
    if (slot == -1) {
        slot = D_800FECF0_B9530++;
    }
    D_800FECE8_B9528[ASSETCACHE_ID(slot)] = arg0;
    D_800FECE8_B9528[ASSETCACHE_PTR(slot)] = (s32) tex;
    gfx = (Gfx *) mmAlign16((u8 *) tex + assetSize);
    texBuildDisplayList(tex, gfx);
    if (D_800FED00_B9540 >= PALETTE_MEMORY_SIZE) {
        return NULL;
    }
    if (D_800FECF0_B9530 > MAX_TEXTURES) {
        return NULL;
    }
    return tex;
}

void texFreeTexture(TextureHeader *tex) {
    s32 i;

    if (tex != NULL) {
        if (--tex->numberOfInstances <= 0) {
            for (i = 0; i < D_800FECF0_B9530; i++) {
                if ((s32) tex == D_800FECE8_B9528[ASSETCACHE_PTR(i)]) {
                    mmFree(tex);
                    D_800FECE8_B9528[ASSETCACHE_ID(i)] = -1;
                    D_800FECE8_B9528[ASSETCACHE_PTR(i)] = -1;
                    break;
                }
            }
        }
    }
}

s32 texGetTextureNum(TextureHeader *tex) {
    s32 i;

    for (i = 0; i < D_800FECF0_B9530; i++) {
        if ((s32) tex == D_800FECE8_B9528[ASSETCACHE_PTR(i)]) {
            return D_800FECE8_B9528[ASSETCACHE_ID(i)];
        }
    }
    return -1;
}

void texLoadTextureAddr(s32 textureId, TextureHeader *addr) {
    D_800A4E7C_A5A7C = (u8 *) addr;
    texLoadTexture(textureId);
    D_800A4E7C_A5A7C = 0;
}

void setTexMemColour(s32 tagId) {
    D_800A4E60_A5A60 = tagId;
}

typedef struct Struct_Unk_8007B46C {
    u8 pad0[0x12];
    u16 unk12;
    u8 pad14[2];
    s16 unk16;
    u8 pad17[8];
} Struct_Unk_8007B46C;

TextureHeader *texFrame(TextureHeader *texHead, s32 offset) {
    TextureHeader *ret = texHead + 1;
    if (offset > 0) {
        if (offset < texHead->numOfTextures << 8) {
            ret = (TextureHeader *) (((u8 *) texHead) + ((offset >> 16) * texHead->textureSize)) + 1;
        }
    }
    return ret;
}

/**
 * Resets all render settings to the default state.
 * The next draw call will be forced to apply all settings instead of skipping unecessary steps.
 */
void texDPInit(Gfx **dlist) {
    D_800A4E68_A5A68 = 0;
    D_800FED34_B9574 = 0;
    D_800FED38_B9578 = 0;
    D_800FED30_B9570 = 0;
    D_800FED3C_B957C = 0;
    D_800FED40_B9580 = 1;
    D_800FED44_B9584 = 1;
    if (dlist != NULL) {
        gDPPipeSync((*dlist)++);
        gSPSetGeometryMode((*dlist)++, G_FOG | G_SHADING_SMOOTH | G_SHADE | G_ZBUFFER);
    }
}

void texDPTextureX(Gfx **dList, TextureHeader *texhead, s32 flags, s32 texOffset) {
    Gfx *gfx;
    Gfx *cmd;
    s32 hasTexture;
    s32 numFrames;
    s32 frame;
    s32 nextFrame;
    s32 key;
    TextureHeader *texture;
    TextureHeader *nextTexture;
    DrawMode *table;
    DrawMode *mode;
    s32 group;

    gfx = *dList;
    hasTexture = FALSE;
    if (texhead != NULL) {
        numFrames = texhead->numOfTextures;
        numFrames >>= 8;
        key = texOffset >> 16;
        if (numFrames >= 2 && key < numFrames && !D_800A4E6C_A5A6C) {
            texture = (TextureHeader *) ((u8 *) texhead + key * texhead->textureSize) + 1;
            if ((texhead->flags & 0x40) && texhead->unk1B < 2) {
                nextFrame = key + 1;
                if (nextFrame >= numFrames) {
                    if (texhead->unk18) {
                        nextFrame = 0;
                    } else {
                        nextFrame = numFrames - 1;
                    }
                }
                nextTexture = (TextureHeader *) ((u8 *) texhead + nextFrame * texhead->textureSize) + 1;
            } else {
                nextTexture = texture;
            }
        } else {
            texture = texhead + 1;
            nextTexture = texture;
        }
        flags |= texhead->flags;
        hasTexture = TRUE;
        table = D_800A48E0_A54E0;
        if (texture != D_800FED34_B9574 || nextTexture != D_800FED38_B9578) {
            D_800FED34_B9574 = texture;
            D_800FED38_B9578 = nextTexture;
            cmd = texhead->cmd;
            gfx->words.w0 = cmd->words.w0;
            gfx->words.w1 = (u32) texture;
            gfx++;
            cmd++;
            if (texhead->unk1B >= 2) {
                gSPDisplayList(gfx++, cmd);
            } else {
                gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(cmd), 6);
                if ((texhead->flags & 0x40) && texhead->unk1B < 2) {
                    cmd += 6;
                    gfx->words.w0 = cmd->words.w0;
                    gfx->words.w1 = (u32) nextTexture;
                    gfx++;
                    cmd++;
                    gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(cmd), 6);
                }
            }
        }
    } else {
        table = D_800A4BE0_A57E0;
    }
    if ((flags & 0x80) && D_800A4E70_A5A70) {
        flags = (flags & ~0x80) | 4;
    }
    flags &= ~D_800A4E68_A5A68;
    numFrames = (flags & 0x70) >> 4;
    if (hasTexture) {
        if (texhead->unk1B >= 2) {
            numFrames += 0x20;
            if (flags & 0x80) {
                numFrames += 8;
            }
        } else if (flags & 0x80) {
            numFrames += 8;
        } else if (flags & 0x100) {
            numFrames += 0x10;
        } else if (flags & 0x200) {
            numFrames += 0x18;
        }
    } else if (flags & 0x400) {
        numFrames += 8;
    }
    mode = table;
    mode += numFrames;
    frame = mode->flagBase | (flags & mode->flagMask);
    key = (numFrames << 8) | frame;
    if (key != D_800FED3C_B957C || table != D_800FED30_B9570) {
        D_800FED3C_B957C = key;
        group = frame >> 3;
        D_800FED30_B9570 = table;
        gDPPipeSync(gfx++);
        if (frame & 2) {
            if (!D_800FED40_B9580) {
                gSPSetGeometryMode(gfx++, G_ZBUFFER);
            }
            D_800FED40_B9580 = TRUE;
        } else {
            if (D_800FED40_B9580) {
                gSPClearGeometryMode(gfx++, G_ZBUFFER);
            }
            D_800FED40_B9580 = FALSE;
        }
        if (frame & 8) {
            if (!D_800FED44_B9584) {
                gSPSetGeometryMode(gfx++, G_FOG);
            }
            D_800FED44_B9584 = TRUE;
        } else {
            if (D_800FED44_B9584) {
                gSPClearGeometryMode(gfx++, G_FOG);
            }
            D_800FED44_B9584 = FALSE;
        }
        gfx->words.w0 = mode->groupModes[group].words.w0;
        gfx->words.w1 = mode->groupModes[group].words.w1;
        gfx++;
        gfx->words.w0 = mode->flagModes[frame].words.w0;
        gfx->words.w1 = mode->flagModes[frame].words.w1;
        gfx++;
    }
    *dList = gfx;
}

void sprSetTextureFilter(s32 arg0) {
    D_800A4E64_A5A64 = arg0;
}

void sprSetIA2ColOverride(u8 arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4, u8 arg5) {
    D_800FED48_B9588 = arg0;
    D_800FED49_B9589 = arg1;
    D_800FED4A_B958A = arg2;
    D_800FED4B_B958B = arg3;
    D_800FED4C_B958C = arg4;
    D_800FED4D_B958D = arg5;
    D_800A4E74_A5A74 = 1;
}

void sprClearIA2ColOverride(void) {
    D_800A4E74_A5A74 = 0;
}

void sprDPset(Gfx **dlist, TextureSprite *sprite, s32 flags, f32 frame, u8 alpha) {
    DrawMode *table;
    DrawMode *mode;
    s32 frameNum;
    s32 index;
    s32 key;
    s32 drawFlags;
    s32 numTextures;
    s32 firstTexture;
    Gfx *cmds;
    s32 i;
    Gfx *gfx;
    s32 j;
    s32 group;
    TextureHeader *tex;
    TextureHeader *nextTex;
    u8 blend;

    if (frame >= sprite->numberOfFrames) {
        index = frame / sprite->numberOfFrames;
        frame -= index * sprite->numberOfFrames;
    } else if (frame < 0.0f) {
        frame = 0.0f;
    }
    frameNum = frame;
    gfx = *dlist;
    flags |= sprite->flags;
    flags &= ~D_800A4E68_A5A68;
    index = 0;
    if (flags & 0x40) {
        index = 1;
        blend = (frame - frameNum) * 255.0f;
    } else {
        blend = 255;
    }
    switch (flags & 0xC000) {
        case 0x4000:
            index |= 8;
            break;
        case 0x8000:
            index |= 0x10;
            break;
    }
    if (D_800A4E64_A5A64 == 0) {
        index |= 2;
    }
    table = D_800A4CE0_A58E0;
    if (flags & 0x200) {
        index |= 4;
        if (!D_800A4E74_A5A74) {
            gDPSetPrimColor(gfx++, 0, 0, sprite->primR, sprite->primG, sprite->primB, alpha);
            gDPSetEnvColor(gfx++, sprite->envR, sprite->envG, sprite->envB, blend);
        } else {
            gDPSetPrimColor(gfx++, 0, 0, D_800FED48_B9588, D_800FED49_B9589, D_800FED4A_B958A, alpha);
            gDPSetEnvColor(gfx++, D_800FED4B_B958B, D_800FED4C_B958C, D_800FED4D_B958D, blend);
        }
    } else if (flags & 0x40) {
        gDPSetEnvColor(gfx++, 255, 255, 255, blend);
    }
    mode = table;
    mode += index;
    drawFlags = mode->flagBase | (flags & mode->flagMask);
    key = (index << 8) | drawFlags;
    if (key != D_800FED3C_B957C || table != D_800FED30_B9570) {
        D_800FED3C_B957C = key;
        group = drawFlags >> 3;
        D_800FED30_B9570 = table;
        gDPPipeSync(gfx++);
        if (drawFlags & 2) {
            if (!D_800FED40_B9580) {
                gSPSetGeometryMode(gfx++, G_ZBUFFER);
            }
            D_800FED40_B9580 = TRUE;
        } else {
            if (D_800FED40_B9580) {
                gSPClearGeometryMode(gfx++, G_ZBUFFER);
            }
            D_800FED40_B9580 = FALSE;
        }
        if (drawFlags & 8) {
            if (!D_800FED44_B9584) {
                gSPSetGeometryMode(gfx++, G_FOG);
            }
            D_800FED44_B9584 = TRUE;
        } else {
            if (D_800FED44_B9584) {
                gSPClearGeometryMode(gfx++, G_FOG);
            }
            D_800FED44_B9584 = FALSE;
        }
        gfx->words.w0 = mode->groupModes[group].words.w0;
        gfx->words.w1 = mode->groupModes[group].words.w1;
        gfx++;
        gfx->words.w0 = mode->flagModes[drawFlags].words.w0;
        gfx->words.w1 = mode->flagModes[drawFlags].words.w1;
        gfx++;
    }
    D_800FED34_B9574 = NULL;
    D_800FED38_B9578 = NULL;
    tex = sprite->textures[0];
    if (tex->cpuTextureId) {
        fxCpuTextureRequired(tex->cpuTextureId, tex);
    }
    if (sprite->flags & 0x40) {
        cmds = sprite->displayLists[0];
        numTextures = sprite->numberOfTextures / sprite->numberOfFrames;
        firstTexture = numTextures * frameNum;
        frameNum++;
        if (frameNum >= sprite->numberOfFrames) {
            if (sprite->loop) {
                frameNum = 0;
            } else {
                frameNum--;
            }
        }
        for (i = 0; i < numTextures; i++) {
            tex = sprite->textures[firstTexture + i];
            nextTex = sprite->textures[numTextures * frameNum + i];
            gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(tex->cmd), 7);
            gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(nextTex->cmd + 7), 7);
            for (j = 0; j < sprite->numberOfCommands[i]; j++) {
                gfx->words.w0 = cmds->words.w0;
                gfx->words.w1 = cmds->words.w1;
                gfx++;
                cmds++;
            }
        }
        gDPPipeSync(gfx++);
    } else {
        gSPDisplayList(gfx++, sprite->displayLists[frameNum]);
    }
    if (flags & 0x200) {
        gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    }
    *dlist = gfx;
}

TextureSprite *texLoadSprite(s32 id, s32 arg1) {
    s32 i;
    s32 assetOffset;
    s32 slot;
    s32 triOffset;
    s32 dlOffset;
    s32 vtxOffset;
    s32 texOffset;
    s32 cmdOffset;
    s32 count;
    s32 numTextures;
    TextureSprite *sprite;
    SpriteAsset *asset;
    s8 failed;
    s8 newSlot;

    D_800FED1C_B955C = arg1;
    if (id < 0 || id >= D_800FED14_B9554) {
        return NULL;
    }
    for (i = 0; i < D_800FED18_B9558; i++) {
        if (id == D_800FED0C_B954C[ASSETCACHE_ID(i)]) {
            sprite = (TextureSprite *) D_800FED0C_B954C[ASSETCACHE_PTR(i)];
            sprite->numberOfInstances++;
            return sprite;
        }
    }
    newSlot = FALSE;
    slot = -1;
    for (i = 0; i < D_800FED18_B9558; i++) {
        if (D_800FED0C_B954C[ASSETCACHE_ID(i)] == -1) {
            slot = i;
        }
    }
    if (slot == -1) {
        newSlot = TRUE;
        slot = D_800FED18_B9558;
        D_800FED18_B9558++;
    }
    assetOffset = D_800FED08_B9548[id];
    asset = D_800FED10_B9550;
    piRomLoadSection(0x15, asset, assetOffset, D_800FED08_B9548[id + 1] - assetOffset);
    numTextures = asset->frameTextures[asset->numberOfFrames];
    i = numTextures;
    if (i < asset->numberOfFrames) {
        i = asset->numberOfFrames;
    }
    triOffset = (s32) mmAlign16((u8 *) (asset->numberOfFrames * sizeof(Gfx *) + 0x18));
    dlOffset = triOffset + i * 2 * sizeof(Triangle);
    texOffset = dlOffset + i * 4 * sizeof(Gfx) + asset->numberOfFrames * sizeof(Gfx);
    vtxOffset = texOffset + i * sizeof(TextureHeader *);
    cmdOffset = vtxOffset + i * 4 * sizeof(Vertex);
    sprite = (TextureSprite *) mmAlloc2((s32) mmAlign16((u8 *) (cmdOffset + i * 2)), COLOUR_TAG_MAGENTA);
    if (sprite == NULL) {
        if (newSlot) {
            D_800FED18_B9558--;
        }
        return NULL;
    }
    D_800FED28_B9568 = (Triangle *) ((u8 *) sprite + triOffset);
    D_800FED24_B9564 = (Gfx *) ((u8 *) sprite + dlOffset);
    D_800FED20_B9560 = (Vertex *) ((u8 *) sprite + vtxOffset);
    sprite->textures = (TextureHeader **) ((u8 *) sprite + texOffset);
    sprite->numberOfCommands = (u8 *) sprite + cmdOffset;
    failed = FALSE;
    for (i = 0; i < numTextures; i++) {
        D_800A4E60_A5A60 = COLOUR_TAG_LIME;
        sprite->textures[i] = texLoadTexture(asset->baseTextureId + i);
        if (sprite->textures[i] == NULL) {
            failed = TRUE;
        }
        D_800A4E60_A5A60 = COLOUR_TAG_MAGENTA;
        D_800FED04_B9544 = 1;
    }
    D_800FED04_B9544 = 0;
    if (failed) {
        for (i = 0; i < numTextures; i++) {
            if (sprite->textures[i] != NULL) {
                texFreeTexture(sprite->textures[i]);
            }
        }
        if (newSlot) {
            D_800FED18_B9558--;
        }
        mmFree(sprite);
        return NULL;
    }
    sprite->numberOfTextures = numTextures;
    sprite->primR = asset->primR;
    sprite->primG = asset->primG;
    sprite->primB = asset->primB;
    sprite->envR = asset->envR;
    sprite->envG = asset->envG;
    sprite->envB = asset->envB;
    sprite->numberOfFrames = asset->numberOfFrames;
    for (i = 0; i < asset->numberOfFrames; i++) {
        sprite->displayLists[i] = D_800FED24_B9564;
        texBuildSpriteFrame(asset, sprite, i);
        if (sprite->flags & 0x40) {
            i = asset->numberOfFrames;
        }
    }
    if (asset->flags & 0x200) {
        sprite->flags |= 0x200;
    }
    if (D_800FED18_B9558 >= MAX_SPRITES) {
        return NULL;
    }
    D_800FED0C_B954C[ASSETCACHE_ID(slot)] = id;
    D_800FED0C_B954C[ASSETCACHE_PTR(slot)] = (s32) sprite;
    sprite->numberOfInstances = 1;
    return sprite;
}

void texFreeSprite(TextureSprite *sprite) {
    s32 i;
    s32 j;

    if (sprite != NULL) {
        sprite->numberOfInstances--;
        if (sprite->numberOfInstances <= 0) {
            for (i = 0; i < D_800FED18_B9558; i++) {
                if ((s32) sprite == D_800FED0C_B954C[ASSETCACHE_PTR(i)]) {
                    for (j = 0; j < sprite->numberOfTextures; j++) {
                        texFreeTexture(sprite->textures[j]);
                    }
                    mmFree(sprite);
                    D_800FED0C_B954C[ASSETCACHE_ID(i)] = -1;
                    D_800FED0C_B954C[ASSETCACHE_PTR(i)] = -1;
                    break;
                }
            }
        }
    }
}

// Builds the vertices, triangles and display list for one frame of a sprite.
void texBuildSpriteFrame(SpriteAsset *asset, TextureSprite *sprite, s32 frame) {
    s32 texIndex;
    s32 vtxIndex;
    s32 anchorX;
    s32 anchorY;
    s32 lastTex;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    s32 width;
    s32 height;
    s32 batchIndex;
    s32 cmdIndex;
    s32 numVerts;
    Gfx *gfx;
    Gfx *startGfx;
    Vertex *vtx;
    Vertex *firstVtx;
    Triangle *tris;
    TextureHeader *tex;

    anchorX = asset->anchorX;
    anchorY = asset->anchorY;
    gfx = D_800FED24_B9564;
    vtx = D_800FED20_B9560;
    tris = D_800FED28_B9568;
    texIndex = asset->frameTextures[frame];
    lastTex = asset->frameTextures[frame + 1];
    if (frame == 0 || texIndex < lastTex) {
        tex = sprite->textures[texIndex];
        sprite->loop = tex->unk18;
        sprite->flags = (tex->flags & ~0x3F80) & ~4;
    }
    vtxIndex = 0;
    batchIndex = 0;
    startGfx = gfx;
    cmdIndex = 0;
    while (texIndex < lastTex) {
        tex = sprite->textures[texIndex];
        width = tex->width;
        height = tex->height;
        left = tex->posX - anchorX;
        top = anchorY - tex->posY;
        firstVtx = vtx;
        vtx->x = left;
        vtx->y = top - 1;
        vtx->z = 0;
        vtx->r = 255;
        vtx->g = 255;
        vtx->b = 255;
        vtx->a = 255;
        vtx++;
        vtx->x = left + width - 1;
        vtx->y = top - 1;
        vtx->z = 0;
        vtx->r = 255;
        vtx->g = 255;
        vtx->b = 255;
        vtx->a = 255;
        vtx++;
        vtx->x = left + width - 1;
        vtx->y = top - height;
        vtx->z = 0;
        vtx->r = 255;
        vtx->g = 255;
        vtx->b = 255;
        vtx->a = 255;
        vtx++;
        vtx->x = left;
        vtx->y = top - height;
        vtx->z = 0;
        vtx->r = 255;
        vtx->g = 255;
        vtx->b = 255;
        vtx->a = 255;
        vtx++;
        if (sprite->flags & 0x40) {
            if (startGfx != gfx) {
                sprite->numberOfCommands[cmdIndex++] = gfx - startGfx;
                startGfx = gfx;
            }
        } else {
            gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(tex->cmd), tex->numberOfCommands);
        }
        if (batchIndex == 0) {
            numVerts = lastTex - texIndex;
            if (numVerts > MAX_TEXTURES_PER_BATCH) {
                numVerts = MAX_TEXTURES_PER_BATCH;
            }
            gSPVertexSprite(gfx++, OS_K0_TO_PHYSICAL(firstVtx), numVerts * 4, 1);
        }
        gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(tris), 2, 1);
        tris->flags = 0x40;
        tris->vi0 = vtxIndex + 3;
        tris->vi1 = vtxIndex + 2;
        tris->vi2 = vtxIndex + 1;
        tris->uv0.u = (width - 1) << 5;
        tris->uv0.v = (height - 1) << 5;
        tris->uv1.u = (width - 1) << 5;
        tris->uv1.v = 0;
        tris->uv2.u = 1;
        tris->uv2.v = 0;
        tris++;
        tris->flags = 0x40;
        tris->vi0 = vtxIndex + 4;
        tris->vi1 = vtxIndex + 3;
        tris->vi2 = vtxIndex + 1;
        tris->uv0.u = 1;
        tris->uv0.v = (height - 1) << 5;
        tris->uv1.u = (width - 1) << 5;
        tris->uv1.v = (height - 1) << 5;
        tris->uv2.u = 1;
        tris->uv2.v = 0;
        tris++;
        vtxIndex += 4;
        batchIndex++;
        texIndex++;
        if (batchIndex >= MAX_TEXTURES_PER_BATCH) {
            batchIndex = 0;
            vtxIndex = 0;
        }
    }
    if (sprite->flags & 0x40) {
        sprite->numberOfCommands[cmdIndex++] = gfx - startGfx;
        sprite->numberOfCommands[cmdIndex] = 0;
    }
    gDPPipeSync(gfx++);
    gSPEndDisplayList(gfx++);
    D_800FED24_B9564 = gfx;
    D_800FED20_B9560 = vtx;
    D_800FED28_B9568 = tris;
}

// build_tex_display_list in DKR
void texBuildDisplayList(TextureHeader *tex, Gfx *_dlist) {
    Gfx *dlist = _dlist;
    tex->cmd = dlist;
    texWriteLoadCommands(&dlist, tex, 0, 0);
    // tex->flags & 0x40 - U clamp flag. Wrap
    if ((tex->unk1B & 0xFF) < 2 && tex->flags & 0x40) {
        if (!(tex->format & 0xF)) {
            texWriteLoadCommands(&dlist, tex, 1, (0x1000 - tex->textureSize) >> 3);
        } else {
            texWriteLoadCommands(&dlist, tex, 1, 0x100);
        }
    }
    tex->numberOfCommands = dlist - tex->cmd;
}

// Shrunk build_tex_list
void texWriteLoadCommands(Gfx **dlist, TextureHeader *tex, s32 rtile, s32 tmem) {
    s32 texWidth;
    s32 texHeight;
    s32 tileImgSiz;
    s32 imgSiz;
    s32 imgSizIncr;
    s32 imgSizShift;
    s32 imgSizTileBytes;
    s32 imgFmt;
    s32 texFormat;
    s32 texFlags;
    s32 line;
    s32 numTexels;
    s32 i;
    Gfx *gfx;

    gfx = *dlist;
    texFormat = tex->format & 0xF;
    texFlags = (tex->format >> 4) & 0xF;
    texHeight = tex->height & 0xFF;
    texWidth = tex->width & 0xFF;
    switch (texFormat) {
        case 0:
            tileImgSiz = G_IM_SIZ_32b;
            imgSiz = G_IM_SIZ_32b;
            imgSizIncr = G_IM_SIZ_32b_INCR;
            imgSizShift = G_IM_SIZ_32b_SHIFT;
            imgSizTileBytes = G_IM_SIZ_32b_TILE_BYTES;
            break;
        case 1:
        case 4:
            tileImgSiz = G_IM_SIZ_16b;
            imgSiz = G_IM_SIZ_16b;
            imgSizIncr = G_IM_SIZ_16b_INCR;
            imgSizShift = G_IM_SIZ_16b_SHIFT;
            imgSizTileBytes = G_IM_SIZ_16b_TILE_BYTES;
            break;
        case 2:
        case 5:
            tileImgSiz = G_IM_SIZ_8b;
            imgSiz = G_IM_SIZ_16b;
            imgSizIncr = G_IM_SIZ_8b_INCR;
            imgSizShift = G_IM_SIZ_8b_SHIFT;
            imgSizTileBytes = G_IM_SIZ_8b_TILE_BYTES;
            break;
        default:
            tileImgSiz = G_IM_SIZ_4b;
            imgSiz = G_IM_SIZ_16b;
            imgSizIncr = G_IM_SIZ_4b_INCR;
            imgSizShift = G_IM_SIZ_4b_SHIFT;
            imgSizTileBytes = G_IM_SIZ_4b_TILE_BYTES;
            break;
    }
    switch (texFormat) {
        case 0:
        case 1:
            imgFmt = G_IM_FMT_RGBA;
            if (texFlags == 0 || texFlags == 2) {
                tex->flags |= 4;
            }
            break;
        case 4:
        case 5:
        case 6:
            imgFmt = G_IM_FMT_IA;
            tex->flags |= 4;
            break;
        default:
            imgFmt = G_IM_FMT_I;
            break;
    }
    if (tileImgSiz == G_IM_SIZ_4b) {
        line = texWidth >> 1;
    } else {
        line = texWidth * imgSizTileBytes;
    }
    if (tex->unk1B >= 2) {
        for (i = 0, numTexels = 0; i < tex->unk1B; i++) {
            numTexels += (texWidth >> i) * (texHeight >> i);
        }
        gDPSetTextureImage(gfx++, imgFmt, imgSiz, 1, OS_K0_TO_PHYSICAL(tex + 1));
        gDPSetTile(gfx++, imgFmt, imgSiz, 0, tmem, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0);
        gDPLoadSync(gfx++);
        gDPLoadBlock(gfx++, G_TX_LOADTILE, 0, 0, ((numTexels + imgSizIncr) >> imgSizShift) - 1, 0);
        gDPPipeSync(gfx++);
        for (i = 0; i < tex->unk1B; i++) {
            gDPSetTile(gfx++, imgFmt, tileImgSiz, (line + 7) >> 3, tmem, rtile, 0, tex->unk1E, tex->unk1F - i, i, tex->unk1C,
                       tex->isCompressed - i, i);
            gDPSetTileSize(gfx++, rtile, 0, 0, (texWidth - 1) << G_TEXTURE_IMAGE_FRAC,
                           (texHeight - 1) << G_TEXTURE_IMAGE_FRAC);
            tmem += ((line + 7) >> 3) * texHeight;
            rtile++;
            texWidth >>= 1;
            texHeight >>= 1;
            line >>= 1;
        }
        gSPTexture(gfx++, 0, 0, tex->unk1B - 1, 0, 1);
        gSPEndDisplayList(gfx++);
    } else {
        gDPSetTextureImage(gfx++, imgFmt, imgSiz, 1, OS_K0_TO_PHYSICAL(tex + 1));
        gDPSetTile(gfx++, imgFmt, imgSiz, 0, tmem, G_TX_LOADTILE, 0, tex->unk1E, tex->unk1F, 0, tex->unk1C,
                   tex->isCompressed, 0);
        gDPLoadSync(gfx++);
        gDPLoadBlock(gfx++, G_TX_LOADTILE, 0, 0, ((texWidth * texHeight + imgSizIncr) >> imgSizShift) - 1, 0);
        gDPPipeSync(gfx++);
        gDPSetTile(gfx++, imgFmt, tileImgSiz, (line + 7) >> 3, tmem, rtile, 0, tex->unk1E, tex->unk1F, 0, tex->unk1C,
                   tex->isCompressed, 0);
        gDPSetTileSize(gfx++, rtile, 0, 0, (texWidth - 1) << G_TEXTURE_IMAGE_FRAC,
                       (texHeight - 1) << G_TEXTURE_IMAGE_FRAC);
    }
    *dlist = gfx;
}

s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate) {
    s32 reverse;
    s32 pingPong;
    s32 loop;
    s32 finished;
    f32 value;
    f32 min;
    f32 max;

    if (!(*flags & 1)) {
        return FALSE;
    }
    reverse = *flags & 2;
    loop = *flags & 8;
    pingPong = *flags & 4;
    finished = FALSE;
    value = *animValue;
    if (!(sprite->textures[0]->flags & 0x40)) {
        if (pingPong) {
            max = sprite->numberOfFrames - 0.5f;
            if (loop) {
                min = 0.5f;
            } else {
                min = 0.0f;
            }
        } else {
            min = 0.0f;
            max = sprite->numberOfFrames - 0.01f;
        }
    } else {
        min = 0.0f;
        if (pingPong || !loop || !sprite->textures[0]->unk18) {
            max = sprite->numberOfFrames - 1.0f;
        } else {
            max = sprite->numberOfFrames;
        }
    }
    if (reverse) {
#ifdef VERSION_pal
        value -= (animFlags * updateRate) / 50.0f;
#else
        value -= (animFlags * updateRate) / 60.0f;
#endif
        if (value < min) {
            if (pingPong) {
                if (loop) {
                    value = min - value + min;
                    *flags &= ~2;
                } else {
                    value = min;
                }
            } else if (loop) {
                value += max;
            } else {
                value = min;
            }
            finished = TRUE;
        }
    } else {
#ifdef VERSION_pal
        value += (animFlags * updateRate) / 50.0f;
#else
        value += (animFlags * updateRate) / 60.0f;
#endif
        if (value > max) {
            finished = TRUE;
            if (pingPong) {
                value = max - (value - max);
                *flags |= 2;
            } else if (loop) {
                value -= max;
            } else {
                value = max;
            }
        }
    }
    *animValue = value;
    return finished;
}

s32 texAnimateTexSprite(TextureHeader *tex, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate) {
    TextureSprite sprite;
    TextureHeader *texture;

    texture = tex;
    sprite.textures = &texture;
    sprite.numberOfFrames = tex->numOfTextures >> 8;
    return texAnimateSprite(&sprite, flags, animFlags, animValue, updateRate);
}

void texAnimateTexture(TextureHeader *texture, u32 *triangleBatchInfoFlags, s32 *arg2, s32 updateRate) {
    s32 breakVar;
    UNUSED s32 pad;
    u8 blink;
    s32 arg2Temp = *arg2;
    s32 flags = *triangleBatchInfoFlags;

    if (flags & BATCH_FLAGS_BIT17) {
        blink = blinkMode;
        if (!(flags & BATCH_FLAGS_BIT18)) {
            if (blink == 0) {
                if (mathRnd(0, 1000) > 985) {
                    flags &= ~BATCH_FLAGS_BIT19;
                    flags |= BATCH_FLAGS_BIT18;
                }
            } else if (blink != 2) {
                flags &= ~BATCH_FLAGS_BIT19;
                flags |= BATCH_FLAGS_BIT18;
            }
        } else if (!(flags & BATCH_FLAGS_BIT19)) {
            arg2Temp += texture->frameAdvanceDelay * updateRate;
            if (arg2Temp >= texture->numOfTextures) {
                if (blink == 3) {
                    arg2Temp = texture->numOfTextures - 1;
                } else {
                    arg2Temp = ((texture->numOfTextures * 2) - arg2Temp) - 1;
                    if (arg2Temp < 0) {
                        arg2Temp = 0;
                        flags &= ~(BATCH_FLAGS_BIT19 | BATCH_FLAGS_BIT18);
                    } else {
                        flags |= BATCH_FLAGS_BIT19;
                    }
                }
            }
        } else {
            arg2Temp -= texture->frameAdvanceDelay * updateRate;
            if (arg2Temp < 0) {
                arg2Temp = 0;
                flags &= ~(BATCH_FLAGS_BIT19 | BATCH_FLAGS_BIT18);
            }
        }
        blinkMode = 0;
    } else if (flags & BATCH_FLAGS_BIT18) {
        if (!(flags & BATCH_FLAGS_BIT19)) {
            arg2Temp += texture->frameAdvanceDelay * updateRate;
        } else {
            arg2Temp -= texture->frameAdvanceDelay * updateRate;
        }
        do {
            breakVar = FALSE;
            if (arg2Temp < 0) {
                arg2Temp = -arg2Temp;
                flags &= ~BATCH_FLAGS_BIT19;
                breakVar = TRUE;
            }
            if (arg2Temp >= texture->numOfTextures) {
                arg2Temp = ((texture->numOfTextures * 2) - arg2Temp) - 1;
                flags |= BATCH_FLAGS_BIT19;
                breakVar = TRUE;
            }
        } while (breakVar);
    } else if (!(flags & BATCH_FLAGS_BIT19)) {
        arg2Temp += texture->frameAdvanceDelay * updateRate;
        while (arg2Temp >= texture->numOfTextures) {
            arg2Temp -= texture->numOfTextures;
        }
    } else {
        arg2Temp -= texture->frameAdvanceDelay * updateRate;
        while (arg2Temp < 0) {
            arg2Temp += texture->numOfTextures;
        }
    }
    *arg2 = arg2Temp;
    *triangleBatchInfoFlags = flags;
}

void initColourCycle(unkResetColourCycle *arg0, s32 arg1) {
    arg0->unkC = (unkResetColourCycle *) objGetTable(arg1);
    resetColourCycle(arg0);
}

void resetColourCycle(unkResetColourCycle *arg0) {
    unkResetColourCycle *temp_v0;

    temp_v0 = arg0->unkC;
    arg0->unk0 = 0;
    arg0->unk4 = 0;
    arg0->unk8 = temp_v0->unk8;
    arg0->unk9 = temp_v0->unk9;
    arg0->unkA = temp_v0->unkA;
    arg0->unkB = temp_v0->unkB;
}

void updateColourCycle(unkResetColourCycle *cycle, s32 updateRate) {
    u32 red;
    u32 green;
    u32 blue;
    u32 alpha;
    u32 nextRed;
    u32 nextGreen;
    u32 nextBlue;
    u32 nextAlpha;
    s32 frame;
    s32 nextFrame;
    s32 fraction;
    ColourCycleTable *table;

    table = (ColourCycleTable *) cycle->unkC;
    if (table->numberFrames >= 2) {
        cycle->unk4 += updateRate;
        while (cycle->unk4 >= table->totalTime) {
            cycle->unk4 -= table->totalTime;
        }
        while (cycle->unk4 >= table->frames[cycle->unk0].time) {
            cycle->unk4 -= table->frames[cycle->unk0].time;
            cycle->unk0++;
            if (cycle->unk0 >= table->numberFrames) {
                cycle->unk0 = 0;
            }
        }
        frame = cycle->unk0;
        nextFrame = frame + 1;
        if (nextFrame >= table->numberFrames) {
            nextFrame = 0;
        }
        fraction = (cycle->unk4 << 16) / table->frames[frame].time;
        red = table->frames[frame].red;
        green = table->frames[frame].green;
        blue = table->frames[frame].blue;
        alpha = table->frames[frame].alpha;
        nextRed = table->frames[nextFrame].red;
        nextGreen = table->frames[nextFrame].green;
        nextBlue = table->frames[nextFrame].blue;
        nextAlpha = table->frames[nextFrame].alpha;
        cycle->unk8 = (((nextRed - red) * fraction) >> 16) + red;
        cycle->unk9 = (((nextGreen - green) * fraction) >> 16) + green;
        cycle->unkA = (((nextBlue - blue) * fraction) >> 16) + blue;
        cycle->unkB = (((nextAlpha - alpha) * fraction) >> 16) + alpha;
    }
}

void resetMixCycle(PulsatingLightData *data) {
    s32 i;
    data->currentFrame = 0;
    data->time = 0;
    data->totalTime = 0;
    data->outColorValue = data->frames[0].value;
    for (i = 0; i < data->numberFrames; i++) {
        data->totalTime += data->frames[i].time;
    }
}

void updateMixCycle(PulsatingLightData *data, s32 timeDelta) {
    s32 thisFrameIndex, nextFrameIndex;

    if (data->numberFrames > 1) {
        data->time += timeDelta;
        while (data->time >= data->totalTime) {
            data->time -= data->totalTime;
        }
        while (data->time >= data->frames[data->currentFrame].time) {
            data->time -= data->frames[data->currentFrame].time;
            data->currentFrame++;
            if (data->currentFrame >= data->numberFrames) {
                data->currentFrame = 0;
            }
        }
        thisFrameIndex = data->currentFrame;
        nextFrameIndex = thisFrameIndex + 1;
        if (nextFrameIndex >= data->numberFrames) {
            nextFrameIndex = 0;
        }

        data->outColorValue = data->frames[thisFrameIndex].value +
                              ((data->frames[nextFrameIndex].value * data->time) / data->frames[thisFrameIndex].time);
    }
}
