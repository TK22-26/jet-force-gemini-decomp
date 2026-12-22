// RunLink resolves these imports on load. Keep the original header prototypes.
#define n_alEvtqPostEvent rl_n_alEvtqPostEvent
#define tuneCSeqs rl_tuneCSeqs
#define tuneCSeqp rl_tuneCSeqp
#define hp rl_hp
#define audioHeap rl_audioHeap
#define alHeapInit rl_alHeapInit
#define piRomLoad rl_piRomLoad
#define mmAlloc rl_mmAlloc
#define sfxBankPtr rl_sfxBankPtr
#define piRomLoadSection rl_piRomLoadSection
#define piRomGetSectionPtr rl_piRomGetSectionPtr
#define sfxIndexSize rl_sfxIndexSize
#define sfxIndex rl_sfxIndex
#define maxSound rl_maxSound
#define seqIndexSize rl_seqIndexSize
#define seqIndex rl_seqIndex
#define maxSequence rl_maxSequence
#define seqBankPtr rl_seqBankPtr
#define alHeapDBAlloc rl_alHeapDBAlloc
#define seqFile rl_seqFile
#define seqLen rl_seqLen
#define amCreateAudioMgr rl_amCreateAudioMgr
#define tuneSeqPlayer rl_tuneSeqPlayer
#define ambientSeqPlayer rl_ambientSeqPlayer
#define gsSndpNew rl_gsSndpNew
#define amGo rl_amGo
#define amSetMuteMode rl_amSetMuteMode
#define mmFree rl_mmFree
#define amVibratoInit rl_amVibratoInit
#define alSurround_OutputType rl_alSurround_OutputType
#define alSurround_ReverbSetup rl_alSurround_ReverbSetup
#define animCtrlQueue rl_animCtrlQueue
#define animCtrlMesgBuf rl_animCtrlMesgBuf
#define osCreateMesgQueue rl_osCreateMesgQueue
#define n_alCSPSetMessageQ rl_n_alCSPSetMessageQ
#define amInitOsc rl_amInitOsc
#define amStopOsc rl_amStopOsc
#define amUpdateOsc rl_amUpdateOsc
#define n_alCSPNew rl_n_alCSPNew

#include "common.h"
#include "audio.h"
#include "memory.h"
#include "pi.h"
#include "PR/n_libaudio.h"
#include "PR/sched.h"

#ifdef VERSION_pal
#define AUDIO_HEAP_SIZE 0x2F110
#else
#define AUDIO_HEAP_SIZE 0x2F990
#endif

#define ASSET_AUDIO_TABLE 51
#define ASSET_AUDIO 52

// Offsets into the audio asset section, in the order of the audio table.
typedef enum AudioTableEntry {
    AUDIO_SEQ_BANK_END, // The sequence bank starts at offset zero.
    AUDIO_SFX_BANK,
    AUDIO_SFX_BANK_END,
    AUDIO_SEQUENCES,
    AUDIO_SEQ_INDEX,
    AUDIO_SFX_INDEX,
    AUDIO_SFX_INDEX_END
} AudioTableEntry;

// The configuration read by gsSndpNew.
typedef struct GsSndpConfig {
    /* 0x00 */ s32 maxSounds;
    /* 0x04 */ s32 maxEvents;
    /* 0x08 */ s32 maxSystemSoundChannels;
    /* 0x0C */ ALHeap *heap;
    /* 0x10 */ u16 unk10;
} GsSndpConfig;

// ALSeqpConfig with one extra byte at the end.
typedef struct SeqPlayerConfig {
    /* 0x00 */ ALSeqpConfig config;
    /* 0x1C */ u8 maxVoices;
} SeqPlayerConfig;

extern ALHeap hp;
extern u8 audioHeap[AUDIO_HEAP_SIZE];
extern ALCSeq tuneCSeqs;
extern ALCSeq *tuneCSeqp;
extern ALBankFile *seqBankPtr;
extern ALBankFile *sfxBankPtr;
extern SoundData *sfxIndex;
extern MusicData *seqIndex;
extern s32 sfxIndexSize;
extern s32 seqIndexSize;
extern s32 maxSound;
extern s32 maxSequence;
extern ALSeqFile *seqFile;
extern u32 *seqLen;
extern N_ALCSPlayer *tuneSeqPlayer;
extern N_ALCSPlayer *ambientSeqPlayer;
extern OSMesgQueue animCtrlQueue;
extern OSMesg animCtrlMesgBuf;

void n_alEvtqPostEvent(ALEventQueue *evtq, N_ALEvent *evt, ALMicroTime delta);
void n_alCSPSetMessageQ(N_ALCSPlayer *player, OSMesgQueue *queue);
void alSurround_ReverbSetup(s32 index, s32 arg1);
void amCreateAudioMgr(ALSynConfig *c, OSPri pri, OSSched *audSched);
void amGo(void);
void amVibratoInit(void);
ALMicroTime amInitOsc(void **oscState, f32 *initVal, u8 oscType, u8 oscRate, u8 oscDepth, u8 oscDelay);
ALMicroTime amUpdateOsc(void *oscState, f32 *updateVal);
void amStopOsc(void *oscState);
void gsSndpNew(GsSndpConfig *config);

void amPatchSeqFile(ALSeqFile *file, u8 *base);
void amPatchBankFile(ALBankFile *file, u8 *table);
void amPatchBank(ALBank *bank, s32 offset, s32 table);
void amPatchInstrument(ALInstrument *inst, s32 offset, s32 table);
void amPatchSound(ALSound *sound, s32 offset, s32 table);
void amPatchWaveTable(ALWaveTable *wave, s32 offset, s32 table);
void amSeqPlayerSetBank(N_ALCSPlayer *seqp, ALBank *bank);
N_ALCSPlayer *amCreateSeqPlayer(s32 maxVoices, s32 maxEvents);

// libultra's alSeqFileNew.
void amPatchSeqFile(ALSeqFile *file, u8 *base) {
    s32 offset = (s32) base;
    s32 i;

    for (i = 0; i < file->seqCount; i++) {
        file->seqArray[i].offset = file->seqArray[i].offset + offset;
    }
}

// libultra's alBnkfNew.
void amPatchBankFile(ALBankFile *file, u8 *table) {
    s32 offset = (s32) file;
    s32 woffset = (s32) table;
    s32 i;

    if (file->revision != AL_BANK_VERSION) {
        return;
    }
    for (i = 0; i < file->bankCount; i++) {
        file->bankArray[i] = (ALBank *) ((u8 *) file->bankArray[i] + offset);
        if (file->bankArray[i]) {
            amPatchBank(file->bankArray[i], offset, woffset);
        }
    }
}

// libultra's _bnkfPatchBank.
void amPatchBank(ALBank *bank, s32 offset, s32 table) {
    s32 i;

    if (bank->flags) {
        return;
    }
    bank->flags = 1;
    if (bank->percussion) {
        bank->percussion = (ALInstrument *) ((u8 *) bank->percussion + offset);
        amPatchInstrument(bank->percussion, offset, table);
    }
    for (i = 0; i < bank->instCount; i++) {
        bank->instArray[i] = (ALInstrument *) ((u8 *) bank->instArray[i] + offset);
        if (bank->instArray[i]) {
            amPatchInstrument(bank->instArray[i], offset, table);
        }
    }
}

// libultra's _bnkfPatchInst.
void amPatchInstrument(ALInstrument *inst, s32 offset, s32 table) {
    s32 i;

    if (inst->flags) {
        return;
    }
    inst->flags = 1;
    for (i = 0; i < inst->soundCount; i++) {
        inst->soundArray[i] = (ALSound *) ((u8 *) inst->soundArray[i] + offset);
        amPatchSound(inst->soundArray[i], offset, table);
    }
}

// libultra's _bnkfPatchSound.
void amPatchSound(ALSound *sound, s32 offset, s32 table) {
    if (sound->flags) {
        return;
    }
    sound->flags = 1;
    sound->envelope = (ALEnvelope *) ((u8 *) sound->envelope + offset);
    sound->keyMap = (ALKeyMap *) ((u8 *) sound->keyMap + offset);
    sound->wavetable = (ALWaveTable *) ((u8 *) sound->wavetable + offset);
    amPatchWaveTable(sound->wavetable, offset, table);
}

// libultra's _bnkfPatchWaveTable.
void amPatchWaveTable(ALWaveTable *wave, s32 offset, s32 table) {
    if (wave->flags) {
        return;
    }
    wave->flags = 1;
    wave->base += table;
    if (wave->type == AL_ADPCM_WAVE) {
        wave->waveInfo.adpcmWave.book = (ALADPCMBook *) ((u8 *) wave->waveInfo.adpcmWave.book + offset);
        if (wave->waveInfo.adpcmWave.loop) {
            wave->waveInfo.adpcmWave.loop = (ALADPCMloop *) ((u8 *) wave->waveInfo.adpcmWave.loop + offset);
        }
    } else if (wave->type == AL_RAW16_WAVE) {
        if (wave->waveInfo.rawWave.loop) {
            wave->waveInfo.rawWave.loop = (ALRawLoop *) ((u8 *) wave->waveInfo.rawWave.loop + offset);
        }
    }
}

// libultra's alCSPSetBank for the n_audio player.
void amSeqPlayerSetBank(N_ALCSPlayer *seqp, ALBank *bank) {
    N_ALEvent evt;

    evt.type = AL_SEQP_BANK_EVT;
    evt.msg.spbank.bank = bank;
    n_alEvtqPostEvent(&seqp->evtq, &evt, 0);
}

/**
 * Load the sound and sequence banks, then start the audio manager and its players.
 * Official Name: amInit
 */
void amInit(OSSched *sched) {
    ALSynConfig synConfig;
    s32 i;
    s32 seqFileSize;
    s32 *audioTable;
    u32 maxSeqLen;
    GsSndpConfig sndConfig;

    maxSeqLen = 0;
    tuneCSeqp = &tuneCSeqs;
    alHeapInit(&hp, audioHeap, AUDIO_HEAP_SIZE);

    audioTable = (s32 *) piRomLoad(ASSET_AUDIO_TABLE);
    sfxBankPtr = (ALBankFile *) mmAlloc(audioTable[AUDIO_SFX_BANK_END] - audioTable[AUDIO_SFX_BANK], COLOUR_TAG_CYAN);
    piRomLoadSection(ASSET_AUDIO, sfxBankPtr, audioTable[AUDIO_SFX_BANK],
                     audioTable[AUDIO_SFX_BANK_END] - audioTable[AUDIO_SFX_BANK]);
    amPatchBankFile(sfxBankPtr, piRomGetSectionPtr(ASSET_AUDIO, audioTable[AUDIO_SFX_BANK_END]));

    sfxIndexSize = audioTable[AUDIO_SFX_INDEX_END] - audioTable[AUDIO_SFX_INDEX];
    sfxIndex = (SoundData *) mmAlloc(sfxIndexSize, COLOUR_TAG_CYAN);
    piRomLoadSection(ASSET_AUDIO, sfxIndex, audioTable[AUDIO_SFX_INDEX], sfxIndexSize);
    maxSound = sfxIndexSize / sizeof(SoundData);

    seqIndexSize = audioTable[AUDIO_SFX_INDEX] - audioTable[AUDIO_SEQ_INDEX];
    seqIndex = (MusicData *) mmAlloc(seqIndexSize, COLOUR_TAG_CYAN);
    piRomLoadSection(ASSET_AUDIO, seqIndex, audioTable[AUDIO_SEQ_INDEX], seqIndexSize);
    maxSequence = seqIndexSize / sizeof(MusicData);

    seqBankPtr = (ALBankFile *) mmAlloc(audioTable[AUDIO_SEQ_BANK_END], COLOUR_TAG_CYAN);
    piRomLoadSection(ASSET_AUDIO, seqBankPtr, 0, audioTable[AUDIO_SEQ_BANK_END]);
    amPatchBankFile(seqBankPtr, piRomGetSectionPtr(ASSET_AUDIO, audioTable[AUDIO_SEQ_BANK_END]));

    // Read the header first to get the size of the full sequence table.
    seqFile = (ALSeqFile *) alHeapAlloc(&hp, 1, 4);
    piRomLoadSection(ASSET_AUDIO, seqFile, audioTable[AUDIO_SEQUENCES], 4);
    seqFileSize = seqFile->seqCount * sizeof(ALSeqData) + 4;
    seqFile = (ALSeqFile *) mmAlloc(seqFileSize, COLOUR_TAG_CYAN);
    piRomLoadSection(ASSET_AUDIO, seqFile, audioTable[AUDIO_SEQUENCES], seqFileSize);
    amPatchSeqFile(seqFile, piRomGetSectionPtr(ASSET_AUDIO, audioTable[AUDIO_SEQUENCES]));
    seqLen = (u32 *) mmAlloc(seqFile->seqCount * sizeof(u32), COLOUR_TAG_CYAN);
    for (i = 0; i < seqFile->seqCount; i++) {
        seqLen[i] = seqFile->seqArray[i].len;
        if (seqLen[i] & 1) {
            seqLen[i]++;
        }
        if (maxSeqLen < seqLen[i]) {
            maxSeqLen = seqLen[i];
        }
    }

    synConfig.maxVVoices = 44;
    synConfig.maxPVoices = 40;
    synConfig.maxUpdates = 128;
    synConfig.dmaproc = NULL;
    synConfig.fxType[0] = AL_FX_CUSTOM;
    synConfig.maxFXbusses = 1;
    synConfig.outputRate = 0;
    synConfig.heap = &hp;
    amCreateAudioMgr(&synConfig, 12, sched);

    tuneSeqPlayer = amCreateSeqPlayer(32, 150);
    ambientSeqPlayer = amCreateSeqPlayer(16, 50);

    sndConfig.maxEvents = 200;
    sndConfig.maxSounds = 32;
    sndConfig.maxSystemSoundChannels = 16;
    sndConfig.unk10 = 5;
    sndConfig.heap = &hp;
    gsSndpNew(&sndConfig);

    amGo();
    amSetMuteMode(VOLUME_NORMAL);
    mmFree(audioTable);
    amVibratoInit();
    alSurround_OutputType(4);
    alSurround_ReverbSetup(0, 3);
    osCreateMesgQueue(&animCtrlQueue, &animCtrlMesgBuf, 1);
    n_alCSPSetMessageQ(tuneSeqPlayer, &animCtrlQueue);
}

N_ALCSPlayer *amCreateSeqPlayer(s32 maxVoices, s32 maxEvents) {
    N_ALCSPlayer *seqp;
    SeqPlayerConfig seqpConfig;

    seqpConfig.config.maxVoices = maxVoices;
    seqpConfig.config.maxEvents = maxEvents;
    seqpConfig.maxVoices = maxVoices;
    seqpConfig.config.maxChannels = AUDIO_CHANNELS;
    seqpConfig.config.heap = &hp;
    seqpConfig.config.initOsc = amInitOsc;
    seqpConfig.config.stopOsc = amStopOsc;
    seqpConfig.config.updateOsc = amUpdateOsc;
    seqp = (N_ALCSPlayer *) alHeapAlloc(&hp, 1, sizeof(N_ALCSPlayer));
    n_alCSPNew(seqp, &seqpConfig.config);
    amSeqPlayerSetBank(seqp, seqBankPtr->bankArray[0]);
    return seqp;
}
