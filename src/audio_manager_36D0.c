#include "audio.h"
#include "audio_manager_1050.h"
#include "camera.h"
#include "common.h"
#include "gsSnd.h"
#include "main.h"
#include "math/math.h"
#include "memory.h"
#include "runLink.h"

const char D_800AAAE0[] = "OUT OF AUDIO POINTS\n";

#define SOUND_MASK_HEAP_COUNT 40
#define SOUND_CHANNEL_GROUPS 4
#define SOUND_CHANNELS_PER_GROUP 3
#define AUDIO_LINES_OVERLAY 44

/* Size: 0x10 bytes. One of the voices shared by the sounds of a channel group. */
typedef struct SoundChannel {
    /* 0x00 */ SoundMask *soundMask;
    /* 0x04 */ f32 pitch;
    /* 0x08 */ u8 volume;
    /* 0x09 */ u8 fxMix;
    /* 0x0C */ s32 pan;
} SoundChannel;

u16 D_800A0800_A1400 = 0; // Number of sound masks in use
s32 D_800A0804_A1404[SOUND_CHANNEL_GROUPS] = { 1, 2, 3, 3 }; // Voices available to each channel group
s32 D_800A0814_A1414 = 0; // Highest number of sound masks used
SoundData *D_800F29F0_F35F0;
SoundMask **D_800F29F4_F35F4; // gSoundMaskHeapUsed
SoundMask *D_800F29F8_B1758;  // gSoundMaskHeap
u8 D_800F29FC_B175C;          // Index of the last entry in the free list
SoundMask **D_800F2A00_B1760; // gSoundMaskHeapFree
s8 D_800F2A04_F3604;
Matrix D_800F2A08_F3608;
SoundChannel D_800F2A48_B17A8[SOUND_CHANNEL_GROUPS][SOUND_CHANNELS_PER_GROUP];

void camGetPlayerProjMtx(s32 arg0, Matrix arg1);
Camera *camGetListPtr(void);
void amAudioLinesReset(void);
void amPlayAudioLines(Camera *cameras, s32 numCameras);

s32 amCalcSfxStereo(f32 x, f32 y, f32 z);
void amSndSetEcho(void *handle, f32 x, f32 y, f32 z);
void amAssignChannelGroupSlot(SoundMask *soundMask, s32 volume, f32 pitch, s32 pan, s32 fxMix);
void amUpdateChannelGroup(s32 group);
void amReleaseChannelGroupSlot(SoundMask *soundMask);

void amInitAudioMap(void) {
    s32 i;

    amGetSfxSettings(&D_800F29F0_F35F0, NULL, NULL);
    D_800F29F8_B1758 = (SoundMask *) mmAlloc(SOUND_MASK_HEAP_COUNT * sizeof(SoundMask), COLOUR_TAG_CYAN);
    D_800F2A00_B1760 = (SoundMask **) mmAlloc(SOUND_MASK_HEAP_COUNT * sizeof(SoundMask *), COLOUR_TAG_CYAN);
    D_800F29F4_F35F4 = (SoundMask **) mmAlloc(SOUND_MASK_HEAP_COUNT * sizeof(SoundMask *), COLOUR_TAG_CYAN);
    D_800A0800_A1400 = 0;
    for (i = 0; i < SOUND_MASK_HEAP_COUNT; i++) {
        D_800F29F8_B1758[i].unk18 = NULL;
    }
    amResetAudioMap();
}

void amAmbientPause(void) {
    amAmbientStop();
    D_800F2A04_F3604 = TRUE;
}

void amAmbientRestart(void) {
    D_800F2A04_F3604 = FALSE;
}

void amResetAudioMap(void) {
    s32 i;
    SoundMask *heap;
    SoundMask *soundMask;

    heap = D_800F29F8_B1758;
    for (D_800F29FC_B175C = 0; D_800F29FC_B175C < SOUND_MASK_HEAP_COUNT; D_800F29FC_B175C++) {
        D_800F2A00_B1760[D_800F29FC_B175C] = heap++;
    }
    D_800F29FC_B175C--;

    for (i = 0; i < D_800A0800_A1400; i++) {
        soundMask = D_800F29F4_F35F4[i];
        soundMask->unk12 = FALSE;
        if (soundMask->unk18 != NULL) {
            amSndStop(soundMask->unk18);
        }
    }
    D_800A0800_A1400 = 0;
    D_800F2A04_F3604 = FALSE;

    for (i = 0; i < SOUND_CHANNEL_GROUPS; i++) {
        D_800F2A48_B17A8[i][0].soundMask = NULL;
        D_800F2A48_B17A8[i][1].soundMask = NULL;
        D_800F2A48_B17A8[i][2].soundMask = NULL;
    }

    if (runlinkIsModuleLoaded(AUDIO_LINES_OVERLAY)) {
        amAudioLinesReset();
    }
}

void amPlayAudioMap(UNUSED Object **players, UNUSED s32 playerCount, UNUSED s32 updateRate) {
    s32 i;
    s32 j;
    s32 numCameras;
    SoundMask *soundMask;
    s32 pan;
    s32 volume;
    s32 distance;
    s32 newVolume;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 ratio;
    f32 pitch;
    s32 fxMix;
    f32 nearest;
    Camera *cameras;

    numCameras = mainGetNumberOfCameras();
    if (numCameras == 1) {
        camGetPlayerProjMtx(0, D_800F2A08_F3608);
    }
    cameras = camGetListPtr();

    for (i = 0; i < D_800A0800_A1400; i++) {
        soundMask = D_800F29F4_F35F4[i];
        volume = 0;
        if (soundMask->unk11 & 2) {
            if (numCameras == 1) {
                s32 stereo;

                dx = soundMask->pos.x - cameras->trans.x_position;
                dy = soundMask->pos.y - cameras->trans.y_position;
                dz = soundMask->pos.z - cameras->trans.z_position;
                distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                if (distance < soundMask->distance && !soundMask->unk12) {
                    pitch = soundMask->pitch / 100.0f;
                    stereo = amCalcSfxStereo(soundMask->pos.x, soundMask->pos.y, soundMask->pos.z);
                    if ((u32) stereo >> 24) {
                        stereo &= 0xFF;
                        fxMix = 128;
                    } else {
                        fxMix = 0;
                    }
                    if (numCameras != 1) {
                        stereo = 64;
                    }
                    if (soundMask->unk18 == NULL && (!soundMask->unk22 || !(soundMask->unk11 & 4))) {
                        amSndPlayDirect(soundMask->soundId, soundMask->volume, stereo, pitch, fxMix, &soundMask->unk18);
                        soundMask->unk22 = TRUE;
                    } else if (soundMask->unk18 != NULL) {
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_VOL_EVT, scalevol(soundMask->volume << 8));
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_PITCH_EVT, *(u32 *) &pitch);
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_PAN_EVT, stereo);
                        amSndSetEcho(soundMask->unk18, soundMask->pos.x, soundMask->pos.y, soundMask->pos.z);
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_FX_EVT, fxMix);
                    }
                    soundMask->unk12 = TRUE;
                } else if (soundMask->distance < distance && soundMask->unk12) {
                    soundMask->unk12 = FALSE;
                }
            }
        } else {
            for (j = 0; j < numCameras; j++) {
                dx = soundMask->pos.x - cameras[j].trans.x_position;
                dy = soundMask->pos.y - cameras[j].trans.y_position;
                dz = soundMask->pos.z - cameras[j].trans.z_position;
                distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                if (distance < soundMask->distance) {
                    if (soundMask->unk20 == 0) {
                        newVolume = (1.0f - ((f32) distance / soundMask->distance)) * soundMask->volume;
                    } else {
                        ratio = (f32) (soundMask->distance - distance) / soundMask->distance;
                        newVolume = ratio * ratio * soundMask->volume;
                    }
                    if (volume < newVolume) {
                        volume = newVolume;
                        pan = amCalcSfxStereo(soundMask->pos.x, soundMask->pos.y, soundMask->pos.z);
                    }
                }
            }
            if (volume < soundMask->unk10) {
                nearest = 999999.0f;
                for (j = 0; j < numCameras; j++) {
                    dx = soundMask->pos.x - cameras[j].trans.x_position;
                    dy = soundMask->pos.y - cameras[j].trans.y_position;
                    dz = soundMask->pos.z - cameras[j].trans.z_position;
                    volume = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                    if (volume < nearest) {
                        pan = amCalcSfxStereo(soundMask->pos.x, soundMask->pos.y, soundMask->pos.z);
                        nearest = volume;
                    }
                }
                volume = soundMask->unk10;
            }
            if (volume > 10) {
                pitch = soundMask->pitch / 100.0f;
                if (numCameras != 1) {
                    pan = 64;
                }
                if ((u32) pan >> 24) {
                    pan &= 0xFF;
                    fxMix = 128;
                } else {
                    fxMix = 0;
                }
                if (soundMask->unk23 == 0) {
                    if (soundMask->unk18 == NULL && (!soundMask->unk22 || !(soundMask->unk11 & 4))) {
                        amSndPlayDirect(soundMask->soundId, volume, pan, pitch, fxMix, &soundMask->unk18);
                        soundMask->unk22 = TRUE;
                    } else if (soundMask->unk18 != NULL) {
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_VOL_EVT, scalevol(volume << 8));
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_PITCH_EVT, *(u32 *) &pitch);
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_PAN_EVT, pan);
                        gsSndpSetPriority(soundMask->unk18, soundMask->unk21);
                        amSndSetEcho(soundMask->unk18, soundMask->pos.x, soundMask->pos.y, soundMask->pos.z);
                        gsSndpSetParam(soundMask->unk18, AL_SNDP_FX_EVT, fxMix);
                    }
                } else {
                    amAssignChannelGroupSlot(soundMask, volume, pitch, pan, fxMix);
                }
            } else if (soundMask->unk18 != NULL) {
                amSndStop(soundMask->unk18);
                if (soundMask->unk23 != 0) {
                    amReleaseChannelGroupSlot(soundMask);
                }
            } else {
                soundMask->unk22 = TRUE;
            }
        }
    }

    for (i = 0; i < SOUND_CHANNEL_GROUPS; i++) {
        amUpdateChannelGroup(i);
    }

    for (i = 0; i < D_800A0800_A1400; i++) {
        soundMask = D_800F29F4_F35F4[i];
        if (soundMask->unk23 != 0) {
            soundMask->unk22 = TRUE;
        }
        if ((soundMask->unk11 & 4) && soundMask->unk22 && soundMask->unk18 == NULL) {
            amRemoveAudioPoint(i);
        }
    }

    if (runlinkIsModuleLoaded(AUDIO_LINES_OVERLAY)) {
        amPlayAudioLines(cameras, numCameras);
    }
}

s32 amCalcSfxStereo(f32 x, f32 y, f32 z) {
    s16 arctan;
    s32 ret;
    f32 ox;
    f32 oy;
    f32 oz;

    if (mainGetNumberOfCameras() >= 2) {
        return 64;
    }
    mathMtxXFMF(D_800F2A08_F3608, x, y, z, &ox, &oy, &oz);
    arctan = Arctanf(ox, oz);
    if (arctan >= -0x2000 && arctan <= 0x2000) {
        ret = 64 + ((arctan * 0x3F) / 8192);
    } else if (arctan < -0x2000 && arctan > -0x6000) {
        ret = (64 + ((s32) ((-arctan * 0x3F) + 0xFFE86000) / 16384)) | 0xFF000000;
    } else if (arctan > 0x2000 && arctan < 0x6000) {
        ret = (64 + ((s32) ((-arctan * 0x3F) + 0x17A000) / 16384)) | 0xFF000000;
    } else {
        ret = 64 | 0xFF000000;
    }
    return ret;
}

void amCreateAudioPoint(u16 soundId, f32 x, f32 y, f32 z, u8 arg4, u8 arg5, u8 volume, u16 distance, u8 arg8, u8 pitch,
                        u8 argA, s32 argB, SoundMask **soundMask);

void amSndPlayXYZ(u16 soundId, f32 x, f32 y, f32 z, u8 arg4, SoundMask **soundMask) {

    if (soundMask == NULL || *soundMask == NULL) {
        amCreateAudioPoint(D_800F29F0_F35F0[soundId].soundBite, x, y, z, arg4, D_800F29F0_F35F0[soundId].minVolume,
                           D_800F29F0_F35F0[soundId].volume, D_800F29F0_F35F0[soundId].range, 0,
                           D_800F29F0_F35F0[soundId].pitch, D_800F29F0_F35F0[soundId].priority,
                           D_800F29F0_F35F0[soundId].unk5, soundMask);
    }
}

void amSndSetVolXYZ(SoundMask *soundMask, u8 volume) {
    if (soundMask != NULL) {
        soundMask->volume = volume;
    }
}

void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch) {
    if (soundMask != NULL) {
        soundMask->pitch = pitch;
    }
}

void amSndPlayDirectXYZ(u16 soundId, f32 x, f32 y, f32 z, u8 arg4, u8 volume, f32 pitch, u8 arg7,
                        SoundMask **soundMask) {
    amCreateAudioPoint(soundId, x, y, z, arg4, 100, volume, 15000, 0, pitch, 0x3F, 0, soundMask);
}

void amSndSetXYZ(SoundMask *soundMask, f32 x, f32 y, f32 z) {
    if (soundMask != NULL) {
        soundMask->pos.x = x;
        soundMask->pos.y = y;
        soundMask->pos.z = z;
    }
}

void amSndStopXYZ(SoundMask *soundMask) {
    s32 i;

    if (soundMask != NULL) {
#ifdef VERSION_kiosk
        for (i = 0; i < SOUND_MASK_HEAP_COUNT; i++)
#else
        for (i = 0; i < D_800A0800_A1400; i++)
#endif
        {
            if (soundMask == D_800F29F4_F35F4[i]) {
                amRemoveAudioPoint(i);
                break;
            }
        }
    }
}

void amSndUnlinkHandleXYZ(SoundMask *soundMask) {
    s32 i;

    if (soundMask != NULL) {
        for (i = 0; i < D_800A0800_A1400; i++) {
            if (soundMask == D_800F29F4_F35F4[i]) {
                D_800F29F4_F35F4[i]->soundMask = NULL;
                break;
            }
        }
    }
}

void amCreateAudioPoint(u16 soundId, f32 x, f32 y, f32 z, u8 arg4, u8 arg5, u8 volume, u16 distance, u8 arg8, u8 pitch,
                        u8 argA, s32 argB, SoundMask **soundMask) {
    SoundMask *newMask;

    if (D_800A0814_A1414 < D_800A0800_A1400) {
        D_800A0814_A1414 = D_800A0800_A1400;
    }
    if (D_800A0800_A1400 == SOUND_MASK_HEAP_COUNT) {
        if (soundMask != NULL) {
            *soundMask = NULL;
        }
        return;
    }
    newMask = D_800F2A00_B1760[D_800F29FC_B175C--];
    newMask->pos.x = x;
    newMask->pos.y = y;
    newMask->pos.z = z;
    newMask->soundId = soundId;
    newMask->unk11 = arg4;
    newMask->unk10 = arg5;
    newMask->volume = volume;
    newMask->pitch = pitch;
    newMask->distance = distance;
    newMask->unk20 = arg8;
    newMask->unk21 = argA;
    newMask->unk22 = FALSE;
    newMask->unk23 = argB;
    newMask->soundMask = soundMask;
    D_800F29F4_F35F4[D_800A0800_A1400] = newMask;
    D_800A0800_A1400++;
    if (soundMask != NULL) {
        *soundMask = newMask;
    }
}

void amSndSetEcho(void *handle, f32 x, f32 y, f32 z) {
}

void amAssignChannelGroupSlot(SoundMask *soundMask, s32 volume, f32 pitch, s32 pan, s32 fxMix) {
    s32 i;
    s32 lowest;
    s32 lowestIndex;
    SoundChannel *channel;

    channel = D_800F2A48_B17A8[soundMask->unk23 - 1];
    for (i = 0; i < D_800A0804_A1404[soundMask->unk23 - 1]; i++, channel++) {
        if (channel->soundMask == soundMask) {
            channel->volume = volume;
            channel->pitch = pitch;
            channel->pan = pan;
            channel->fxMix = fxMix;
            return;
        }
    }

    channel = D_800F2A48_B17A8[soundMask->unk23 - 1];
    lowest = channel->volume;
    for (i = 0; i < D_800A0804_A1404[soundMask->unk23 - 1]; i++, channel++) {
        if (channel->soundMask == NULL) {
            channel->soundMask = soundMask;
            channel->volume = volume;
            channel->pitch = pitch;
            channel->pan = pan;
            channel->fxMix = fxMix;
            return;
        }
        if (channel->volume <= lowest) {
            lowest = channel->volume;
            lowestIndex = i;
        }
    }

    if (lowest < volume) {
        channel = &D_800F2A48_B17A8[soundMask->unk23 - 1][lowestIndex];
        if (channel->soundMask->unk18 != NULL) {
            amSndStop(channel->soundMask->unk18);
        }
        channel->soundMask = soundMask;
        channel->volume = volume;
        channel->pitch = pitch;
        channel->pan = pan;
        channel->fxMix = fxMix;
    }
}

void amUpdateChannelGroup(s32 group) {
    s32 i;
    SoundMask *soundMask;
    SoundChannel *channel;

    channel = D_800F2A48_B17A8[group];
    for (i = 0; i < D_800A0804_A1404[group]; i++, channel++) {
        if (channel->soundMask != NULL) {
            soundMask = channel->soundMask;
            if (soundMask->unk18 == NULL && (!(soundMask->unk11 & 4) || !soundMask->unk22)) {
                amSndPlayDirect(soundMask->soundId, channel->volume, channel->pan, channel->pitch, channel->fxMix,
                                &soundMask->unk18);
            }
            if (soundMask->unk18 != NULL) {
                gsSndpSetParam(soundMask->unk18, AL_SNDP_VOL_EVT, scalevol(channel->volume << 8));
                gsSndpSetParam(soundMask->unk18, AL_SNDP_PITCH_EVT, *(u32 *) &channel->pitch);
                gsSndpSetParam(soundMask->unk18, AL_SNDP_PAN_EVT, channel->pan);
                gsSndpSetPriority(soundMask->unk18, soundMask->unk21);
                amSndSetEcho(soundMask->unk18, soundMask->pos.x, soundMask->pos.y, soundMask->pos.z);
                gsSndpSetParam(soundMask->unk18, AL_SNDP_FX_EVT, channel->fxMix);
            }
            soundMask->unk22 = TRUE;
        }
    }
}

void amReleaseChannelGroupSlot(SoundMask *soundMask) {
    s32 i;
    SoundChannel *channel;

    channel = D_800F2A48_B17A8[soundMask->unk23 - 1];
    for (i = 0; i < D_800A0804_A1404[soundMask->unk23 - 1]; i++, channel++) {
        if (soundMask == channel->soundMask) {
            channel->soundMask = NULL;
            return;
        }
    }
}

void amRemoveAudioPoint(s32 arg0) {
    SoundMask *soundMask;

    if (D_800A0800_A1400 != 0) {
        soundMask = D_800F29F4_F35F4[arg0];
        if (soundMask->unk18 != NULL) {
            amSndStop(soundMask->unk18);
        }
        if (soundMask->soundMask != NULL) {
            *soundMask->soundMask = NULL;
        }
        if (soundMask->unk23 != 0) {
            amReleaseChannelGroupSlot(soundMask);
        }
        D_800F29FC_B175C++;
        D_800F2A00_B1760[D_800F29FC_B175C] = D_800F29F4_F35F4[arg0];
        D_800F29F4_F35F4[arg0] = D_800F29F4_F35F4[D_800A0800_A1400 - 1];
        D_800A0800_A1400--;
        D_800F29F4_F35F4[D_800A0800_A1400] = NULL;
    }
}

s32 amSndGetXYZVolume(u16 soundId, Vec3f *source, Vec3f *listener) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 range;
    s32 volume;
    s32 newVolume;

    dx = source->x - listener->x;
    dy = source->y - listener->y;
    dz = source->z - listener->z;
    distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    volume = D_800F29F0_F35F0[soundId].minVolume;
    range = D_800F29F0_F35F0[soundId].range;
    if (distance < range) {
        newVolume = (1.0f - (distance / range)) * D_800F29F0_F35F0[soundId].volume;
        if (volume < newVolume) {
            volume = newVolume;
        }
    }
    return volume;
}
