#include "common.h"
#include "audio.h"
#include "camera.h"
#include "math/math.h"
#include "memory.h"
#include "objects.h"
#include "textures.h"
#include "track.h"

#define DOOR_FLAG_OPEN      0x01
#define DOOR_FLAG_MOVING    0x02
#define DOOR_FLAG_OPENING   0x04
#define DOOR_FLAG_LOCKED    0x08
#define DOOR_FLAG_REMOTE    0x10
#define DOOR_FLAG_MESSAGE   0x80

#define DOOR_BEHAVIOR 7

/* Level entries. */
typedef struct SpranimEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 animFlags;
    /* 0x0B */ u8 scale;
    /* 0x0C */ u8 frame;
} SpranimEntry;

typedef struct EffectboxEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 halfWidth;
    /* 0x0B */ u8 halfHeight;
    /* 0x0C */ u8 halfDepth;
    /* 0x0D */ u8 angle;
    /* 0x0E */ u8 effect;
    /* 0x0F */ u8 strength;
} EffectboxEntry;

typedef struct AnimEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s8 batch;
    /* 0x0B */ s8 speedU;
    /* 0x0C */ s8 speedV;
} AnimEntry;

typedef struct RangetriggerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 radius;
    /* 0x0C */ u16 triggers;
} RangetriggerEntry;

/* Per object data. */
typedef struct AnimData {
    /* 0x00 */ s16 block;
    /* 0x02 */ s16 batch;
    /* 0x04 */ s16 speedU;
    /* 0x06 */ s16 speedV;
    /* 0x08 */ s16 offsetU;
    /* 0x0A */ s16 offsetV;
} AnimData;

typedef struct TexscrollData {
    /* 0x00 */ s16 texture;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 speedU;
    /* 0x06 */ s16 speedV;
    /* 0x08 */ s16 offsetU;
    /* 0x0A */ s16 offsetV;
} TexscrollData;

typedef struct ExitData {
    /* 0x00 */ f32 normalX;
    /* 0x04 */ f32 normalY;
    /* 0x08 */ f32 normalZ;
    /* 0x0C */ f32 distance;
    /* 0x10 */ s32 radius;
    /* 0x14 */ s16 type;
    /* 0x16 */ s16 usePlane;
} ExitData;

typedef struct ExitCondition {
    /* 0x00 */ u8 flag1;
    /* 0x01 */ u8 value1;
    /* 0x02 */ u8 flag2;
    /* 0x03 */ u8 value2;
} ExitCondition;

typedef struct DoorData {
    /* 0x00 */ f32 baseY;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ SoundMask *moveSound;
    /* 0x0C */ SoundMask *loopSound;
    /* 0x10 */ s32 rotation;
    /* 0x14 */ f32 openSpeed;
    /* 0x18 */ f32 closeSpeed;
    /* 0x1C */ f32 openedSpeed;
    /* 0x20 */ f32 closedSpeed;
    /* 0x24 */ f32 animSpeed;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s16 maxRotation;
    /* 0x2E */ s16 baseYRotation;
    /* 0x30 */ s16 baseXRotation;
    /* 0x32 */ s16 rotationSpeed;
    /* 0x34 */ s16 height;
    /* 0x36 */ s16 maxHeight;
    /* 0x38 */ s16 moveSoundId;
    /* 0x3A */ s16 loopSoundId;
    /* 0x3C */ s16 stopSoundId;
    /* 0x3E */ u16 flags;
    /* 0x40 */ u16 radius;
    /* 0x42 */ u8 type;
    /* 0x43 */ u8 key;
    /* 0x44 */ u8 id;
    /* 0x45 */ u8 speed;
    /* 0x46 */ u8 openAnim;
    /* 0x47 */ u8 closeAnim;
    /* 0x48 */ u8 openedAnim;
    /* 0x49 */ u8 closedAnim;
    /* 0x4A */ u8 openers;
    /* 0x4B */ u8 characters;
} DoorData;

typedef struct DoorSwitchData {
    /* 0x00 */ f32 animSpeed;
    /* 0x04 */ Object *door;
    /* 0x08 */ u8 state;
    /* 0x09 */ u8 camera;
    /* 0x0A */ u8 timer;
    /* 0x0B */ u8 playDitty;
    /* 0x0C */ u8 followDoor;
} DoorSwitchData;

/* The player fields that these behaviours touch. */
typedef struct PlayerData {
    /* 0x000 */ s8 playerIndex;
    /* 0x001 */ s8 character;
    /* 0x002 */ u8 pad2[0xF2];
    /* 0x0F4 */ Object *exit;
    /* 0x0F8 */ u8 padF8[0x16];
    /* 0x10E */ s16 invisibleTimer;
    /* 0x110 */ u8 pad110[0x79];
    /* 0x189 */ s8 unk189;
    /* 0x18A */ u8 pad18A[0xA];
    /* 0x194 */ u8 effect;
    /* 0x195 */ u8 effectStrength;
    /* 0x196 */ s8 exitTimer;
    /* 0x197 */ u8 pad197[0x11];
    /* 0x1A8 */ Object *autoAimTargets[6];
    /* 0x1C0 */ u8 unk1C0[6]; /* parallel to autoAimTargets, 0xFF when empty */
    /* 0x1C6 */ u8 pad1C6[0x346];
    /* 0x50C */ s32 unk50C;
} PlayerData;

typedef struct TrackBatch {
    /* 0x00 */ u8 textureIndex;
    /* 0x01 */ u8 pad1[7];
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[6];
} TrackBatch;

typedef struct TrackBlock {
    /* 0x00 */ Vertex *vertices;
    /* 0x04 */ Triangle *triangles;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ TrackBatch *batches;
    /* 0x10 */ u8 pad10[0x18];
    /* 0x28 */ s16 numberOfBatches;
    /* 0x2A */ u8 pad2A[0x1E];
} TrackBlock;

typedef struct Track {
    /* 0x00 */ TextureInfo *textures;
    /* 0x04 */ TrackBlock *blocks;
} Track;

typedef struct AnimatedTexture {
    /* 0x00 */ s16 offset;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s32 flags;
} AnimatedTexture;

typedef struct SwitchModel {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u8 numberOfBatches;
} SwitchModel;

typedef struct SwitchModelInstance {
    /* 0x00 */ SwitchModel *model;
    /* 0x04 */ u8 pad4[0x70];
    /* 0x74 */ AnimatedTexture *textures;
} SwitchModelInstance;

typedef struct DoorHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 flags;
} DoorHit;

#define OBJ_DATA(obj, type) ((type *) (obj)->racer)
#define OBJ_ENTRY(obj, type) ((type *) (obj)->segment.unk3C)
#define OBJ_HEADER_SCALE(obj) (*(f32 *) (obj)->segment.header)
#define OBJ_ANIM_ID(obj) (*(s8 *) &(obj)->segment.pad3A[1])
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_SWITCH_MODEL(obj) (((SwitchModelInstance **) (obj)->sprites)[OBJ_MODEL_INDEX(obj)])
#define OBJ_UNK8C(obj) (*(s32 *) (obj)->pad8C)

extern ExitCondition D_800A1120_A1D20[];
extern s16 D_800A1180_A1D80[];

s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void objFreeObject(Object *obj);
Object **objGetPlayerlist(s32 *count);
Object **objGetAnimPlayerlist(s32 *count);
Object *objGetClosestControlType(f32 x, f32 y, f32 z, u8 type);
s32 objAnimSetMove(Object *obj, s32 anim, f32 frame);
s32 objAnimDframe(Object *obj, f32 speed, f32 updateRate);
Track *trackGetTrack(void);
s32 trackGetBlock(f32 x, f32 y, f32 z);
void trackSkySet(s32 skyDome);
void trackAddTextureScroll(s32 texture, s32 u, s32 v);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
void partUpdateTriggers(Object *obj, s32 updateRate);
s32 mainGetGameFlag(s32 flag);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
void amDittyPlay(u8 seqID);
void instLockMsg(PlayerData *player, s32 message);
void instUnlockMsg(PlayerData *player);
void cutcameraActivate(s32 id);
void animControl(Object *obj, s32 updateRate);

/* Animation, limb, droplet and pickup behaviours. */

typedef struct AnimplayerEntry {
    /* 0x00 */ s16 objectID;
} AnimplayerEntry;

typedef struct AnimtriggerEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 enterRadius;
    /* 0x0C */ u16 leaveRadius;
    /* 0x0E */ u8 hitType;
    /* 0x0F */ u8 sequence;
    /* 0x10 */ u8 flags;
    /* 0x11 */ u8 stopOnLeave;
    /* 0x12 */ s16 pathSound;
    /* 0x14 */ s16 sound;
} AnimtriggerEntry;

typedef struct MuzzleFlashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
} MuzzleFlashEntry;

typedef struct SeveredLimbEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0C */ Object *owner;
    /* 0x10 */ u8 firstPart;
    /* 0x11 */ u8 lastPart;
    /* 0x12 */ u8 type;
} SeveredLimbEntry;

typedef struct DropletEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotation[2];
    /* 0x0E */ u8 checkInterval;
    /* 0x10 */ f32 speed;
} DropletEntry;

typedef struct SplashEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0C */ f32 speed;
} SplashEntry;

typedef struct WaterbubbleEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 angle;
    /* 0x0C */ f32 speed;
    /* 0x10 */ f32 surfaceY;
} WaterbubbleEntry;

typedef struct InvisibilityEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s8 duration;
    /* 0x0B */ s8 respawn;
} InvisibilityEntry;

typedef struct AnimplayerData {
    /* 0x00 */ u8 pad0[0x4C];
    /* 0x4C */ s16 objectID;
    /* 0x4E */ s16 tiltList[7];
} AnimplayerData;

typedef struct AnimdroidData {
    /* 0x00 */ s32 angle;
    /* 0x04 */ s16 tiltList[3];
} AnimdroidData;

typedef struct MuzzleFlashData {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
} MuzzleFlashData;

typedef struct SeveredLimbData {
    /* 0x00 */ Object *owner;
    /* 0x04 */ void *vertices;
    /* 0x08 */ void *triangles;
    /* 0x0C */ void *limbModel;
    /* 0x10 */ void *stumpModel;
    /* 0x14 */ s16 timer;
    /* 0x16 */ u8 pad16;
    /* 0x17 */ u8 type;
    /* 0x18 */ s16 spinY;
    /* 0x1A */ s16 spinX;
    /* 0x1C */ s16 spinZ;
    /* 0x1E */ u8 isDrone;
} SeveredLimbData;

typedef struct DropletData {
    /* 0x00 */ Vec3f lastPosition;
    /* 0x0C */ s16 checkTimer;
    /* 0x0E */ s16 checkInterval;
} DropletData;

typedef struct WaterbubbleData {
    /* 0x00 */ f32 scale;
    /* 0x04 */ f32 growth;
    /* 0x08 */ f32 riseSpeed;
    /* 0x0C */ f32 surfaceY;
} WaterbubbleData;

/* Stored in the object itself, from 0x88. */
typedef struct InvisibilityData {
    /* 0x00 */ s16 duration;
    /* 0x02 */ s16 respawn;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 opacity;
} InvisibilityData;

/* Object::unk7C */
typedef struct ObjectPhysics {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ u8 pad4[0x10];
    /* 0x14 */ f32 unk14;
} ObjectPhysics;

typedef struct LimbModelBatch {
    /* 0x00 */ u8 textureIndex;
    /* 0x01 */ s8 part;
    /* 0x02 */ u8 pad2[6];
    /* 0x08 */ s16 facesOffset;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ s32 flags;
} LimbModelBatch;

typedef struct LimbModel {
    /* 0x00 */ u8 pad0[0x16];
    /* 0x16 */ s16 numberOfBatches;
    /* 0x18 */ u8 pad18[0xC];
    /* 0x24 */ LimbModelBatch *batches;
} LimbModel;

typedef struct LimbModelInstance {
    /* 0x00 */ LimbModel *model;
} LimbModelInstance;

typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[0x2A];
    /* 0x2A */ s16 pickupAmmo;
} WeaponDef;

/* MultiCharacter, with the weapon arrays. */
typedef struct CharacterInventory {
    /* 0x00 */ u8 pad0[6];
    /* 0x06 */ u16 tribalHeads;
    /* 0x08 */ u16 droneHeads;
    /* 0x0A */ u16 weapons;
    /* 0x0C */ u8 padC[8];
    /* 0x14 */ u16 ammo[16];
    /* 0x34 */ u16 maxAmmo[16];
    /* 0x54 */ u8 pad54[0x1C];
    /* 0x70 */ u8 unk70;
} CharacterInventory;

typedef struct GlobalFlags {
    /* 0x00 */ u8 pad0[0x7A];
    /* 0x7A */ u8 droneHeadFlags;
} GlobalFlags;

typedef struct TrackIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ u8 pad10[0x14];
    /* 0x24 */ s32 flags;
} TrackIntersection;

#define OBJ_TARGETTED_BY(obj, player) ((obj)->pad8C[7 + (player)])
#define OBJ_UNKA8(obj) (((Object_Grenade *) (obj))->owner)
#define OBJ_BLOCK(obj) (*(s16 *) &(obj)->segment.pad2C[2])
#define OBJ_LIMB_MODEL(obj) (((LimbModelInstance **) (obj)->sprites)[OBJ_MODEL_INDEX(obj)])

extern GlobalFlags globalflags;

s32 explosionBlastHit(f32 x, f32 y, f32 z, f32 radius, s32 arg4);
void animseqStartPath(u8 pathId);
void animseqHoldPath(u8 pathId);
void animseqSndPlay(u8 pathId, s32 soundId);
void animseqSndStop(u8 pathId);
void animseqSetupGroup(s32 group);
void animseqPlay(void);
void animseqPause(void);
void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void modMakeLimbModel(void **limb, Object *obj, Object *owner, s32 arg3, s32 arg4, s32 firstPart, s32 lastPart);
s32 squadsIsTribal(s32 objectId);
CharacterInventory *mainGetGameCharacter(s32 playerIndex, s32 character);
void mainSaveGlobalFlags(void);
WeaponDef *controlGetWeaponDef(s32 weapon);
void instQueueMsg(PlayerData *player, s32 message);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
void *dropletAdd(f32 scale, f32 x, f32 y, f32 z, f32 groundY, f32 velX, f32 velY, f32 velZ);
Camera *camGetListPtr(void);

void spranimInit(Object *obj, SpranimEntry *entry) {
    f32 scale;

    scale = entry->scale & 0xFF;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale /= 64;
    obj->segment.trans.scale = OBJ_HEADER_SCALE(obj) * scale;
    obj->unk88 = entry->animFlags;
    obj->segment.unk28 = entry->frame;
}

void spranimControl(Object *obj, s32 updateRate) {
    s32 flags;

    flags = 9;
    texAnimateSprite(obj->sprites[0], &flags, obj->unk88, &obj->segment.unk28, updateRate);
}

void sprasjiInit(Object *obj, SpranimEntry *entry) {
    f32 scale;

    scale = entry->scale & 0xFF;
    if (scale < 10.0f) {
        scale = 10.0f;
    }
    scale /= 64;
    obj->segment.trans.scale = OBJ_HEADER_SCALE(obj) * scale;
}

void spranimOnceControl(Object *obj, s32 updateRate) {
    s32 flags;
    TextureSprite *sprite;
    f32 lastFrame;

    flags = 9;
    sprite = obj->sprites[0];
    lastFrame = obj->segment.unk28;
    texAnimateSprite(sprite, &flags, obj->unk88, &obj->segment.unk28, updateRate);
    if (obj->segment.unk28 < lastFrame) {
        objFreeObject(obj);
    }
}

void effectboxControl(Object *obj, s32 updateRate) {
    Object **players;
    s32 i;
    s32 count;
    f32 xDiff;
    f32 yDiff;
    f32 zDiff;
    f32 cosine;
    f32 sine;
    f32 width;
    f32 height;
    f32 depth;
    f32 temp;
    Object *player;
    EffectboxEntry *entry;
    PlayerData *data;

    entry = OBJ_ENTRY(obj, EffectboxEntry);
    players = objGetPlayerlist(&count);
    cosine = Cosf(-(entry->angle << 8));
    sine = Sinf(-(entry->angle << 8));
    width = entry->halfWidth * 3;
    height = entry->halfHeight * 3;
    depth = entry->halfDepth * 3;
    for (i = 0; i < count; i++) {
        player = players[i];
        xDiff = player->segment.trans.x_position - obj->segment.trans.x_position;
        yDiff = player->segment.trans.y_position - obj->segment.trans.y_position;
        zDiff = player->segment.trans.z_position - obj->segment.trans.z_position;
        if (-height < yDiff && yDiff < height) {
            temp = (xDiff * cosine) + (zDiff * sine);
            if (-width < temp && temp < width) {
                zDiff = (-xDiff * sine) + (zDiff * cosine);
                if (-depth < zDiff && zDiff < depth) {
                    data = OBJ_DATA(player, PlayerData);
                    zDiff = height / 2;
                    data->effect = entry->effect;
                    data->effectStrength = entry->strength;
                    if (zDiff < yDiff && data->effect == 1) {
                        yDiff = 1.0f - ((yDiff - zDiff) / zDiff);
                        data->effectStrength = data->effectStrength * yDiff;
                    }
                }
            }
        }
    }
}

void animInit(Object *obj, AnimEntry *entry, s32 keepOffset) {
    AnimData *data;
    Track *track;

    data = OBJ_DATA(obj, AnimData);
    track = trackGetTrack();
    data->batch = entry->batch;
    data->speedU = entry->speedU;
    data->speedV = entry->speedV;
    data->block = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                obj->segment.trans.z_position);
    if (keepOffset == 0) {
        data->offsetU = 0;
        data->offsetV = 0;
    }
    if (data->block != -1) {
        if (data->batch < 0) {
            data->batch = 0;
        }
        if (data->batch >= track->blocks[data->block].numberOfBatches) {
            data->batch = track->blocks[data->block].numberOfBatches - 1;
        }
    }
    animControl(obj, 0x20000);
}

void animControl(Object *obj, s32 updateRate) {
    Track *track;
    TrackBlock *block;
    AnimData *data;
    TrackBatch *batch;
    Triangle *tri;
    TextureHeader *texture;
    s32 i;
    s32 firstTri;
    s32 lastTri;
    s32 u;
    s32 v;
    s32 textureIndex;
    s32 width;
    s32 height;

    data = OBJ_DATA(obj, AnimData);
    u = data->speedU;
    v = data->speedV;
    u = (u * updateRate) << 4;
    v = (v * updateRate) << 4;
    data->offsetU += u;
    data->offsetV += v;
    u = data->offsetU >> 4;
    v = data->offsetV >> 4;
    data->offsetU &= 0xF;
    data->offsetV &= 0xF;
    if (data->block != -1) {
        track = trackGetTrack();
        block = &track->blocks[data->block];
        batch = &block->batches[data->batch];
        firstTri = batch[0].facesOffset;
        textureIndex = batch[0].textureIndex;
        lastTri = batch[1].facesOffset;
        if (textureIndex != 0xFF) {
            texture = track->textures[textureIndex].texture;
            width = texture->width << 7;
            height = texture->width << 7;
            for (i = firstTri; i < lastTri; i++) {
                tri = &block->triangles[i];
                if (!(tri->flags & TRI_FLAG_80)) {
                    if (tri->uv0.v > height * 2) {
                        tri->uv0.v -= height;
                        tri->uv1.v -= height;
                        tri->uv2.v -= height;
                    }
                    if (tri->uv0.v < 0) {
                        tri->uv0.v += height;
                        tri->uv1.v += height;
                        tri->uv2.v += height;
                    }
                    if (tri->uv0.u > width * 2) {
                        tri->uv0.u -= width;
                        tri->uv1.u -= width;
                        tri->uv2.u -= width;
                    }
                    if (tri->uv0.u < 0) {
                        tri->uv0.u += width;
                        tri->uv1.u += width;
                        tri->uv2.u += width;
                    }
                    tri->uv0.v += v;
                    tri->uv1.v += v;
                    tri->uv2.v += v;
                    tri->uv0.u += u;
                    tri->uv1.u += u;
                    tri->uv2.u += u;
                }
            }
        }
    }
}

void exitControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 count;
    s32 blocked;
    PlayerData *playerData;
    Object *player;
    ExitCondition *condition;
    s32 pad;
    Object *players[8];
    ExitData *data;
    Object *touching;

    data = OBJ_DATA(obj, ExitData);
    if (data->type >= 0 && data->type < 25) {
        condition = &D_800A1120_A1D20[data->type];
        if (condition->flag1 != 0xFF && mainGetGameFlag(condition->flag1) != condition->value1) {
            return;
        }
        if (condition->flag2 != 0xFF && mainGetGameFlag(condition->flag2) != condition->value2) {
            return;
        }
    }
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      data->radius, 0, players);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            player = players[i];
            touching = player;
            if (data->usePlane == 0 ||
                (data->normalX * player->segment.trans.x_position) + (data->normalY * player->segment.trans.y_position) +
                        (data->normalZ * player->segment.trans.z_position) + data->distance < 0.0f) {
                playerData = OBJ_DATA(touching, PlayerData);
                blocked = FALSE;
                switch (data->type) {
                    case 3:
                        if (playerData->character & 4) {
                            blocked = TRUE;
                        }
                        break;
                    case 4:
                        if (!(playerData->character & 4)) {
                            blocked = TRUE;
                        }
                        break;
                    case 5:
                        if (playerData->unk189 != 1) {
                            blocked = TRUE;
                        }
                        break;
                }
                if (!blocked) {
                    playerData->exit = obj;
                    playerData->exitTimer = -120;
                }
            }
        }
    }
}

void doorControl(Object *obj, s32 updateRate) {
    DoorData *door;
    Object *player;
    Object **lists[2];
    Object **list;
    Object *nearest;
    PlayerData *playerData;
    s32 counts[2];
    s32 i;
    s32 j;
    s32 character;
#ifdef VERSION_pal
    enum { CHARACTER_MESSAGE = 0x12A, LOCKED_MESSAGE = 0x207, FLAG_40_MESSAGE = 0x129 };
#else
    enum { CHARACTER_MESSAGE = 0x129, LOCKED_MESSAGE = 0x206, FLAG_40_MESSAGE = 0x128 };
#endif
    s32 message;
    f32 xDiff;
    f32 radius;
    f32 yDiff;
    f32 zDiff;
    f32 distance;
    f32 best;
    f32 startFrame;

    message = -1;
    door = OBJ_DATA(obj, DoorData);
    nearest = NULL;
    best = -100.0f;
    lists[0] = objGetPlayerlist(&counts[0]);
    lists[1] = objGetAnimPlayerlist(&counts[1]);
    radius = door->radius;
    radius *= radius;
    for (i = 0; i < 2; i++) {
        list = lists[i];
        for (j = 0; i < 2 && j < counts[i]; j++, list++) {
            player = *list;
            xDiff = player->segment.trans.x_position - obj->segment.trans.x_position;
            yDiff = player->segment.trans.y_position - door->baseY;
            zDiff = player->segment.trans.z_position - obj->segment.trans.z_position;
            distance = (xDiff * xDiff) + (yDiff * yDiff) + (zDiff * zDiff);
            if (distance < best || best < 0.0f) {
                best = distance;
                nearest = player;
            }
        }
    }
    if (nearest != NULL) {
        if (nearest->behaviorId == 0x33) {
            character = 0;
        } else {
            playerData = OBJ_DATA(nearest, PlayerData);
            character = playerData->character;
            if (character >= 4) {
                character -= 4;
            }
        }
        if (nearest->behaviorId == 1 && door->key >= 2 && (door->flags & DOOR_FLAG_LOCKED)) {
            if (mainPlayerHas(playerData->playerIndex, playerData->character, door->key - 2)) {
                door->flags &= ~DOOR_FLAG_LOCKED;
            }
        }
        if (door->characters & (1 << character)) {
            message = character + CHARACTER_MESSAGE;
        } else if ((door->characters & 0x80) && playerData->unk50C == 0) {
            message = character + CHARACTER_MESSAGE;
        } else if ((door->characters & 0x40) && !mainGetGameFlag(0)) {
            message = LOCKED_MESSAGE;
        } else if (!(door->flags & DOOR_FLAG_LOCKED)) {
            if (best < radius) {
                if (!(door->flags & DOOR_FLAG_OPEN)) {
                    if (!(door->flags & DOOR_FLAG_OPENING)) {
                        if (door->moveSoundId != 0) {
                            if (door->moveSound != NULL) {
                                amSndStopXYZ(door->moveSound);
                            }
                            amSndPlayXYZ(door->moveSoundId, obj->segment.trans.x_position,
                                         obj->segment.trans.y_position, obj->segment.trans.z_position, 4,
                                         &door->moveSound);
                        }
                        if (door->type == 5) {
                            objAnimSetMove(obj, door->openAnim, (door->openSpeed < 0.0f) ? 1.0f : 0.0f);
                            door->animSpeed = door->openSpeed;
                        }
                    }
                    door->flags |= DOOR_FLAG_MOVING | DOOR_FLAG_OPENING;
                }
            } else if ((door->flags & DOOR_FLAG_OPEN) && radius + 100.0f < best && door->type != 4) {
                if (!(door->flags & DOOR_FLAG_MOVING)) {
                    if (door->moveSoundId != 0) {
                        if (door->moveSound != NULL) {
                            amSndStopXYZ(door->moveSound);
                        }
                        amSndPlayXYZ(door->moveSoundId, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                     obj->segment.trans.z_position, 4, &door->moveSound);
                    }
                    startFrame = (door->closeSpeed < 0.0f) ? 1.0f : 0.0f;
                    objAnimSetMove(obj, door->closeAnim, startFrame);
                    door->animSpeed = door->closeSpeed;
                }
                door->flags &= ~DOOR_FLAG_OPEN;
                door->flags |= DOOR_FLAG_MOVING;
            }
        } else if (door->key >= 2) {
            message = D_800A1180_A1D80[door->key];
        } else if (door->flags & 0x20) {
            message = 0x96;
        } else if (door->flags & 0x40) {
            message = FLAG_40_MESSAGE;
        }

        if (best < 8000.0f) {
            if (!(door->flags & DOOR_FLAG_MESSAGE) && message != -1) {
                instLockMsg(playerData, message);
                door->flags |= DOOR_FLAG_MESSAGE;
            }
        } else if (best > 10000.0f && (door->flags & DOOR_FLAG_MESSAGE)) {
            instUnlockMsg(playerData);
            door->flags &= ~DOOR_FLAG_MESSAGE;
        }

        if (door->flags & DOOR_FLAG_MOVING) {
            if (door->loopSound == NULL && door->loopSoundId != 0) {
                amSndPlayXYZ(door->loopSoundId, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 1, &door->loopSound);
            }
            if (door->flags & DOOR_FLAG_OPENING) {
                switch (door->type) {
                    case 2:
                        door->rotation += door->rotationSpeed * updateRate;
                        if ((door->rotationSpeed < 0 && door->rotation < door->maxRotation) ||
                            (door->rotationSpeed > 0 && door->rotation > door->maxRotation)) {
                            door->rotation = door->maxRotation;
                            door->flags &= ~(DOOR_FLAG_MOVING | DOOR_FLAG_OPENING);
                            door->flags |= DOOR_FLAG_OPEN;
                        }
                        obj->segment.trans.rotation.y_rotation = door->baseYRotation + door->rotation;
                        break;
                    case 1:
                    case 3:
                        door->height += door->speed * updateRate;
                        if (door->height >= door->maxHeight) {
                            door->height = door->maxHeight;
                            door->flags &= ~(DOOR_FLAG_MOVING | DOOR_FLAG_OPENING);
                            door->flags |= DOOR_FLAG_OPEN;
                        }
                        break;
                    case 4:
                        door->rotation += door->rotationSpeed * updateRate;
                        if ((door->rotationSpeed < 0 && door->rotation < door->maxRotation) ||
                            (door->rotationSpeed > 0 && door->rotation > door->maxRotation)) {
                            door->rotation = door->maxRotation;
                            door->flags &= ~(DOOR_FLAG_MOVING | DOOR_FLAG_OPENING);
                            door->flags |= DOOR_FLAG_OPEN;
                        }
                        obj->segment.trans.rotation.x_rotation = door->baseXRotation + door->rotation;
                        break;
                    case 5:
                        if ((door->openSpeed > 0.0f && obj->segment.unk28 == 1.0f) ||
                            (door->openSpeed < 0.0f && obj->segment.unk28 == 0.0f)) {
                            door->flags &= ~(DOOR_FLAG_MOVING | DOOR_FLAG_OPENING);
                            door->flags |= DOOR_FLAG_OPEN;
                            if (door->openedAnim != 0xFF) {
                                objAnimSetMove(obj, door->openedAnim, 0.0f);
                                door->animSpeed = door->openedSpeed;
                            }
                        }
                        break;
                }
            } else {
                switch (door->type) {
                    case 2:
                        door->rotation -= door->rotationSpeed * updateRate;
                        if ((door->rotationSpeed < 0 && door->rotation > 0) ||
                            (door->rotationSpeed > 0 && door->rotation < 0)) {
                            door->rotation = 0;
                            door->flags &= ~(DOOR_FLAG_OPEN | DOOR_FLAG_MOVING);
                        }
                        obj->segment.trans.rotation.y_rotation = door->baseYRotation + door->rotation;
                        break;
                    case 1:
                    case 3:
                        door->height -= door->speed * updateRate;
                        if (door->height < 0) {
                            door->height = 0;
                            door->flags &= ~(DOOR_FLAG_OPEN | DOOR_FLAG_MOVING);
                        }
                        break;
                    case 5:
                        if ((door->closeSpeed > 0.0f && obj->segment.unk28 == 1.0f) ||
                            (door->closeSpeed < 0.0f && obj->segment.unk28 == 0.0f)) {
                            door->flags &= ~(DOOR_FLAG_OPEN | DOOR_FLAG_MOVING);
                            if (door->closedAnim != 0xFF && door->closedAnim != OBJ_ANIM_ID(obj)) {
                                objAnimSetMove(obj, door->closedAnim, 0.0f);
                                door->animSpeed = door->closedSpeed;
                            }
                        }
                        break;
                }
            }
            if (!(door->flags & DOOR_FLAG_MOVING)) {
                if (door->stopSoundId != 0) {
                    if (door->moveSound != NULL) {
                        amSndStopXYZ(door->moveSound);
                    }
                    amSndPlayXYZ(door->stopSoundId, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, &door->moveSound);
                }
                if (door->loopSound != NULL) {
                    amSndStopXYZ(door->loopSound);
                }
            }
            obj->segment.trans.rotation.y_rotation &= 0xFFF0;
        } else if (door->type == 5 && door->closedAnim != 0xFF && (door->flags & DOOR_FLAG_OPEN) &&
                   door->openedAnim != OBJ_ANIM_ID(obj)) {
            objAnimSetMove(obj, door->openedAnim, 0.0f);
            door->animSpeed = door->openedSpeed;
        }

        if (door->type == 5) {
            if (!(door->flags & DOOR_FLAG_OPEN) && !(door->flags & DOOR_FLAG_MOVING) && door->openedAnim == 0xFF) {
                OBJ_MODEL_INDEX(obj) = 0;
            } else {
                OBJ_MODEL_INDEX(obj) = 1;
            }
            objAnimDframe(obj, door->animSpeed, updateRate);
        }
        if (door->type == 3 || door->type == 5) {
            if (door->flags & (DOOR_FLAG_OPEN | DOOR_FLAG_MOVING)) {
                ((DoorHit *) obj->unk4C)->flags &= ~1;
            } else {
                ((DoorHit *) obj->unk4C)->flags |= 1;
            }
        }
        if (door->type == 1) {
            obj->segment.trans.y_position = door->baseY + door->height;
        }
    }
}

void doorUnlock(s32 id, u16 flags) {
    Object **objects;
    s32 i;
    Object *obj;
    s32 first;
    s32 last;
    DoorData *door;

    objects = objGetObjList(&first, &last);
    for (i = first; i < last; i++) {
        obj = objects[i];
        if (obj->behaviorId == DOOR_BEHAVIOR) {
            door = OBJ_DATA(obj, DoorData);
            if (door->id == id) {
                if (door->openers > 0) {
                    door->openers--;
                }
                if (door->openers == 0) {
                    door->flags &= ~DOOR_FLAG_LOCKED;
                    door->flags |= flags;
                }
            }
        }
    }
}

s32 doorRegisterOpener(s32 id, u16 flags) {
    Object **objects;
    s32 i;
    Object *obj;
    s32 first;
    s32 last;
    DoorData *door;

    objects = objGetObjList(&first, &last);
    for (i = first; i < last; i++) {
        obj = objects[i];
        if (obj->behaviorId == DOOR_BEHAVIOR) {
            door = OBJ_DATA(obj, DoorData);
            if (door->id == id) {
                door->flags |= flags;
                door->openers++;
                return TRUE;
            }
        }
    }
    return FALSE;
}

void doorSwitchControl(Object *obj, s32 updateRate) {
    DoorSwitchData *data;
    s32 i;
    s32 state;
    DoorData *door;
    SwitchModelInstance *instance;
    SwitchModel *model;
    AnimatedTexture *texture;

    data = OBJ_DATA(obj, DoorSwitchData);
    state = data->state;
    if (data->door == NULL) {
        data->door = objGetClosestControlType(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                              obj->segment.trans.z_position, DOOR_BEHAVIOR);
    } else {
        door = OBJ_DATA(data->door, DoorData);
        if (!(door->flags & DOOR_FLAG_LOCKED)) {
            if (data->followDoor) {
                if (door->flags & (DOOR_FLAG_OPEN | DOOR_FLAG_OPENING)) {
                    data->animSpeed = 0.012f;
                } else {
                    data->animSpeed = -0.012f;
                }
                state = 1;
            } else if (!(door->flags & DOOR_FLAG_REMOTE)) {
                obj->segment.unk28 = 1.0f;
                data->animSpeed = 0.0f;
                state = 1;
            } else {
                if (data->timer == 0xFF) {
                    if (data->camera) {
                        data->timer = objTvTimes(30);
                    } else {
                        data->timer = 0;
                    }
                }
                if (data->camera != 0) {
                    cutcameraActivate(data->camera);
                    data->camera = 0;
                    data->playDitty = TRUE;
                }
                if (data->timer != 0xFF) {
                    if (updateRate < data->timer) {
                        data->timer -= updateRate;
                    } else {
                        if (data->playDitty) {
                            amDittyPlay(15);
                            data->playDitty = FALSE;
                        }
                        data->timer = 0;
                        data->animSpeed = 0.012f;
                        state = 1;
                    }
                }
            }
        }
    }
    objAnimDframe(obj, data->animSpeed, updateRate);
    if (state != data->state) {
        instance = OBJ_SWITCH_MODEL(obj);
        texture = instance->textures;
        model = instance->model;
        if (texture != NULL) {
            for (i = 0; i < model->numberOfBatches; i++) {
                if (texture->flags & 0x10000) {
                    texture->offset = state << 8;
                }
                texture++;
            }
        }
        data->state = state;
    }
}

void skyControl(Object *obj, s32 updateRate) {
    Object *players[8];

    if (hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                  OBJ_UNK8C(obj), 0, players)) {
        trackSkySet(obj->unk88);
    }
}

void texscrollControl(Object *obj, s32 updateRate) {
    TexscrollData *data;
    s32 u;
    s32 v;

    data = OBJ_DATA(obj, TexscrollData);
    u = data->speedU * updateRate;
    u += data->offsetU;
    data->offsetU = u & 3;
    u >>= 2;
    v = data->speedV * updateRate;
    v += data->offsetV;
    data->offsetV = v & 3;
    v >>= 2;
    trackAddTextureScroll(data->texture, u, v);
}

void rangetriggerControl(Object *obj, s32 updateRate) {
    s32 pad;
    RangetriggerEntry *entry;
    Object *players[8];

    entry = OBJ_ENTRY(obj, RangetriggerEntry);
    if (hitPlayer(obj->segment.trans.x_position, 0.0f, obj->segment.trans.z_position, entry->radius, 1, players) > 0) {
        obj->unk84 = entry->triggers;
    } else {
        obj->unk84 = 0;
    }
    partUpdateTriggers(obj, updateRate);
}

void objEnsureNotTargetted(Object *obj) {
    s32 count;
    Object **players;
    Object *player;
    PlayerData *data;
    s32 i;
    s32 j;

    players = objGetPlayerlist(&count);
    while (count--) {
        if (OBJ_TARGETTED_BY(obj, count)) {
            player = players[count];
            data = OBJ_DATA(player, PlayerData);
            i = 6;
            while (i--) {
                if (data->autoAimTargets[i] == obj) {
                    if (i == 0) {
                        data->autoAimTargets[i] = NULL;
                        data->unk1C0[i] = 0xFF;
                    } else {
                        j = i - 1;
                        while (j--) {
                            if (data->autoAimTargets[j] == NULL) {
                                break;
                            }
                        }
                        data->autoAimTargets[i] = data->autoAimTargets[j + 1];
                        data->unk1C0[i] = data->unk1C0[j + 1];
                        data->autoAimTargets[j + 1] = NULL;
                        data->unk1C0[j + 1] = 0xFF;
                    }
                }
            }
        }
        OBJ_TARGETTED_BY(obj, count) = 0;
    }
}

Object *GetAutoAimTarget(Object *obj, u8 *arg1) {
    PlayerData *data;
    Object *target;
    Object *best;
    Object *next;
    s32 i;
    s32 count;
    s32 bestCount;
    u8 value;

    data = OBJ_DATA(obj, PlayerData);
    bestCount = 0x7FFFFFFF;
    best = NULL;
    i = 6;
    while (i--) {
        target = data->autoAimTargets[i];
        if (target != NULL && target->unkA0 == 0) {
            count = 0;
            next = OBJ_UNKA8(target);
            while (next != NULL) {
                next = OBJ_UNKA8(next);
                count++;
            }
            if (count < bestCount) {
                bestCount = count;
                best = target;
                value = data->unk1C0[i];
            }
        }
    }
    *arg1 = value;
    return best;
}

void animobjControl(Object *obj, s32 updateRate) {
}

void animplayerInit(Object *obj, AnimplayerEntry *entry) {
    AnimplayerData *data;
    s16 *tilt;

    data = OBJ_DATA(obj, AnimplayerData);
    data->objectID = entry->objectID;
    if (data->objectID == 0x204 || data->objectID == 0x1F5 || data->objectID == 0x1F6 || data->objectID == 0x1D2 ||
        data->objectID == 0x2B9 || data->objectID == 0x2BA || data->objectID == 0x320 || data->objectID == 0x31E ||
        data->objectID == 0x31F || data->objectID == 0x2A5 || data->objectID == 0x299 || data->objectID == 0x28A ||
        data->objectID == 0x32C) {
        OBJ_UNK8C(obj) = 0;
    } else {
        OBJ_UNK8C(obj) = 8;
    }
    tilt = data->tiltList;
    if (data->objectID == 0xC4 || data->objectID == 0x1B6 || data->objectID == 0x11A) {
        *tilt++ = 0x405A;
        *tilt++ = 0x20;
        *tilt++ = 0x405C;
        *tilt++ = 0x20;
        *tilt++ = 0x405E;
        *tilt++ = 0x20;
    }
    *tilt = 0x1000;
}

void animplayerControl(Object *obj, s32 updateRate) {
}

void animdroidInit(Object *obj, LevelObjectEntryCommon *entry) {
    s16 *tilt;

    tilt = OBJ_DATA(obj, AnimdroidData)->tiltList;
    *tilt = 0x1000;
}

void animdroidControl(Object *obj, s32 updateRate) {
    AnimdroidData *data;

    data = OBJ_DATA(obj, AnimdroidData);
    data->angle += updateRate * 0x4800;
    // Keep the command and its angle on one line. IDO orders the two stores by source line.
    data->tiltList[0] = 0x2008; data->tiltList[1] = data->angle;
    data->tiltList[2] = 0x1000;
}

void animGirlEventHandler(Object *obj, s32 event) {
    switch (event) {
        case 1:
            amSndPlayXYZ(0xDD, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            break;
        case 2:
            amSndPlayXYZ(0xDE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            break;
    }
}

void animBoyEventHandler(Object *obj, s32 event) {
    switch (event) {
        case 1:
            amSndPlayXYZ(0xDD, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            break;
        case 2:
            amSndPlayXYZ(0xDE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            break;
    }
}

void animDogEventHandler(Object *obj, s32 event) {
    switch (event) {
        case 1:
        case 3:
            amSndPlayXYZ(0xDD, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            break;
        case 2:
        case 4:
            amSndPlayXYZ(0xDE, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, NULL);
            break;
    }
}

void animtriggerControl(Object *obj, s32 updateRate) {
    Object *players[8];
    AnimtriggerEntry *entry;

    entry = OBJ_ENTRY(obj, AnimtriggerEntry);
    if (entry->flags & 0x40) {
        if (obj->unk88 == 0) {
            if (explosionBlastHit(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, entry->enterRadius, 1)) {
                obj->unk88 = 1;
            }
        }
    } else if (obj->unk88 != 0) {
        if (!hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                       entry->leaveRadius, entry->hitType, players)) {
            if (entry->stopOnLeave) {
                if (entry->flags & 0x80) {
                    animseqHoldPath(entry->sequence);
                } else {
                    animseqPause();
                }
                if (entry->pathSound != 0) {
                    animseqSndStop(entry->sequence);
                }
            }
            obj->unk88 = 0;
        }
    } else {
        if (hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      entry->enterRadius, entry->hitType, players)) {
            if (entry->flags & 0x80) {
                animseqStartPath(entry->sequence);
            } else if (!(entry->flags & 0x20)) {
                animseqSetupGroup(entry->sequence);
            }
            if (entry->pathSound != 0) {
                animseqSndPlay(entry->sequence, entry->pathSound);
            }
            if (entry->sound != 0) {
                amSndPlay(entry->sound, NULL);
            }
            obj->unk88 = 1;
        }
    }
    if (obj->unk88 != 0 && (entry->flags & 1)) {
        animseqPlay();
    }
}

void hitanimInit(Object *obj, LevelObjectEntryCommon *entry) {
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
}

void hitanim2Init(Object *obj, LevelObjectEntryCommon *entry) {
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
}

#ifdef VERSION_kiosk
#pragma GLOBAL_ASM("asm/nonmatchings/spranim/hitanimsndInit.s")

#pragma GLOBAL_ASM("asm/nonmatchings/spranim/hitanim2sndInit.s")

#pragma GLOBAL_ASM("asm/nonmatchings/spranim/hitanimsndControl.s")
#endif

void muzzleFlashInit(Object *obj, MuzzleFlashEntry *entry) {
    MuzzleFlashData *data;

    data = OBJ_DATA(obj, MuzzleFlashData);
    data->unk0 = entry->unkA;
    data->unk1 = entry->unkB;
}

void severedLimbInit(Object *obj, SeveredLimbEntry *entry) {
    LimbModel *model;
    s32 numTriangles;
    SeveredLimbData *data;
    LimbModelBatch *batch;
    s32 i;
    LimbModelInstance *instance;

    numTriangles = 0;
    data = OBJ_DATA(obj, SeveredLimbData);
    // Any failure leaves this block and frees the limb.
    do {
        instance = OBJ_LIMB_MODEL(entry->owner);
        model = instance->model;
        i = model->numberOfBatches;
        batch = model->batches;
        ((ObjectPhysics *) obj->unk7C)->flags &= ~2;
        data->vertices = NULL;
        data->triangles = NULL;
        data->limbModel = NULL;
        data->stumpModel = NULL;
        data->owner = entry->owner;
        data->type = entry->type;
        data->timer = 950;
        while (i--) {
            if (batch->part >= entry->firstPart && batch->part <= entry->lastPart && !(batch->flags & 0x400)) {
                numTriangles += batch[1].facesOffset - batch[0].facesOffset;
            }
            batch++;
        }
        if (numTriangles == 0) {
            break;
        }
        data->vertices = mmAlloc2(numTriangles * 3 * sizeof(Vertex), 0xFF0000FF);
        if (data->vertices == NULL) {
            break;
        }
        data->triangles = mmAlloc2(numTriangles * sizeof(Triangle), 0xFF0000FF);
        if (data->triangles == NULL) {
            break;
        }
        modMakeLimbModel(&data->limbModel, obj, data->owner, 2, 0, entry->firstPart, entry->lastPart);
        modMakeLimbModel(&data->stumpModel, obj, data->owner, 6, 0, entry->firstPart, entry->lastPart);
        if (data->stumpModel == NULL) {
            break;
        }
        obj->segment.unk3C = 0;
        obj->segment.unk1C = mathRnd(-5, 5);
        obj->segment.unk20 = mathRnd(-5, 5);
        obj->segment.unk24 = mathRnd(-5, 5);
        data->spinY = mathRnd(-5000, 5000);
        data->spinX = mathRnd(-5000, 5000);
        data->spinZ = mathRnd(-5000, 5000);
        if (squadsIsTribal(data->owner->unk4A)) {
            data->isDrone = FALSE;
        } else {
            data->isDrone = TRUE;
        }
        return;
    } while (0);
    objFreeObject(obj);
}

// CollectedDroneHead is in here, seemingly when the mainSaveGlobalFlags calls are made
void severedLimbControl(Object *obj, s32 updateRate) {
    SeveredLimbData *data;
    Object *players[8];
    s32 count;
    s32 pad;
    s32 range;
    s32 weapon;
    PlayerData *player;
    CharacterInventory *character;
    WeaponDef *def;
    s32 first;
    s32 second;
    s32 third;

    data = OBJ_DATA(obj, SeveredLimbData);
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      40.0f, 0, players);
    if (((ObjectPhysics *) obj->unk7C)->flags & 2) {
        data->spinY = 0;
        data->spinX = 0;
        data->spinZ = 0;
    } else if (((ObjectPhysics *) obj->unk7C)->unk2 != 0) {
        range = ((ObjectPhysics *) obj->unk7C)->unk14 * 2500.0f;
        data->spinY = mathRnd(-range, range);
        data->spinX = mathRnd(-range, range);
        data->spinZ = mathRnd(-range, range);
    }
    obj->segment.trans.rotation.y_rotation += data->spinY;
    obj->segment.trans.rotation.x_rotation += data->spinX;
    obj->segment.trans.rotation.z_rotation += data->spinZ;
#ifdef VERSION_jpn
    if (data->type != 3 && data->type != 4) {
        data->timer = 0;
    }
#endif
    if (updateRate >= data->timer) {
        data->timer = 0;
        if (updateRate * 2 >= obj->segment.opacity) {
            objFreeObject(obj);
        } else {
            obj->segment.opacity -= updateRate * 2;
        }
    } else {
        data->timer -= updateRate * 2;
    }
#ifdef VERSION_jpn
    if ((data->type != 3 && data->type != 4) || count <= 0) {
        return;
    }
    {
#else
    if (data->type >= 2 && count > 0) {
#endif
        player = OBJ_DATA(players[0], PlayerData);
        character = mainGetGameCharacter(player->playerIndex, player->character);
        weapon = -1;
        if (data->type == 3) {
            switch (character->unk70) {
                case 0:
                    first = 0;
                    second = 2;
                    third = 3;
                    break;
                case 3:
                    first = 3;
                    second = 2;
                    third = 0;
                    break;
                case 2:
                    first = 2;
                    second = 0;
                    third = 3;
                    break;
                default:
                    first = 2;
                    second = 3;
                    third = 0;
            }
            if ((character->weapons & (1 << first)) && character->ammo[first] < character->maxAmmo[first]) {
                weapon = first;
            } else if ((character->weapons & (1 << second)) && character->ammo[second] < character->maxAmmo[second]) {
                weapon = second;
            } else if ((character->weapons & (1 << third)) && character->ammo[third] < character->maxAmmo[third]) {
                weapon = third;
            } else if (character->weapons & (1 << first)) {
                weapon = first;
            } else {
                weapon = 0;
            }
        } else if (data->type == 4) {
            if (character->weapons & 0x40) {
                weapon = 6;
            }
#ifndef VERSION_jpn
        } else if (data->type == 2) {
            if (!data->isDrone) {
                if (++character->tribalHeads > 10000) {
                    character->tribalHeads = 10000;
                }
            } else {
                if (++character->droneHeads > 10000) {
                    character->droneHeads = 10000;
                }
                if (character->droneHeads == 100 && !(globalflags.droneHeadFlags & 1)) {
                    globalflags.droneHeadFlags |= 1;
                    mainSaveGlobalFlags();
                } else if (character->droneHeads == 200 && !(globalflags.droneHeadFlags & 2)) {
                    globalflags.droneHeadFlags |= 2;
                    mainSaveGlobalFlags();
                } else if (character->droneHeads == 300 && !(globalflags.droneHeadFlags & 4)) {
                    globalflags.droneHeadFlags |= 4;
                    mainSaveGlobalFlags();
                }
            }
            amDittyPlay(13);
#endif
        }
        if (weapon != -1) {
            def = controlGetWeaponDef(weapon);
            character->ammo[weapon] += def->pickupAmmo;
            if (character->ammo[weapon] > character->maxAmmo[weapon]) {
                character->ammo[weapon] = character->maxAmmo[weapon];
            }
            instQueueMsg(player, weapon + 0x48);
            amSndPlay(0x1E9, NULL);
        }
        objFreeObject(obj);
    }
}

void severedLimbDestroy(Object *obj) {
    SeveredLimbData *data;

    data = OBJ_DATA(obj, SeveredLimbData);
    if (data->vertices != NULL) {
        mmFree(data->vertices);
    }
    if (data->triangles != NULL) {
        mmFree(data->triangles);
    }
    if (data->limbModel != NULL) {
        mmFree(data->limbModel);
    }
    if (data->stumpModel != NULL) {
        mmFree(data->stumpModel);
    }
}

void dropletInit(Object *obj, DropletEntry *entry) {
    DropletData *data;

    data = OBJ_DATA(obj, DropletData);
    data->lastPosition.x = obj->segment.trans.x_position;
    data->lastPosition.y = obj->segment.trans.y_position;
    data->lastPosition.z = obj->segment.trans.z_position;
    obj->segment.unk24 = -entry->speed;
    mathOneFloatPY((Vec3s *) entry->rotation, (Vec3f *) &obj->segment.unk1C);
    data->checkTimer = 0;
    data->checkInterval = entry->checkInterval;
}

void dropletControl(Object *obj, s32 updateRate) {
    DropletData *data;
    TrackIntersection hit;
    s32 flags;
    f32 delta;

    data = OBJ_DATA(obj, DropletData);
    delta = updateRate;
    objMoveXYZ(obj, obj->segment.unk1C * delta, obj->segment.unk20 * delta, obj->segment.unk24 * delta);
    obj->segment.unk20 -= 0.134f * delta;
    data->checkTimer++;
    if (data->checkTimer >= data->checkInterval) {
        if (trackNearestIntersection(0, &data->lastPosition, &obj->segment.trans.position, &hit, 0, 0)) {
            flags = hit.flags;
            if (flags & 0x8000) {
                obj->unk84 = 1;
            } else if (flags & 0x2000) {
                obj->unk84 = 6;
            } else {
                obj->unk84 = 4;
            }
            obj->segment.trans.x_position = hit.position.x;
            obj->segment.trans.y_position = hit.position.y;
            obj->segment.trans.z_position = hit.position.z;
            OBJ_BLOCK(obj) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                           obj->segment.trans.z_position);
            partUpdateTriggers(obj, 2);
            objFreeObject(obj);
        }
        data->checkTimer = 0;
        data->lastPosition.x = obj->segment.trans.x_position;
        data->lastPosition.y = obj->segment.trans.y_position;
        data->lastPosition.z = obj->segment.trans.z_position;
    }
}

void splashInit(Object *obj, SplashEntry *entry) {
    f32 speed;

    speed = entry->speed;
    if (speed < 0.0f) {
        speed = -speed;
    }
    obj->unk88 = (s32) (speed * 0.2f) + 2;
#ifdef VERSION_pal
    OBJ_UNK8C(obj) = 29;
#else
    OBJ_UNK8C(obj) = 35;
#endif
    obj->segment.trans.scale *= (15.0f + speed) * 0.03f;
    obj->segment.unk20 = (speed * 0.25f) + 2.5f;
    obj->unk84 = 1;
}

void splashControl(Object *obj, s32 updateRate) {
    s32 i;
    Vec3s rotation;
    Vec3f velocity;
    f32 scale;

    if (obj->unk88 != 0) {
        obj->unk88--;
        for (i = 0; i < 3; i++) {
            scale = mathRnd(75, 125) * 0.01f;
            rotation.y_rotation = mathRnd(-0x8000, 0x7FFF);
            rotation.x_rotation = mathRnd(0x2400, 0x3C00);
            velocity.z = mathRnd(25, 50) * -0.1f;
            mathOneFloatPY(&rotation, &velocity);
            dropletAdd(scale, obj->segment.trans.x_position, obj->segment.trans.y_position,
                       obj->segment.trans.z_position, obj->segment.trans.y_position, velocity.x, velocity.y,
                       velocity.z);
        }
        if (obj->unk88 == 0) {
            partUpdateTriggers(obj, updateRate);
        }
    }
    OBJ_UNK8C(obj) -= updateRate;
    if (OBJ_UNK8C(obj) <= 0) {
        objFreeObject(obj);
    }
}

void waterbubbleInit(Object *obj, WaterbubbleEntry *entry) {
    f32 scale;
    WaterbubbleData *data;

    data = OBJ_DATA(obj, WaterbubbleData);
    obj->segment.unk1C = Sinf(entry->angle) * entry->speed;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = Cosf(entry->angle) * entry->speed;
    scale = mathRnd(75, 125) * 0.01f;
    data->growth = 0.1f;
    data->scale = obj->segment.trans.scale * scale;
    data->riseSpeed = scale;
    data->surfaceY = entry->surfaceY;
    obj->segment.trans.scale = data->scale * data->growth;
}

void waterbubbleControl(Object *obj, s32 updateRate) {
    f32 delta;
    f32 depth;
    WaterbubbleData *data;

    data = OBJ_DATA(obj, WaterbubbleData);
    delta = updateRate;
    depth = camGetListPtr()->trans.y_position - data->surfaceY;
    if (depth > 0.0f) {
        obj->segment.trans.flags |= 8;
    } else {
        obj->segment.trans.flags &= ~8;
    }
    if (data->growth < 1.0f) {
        data->growth += delta * 0.1f;
        if (data->growth >= 1.0f) {
            data->growth = 1.0f;
        }
        obj->segment.trans.scale = data->scale * data->growth;
    } else {
        objMoveXYZ(obj, obj->segment.unk1C * delta, obj->segment.unk20 * delta, obj->segment.unk24 * delta);
        obj->segment.unk20 += (data->riseSpeed - obj->segment.unk20) * (1.0f - Powerf(0.95f, updateRate));
        if (data->surfaceY < obj->segment.trans.y_position) {
            obj->segment.trans.y_position = data->surfaceY;
            obj->unk84 = 1;
            partUpdateTriggers(obj, 2);
            objFreeObject(obj);
        }
    }
}

void invisibilityInit(Object *obj, InvisibilityEntry *entry) {
    InvisibilityData *data;

    data = (InvisibilityData *) &obj->unk88;
#ifdef VERSION_pal
    data->duration = entry->duration * 50;
    data->respawn = entry->respawn * 50;
#else
    data->duration = entry->duration * 60;
    data->respawn = entry->respawn * 60;
#endif
    data->timer = 0;
    data->opacity = 255;
}

void invisibilityControl(Object *obj, s32 updateRate) {
    InvisibilityData *data;
    PlayerData *player;
    Object *players[8];
    s32 count;
    s32 i;

    data = (InvisibilityData *) &obj->unk88;
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      40.0f, 0, players);
    if (data->opacity == 0) {
        data->timer -= updateRate;
        if (data->timer <= 0) {
            data->timer = 0;
            if (count == 0) {
                data->opacity = updateRate;
            }
        }
    } else {
        data->opacity += updateRate * 4;
        if (data->opacity > 255) {
            data->opacity = 255;
        }
        if (count != 0) {
            for (i = 0; i < count; i++) {
                player = OBJ_DATA(players[i], PlayerData);
                if (player->invisibleTimer == 0) {
                    player->invisibleTimer = data->duration;
                    data->timer = data->respawn;
                    if (data->timer != 0) {
                        data->opacity = 0;
                    } else {
                        objFreeObject(obj);
                    }
                    amSndPlay(0x8A, NULL);
                    instQueueMsg(player, 0x88);
                }
            }
        }
    }
}
