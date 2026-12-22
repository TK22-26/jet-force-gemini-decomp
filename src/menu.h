#ifndef _MENU_H_
#define _MENU_H_

#include <PR/ultratypes.h>
#include "structs.h"

// These vars might need to be declared in a global file just for global vars.
// They're used in multiple files, there might be a globals.c file.

/* Global settings and unlocks, saved to one flash page as a FlashSector. Size: 0x80 bytes */
typedef struct GlobalFlags {
    /* 0x00 */ u8 pad0[0x64];
    /* 0x64 */ u32 unk64; // Unlock bits set by mainSetGameFlag
    /* 0x68 */ u16 unk68;
    /* 0x6A */ u8 unk6A;
    /* 0x6B */ u8 unk6B;
    /* 0x6C */ u32 bit31 : 1;
               u32 widescreen : 1;
               u32 screenModeHi : 1;
               u32 twoPlayerSplit : 1;
               u32 rest : 12;
    /* 0x6E */ u8 language;
    /* 0x6F */ s8 widescreenVOffset;
    /* 0x70 */ u16 SFXVolume;
    /* 0x72 */ u16 musicVolume;
    /* 0x74 */ u8 speakerSetting;
    /* 0x75 */ u8 selectedControlModes[4];
    /* 0x79 */ u8 unk79; // Bits set by mainSetGameFlag, tested by mainTitlePageInit
    /* 0x7A */ u8 bugHeadCheats[4];
    /* 0x7E */ u16 checksum;
} GlobalFlags;

/* Queue of on screen messages for one player. Size: 0x50 bytes */
typedef struct MsgQueue {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 lockedMsg;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 writeIndex;
    /* 0x06 */ u8 readIndex;
    /* 0x07 */ u8 locked;
    /* 0x08 */ s16 msgs[5];
    /* 0x12 */ u8 pad12[0x50 - 0x12];
} MsgQueue;

/* Size: 0x0C bytes */
typedef struct FrontRectangle {
    /* 0x00 */ s16 x1;
    /* 0x02 */ s16 y1;
    /* 0x04 */ s16 x2;
    /* 0x06 */ s16 y2;
    /* 0x08 */ u32 colour;
} FrontRectangle;

void frontDrawRectangles(Gfx **gfx, s32 count, FrontRectangle *rect, s32 mode);

extern GlobalFlags globalflags;
extern MultiPlayer multiPlayer[4]; // Size: 0xA0 - Total Size: 0x280
extern MultiCharacter multiCharacter[4]; // Size: 0x76 - Total Size: 0x1D8
extern u8 multiCharacterType[4];
extern u8 multiGameLife[4];
extern u8 multiPlayerGame; // Bool? Like isMultiPlayerGame?
extern u8 numberOfPlayers;
extern u8 racingInGame; // Bool? Like isRacingInGame?
extern s16 D_800A3240_A3E40;
extern u8 D_800A5938_A6538[4];
extern s8 playStatus[4];
extern s8 playChoice[4];
extern u16 gameoverFade[4];
extern MultiPlayer *orderedPlayers[4];
extern MsgQueue msgQueues[4]; // Size: 0x50 - Total Size: 0x140
extern u8 hideinstruments;
extern s8 charselquitmode;
extern u8 D_800A51A0_A5DA0;
extern u8 D_800A51A4_A5DA4;
extern u8 D_800A51A8_A5DA8;
extern u8 frontEndMode;
extern u8 multiGameType;

void frontFreeMode(void);
s32 frontGetMode(void);
s32 frontGameSelected(void);
s32 frontGetWorldLevel(void);
s8 frontGetWideAdjust(void);
s32 frontGetLanguage(void);
void frontStoreScreenMode(void);
u8 frontRecallScreenMode(void);
s8 frontGetWideAdjust(void);
void frontSetWideAdjust(s32 offset);
u8 frontGetStereoMode(void);
void frontSetStereoMode(s32 mode);
u16 frontGetSfxVolume(void);
void frontSetSfxVolume(s32 volume);
u16 frontGetBgmVolume(void);
void frontSetBgmVolume(s32 volume);
u8 frontGetTargetControl(s32 mode);
void frontSetTargetControl(s32 mode, s32 value);
void frontCharSelectSetQuitMode(s32 mode);
s32 frontGetScreenMode(void);
void setLanguage(s32 language);
void frontSetLanguage(s32 language);
void frontSetScreenMode(s32 mode);

#endif
