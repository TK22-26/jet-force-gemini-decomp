#ifndef _OVERLAYS_ANIMSEQ_H
#define _OVERLAYS_ANIMSEQ_H

#include <PR/ultratypes.h>
#include <PR/gbi.h>

#define ANIM_LOCKON_COUNT 8
#define ANIM_LOCKON_TRAIL_COUNT 3

/* Size: 0x08 bytes. A target box that closes in on the object following an animation path. */
typedef struct AnimLockOn {
    /* 0x00 */ s8 timer; // -1 when free. Counts up to 8, flashing the object.
    /* 0x01 */ s8 sizes[ANIM_LOCKON_TRAIL_COUNT]; // Current size, then the previous two.
    /* 0x04 */ u8 red;
    /* 0x05 */ u8 green;
    /* 0x06 */ u8 blue;
    /* 0x07 */ u8 pathId;
} AnimLockOn;

void animseqLockOnInit(s32 pathId, s32 red, s32 green, s32 blue, s32 enabled);
void animseqLockOnDelete(s32 pathId);
void animseqLockOnUpdate(s32 updateRate);
void animseqStartNoisyFade(s32 red, s32 green, s32 blue, s32 alpha, s32 time);
void animseqUpdateNoisyFade(s32 updateRate);
void animseqLockOnDraw(Gfx**);
void animseqPrintCaptions(Gfx**);
void animseqDrawNoisyFade(Gfx**);

#endif
