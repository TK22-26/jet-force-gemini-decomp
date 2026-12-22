// RunLink resolves these imports on load. Keep the original header prototypes.
#define piRomLoad rl_piRomLoad
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree

#include "common.h"
#include "memory.h"
#include "pi.h"

#define ASSET_EXPLOSION_TABLE 0x3F
#define ASSET_EXPLOSION_DATA 0x40
#define COLOUR_TAG_EXPLOSION 0xC0C040FF

#define SHOCKWAVE_VERTICES 20

// Every level object entry starts with this header.
typedef struct ExplosionEntryHeader {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 flags;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
} ExplosionEntryHeader;

typedef struct ExplosionShockwaveEntry {
    /* 0x00 */ ExplosionEntryHeader common;
    /* 0x0A */ u8 pad0A[0x18];
} ExplosionShockwaveEntry; /* size = 0x22 */

typedef struct ExplosionSpawnEntry {
    /* 0x00 */ ExplosionEntryHeader common;
    /* 0x0A */ u8 pad0A[0x12];
} ExplosionSpawnEntry; /* size = 0x1C */

// Offsets from the start of the entry are replaced with pointers on load.
typedef struct ExplosionType {
    /* 0x00 */ ExplosionEntryHeader common;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ u8 *unkC;
    /* 0x10 */ u8 *unk10;
    /* 0x14 */ u8 *unk14;
    /* 0x18 */ ExplosionShockwaveEntry *unk18;
    /* 0x1C */ u8 *unk1C;
    /* 0x20 */ u8 *unk20;
    /* 0x24 */ u8 *unk24;
    /* 0x28 */ ExplosionSpawnEntry *unk28;
    /* 0x2C */ u8 pad2C[4];
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 unk31;
    /* 0x32 */ u8 unk32;
    /* 0x33 */ u8 pad33[0x25];
} ExplosionType; /* size = 0x58 */

extern s32 rl_explosionNoTypes;
extern u8 *rl_explosionTypeData;
extern ExplosionType **rl_explosionTypes;
extern Triangle rl_swpolygons[SHOCKWAVE_VERTICES];

void objInitExplosions(void) {
    s32 i;
    s32 j;
    s32 *offsets;
    ExplosionType *type;
    ExplosionShockwaveEntry *shockwave;
    ExplosionSpawnEntry *spawn;
    Triangle *tri;
    s16 u0;
    s16 u1;
    s16 temp;
    s32 vertex;

    offsets = (s32 *) piRomLoad(ASSET_EXPLOSION_TABLE);
    rl_explosionNoTypes = 0;
    while (offsets[rl_explosionNoTypes] != -1) {
        rl_explosionNoTypes++;
    }
    rl_explosionNoTypes--;
    rl_explosionTypeData = (u8 *) piRomLoad(ASSET_EXPLOSION_DATA);
    rl_explosionTypes = (ExplosionType **) mmAlloc(rl_explosionNoTypes * sizeof(ExplosionType *), COLOUR_TAG_EXPLOSION);
    for (i = 0; i < rl_explosionNoTypes; i++) {
        type = (ExplosionType *) (offsets[i] + rl_explosionTypeData);
        rl_explosionTypes[i] = type;
        type->unkC = (u8 *) type + (s32) type->unkC;
        type->unk10 = (u8 *) type + (s32) type->unk10;
        type->unk14 = (u8 *) type + (s32) type->unk14;
        type->unk18 = (ExplosionShockwaveEntry *) ((u8 *) type + (s32) type->unk18);
        type->unk1C = (u8 *) type + (s32) type->unk1C;
        type->unk20 = (u8 *) type + (s32) type->unk20;
        type->unk24 = (u8 *) type + (s32) type->unk24;
        type->unk28 = (ExplosionSpawnEntry *) ((u8 *) type + (s32) type->unk28);
        type->common.objectID = 0x4B;
        type->common.flags = 0;
        type->common.size = sizeof(ExplosionType);
        shockwave = type->unk18;
        for (j = 0; j < type->unk31; j++) {
            shockwave->common.objectID = 0x73;
            shockwave->common.size = sizeof(ExplosionShockwaveEntry);
            shockwave->common.flags = 0;
            shockwave++;
        }
        spawn = type->unk28;
        for (j = 0; j < type->unk32; j++) {
            spawn->common.objectID = 0x80;
            spawn->common.size = sizeof(ExplosionSpawnEntry);
            spawn->common.flags = 0;
            spawn++;
        }
    }
    mmFree(offsets);

    // Build the shockwave ring. The last pair joins back to the first vertices.
    tri = rl_swpolygons;
    u0 = 0;
    u1 = 0x800;
    for (vertex = 0; vertex != SHOCKWAVE_VERTICES - 2; vertex += 2) {
        tri->vi0 = vertex;
        tri->vi1 = vertex + 3;
        tri->vi2 = vertex + 1;
        tri->uv0.u = u0;
        tri->uv0.v = 0x400;
        tri->uv1.v = 0;
        tri->uv2.v = 0;
        tri->flags = BACKFACE_DRAW;
        tri++;
        tri->vi0 = vertex;
        tri->vi1 = vertex + 2;
        tri->vi2 = vertex + 3;
        tri->uv0.u = u0;
        tri->uv0.v = 0x400;
        tri->uv1.u = u1;
        tri->uv1.v = 0x400;
        tri->uv2.v = 0;
        tri->flags = BACKFACE_DRAW;
        tri++;
        temp = u0;
        u0 = u1;
        u1 = temp;
    }
    tri->vi0 = vertex;
    tri->vi1 = 1;
    tri->vi2 = vertex + 1;
    tri->uv0.u = 0;
    tri->uv0.v = 0x400;
    tri->uv1.v = 0;
    tri->uv2.v = 0;
    tri->flags = BACKFACE_DRAW;
    tri++;
    tri->vi0 = vertex;
    tri->vi1 = 0;
    tri->vi2 = 1;
    tri->uv0.u = 0;
    tri->uv0.v = 0x400;
    tri->uv1.u = 0x800;
    tri->uv1.v = 0x400;
    tri->uv2.v = 0;
    tri->flags = BACKFACE_DRAW;
}
