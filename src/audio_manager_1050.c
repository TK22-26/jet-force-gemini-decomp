#include "audio_manager_1050.h"
#include "audio.h"
#include "common.h"
#include "gsSnd.h"
#include "n_seqp.h"
#include "pi.h"
#include "PR/n_libaudio.h"
#include "PR/os_reg.h"

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
const char D_800A9FB0[] = "No I'm not playing MIDI sequence %d, its over 32K\n";
#endif
const char D_800AA950[] = "WARNING: Sync arrived before wait - music will be out of sync with sequence\n";
#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
const char D_800AA034[] = "I'm not playing any ditty over 4K nowadays (%d)\n";
#endif
const char D_800AA9A0[] = "amSndPlay: Illegal sound effects table index\n";
const char D_800AA9D0[] = "amSndPlayDirect: Somebody tried to play illegal sound %d\n";
const char D_800AAA0C[] = "Invalid midi sequence index\n";
#ifdef VERSION_kiosk
const char D_800AAA2C[] = "amTuneRestart:Jump failed - not previously pushed onto seq player %x\n";
#endif

void n_alCSPVoiceLimit(N_ALCSPlayer *seqp, u8 value);
u32 gsSndpGetGlobalVolume(void);                    // sndp_get_global_volume
void gsSndpSetMasterVolume(u8 channel, u16 volume); // sndp_set_group_volume
void amAmbientSetVolume(u8 volume);
extern u8 sfxRelativeVolume;
extern u8 gAudioVolumeSetting;
extern N_ALCSPlayer *ambientSeqPlayer; // Official Name: ambientSeqPlayer
#define AL_SNDP_GROUP_VOLUME_MAX 32767
void music_sequence_init(u8 seqID, N_ALCSPlayer *seqPlayer); // Could be different in kiosk

void amTuneStop(void);
void music_sequence_start(u8 seqID, N_ALCSPlayer *seqPlayer);

extern u8 gCanPlayMusic;
extern s32 gBlockMusicChange;
extern s32 audioPrevCount;
extern s32 gMusicTempo;
extern u32 gDynamicMusicChannelMask;
extern N_ALCSPlayer *tuneSeqPlayer;   // Official Name: tuneSeqPlayer
extern N_ALSeqPlayer **tuneSeqPlayers; // Official Name: tuneSeqPlayers
extern u8 gBlockVoiceLimitChange;
#define AUDIO_CHANNELS 16
#define MUSIC_CHAN_MASK_NONE 0xFFFFFFFF

/**
 * Changes the volume of each sound channel depending on what value is passed through.
 * Official Name: amSetMuteMode
 */
void amSetMuteMode(s32 behaviour) {
    switch (behaviour) {
        case VOLUME_LOWER: // Mute most sound effects and half the volume of music.
            gsSndpSetMasterVolume(0, 0);
            gsSndpSetMasterVolume(1, AL_SNDP_GROUP_VOLUME_MAX);
            n_alCSPSetVol(ambientSeqPlayer, 0);
            break;
        case VOLUME_LOWER_AMBIENT: // Mute the ambient channel, making course elements stop making noise.
            gsSndpSetMasterVolume(0, 0);
            break;
        default: // Restore sound back to normal.
            gsSndpSetMasterVolume(0, AL_SNDP_GROUP_VOLUME_MAX);
            gsSndpSetMasterVolume(1, AL_SNDP_GROUP_VOLUME_MAX);
            n_alCSPSetVol(ambientSeqPlayer, (s16) (gsSndpGetGlobalVolume() * sfxRelativeVolume));
            break;
    }
    gAudioVolumeSetting = behaviour;
}

/**
 * Queue a new music sequence to play if not blocked.
 * Stops any playing existing music beforehand.
 * Official Name: amTunePlay
 */
extern u32 *seqLen;
void amTunePlay(u8 seqID) {
#ifdef VERSION_kiosk
    if (gBlockMusicChange == FALSE) {
        if (gCanPlayMusic) {
            amTuneStop();
            music_sequence_start(seqID, tuneSeqPlayer);
        }
        gMusicTempo = n_alCSPGetTempo(tuneSeqPlayer);
        audioPrevCount = osGetCount();
        gDynamicMusicChannelMask = MUSIC_CHAN_MASK_NONE;
    }
#else
    if (gBlockMusicChange == FALSE && seqLen[seqID] <= 0x8000) {
        if (gCanPlayMusic) {
            amTuneStop();
            music_sequence_init(seqID, tuneSeqPlayer);
        }
        gMusicTempo = n_alCSPGetTempo(tuneSeqPlayer);
        audioPrevCount = osGetCount();
        gDynamicMusicChannelMask = MUSIC_CHAN_MASK_NONE;
    }
#endif
}

/**
 * Update the background music voice limit if not prevented from doing so.
 * Official Name: amTuneVoiceLimit
 */
void amTuneVoiceLimit(u8 voiceLimit) {
    if (gBlockVoiceLimitChange == FALSE) {
        n_alCSPVoiceLimit(tuneSeqPlayer, voiceLimit);
    }
}

void amTuneSetVolume(u8 volume);

extern u8 D_800A0668_A1268; // gMusicBaseVolume?
extern s32 gTuneFade;
extern s32 D_800E9524_EA124;
extern s32 D_800E9528_EA128;

void amTuneSetFade(f32 fade, u8 volume) {
    if (volume > 0x7F) {
        volume = 0x7F;
    }
    D_800E9524_EA124 = volume;
    if (osTvType == OS_TV_TYPE_PAL) {
        gTuneFade = fade * 50.0f;
    } else {
        gTuneFade = fade * 60.0f;
    }
    if (gTuneFade > 0) {
        D_800E9528_EA128 = ((D_800A0668_A1268 - volume) << 16) / gTuneFade;
    } else {
        amTuneSetVolume(volume);
    }
}

extern u8 D_800E94F4_EA0F4;
#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
extern u8 (*seqIndex)[3];

void amTuneSetFadeScaled(f32 fade, u8 volume) {
    s32 scaled;

    if (volume > 0x7F) {
        volume = 0x7F;
    }
    scaled = volume * seqIndex[D_800E94F4_EA0F4][0] / 127;
    amTuneSetFade(fade, scaled);
}
#endif

void amTuneResetFade(void) {
    gTuneFade = 0;
}

extern s32 gAmbientFade;
extern s32 D_800E952C_EA12C;
extern s32 D_800E9530_EA130;

void amAmbientSetFade(f32 fade, u8 volume) {
    if (volume > 0x7F) {
        volume = 0x7F;
    }
    D_800E952C_EA12C = volume;
    if (osTvType == OS_TV_TYPE_PAL) {
        gAmbientFade = fade * 50.0f;
    } else {
        gAmbientFade = fade * 60.0f;
    }
    if (gAmbientFade > 0) {
        D_800E9530_EA130 = ((D_800A0668_A1268 - volume) << 16) / gAmbientFade;
    } else {
        amTuneSetVolume(volume);
    }
}

void amAmbientResetFade(void) {
    gAmbientFade = 0;
}

void amStartPendingSequence(N_ALCSPlayer *player, u8 *data, u8 *seqID, ALCSeq *seq);
extern ALCSeq *tuneCSeqp;
extern ALCSeq D_800E9678_EA278;
extern u8 D_800B0B50_B1750[];
extern u8 D_800B8B50_B9750[];
extern DelayedSound D_800E9538_EA138[];
extern s32 D_800A0694_A1294;
extern OSMesgQueue animCtrlQueue;
extern s32 D_800E9774_EA374;
extern s32 D_800A06A8_A12A8;
extern u8 D_800A06B4_A12B4;
extern u8 D_800A0698_A1298;
extern u8 D_800A069C_A129C;
extern s16 D_800E9520_EA120;

extern u32 D_800A0690_A1290; // gTuneGlobalVol?
extern u8 D_800A06B0_A12B0;

/**
 * Run every frame, this handles the transitions in and out of music sequences.
 * If there's something in the queue, then begin to play that.
 * Additionally, it also handles the delayed audio queue, counting down and playing any sounds.
 * Official Name: amAudioTick
 */
void amAudioTick(u8 updateRate) {
    s32 i;
    s32 j;
    s32 volume;
    OSMesg msg;

    if (osRecvMesg(&animCtrlQueue, &msg, OS_MESG_NOBLOCK) == 0) {
        D_800E9774_EA374 = 1;
    }

    if (gTuneFade > 0 || D_800A06A8_A12A8 != -1) {
        gTuneFade -= updateRate;
        if (gTuneFade < 0) {
            gTuneFade = 0;
        }
        volume = ((D_800E9528_EA128 * gTuneFade) >> 16) + D_800E9524_EA124;
        amTuneSetVolume(volume);
    }
    if (gAmbientFade > 0) {
        gAmbientFade -= updateRate;
        if (gAmbientFade < 0) {
            gAmbientFade = 0;
        }
        volume = ((D_800E9530_EA130 * gAmbientFade) >> 16) + D_800E952C_EA12C;
        amAmbientSetVolume(volume);
    }

    if (D_800A0694_A1294 > 0) {
        for (i = 0; i < D_800A0694_A1294;) {
            D_800E9538_EA138[i].timer -= updateRate;
            if (D_800E9538_EA138[i].timer <= 0) {
                amSndPlay(D_800E9538_EA138[i].soundId, D_800E9538_EA138[i].handlePtr);
                D_800A0694_A1294--;
                for (j = i; j < D_800A0694_A1294; j++) {
                    D_800E9538_EA138[i].soundId = D_800E9538_EA138[i + 1].soundId;
                    D_800E9538_EA138[i].timer = D_800E9538_EA138[i + 1].timer;
                    D_800E9538_EA138[i].handlePtr = D_800E9538_EA138[i + 1].handlePtr;
                }
            } else {
                i++;
            }
        }
    }

    amStartPendingSequence(tuneSeqPlayer, D_800B0B50_B1750, &D_800A0698_A1298, tuneCSeqp);
    amStartPendingSequence(ambientSeqPlayer, D_800B8B50_B9750, &D_800A069C_A129C, &D_800E9678_EA278);

    if (D_800E9520_EA120 == -1 && tuneSeqPlayer->target != NULL) {
        D_800E9520_EA120 = 60000000 / n_alCSPGetTempo(tuneSeqPlayer);
    }

    D_800A06B0_A12B0 = 0;
    D_800A06B4_A12B4 = 0;
}

void mainPreNMI(void);

void amWaitForMidiSync(void) {
    OSMesg msg;

    if (D_800E9774_EA374) {
        D_800E9774_EA374 = 0;
    } else {
        while (osRecvMesg(&animCtrlQueue, &msg, OS_MESG_NOBLOCK) != 0) {
            mainPreNMI();
        }
    }
}

void amResetMidiSync(void) {
    D_800E9774_EA374 = 0;
}

void amTuneMuteChl(u8 channel);
void amTuneUnmuteChl(u8 channel);

void amTuneSetChlMask(u16 mask) {
    s32 i;

    if (D_800A0698_A1298) {
        gDynamicMusicChannelMask = mask;
    } else {
        tuneSeqPlayer->chanMask = mask;
        for (i = 0; i < AUDIO_CHANNELS; i++) {
            if (mask & (1 << i)) {
                amTuneUnmuteChl(i);
            } else {
                amTuneMuteChl(i);
            }
        }
    }
}

void amTuneMuteChl(u8 channel) {
}

void amTuneUnmuteChl(u8 channel) {
}

void amTuneSetChlVolume(u8 channel, u8 volume) {
    if (channel < AUDIO_CHANNELS) {
        n_alCSPSetChlVol(tuneSeqPlayer, channel, volume);
    }
}

void amTuneResetChls(void) {
    s32 i;

    if (!gBlockMusicChange) {
        for (i = 0; i < AUDIO_CHANNELS; i++) {
            amTuneUnmuteChl(i);
            amTuneSetChlVolume(i, 127);
        }
    }
}

s16 amTuneGetTempoBPM(void);
void amTuneSetTempoBPM(s32 bpm);

void amTuneScaleTempo(f32 scale) {
    amTuneSetTempoBPM((u8) amTuneGetTempoBPM() * scale);
}

void amTuneSetTempoBPM(s32 bpm) {
    if (bpm != 0) {
        n_alCSPSetTempo(tuneSeqPlayer, (1.0f / bpm) * 60000000.0f);
        D_800E9520_EA120 = bpm;
    }
}

s16 amTuneGetTempoBPM(void) {
    return D_800E9520_EA120;
}

extern u8 D_800E94F5_EA0F5;
extern u8 D_800A068C_A128C;
u8 amDittyPlaying(void);

void amAmbientPlay(u8 seqID) {
    if (!amDittyPlaying()) {
        D_800E94F5_EA0F5 = seqID;
        music_sequence_init(D_800E94F5_EA0F5, ambientSeqPlayer);
        D_800A068C_A128C = TRUE;
    }
}

void amAmbientSetTempoBPM(s32 bpm) {
    n_alCSPSetTempo(ambientSeqPlayer, (1.0f / bpm) * 60000000.0f);
}

void stop_ALSeqp(N_ALCSPlayer *player);

void amTuneStop(void) {
    if (!gBlockMusicChange) {
        stop_ALSeqp(tuneSeqPlayer);
    }
}

void amAmbientStop(void) {
    if (!amDittyPlaying()) {
        D_800E94F5_EA0F5 = 0;
        stop_ALSeqp(ambientSeqPlayer);
    }
}

u8 amTuneGetSeqNo(void) {
    if (D_800E94F4_EA0F4 && tuneSeqPlayer->state == AL_PLAYING) {
        return D_800E94F4_EA0F4;
    }
    return 0;
}

u8 amAmbientGetSeqNo(void) {
    return D_800E94F5_EA0F5;
}

void amTuneSetVolume(u8 volume) {
    s32 vol;
    if (volume > 0x7F) {
        volume = 0x7F;
    }
    D_800A0668_A1268 = volume;
    vol = D_800A0690_A1290 * D_800A0668_A1268;
    n_alCSPSetVol(tuneSeqPlayer, vol);
    D_800A06B0_A12B0 = 1;
}

void amTuneSetGlobalVolume(u32 volume) {
    s32 vol;
    if (volume > 0x100) {
        volume = 0x100;
    }
    D_800A0690_A1290 = volume;
    vol = D_800A0690_A1290 * D_800A0668_A1268;
    n_alCSPSetVol(tuneSeqPlayer, vol);
}

u8 amTuneGetVolume(void) {
    return D_800A0668_A1268;
}

/**
 * Set the volume for the jingle player.
 * The jingle player scales with sfx volume rather than music volume.
 * Official Name: amAmbientSetVolume
 */
void amAmbientSetVolume(u8 volume) {
    sfxRelativeVolume = volume;
    n_alCSPSetVol(ambientSeqPlayer, (s16) (gsSndpGetGlobalVolume() * sfxRelativeVolume));
}

void amAmbientSetPan(u8 pan) {
    s32 i;

    for (i = 0; i < AUDIO_CHANNELS; i++) {
        n_alCSPSetChlPan(ambientSeqPlayer, i, pan);
    }
}

extern u8 D_800A0674_A1274;

void amDittyPlay(u8 seqID) {
    if (seqLen[seqID] <= 0x1000) {
        D_800A0674_A1274 = TRUE;
        D_800E94F5_EA0F5 = seqID;
        music_sequence_init(D_800E94F5_EA0F5, ambientSeqPlayer);
    }
}

u8 amDittyPlaying(void) {
    if (D_800E94F5_EA0F5 && D_800A0674_A1274 && ambientSeqPlayer->state == AL_PLAYING) {
        return D_800E94F5_EA0F5;
    }
    D_800A0674_A1274 = FALSE;
    return 0;
}

void amSndStop(ALSoundState *handle) {
    gsSndpStop(handle);
}

extern s32 maxSound;
extern SoundData *sfxIndex;
extern ALBankFile *sfxBankPtr;

void amSndPlay(u16 index, SoundHandle *handle) {
    f32 pitch;
    s32 soundID;

    if (index > maxSound) {
        if (handle != NULL) {
            *handle = NULL;
        }
        return;
    }
    soundID = sfxIndex[index].soundBite;
    if (!soundID) {
        if (handle != NULL) {
            *handle = NULL;
        }
        return;
    }
    pitch = sfxIndex[index].pitch / 100.0f;
    ad_sndp_play(sfxBankPtr->bankArray[0], soundID, scalevol(sfxIndex[index].volume << 8), 64, pitch, 0, (void **) handle);
}

void amSndPlayDirect(u16 soundID, u8 volume, u8 pan, f32 pitch, u8 fxMix, void **handle) {
    if (soundID <= 0 || soundID > amGetSfxCount()) {
        if (handle != NULL) {
            *handle = NULL;
        }
    } else {
        ad_sndp_play(sfxBankPtr->bankArray[0], soundID, scalevol(volume << 8), pan, pitch, fxMix, handle);
    }
}

void amSndSetVol(u16 index, ALSoundState *handle, u8 volume) {
    s32 scaled = sfxIndex[index].volume * (volume / 127.0f);
    scaled <<= 8;

    if (handle != NULL) {
        gsSndpSetParam(handle, AL_SNDP_VOL_EVT, scalevol(scaled));
    }
}

void amSndSetPan(ALSoundState *handle, s32 pan) {
    if (handle != NULL) {
        gsSndpSetParam(handle, AL_SNDP_PAN_EVT, pan);
    }
}

void amSndSetPitchDirect(ALSoundState *handle, f32 pitch) {
    if (handle != NULL) {
        gsSndpSetParam(handle, AL_SNDP_PITCH_EVT, *(u32 *) &pitch);
    }
}

/**
 * Return the number of playable sounds in the audio table.
 * DKR name: sound_count
 */
u16 amGetSfxCount(void) {
    return sfxBankPtr->bankArray[0]->instArray[0]->soundCount;
}

extern s32 sfxIndexSize;

void amGetSfxSettings(SoundData **arg0, s32 *arg1, s32 *arg2) {
    if (arg0 != NULL) {
        *arg0 = sfxIndex;
    }
    if (arg1 != NULL) {
        *arg1 = sfxIndexSize;
    }
    if (arg2 != NULL) {
        *arg2 = maxSound;
    }
}

u8 amSoundIsLooped(u16 soundID) {
    if (soundID <= 0 || sfxBankPtr->bankArray[0]->instArray[0]->soundCount < soundID) {
        return 0;
    }
    return ((u32) (1 + sfxBankPtr->bankArray[0]->instArray[0]->soundArray[soundID - 1]->envelope->decayTime) == 0);
}

#ifdef VERSION_kiosk
#pragma GLOBAL_ASM("asm/nonmatchings/audio_manager_1050/music_sequence_start.s")
#endif

extern ALSeqFile *seqFile;

void music_sequence_init(u8 seqID, N_ALCSPlayer *seqPlayer) {
    stop_ALSeqp(seqPlayer);
    if (seqID < seqFile->seqCount) {
        if (seqPlayer == tuneSeqPlayer) {
            D_800A0698_A1298 = seqID;
        } else {
            D_800A069C_A129C = seqID;
        }
    }
}

extern u8 D_800A0688_A1288;
void amTuneSetReverbOnOff(u8 enabled);

/**
 * If the sequence player is currently inactive, start a new sequence with the current properties.
 */
void amStartPendingSequence(N_ALCSPlayer *player, u8 *data, u8 *seqID, ALCSeq *seq) {
    s32 i;

    if (n_alCSPGetState(player) == AL_STOPPED && *seqID != 0) {
        piRomLoadSection(52, data, seqFile->seqArray[*seqID].offset - piRomGetSectionPtr(52, 0), seqLen[*seqID]);
        n_alCSeqNew(seq, data);
        n_alCSPSetSeq(player, seq);
        n_alCSPPlay(player);
        if (player == tuneSeqPlayer) {
            D_800E94F4_EA0F4 = *seqID;
            D_800A0688_A1288 = TRUE;
            if (D_800A06B0_A12B0) {
                amTuneSetVolume(D_800A0668_A1268);
            } else {
                amTuneSetVolume(seqIndex[*seqID][0]);
            }
            if (seqIndex[*seqID][1] != 0) {
                amTuneSetTempoBPM(seqIndex[*seqID][1]);
            } else {
                D_800E9520_EA120 = -1;
            }
            amTuneSetReverbOnOff(seqIndex[*seqID][2]);
            if (gDynamicMusicChannelMask != MUSIC_CHAN_MASK_NONE) {
                for (i = 0; i < AUDIO_CHANNELS; i++) {
                    if ((1 << i) & gDynamicMusicChannelMask) {
                        amTuneUnmuteChl(i);
                    } else {
                        amTuneMuteChl(i);
                    }
                }
            }
        } else {
            amAmbientSetVolume(seqIndex[*seqID][0]);
            if (seqIndex[*seqID][1] != 0) {
                amAmbientSetTempoBPM(seqIndex[*seqID][1]);
            }
            D_800E94F5_EA0F5 = *seqID;
        }
        *seqID = 0;
    }
    D_800A06B0_A12B0 = 0;
    D_800A06B4_A12B4 = 0;
}

void stop_ALSeqp(N_ALCSPlayer *player) {
    if (player == tuneSeqPlayer && D_800A0688_A1288) {
        n_alCSPStop(player);
        D_800A0688_A1288 = FALSE;
        D_800A0698_A1298 = 0;
    } else if (player == ambientSeqPlayer && D_800A068C_A128C) {
        n_alCSPStop(player);
        D_800A068C_A128C = FALSE;
        D_800A069C_A129C = 0;
    }
}

void amTuneSetReverbOnOff(u8 enabled) {
}

void n_alCSPSetMessageQ(N_ALCSPlayer *player, OSMesgQueue *queue);

void forcelink(void) {
    n_alCSPNew(NULL, NULL);
    n_alCSPSetMessageQ(NULL, NULL);
}

s32 scalevol(s32 vol) {
    return (vol * 0.5f);
}
