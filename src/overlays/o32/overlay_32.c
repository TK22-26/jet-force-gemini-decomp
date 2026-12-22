// RunLink resolves these imports on load. Keep the original header prototypes.
#define objAnimSetMove rl_objAnimSetMove
#define hitInitObjectHit rl_hitInitObjectHit
#define modGenAnimMatrices rl_modGenAnimMatrices
#define objFreeObject rl_objFreeObject
#define mathRnd rl_mathRnd
#define objGetPlayerNo rl_objGetPlayerNo
#define Arctanf rl_Arctanf
#define joyGetPressed rl_joyGetPressed
#define mainPauseDisable rl_mainPauseDisable
#define objAnimDframe rl_objAnimDframe
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define hinttextStart rl_hinttextStart
#define hinttextActive rl_hinttextActive
#define hinttextActiveMagic rl_hinttextActiveMagic
#define amTunePlay rl_amTunePlay
#define hinttextStopMagic rl_hinttextStopMagic
#define amSndPlay rl_amSndPlay
#define hinttextLoadObject rl_hinttextLoadObject
#define setupClearScreen rl_setupClearScreen
#define hinttextStartLevel rl_hinttextStartLevel
#define hinttextTriedToEnd rl_hinttextTriedToEnd
#define hinttextStop rl_hinttextStop
#define Powerf rl_Powerf
#define mathOneFloatPY rl_mathOneFloatPY
#define objMoveXYZ rl_objMoveXYZ
#define lightObject rl_lightObject
#define objAnimTextures rl_objAnimTextures
#define partUpdateTriggers rl_partUpdateTriggers
#define amSndSetXYZ rl_amSndSetXYZ
#define mainGetGame rl_mainGetGame
#define mainGetPlayerCharacter rl_mainGetPlayerCharacter
#define mainGetGameCharacter rl_mainGetGameCharacter
#define mainGetGameFlag rl_mainGetGameFlag
#define mainPlayerHas rl_mainPlayerHas
#define mainAnyoneHas rl_mainAnyoneHas
#define changeLightIntensity rl_changeLightIntensity
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndPlayXYZ rl_amSndPlayXYZ

#include "common.h"
#include "audio.h"
#include "charControl.h"
#include "enums.h"
#include "fx.h"
#include "joy.h"
#include "lights.h"
#include "main.h"
f32 Cosf(s32);
f32 Sinf(s32);
// This unit only matches with an s32 result. math/math.h declares u16.
s32 Arctanf(f32 x, f32 z);
void mathOneFloatPY(Vec3s *rotation, Vec3f *vec);
f32 Powerf(f32 base, s32 exp);
s32 mathRnd(s32 min, s32 max);
#include "models.h"
#include "objects.h"

#define HINT_PAUSE_TIME 10
#ifdef VERSION_pal
extern s8 rl_D_800FE70B;
extern u8 rl_D_800FE70C;
#define HINT_ANIM_STEP(rate) ((rate) * 1.2f)
#else
#define HINT_ANIM_STEP(rate) (rate)
#endif
#define HINT_PLAYER_DISTANCE 80.0f // Where it stands to talk, in front of the player
#define HINT_HIT_READY 256
#define HINT_FULL_TURN_RATE 0x16C

#define OBJECT_HINT_612 612
#define OBJECT_HINT_772 772

#define HINT_TEXT_ANGRY 43
#define HINT_TEXT_ANGRY_772 44

#define SOUND_HINT_MAGIC 250
#define SOUND_HINT_APPEAR 6
#define TUNE_HINT_LEVEL 70

#define PLAYER_STATE_11 11

/* Each state has the move of the same number. */
typedef enum HintState {
    HINT_WANDER,
    HINT_TURN,
    HINT_WAIT,
    HINT_TURN_TO_SPOT,
    HINT_WALK_TO_SPOT,
    HINT_TURN_TO_PLAYER,
    HINT_GREET,
    HINT_GREET_ANGRY,
    HINT_TALK,
    HINT_TALK_ANGRY,
    HINT_ANGRY,
    HINT_BECKON,
    HINT_WAVE,
    HINT_MAGIC,
    HINT_MAGIC_LEVEL,
    HINT_AIMED_AT,
    HINT_HIT_FRONT,
    HINT_HIT_BACK,
    HINT_SPECIAL,
    HINT_LISTEN_ANGRY,
    HINT_NUM_MOVES
} HintState;

/* Size: 0xC bytes */
typedef struct HintMove {
    /* 0x00 */ s16 exists;
    /* 0x02 */ s16 anim;
    /* 0x04 */ f32 animSpeed;
    /* 0x08 */ f32 speed;
} HintMove;

/* Size: 0x38 bytes */
typedef struct HintDef {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ s16 yaw; // Of the model
    /* 0x04 */ HintMove *moves;
    /* 0x08 */ s16 *sounds; // Pairs: first sound ID, number of consecutive sounds to pick from
    /* 0x0C */ s8 *hitSides;
    /* 0x10 */ f32 magicSoundFrame;
    /* 0x14 */ f32 magicFrame;
    /* 0x18 */ f32 magicStart;
    /* 0x1C */ f32 magicEnd;
    /* 0x20 */ u16 magicFlags;
    /* 0x22 */ s16 magicDistance;
    /* 0x24 */ f32 levelFrame;
    /* 0x28 */ f32 levelStart;
    /* 0x2C */ f32 levelEnd;
    /* 0x30 */ s32 levelFlags;
    /* 0x34 */ s32 idleFlags;
} HintDef;

typedef struct HintEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 flags;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 radius;
    /* 0x0C */ u8 scale;
    /* 0x0D */ u8 range;
    /* 0x0E */ u8 hintId;
    /* 0x0F */ u8 topic;
    /* 0x10 */ s16 yaw;
    /* 0x12 */ s8 maxHeight;
    /* 0x13 */ s8 minHeight;
} HintEntry;

typedef struct Hint {
    /* 0x00 */ u8 state;
    /* 0x01 */ s8 isNew; // The player has not seen this topic yet
    /* 0x02 */ s16 yaw;
    /* 0x04 */ f32 homeX;
    /* 0x08 */ f32 homeY;
    /* 0x0C */ f32 homeZ;
    /* 0x10 */ f32 radius;
    /* 0x14 */ f32 wanderRange; // Squared distance
    /* 0x18 */ f32 range;
    /* 0x1C */ f32 maxHeight;
    /* 0x20 */ f32 minHeight;
    /* 0x24 */ f32 speed;
    /* 0x28 */ f32 targetSpeed;
    /* 0x2C */ SoundMask *sound;
    /* 0x30 */ s8 timer;
    /* 0x31 */ u8 hintId;
    /* 0x32 */ u8 topic;
    /* 0x33 */ u8 nextState;
    /* 0x34 */ u8 angry; // Set when it has been hit
    /* 0x35 */ u8 numTalks;
    /* 0x36 */ u8 goingHome;
    /* 0x37 */ u8 homeTimer;
} Hint;

typedef struct FloatingEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 height;
    /* 0x0B */ u8 startHeight;
    /* 0x0C */ f32 scale;
} FloatingEntry;

typedef struct Floating {
    /* 0x00 */ f32 y;
    /* 0x04 */ f32 height;
    /* 0x08 */ s16 angle;
    /* 0x0A */ s16 startHeight;
} Floating;

typedef struct HintHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0xB4 - 0x4];
    /* 0xB4 */ s16 hitX;
    /* 0xB6 */ s16 hitY;
    /* 0xB8 */ s16 hitZ;
    /* 0xBA */ u8 hitShape;
    /* 0xBC */ f32 hitRadius;
    /* 0xC0 */ f32 hitHeight;
} HintHeader;

typedef struct HintTrigger {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ s16 yaw;
    /* 0x10 */ s16 pitch;
    /* 0x12 */ u8 pad12[0x1A - 0x12];
    /* 0x1A */ s16 x;
    /* 0x1C */ s16 y;
    /* 0x1E */ s16 z;
} HintTrigger;

/* View of ObjectHit with an unsigned sphere number. */
typedef struct HintHit {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 timer;
    /* 0x08 */ u32 unk8_30 : 2;
    /*      */ u32 unk8_29 : 1;
    /*      */ u32 unk8_0 : 29;
    /* 0x0C */ u8 padC[0x31 - 0xC];
    /* 0x31 */ u8 sphere;
} HintHit;

/* View of UnkLight, which pads this field. */
typedef struct HintLight {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ Vec3f pos;
} HintLight;

/* View of Object with the fields used here. */
typedef struct HintObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x1C - 0x18];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 animFrame; // 0 to 1
    /* 0x2C */ u8 pad2C[0x3A - 0x2C];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ s8 animIndex;
    /* 0x3C */ u8 pad3C[0x40 - 0x3C];
    /* 0x40 */ HintHeader *header;
    /* 0x44 */ u8 pad44[0x4A - 0x44];
    /* 0x4A */ s16 objectID;
    /* 0x4C */ HintHit *hit;
    /* 0x50 */ u8 pad50[0x54 - 0x50];
    /* 0x54 */ void *lighting;
    /* 0x58 */ u8 pad58[0x68 - 0x58];
    /* 0x68 */ void *data;
    /* 0x6C */ ModelInstance_JFG **models;
    /* 0x70 */ HintTrigger *triggers;
    /* 0x74 */ HintLight **lights;
    /* 0x78 */ u8 pad78[0x84 - 0x78];
    /* 0x84 */ s32 triggerFlags;
    /* 0x88 */ s32 fading;
    /* 0x8C */ s32 visible; // Opacity of floating objects
    /* 0x90 */ u8 pad90[0x93 - 0x90];
    /* 0x93 */ u8 targeted;
} HintObject;

s32 objAnimSetMove(HintObject *obj, s32 move, f32 frame);
s32 objAnimDframe(HintObject *obj, f32 speed, f32 updateRate);
void hitInitObjectHit(HintObject *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ,
                      f32 radius, f32 height, f32 arg9, f32 argA, u16 flags);
void objFreeObject(HintObject *obj);
HintObject *objGetPlayerNo(s32 playerNo);
s32 objMoveXYZ(HintObject *obj, f32 x, f32 y, f32 z);
void lightObject(HintObject *obj, ModelInstance_JFG *modInst, void *lighting, f32 *joints);
void objAnimTextures(HintObject *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);
void partUpdateTriggers(HintObject *obj, s32 updateRate);
void mainPauseDisable(s32 time);
s32 mainGetPlayerCharacter(s32 index);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainGetGameFlag(s32 flag);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
s32 mainAnyoneHas(s32 item);
void hinttextStart(s32 hintId, s32 arg1);
void hinttextStop(void);
s32 hinttextActive(void);
s32 hinttextActiveMagic(void);
void hinttextStopMagic(void);
s32 hinttextTriedToEnd(void);
void hinttextLoadObject(f32 x, f32 y, f32 z, f32 arg3, f32 arg4);
void hinttextStartLevel(void);

// This exported function is also called through the import table.
extern void rl_mrHintsSpeak(HintObject *obj, s16 soundId, s8 count);

s32 mrHintsIsTopicUnseen(Hint *hint);
void mrHintsMarkTopicSeen(Hint *hint);
s32 mrHintsIsTopicNeeded(Hint *hint);
s16 mrHintsTurnTowardAngle(s16 angle, s16 target, s16 updateRate);
void mrHintsStartTurnHome(HintObject *obj, Hint *hint, HintMove *moves);

s16 gHintSounds[2][14] = {
    { 406, 3, 409, 3, 423, 4, 427, 3, 430, 3, 412, 5, 417, 6 },
    { 484, 1, 485, 1, 484, 1, 485, 1, 485, 1, 484, 1, 484, 1 },
};

/* Side of each hit sphere. 0 = front, 1 = back, 2 = either */
s8 gHintHitSides[12] = { 0, 1, 2, 0, 1, 1, 0, 0, 2, 1, 0, 0 };

HintMove gHintMoves[9][HINT_NUM_MOVES] = {
    {
        { TRUE, 0, 0.03f, 0.5f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 2, 0.004f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.0055f, 0.0f }, // HINT_GREET
        { TRUE, 5, 0.008f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 6, 0.0055f, 0.0f }, // HINT_TALK
        { TRUE, 13, 0.0047f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 5, 0.008f, 0.0f }, // HINT_ANGRY
        { TRUE, 9, 0.003f, 0.0f }, // HINT_BECKON
        { TRUE, 8, 0.0025f, 0.0f }, // HINT_WAVE
        { TRUE, 3, 0.004f, 0.0f }, // HINT_MAGIC
        { TRUE, 3, 0.004f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 10, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 11, 0.0105f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 12, 0.0105f, 0.0f }, // HINT_HIT_BACK
        { TRUE, 14, 0.0027f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0047f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.03f, 0.5f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 2, 0.006f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.009f, 0.0f }, // HINT_GREET
        { TRUE, 5, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 6, 0.006f, 0.0f }, // HINT_TALK
        { TRUE, 13, 0.011f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 5, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 9, 0.0075f, 0.0f }, // HINT_BECKON
        { TRUE, 8, 0.0075f, 0.0f }, // HINT_WAVE
        { TRUE, 7, 0.005f, 0.0f }, // HINT_MAGIC
        { TRUE, 3, 0.0075f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 10, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 12, 0.013f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 11, 0.013f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.011f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.03f, 0.5f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 2, 0.006f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.008f, 0.0f }, // HINT_GREET
        { TRUE, 5, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 6, 0.008f, 0.0f }, // HINT_TALK
        { TRUE, 13, 0.0055f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 5, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 9, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 8, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 7, 0.005f, 0.0f }, // HINT_MAGIC
        { TRUE, 3, 0.0045f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 10, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 11, 0.013f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 12, 0.013f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.03f, 0.5f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 2, 0.006f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.008f, 0.0f }, // HINT_GREET
        { TRUE, 5, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 6, 0.008f, 0.0f }, // HINT_TALK
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 5, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 9, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 8, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 7, 0.005f, 0.0f }, // HINT_MAGIC
        { TRUE, 3, 0.0045f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 10, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 11, 0.013f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 12, 0.013f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.03f, 0.5f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 0, 0.006f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 6, 0.008f, 0.0f }, // HINT_GREET
        { TRUE, 3, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 5, 0.008f, 0.0f }, // HINT_TALK
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 3, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 1, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 1, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 6, 0.01f, 0.0f }, // HINT_MAGIC
        { TRUE, 6, 0.0045f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 7, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 3, 0.013f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 3, 0.013f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.0f, 0.5f }, // HINT_WANDER
        { TRUE, 0, 0.0f, 0.3f }, // HINT_TURN
        { TRUE, 0, 0.0f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.0f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.0f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.0f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 0, 0.005f, 0.0f }, // HINT_GREET
        { TRUE, 0, 0.005f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 1, 0.0075f, 0.0f }, // HINT_TALK
        { TRUE, 2, 0.0075f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 3, 0.0075f, 0.0f }, // HINT_ANGRY
        { TRUE, 0, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 0, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 0, 0.005f, 0.0f }, // HINT_MAGIC
        { TRUE, 0, 0.0045f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 0, 0.0f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 0, 0.0334f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 0, 0.0334f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0075f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.0175f, 0.55f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 2, 0.006f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.0065f, 0.0f }, // HINT_GREET
        { TRUE, 4, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 3, 0.008f, 0.0f }, // HINT_TALK
        { TRUE, 5, 0.0055f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 4, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 7, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 10, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 11, 0.004f, 0.0f }, // HINT_MAGIC
        { TRUE, 11, 0.004f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 6, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 8, 0.0334f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 9, 0.0334f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.0175f, 0.55f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 0, 0.006f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.0065f, 0.0f }, // HINT_GREET
        { TRUE, 1, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 0, 0.008f, 0.0f }, // HINT_TALK
        { TRUE, 0, 0.0055f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 1, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 1, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 0, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 1, 0.004f, 0.0f }, // HINT_MAGIC
        { TRUE, 1, 0.004f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 0, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 1, 0.0334f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 1, 0.0334f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_LISTEN_ANGRY
    },
    {
        { TRUE, 0, 0.0175f, 0.55f }, // HINT_WANDER
        { TRUE, 0, 0.03f, 0.3f }, // HINT_TURN
        { TRUE, 2, 0.01f, 0.0f }, // HINT_WAIT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_SPOT
        { TRUE, 0, 0.03f, 0.85f }, // HINT_WALK_TO_SPOT
        { TRUE, 0, 0.03f, 0.0f }, // HINT_TURN_TO_PLAYER
        { TRUE, 1, 0.0065f, 0.0f }, // HINT_GREET
        { TRUE, 4, 0.011f, 0.0f }, // HINT_GREET_ANGRY
        { TRUE, 3, 0.008f, 0.0f }, // HINT_TALK
        { TRUE, 5, 0.0055f, 0.0f }, // HINT_TALK_ANGRY
        { TRUE, 4, 0.011f, 0.0f }, // HINT_ANGRY
        { TRUE, 7, 0.006f, 0.0f }, // HINT_BECKON
        { TRUE, 10, 0.0045f, 0.0f }, // HINT_WAVE
        { TRUE, 11, 0.004f, 0.0f }, // HINT_MAGIC
        { TRUE, 11, 0.004f, 0.0f }, // HINT_MAGIC_LEVEL
        { TRUE, 6, 0.005f, 0.0f }, // HINT_AIMED_AT
        { TRUE, 8, 0.0334f, 0.0f }, // HINT_HIT_FRONT
        { TRUE, 9, 0.0334f, 0.0f }, // HINT_HIT_BACK
        { FALSE, -1, 0.0f, 0.0f }, // HINT_SPECIAL
        { TRUE, 4, 0.0055f, 0.0f }, // HINT_LISTEN_ANGRY
    },
};

HintDef gHintDefs[] = {
    { 550, -0x8000, gHintMoves[0], gHintSounds[0], gHintHitSides,
      0.4f, 0.7f, 0.68f, 0.85f, 3, 52,
      0.6667f, 0.25f, 0.65f, 4, 8 },
    { 350, -0x8000, gHintMoves[1], gHintSounds[0], gHintHitSides,
      0.25f, 0.76f, 0.75f, 0.93f, 3, 40,
      0.6667f, 0.25f, 0.65f, 4, 0 },
    { 551, -0x8000, gHintMoves[2], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.85f, 0.95f, 3, 40,
      0.6667f, 0.1f, 0.65f, 4, 0 },
    { 476, -0x8000, gHintMoves[3], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.85f, 0.95f, 3, 48,
      0.6667f, 0.1f, 0.65f, 4, 0 },
    { 486, -0x8000, gHintMoves[4], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.85f, 0.95f, 3, 56,
      0.6667f, 0.1f, 0.65f, 4, 0 },
    { 487, -0x8000, gHintMoves[5], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.85f, 0.95f, 3, 40,
      0.6667f, 0.1f, 0.65f, 4, 0 },
    { 488, -0x8000, gHintMoves[6], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.5f, 0.9f, 1, 48,
      0.6667f, 0.1f, 0.65f, 1, 0 },
    { 489, -0x8000, gHintMoves[6], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.5f, 0.9f, 1, 48,
      0.6667f, 0.1f, 0.65f, 1, 0 },
    { 490, -0x8000, gHintMoves[6], gHintSounds[0], gHintHitSides,
      0.5f, 0.875f, 0.5f, 0.9f, 1, 48,
      0.6667f, 0.1f, 0.65f, 1, 0 },
    { 612, 0x0, gHintMoves[7], gHintSounds[1], gHintHitSides,
      0.5f, 0.875f, 0.5f, 0.9f, 1, 40,
      0.6667f, 0.1f, 0.65f, 1, 0 },
    { 772, -0x8000, gHintMoves[8], gHintSounds[0], gHintHitSides,
      0.0f, 0.0f, 0.0f, 0.0f, 0, 40,
      0.0f, 0.0f, 0.0f, 0, 0 },
    { -1, -0x8000, gHintMoves[1], gHintSounds[0], gHintHitSides,
      0.25f, 0.76f, 0.75f, 0.93f, 3, 40,
      0.6667f, 0.25f, 0.65f, 4, 0 },
};

UnkScreenStruct gHintMagicFlash = { 0x40, 255, 255, 255, 5, 2 };
HintObject *gHintTalking = NULL;

#define SET_MOVE(move, frame)                  \
    hint->targetSpeed = moves[move].speed;     \
    objAnimSetMove(obj, moves[move].anim, frame)

void mrhintsInit(HintObject *obj, HintEntry *entry) {
    Hint *hint;
    HintDef *def;
    HintMove *moves;
    HintHeader *header;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;

    hint = obj->data;
    hint->yaw = obj->trans.rotation.y_rotation;
    hint->homeX = entry->x;
    hint->homeY = entry->y;
    hint->homeZ = entry->z;
    hint->radius = entry->radius;
    hint->wanderRange = hint->radius * hint->radius * 0.64f;
    hint->range = entry->range;
    hint->maxHeight = entry->maxHeight * 2;
    hint->minHeight = entry->minHeight * 2;
    hint->speed = 0.0f;
    hint->timer = 0;
    hint->hintId = entry->hintId;
    obj->trans.rotation.y_rotation = entry->yaw;
    obj->trans.scale = obj->header->scale * entry->scale * 0.01f;
    for (def = gHintDefs; def->objectID != entry->objectID && def->objectID >= 0; def++) {}
    moves = def->moves;
    obj->trans.rotation.y_rotation += def->yaw;
    if (entry->radius != 0) {
        hint->state = HINT_WANDER;
    } else {
        hint->state = HINT_WAIT;
    }
    hint->targetSpeed = moves[hint->state].speed;
    hint->topic = entry->topic;
    hint->angry = FALSE;
    hint->numTalks = 0;
    hint->goingHome = FALSE;
    hint->homeTimer = 0;
    hint->nextState = hint->state;
    objAnimSetMove(obj, moves[hint->state].anim, 0.0f);
    header = obj->header;
    hitInitObjectHit(obj, 0x100, header->hitShape, 1, header->hitX, header->hitY, header->hitZ, header->hitRadius,
                     header->hitHeight, -1.0f, 1.0f, 17);
    modInst = obj->models[0];
    model = modInst->objModel;
    hint->isNew = mrHintsIsTopicUnseen(hint);
    obj->visible = mrHintsIsTopicNeeded(hint);
    if (model->unk4E > 0) {
        modGenAnimMatrices(modInst, model, (Object *) obj, 1.0f, 0.0f);
        modInst->unkA = 0;
    }
    gHintTalking = NULL;
}

void mrhintsControl(HintObject *obj, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 frame;
    f32 updateRateF;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    f32 animRate;
#endif
    s16 chance;
    s16 angle;
    s16 finished;
    ObjectModel_JFG *model;
    ModelInstance_JFG *modInst;
    Hint *hint;
    HintObject *player;
    ControlPlayer *playerData;
    HintMove *moves;
    HintDef *def;

    hint = obj->data;
    player = NULL;
    updateRateF = updateRate;
#if defined(VERSION_pal) || defined(VERSION_jpn)
    animRate = updateRateF;
#endif
    finished = FALSE;
    if (obj->visible == 0) {
        objFreeObject(obj);
        return;
    }
    for (def = gHintDefs; def->objectID != obj->objectID && def->objectID >= 0; def++) {}
    moves = def->moves;
    obj->trans.rotation.y_rotation -= def->yaw;
    obj->triggerFlags = 0;
    if (obj->hit->timer < HINT_HIT_READY) {
        if (hint->state != HINT_HIT_FRONT && hint->state != HINT_HIT_BACK &&
            (hint->state == HINT_WANDER || hint->state == HINT_TURN || hint->state == HINT_WAIT ||
             hint->state == HINT_ANGRY || hint->state == HINT_BECKON || hint->state == HINT_WAVE ||
             hint->state == HINT_AIMED_AT)) {
            hint->angry = TRUE;
            switch (def->hitSides[obj->hit->sphere]) {
                case 0:
                    if (!obj->hit->unk8_29) {
                        hint->state = HINT_HIT_FRONT;
                    } else {
                        hint->state = HINT_HIT_BACK;
                    }
                    break;
                case 1:
                    if (!obj->hit->unk8_29) {
                        hint->state = HINT_HIT_BACK;
                    } else {
                        hint->state = HINT_HIT_FRONT;
                    }
                    break;
                default:
                    if (mathRnd(1, 10) > 5) {
                        hint->state = HINT_HIT_FRONT;
                    } else {
                        hint->state = HINT_HIT_BACK;
                    }
                    break;
            }
            SET_MOVE(hint->state, 0.0f);
        }
        obj->hit->timer = HINT_HIT_READY;
    }
    if (hint->numTalks < 2 && !hint->goingHome &&
        (hint->state == HINT_WANDER || hint->state == HINT_TURN || hint->state == HINT_BECKON ||
         hint->state == HINT_WAVE)) {
        player = objGetPlayerNo(0);
        if (player != NULL && player->hit != NULL && player->hit->timer >= HINT_HIT_READY) {
            playerData = player->data;
            dx = obj->trans.x_position - player->trans.x_position;
            dy = player->trans.y_position - obj->trans.y_position;
            dz = obj->trans.z_position - player->trans.z_position;
            angle = Arctanf(dx, dz) - player->trans.rotation.y_rotation - 0x8000;
            if (dx * dx + dz * dz < hint->range * hint->range && dy > hint->minHeight && dy < hint->maxHeight &&
                angle > -0x2AAA && angle < 0x2AAA &&
                ((mrHintsIsTopicUnseen(hint) && !hint->angry) ||
                 ((joyGetPressed(0) & A_BUTTON) && playerData->unk568 != PLAYER_STATE_11))) {
                hint->state = HINT_TURN_TO_SPOT;
                SET_MOVE(HINT_TURN_TO_SPOT, obj->animFrame);
                playerData->unk1F9 = 1;
                if (playerData->unk5C8 < 10) {
                    playerData->unk5C8 = 10;
                }
                mainPauseDisable(HINT_PAUSE_TIME);
                mrHintsMarkTopicSeen(hint);
                if (hint->radius != 0.0f) {
                    hint->numTalks++;
                }
            } else {
                player = NULL;
            }
        }
    }
    switch (hint->state) {
        case HINT_WANDER:
            dx = hint->homeX - obj->trans.x_position;
            dz = hint->homeZ - obj->trans.z_position;
            if (hint->timer > 30) {
                hint->timer = 30;
            } else if (hint->timer > 0) {
                hint->timer -= updateRate;
            }
            if (obj->targeted) {
                hint->state = HINT_AIMED_AT;
                hint->nextState = HINT_WANDER;
                SET_MOVE(HINT_AIMED_AT, 0.0f);
            } else if (hint->goingHome) {
                if (dx * dx + dz * dz < 144.0f || hint->homeTimer <= updateRate) {
                    hint->goingHome = FALSE;
                    hint->homeTimer = 0;
#ifdef VERSION_pal
                    hint->timer = 50;
#else
                    hint->timer = 60;
#endif
                } else {
                    hint->homeTimer -= updateRate;
                }
            } else if (hint->numTalks >= 2) {
                hint->goingHome = TRUE;
                hint->numTalks = 0;
#ifdef VERSION_pal
                hint->homeTimer = 200;
#else
                hint->homeTimer = 240;
#endif
                mrHintsStartTurnHome(obj, hint, moves);
            } else if (dx * dx + dz * dz > hint->wanderRange && hint->timer <= 0) {
                hint->state = HINT_TURN;
                hint->nextState = HINT_WANDER;
                hint->yaw = Arctanf(dx, dz) + mathRnd(-0x720, 0x720);
                SET_MOVE(HINT_TURN, obj->animFrame);
            } else {
                player = objGetPlayerNo(0);
                if (player != NULL) {
                    dx = obj->trans.x_position - player->trans.x_position;
                    dz = obj->trans.z_position - player->trans.z_position;
                    if (!hint->angry) {
                        distance = dx * dx + dz * dz;
                        if (distance > 40000.0f && distance < 640000.0f) {
                            chance = mathRnd(0, 1000);
                            if (chance >= 995) {
                                hint->state = HINT_TURN;
                                hint->yaw = Arctanf(-dx, -dz);
                                SET_MOVE(HINT_TURN, obj->animFrame);
                                if (chance == 1000 && moves[HINT_SPECIAL].exists) {
                                    hint->nextState = HINT_SPECIAL;
                                } else if (chance >= 999 || !mrHintsIsTopicUnseen(hint)) {
                                    hint->nextState = HINT_WAVE;
                                } else {
                                    hint->nextState = HINT_BECKON;
                                }
                            }
                        }
                    }
                    player = NULL;
                }
            }
            objAnimDframe(obj, moves[HINT_WANDER].animSpeed * hint->speed, updateRateF);
            break;
        case HINT_TURN:
            obj->trans.rotation.y_rotation =
                mrHintsTurnTowardAngle(obj->trans.rotation.y_rotation, hint->yaw, updateRate);
            angle = hint->yaw - obj->trans.rotation.y_rotation;
            if (angle > -0x400 && angle < 0x400) {
                frame = obj->animFrame;
                hint->state = hint->nextState;
                switch (hint->state) {
                    case HINT_ANGRY:
                    case HINT_BECKON:
                    case HINT_WAVE:
                    case HINT_SPECIAL:
                        frame = 0.0f;
                        break;
                    default:
                        hint->state = HINT_WANDER;
                        hint->timer = 30;
                        break;
                }
                SET_MOVE(hint->state, frame);
            }
            objAnimDframe(obj, moves[HINT_TURN].animSpeed * hint->speed, updateRateF);
            break;
        case HINT_WAIT:
            objAnimDframe(obj, moves[HINT_WAIT].animSpeed, HINT_ANIM_STEP(updateRateF));
            player = objGetPlayerNo(0);
            if (player != NULL && player->hit != NULL && player->hit->timer >= HINT_HIT_READY) {
                playerData = player->data;
                if (((joyGetPressed(0) & A_BUTTON) && playerData->unk568 != PLAYER_STATE_11) ||
                    (mrHintsIsTopicUnseen(hint) && !hint->angry)) {
                    dx = obj->trans.x_position - player->trans.x_position;
                    dy = player->trans.y_position - obj->trans.y_position;
                    dz = obj->trans.z_position - player->trans.z_position;
                    if (dx * dx + dz * dz < hint->range * hint->range && dy > hint->minHeight &&
                        dy < hint->maxHeight) {
                        if (obj->objectID == OBJECT_HINT_612) {
                            angle = Arctanf(-dx, -dz) - player->trans.rotation.y_rotation;
                            if (angle > -0x1555 && angle < 0x1555) {
                                hint->state = HINT_TURN_TO_PLAYER;
                                playerData->unk1F9 = 1;
                            }
                        } else {
                            angle = player->trans.rotation.y_rotation - obj->trans.rotation.y_rotation;
                            if (angle > -0x1555 && angle < 0x1555) {
                                angle = Arctanf(dx, dz) - obj->trans.rotation.y_rotation;
                                if (angle < -0x6AAA || angle > 0x6AAA) {
                                    if (hint->angry) {
                                        hint->state = HINT_GREET_ANGRY;
                                    } else {
                                        hint->state = HINT_GREET;
                                    }
                                    playerData->unk1F9 = 1;
                                }
                            }
                        }
                        if (playerData->unk1F9) {
                            if (playerData->unk5C8 < 10) {
                                playerData->unk5C8 = 10;
                            }
                            SET_MOVE(hint->state, 0.0f);
                            mainPauseDisable(HINT_PAUSE_TIME);
                            mrHintsMarkTopicSeen(hint);
                        }
                    }
                }
            }
            break;
        case HINT_TURN_TO_SPOT:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (player != NULL) {
                dx = player->trans.x_position - Sinf(player->trans.rotation.y_rotation) * HINT_PLAYER_DISTANCE -
                     obj->trans.x_position;
                dz = player->trans.z_position - Cosf(player->trans.rotation.y_rotation) * HINT_PLAYER_DISTANCE -
                     obj->trans.z_position;
                angle = Arctanf(dx, dz);
                obj->trans.rotation.y_rotation =
                    mrHintsTurnTowardAngle(obj->trans.rotation.y_rotation, angle, updateRate);
                angle -= obj->trans.rotation.y_rotation;
                if (angle > -0x100 && angle < 0x100) {
                    hint->state = HINT_WALK_TO_SPOT;
#ifdef VERSION_pal
                    hint->timer = 100;
#else
                    hint->timer = 120;
#endif
                    SET_MOVE(HINT_WALK_TO_SPOT, obj->animFrame);
                }
#if defined(VERSION_pal) || defined(VERSION_jpn)
                objAnimDframe(obj, moves[HINT_TURN_TO_SPOT].animSpeed * hint->speed, animRate);
#else
                objAnimDframe(obj, moves[HINT_TURN_TO_SPOT].animSpeed * hint->speed, obj->animFrame);
#endif
            }
            break;
        case HINT_WALK_TO_SPOT:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (player != NULL) {
                dx = player->trans.x_position - Sinf(player->trans.rotation.y_rotation) * HINT_PLAYER_DISTANCE -
                     obj->trans.x_position;
                dz = player->trans.z_position - Cosf(player->trans.rotation.y_rotation) * HINT_PLAYER_DISTANCE -
                     obj->trans.z_position;
                if (dx * dx + dz * dz < 64.0f) {
                    hint->state = HINT_TURN_TO_PLAYER;
                    SET_MOVE(HINT_TURN_TO_PLAYER, obj->animFrame);
                } else if (hint->timer > updateRate) {
                    hint->timer -= updateRate;
                } else {
                    hint->state = HINT_TURN_TO_SPOT;
                    SET_MOVE(HINT_TURN_TO_SPOT, obj->animFrame);
                }
                objAnimDframe(obj, moves[HINT_WALK_TO_SPOT].animSpeed * hint->speed, updateRateF);
            }
            break;
        case HINT_TURN_TO_PLAYER:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (player != NULL) {
                dx = player->trans.x_position - obj->trans.x_position;
                dz = player->trans.z_position - obj->trans.z_position;
                angle = Arctanf(dx, dz);
                obj->trans.rotation.y_rotation =
                    mrHintsTurnTowardAngle(obj->trans.rotation.y_rotation, angle, updateRate);
                angle -= obj->trans.rotation.y_rotation;
                if (angle > -0x100 && angle < 0x100) {
                    if (hint->angry) {
                        hint->state = HINT_GREET_ANGRY;
                    } else {
                        hint->state = HINT_GREET;
                    }
                    SET_MOVE(hint->state, 0.0f);
                }
                objAnimDframe(obj, moves[HINT_TURN_TO_PLAYER].animSpeed * hint->speed, updateRateF);
            }
            break;
        case HINT_GREET:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (obj->animFrame == 1.0f) {
                hint->state = HINT_TALK;
                SET_MOVE(HINT_TALK, 0.0f);
                gHintTalking = obj;
                hinttextStart(hint->hintId, hint->isNew);
            }
#ifdef VERSION_pal
            if (rl_D_800FE70B < 20) {
                rl_D_800FE70B += updateRate;
                if (rl_D_800FE70B > 20) {
                    rl_D_800FE70B = 20;
                }
                rl_D_800FE70C = TRUE;
            }
#endif
            objAnimDframe(obj, moves[HINT_GREET].animSpeed, HINT_ANIM_STEP(updateRateF));
            break;
        case HINT_GREET_ANGRY:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (obj->animFrame == 1.0f) {
                hint->state = HINT_TALK_ANGRY;
                SET_MOVE(HINT_TALK_ANGRY, 0.0f);
                gHintTalking = obj;
                if (obj->objectID != OBJECT_HINT_772) {
                    hinttextStart(HINT_TEXT_ANGRY, hint->isNew);
                } else {
                    hinttextStart(HINT_TEXT_ANGRY_772, hint->isNew);
                }
            }
#ifdef VERSION_pal
            if (rl_D_800FE70B < 20) {
                rl_D_800FE70B += updateRate;
                if (rl_D_800FE70B > 20) {
                    rl_D_800FE70B = 20;
                }
                rl_D_800FE70C = TRUE;
            }
#endif
            objAnimDframe(obj, moves[HINT_GREET_ANGRY].animSpeed, HINT_ANIM_STEP(updateRateF));
            break;
        case HINT_TALK:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (hint->sound != NULL) {
                if (obj->animIndex != moves[HINT_TALK].anim) {
                    objAnimSetMove(obj, moves[HINT_TALK].anim, obj->animFrame);
                }
                objAnimDframe(obj, moves[HINT_TALK].animSpeed, HINT_ANIM_STEP(updateRateF));
            } else {
                if (obj->animIndex != moves[HINT_WAIT].anim) {
                    objAnimSetMove(obj, moves[HINT_WAIT].anim, obj->animFrame);
                }
                objAnimDframe(obj, moves[HINT_WAIT].animSpeed, HINT_ANIM_STEP(updateRateF));
            }
            if (!hinttextActive()) {
                finished = TRUE;
                gHintTalking = NULL;
            } else if (hinttextActiveMagic() == 1) {
                hint->state = HINT_MAGIC;
                SET_MOVE(HINT_MAGIC, 0.0f);
                gHintTalking = NULL;
            } else if (hinttextActiveMagic()) {
                hint->state = HINT_MAGIC_LEVEL;
                SET_MOVE(HINT_MAGIC_LEVEL, 0.0f);
                amTunePlay(TUNE_HINT_LEVEL);
                gHintTalking = NULL;
            }
            break;
        case HINT_TALK_ANGRY:
            mainPauseDisable(HINT_PAUSE_TIME);
            player = objGetPlayerNo(0);
            if (hint->sound != NULL) {
                if (obj->animIndex != moves[HINT_TALK_ANGRY].anim) {
                    objAnimSetMove(obj, moves[HINT_TALK_ANGRY].anim, obj->animFrame);
                }
                objAnimDframe(obj, moves[HINT_TALK_ANGRY].animSpeed, HINT_ANIM_STEP(updateRateF));
            } else {
                if (obj->animIndex != moves[HINT_LISTEN_ANGRY].anim) {
                    objAnimSetMove(obj, moves[HINT_LISTEN_ANGRY].anim, obj->animFrame);
                }
                objAnimDframe(obj, moves[HINT_LISTEN_ANGRY].animSpeed, HINT_ANIM_STEP(updateRateF));
            }
            if (!hinttextActive()) {
                finished = TRUE;
                gHintTalking = NULL;
            }
            break;
        case HINT_ANGRY:
            if (obj->animFrame == 1.0f) {
                if (hint->radius == 0.0f) {
                    hint->state = HINT_WAIT;
                } else if (hint->goingHome) {
                    mrHintsStartTurnHome(obj, hint, moves);
                } else {
                    hint->state = HINT_WANDER;
                    hint->timer = 15;
                }
                SET_MOVE(hint->state, obj->animFrame);
            }
            objAnimDframe(obj, moves[HINT_ANGRY].animSpeed, HINT_ANIM_STEP(updateRateF));
            break;
        case HINT_BECKON:
            if (obj->animFrame == 1.0f) {
                hint->state = HINT_WANDER;
                hint->targetSpeed = moves[HINT_WANDER].speed;
                hint->timer = 15;
                objAnimSetMove(obj, moves[HINT_WANDER].anim, obj->animFrame);
            }
            objAnimDframe(obj, moves[HINT_BECKON].animSpeed, HINT_ANIM_STEP(updateRateF));
            break;
        case HINT_WAVE:
            if (obj->animFrame == 1.0f) {
                hint->state = HINT_WANDER;
                hint->targetSpeed = moves[HINT_WANDER].speed;
                hint->timer = 15;
                objAnimSetMove(obj, moves[HINT_WANDER].anim, obj->animFrame);
            }
            objAnimDframe(obj, moves[HINT_WAVE].animSpeed, HINT_ANIM_STEP(updateRateF));
            break;
        case HINT_MAGIC:
            mainPauseDisable(HINT_PAUSE_TIME);
            if (obj->animFrame == 1.0f) {
                hint->state = HINT_TALK;
                SET_MOVE(HINT_TALK, obj->animFrame);
                hinttextStopMagic();
            }
            frame = obj->animFrame;
            objAnimDframe(obj, moves[HINT_MAGIC].animSpeed, HINT_ANIM_STEP(updateRateF));
            if (frame < def->magicSoundFrame && obj->animFrame >= def->magicSoundFrame) {
                amSndPlay(SOUND_HINT_MAGIC, NULL);
            } else if (frame < def->magicFrame && obj->animFrame >= def->magicFrame) {
                distance = def->magicDistance;
                dx = Sinf(obj->trans.rotation.y_rotation) * distance + obj->trans.x_position;
                dz = Cosf(obj->trans.rotation.y_rotation) * distance + obj->trans.z_position;
                hinttextLoadObject(dx, obj->trans.y_position + 30.0f, dz, 8.0f, 1.0f);
                setupClearScreen(&gHintMagicFlash);
                amSndPlay(SOUND_HINT_APPEAR, NULL);
            }
            if (obj->animFrame > def->magicStart && obj->animFrame < def->magicEnd) {
                obj->triggerFlags = def->magicFlags;
            }
            break;
        case HINT_MAGIC_LEVEL:
            mainPauseDisable(HINT_PAUSE_TIME);
            frame = obj->animFrame;
            objAnimDframe(obj, moves[HINT_MAGIC_LEVEL].animSpeed, HINT_ANIM_STEP(updateRateF));
            if (frame < def->levelFrame && obj->animFrame >= def->levelFrame) {
                hinttextStartLevel();
            }
            if (obj->animFrame > def->levelStart && obj->animFrame < def->levelEnd) {
                obj->triggerFlags = def->levelFlags;
            }
            break;
        case HINT_AIMED_AT:
            objAnimDframe(obj, moves[HINT_AIMED_AT].animSpeed, HINT_ANIM_STEP(updateRateF));
            if (!obj->targeted) {
                if (hint->angry && (player = objGetPlayerNo(0)) != NULL) {
                    dx = player->trans.x_position - obj->trans.x_position;
                    dz = player->trans.z_position - obj->trans.z_position;
                    hint->state = HINT_TURN;
                    hint->nextState = HINT_ANGRY;
                    hint->yaw = Arctanf(dx, dz);
                    player = NULL;
                } else if (hint->goingHome) {
                    mrHintsStartTurnHome(obj, hint, moves);
                } else {
                    hint->state = HINT_WANDER;
                }
                SET_MOVE(hint->state, 0.0f);
            }
            break;
        case HINT_HIT_FRONT:
        case HINT_HIT_BACK:
            objAnimDframe(obj, moves[hint->state].animSpeed, HINT_ANIM_STEP(updateRateF));
            if (obj->animFrame >= 1.0f) {
                if (!obj->targeted || hint->radius == 0.0f) {
                    player = objGetPlayerNo(0);
                    if (player != NULL) {
                        if (hint->radius == 0.0f) {
                            hint->state = HINT_ANGRY;
                        } else {
                            dx = player->trans.x_position - obj->trans.x_position;
                            dz = player->trans.z_position - obj->trans.z_position;
                            hint->state = HINT_TURN;
                            hint->nextState = HINT_ANGRY;
                            hint->yaw = Arctanf(dx, dz);
                            player = NULL;
                        }
                    } else if (hint->goingHome) {
                        mrHintsStartTurnHome(obj, hint, moves);
                    } else {
                        hint->state = HINT_WANDER;
                    }
                } else {
                    hint->state = HINT_AIMED_AT;
                }
                SET_MOVE(hint->state, 0.0f);
            }
            break;
        case HINT_SPECIAL:
            objAnimDframe(obj, moves[HINT_SPECIAL].animSpeed, HINT_ANIM_STEP(updateRateF));
            if (obj->animFrame >= 1.0f) {
                hint->state = HINT_WANDER;
                SET_MOVE(HINT_WANDER, 0.0f);
            }
            break;
    }
    if (player != NULL && hint->state != HINT_MAGIC) {
        playerData = player->data;
        if ((!hint->isNew || hint->state == HINT_TALK || hint->state == HINT_TALK_ANGRY) &&
            ((joyGetPressed(0) & START_BUTTON) || hinttextTriedToEnd() || finished)) {
            if (hint->state == HINT_TALK_ANGRY) {
                hint->state = HINT_TALK;
                SET_MOVE(HINT_TALK, 0.0f);
                hinttextStart(hint->hintId, hint->isNew);
            } else {
                gHintTalking = NULL;
                if (hint->wanderRange > 0.0f) {
                    dx = hint->homeX - obj->trans.x_position;
                    dz = hint->homeZ - obj->trans.z_position;
                    hint->state = HINT_TURN;
                    hint->nextState = HINT_WANDER;
                    if (dx * dx + dz * dz > hint->wanderRange) {
                        hint->yaw = Arctanf(dx, dz);
                    } else {
                        hint->yaw = obj->trans.rotation.y_rotation + 0x8000;
                    }
                } else {
                    hint->state = HINT_WAIT;
                }
                hint->isNew = FALSE;
                SET_MOVE(hint->state, obj->animFrame);
#if defined(VERSION_pal) || defined(VERSION_jpn)
                playerData->unk1F9 = 3;
#else
                playerData->unk1F9 = 0;
#endif
                hinttextStop();
#ifdef VERSION_pal
                rl_D_800FE70B = 0;
                rl_D_800FE70C = TRUE;
#endif
            }
        }
    }
    hint->speed = (1.0f - Powerf(0.95f, updateRate)) * (hint->targetSpeed - hint->speed) + hint->speed;
    obj->velocity.z = hint->speed;
    mathOneFloatPY(&obj->trans.rotation, &obj->velocity);
    obj->trans.rotation.y_rotation += def->yaw;
    objMoveXYZ(obj, obj->velocity.x * updateRateF, obj->velocity.y * updateRateF, obj->velocity.z * updateRateF);
    if (obj->triggerFlags == 0) {
        obj->triggerFlags |= def->idleFlags;
    }
    if (obj->triggerFlags) {
        modInst = obj->models[obj->modelIndex];
        if (modInst != NULL && modInst->unkA) {
            model = modInst->objModel;
            modGenAnimMatrices(modInst, model, (Object *) obj, 1.0f, 0.0f);
            lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
            if (model->unk11 > 0) {
                objAnimTextures(obj, model, modInst, modInst->unkA);
            }
            modInst->unkA = 0;
        }
        partUpdateTriggers(obj, updateRate);
    }
    if (hint->sound != NULL) {
        amSndSetXYZ(hint->sound, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
    }
}

/* Returns TRUE if the player has not been told about this topic. */
s32 mrHintsIsTopicUnseen(Hint *hint) {
    s32 index;
    s32 mask;

    index = hint->topic >> 3;
    mask = 0x80 >> (hint->topic & 7);
    if (mainGetGame()->unk8[index] & mask) {
        return FALSE;
    }
    return TRUE;
}

void mrHintsMarkTopicSeen(Hint *hint) {
    s32 index;
    s32 mask;

    index = hint->topic >> 3;
    mask = 0x80 >> (hint->topic & 7);
    mainGetGame()->unk8[index] |= mask;
}

/* Returns TRUE if the player still needs this topic. */
s32 mrHintsIsTopicNeeded(Hint *hint) {
    s32 character;
    MultiCharacter *gameCharacter;
    Game *game;

    character = mainGetPlayerCharacter(0) & 3;
    gameCharacter = mainGetGameCharacter(0, character);
    game = mainGetGame();
    switch (hint->topic) {
        case 1:
#ifdef VERSION_jpn
            if (character != JUNO || !hint->isNew || game->characters[JUNO].unk64 != 0x400) {
#else
            if (character != JUNO || !hint->isNew) {
#endif
                return FALSE;
            }
            break;
        case 2:
            if (character != JUNO || game->characters[JUNO].unk64 != 0x400) {
                return FALSE;
            }
            break;
        case 3:
            if (mainGetGameFlag(INTRO_TUTORIAL) || !hint->isNew) {
                return FALSE;
            }
            break;
        case 4:
            if (mainPlayerHas(0, character, 1)) {
                return FALSE;
            }
            break;
        case 5:
            if (!hint->isNew) {
                return FALSE;
            }
            break;
        case 6:
            if (mainGetGameFlag(VELA)) {
                return FALSE;
            }
            break;
        case 7:
            if (mainAnyoneHas(21)) {
                return FALSE;
            }
            break;
        case 8:
            return TRUE;
        case 9:
            if (mainAnyoneHas(17)) {
                return FALSE;
            }
            break;
        case 10:
            if (mainPlayerHas(0, character, 1)) {
                return FALSE;
            }
            break;
        case 11:
            if (character != JUNO || mainGetGameFlag(JETPACK)) {
                return FALSE;
            }
            break;
        case 12:
            if (mainGetGameFlag(FLOYD)) {
                return FALSE;
            }
            break;
        case 13:
            return TRUE;
        case 14:
            if (mainGetGameFlag(SHIPPART_POWER_CELL)) {
                return FALSE;
            }
            break;
        case 15:
            return TRUE;
        case 16:
            if (mainGetGameFlag(SHIPPART_FIN)) {
                return FALSE;
            }
            break;
        case 17:
            if (mainGetGameFlag(SHIPPART_CARGO_BAY_KEY)) {
                return FALSE;
            }
            break;
        case 18:
            if (mainGetGameFlag(unk_99)) {
                return FALSE;
            }
            break;
        case 19:
            if (character != VELA || (gameCharacter->unkA.half_unsigned & 0x20)) {
                return FALSE;
            }
            break;
        case 20:
            if (mainGetGameFlag(SHIPPART_DEFLECTOR_SHIELD)) {
                return FALSE;
            }
            break;
        case 21:
            return TRUE;
    }
    return TRUE;
}

/* Turns an angle towards the target. */
s16 mrHintsTurnTowardAngle(s16 angle, s16 target, s16 updateRate) {
    s32 diff;

    while (updateRate--) {
        diff = (u16) (target - angle);
        if (diff > (u16) (angle - target)) {
            diff = -(u16) (angle - target);
            diff >>= 3;
            if (diff < -HINT_FULL_TURN_RATE) {
                diff = -HINT_FULL_TURN_RATE;
            }
        } else {
            diff >>= 3;
            if (diff > HINT_FULL_TURN_RATE) {
                diff = HINT_FULL_TURN_RATE;
            }
        }
        angle += diff;
    }
    return angle;
}

void floatingInit(HintObject *obj, FloatingEntry *entry) {
    Floating *floating;
    HintTrigger *trigger;

    floating = obj->data;
    floating->y = obj->trans.y_position;
    floating->height = entry->height;
    floating->angle = 0;
    floating->startHeight = entry->startHeight;
    if (floating->startHeight != 0) {
        floating->angle = -0x3000;
    }
    trigger = obj->triggers;
    if (trigger != NULL) {
        floating->y -= trigger->y;
    }
    obj->trans.scale = obj->header->scale * entry->scale;
    obj->fading = FALSE;
    obj->visible = 255;
}

void floatingControl(HintObject *obj, s32 updateRate) {
    f32 height;
    Vec3s rotation;
    ModelInstance_JFG *modInst;
    HintLight *light;
    HintTrigger *trigger;
    Floating *floating;

    obj->trans.rotation.y_rotation += updateRate << 8;
    floating = obj->data;
    floating->angle += updateRate << 7;
    modInst = obj->models[0];
    if (modInst != NULL) {
        if (modInst->objModel != NULL && modInst->objModel->unk4E != 0) {
            objAnimDframe(obj, 0.1667f, updateRate);
        }
    }
    height = floating->height;
    if (floating->startHeight != 0) {
        if (floating->angle >= 0) {
            floating->startHeight = 0;
        } else {
            height = floating->startHeight;
        }
    }
    height = Sinf(floating->angle) * height + floating->y - obj->trans.y_position;
    objMoveXYZ(obj, 0.0f, height, 0.0f);
    obj->triggerFlags = 1;
    partUpdateTriggers(obj, updateRate);
    if (obj->fading) {
        obj->trans.flags |= 4;
        obj->visible -= updateRate * 4;
    }
    if (obj->visible <= 0) {
        objFreeObject(obj);
        return;
    }
    if (obj->lights != NULL) {
        light = obj->lights[0];
        if (light != NULL) {
            light->pos.x = 0.0f;
            light->pos.y = 0.0f;
            light->pos.z = -16.0f;
            trigger = obj->triggers;
            if (trigger != NULL) {
                rotation.y_rotation = trigger->yaw - obj->trans.rotation.y_rotation;
                rotation.x_rotation = trigger->pitch;
                rotation.z_rotation = 0;
                mathOneFloatPY(&rotation, &light->pos);
                light->pos.x += trigger->x;
                light->pos.y += trigger->y;
                light->pos.z += trigger->z;
            }
            changeLightIntensity((UnkLight *) light, obj->visible);
        }
    }
}

void mrHintsSpeak(HintObject *obj, s16 soundId, s8 count) {
    Hint *hint;

    hint = obj->data;
    if (hint->sound != NULL) {
        amSndStopXYZ(hint->sound);
    }
    if (count > 1) {
        soundId += mathRnd(0, count - 1);
    }
    amSndPlayXYZ(soundId, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 4, &hint->sound);
}

void mrHintsEventHandler(HintObject *obj, s32 event) {
    HintDef *def;
    s32 index;

    for (def = gHintDefs; def->objectID != obj->objectID && def->objectID >= 0; def++) {}
    index = (event - 1) << 1;
    rl_mrHintsSpeak(obj, def->sounds[index], def->sounds[index + 1]);
}

/* Called for each page of the hint text. */
void mrHintsTalk(void) {
    HintObject *obj;
    Hint *hint;
    HintDef *def;

    obj = gHintTalking;
    if (obj != NULL) {
        hint = obj->data;
        for (def = gHintDefs; def->objectID != obj->objectID && def->objectID >= 0; def++) {}
        if (hint->state == HINT_TALK) {
            rl_mrHintsSpeak(obj, def->sounds[10], def->sounds[11]);
        } else {
            rl_mrHintsSpeak(obj, def->sounds[12], def->sounds[13]);
        }
    }
}

/* Turns back towards where it was placed. */
void mrHintsStartTurnHome(HintObject *obj, Hint *hint, HintMove *moves) {
    hint->state = HINT_TURN;
    hint->nextState = HINT_WANDER;
    hint->yaw = Arctanf(hint->homeX - obj->trans.x_position, hint->homeZ - obj->trans.z_position);
    SET_MOVE(HINT_TURN, obj->animFrame);
}
