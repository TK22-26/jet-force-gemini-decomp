// RunLink resolves these imports on load.
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objGetPlayerNo rl_objGetPlayerNo
#define mainGetGameCharacter rl_mainGetGameCharacter
#define amSndPlay rl_amSndPlay
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "audio.h"
#include "objects.h"
#include "runLink.h"

#ifdef VERSION_jpn
#define ROBOT_TOKEN_MAX 999
#else
#define ROBOT_TOKEN_MAX 32000
#endif
#define SOUND_TOKEN_COLLECTED 491

typedef struct TokenPlayer {
    /* 0x00 */ s8 playerIndex;
    /* 0x01 */ s8 character;
} TokenPlayer;

Object *objGetPlayerNo(s32 playerNo);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void objFreeObject(Object *obj);

s32 __MODULE00119 = 119;
extern s32 rl___MODULE00119; // The same word, reached through the import table.

void robotTokenControl(Object *obj, s32 updateRate) {
    Object *playerObj;
    TokenPlayer *player;
    MultiCharacter *character;
    f32 dx;
    f32 dy;
    f32 dz;

    runlinkSetDestructTimer(rl___MODULE00119, 2, 2);
    obj->segment.trans.rotation.y_rotation += updateRate << 8;
    playerObj = objGetPlayerNo(0);
    if (playerObj != NULL) {
        player = (TokenPlayer *) playerObj->racer;
        if (player != NULL) {
            dx = obj->segment.trans.x_position - playerObj->segment.trans.x_position;
            dy = obj->segment.trans.y_position - playerObj->segment.trans.y_position;
            dz = obj->segment.trans.z_position - playerObj->segment.trans.z_position;
            if (dx * dx + dy * dy + dz * dz < 1600.0f) {
                character = mainGetGameCharacter(player->playerIndex, player->character);
                if (character->unk12 < ROBOT_TOKEN_MAX) {
                    character->unk12++;
                }
                amSndPlay(SOUND_TOKEN_COLLECTED, NULL);
                objFreeObject(obj);
            }
        }
    }
}
