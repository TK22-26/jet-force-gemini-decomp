// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmAllocRegion rl_mmAllocRegion
#define mmAlloc rl_mmAlloc
#define piRomLoad rl_piRomLoad
#define piRomGetFileSize rl_piRomGetFileSize
#define runlinkFreeCode rl_runlinkFreeCode
#define Ftables rl_Ftables
#define Findex rl_Findex
#define Fmax rl_Fmax
#define ObjList rl_ObjList

#include "common.h"
#include "memory.h"
#include "objects.h"
#include "pi.h"
#include "runLink.h"

#define ASSET_OBJECT_TABLES 0x18
#define ASSET_OBJECT_TABLE_INDEX 0x19
#define ASSET_OBJECT_OFFSETS 0x2E
#define ASSET_OBJECT_INDEX 0x30

#define OBJECT_REGION_SIZE 0x19000
#define OBJECT_REGION_SLOTS 0x200
#define OBJECT_TEMP_BUFFER_SIZE 0x2000
#define OBJECT_LIST_COUNT 0x200
#define NO_ADD_OBJECT_LIST_COUNT 0x40

#define OVERLAY_INIT_EXPLOSIONS 0x21

extern MemoryPoolSlot *rl_objregion;
extern Object **rl_deletelist;
extern Object **rl_playerlist;
extern Object **rl_animplayerlist;
extern s16 *rl_objindex;
extern s32 rl_objindex_max;
extern s32 rl_objTempBufSize;
extern void *rl_objTempBuf;
extern s32 *rl_RomTab;
extern s32 rl_MaxTypes;
extern ObjectHeader **rl_objdeflist;
extern s16 *rl_objdefno;
extern Object **rl_NoAddObjList;
extern f32 rl_obj_olddt;

extern void rl_lightDefaultObjectLight(s32, s32, s16, s16, s32);
extern void rl_hitInit(void);
extern void rl_resetVars(void);
extern void rl_objInitExplosions(void);

void objUnscrambleTable(u8 *data, s32 size);

void objInitObjects(void) {
    s32 i;

    rl_lightDefaultObjectLight(0xAA, 0x55, 0, -0x2000, 0);
    rl_objregion = mmAllocRegion(OBJECT_REGION_SIZE, OBJECT_REGION_SLOTS);
    rl_deletelist = (Object **) mmAlloc(200 * sizeof(Object *), COLOUR_TAG_BLUE);
    rl_hitInit();
    rl_playerlist = (Object **) mmAlloc(4 * sizeof(Object *), COLOUR_TAG_BLUE);
    rl_animplayerlist = (Object **) mmAlloc(16 * sizeof(Object *), COLOUR_TAG_BLUE);
    rl_objindex = (s16 *) piRomLoad(ASSET_OBJECT_INDEX);
    rl_objindex_max = (piRomGetFileSize(ASSET_OBJECT_INDEX) >> 1) - 1;
    while (rl_objindex[rl_objindex_max] == 0) {
        rl_objindex_max--;
    }
    rl_objTempBufSize = OBJECT_TEMP_BUFFER_SIZE;
    rl_objTempBuf = mmAlloc(rl_objTempBufSize, COLOUR_TAG_BLUE);
    rl_RomTab = (s32 *) piRomLoad(ASSET_OBJECT_OFFSETS);
    rl_MaxTypes = 0;
    while (rl_RomTab[rl_MaxTypes] != -1) {
        rl_MaxTypes++;
    }
    rl_MaxTypes--;
    rl_objdeflist = (ObjectHeader **) mmAlloc(rl_MaxTypes * sizeof(ObjectHeader *), COLOUR_TAG_WHITE);
    rl_objdefno = (s16 *) mmAlloc(rl_MaxTypes * sizeof(s16), COLOUR_TAG_WHITE);
    for (i = 0; i < rl_MaxTypes; i++) {
        rl_objdefno[i] = 0;
    }
    Ftables = (s32 *) piRomLoad(ASSET_OBJECT_TABLES);
    Findex = (s32 *) piRomLoad(ASSET_OBJECT_TABLE_INDEX);
    Fmax = 0;
    while (Findex[Fmax] != -1) {
        Fmax++;
    }
    objUnscrambleTable((u8 *) &Ftables[Findex[5]], (Findex[6] - Findex[5]) * sizeof(s32));
    ObjList = (Object **) mmAlloc(OBJECT_LIST_COUNT * sizeof(Object *), COLOUR_TAG_BLUE);
    rl_NoAddObjList = (Object **) mmAlloc(NO_ADD_OBJECT_LIST_COUNT * sizeof(Object *), COLOUR_TAG_BLUE);
    rl_obj_olddt = 2.0f;
    rl_resetVars();
    rl_objInitExplosions();
    runlinkFreeCode(OVERLAY_INIT_EXPLOSIONS);
}

// Unscrambles a table in place. Each group of four bytes is transposed in 2-bit
// units, then every pair of adjacent bits is swapped.
void objUnscrambleTable(u8 *data, s32 size) {
    s32 i;
    s32 j;
    u8 *ptr;
    u8 temp[4];

    ptr = data;
    for (i = 0; i < size >> 2; i++) {
        temp[0] = (ptr[0] & 0xC0) | ((ptr[1] & 0xC0) >> 2) | ((ptr[2] & 0xC0) >> 4) | ((ptr[3] & 0xC0) >> 6);
        temp[1] = ((ptr[0] & 0x30) << 2) | (ptr[1] & 0x30) | ((ptr[2] & 0x30) >> 2) | ((ptr[3] & 0x30) >> 4);
        temp[2] = ((ptr[0] & 0x0C) << 4) | ((ptr[1] & 0x0C) << 2) | (ptr[2] & 0x0C) | ((ptr[3] & 0x0C) >> 2);
        temp[3] = ((ptr[0] & 0x03) << 6) | ((ptr[1] & 0x03) << 4) | ((ptr[2] & 0x03) << 2) | (ptr[3] & 0x03);
        for (j = 0; j < 4; j++) {
            *ptr++ = ((temp[j] & 0xAA) >> 1) | ((temp[j] & 0x55) << 1);
        }
    }
}
