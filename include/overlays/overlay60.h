#ifndef _OVERLAYS_OVERLAY60_H_
#define _OVERLAYS_OVERLAY60_H_

#include <PR/ultratypes.h>

/* The menu copies each parameter to a spawn record according to the object ID. */
typedef struct MultiPickup {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
} MultiPickup;

/* Size: 0x10 bytes */
typedef struct MultiObjectTable {
    /* 0x00 */ s32 level;
    /* 0x04 */ MultiPickup *lists[3];
} MultiObjectTable;

MultiObjectTable *getDeathMatchObjectTable(void);

#endif
