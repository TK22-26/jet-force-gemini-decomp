// RunLink resolves these imports on load.
#define hitInitObjectHit rl_hitInitObjectHit
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objGetPlayerNo rl_objGetPlayerNo
#define mainPlayerHas rl_mainPlayerHas
#define objFreeObject rl_objFreeObject
#define mainPlayerCollected rl_mainPlayerCollected
#define amSndPlay rl_amSndPlay
#define instQueueMsg rl_instQueueMsg

#include "common.h"
#include "audio.h"
#include "objects.h"
#include "runLink.h"

#define KEY_FIRST_OBJECT_ID 600
#ifdef VERSION_pal
#define KEY_FIRST_MESSAGE 0x171
#else
#define KEY_FIRST_MESSAGE 0x170
#endif
#define SOUND_KEY_COLLECTED 500

typedef struct KeyEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 padA;
    /* 0x0B */ u8 scale;
} KeyEntry;

typedef struct KeyData {
    /* 0x00 */ u8 item;
} KeyData;

typedef struct KeyHeader {
    /* 0x00 */ f32 scale;
} KeyHeader;

typedef struct KeyPlayer {
    /* 0x00 */ s8 playerIndex;
    /* 0x01 */ s8 character;
} KeyPlayer;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
Object *objGetPlayerNo(s32 playerNo);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
void mainPlayerCollected(s32 playerIndex, s32 character, s32 item);
void objFreeObject(Object *obj);
void instQueueMsg(KeyPlayer *player, s32 message);

s32 __MODULE00108 = 108;
extern s32 rl___MODULE00108; // The same word, reached through the import table.

void keyInit(Object *obj, KeyEntry *entry) {
    KeyData *data;
    f32 scale;

    data = (KeyData *) obj->racer;
    data->item = obj->unk4A - KEY_FIRST_OBJECT_ID;
    scale = entry->scale / 64.0f;
    if (scale < 0.1f) {
        scale = 0.1f;
    }
    obj->segment.trans.scale = ((KeyHeader *) obj->segment.header)->scale * scale;
    hitInitObjectHit(obj, -1, 1, 1, 0, 0, 0, 30.0f, 30.0f, -1.0f, 1.0f, 17);
}

void keyControl(Object *obj, s32 updateRate) {
    f32 dx;
    f32 dz;
    f32 distance;
    Object *playerObj;
    KeyPlayer *player;
    KeyData *data;

    runlinkSetDestructTimer(rl___MODULE00108, 2, 2);
    data = (KeyData *) obj->racer;
    obj->segment.trans.rotation.y_rotation += updateRate << 7;
    playerObj = objGetPlayerNo(0);
    if (playerObj != NULL) {
        player = (KeyPlayer *) playerObj->racer;
        if (mainPlayerHas(player->playerIndex, player->character, data->item)) {
            objFreeObject(obj);
        } else {
            dx = playerObj->segment.trans.x_position - obj->segment.trans.x_position;
            dz = playerObj->segment.trans.z_position - obj->segment.trans.z_position;
            distance = dx * dx + dz * dz;
            if (distance < 1024.0f &&
                obj->segment.trans.y_position + -45.0f < playerObj->segment.trans.y_position &&
                playerObj->segment.trans.y_position < obj->segment.trans.y_position + 45.0f) {
                mainPlayerCollected(player->playerIndex, player->character, data->item);
                amSndPlay(SOUND_KEY_COLLECTED, NULL);
                instQueueMsg(player, data->item + KEY_FIRST_MESSAGE);
            }
        }
    }
}
