// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define levelGetLevel rl_levelGetLevel
#define mainGetNextCharacter rl_mainGetNextCharacter
#define mainGetGameCharacter rl_mainGetGameCharacter
#define hitInitObjectHit rl_hitInitObjectHit
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define camPushModelMtx rl_camPushModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define texDPInit rl_texDPInit

#include "common.h"
#include "camera.h"
#include "level.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "textures.h"

// Named by diRcpDmaOffsets in src/diRcp.c. Sets the matrix and vertex offsets.
#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                       \
    {                                                                                  \
        Gfx *_g = (Gfx *) (pkt);                                                       \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);     \
        _g->words.w1 = (unsigned int) (vtxOffset);                                     \
    }

#define BEHAVIOR_BLASTDOOR 129

typedef enum BlastdoorState {
    BLASTDOOR_CLOSED,
    BLASTDOOR_OPEN,
    BLASTDOOR_CLOSING,
    BLASTDOOR_OPENING
} BlastdoorState;

// What must hold for a door to start open.
typedef enum BlastdoorCondition {
    BLASTDOOR_CONDITION_ALWAYS = 1,
    BLASTDOOR_CONDITION_LEVEL_SET,
    BLASTDOOR_CONDITION_LEVEL_CLEAR,
    BLASTDOOR_CONDITION_CHARACTER_0,
    BLASTDOOR_CONDITION_CHARACTER_1,
    BLASTDOOR_CONDITION_CHARACTER_2
} BlastdoorCondition;

typedef struct BlastdoorEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 id;
    /* 0x0B */ u8 rotation;
    /* 0x0C */ s16 scale;
    /* 0x0E */ u8 brightness;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 condition;
    /* 0x11 */ u8 distance;
    /* 0x12 */ u8 openTime;  // Tenths of a second.
    /* 0x13 */ u8 closeTime; // Tenths of a second.
} BlastdoorEntry;

typedef struct Blastdoor {
    /* 0x00 */ u8 id;
    /* 0x01 */ u8 state;
    /* 0x02 */ u8 brightness;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ f32 distance;
    /* 0x08 */ f32 openSpeed;
    /* 0x0C */ f32 closeSpeed;
    /* 0x10 */ f32 offset;
    /* 0x14 */ f32 velocity;
} Blastdoor;

typedef struct BlastdoorHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
} BlastdoorHit;

typedef struct BlastdoorModelInstance {
    /* 0x00 */ ObjectModel_JFG *objModel;
    /* 0x04 */ Vertex *vertices;
} BlastdoorModelInstance;

#define OBJ_HIT(obj) ((BlastdoorHit *) (obj)->unk4C)
#define OBJ_MODELS(obj) ((BlastdoorModelInstance **) (obj)->sprites)

s32 mainGetNextCharacter(void);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);

extern s32 rl_blastdoorOpen(s32 condition); // blastdoorInit calls this through the import table.

void blastdoorStatus(s32 id, s32 open) {
    s32 first;
    s32 last;
    Object **objList;
    Object *obj;
    Blastdoor *door;

    objList = objGetObjList(&first, &last);
    last -= first;
    objList = &objList[first];
    while (last--) {
        obj = *objList++;
        if (obj->behaviorId == BEHAVIOR_BLASTDOOR) {
            door = (Blastdoor *) obj->racer;
            if (id == door->id) {
                if (open == TRUE) {
                    if (door->state == BLASTDOOR_CLOSING || door->state == BLASTDOOR_CLOSED) {
                        door->state = BLASTDOOR_OPENING;
                    }
                } else {
                    if (door->state == BLASTDOOR_OPENING || door->state == BLASTDOOR_OPEN) {
                        door->state = BLASTDOOR_CLOSING;
                    }
                }
            }
        }
    }
}

s32 blastdoorOpen(s32 condition) {
    LevelHeader *level;
    MultiCharacter *character;

    level = levelGetLevel();
    character = mainGetGameCharacter(0, mainGetNextCharacter());
    switch (condition) {
        case BLASTDOOR_CONDITION_LEVEL_SET:
            if (level->unk107 != 0) {
                return TRUE;
            }
            break;
        case BLASTDOOR_CONDITION_LEVEL_CLEAR:
            if (level->unk107 == 0) {
                return TRUE;
            }
            break;
        case BLASTDOOR_CONDITION_CHARACTER_0:
            if (character->unk4.lower5 == 0) {
                return TRUE;
            }
            break;
        case BLASTDOOR_CONDITION_CHARACTER_1:
            if (character->unk4.lower5 == 1) {
                return TRUE;
            }
            break;
        case BLASTDOOR_CONDITION_CHARACTER_2:
            if (character->unk4.lower5 == 2) {
                return TRUE;
            }
            break;
        case BLASTDOOR_CONDITION_ALWAYS:
            return TRUE;
    }
    return FALSE;
}

#ifdef VERSION_pal
#define BLASTDOOR_TICKS_PER_TENTH 5
#else
#define BLASTDOOR_TICKS_PER_TENTH 6
#endif

void blastdoorInit(Object *obj, BlastdoorEntry *entry) {
    Blastdoor *door;

    door = (Blastdoor *) obj->racer;
    door->id = entry->id;
    obj->segment.trans.rotation.y_rotation = entry->rotation << 8;
    obj->segment.trans.scale = entry->scale * 0.01f;
    door->brightness = entry->brightness;
    door->unk3 = entry->unkF;
    door->distance = entry->distance * 4;
    door->openSpeed = door->distance / (entry->openTime * BLASTDOOR_TICKS_PER_TENTH);
    door->closeSpeed = -door->distance / (entry->closeTime * BLASTDOOR_TICKS_PER_TENTH);
    if (rl_blastdoorOpen(entry->condition)) {
        door->state = BLASTDOOR_OPEN;
        door->offset = door->distance;
    } else {
        door->state = BLASTDOOR_CLOSED;
        door->offset = 0.0f;
    }
    door->velocity = 0.0f;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, obj->segment.trans.scale * 32.0f, obj->segment.trans.scale * 32.0f, -1.0f,
                     1.0f, 1);
}

void blastdoorControl(Object *obj, s32 updateRate) {
    Blastdoor *door;

    door = (Blastdoor *) obj->racer;
    switch (door->state) {
        case BLASTDOOR_OPENING:
            OBJ_HIT(obj)->flags &= ~1;
            door->velocity += (door->openSpeed - door->velocity) * (1.0f - Powerf(0.95f, updateRate));
            door->offset += door->velocity * updateRate;
            if (door->distance <= door->offset) {
                door->offset = door->distance;
                door->state = BLASTDOOR_OPEN;
                door->velocity = 0.0f;
            }
            break;
        case BLASTDOOR_CLOSING:
            door->velocity += (door->closeSpeed - door->velocity) * (1.0f - Powerf(0.95f, updateRate));
            door->offset += door->velocity * updateRate;
            if (door->offset <= 0.0f) {
                door->offset = 0.0f;
                door->velocity = 0.0f;
                door->state = BLASTDOOR_CLOSED;
                OBJ_HIT(obj)->flags |= 1;
            }
            break;
        case BLASTDOOR_OPEN:
            OBJ_HIT(obj)->flags &= ~1;
            break;
        case BLASTDOOR_CLOSED:
            OBJ_HIT(obj)->flags |= 1;
            break;
    }
}

void blastdoorDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj) {
    f32 x;
    f32 z;
    f32 offsetZ;
    f32 offsetX;
    BlastdoorModelInstance *model;
    Blastdoor *door;

    door = (Blastdoor *) obj->racer;
    x = obj->segment.trans.x_position;
    z = obj->segment.trans.z_position;
    offsetZ = Sinf(obj->segment.trans.rotation.y_rotation) * door->offset;
    offsetX = Cosf(obj->segment.trans.rotation.y_rotation) * door->offset;
    gDPPipeSync((*dList)++);
    gDPSetPrimColor((*dList)++, 0, 0, door->brightness, door->brightness, door->brightness, obj->segment.opacity);

    // First half of the door.
    obj->segment.trans.x_position = x - offsetX;
    obj->segment.trans.z_position = z + offsetZ;
    model = OBJ_MODELS(obj)[1];
    gSPDmaOffsets((*dList)++, 0, OS_K0_TO_PHYSICAL(model->vertices));
    camPushModelMtx(dList, mtx, &obj->segment.trans, 1.0f, 0.0f);
    if (obj->segment.opacity == 255) {
        gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->objModel->unk74));
    } else {
        gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->objModel->unk78));
    }

    // Second half, moved the other way.
    obj->segment.trans.x_position = x + offsetX;
    obj->segment.trans.z_position = z - offsetZ;
    model = OBJ_MODELS(obj)[2];
    gSPDmaOffsets((*dList)++, 0, OS_K0_TO_PHYSICAL(model->vertices));
    camPushModelMtx(dList, mtx, &obj->segment.trans, 1.0f, 0.0f);
    if (obj->segment.opacity == 255) {
        gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->objModel->unk74));
    } else {
        gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->objModel->unk78));
    }

    gSPDmaOffsets((*dList)++, 0, 0);
    camRestoreModelMtx(dList);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    texDPInit(dList);
    obj->segment.trans.x_position = x;
    obj->segment.trans.z_position = z;
}
