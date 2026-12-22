// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetPlayerNo rl_objGetPlayerNo
#define objFreeObject rl_objFreeObject
#define mainGetGameFlag rl_mainGetGameFlag
#define mainPlayerHas rl_mainPlayerHas
#define mainPlayerHasWeapon rl_mainPlayerHasWeapon
#define mainAnyoneHas rl_mainAnyoneHas
#define partUpdateTriggers rl_partUpdateTriggers
#define mainSetGameFlag rl_mainSetGameFlag
#define mainPlayerCollected rl_mainPlayerCollected
#define instQueueMsg rl_instQueueMsg
#define amSndPlay rl_amSndPlay
#define amDittyPlay rl_amDittyPlay

#ifdef VERSION_pal
#define ROBOT_COMPONENT_MESSAGE 302
#define SHARED_ITEM_MESSAGE 303
#define GAME_FLAG_MESSAGE 393
#else
#define ROBOT_COMPONENT_MESSAGE 301
#define SHARED_ITEM_MESSAGE 302
#define GAME_FLAG_MESSAGE 392
#endif

#include "common.h"
#include "audio.h"
#include "main.h"
#include "objects.h"

#define COLLECTABLE_ID_COUNT 2
#define COLLECTABLE_NO_MESSAGE -1
#define COLLECTABLE_NO_SOUND -1
#define COLLECTABLE_SOUND_EFFECT 0x1000 // The sound is an effect. Otherwise it is a ditty.

#define OBJECT_ROBOT_COMPONENT_TOP 0x265
#define OBJECT_ROBOT_COMPONENT_LEFT 0x267
#define DITTY_ROBOT_COMPONENT 70 // One ditty for each component collected so far.

// How each ID of a collectable is stored in the save.
typedef enum CollectableType {
    COLLECTABLE_GAME_FLAG,
    COLLECTABLE_PLAYER_ITEM,
    COLLECTABLE_PLAYER_WEAPON,
    COLLECTABLE_SHARED_ITEM,
    COLLECTABLE_NONE
} CollectableType;

/* Size: 0x20 bytes */
typedef struct Collectable {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ s16 keepObject; // Swap to the second model instead of freeing the object
    /* 0x04 */ u8 types[COLLECTABLE_ID_COUNT];
    /* 0x06 */ u8 ids[COLLECTABLE_ID_COUNT]; // Only the first is given to the player
    /* 0x08 */ s16 message;
    /* 0x0A */ s16 sound;
    /* 0x0C */ f32 radiusSquared;
    /* 0x10 */ f32 minHeight;
    /* 0x14 */ f32 maxHeight;
    /* 0x18 */ f32 triggerRadiusSquared;
    /* 0x1C */ u16 particleTriggers;
    /* 0x1E */ s16 spinSpeed;
} Collectable;

typedef struct CollectablePlayer {
    /* 0x00 */ s8 playerIndex;
    /* 0x01 */ s8 character;
} CollectablePlayer;

#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])

Object *objGetPlayerNo(s32 playerNo);
void objFreeObject(Object *obj);
s32 mainGetGameFlag(s32 flag);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
s32 mainPlayerHasWeapon(s32 playerIndex, s32 character, s32 weapon);
s32 mainAnyoneHas(s32 item);
void mainPlayerCollected(s32 playerIndex, s32 character, s32 item);
void partUpdateTriggers(Object *obj, s32 updateRate);
void instQueueMsg(CollectablePlayer *player, s32 message);
void amDittyPlay(u8 seqID);

Collectable gCollectables[] = {
    { 0x18A, FALSE, { COLLECTABLE_SHARED_ITEM, COLLECTABLE_SHARED_ITEM }, { 16, 17 },
      -1, -1, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x220, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_POWER_CELL, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x221, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_RADAR_DISH, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x222, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_FIN, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x225, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_CARGO_BAY_KEY, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x228, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_DEFLECTOR_SHIELD, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x229, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_FUSE, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x22A, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_VELAS_HATCH_KEY, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x22B, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_JUNOS_HATCH_KEY, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x22C, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_LUPUS_HATCH_KEY, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x22D, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_NITROGEN_TANK, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x22E, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_OXYGEN_TANK, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x22F, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { SHIPPART_STABILIZER, 0 },
      152, 0x11F5, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 },
    { 0x265, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { ROBOT_COMPONENT_TOP, 0 },
      ROBOT_COMPONENT_MESSAGE, -1, 1024.0f, -45.0f, 45.0f, 102400.0f, 1, 0x100 },
    { 0x266, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { ROBOT_COMPONENT_RIGHT, 0 },
      ROBOT_COMPONENT_MESSAGE, -1, 1024.0f, -45.0f, 45.0f, 102400.0f, 1, 0x100 },
    { 0x267, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { ROBOT_COMPONENT_LEFT, 0 },
      ROBOT_COMPONENT_MESSAGE, -1, 1024.0f, -45.0f, 45.0f, 102400.0f, 1, 0x100 },
    { 0x27E, TRUE, { COLLECTABLE_SHARED_ITEM, COLLECTABLE_SHARED_ITEM }, { 20, 21 },
      -1, 0x11EE, 1024.0f, -45.0f, 45.0f, 62500.0f, 0, 0 },
    { 0x2C1, FALSE, { COLLECTABLE_SHARED_ITEM, COLLECTABLE_NONE }, { 22, 0 },
      SHARED_ITEM_MESSAGE, 0x11EF, 1024.0f, -45.0f, 45.0f, 62500.0f, 0, 0x100 },
    { 0x2ED, FALSE, { COLLECTABLE_GAME_FLAG, COLLECTABLE_NONE }, { 65, 0 },
      GAME_FLAG_MESSAGE, 15, 1024.0f, -45.0f, 45.0f, 62500.0f, 0, 0x100 },
    { 0x2DB, FALSE, { COLLECTABLE_SHARED_ITEM, COLLECTABLE_PLAYER_WEAPON }, { 23, 5 },
      -1, 15, 1024.0f, -45.0f, 45.0f, 90000.0f, 1, 0x100 },
    { 0x2DC, FALSE, { COLLECTABLE_SHARED_ITEM, COLLECTABLE_PLAYER_WEAPON }, { 24, 5 },
      -1, 15, 1024.0f, -45.0f, 45.0f, 90000.0f, 1, 0x100 },
    { 0x2DD, FALSE, { COLLECTABLE_SHARED_ITEM, COLLECTABLE_PLAYER_WEAPON }, { 25, 5 },
      -1, 15, 1024.0f, -45.0f, 45.0f, 90000.0f, 1, 0x100 },
    { -1, FALSE, { 255, 255 }, { 0, 0 },
      -1, -1, 1024.0f, -45.0f, 45.0f, 40000.0f, 0, 0 }, // Default
};

void collectableInit(Object *obj, UNUSED LevelObjectEntryCommon *entry) {
    OBJ_MODEL_INDEX(obj) = 0;
    obj->unk88 = TRUE;
}

void collectableControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 collected[COLLECTABLE_ID_COUNT];
    s32 ditty;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 sound;
    CollectablePlayer *player;
    Collectable *collectable;
    Object *playerObj;

    if (OBJ_MODEL_INDEX(obj) == 0) {
        playerObj = objGetPlayerNo(0);
        if (playerObj == NULL) {
            objFreeObject(obj);
            return;
        }
        player = (CollectablePlayer *) playerObj->racer;
        collectable = gCollectables;
        while (collectable->objectID != -1 && collectable->objectID != obj->unk4A) {
            collectable++;
        }
        // Check for an item that was collected earlier.
        if (obj->unk88) {
            i = COLLECTABLE_ID_COUNT;
            while (i--) {
                switch (collectable->types[i]) {
                    case COLLECTABLE_GAME_FLAG:
                        collected[i] = mainGetGameFlag(collectable->ids[i]);
                        break;
                    case COLLECTABLE_PLAYER_ITEM:
                        collected[i] = mainPlayerHas(player->playerIndex, player->character, collectable->ids[i]);
                        break;
                    case COLLECTABLE_PLAYER_WEAPON:
                        collected[i] =
                            mainPlayerHasWeapon(player->playerIndex, player->character, collectable->ids[i]);
                        break;
                    case COLLECTABLE_SHARED_ITEM:
                        collected[i] = mainAnyoneHas(collectable->ids[i]);
                        break;
                    default:
                        collected[i] = FALSE;
                        break;
                }
            }
            if (collected[0] || collected[1]) {
                if (collectable->keepObject) {
                    OBJ_MODEL_INDEX(obj) = 1;
                } else {
                    objFreeObject(obj);
                }
            }
            obj->unk88 = FALSE;
        }
        obj->segment.trans.rotation.y_rotation += collectable->spinSpeed * updateRate;
        dx = obj->segment.trans.x_position - playerObj->segment.trans.x_position;
        dy = obj->segment.trans.y_position - playerObj->segment.trans.y_position;
        dz = obj->segment.trans.z_position - playerObj->segment.trans.z_position;
        if (collectable->particleTriggers) {
            if (dx * dx + dz * dz < collectable->triggerRadiusSquared) {
                obj->unk84 = collectable->particleTriggers;
            } else {
                obj->unk84 = 0;
            }
            partUpdateTriggers(obj, updateRate);
        }
        if (dx * dx + dz * dz < collectable->radiusSquared && dy > collectable->minHeight &&
            dy < collectable->maxHeight) {
            switch (collectable->types[0]) {
                case COLLECTABLE_GAME_FLAG:
                    mainSetGameFlag(collectable->ids[0], TRUE);
                    break;
                case COLLECTABLE_PLAYER_ITEM:
                case COLLECTABLE_SHARED_ITEM:
                    mainPlayerCollected(player->playerIndex, player->character, collectable->ids[0]);
                    break;
            }
            if (collectable->message != COLLECTABLE_NO_MESSAGE) {
                instQueueMsg(player, collectable->message);
            }
            sound = collectable->sound;
            if (sound != COLLECTABLE_NO_SOUND) {
                if (sound & COLLECTABLE_SOUND_EFFECT) {
                    amSndPlay(sound & ~COLLECTABLE_SOUND_EFFECT, NULL);
                } else {
                    amDittyPlay(sound);
                }
            } else if (collectable->objectID >= OBJECT_ROBOT_COMPONENT_TOP &&
                       collectable->objectID <= OBJECT_ROBOT_COMPONENT_LEFT) {
                ditty = mainGetGameFlag(ROBOT_COMPONENT_TOP) + mainGetGameFlag(ROBOT_COMPONENT_RIGHT) +
                        mainGetGameFlag(ROBOT_COMPONENT_LEFT);
                amDittyPlay(ditty + DITTY_ROBOT_COMPONENT);
            }
            if (collectable->keepObject) {
                OBJ_MODEL_INDEX(obj) = 1;
            } else {
                objFreeObject(obj);
            }
        }
    }
}
