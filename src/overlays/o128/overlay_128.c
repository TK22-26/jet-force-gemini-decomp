// RunLink resolves these imports on load.
#define mainGetGameFlag rl_mainGetGameFlag
#define objAnimSetMove rl_objAnimSetMove
#define hitInitObjectHit rl_hitInitObjectHit
#define objGetPlayerNo rl_objGetPlayerNo
#define mainSetGameFlag rl_mainSetGameFlag
#define amDittyPlay rl_amDittyPlay
#define instQueueMsg rl_instQueueMsg
#define modSetTextureFrame rl_modSetTextureFrame
#define objAnimDframe rl_objAnimDframe

#include "common.h"
#include "objects.h"

#define DITTY_TOTEM_POLE 29
#ifdef VERSION_pal
#define MESSAGE_TOTEM_POLE 445
#else
#define MESSAGE_TOTEM_POLE 444
#endif

typedef enum TotemPoleState {
    TOTEMPOLE_IDLE,
    TOTEMPOLE_ACTIVE
} TotemPoleState;

typedef struct TotemPoleEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 gameFlag;
    /* 0x0C */ u8 scale;
    /* 0x0D */ u8 angle;
    /* 0x0E */ u8 padE;
    /* 0x0F */ u8 radius;
    /* 0x10 */ s8 minY;
    /* 0x11 */ s8 maxY;
} TotemPoleEntry;

typedef struct TotemPoleData {
    /* 0x00 */ u16 gameFlag;
    /* 0x02 */ s8 state;
    /* 0x04 */ f32 radius;
    /* 0x08 */ f32 minY;
    /* 0x0C */ f32 maxY;
} TotemPoleData;

typedef struct TotemPoleHeader {
    /* 0x00 */ f32 scale;
} TotemPoleHeader;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 mainGetGameFlag(s32 flag);
void mainSetGameFlag(s32 flag, s32 value);
Object *objGetPlayerNo(s32 playerNo);
s32 objAnimSetMove(Object *obj, s32 anim, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
void amDittyPlay(u8 seqID);
void instQueueMsg(void *player, s32 message);
void modSetTextureFrame(void *model, s32 texture, s32 frame);

void totemPoleInit(Object *obj, TotemPoleEntry *entry) {
    TotemPoleData *data;

    data = (TotemPoleData *) obj->racer;
    obj->segment.trans.scale = ((TotemPoleHeader *) obj->segment.header)->scale * (entry->scale * 0.05f);
    obj->segment.trans.rotation.y_rotation = entry->angle << 8;
    data->gameFlag = entry->gameFlag;
    if (mainGetGameFlag(entry->gameFlag)) {
        objAnimSetMove(obj, 0, 1.0f);
        data->state = TOTEMPOLE_ACTIVE;
    } else {
        objAnimSetMove(obj, 0, 0.0f);
        data->state = TOTEMPOLE_IDLE;
    }
    data->radius = entry->radius;
    data->minY = obj->segment.trans.y_position + entry->minY;
    data->maxY = obj->segment.trans.y_position + entry->maxY;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
}

void totemPoleControl(Object *obj, s32 updateRate) {
    Object *playerObj;
    void *player;
    TotemPoleData *data;
    f32 dx;
    f32 dz;
    f32 y;

    data = (TotemPoleData *) obj->racer;
    switch (data->state) {
        case TOTEMPOLE_IDLE:
            playerObj = objGetPlayerNo(0);
            player = playerObj->racer;
            dx = playerObj->segment.trans.x_position - obj->segment.trans.x_position;
            dz = playerObj->segment.trans.z_position - obj->segment.trans.z_position;
            y = playerObj->segment.trans.y_position;
            if (dx * dx + dz * dz < data->radius * data->radius && y < data->maxY && data->minY < y) {
                data->state = TOTEMPOLE_ACTIVE;
                mainSetGameFlag(data->gameFlag, 1);
                amDittyPlay(DITTY_TOTEM_POLE);
                instQueueMsg(player, MESSAGE_TOTEM_POLE);
            }
            break;
        case TOTEMPOLE_ACTIVE:
            modSetTextureFrame(obj->sprites[0], 0, 0x100);
            objAnimDframe(obj, 0.017f, updateRate);
            break;
    }
}
