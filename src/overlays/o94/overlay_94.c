// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainGetAnimGroup rl_mainGetAnimGroup
#define mainGetGameFlag rl_mainGetGameFlag
#define animseqPause rl_animseqPause
#define animseqPlay rl_animseqPlay
#define animseqStartPath rl_animseqStartPath
#define animseqStopPath rl_animseqStopPath
#define animseqHoldPath rl_animseqHoldPath
#define animseqSetupGroup rl_animseqSetupGroup

#include "common.h"
#include "objects.h"

typedef enum FlagTriggerAction {
    FLAGTRIGGER_PAUSE,
    FLAGTRIGGER_PLAY,
    FLAGTRIGGER_START_PATH,
    FLAGTRIGGER_STOP_PATH,
    FLAGTRIGGER_HOLD_PATH,
    FLAGTRIGGER_SETUP_GROUP
} FlagTriggerAction;

typedef struct FlagTriggerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 flag;
    /* 0x0B */ u8 target;
    /* 0x0C */ u8 action;
    /* 0x0D */ s8 animGroup;
} FlagTriggerEntry;

// Stored in the object from field 0x88.
typedef struct FlagTrigger {
    /* 0x00 */ s16 flag;      // -1 once the action has run
    /* 0x02 */ s16 animGroup; // Group that must be active
    /* 0x04 */ s16 target;    // Path or animation group, depending on the action
    /* 0x06 */ u16 action;
} FlagTrigger;

s32 mainGetAnimGroup(void);
s32 mainGetGameFlag(s32 flag);
void animseqPause(void);
void animseqPlay(void);
void animseqStartPath(u8 pathId);
void animseqStopPath(u8 pathId);
void animseqHoldPath(u8 pathId);
void animseqSetupGroup(s32 group);

void flagtriggerInit(Object *obj, FlagTriggerEntry *entry) {
    FlagTrigger *trigger;

    trigger = (FlagTrigger *) &obj->unk88;
    trigger->flag = entry->flag;
    trigger->animGroup = entry->animGroup;
    trigger->target = entry->target;
    trigger->action = entry->action;
}

void flagtriggerControl(Object *obj, s32 updateRate) {
    FlagTrigger *trigger;

    trigger = (FlagTrigger *) &obj->unk88;
    if (trigger->flag >= 0 && mainGetAnimGroup() == trigger->animGroup && mainGetGameFlag(trigger->flag)) {
        switch (trigger->action) {
            case FLAGTRIGGER_PAUSE:
                animseqPause();
                break;
            case FLAGTRIGGER_PLAY:
                animseqPlay();
                break;
            case FLAGTRIGGER_START_PATH:
                animseqStartPath(trigger->target);
                break;
            case FLAGTRIGGER_STOP_PATH:
                animseqStopPath(trigger->target);
                break;
            case FLAGTRIGGER_HOLD_PATH:
                animseqHoldPath(trigger->target);
                break;
            case FLAGTRIGGER_SETUP_GROUP:
                animseqSetupGroup(trigger->target);
                break;
        }
        trigger->flag = -1;
    }
}
