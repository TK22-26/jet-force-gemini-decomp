#include "gsSnd.h"
#include "common.h"
#include "audio_manager_1050.h"
#include "PR/n_libaudio.h"

extern void osSyncPrintf(const char *fmt, ...);
extern u32 globalVolume;
extern SoundPlayer *gSoundPlayerPtr;
extern ALSoundStateLists gSoundStateLists;
extern u16 *gSoundGroupVolume;
extern s16 D_800A95B4_AA1B4;

ALMicroTime gsSndpProcessEvents(void *client);
void gsSndpApplySoundEvent(ALSndpEvent *event);
void gsSndpRemoveQueuedEvents(ALEventQueue *queue, ALSoundState *state, u16 mask);
void gsSndpFreeSoundState(ALSoundState *state);

typedef struct {
    u32 maxSounds;
    s32 maxEvents;
    s32 maxChannels;
    ALHeap *heap;
    u16 groupCount;
} GsSndConfig;

void gsSndpNew(GsSndConfig *config) {
    u32 i;
    void *memory;
    N_ALEvent event;

    gSoundPlayerPtr->maxSystemSoundChannels = config->maxChannels;
    gSoundPlayerPtr->maxActiveSounds = config->maxChannels;
    gSoundPlayerPtr->lastSoundState = NULL;
    gSoundPlayerPtr->frameTime = 16000;
    memory = alHeapAlloc(config->heap, 1, config->maxSounds * sizeof(ALSoundState));
    gSoundPlayerPtr->soundStatesArray = memory;
    memory = alHeapAlloc(config->heap, 1, config->maxEvents * sizeof(N_ALEventListItem));
    n_alEvtqNew(&gSoundPlayerPtr->evtq, memory, config->maxEvents);
    gSoundStateLists.freeHead = gSoundPlayerPtr->soundStatesArray;
    for (i = 1; i < config->maxSounds; i++) {
        ALSoundState *states = gSoundPlayerPtr->soundStatesArray;
        alLink((ALLink *) &states[i], (ALLink *) &states[i - 1]);
    }
    gSoundGroupVolume = alHeapAlloc(config->heap, sizeof(u16), config->groupCount);
    for (i = 0; i < config->groupCount; i++) {
        gSoundGroupVolume[i] = 0x7FFF;
    }
    gSoundPlayerPtr->node.next = NULL;
    gSoundPlayerPtr->node.handler = gsSndpProcessEvents;
    gSoundPlayerPtr->node.clientData = gSoundPlayerPtr;
    n_alSynAddSndPlayer(&gSoundPlayerPtr->node);
    event.type = AL_SNDP_API_EVT;
    n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, &event, gSoundPlayerPtr->frameTime);
    gSoundPlayerPtr->nextDelta = n_alEvtqNextEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &gSoundPlayerPtr->nextEvent);
}

ALMicroTime gsSndpProcessEvents(void *client) {
    SoundPlayer *player = client;
    N_ALEvent event;

    do {
        switch (player->nextEvent.type) {
            case AL_SNDP_API_EVT:
                event.type = AL_SNDP_API_EVT;
                n_alEvtqPostEvent(&player->evtq, &event, player->frameTime);
                break;
            default:
                gsSndpApplySoundEvent((ALSndpEvent *) &player->nextEvent);
                break;
        }
        player->nextDelta = n_alEvtqNextEvent(&player->evtq, (N_ALEvent *) &player->nextEvent);
    } while (!player->nextDelta);
    player->curTime += player->nextDelta;
    return player->nextDelta;
}

void gsSndpEndSound(ALSoundState *state);
void gsSndpQueuePitchSlide(ALSoundState *state);
u16 getSoundStateCounts(u16 *numFree, u16 *numAllocated);

#define VOICE(s) ((N_ALVoice *) &(s)->voice)
#define POST_EVENT(e, t) n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) (e), (t))
#define GROUP_VOLUME(s, sound, map) \
    ((s16) gSoundGroupVolume[SOUND_PARAM_GROUP(map)] * ((s)->envVolume * (s)->volume * (sound)->sampleVolume / (127 * 127)) / 32767)

/* Apply an event to the current sound and, for shared parameters, the rest of its sequence. */
void gsSndpApplySoundEvent(ALSndpEvent *event) {
    ALVoiceConfig config;
    ALSound *sound;
    ALKeyMap *map;
    u8 voicePan;
    ALSndpEvent pending;
    ALSndpEvent copy;
    ALMicroTime time;
    s32 fxmix;
    u32 volume;
    s32 pan;
    s32 full;
    s32 single;
    s32 done = TRUE;
    s32 allocated = FALSE;
    ALSoundState *state = NULL;
    ALSoundState *next = NULL;
    u16 numFree;
    u16 numAllocated;

    do {
        if (next != NULL) {
            copy.common.state = state;
            copy.common.type = event->common.type;
            copy.common.param = event->common.param;
            event = &copy;
        }
        state = event->common.state;
        sound = state->sound;
        if (sound == NULL) {
            getSoundStateCounts(&numFree, &numAllocated);
            osSyncPrintf("Bad soundState: voices =%d, states free =%d, states busy =%d, type %d data %x\n",
                         D_800A95B4_AA1B4, numFree, numAllocated, event->common.type, event->common.param);
            return;
        }
        map = sound->keyMap;
        next = state->next;
        switch (event->common.type) {
            case AL_SNDP_PLAY_EVT:
                if (state->state != SOUND_STATE_INIT && state->state != SOUND_STATE_WAIT_VOICE) {
                    return;
                }
                if (state->state == SOUND_STATE_PLAYING) {
                    osSyncPrintf("playing a playing sound\n");
                }
                config.fxBus = 0;
                config.priority = state->priority;
                config.unityPitch = 0;
                full = D_800A95B4_AA1B4 >= gSoundPlayerPtr->maxActiveSounds;
                if (!full || (state->flags & SOUND_FLAG_RETRIGGER)) {
                    allocated = n_alSynAllocVoice(VOICE(state), &config);
                }
                if (!allocated) {
                    if ((state->flags & (SOUND_FLAG_RETRIGGER | SOUND_FLAG_LOOPED)) || state->retries > 0) {
                        state->state = SOUND_STATE_WAIT_VOICE;
                        state->retries--;
                        POST_EVENT(event, 33333);
                    } else if (full) {
                        ALSoundState *victim = gSoundStateLists.allocTail;
                        ALSndpEvent end;
                        do {
                            if (victim->priority <= state->priority &&
                                !(victim->flags & (SOUND_FLAG_RETRIGGER | SOUND_FLAG_LOOPED)) &&
                                (victim->flags & SOUND_FLAG_PLAYING) && victim->state != SOUND_STATE_PREEMPT) {
                                full = FALSE;
                                end.common.type = AL_SNDP_END_EVT;
                                end.common.state = victim;
                                victim->state = SOUND_STATE_PREEMPT;
                                POST_EVENT(&end, 1000);
                                n_alSynSetVol(VOICE(victim), 0, 1000);
                            }
                            victim = victim->prev;
                        } while (full && victim != NULL);
                        if (!full) {
                            state->retries = 2;
                            POST_EVENT(event, 1001);
                        } else {
                            gsSndpEndSound(state);
                        }
                    } else {
                        gsSndpEndSound(state);
                    }
                    return;
                }
                state->flags |= SOUND_FLAG_PLAYING;
                state->envVolume = sound->envelope->attackVolume;
                time = sound->envelope->attackTime / state->pitch / state->slideMult;
                state->envEnd = gSoundPlayerPtr->curTime + time;
                volume = MAX(0, GROUP_VOLUME(state, sound, map) - 1);
                volume = (volume * globalVolume) >> 8;
                pan = state->pan + sound->samplePan - 64;
                voicePan = MIN(MAX(pan, 0), 127);
                fxmix = (state->fxmix & 0x7F) + SOUND_PARAM_FXMIX(map) * 8;
                fxmix = MIN(127, MAX(0, fxmix));
                fxmix |= state->fxmix & 0x80;
                n_alSynStartVoiceParams(VOICE(state), sound->wavetable, state->pitch * state->slideMult, volume,
                                        voicePan, fxmix, 0, 0.0f, 0, time);
                state->state = SOUND_STATE_PLAYING;
                D_800A95B4_AA1B4++;
                if (!(state->flags & SOUND_FLAG_LOOPED)) {
                    if (time == 0) {
                        state->envVolume = sound->envelope->decayVolume;
                        volume = MAX(0, GROUP_VOLUME(state, sound, map) - 1);
                        volume = (volume * globalVolume) >> 8;
                        time = sound->envelope->decayTime / state->slideMult / state->pitch;
                        state->envEnd = gSoundPlayerPtr->curTime + time;
                        n_alSynSetVol(VOICE(state), volume, time);
                        pending.common.type = AL_SNDP_RELEASE_EVT;
                        pending.common.state = state;
                        POST_EVENT(&pending, time);
                        if (state->flags & SOUND_FLAG_PITCH_SLIDE) {
                            gsSndpQueuePitchSlide(state);
                        }
                    } else {
                        pending.common.type = AL_SNDP_DECAY_EVT;
                        pending.common.state = state;
                        time = sound->envelope->attackTime / state->pitch / state->slideMult;
                        POST_EVENT(&pending, time);
                    }
                }
                break;
            case AL_SNDP_RELEASE_EVT:
            case AL_SNDP_STOP_EVT:
            case AL_SNDP_RELEASE_NEXT_EVT:
                if (event->common.type != AL_SNDP_RELEASE_NEXT_EVT || (state->flags & SOUND_FLAG_LOOPED)) {
                    switch (state->state) {
                        case SOUND_STATE_PLAYING:
                            gsSndpRemoveQueuedEvents(&gSoundPlayerPtr->evtq, state, AL_SNDP_DECAY_EVT);
                            time = sound->envelope->releaseTime / state->slideMult / state->pitch;
                            n_alSynSetVol(VOICE(state), 0, time);
                            if (time != 0) {
                                pending.common.type = AL_SNDP_END_EVT;
                                pending.common.state = state;
                                POST_EVENT(&pending, time);
                                state->state = SOUND_STATE_STOPPING;
                            } else {
                                gsSndpEndSound(state);
                            }
                            break;
                        case SOUND_STATE_WAIT_VOICE:
                        case SOUND_STATE_INIT:
                            gsSndpEndSound(state);
                            break;
                        default:
                            break;
                    }
                    if (event->common.type == AL_SNDP_RELEASE_EVT) {
                        event->common.type = AL_SNDP_RELEASE_NEXT_EVT;
                    }
                }
                break;
            case AL_SNDP_PAN_EVT:
                state->pan = event->common.param;
                if (state->state == SOUND_STATE_PLAYING) {
                    pan = state->pan + sound->samplePan - 64;
                    voicePan = MIN(MAX(pan, 0), 127);
                    n_alSynSetPan(VOICE(state), voicePan);
                }
                break;
            case AL_SNDP_PITCH_EVT:
                state->pitch = *(f32 *) &event->common.param;
                if (state->state == SOUND_STATE_PLAYING) {
                    n_alSynSetPitch(VOICE(state), state->pitch * state->slideMult);
                    if (state->flags & SOUND_FLAG_PITCH_SLIDE) {
                        gsSndpQueuePitchSlide(state);
                    }
                }
                break;
            case AL_SNDP_FX_EVT:
                state->fxmix = event->common.param;
                if (state->state == SOUND_STATE_PLAYING) {
                    fxmix = (state->fxmix & 0x7F) + SOUND_PARAM_FXMIX(map) * 8;
                    fxmix = MIN(127, MAX(0, fxmix));
                    fxmix |= state->fxmix & 0x80;
                    n_alSynSetFXMix(VOICE(state), fxmix);
                }
                break;
            case AL_SNDP_VOL_EVT:
                state->volume = event->common.param;
                if (state->state == SOUND_STATE_PLAYING) {
                    volume = MAX(0, GROUP_VOLUME(state, sound, map) - 1);
                    volume = (volume * globalVolume) >> 8;
                    n_alSynSetVol(VOICE(state), volume, MAX(1000, state->envEnd - gSoundPlayerPtr->curTime));
                }
                break;
            case AL_SNDP_GROUP_VOL_EVT:
                if (state->state == SOUND_STATE_PLAYING) {
                    time = sound->envelope->releaseTime / state->slideMult / state->pitch;
                    volume = MAX(0, GROUP_VOLUME(state, sound, map) - 1);
                    volume = (volume * globalVolume) >> 8;
                    n_alSynSetVol(VOICE(state), volume, time);
                }
                break;
            case AL_SNDP_DECAY_EVT:
                if (!(state->flags & SOUND_FLAG_LOOPED)) {
                    state->envVolume = sound->envelope->decayVolume;
                    volume = MAX(0, GROUP_VOLUME(state, sound, map) - 1);
                    volume = (volume * globalVolume) >> 8;
                    time = sound->envelope->decayTime / state->slideMult / state->pitch;
                    state->envEnd = gSoundPlayerPtr->curTime + time;
                    n_alSynSetVol(VOICE(state), volume, time);
                    pending.common.type = AL_SNDP_RELEASE_EVT;
                    pending.common.state = state;
                    POST_EVENT(&pending, time);
                    if (state->flags & SOUND_FLAG_PITCH_SLIDE) {
                        gsSndpQueuePitchSlide(state);
                    }
                }
                break;
            case AL_SNDP_END_EVT:
                gsSndpEndSound(state);
                break;
            case AL_SNDP_RETRIGGER_EVT:
                if (state->flags & SOUND_FLAG_RETRIGGER) {
                    void *result = ad_sndp_play(event->retrigger.bank, event->retrigger.soundIndex, state->volume,
                                                state->pan, state->pitch, state->fxmix, (void **) state->userHandle);
                }
                break;
            default:
                osSyncPrintf("Nonsense sndp event\n");
                break;
        }
        single = event->common.type & (AL_SNDP_PLAY_EVT | AL_SNDP_PITCH_EVT | AL_SNDP_DECAY_EVT |
                                       AL_SNDP_END_EVT | AL_SNDP_RETRIGGER_EVT);
        if ((state = next) != NULL && !single) {
            done = state->flags & SOUND_FLAG_FINAL_IN_SEQUENCE;
        }
    } while (!done && state != NULL && !single);
}

void gsSndpEndSound(ALSoundState *state) {
    if (state->flags & SOUND_FLAG_PLAYING) {
        n_alSynStopVoice((N_ALVoice *) &state->voice);
        n_alSynFreeVoice((N_ALVoice *) &state->voice);
    }
    gsSndpFreeSoundState(state);
    gsSndpRemoveQueuedEvents(&gSoundPlayerPtr->evtq, state, 0xFFFF);
}

void gsSndpQueuePitchSlide(ALSoundState *state) {
    ALSndpEvent event;
    f32 pitch = alCents2Ratio(SOUND_PARAM_PITCH_SLIDE_RATE(state->sound->keyMap)) * state->pitch;

    event.common.type = AL_SNDP_PITCH_EVT;
    event.common.state = state;
    event.common.param = *(s32 *) &pitch;
    n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &event, 33333);
}

void gsSndpRemoveQueuedEvents(ALEventQueue *queue, ALSoundState *state, u16 mask) {
    ALLink *link;
    ALLink *next;
    ALEventListItem *item;
    ALEventListItem *following;
    ALSndpEvent *event;
    OSIntMask saved = osSetIntMask(OS_IM_NONE);

    link = queue->allocList.next;
    while (link != NULL) {
        next = link->next;
        item = (ALEventListItem *) link;
        following = (ALEventListItem *) next;
        event = (ALSndpEvent *) &item->evt;
        if (event->common.state == state && (event->common.type & mask)) {
            if (following != NULL) {
                following->delta += item->delta;
            }
            alUnlink(link);
            queue->unkVal--;
            alLink(link, &queue->freeList);
        }
        link = next;
    }
    osSetIntMask(saved);
}

typedef struct ALSoundState *SoundHandle;

/**
 * Takes two pointers as arguments and writes the number of free and allocated sound states to them.
 * Additionally, it counts the number of allocated sound states in reverse order.
 * But why? It should be the same as in the forward order.
 * Official Name: getSoundStateCounts
 */
u16 getSoundStateCounts(u16 *numFree, u16 *numAllocated) {
    OSIntMask mask;
    u16 allocatedCounter;
    u16 freeCounter;
    u16 allocatedRevCounter;
    ALSoundState *allocatedPtr;
    ALSoundState *freePtr;
    ALSoundState *allocatedRevPtr;

    mask = osSetIntMask(OS_IM_NONE);
    allocatedPtr = gSoundStateLists.allocHead;
    freePtr = gSoundStateLists.freeHead;
    allocatedRevPtr = gSoundStateLists.allocTail;

    for (allocatedCounter = 0; allocatedPtr != NULL; allocatedCounter++, allocatedPtr = allocatedPtr->next) {}
    for (freeCounter = 0; freePtr != NULL; freeCounter++, freePtr = freePtr->next) {}
    for (allocatedRevCounter = 0; allocatedRevPtr != NULL;
         allocatedRevCounter++, allocatedRevPtr = allocatedRevPtr->prev) {}

    *numFree = freeCounter;
    *numAllocated = allocatedCounter;

    osSetIntMask(mask);

    return allocatedRevCounter;
}

ALLink *gsSndpAllocSoundState(ALBank *bank, ALSound *sound) {
    ALSoundState *state;
    ALKeyMap *map = sound->keyMap;
    s32 looped;
    OSIntMask saved = osSetIntMask(OS_IM_NONE);

    state = gSoundStateLists.freeHead;
    if (state != NULL) {
        gSoundStateLists.freeHead = state->next;
        alUnlink((ALLink *) state);
        if (gSoundStateLists.allocHead != NULL) {
            state->next = gSoundStateLists.allocHead;
            state->prev = NULL;
            gSoundStateLists.allocHead->prev = state;
            gSoundStateLists.allocHead = state;
        } else {
            state->next = state->prev = NULL;
            gSoundStateLists.allocHead = state;
            gSoundStateLists.allocTail = state;
        }
        osSetIntMask(saved);
        looped = sound->envelope->decayTime == -1;
        state->sound = sound;
        state->priority = looped + 64;
        state->state = SOUND_STATE_INIT;
        state->pitch = 1.0f;
        state->retries = 2;
        state->flags = SOUND_PARAM_FLAGS(map);
        state->userHandle = NULL;
        if (state->flags & SOUND_FLAG_PITCH_SLIDE) {
            state->slideMult = alCents2Ratio(SOUND_PARAM_PITCH(map));
        } else {
            state->slideMult = alCents2Ratio(map->keyBase * 100 + map->detune - 6000);
        }
        if (looped) {
            state->flags |= SOUND_FLAG_LOOPED;
        }
        state->fxmix = 0;
        state->pan = 64;
        state->volume = 0x7FFF;
    } else {
        osSetIntMask(saved);
    }
    return (ALLink *) state;
}

void gsSndpFreeSoundState(ALSoundState *state) {
    if (gSoundStateLists.allocHead == state) {
        gSoundStateLists.allocHead = state->next;
    }
    if (gSoundStateLists.allocTail == state) {
        gSoundStateLists.allocTail = state->prev;
    }
    alUnlink((ALLink *) state);
    if (gSoundStateLists.freeHead != NULL) {
        state->next = gSoundStateLists.freeHead;
        state->prev = NULL;
        gSoundStateLists.freeHead->prev = state;
        gSoundStateLists.freeHead = state;
    } else {
        state->next = state->prev = NULL;
        gSoundStateLists.freeHead = state;
    }
    if (state->flags & SOUND_FLAG_PLAYING) {
        D_800A95B4_AA1B4--;
    }
    state->state = SOUND_STATE_NONE;
    if (state->userHandle != NULL) {
        if (*state->userHandle == state) {
            *state->userHandle = NULL;
        }
        state->userHandle = NULL;
    }
}

/**
 * Sets the priority for voice allocation and for preempting another sound.
 * Official Name: gsSndpSetPriority
 */
void gsSndpSetPriority(ALSoundState *sndp, u8 priority) {
    if (sndp != NULL) {
        sndp->priority = (s16) priority;
    }
}

/**
 * Retrieves the current sound state, refer to the SoundStates enum.
 * Official Name: gsSndpGetState
 */
u8 gsSndpGetState(ALSoundState *sndp) {
    if (sndp != NULL) {
        return sndp->state;
    } else {
        return SOUND_STATE_NONE;
    }
}

void *ad_sndp_play(ALBank *bank, s16 soundID, u16 volume, u8 pan, f32 pitch, u8 fxmix, void **handle) {
    ALSoundState *state;
    ALSoundState *last = NULL;
    ALKeyMap *map;
    ALSound *sound;
    s16 retriggerID = 0;
    ALMicroTime retriggerTime;
    ALMicroTime duration;
    ALMicroTime elapsed = 0;
    s32 adjustedPan;

    if (soundID != 0) {
        do {
            sound = bank->instArray[0]->soundArray[soundID - 1];
            state = (ALSoundState *) gsSndpAllocSoundState(bank, sound);
            if (state != NULL) {
                ALSndpEvent event;
                gSoundPlayerPtr->lastSoundState = state;
                event.common.type = AL_SNDP_PLAY_EVT;
                event.common.state = state;
                adjustedPan = pan + state->pan - 64;
                if (adjustedPan > 127) {
                    adjustedPan = 127;
                } else if (adjustedPan < 0) {
                    adjustedPan = 0;
                }
                state->pan = adjustedPan;
                state->volume = (u32) (volume * state->volume) >> 15;
                state->pitch *= pitch;
                state->fxmix = fxmix;
                duration = SOUND_PARAM_DURATION(sound->keyMap);
                if (state->flags & SOUND_FLAG_RETRIGGER) {
                    state->flags &= ~SOUND_FLAG_RETRIGGER;
                    n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &event, elapsed + 1);
                    retriggerTime = duration + 1;
                    retriggerID = soundID;
                } else {
                    n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &event, duration + 1);
                }
                last = state;
            } else {
                osSyncPrintf("Sound state allocate failed - sndId %d\n", soundID);
            }
            /* On allocation failure the original still adds duration before leaving the loop. */
            elapsed += duration;
            map = sound->keyMap;
            soundID = SOUND_PARAM_NEXT_SOUND(map);
        } while (soundID != 0 && state != NULL);
        if (last != NULL) {
            last->flags |= SOUND_FLAG_FINAL_IN_SEQUENCE;
            last->userHandle = (ALSoundState **) handle;
            if (retriggerID != 0) {
                ALSndpEvent retrigger;
                last->flags |= SOUND_FLAG_RETRIGGER;
                retrigger.retrigger.type = AL_SNDP_RETRIGGER_EVT;
                retrigger.retrigger.state = last;
                retrigger.retrigger.soundIndex = retriggerID;
                retrigger.retrigger.bank = bank;
                n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &retrigger, retriggerTime);
            }
        }
    }
    if (handle != NULL) {
        *handle = last;
    }
    return last;
}

typedef struct unk800DC6BC_40 {
    ALLink node;
    u8 pad0C[0x38];
} unk800DC6BC_40;
typedef struct unk800DC6BC {
    ALPlayer node;
    ALEventQueue evtq;
    ALEvent nextEvent;
    ALSynth *drvr;
    u32 unk3C;
    unk800DC6BC_40 *unk40;
    s32 soundChannelsMax;
    s32 soundChannels;
    s32 frameTime;
    ALMicroTime nextDelta;
    ALMicroTime curTime;
} unk800DC6BC; // ALSndPlayer

extern const char D_800B002C[];

void gsSndpStop(ALSoundState *state) {
    ALEvent alEvent;

    alEvent.type = AL_SNDP_STOP_EVT;
    alEvent.msg.sndpevent.soundState = state;
    if (state != NULL) {
        alEvent.msg.sndpevent.soundState->flags &= ~AL_SNDP_PITCH_EVT;
        n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &alEvent, 0);
    } else {
        osSyncPrintf("WARNING: Attempt to stop NULL sound aborted\n");
    }
}

void sndp_stop_with_flags(u8 event) {
    OSIntMask mask;
    ALEvent evt;
    ALSoundState *queue;

    mask = osSetIntMask(OS_IM_NONE);
    queue = gSoundStateLists.allocHead;
    while (queue != NULL) {
        evt.type = AL_SNDP_STOP_EVT;
        evt.msg.sndpevent.soundState = queue;
        if ((queue->flags & event) == event) {
            evt.msg.sndpevent.soundState->flags &= ~AL_SNDP_PITCH_EVT;
            n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &evt, 0);
        }
        queue = queue->next;
    }
    osSetIntMask(mask);
}

/**
 * Stops all sounds from playing.
 * Official Name: gsSndpStopAll
 */
void gsSndpStopAll(void) {
    sndp_stop_with_flags(SOUND_FLAG_FINAL_IN_SEQUENCE);
}

/**
 * Stops all retriggered sounds from playing.
 * Official Name: gsSndpStopAllRetrigger
 */
void gsSndpStopAllRetrigger(void) {
    sndp_stop_with_flags(SOUND_FLAG_FINAL_IN_SEQUENCE | SOUND_FLAG_RETRIGGER);
}

/**
 * Stops all looped sounds from playing.
 * Official Name: gsSndpStopAllLooped
 */
void gsSndpStopAllLooped(void) {
    sndp_stop_with_flags(SOUND_FLAG_FINAL_IN_SEQUENCE | SOUND_FLAG_LOOPED);
}

/**
 * Send a message to the sound player to update an existing property of the sound entry.
 * Official Name: gsSndpSetParam
 */
void gsSndpSetParam(SoundHandle soundMask, s16 type, u32 paramValue) {
    ALSndpEvent evt;
    evt.common.type = type;
    evt.common.state = soundMask;
    evt.common.param = paramValue;
    if (soundMask != NULL) {
        n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &evt, 0);
    } else {
        osSyncPrintf("WARNING: Attempt to modify NULL sound aborted\n");
    }
}

/**
 * Returns the volume level of the channel ID.
 * Official Name: gsSndpGetMasterVolume
 */
u16 gsSndpGetMasterVolume(u8 groupID) {
    return gSoundGroupVolume[groupID];
}

void gsSndpSetMasterVolume(u8 groupID, u16 volume) {
    OSIntMask mask;
    ALSoundState *state;
    UNUSED s32 i; // Set but never used
    ALSndpEvent evt;

    mask = osSetIntMask(OS_IM_NONE);
    state = gSoundStateLists.allocHead;
    gSoundGroupVolume[groupID] = volume;

    for (i = 0; state != NULL;) {
        if (SOUND_PARAM_GROUP(state->sound->keyMap) == groupID) {
            evt.common.type = AL_SNDP_GROUP_VOL_EVT;
            evt.common.state = state;
            n_alEvtqPostEvent(&gSoundPlayerPtr->evtq, (N_ALEvent *) &evt, 0);
        }
        i++, state = state->next;
    }

    osSetIntMask(mask);
}

void gsSndpSetGlobalVolume(u32 volume) {
    if (volume > 0x100) {
        volume = 0x100;
    }
    globalVolume = volume;
}

u32 gsSndpGetGlobalVolume(void) {
    return globalVolume;
}

void gsSndpLimitVoices(s32 arg0) {
    if (gSoundPlayerPtr->maxSystemSoundChannels >= arg0) {
        gSoundPlayerPtr->maxActiveSounds = arg0;
    } else {
        gSoundPlayerPtr->maxActiveSounds = gSoundPlayerPtr->maxSystemSoundChannels;
    }
}
