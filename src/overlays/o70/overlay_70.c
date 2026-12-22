// RunLink resolves these imports on load. Keep the original header prototypes.
#define viGetCurrentSize rl_viGetCurrentSize
#define clayPigeonAmmo rl_clayPigeonAmmo
#define clayPigeonGrenades rl_clayPigeonGrenades

#include "common.h"
#include "gameVi.h"
#include "objects.h"

typedef struct GenericPlayerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 padA[6];
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
} GenericPlayerEntry;

typedef struct GenericPlayerData {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s16 ammo;
    /* 0x0E */ s16 grenades;
    /* 0x10 */ f32 centreX;
    /* 0x14 */ f32 centreY;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
} GenericPlayerData;

extern s8 clayPigeonAmmo;
extern s8 clayPigeonGrenades;

void genericplayerInit(Object *obj, GenericPlayerEntry *entry) {
    u32 width;
    u32 height;
    GenericPlayerData *data;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    data = (GenericPlayerData *) obj->racer;
    data->unk0 = entry->unk10;
    data->unk1 = entry->unk11;
    data->unk2 = 0;
    data->unk4 = 0;
    data->unk6 = 0;
    data->unk8 = 0;
    data->ammo = clayPigeonAmmo;
    data->grenades = clayPigeonGrenades;
    data->centreX = width >> 1;
    data->centreY = height >> 1;
    data->unk18 = 0.0f;
    data->unk1C = 0.0f;
}
