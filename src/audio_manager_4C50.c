#include "common.h"

#define OSC_STATE_COUNT 16
#define OSC_HIGH 0
#define OSC_LOW 1
#define OSC_FRAME_USEC 16000
#define TWO_PI 6.2831853f

enum OscType {
    TREMELO_SIN = 1,
    TREMELO_SQR,
    TREMELO_DSC_SAW,
    TREMELO_ASC_SAW,
    VIBRATO_SIN = 128,
    VIBRATO_SQR,
    VIBRATO_DSC_SAW,
    VIBRATO_ASC_SAW
};

typedef struct {
    u8 halfdepth;
    u8 baseVol;
} TremSinData;

typedef struct {
    u8 curVal;
    u8 hiVal;
    u8 loVal;
} TremSqrData;

typedef struct {
    u8 baseVol;
    u8 depth;
} TremSawData;

typedef struct {
    f32 depthcents;
} VibSinData;

typedef struct {
    f32 loRatio;
    f32 hiRatio;
} VibSqrData;

typedef struct {
    s32 hicents;
    s32 centsrange;
} VibDSawData;

typedef struct {
    s32 locents;
    s32 centsrange;
} VibASawData;

typedef struct OscData {
    /* 0x00 */ struct OscData *next;
    /* 0x04 */ u8 type;
    /* 0x05 */ u8 stateFlags;
    /* 0x06 */ u16 maxCount;
    /* 0x08 */ u16 curCount;
    /* 0x0C */ union {
        TremSinData tsin;
        TremSqrData tsqr;
        TremSawData tsaw;
        VibSinData vsin;
        VibSqrData vsqr;
        VibDSawData vdsaw;
        VibASawData vasaw;
    } data;
} OscData; // size = 0x14

extern OscData *D_800F2B10_B1750;                  // Head of the free oscillator state list.
extern OscData D_800F2B18_B1758[OSC_STATE_COUNT]; // Oscillator state pool.

f32 alCents2Ratio(s32 cents);
f32 __sinf(f32 x);
f32 _depth2Cents(u8 depth);

const char D_800AAB00[] = "am: Unknown OSCILLATOR type %d\n";
const char D_800AAB20[] = "am: Out of oscillator states\n";

void amVibratoInit(void) {
    s32 i;
    OscData *statePtr;

    D_800F2B10_B1750 = &D_800F2B18_B1758[0];
    statePtr = &D_800F2B18_B1758[0];
    for (i = 0; i < OSC_STATE_COUNT - 1; i++) {
        statePtr->next = &D_800F2B18_B1758[i + 1];
        statePtr = statePtr->next;
    }
    statePtr->next = NULL;
}

ALMicroTime amInitOsc(void **oscState, f32 *initVal, u8 oscType, u8 oscRate, u8 oscDepth, u8 oscDelay) {
    OscData *statePtr;
    ALMicroTime deltaTime = 0;
    s32 cents;

    if (D_800F2B10_B1750 != NULL) {
        statePtr = D_800F2B10_B1750;
        D_800F2B10_B1750 = statePtr->next;
        statePtr->type = oscType;
        *oscState = statePtr;
        deltaTime = oscDelay * 0x4000;
        switch (oscType) {
            case TREMELO_SIN:
                statePtr->curCount = 0;
                statePtr->maxCount = 259 - oscRate;
                statePtr->data.tsin.halfdepth = oscDepth >> 1;
                statePtr->data.tsin.baseVol = AL_VOL_FULL - statePtr->data.tsin.halfdepth;
                *initVal = statePtr->data.tsin.baseVol;
                break;
            case TREMELO_SQR:
                statePtr->maxCount = 256 - oscRate;
                statePtr->curCount = statePtr->maxCount;
                statePtr->stateFlags = OSC_HIGH;
                statePtr->data.tsqr.loVal = AL_VOL_FULL - oscDepth;
                statePtr->data.tsqr.hiVal = AL_VOL_FULL;
                statePtr->data.tsqr.curVal = AL_VOL_FULL;
                *initVal = AL_VOL_FULL;
                break;
            case TREMELO_DSC_SAW:
                statePtr->maxCount = 256 - oscRate;
                statePtr->curCount = 0;
                statePtr->data.tsaw.depth = oscDepth;
                statePtr->data.tsaw.baseVol = AL_VOL_FULL;
                *initVal = statePtr->data.tsaw.baseVol;
                break;
            case TREMELO_ASC_SAW:
                statePtr->maxCount = 256 - oscRate;
                statePtr->curCount = 0;
                statePtr->data.tsaw.depth = oscDepth;
                statePtr->data.tsaw.baseVol = AL_VOL_FULL - oscDepth;
                *initVal = statePtr->data.tsaw.baseVol;
                break;
            case VIBRATO_SIN:
                statePtr->data.vsin.depthcents = _depth2Cents(oscDepth);
                statePtr->curCount = 0;
                statePtr->maxCount = 259 - oscRate;
                *initVal = 1.0f;
                break;
            case VIBRATO_SQR:
                statePtr->maxCount = 256 - oscRate;
                statePtr->curCount = statePtr->maxCount;
                statePtr->stateFlags = OSC_HIGH;
                cents = _depth2Cents(oscDepth);
                statePtr->data.vsqr.loRatio = alCents2Ratio(-cents);
                statePtr->data.vsqr.hiRatio = alCents2Ratio(cents);
                *initVal = statePtr->data.vsqr.hiRatio;
                break;
            case VIBRATO_DSC_SAW:
                statePtr->maxCount = 256 - oscRate;
                statePtr->curCount = statePtr->maxCount;
                cents = _depth2Cents(oscDepth);
                statePtr->data.vdsaw.hicents = cents;
                statePtr->data.vdsaw.centsrange = 2 * cents;
                *initVal = alCents2Ratio(statePtr->data.vdsaw.hicents);
                break;
            case VIBRATO_ASC_SAW:
                statePtr->maxCount = 256 - oscRate;
                statePtr->curCount = statePtr->maxCount;
                cents = _depth2Cents(oscDepth);
                statePtr->data.vasaw.locents = -cents;
                statePtr->data.vasaw.centsrange = 2 * cents;
                *initVal = alCents2Ratio(statePtr->data.vasaw.locents);
                break;
        }
    }
    return deltaTime;
}

ALMicroTime amUpdateOsc(void *oscState, f32 *updateVal) {
    f32 tmpFlt;
    OscData *statePtr = oscState;
    ALMicroTime deltaTime = OSC_FRAME_USEC;

    switch (statePtr->type) {
        case TREMELO_SIN:
            statePtr->curCount++;
            if (statePtr->curCount >= statePtr->maxCount) {
                statePtr->curCount = 0;
            }
            tmpFlt = (f32) statePtr->curCount / (f32) statePtr->maxCount;
            tmpFlt = __sinf(tmpFlt * TWO_PI);
            tmpFlt = tmpFlt * (f32) statePtr->data.tsin.halfdepth;
            *updateVal = (f32) statePtr->data.tsin.baseVol + tmpFlt;
            break;
        case TREMELO_SQR:
            if (statePtr->stateFlags == OSC_HIGH) {
                *updateVal = (f32) statePtr->data.tsqr.loVal;
                statePtr->stateFlags = OSC_LOW;
            } else {
                *updateVal = (f32) statePtr->data.tsqr.hiVal;
                statePtr->stateFlags = OSC_HIGH;
            }
            deltaTime *= statePtr->maxCount;
            break;
        case TREMELO_DSC_SAW:
            statePtr->curCount++;
            if (statePtr->curCount > statePtr->maxCount) {
                statePtr->curCount = 0;
            }
            tmpFlt = (f32) statePtr->curCount / (f32) statePtr->maxCount;
            tmpFlt *= statePtr->data.tsaw.depth;
            *updateVal = (f32) statePtr->data.tsaw.baseVol - tmpFlt;
            break;
        case TREMELO_ASC_SAW:
            statePtr->curCount++;
            if (statePtr->curCount > statePtr->maxCount) {
                statePtr->curCount = 0;
            }
            tmpFlt = (f32) statePtr->curCount / (f32) statePtr->maxCount;
            tmpFlt *= statePtr->data.tsaw.depth;
            *updateVal = (f32) statePtr->data.tsaw.baseVol + tmpFlt;
            break;
        case VIBRATO_SIN:
            statePtr->curCount++;
            if (statePtr->curCount >= statePtr->maxCount) {
                statePtr->curCount = 0;
            }
            tmpFlt = (f32) statePtr->curCount / (f32) statePtr->maxCount;
            tmpFlt = __sinf(tmpFlt * TWO_PI) * statePtr->data.vsin.depthcents;
            *updateVal = alCents2Ratio((s32) tmpFlt);
            break;
        case VIBRATO_SQR:
            if (statePtr->stateFlags == OSC_HIGH) {
                statePtr->stateFlags = OSC_LOW;
                *updateVal = statePtr->data.vsqr.loRatio;
            } else {
                statePtr->stateFlags = OSC_HIGH;
                *updateVal = statePtr->data.vsqr.hiRatio;
            }
            deltaTime *= statePtr->maxCount;
            break;
        case VIBRATO_DSC_SAW:
            statePtr->curCount++;
            if (statePtr->curCount > statePtr->maxCount) {
                statePtr->curCount = 0;
            }
            tmpFlt = (f32) statePtr->curCount / (f32) statePtr->maxCount;
            tmpFlt *= statePtr->data.vdsaw.centsrange;
            tmpFlt = (f32) statePtr->data.vdsaw.hicents - tmpFlt;
            *updateVal = alCents2Ratio((s32) tmpFlt);
            break;
        case VIBRATO_ASC_SAW:
            statePtr->curCount++;
            if (statePtr->curCount > statePtr->maxCount) {
                statePtr->curCount = 0;
            }
            tmpFlt = (f32) statePtr->curCount / (f32) statePtr->maxCount;
            tmpFlt *= statePtr->data.vasaw.centsrange;
            tmpFlt += statePtr->data.vasaw.locents;
            *updateVal = alCents2Ratio((s32) tmpFlt);
            break;
    }
    return deltaTime;
}

void amStopOsc(void *oscState) {
    ((OscData *) oscState)->next = D_800F2B10_B1750;
    D_800F2B10_B1750 = oscState;
}

f32 _depth2Cents(u8 depth) {
    f32 x = 1.030992985f;
    f32 cents = 1.0f;

    while (depth) {
        if (depth & 1) {
            cents *= x;
        }
        x *= x;
        depth >>= 1;
    }
    return cents;
}
