#include "common.h"
#include "audio.h"
#include "camera.h"
#include "fx.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "memory.h"
#include "menu.h"
#include "objects.h"
#include "overlays/animseq.h"
#include "pi.h"
#include "track.h"
#include "weather.h"

#ifdef VERSION_us
const char D_800AEF90_AFB90[] = "Path %d, Obj %d\n";
#endif
const char D_800AFB30[] = "Before Level Number %d (%d)\n";
const char D_800AFB50[] = "After  Level Number %d\n";

#ifdef VERSION_pal
#define ANIM_FPS 50
#define ANIM_FPS_F 50.0f
#else
#define ANIM_FPS 60
#define ANIM_FPS_F 60.0f
#endif

#if defined(VERSION_pal) || defined(VERSION_jpn)
#define ANIM_FADE_FPS ANIM_FPS_F
#else
#define ANIM_FADE_FPS ANIM_FPS
#endif

#define ANIM_PATH_COUNT 256
#define ANIM_CAMERA_COUNT 4
#define ANIM_SOUND_COUNT 16
#define ANIM_SCROLL_COUNT 8
#define ANIM_LIGHT_COUNT 12

enum AnimPathFlags {
    ANIM_PATH_PLAYING = 0x01,
    ANIM_PATH_CAMERA = 0x02,
    ANIM_PATH_HELD = 0x04,
    ANIM_PATH_LOCKED = 0x08,
    ANIM_PATH_LOOPED = 0x80
};

/* Size: 0x2C bytes */
typedef struct AnimNode {
    /* 0x00 */ s16 rotation[3];
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 x;
    /* 0x10 */ f32 y;
    /* 0x14 */ f32 z;
    /* 0x18 */ s16 unk18[3];
    /* 0x1E */ u8 unk1E;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ struct AnimNode *prev;
    /* 0x28 */ struct AnimNode *next;
} AnimNode;

typedef struct AnimObjectHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 modelCount;
    /* 0x20 */ u8 pad20[0x5];
    /* 0x25 */ s8 unk25; /* entries in AnimObject.unk74 */
    /* 0x26 */ u8 unk26; /* entries in AnimObject.unk78 */
    /* 0x27 */ u8 pad27[0x35];
    /* 0x5C */ f32 unk5C;
} AnimObjectHeader;

typedef struct AnimObjectHit {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 unkA;
} AnimObjectHit;

/* TextureHeader, with the 0x14 field that the commands write as a speed. */
typedef TextureHeader AnimTexture;

/* Size: 0x08 bytes */
typedef struct AnimTextureSlot {
    /* 0x00 */ AnimTexture *texture;
    /* 0x04 */ u8 pad4[0x4];
} AnimTextureSlot;

typedef struct AnimTrack {
    /* 0x00 */ AnimTextureSlot *textures;
    /* 0x04 */ u8 pad4[0x14];
    /* 0x18 */ s16 textureCount;
} AnimTrack;

typedef struct AnimObjectModel {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u8 textureCount;
    /* 0x11 */ u8 pad11[0x7];
    /* 0x18 */ AnimTextureSlot *textures;
} AnimObjectModel;

/* Size: 0x08 bytes */
typedef struct AnimModelBatch {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u32 flags; /* texture index in the low byte */
} AnimModelBatch;

typedef struct AnimModelInstance {
    /* 0x00 */ AnimObjectModel *objModel;
    /* 0x04 */ u8 pad4[0x70];
    /* 0x74 */ AnimModelBatch *unk74;
} AnimModelInstance;

typedef struct AnimObjectUnk1C {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ u8 pad4[0x8];
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 padE[0x9E];
    /* 0xAC */ f32 unkAC;
    /* 0xB0 */ u8 padB0[0xA];
    /* 0xBA */ u8 unkBA;
} AnimObjectUnk1C;

typedef struct AnimObjectUnk50 {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ u8 pad4[0x8];
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 padE[0xE];
    /* 0x1C */ AnimObjectUnk1C *unk1C;
} AnimObjectUnk50;

/* Size: 0x0C bytes */
typedef struct AnimObjectFade {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ u8 unk8;
} AnimObjectFade;

/* The parts of Object used by path playback and the command list. */
typedef struct AnimObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x4];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ u8 pad28[0x6];
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8 pad30[0x9];
    /* 0x39 */ u8 unk39;
    /* 0x3A */ s8 modelIndex;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ AnimObjectHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4C */ AnimObjectHit *unk4C;
    /* 0x50 */ AnimObjectUnk50 *unk50;
    /* 0x54 */ u8 pad54[0x8];
    /* 0x5C */ Object5C *unk5C;
    /* 0x60 */ u8 pad60[0x8];
    /* 0x68 */ AnimObjectFade *unk68;
    /* 0x6C */ AnimModelInstance **unk6C;
    /* 0x70 */ u8 pad70[0x4];
    /* 0x74 */ ObjectLight **unk74;
    /* 0x78 */ struct CamLight **unk78;
    /* 0x7C */ u8 pad7C[0x8];
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 soundMask; /* SoundMask *, held as s32 like Object.unk88 */
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ u8 pad90[0xF];
    /* 0x9F */ u8 unk9F;
} AnimObject;

typedef struct AnimSeqPath {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 objectId;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ AnimObject *obj;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 flags;
    /* 0x17 */ u8 nodeCount;
    /* 0x18 */ AnimNode *curNode;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ AnimNode *nodes;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
    /* 0x28 */ u8 unk28;
    /* 0x29 */ u8 unk29;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30;
} AnimSeqPath;

/* Path record in the level data, followed by packed nodes. Size: 0x8 bytes */
typedef struct AnimPathData {
    /* 0x00 */ u8 nodeCount;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 objectId;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7; /* bit 7: looped */
} AnimPathData;

/* Size: 0x14 bytes */
typedef struct AnimScroll {
    /* 0x00 */ u8 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
} AnimScroll;

/* Size: 0x10 bytes */
typedef struct AnimLight {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u8 pad4[0xC];
} AnimLight;

extern s32 *D_801047C8_B19B8;
extern u8 *D_801047CC_B19BC;
extern u32 D_801047D0_B19C0;

extern u32 *D_800A74B0_A80B0;
extern s32 D_800A74B4_A80B4;
extern s32 D_800A74B8_A80B8;
extern u32 *D_800A74BC_A80BC;
extern s32 D_800A74C0_A80C0;
extern s32 D_800A74C4_A80C4; /* group memory is owned */
extern u16 *D_800A74C8_A80C8;
extern u16 *D_800A74CC_A80CC;
extern s32 D_800A74D0_A80D0;
extern s32 playing;
extern u32 D_800A74D8_A80D8;
extern f32 D_800A74DC_A80DC;
extern s32 numanimlockons;
extern f32 D_800A74E4_A80E4;
extern f32 D_800A74E8_A80E8;
extern s32 D_800A74EC_A80EC;
extern s8 D_800A74F0_A80F0[];
extern s16 D_800A7570_A8170[8];
extern s16 D_800A7580_A8180[4];
extern s16 D_800A7588_A8188[4];
extern u8 racingCharacter;

extern AnimSeqPath **animpath;
extern u32 *D_801045B4_B17A4;
extern AnimObject *animcamera[ANIM_CAMERA_COUNT];
extern ALSoundState *D_801045C8_B17B8[ANIM_SOUND_COUNT];
extern AnimScroll animscroll[ANIM_SCROLL_COUNT];
extern AnimLockOn animlockon[ANIM_LOCKON_COUNT];
extern s16 fadeA;
extern s16 fadeCount;
extern s32 animTemp;
extern s16 trackFadeCount;
extern s16 trackFadeEnd;
extern s16 trackFade;
extern AnimLight animlight[ANIM_LIGHT_COUNT];

void animseqStartBitRead(s32 *arg0);
s32 animseqReadUnsignedBits(u32 arg0);
s32 animseqReadSignedBits(u32 arg0);
s32 mainGetPlayerCharacter(s32 index);
s32 mainGetGameFlag(s32 flag);
s32 mainGetNextCharacter(void);
void objFreeObject(Object *obj);
void objAddAnimPlayer(Object *obj);
void animseqUpdatePath(AnimSeqPath *path, f32 arg1, s32 arg2, s32 arg3);
void animseqInitCaptions(void);
void animseqUpdateTextureScrollers(s32 updateRate);
void animseqUpdateLightChangers(s32 updateRate);
void animseqUpdateCaptions(s32 updateRate);
void animseqFreeGroup(void);
void animseqInitGroup(void);
void animseqResetGroup(void);
void animseqCreateGroupPaths(void);
void animseqProcessCommandList(void);
void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch);

extern s16 trackFadeTime;
extern s16 trackFadeStart;

void amTuneSetFade(f32 fade, u8 volume);
void amTuneSetVolume(u8 volume);
void amAmbientPlay(u8 seqID);
void amAmbientResetFade(void);
void amAmbientSetFade(f32 fade, u8 volume);
void amAmbientSetVolume(u8 volume);
void subtitleStart(s32 textID);
void subtitlesFree(void);
void explosionStart(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4, Object *owner);
void camStartShake(s32 camNo, f32 attack, f32 sustain, f32 decay, s32 magnitude);
AnimTrack *trackGetTrack(void);
s32 objAnimSetMove(AnimObject *obj, s32 move, f32 frame);
void mainSyncNextLevel(void);
void mainPauseDisable(s32 arg0);
void mainSetAnimGroup(s32 arg0);
void frontSetInstrumentsHide(s32 hide);
s32 osCartTest3_6105(u32 devAddr);
void animseqReleaseBits(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8);
void animseqStartCaption(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void animseqAddChangeLight(void *light, s32 red, s32 green, s32 blue, s32 arg4, f32 time, s32 arg6);
void animseqFireBullet(AnimObject *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);

void animseqStartBitRead(s32 *arg0) {
    D_801047C8_B19B8 = arg0;
    D_801047CC_B19BC = (u8 *) *arg0;
    D_801047D0_B19C0 = 0x80;
}

s32 animseqReadUnsignedBits(u32 arg0) {
    s32 ret;

    ret = 0;
    if (arg0 != 0) {
        arg0 = 1 << (arg0 + 0x1F);
        do {
            if (D_801047D0_B19C0 == 0) {
                D_801047CC_B19BC++;
                D_801047D0_B19C0 = 0x80;
            }
            if (*D_801047CC_B19BC & D_801047D0_B19C0) {
                ret |= arg0;
            }
            arg0 >>= 1;
            D_801047D0_B19C0 >>= 1;
        } while (arg0 != 0);
    }
    return ret;
}

s32 animseqReadSignedBits(u32 arg0) {
    u32 temp_v0;
    s32 ret;

    ret = 0;
    if (arg0 != 0) {
        temp_v0 = 0xFFFFFFFF << (arg0 - 1);
        arg0 = 1 << (arg0 - 1);
        do {
            if (D_801047D0_B19C0 == 0) {
                D_801047CC_B19BC++;
                D_801047D0_B19C0 = 0x80;
            }
            if (*D_801047CC_B19BC & D_801047D0_B19C0) {
                ret |= arg0;
            }
            arg0 >>= 1;
            D_801047D0_B19C0 >>= 1;
        } while (arg0 != 0);
        if (ret & temp_v0) {
            ret |= temp_v0;
        }
    }
    return ret;
}

void animseqEndBitRead(void) {
    if (D_801047D0_B19C0 != 0x80) {
        D_801047CC_B19BC++;
    }
    *D_801047C8_B19B8 = (s32) D_801047CC_B19BC;
}

void animseqClearCommandList(void) {
    if (D_800A74C8_A80C8 != NULL) {
        D_800A74C8_A80C8 = NULL;
        D_800A74CC_A80CC = NULL;
        D_800A74D0_A80D0 = 0;
    }
}

s32 animseqGetCommandSize(u16 *command) {
    return D_800A74F0_A80F0[(command[1] >> 8) & 0xFF];
}

s32 animseqMeasureCommandList(void) {
    u16 *command;
    s32 size;
    s32 total;
    s32 count;
    s32 done;

    command = D_800A74C8_A80C8;
    count = 0;
    done = FALSE;
    total = 0;
    if (command != NULL) {
        while (!done) {
            if (((command[1] >> 8) & 0xFF) == 0x7F) {
                done = TRUE;
            }
            size = animseqGetCommandSize(command);
            total += size;
            if (size != 0) {
                command += size >> 1;
                count++;
                if (count > 0x2000) {
                    done = TRUE;
                }
            } else {
                total = 0;
                done = TRUE;
            }
        }
    }
    return total;
}

void animseqInitCommandList(void) {
    u32 header;

    header = D_800A74BC_A80BC[0];
    D_800A74C8_A80C8 = (u16 *) ((u8 *) D_800A74BC_A80BC + (header & 0xFFFFFF));
    D_800A74CC_A80CC = D_800A74C8_A80C8;
    D_800A74D0_A80D0 = animseqMeasureCommandList();
}

void animseqFreePath(u8 pathId) {
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        if (path->obj != NULL) {
            objFreeObject((Object *) path->obj);
        }
        mmFree(path);
    }
    animpath[pathId] = NULL;
}

void animseqInitPath(u8 pathId) {
    s32 character;
    LevelObjectEntryCommon spawn;
    LevelHeader *level;
    AnimObject *obj;
    AnimNode *node;
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        node = path->nodes;
        if (node != NULL && path->obj == NULL && path->objectId != -1) {
            if (path->objectId == 0xC5 || path->objectId == 0xC6) {
                character = mainGetPlayerCharacter(0);
                if (mainGetGameFlag(0x5F)) {
                    character |= 4;
                }
                path->objectId = D_800A7570_A8170[character & 7];
            }
#if defined(VERSION_pal) || defined(VERSION_jpn)
            if (path->objectId == 0x106 || path->objectId == 0x33E) {
#else
            if (path->objectId == 0x106 || path->objectId == 0x8A || path->objectId == 0x10A) {
#endif
                level = levelGetLevel();
                if (level->levelType == 1 || level->levelType == 2) {
                    path->objectId = D_800A7580_A8180[mainGetNextCharacter() & 3];
                } else {
                    path->objectId = D_800A7588_A8188[mainGetNextCharacter() & 3];
                }
            }
            spawn.x = node->x;
            spawn.y = node->y;
            spawn.z = node->z;
            spawn.size = sizeof(LevelObjectEntryCommon);
            spawn.objectID = path->objectId;
            obj = (AnimObject *) objSetupObject(&spawn, OBJECT_SPAWN_UNK01);
            path->obj = obj;
            if (obj != NULL) {
                obj->trans.flags |= 0x400;
                obj->unk3C = 0;
                if (obj->behaviorId == 0x33) {
                    objAddAnimPlayer((Object *) path->obj);
                }
                path->unk24 = 255;
                path->unk25 = 255;
                path->unk26 = 0;
                path->unk27 = 0;
                path->unk2A = 0;
                path->unk2C = 1.0f;
                path->unk30 = 0.0f;
                if (path->objectId == 0x29B || path->objectId == 0x29C || path->objectId == 0x29D) {
                    obj->modelIndex = mainGetNextCharacter() & 3;
                    if (obj->modelIndex == 3) {
                        obj->modelIndex = racingCharacter & 3;
                    }
                    if (obj->modelIndex >= obj->header->modelCount) {
                        obj->modelIndex = 0;
                    }
                }
                if (path->obj->unk5C != NULL) {
                    path->obj->unk4C->unkA &= ~1;
                }
            }
        }
        path->unk28 = 100;
        path->unk29 = 0;
    }
}

void animseqResetPath(u8 pathId) {
    AnimSeqPath *path;
    AnimObject *obj;

    path = animpath[pathId];
    if (path != NULL) {
        if (!(path->flags & ANIM_PATH_LOCKED)) {
            path->unk1 = path->unk0;
            path->unkC = path->unk4 / 16384.0f;
            path->unk10 = 1.0f;
            path->unk14 = path->unk6;
            path->unk15 = path->unk7;
            path->curNode = path->nodes;
            path->unk1C = 0.0f;
            path->flags &= ANIM_PATH_LOOPED;
            obj = path->obj;
            if (obj != NULL) {
                obj->trans.flags |= 0x400;
                path->unk24 = 255;
                path->unk25 = 255;
                path->unk26 = 0;
                path->unk27 = 0;
                path->unk2A = 0;
                path->unk2C = 1.0f;
                path->unk30 = 0.0f;
                if (path->obj->unk5C != NULL) {
                    path->obj->unk4C->unkA &= ~1;
                }
                animseqUpdatePath(path, 0.0f, 0, 0);
                if (obj->soundMask != 0) {
                    amSndStopXYZ((SoundMask *) obj->soundMask);
                    obj->soundMask = 0;
                }
            }
        }
    }
}

void animseqStartPath(u8 pathId) {
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        if (!(path->flags & ANIM_PATH_LOCKED) && !(path->flags & ANIM_PATH_PLAYING)) {
            path->flags |= ANIM_PATH_PLAYING;
            path->flags &= ~ANIM_PATH_HELD;
            if (path->obj != NULL) {
                path->obj->trans.flags &= ~0x400;
                if (path->obj->unk5C != NULL) {
                    path->obj->unk4C->unkA |= 1;
                }
            }
        }
    }
}

void animseqStopPath(u8 pathId) {
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        if (!(path->flags & ANIM_PATH_LOCKED) && (path->flags & (ANIM_PATH_PLAYING | ANIM_PATH_HELD))) {
            path->flags &= ~(ANIM_PATH_PLAYING | ANIM_PATH_HELD);
            if (path->obj != NULL) {
                path->obj->trans.flags |= 0x400;
                if (path->obj->unk5C != NULL) {
                    path->obj->unk4C->unkA &= ~1;
                }
            }
        }
    }
}

void animseqHoldPath(u8 pathId) {
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        if (!(path->flags & ANIM_PATH_LOCKED)) {
            if (path->flags & ANIM_PATH_PLAYING) {
                path->flags &= ~ANIM_PATH_PLAYING;
            } else if (path->obj != NULL) {
                path->obj->trans.flags &= ~0x400;
                if (path->obj->unk5C != NULL) {
                    path->obj->unk4C->unkA |= 1;
                }
            }
            path->flags |= ANIM_PATH_HELD;
        }
    }
}

void animseqLockPath(u8 pathId) {
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        path->flags |= ANIM_PATH_LOCKED;
    }
}

void animseqUnLockPath(u8 pathId) {
    AnimSeqPath *path;

    path = animpath[pathId];
    if (path != NULL) {
        path->flags &= ~ANIM_PATH_LOCKED;
    }
}

void animseqSndPlay(u8 pathId, s32 soundId) {
    AnimSeqPath *path;
    AnimObject *obj;

    path = animpath[pathId];
    if (path != NULL) {
        obj = path->obj;
        if (obj != NULL && obj->soundMask == 0) {
            amSndPlayXYZ(soundId, obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, 1,
                         (SoundMask **) &obj->soundMask);
        }
    }
}

void animseqSndStop(u8 pathId) {
    AnimSeqPath *path;
    AnimObject *obj;

    path = animpath[pathId];
    if (path != NULL) {
        obj = path->obj;
        if (obj != NULL && obj->soundMask != 0) {
            amSndStopXYZ((SoundMask *) obj->soundMask);
        }
    }
}

void animseqUnpackNodes(s32 count, AnimNode *node, s32 data, AnimNode **nodeEnd, s32 *dataEnd) {
    s32 fineScale;

    while (count > 0) {
        animseqStartBitRead(&data);
        node->unk6 = animseqReadUnsignedBits(8);
        fineScale = animseqReadUnsignedBits(1);
        node->unk7 = animseqReadUnsignedBits(1);
        node->x = animseqReadSignedBits(18) * 0.125f;
        node->y = animseqReadSignedBits(18) * 0.125f;
        node->z = animseqReadSignedBits(18) * 0.125f;
        node->rotation[0] = animseqReadUnsignedBits(12) << 4;
        node->rotation[1] = animseqReadUnsignedBits(12) << 4;
        node->rotation[2] = animseqReadUnsignedBits(12) << 4;
        node->unk8 = (u32) animseqReadUnsignedBits(12) * 0.01f;
        if (!fineScale) {
            node->unk8 *= 0.390625f;
        }
        node->unk18[0] = animseqReadSignedBits(12) << 2;
        node->unk18[1] = animseqReadSignedBits(12) << 2;
        node->unk18[2] = animseqReadSignedBits(12) << 2;
        node->unk20 = (u32) animseqReadUnsignedBits(12) * 0.5f;
        node->unk1E = 0;
        animseqEndBitRead();
        node++;
        count--;
    }
    if (nodeEnd != NULL) {
        *nodeEnd = node;
    }
    if (dataEnd != NULL) {
        *dataEnd = data;
    }
}

void animseqLinkNodes(u8 pathId) {
    AnimSeqPath *path;
    s32 i;

    path = animpath[pathId];
    if (path != NULL) {
        if (path->nodeCount >= 2) {
            for (i = 0; i < path->nodeCount; i++) {
                if (i > 0) {
                    path->nodes[i].prev = &path->nodes[i - 1];
                }
                if (i < path->nodeCount - 1) {
                    path->nodes[i].next = &path->nodes[i + 1];
                }
            }
        }
        if (path->flags & ANIM_PATH_LOOPED) {
            path->nodes[0].prev = &path->nodes[path->nodeCount - 1];
            path->nodes[path->nodeCount - 1].next = &path->nodes[0];
        } else {
            path->nodes[0].prev = &path->nodes[0];
            path->nodes[path->nodeCount - 1].next = &path->nodes[path->nodeCount - 1];
        }
    }
}

void animseqInit(void) {
    s32 i;

    D_801045B4_B17A4 = piRomLoad(0x41);
    animpath = (AnimSeqPath **) mmAlloc(ANIM_PATH_COUNT * sizeof(AnimSeqPath *), 0x4080F0FF);
    for (i = 0; i < ANIM_PATH_COUNT; i++) {
        animpath[i] = NULL;
    }
    for (i = 0; i < ANIM_CAMERA_COUNT; i++) {
        animcamera[i] = NULL;
    }
    for (i = 0; i < ANIM_SOUND_COUNT; i++) {
        D_801045C8_B17B8[i] = NULL;
    }
    for (i = 0; i < ANIM_SCROLL_COUNT; i++) {
        animscroll[i].unk0 = 255;
        animscroll[i].unk4 = 0;
        animscroll[i].unkC = 0;
    }
    for (i = 0; i < ANIM_LOCKON_COUNT; i++) {
        animlockon[i].timer = -1;
    }
    numanimlockons = 0;
    i = 0;
    while (i < ANIM_LIGHT_COUNT) {
        animlight[i++].unk0 = 0;
    }
    fadeA = 0;
    fadeCount = 0;
    animTemp = 0;
    trackFadeEnd = 255;
    trackFade = trackFadeEnd;
    trackFadeCount = 0;
    animseqInitCaptions();
}

void animseqStopSoundHandles(void) {
    s32 i;

    for (i = 0; i < ANIM_SOUND_COUNT; i++) {
        if (D_801045C8_B17B8[i] != NULL) {
            amSndStop(D_801045C8_B17B8[i]);
            D_801045C8_B17B8[i] = NULL;
        }
    }
}

void animseqFreeLevelData(void) {
    if (D_800A74B0_A80B0 != NULL) {
        mmFree(D_800A74B0_A80B0);
        D_800A74B0_A80B0 = NULL;
        D_800A74B8_A80B8 = -1;
        animseqFreeGroup();
    }
}

void animseqLoadLevelData(s32 levelId) {
    u32 offset;

    if (levelId != -1 && levelId != D_800A74B8_A80B8) {
        animseqFreeLevelData();
        offset = D_801045B4_B17A4[levelId];
        D_800A74B4_A80B4 = D_801045B4_B17A4[levelId + 1] - offset;
        if (D_800A74B4_A80B4 > 0) {
            D_800A74B0_A80B0 = (u32 *) mmAlloc(D_800A74B4_A80B4, 0x4080F0FF);
            if (D_800A74B0_A80B0 != NULL) {
                piRomLoadSection(0x42, D_800A74B0_A80B0, offset, D_800A74B4_A80B4);
                D_800A74B8_A80B8 = levelId;
            }
        }
    }
}

void animseqFreeGroup(void) {
    s32 i;

    if (D_800A74BC_A80BC != NULL) {
        if (D_800A74C4_A80C4 != 0) {
            mmFree(D_800A74BC_A80BC);
            D_800A74C4_A80C4 = 0;
        }
        D_800A74BC_A80BC = NULL;
        D_800A74C0_A80C0 = -1;
        animseqClearCommandList();
        for (i = 0; i < ANIM_PATH_COUNT; i++) {
            animseqFreePath(i);
        }
        for (i = 0; i < ANIM_CAMERA_COUNT; i++) {
            animcamera[i] = NULL;
        }
        for (i = 0; i < ANIM_SCROLL_COUNT; i++) {
            animscroll[i].unk0 = 255;
            animscroll[i].unk4 = 0;
            animscroll[i].unkC = 0;
        }
        for (i = 0; i < ANIM_LOCKON_COUNT; i++) {
            animlockon[i].timer = -1;
        }
        numanimlockons = 0;
        i = 0;
        while (i < ANIM_LIGHT_COUNT) {
            animlight[i++].unk0 = 0;
        }
        fadeA = 0;
        fadeCount = 0;
        animTemp = 0;
        trackFadeEnd = 255;
        trackFade = trackFadeEnd;
        trackFadeCount = 0;
        animseqStopSoundHandles();
        animseqInitCaptions();
    }
}

void animseqSetupGroup(s32 groupId) {
    u32 *entry;
    u32 header;
    s32 offset;
    s32 id;

    if (groupId >= 0 && groupId < 256 && groupId != D_800A74C0_A80C0) {
        animseqFreeGroup();
        entry = D_800A74B0_A80B0;
        do {
            header = *entry++;
            id = header >> 24;
        } while (id != groupId && id != 0xFF);
        if (id == groupId) {
            offset = header & 0xFFFFFF;
            if (offset != 0xFFFFFF) {
                D_800A74C0_A80C0 = id;
                D_800A74BC_A80BC = (u32 *) ((u8 *) D_800A74B0_A80B0 + offset);
                animseqCreateGroupPaths();
                animseqInitGroup();
                animseqResetGroup();
                D_800A74E4_A80E4 = levelGetLevel()->camera_fov;
                D_800A74E8_A80E8 = 0.0f;
                D_800A74EC_A80EC = 0;
                playing = 1;
            }
        }
    }
}

void animseqInitGroup(void) {
    s32 i;

    for (i = 0; i < ANIM_PATH_COUNT; i++) {
        animseqInitPath(i);
    }
}

void animseqResetGroup(void) {
    s32 i;

    if (D_800A74BC_A80BC != NULL) {
        for (i = 0; i < ANIM_PATH_COUNT; i++) {
            animseqResetPath(i);
        }
        D_800A74CC_A80CC = D_800A74C8_A80C8;
        D_800A74D8_A80D8 = 0;
        D_800A74DC_A80DC = 0.0f;
        animseqStopSoundHandles();
        animseqInitCaptions();
    }
}

void animseqCreateGroupPaths(void) {
    u32 *entry;
    u32 groupHeader;
    u32 header;
    u8 count;
    u8 id;
    s32 i;
    s32 pathId;
    AnimPathData *data;
    AnimSeqPath *path;

    entry = D_800A74BC_A80BC;
    groupHeader = *entry++;
    count = groupHeader >> 24;
    i = count;
    animseqInitCommandList();
    while (i > 0) {
        header = *entry++;
        data = (AnimPathData *) ((u8 *) D_800A74BC_A80BC + (header & 0xFFFFFF));
        id = header >> 24;
        animpath[id] = (AnimSeqPath *) mmAlloc(data->nodeCount * sizeof(AnimNode) + sizeof(AnimSeqPath), 0x4080F0FF);
        path = animpath[id];
        pathId = id;
        if (path != NULL) {
            if (data->nodeCount > 0) {
                path->nodes = (AnimNode *) (path + 1);
            } else {
                path->nodes = NULL;
            }
            path->objectId = data->objectId;
            path->obj = NULL;
            path->unk0 = data->unk1;
            path->unk4 = data->unk4;
            path->unk6 = data->unk6;
            path->unk7 = data->unk7;
            path->flags = 0;
            if (path->unk7 & 0x80) {
                path->flags = ANIM_PATH_LOOPED;
                path->unk7 &= 0x7F;
            }
            path->nodeCount = data->nodeCount;
            animseqResetPath(pathId);
            animseqUnpackNodes(path->nodeCount, path->nodes, (s32) (data + 1), NULL, NULL);
            animseqLinkNodes(pathId);
        }
        i--;
    }
}

void animseqUpdate(s32 updateRate) {
    s32 i;
    s32 frames;
    s32 ticks;
    s8 arg;
    f32 frameTime;
    f32 speed;
    AnimSeqPath *path;
    AnimObject *obj;

    if (D_800A74BC_A80BC != NULL && playing != 0) {
        if (osTvType == OS_TV_TYPE_PAL) {
            frameTime = 0.02f;
        } else {
            frameTime = 1.0f / 60.0f;
        }
        ticks = updateRate;
        if (numanimlockons > 0) {
            animseqLockOnUpdate(updateRate);
        }
        if (D_800A74CC_A80CC != NULL && playing == 1) {
            if ((D_800A74CC_A80CC[1] >> 8) == 0x7B) {
                if ((u32) D_800A74CC_A80CC[0] / 100.0f < (D_800A74D8_A80D8 + updateRate) * frameTime) {
                    frames = D_800A74CC_A80CC[0];
                    if (osTvType == OS_TV_TYPE_PAL) {
                        frames >>= 1;
                    } else {
                        frames = (frames * 6) / 10;
                    }
                    updateRate = frames - D_800A74D8_A80D8;
                    arg = D_800A74CC_A80CC[1] & 0xFF;
                    D_800A74CC_A80CC += 2;
                    playing = arg;
                    if (playing == 0) {
                        ticks = updateRate;
                    }
                }
            }
        }
        if (updateRate > 0) {
            for (i = 0; i < ANIM_CAMERA_COUNT; i++) {
                animcamera[i] = NULL;
            }
            if (D_800A74EC_A80EC != 0) {
                if (updateRate < D_800A74EC_A80EC) {
                    D_800A74E4_A80E4 += D_800A74E8_A80E8 * updateRate;
                    D_800A74EC_A80EC -= updateRate;
                } else {
                    D_800A74E4_A80E4 += D_800A74E8_A80E8 * D_800A74EC_A80EC;
                    D_800A74EC_A80EC = 0;
                }
            }
            D_800A74D8_A80D8 += updateRate;
            D_800A74DC_A80DC = D_800A74D8_A80D8 * frameTime;
            for (i = 0; i < ANIM_PATH_COUNT; i++) {
                path = animpath[i];
                if (path != NULL && (path->flags & (ANIM_PATH_PLAYING | ANIM_PATH_HELD))) {
                    animseqUpdatePath(path, updateRate * frameTime, updateRate, ticks);
                }
            }
            if (playing == 1) {
                animseqProcessCommandList();
            }
            animseqUpdateTextureScrollers(updateRate);
            animseqUpdateLightChangers(updateRate);
            animseqUpdateCaptions(updateRate);
            for (i = 0; i < ANIM_PATH_COUNT; i++) {
                path = animpath[i];
                if (path != NULL) {
                    obj = path->obj;
                    if (obj != NULL && obj->soundMask != 0) {
                        amSndSetXYZ((SoundMask *) obj->soundMask, obj->trans.x_position, obj->trans.y_position,
                                    obj->trans.z_position);
                        if (path->unk28 != 100 || path->unk29 != 0) {
                            speed = sqrtf(obj->velocity.x * obj->velocity.x + obj->velocity.y * obj->velocity.y +
                                          obj->velocity.z * obj->velocity.z);
                            amSndSetPitchXYZ((SoundMask *) obj->soundMask,
                                             (u32) path->unk28 + (u32) path->unk29 * speed);
                        }
                    }
                }
            }
        }
    }
}

void animseqProcessCommandList(void) {
    AnimSeqPath **paths = animpath;
    u16 *cmd;
    s32 pathId;
    s32 value;
    s32 index;
    s32 red;
    s32 green;
    s32 blue;
    s32 low;
    s32 arg0;
    s32 arg1;
    s32 scaleMode;
    s32 arg2;
    s32 nextCharacter;
    s32 groupIndex;
    s32 entrance;
    s32 tuneId;
    s32 tuneFadeVolume;
    s32 tuneVolume;
    s32 ambientId;
    s32 ambientFadeVolume;
    s32 ambientVolume;
    s32 handleSoundId;
    s32 extra;
    s32 pathSoundId;
    s32 clearFlag;
    s32 subtitleId;
    s32 fogFar;
    s32 textureRate;
    s32 scrollX;
    s32 captionId;
    s32 bits0;
    s32 bits1;
    s32 bits2;
    s32 bits3;
    s32 bits4;
    s32 bits5;
    s32 captionArg3;
    s32 moveFlags;
    s32 moveId;
    s32 modelIndex;
    s32 setBits;
    s32 clearBits;
    s32 objValue;
    s32 flagOn;
    s32 fadeIndex;
    s32 scaleType;
    s32 bulletType;
    s32 textureIndex;
    s32 gameFlag;
    s32 gameFlagValue;
    s32 levelId;
    s32 frontMode;
    s32 playState;
    u8 param;
    f32 delay;
    f32 time;
    f32 x;
    f32 y;
    f32 z;
    f32 tuneFade;
    f32 moveSpeed;
    f32 moveFrame;
    f32 clearTime;
    f32 weatherTime;
    f32 fogTime;
    f32 blendTime;
    UnkScreenStruct screen;
    AnimTexture *batchTexture;
    AnimObject *obj;
    AnimScroll *scroll;
    AnimTrack *track;
    AnimTexture *texture;
    AnimObjectFade *fades;
    AnimObjectFade *fade;
    AnimSeqPath *path;
    AnimObjectUnk1C *light;
    AnimModelInstance *model;
    AnimModelBatch *batch;
    f32 fadeTime;
    f32 objLightRate;
    s32 nextId;

    if (osCartTest3_6105((u32) osRomBase)) {
        cmd = D_800A74CC_A80CC;
        if (cmd != NULL) {
            while (cmd[1] != 0x7F00 && cmd[0] / 100.0f < D_800A74DC_A80DC && playing == 1) {
                delay = D_800A74DC_A80DC - cmd[0] / 100.0f;
                switch ((cmd[1] >> 8) & 0xFF) {
                    case 0x00:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        animseqStartPath(pathId);
                        animseqUpdatePath(paths[pathId], delay, 0, 0);
                        break;
                    case 0x01:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        animseqStopPath(pathId);
                        break;
                    case 0x02:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        path = paths[pathId];
                        if (path != NULL) {
                            if (path->flags & ANIM_PATH_PLAYING) {
                                animseqResetPath(pathId);
 animseqStartPath(pathId);
                                animseqUpdatePath(paths[pathId], delay, 0, 0);
                            } else {
                                animseqResetPath(pathId);
                            }
                        }
                        break;
                    case 0x03:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        path = paths[pathId];
                        if (path != NULL) {
                            path->flags |= ANIM_PATH_CAMERA;
                            if (path->obj != NULL && (path->flags & (ANIM_PATH_PLAYING | ANIM_PATH_HELD))) {
                                animcamera[0] = path->obj;
                            }
                        }
                        break;
                    case 0x04:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        path = paths[pathId];
                        if (path != NULL) {
                            path->flags &= ~ANIM_PATH_CAMERA;
                        }
                        break;
                    case 0x05:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        animseqHoldPath(pathId);
                        break;
                    case 0x06:
                        pathId = cmd[1] & 0xFF;
                        value = cmd[2] >> 8;
                        low = cmd[2] & 0xFF;
                        cmd += 3;
                        path = paths[pathId];
                        if (path != NULL) {
                            path->unk15 = value;
                            path->unk1 = low;
                        }
                        break;
                    case 0x07:
                        pathId = cmd[1] & 0xFF;
                        time = cmd[2] * 0.001f;
                        cmd += 3;
                        path = paths[pathId];
                        if (path != NULL) {
                            path->unk10 = time;
                        }
                        break;
                    case 0x08:
                        pathId = cmd[1] & 0xFF;
                        x = cmd[2];
                        time = cmd[3];
                        cmd += 4;
                        path = paths[pathId];
                        if (path != NULL) {
                            x *= 0.01f;
                            path->unk2A = time * ANIM_FPS_F * 0.01f;
                            if (path->unk2A == 0) {
                                path->unk2C = x;
                            } else {
                                path->unk30 = (x - path->unk2C) / path->unk2A;
                            }
                        }
                        break;
                    case 0x09:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        animseqLockPath(pathId);
                        break;
                    case 0x0A:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        animseqUnLockPath(pathId);
                        break;
                    case 0x20:
                        value = cmd[2];
                        cmd += 3;
                        amSndPlay(value, NULL);
                        break;
                    case 0x21:
                        tuneId = cmd[1];
                        cmd += 2;
                        amTunePlay(tuneId);
                        amTuneResetFade();
                        break;
                    case 0x22:
                        tuneFade = cmd[2];
                        tuneFadeVolume = cmd[1] & 0xFF;
                        cmd += 3;
                        amTuneSetFade(tuneFade / 100.0f - delay, tuneFadeVolume);
                        break;
                    case 0x23:
                        tuneVolume = cmd[1];
                        cmd += 2;
                        amTuneSetVolume(tuneVolume);
                        amTuneResetFade();
                        break;
                    case 0x24:
                        ambientId = cmd[1];
                        cmd += 2;
                        amAmbientPlay(ambientId);
                        amAmbientResetFade();
                        break;
                    case 0x25:
                        time = cmd[2];
                        ambientFadeVolume = cmd[1] & 0xFF;
                        cmd += 3;
                        amAmbientSetFade(time / 100.0f - delay, ambientFadeVolume);
                        break;
                    case 0x26:
                        ambientVolume = cmd[1];
                        cmd += 2;
                        amAmbientSetVolume(ambientVolume);
                        amAmbientResetFade();
                        break;
                    case 0x27:
                        arg1 = cmd[1] & 0xFF;
                        handleSoundId = cmd[2];
                        cmd += 3;
                        if (D_801045C8_B17B8[arg1] != NULL) {
                            amSndStop(D_801045C8_B17B8[arg1]);
                            D_801045C8_B17B8[arg1] = NULL;
                        }
                        amSndPlay(handleSoundId, &D_801045C8_B17B8[arg1]);
                        break;
                    case 0x28:
                        arg1 = cmd[1] & 0xFF;
                        cmd += 2;
                        if (D_801045C8_B17B8[arg1] != NULL) {
                            amSndStop(D_801045C8_B17B8[arg1]);
                            D_801045C8_B17B8[arg1] = NULL;
                        }
                        break;
                    case 0x29:
                        pathId = cmd[1] & 0xFF;
                        pathSoundId = cmd[2];
                        cmd += 3;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL) {
                                if (obj->soundMask != 0) {
                                    amSndStopXYZ((SoundMask *) obj->soundMask);
                                    obj->soundMask = 0;
                                }
                                amSndPlayXYZ(pathSoundId, obj->trans.x_position, obj->trans.y_position,
                                             obj->trans.z_position, 1, (SoundMask **) &obj->soundMask);
                            }
                        }
                        break;
                    case 0x2A:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL && obj->soundMask != 0) {
                                amSndStopXYZ((SoundMask *) obj->soundMask);
                                obj->soundMask = 0;
                            }
                        }
                        break;
                    case 0x2B:
                        pathId = cmd[1] & 0xFF;
                        low = cmd[2] >> 8;
                        arg0 = cmd[2] & 0xFF;
                        cmd += 3;
                        path = paths[pathId];
                        if (path != NULL) {
                            path->unk28 = low;
                            path->unk29 = arg0;
                        }
                        break;
                    case 0x40:
                        // IDO schedules by source line: red and green share one.
                        red = (cmd[2] >> 8) & 0xFF; green = (cmd[3] >> 8) & 0xFF;
                        clearFlag = cmd[2] & 0xFF;
                        value = cmd[1] & 0xFF;
                        blue = cmd[3] & 0xFF;
                        clearTime = cmd[4];
                        x = cmd[5];
                        cmd += 6;
                        if ((value & 0xF) == 7) {
                            if (clearFlag != 0) {
                                value = 0;
                            } else {
                                value = 255;
                            }
                            animseqStartNoisyFade(red, green, blue, value, (s32) (clearTime * 0.01f * ANIM_FPS_F));
                        } else {
                            screen.unk0 = value;
                            if (clearFlag != 0) {
                                screen.unk0 |= 0x80;
                            }
                            screen.unk1 = red;
                            screen.unk2 = green;
                            screen.unk3 = blue;
                            screen.unk4 = (s32) (clearTime / 100.0f * ANIM_FADE_FPS);
                            if (x > 0.0f) {
                                screen.unk6 = (s32) (x / 100.0f * ANIM_FADE_FPS);
                            } else {
                                screen.unk6 = 0xFFFF;
                            }
                            setupClearScreen(&screen);
                        }
                        break;
                    case 0x41:
                        subtitleId = cmd[1] & 0xFF;
                        cmd += 2;
                        subtitleStart(subtitleId);
                        break;
                    case 0x42:
                        cmd += 2;
                        subtitlesFree();
                        break;
                    case 0x43:
                        weatherTime = cmd[2];
                        x = (cmd[1] & 0xFF) / 255.0f;
                        cmd += 3;
                        changeWeather(0, 0, 0, (s32) (x * 65535.0f), 0xFFFF, (s32) (weatherTime * 0.01f * ANIM_FPS_F));
                        break;
                    case 0x44:
                        time = cmd[2];
                        x = (s16) cmd[3] * 0.00390625f;
                        y = (s16) cmd[4] * 0.00390625f;
                        z = (s16) cmd[5] * 0.00390625f;
                        cmd += 6;
                        changeWeather((s32) x, (s32) y, (s32) z, 1, 1, (s32) time);
                        break;
                    case 0x45:
                        red = cmd[1] & 0xFF;
                        fogTime = cmd[3];
                        green = (cmd[2] >> 8) & 0xFF;
                        blue = cmd[2] & 0xFF;
                        low = cmd[4];
                        fogFar = cmd[5];
                        cmd += 6;
                        trackFadeFog(0, red, green, blue, low, fogFar, fogTime / 100.0f - delay);
                        break;
                    case 0x46:
                        pathId = cmd[1] & 0xFF;
                        value = cmd[2];
                        cmd += 3;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL) {
                                explosionStart(value, obj->trans.x_position, obj->trans.y_position,
                                               obj->trans.z_position, 100, NULL);
                            }
                        }
                        break;
                    case 0x47:
                        time = cmd[2];
                        x = cmd[3];
                        y = cmd[4];
                        extra = cmd[1] & 0xFF;
                        cmd += 5;
                        camStartShake(0, time / 100.0f, x / 100.0f, y / 100.0f, extra);
                        break;
                    case 0x48:
                        extra = cmd[2];
                        textureRate = cmd[3];
                        cmd += 4;
                        track = trackGetTrack();
                        if (track != NULL && extra < track->textureCount) {
                            texture = track->textures[extra].texture;
                            if (texture != NULL) {
                                texture->frameAdvanceDelay = (textureRate << 8) / (ANIM_FPS * 100);
                            }
                        }
                        break;
                    case 0x49:
                        arg1 = cmd[1] & 0xFF;
                        extra = cmd[2];
                        scrollX = (s16) cmd[3];
                        arg0 = (s16) cmd[4];
                        time = cmd[5];
                        cmd += 6;
                        scrollX = (scrollX << 16) / (ANIM_FPS * 100);
                        arg0 = (arg0 << 16) / (ANIM_FPS * 100);
                        scroll = &animscroll[arg1 & 7];
                        scroll->unk0 = extra;
                        scroll->unk2 = time * (ANIM_FPS_F * 0.01f);
                        scroll->unk8 = (scrollX - scroll->unk4) / scroll->unk2;
                        scroll->unk10 = (arg0 - scroll->unkC) / scroll->unk2;
                        break;
                    case 0x4A:
                        pathId = cmd[1] & 0xFF;
                        value = cmd[2] >> 8;
                        red = cmd[2] & 0xFF;
                        green = cmd[3] >> 8;
                        blue = cmd[3] & 0xFF;
                        cmd += 4;
                        if (value != 0) {
                            animseqLockOnInit(pathId, red, green, blue, value);
                        } else {
                            animseqLockOnDelete(pathId);
                        }
                        break;
                    case 0x4B:
                        value = cmd[1] & 0xFF;
                        time = cmd[2];
                        cmd += 3;
                        trackFadeTime = time * ANIM_FPS_F * 0.01f;
                        trackFadeCount = trackFadeTime;
                        trackFadeStart = trackFade;
                        trackFadeEnd = value;
                        break;
                    case 0x4C:
                        // IDO schedules by source line: these seven loads share one.
                        pathId = cmd[1] & 0xFF; index = cmd[2] >> 8; value = cmd[2] & 0xFF; bits0 = cmd[3] & 0xFF00; bits1 = (cmd[3] & 0xFF) << 8; bits2 = cmd[4] & 0xFF00; bits3 = (cmd[4] & 0xFF) << 8;
                        bits4 = cmd[5];
                        bits5 = cmd[6];
                        cmd += 7;
                        animseqReleaseBits(pathId, index, value, bits0, bits1, bits2, bits3, bits4, bits5);
                        break;
                    case 0x4D:
                        captionId = cmd[2];
                        time = cmd[3];
                        arg2 = cmd[4];
                        captionArg3 = cmd[5];
                        red = cmd[6] >> 8;
                        green = cmd[6] & 0xFF;
                        blue = cmd[1] & 0xFF;
                        cmd += 7;
                        animseqStartCaption(captionId, (s32) time, arg2, captionArg3, red, green, blue);
                        break;
                    case 0x60:
                        moveId = (cmd[2] >> 8) & 0xFF;
                        pathId = cmd[1] & 0xFF;
                        moveFlags = cmd[2] & 0xFF;
                        moveFrame = cmd[3] / 16384.0f;
                        moveSpeed = cmd[4] / 16384.0f;
                        cmd += 5;
                        path = paths[pathId];
                        if (path != NULL && path->obj != NULL) {
                            objAnimSetMove(path->obj, moveId, moveFrame);
                            path->unk14 = moveFlags;
                            path->unkC = moveSpeed;
                        }
                        break;
                    case 0x61:
                        pathId = cmd[1] & 0xFF;
                        modelIndex = cmd[2];
                        cmd += 3;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL && modelIndex < obj->header->modelCount) {
                                obj->modelIndex = modelIndex;
                            }
                        }
                        break;
                    case 0x62:
                        pathId = cmd[1] & 0xFF;
                        setBits = (cmd[2] << 16) | cmd[3];
                        cmd += 4;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL) {
                                obj->unk84 |= setBits;
                            }
                        }
                        break;
                    case 0x63:
                        pathId = cmd[1] & 0xFF;
                        clearBits = (cmd[2] << 16) | cmd[3];
                        cmd += 4;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL) {
                                obj->unk84 &= ~clearBits;
                            }
                        }
                        break;
                    case 0x64:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL) {
                                obj->trans.flags &= ~0x400;
                            }
                        }
                        break;
                    case 0x65:
                        pathId = cmd[1] & 0xFF;
                        cmd += 2;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL) {
                                obj->trans.flags |= 0x400;
                            }
                        }
                        break;
                    case 0x66:
                        pathId = cmd[1] & 0xFF;
                        objValue = cmd[2] & 0xFFFF;
                        cmd += 3;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL) {
                                obj->unk8C = objValue;
                            }
                        } else {
                            animTemp = objValue;
                        }
                        break;
                    case 0x67:
                        pathId = cmd[1] & 0xFF;
                        flagOn = cmd[2];
                        cmd += 3;
                        if (paths[pathId] != NULL) {
                            obj = paths[pathId]->obj;
                            if (obj != NULL) {
                                if (flagOn != 0) {
                                    obj->trans.flags |= 4;
                                } else {
                                    obj->trans.flags &= ~4;
                                }
                            }
                        }
                        break;
                    case 0x68:
                        pathId = cmd[1] & 0xFF;
                        value = cmd[2];
                        blendTime = cmd[3];
                        cmd += 4;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL) {
                                path->unk24 = path->unk25;
                                path->unk25 = value;
                                path->unk27 = 0;
                                path->unk26 = (s32) (blendTime / 100.0f * ANIM_FPS_F);
                                obj->unk39 = path->unk24;
                            }
                        }
                        break;
                    case 0x69:
                        pathId = cmd[1] & 0xFF;
                        fadeIndex = cmd[2] >> 8;
                        extra = cmd[2] & 0xFF;
                        fadeTime = cmd[3];
                        cmd += 4;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL && (obj->behaviorId == 0x5F || obj->behaviorId == 0x96)) {
                                fades = obj->unk68;
                                fade = &fades[0] + fadeIndex;
                                if (fade->unk0 != 0) {
                                    fade->unk5 = fade->unk4;
                                    fade->unk6 = extra;
                                    fade->unk7 = 0;
                                    fade->unk8 = (s32) (fadeTime / 100.0f * ANIM_FPS_F);
                                }
                            }
                        }
                        break;
                    case 0x6A:
                        pathId = cmd[1] & 0xFF;
                        groupIndex = cmd[2] >> 8;
                        red = cmd[2] & 0xFF;
                        green = cmd[3] >> 8;
                        blue = cmd[3] & 0xFF;
                        extra = cmd[4];
                        objLightRate = cmd[5];
                        cmd += 6;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL && obj->unk74 != NULL && groupIndex < obj->header->unk25) {
                                animseqAddChangeLight(obj->unk74[groupIndex], red, green, blue, extra, objLightRate, 1);
                            }
                        }
                        break;
                    case 0x6B:
                        pathId = cmd[1] & 0xFF;
                        index = cmd[2] >> 8;
                        red = cmd[2] & 0xFF;
                        green = cmd[3] >> 8;
                        blue = cmd[3] & 0xFF;
                        extra = cmd[4];
                        time = cmd[5];
                        cmd += 6;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL && obj->unk78 != NULL && index < obj->header->unk26) {
                                animseqAddChangeLight(obj->unk78[index], red, green, blue, extra, time, 0);
                            }
                        }
                        break;
                    case 0x6C:
                        pathId = cmd[1] & 0xFF;
                        param = cmd[2];
                        cmd += 3;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL) {
                                obj->unk9F = param;
                            }
                        }
                        break;
                    case 0x6D:
                        pathId = cmd[1] & 0xFF;
                        param = cmd[2];
                        x = (s16) cmd[3] * 0.00390625f;
                        time = (s16) cmd[4] * 0.00390625f;
                        scaleMode = cmd[5];
                        cmd += 6;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL && obj->unk50 != NULL) {
                                scaleType = param;
                                switch (scaleType) {
                                    case 0:
                                        obj->unk50->unkC = 0;
                                        break;
                                    case 1:
                                        obj->unk50->unkC = 5;
                                        obj->unk50->unkD = 1;
                                        break;
                                    case 2:
                                    case 3:
                                    case 4:
                                        obj->unk50->unkC = 1;
                                        obj->unk50->unkD = scaleType - 1;
                                        break;
                                    case 5:
                                    case 6:
                                    case 7:
                                    case 8:
                                        if (scaleType == 5) {
                                            obj->unk50->unkC = 13;
                                        } else {
                                            obj->unk50->unkC = 9;
                                        }
                                        if (obj->unk50->unk1C != NULL) {
                                            light = obj->unk50->unk1C;
                                            if (light->unkC & 8) {
                                                light->unkBA = scaleMode;
                                                if (scaleType == 5) {
                                                    light->unkD = 1;
                                                } else {
                                                    light->unkD = scaleType - 5;
                                                }
                                                if (scaleMode == 0) {
                                                    light->unk0 = obj->unk50->unk0;
                                                    light->unkAC = obj->header->unk5C;
                                                } else if (scaleMode == 2) {
                                                    light->unk0 = x;
                                                    light->unkAC = time;
                                                }
                                            }
                                        }
                                        break;
                                }
                            }
                        }
                        break;
                    case 0x6E:
                        pathId = cmd[1] & 0xFF;
                        bulletType = cmd[2] >> 8;
                        value = cmd[2] & 0xFF;
                        index = cmd[3];
                        bits0 = cmd[4];
                        bits1 = cmd[5];
                        time = cmd[6];
                        cmd += 7;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL) {
                                animseqFireBullet(obj, bulletType, value, index, bits0, bits1, (s32) (time * 0.01f * ANIM_FPS_F));
                            }
                        }
                        break;
                    case 0x6F:
                        pathId = cmd[1] & 0xFF;
                        extra = (cmd[2] & 0xFF00) >> 8;
                        value = cmd[2] & 0xFF;
                        index = cmd[3];
                        cmd += 4;
                        path = paths[pathId];
                        if (path != NULL) {
                            obj = path->obj;
                            if (obj != NULL) {
                                model = obj->unk6C[obj->modelIndex];
                                if (extra < model->objModel->textureCount) {
                                    batch = &model->unk74[extra];
                                    textureIndex = batch->flags & 0xFF;
                                    batchTexture = model->objModel->textures[textureIndex].texture;
                                    batch->flags &= ~0xE0000;
                                    batchTexture->flags &= ~0xE0000;
                                    batchTexture->frameAdvanceDelay = (index << 8) / (ANIM_FPS * 100);
                                    switch (value) {
                                        case 1:
                                            batch->flags |= 0x80000;
                                            batchTexture->flags |= 0x80000;
                                            break;
                                        case 2:
                                            batch->flags |= 0x40000;
                                            batchTexture->flags |= 0x40000;
                                            break;
                                    }
                                }
                            }
                        }
                        break;
                    case 0x74:
                        cmd += 2;
                        frontSetInstrumentsHide(TRUE);
                        break;
                    case 0x75:
                        cmd += 2;
                        frontSetInstrumentsHide(FALSE);
                        break;
                    case 0x76:
                        cmd += 2;
                        mainSyncNextLevel();
                        break;
                    case 0x77:
                        cmd += 2;
                        if (mainGetGameFlag(0x5A) && mainGetGameFlag(0x5B) && mainGetGameFlag(0x5C)) {
                            mainChangeLevel(0xD4, mainGetNextCharacter(), 0, frontGetMode(), 1, 0);
                        } else {
                            mainFrontInit(5, 0x7F, 0);
                            frontCharSelectSetQuitMode(0);
                        }
                        break;
                    case 0x78:
                        gameFlagValue = cmd[1] & 0xFF;
                        gameFlag = cmd[2];
                        cmd += 3;
                        mainSetGameFlag(gameFlag, gameFlagValue);
                        break;
                    case 0x79:
                        x = cmd[1] & 0xFF;
                        time = cmd[2];
                        cmd += 3;
                        D_800A74EC_A80EC = time * ANIM_FPS_F * 0.01f;
                        if (D_800A74EC_A80EC > 0) {
                            D_800A74E8_A80E8 = (x - D_800A74E4_A80E4) / D_800A74EC_A80EC;
                        } else {
                            D_800A74E4_A80E4 = x;
                        }
                        break;
                    case 0x7A:
                        nextId = (cmd[1] >> 4) & 0xF;
                        groupIndex = cmd[1] & 0xF;
                        entrance = cmd[2] >> 12;
                        levelId = cmd[2] & 0xFFF;
                        cmd += 3;
                        if (levelId == 0xFFF) {
                            levelId = ((u8 *) mainGetGame())[1];
                        }
                        nextCharacter = mainGetNextCharacter();
                        if (nextId != 0) {
                            nextId--;
                            if ((nextCharacter & 3) == 3 && (nextId & 3) != 3) {
                                nextId = racingCharacter;
                            }
                        } else {
                            nextId = nextCharacter;
                        }
                        if (levelId == 0x168) {
                            frontMode = 0x17;
                        } else {
                            frontMode = frontGetMode();
                        }
                        mainChangeLevel(levelId, nextId, entrance, frontMode, 1, 0);
                        mainSetAnimGroup(groupIndex);
                        break;
                    case 0x7B:
                        D_800A74D8_A80D8 = (cmd[0] * ANIM_FPS) / 100;
                        D_800A74DC_A80DC = cmd[0] * 0.01f;
                        playState = cmd[1];
                        cmd += 2;
                        playState = (s8) (playState & 0xFF);
                        playing = playState;
                        break;
                    case 0x7C:
                        arg0 = cmd[1] & 3;
                        cmd += 2;
                        joyDisable(arg0);
#ifdef VERSION_jpn
                        mainPauseDisable(10);
#endif
                        break;
                    case 0x7D:
                        arg0 = cmd[1] & 3;
                        cmd += 2;
                        joyEnable(arg0);
                        break;
                    case 0x7E:
                        D_800A74D8_A80D8 -= (cmd[0] * ANIM_FPS) / 100;
                        D_800A74DC_A80DC -= cmd[0] * 0.01f;
                        cmd = D_800A74C8_A80C8;
                        break;
                    default:
                        break;
                }
            }
            D_800A74CC_A80CC = cmd;
        }
    }
}

AnimObject *animseqCamera(s32 index, Camera *camera) {
    AnimObject *obj;

    obj = animcamera[index];
    if (obj != NULL) {
        camera->trans.x_position = obj->trans.x_position;
        camera->trans.y_position = obj->trans.y_position;
        camera->trans.z_position = obj->trans.z_position;
        camera->unk3E = obj->unk2E;
        camera->trans.rotation.x = 0x8000 - obj->trans.rotation.x;
        camera->trans.rotation.y = -obj->trans.rotation.y;
        camera->trans.rotation.z = obj->trans.rotation.z;
        camSetFOV(D_800A74E4_A80E4, 0);
    }
    return obj;
}

/* Finds up to three path nodes near a position. pathIds holds four entries and ends with -1. */
void animseqGetPathNumbers(f32 x, f32 y, f32 z, s16 *pathIds, s16 *nodeIds) {
    s32 i;
    s32 nodeId;
    s32 count;
    f32 dx;
    f32 dy;
    f32 dz;
    AnimNode *node;
    AnimSeqPath *path;

    count = 0;
    i = 4;
    while (i--) {
        pathIds[i] = -1;
    }
    if (animpath != NULL) {
        for (i = 0; i < ANIM_PATH_COUNT; i++) {
            path = animpath[i];
            if (path != NULL) {
                node = path->nodes;
                nodeId = 0;
                while (node != NULL) {
                    dy = node->y - y;
                    if (dy > -16.0f && dy < 16.0f) {
                        dx = node->x - x;
                        dz = node->z - z;
                        if (dx * dx + dz * dz < 1024.0f) {
                            *pathIds++ = i;
                            *nodeIds++ = nodeId;
                            count++;
                            if (count == 3) {
                                return;
                            }
                            break;
                        }
                    }
                    if (node->next == path->nodes || node->next == node) {
                        node = NULL;
                    } else {
                        node = node->next;
                        nodeId++;
                    }
                }
            }
        }
    }
}

AnimSeqPath *animseqWhichPathHasObject(AnimObject *obj) {
    s32 i;

    for (i = 0; i < ANIM_PATH_COUNT; i++) {
        if (animpath[i] != NULL && animpath[i]->obj == obj) {
            return animpath[i];
        }
    }
    return NULL;
}

s32 animseqGetFirstFreeIndex(void) {
    s32 i;

    i = ANIM_PATH_COUNT;
    while (i--) {
        if (animpath[i] == NULL) {
            return i;
        }
    }
    return -1;
}

void animseqPlay(void) {
    playing = 1;
}

void animseqPause(void) {
    playing = 0;
}
