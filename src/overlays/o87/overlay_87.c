// RunLink resolves these imports on load. Keep the original header prototypes.
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define levelGetObjectID rl_levelGetObjectID
#define hitInitObjectHit rl_hitInitObjectHit
#define trackGetHeights rl_trackGetHeights
#define levelObjectFlagSet rl_levelObjectFlagSet
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define levelSetObjectFlag rl_levelSetObjectFlag
#define amSndPlayXYZ rl_amSndPlayXYZ
#define squadsAddInterestingEvent rl_squadsAddInterestingEvent
#define explosionStart rl_explosionStart
#define partUpdateTriggers rl_partUpdateTriggers
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define bloodSpurtAdd rl_bloodSpurtAdd
#define objSetupObject rl_objSetupObject
#define explosionAddBlast rl_explosionAddBlast
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define objFreeObject rl_objFreeObject
#define trackGetBlock rl_trackGetBlock

#include "common.h"
#include "audio.h"
#include "level.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

#define CRATE_BOB_TIME 32
#define CRATE_POSITION_COUNT 5
#define CRATE_POSITION_MASK 7

// Entries of the blast array in damagecrateControl.
#define BLAST_POWER 0
#define BLAST_RADIUS 1
#define BLAST_HEIGHT 2

#define SOUND_CRATE_BREAK 34
#define SOUND_CRATE_DAMAGE 405

typedef enum CrateDamageFlags {
    CRATE_SOUND_BREAK = 0x01,
    CRATE_SOUND_DAMAGE = 0x02,
    CRATE_DESTROYED = 0x10,
    CRATE_BOB = 0x20
} CrateDamageFlags;

typedef enum CrateDebrisType {
    CRATE_DEBRIS_OBJECT,
    CRATE_DEBRIS_BLOOD
} CrateDebrisType;

typedef enum CrateMotion {
    CRATE_MOTION_UP = 1,
    CRATE_MOTION_DOWN = 2
} CrateMotion;

typedef struct DamageCrateEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 pad2[0x9];
    /* 0x0B */ u8 scale; // 64 is normal size.
    /* 0x0C */ u8 yaw;
} DamageCrateEntry;

// One damage stage. The object model index selects the current stage.
typedef struct CrateStage {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 debrisCount;
    /* 0x02 */ u8 positionMask;
    /* 0x03 */ u8 debrisType;
    /* 0x04 */ s16 debrisObject;
    /* 0x06 */ s8 explosion; // -1 for none.
    /* 0x07 */ u8 explosionPosition;
    /* 0x08 */ s32 triggers;
    /* 0x0C */ s16 triggerTime;
    /* 0x0E */ u16 timedTriggers;
    /* 0x10 */ f32 blastHeight;
    /* 0x14 */ f32 blastRadius;
    /* 0x18 */ f32 blastPower;
    /* 0x1C */ s16 hits;
    /* 0x1E */ s16 hitsMin; // Weaker hits are ignored.
} CrateStage;

typedef struct DamageCrate {
    /* 0x00 */ s16 hits;
    /* 0x02 */ s8 bobTimer;
    /* 0x03 */ s8 triggerTimer;
    /* 0x04 */ s32 triggers;
    /* 0x08 */ s8 falling;
    /* 0x09 */ s8 grounded; // -15 when resting on the track at the start.
    /* 0x0A */ s8 motion;
    /* 0x0B */ s8 bobbing;
    /* 0x0C */ f32 groundY;
    /* 0x10 */ f32 shadowScale;
    /* 0x14 */ Object *support;
    /* 0x18 */ s32 objectID;
    /* 0x1C */ s32 unk1C;
} DamageCrate;

typedef struct CrateHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x1B];
    /* 0x1F */ s8 modelCount;
    /* 0x20 */ u8 pad20[0x34];
    /* 0x54 */ f32 shadowScale;
} CrateHeader;

typedef struct CrateHit {
    /* 0x00 */ u8 pad0[0x6];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ u8 pad8[0x2];
    /* 0x0A */ u16 flags;
} CrateHit;

typedef struct FlyingDebrisEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ u8 life;
    /* 0x0F */ u8 triggers;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 gravity;
} FlyingDebrisEntry;

typedef struct TrackHeight {
    /* 0x00 */ f32 y;
} TrackHeight;

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ Object *object;
    /* 0x04 */ f32 unk4[7];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

#define OBJ_HEADER(obj) ((CrateHeader *) (obj)->segment.header)
#define OBJ_CRATE(obj) ((DamageCrate *) (obj)->racer)
#define OBJ_HIT(obj) ((CrateHit *) (obj)->unk4C)
#define OBJ_MODEL_INDEX(obj) (*(s8 *) &(obj)->segment.pad3A[0])
#define OBJ_ID(obj) (*(s16 *) &(obj)->segment.pad2C[0])
#define OBJ_BLOCK(obj) (*(s16 *) &(obj)->segment.pad2C[2])
#define OBJ_SHADOW(obj) (*(f32 **) &(obj)->pad4C[0])
#define OBJ_SHADING(obj) (*(f32 **) &(obj)->pad4C[4])
#define OBJ_VELOCITY(obj) ((Vec3f *) &(obj)->segment.unk1C)
#define OBJ_GRAVITY(obj) (*(f32 *) &(obj)->unk88)
#define OBJ_LIFE(obj) (*(s32 *) (obj)->pad8C)

s32 __MODULE00087 = 87;

CrateStage gCrateStages309[] = {
    { 0x20, 0, 0x00, 0, -1, -1, 0, 0x00, 60, 0x0008, 0.0f, 0.0f, 0.0f, 1024, 1 },
    { 0x31, 0, 0x00, 0, -1, -1, 0, 0x07, 60, 0x0008, 0.0f, 0.0f, 0.0f, 1024, 1 },
};

CrateStage gCrateStages360[] = {
    { 0x20, 0, 0x00, 0, -1, -1, 0, 0x00, 60, 0x0008, 0.0f, 0.0f, 0.0f, 1024, 1 },
    { 0x31, 0, 0x00, 0, -1, -1, 0, 0x07, 60, 0x0008, 0.0f, 0.0f, 0.0f, 1024, 1 },
};

CrateStage gCrateStages369[] = {
    { 0x00, 0, 0x00, 0, -1, -1, 0, 0x00, 60, 0x0800, 0.0f, 0.0f, 0.0f, 1024, 1 },
    { 0x01, 4, 0x00, 0, 569, -1, 0, 0x0C, 60, 0x0800, 0.0f, 0.0f, 0.0f, 1024, 1 },
    { 0x01, 6, 0x00, 0, 569, -1, 0, 0x33E, 60, 0x1C00, 0.0f, 0.0f, 0.0f, 1024, 1 },
    { 0x11, 6, 0x00, 0, 569, -1, 0, 0xC1, 60, 0x1400, 0.0f, 0.0f, 0.0f, 1024, 1 },
};

CrateStage gCrateStages424[] = {
    { 0x02, 8, 0x00, 1, -1, -1, 0, 0x0F, 0, 0x0000, 0.0f, 0.0f, 0.0f, 1024, 1 },
    { 0x12, 8, 0x00, 1, -1, -1, 0, 0x0F, 0, 0x0000, 0.0f, 0.0f, 0.0f, 1024, 1 },
};

CrateStage gCrateStagesDefault[] = {
    { 0x31, 5, 0x00, 0, 569, 11, 1, 0x1F, 90, 0x0020, 0.0f, 0.0f, 0.0f, 1024, 1 },
};

Vec3f gCrateExplosionOffset = { 0.0f, 45.0f, 0.0f };

CrateStage gCrateStages451[] = {
    { 0x01, 4, 0x00, 0, 569, -1, 0, 0x02, 60, 0x0001, 0.0f, 0.0f, 0.0f, 1536, 1536 },
    { 0x01, 4, 0x00, 0, 569, -1, 0, 0x04, 60, 0x0001, 0.0f, 0.0f, 0.0f, 1536, 1536 },
    { 0x11, 6, 0x00, 0, 569, -1, 0, 0x18, 90, 0x0001, 0.0f, 0.0f, 0.0f, 1536, 1536 },
};

CrateStage gCrateStages734[] = {
    { 0x01, 6, 0x00, 0, 569, -1, 0, 0x01, 0, 0x0000, 0.0f, 0.0f, 0.0f, 3072, 1 },
    { 0x01, 6, 0x00, 0, 569, -1, 0, 0x01, 0, 0x0000, 0.0f, 0.0f, 0.0f, 3072, 1 },
    { 0x11, 6, 0x00, 0, 569, -1, 0, 0x01, 0, 0x0000, 0.0f, 0.0f, 0.0f, 3072, 1 },
};

CrateStage gCrateStages716[] = {
    { 0x31, 5, 0x00, 0, 569, 11, 1, 0x1F, 90, 0x0020, 0.0f, 0.0f, 0.0f, 1024, 1 },
};

CrateStage gCrateStages88[] = {
    { 0x20, 0, 0x00, 0, -1, -1, 0, 0x00, 60, 0x0008, 0.0f, 0.0f, 0.0f, 3072, 1536 },
    { 0x31, 4, 0x00, 0, 569, -1, 0, 0x07, 60, 0x0008, 0.0f, 0.0f, 0.0f, 3072, 1536 },
};

extern s32 rl___MODULE00087;

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
s32 trackGetHeights(f32 x, f32 z, s32 flags, TrackHeight ***heights);
void squadsAddInterestingEvent(s32 arg0, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void explosionStart(s16 type, s16 x, s16 y, s16 z, s32 arg4, Object *owner);
void partUpdateTriggers(Object *obj, s32 updateRate);
void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 arg7, f32 scale);
void explosionAddBlast(f32 x, f32 y, f32 z, f32 radius, f32 height, f32 arg5, s32 power, Object *owner);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void objFreeObject(Object *obj);
s32 trackGetBlock(f32 x, f32 y, f32 z);

CrateStage *damagecrateGetStages(s32 objectID) {
    switch (objectID) {
        case 309:
            return gCrateStages309;
        case 360:
            return gCrateStages360;
        case 369:
            return gCrateStages369;
        case 424:
            return gCrateStages424;
        case 451:
            return gCrateStages451;
        case 734:
        case 735:
            return gCrateStages734;
        case 716:
            return gCrateStages716;
        case 88:
            return gCrateStages88;
    }
    return gCrateStagesDefault;
}

// Scales, turns and moves a list of points into world space.
void damagecrateTransformPoints(ObjectTransform *trans, s32 count, Vec3f *in, Vec3f *out) {
    f32 inX;
    f32 inY;
    f32 inZ;
    f32 x;
    f32 y;
    f32 z;
    f32 scale;
    f32 sine;
    f32 cosine;

    scale = trans->scale;
    x = trans->x_position;
    y = trans->y_position;
    z = trans->z_position;
    sine = Sinf(trans->rotation.y_rotation) * scale;
    cosine = Cosf(trans->rotation.y_rotation) * scale;
    while (count--) {
        inX = in->x;
        inY = in->y;
        inZ = in->z;
        out->x = inX * cosine + inZ * sine + x;
        out->y = inY * scale + y;
        out->z = inZ * cosine - inX * sine + z;
        in++;
        out++;
    }
}

void damagecrateInit(Object *obj, DamageCrateEntry *entry, s32 arg2) {
    s32 i;
    s32 count;
    s32 ground;
    f32 scale;
    DamageCrate *crate;
    CrateStage *stage;
    TrackHeight **heights;

    crate = (DamageCrate *) obj->racer;
    scale = entry->scale / 64.0f;
    if (scale < 0.1f) {
        scale = 0.1f;
    }
    obj->segment.trans.scale = OBJ_HEADER(obj)->scale * scale;
    crate->shadowScale = OBJ_HEADER(obj)->shadowScale * scale;
    if (OBJ_SHADOW(obj) != NULL) {
        *OBJ_SHADOW(obj) = 0.0f;
    }
    obj->segment.trans.rotation.y_rotation = entry->yaw << 8;
    if (arg2 == 0) {
        crate->objectID = levelGetObjectID(1);
    }
    OBJ_MODEL_INDEX(obj) = 0;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    stage = damagecrateGetStages(entry->objectID);
    crate->hits = stage->hits;
    crate->bobTimer = CRATE_BOB_TIME;
    crate->triggerTimer = 0;
    crate->groundY = obj->segment.trans.y_position;
    count = trackGetHeights(obj->segment.trans.x_position, obj->segment.trans.z_position, 0x800, &heights);
    if (count == 0 || crate->groundY < heights[count - 1]->y) {
        crate->grounded = TRUE;
        crate->motion = 0;
    } else {
        ground = -1;
        for (i = 0; i < count; i++) {
            if (heights[i]->y >= crate->groundY - 5.0f && heights[i]->y <= crate->groundY + 5.0f) {
                ground = i;
                i = count;
            }
        }
        if (ground == -1) {
            crate->grounded = FALSE;
            crate->motion = CRATE_MOTION_DOWN;
        } else {
            crate->groundY = heights[ground]->y + 1.0f;
            crate->grounded = -15;
            crate->motion = 0;
        }
    }
    obj->segment.unk20 = 0.0f;
    crate->support = NULL;
    crate->bobbing = FALSE;
    obj->unk88 = 0;
    if (levelObjectFlagSet(crate->objectID)) {
        if (entry->objectID != 716 && entry->objectID != 734 && entry->objectID != 735) {
            OBJ_MODEL_INDEX(obj) = OBJ_HEADER(obj)->modelCount - 1;
            OBJ_HIT(obj)->flags &= ~1;
            if ((crate->grounded & 0xF0) && OBJ_SHADOW(obj) != NULL) {
                *OBJ_SHADOW(obj) = crate->shadowScale;
            }
        }
    }
}

void damagecrateControl(Object *obj, s32 updateRate) {
    DamageCrate *crate;
    CrateStage *stage;
    s32 flags;
    s32 debrisType;
    s32 explosion;
    s32 explosionPosition;
    s32 triggers;
    s32 sound;
    f32 blast[3];
    f32 radius;
    Vec3f start;
    Vec3f end;
    s32 debrisCount;
    TrackIntersect result;
    FlyingDebrisEntry debrisEntry;
    s32 positionMask;
    Vec3f positions[CRATE_POSITION_COUNT];
    s32 i;
    Vec3f velocity;
    Vec3s rotation;

    crate = (DamageCrate *) obj->racer;
    runlinkSetDestructTimer(rl___MODULE00087, 2, 2);
    if ((OBJ_HIT(obj)->flags & 1) || crate->unk1C != 0) {
        stage = damagecrateGetStages(obj->unk4A);
        if (stage == gCrateStagesDefault) {
            damagecrateTransformPoints(&obj->segment.trans, 1, &gCrateExplosionOffset, &positions[1]);
        }
        stage += OBJ_MODEL_INDEX(obj);
        if (obj->unk5C->unk130 < stage->hitsMin) {
            obj->unk5C->unk130 = 0;
        }
        crate->hits = crate->hits - obj->unk5C->unk130 - obj->unk88;
        obj->unk88 = 0;
        crate->unk1C = 0;
        stage--;
        if (OBJ_HIT(obj)->unk6 <= 0) {
            positions[0].x = obj->segment.trans.x_position;
            positions[0].y = obj->segment.trans.y_position;
            positions[0].z = obj->segment.trans.z_position;
            flags = 0;
            debrisCount = 0;
            positionMask = 0;
            explosion = -1;
            blast[BLAST_HEIGHT] = 0.0f;
            blast[BLAST_RADIUS] = 0.0f;
            blast[BLAST_POWER] = 0.0f;
            triggers = 0;
            sound = -1;
            while (crate->hits <= 0 && OBJ_MODEL_INDEX(obj) < OBJ_HEADER(obj)->modelCount - 1) {
                OBJ_MODEL_INDEX(obj)++;
                stage++;
                crate->hits += stage->hits;
                flags |= stage->flags;
                if (debrisCount < stage->debrisCount) {
                    debrisCount = stage->debrisCount;
                    debrisType = stage->debrisType;
                    debrisEntry.common.objectID = stage->debrisObject;
                }
                positionMask |= stage->positionMask;
                if (stage->explosion != -1) {
                    explosion = stage->explosion;
                    explosionPosition = stage->explosionPosition;
                }
                triggers |= stage->triggers;
                if (crate->triggerTimer < stage->triggerTime) {
                    crate->triggerTimer = stage->triggerTime;
                }
                crate->triggers |= stage->timedTriggers;
                if (blast[BLAST_HEIGHT] < stage->blastHeight) {
                    blast[BLAST_HEIGHT] = stage->blastHeight;
                }
                if (blast[BLAST_RADIUS] < stage->blastRadius) {
                    blast[BLAST_RADIUS] = stage->blastRadius;
                }
                if (blast[BLAST_POWER] < stage->blastPower) {
                    blast[BLAST_POWER] = stage->blastPower;
                }
            }
            if (flags & CRATE_DESTROYED) {
                OBJ_HIT(obj)->flags &= ~1;
                levelSetObjectFlag(crate->objectID);
            }
            if ((flags & CRATE_BOB) && crate->bobTimer == CRATE_BOB_TIME) {
                crate->bobTimer = 0;
            }
            if (flags & CRATE_SOUND_BREAK) {
                sound = SOUND_CRATE_BREAK;
            }
            if (flags & CRATE_SOUND_DAMAGE) {
                sound = SOUND_CRATE_DAMAGE;
            }
            if (sound != -1) {
                amSndPlayXYZ(sound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 4, NULL);
                squadsAddInterestingEvent(0, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                          obj->segment.trans.z_position, 5, 1, 34);
            }
            if (explosion >= 0) {
                explosionStart(explosion, positions[explosionPosition].x, positions[explosionPosition].y,
                               positions[explosionPosition].z, 100, NULL);
            }
            if (triggers != 0) {
                if ((crate->grounded & 0xF0) && OBJ_SHADOW(obj) != NULL) {
                    *OBJ_SHADOW(obj) = crate->shadowScale;
                }
                obj->unk84 = triggers;
                partUpdateTriggers(obj, 2);
            }
            if (debrisCount > 0) {
                i = 0;
                if (debrisType == CRATE_DEBRIS_OBJECT) {
#ifdef VERSION_pal
                    debrisEntry.life = 50;
#else
                    debrisEntry.life = 60;
#endif
                    debrisEntry.triggers = 1;
                    debrisEntry.gravity = -0.3f;
                    debrisEntry.yaw = mathRnd(0, 0x10000);
                }
                if (positionMask & CRATE_POSITION_MASK) {
                    while (!((1 << i) & positionMask)) {
                        i = (i + 1) & 7;
                    }
                }
                while (debrisCount--) {
                    if (debrisType == CRATE_DEBRIS_BLOOD) {
                        rotation.y_rotation = mathRnd(0, 0x10000);
                        rotation.x_rotation = mathRnd(0x1000, 0x3000);
                        velocity.z = mathRnd(450, 600) * -0.01f;
                        mathOneFloatPY(&rotation, &velocity);
                        bloodSpurtAdd(positions[i].x, positions[i].y, positions[i].z, velocity.x, velocity.y, velocity.z,
                                      *OBJ_SHADING(obj) * 255.0f, 1, 1.0f);
                    } else {
                        debrisEntry.common.x = positions[i].x;
                        debrisEntry.common.y = positions[i].y;
                        debrisEntry.common.z = positions[i].z;
                        debrisEntry.pitch = mathRnd(0x2800, 0x3800);
                        debrisEntry.speed = mathRnd(750, 900) * 0.01f;
                        // The stack frame has no slot for another pointer, so a finished variable is reused here.
                        // The compiled code does not show which one.
                        stage = (CrateStage *) objSetupObject(&debrisEntry.common, 1);
                        if (stage != NULL) {
                            ((Object *) stage)->segment.unk3C = 0;
                        }
                    }
                    debrisEntry.yaw += mathRnd(0x2000, 0x6000);
                    if (positionMask & CRATE_POSITION_MASK) {
                        do {
                            i = (i + 1) & 7;
                        } while (!((1 << i) & positionMask));
                    }
                }
            }
            if (blast[BLAST_HEIGHT] > 0.0f) {
                explosionAddBlast(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                  obj->segment.trans.z_position, blast[BLAST_RADIUS], blast[BLAST_HEIGHT],
                                  blast[BLAST_POWER], 100, NULL);
            }
        }
    }
    if (crate->triggerTimer != 0) {
        crate->triggerTimer -= updateRate;
        obj->unk84 = crate->triggers;
        partUpdateTriggers(obj, updateRate);
        if (crate->triggerTimer < 0) {
            crate->triggerTimer = 0;
            crate->triggers = 0;
        }
    }
    if (crate->bobTimer < CRATE_BOB_TIME) {
        crate->bobTimer += updateRate;
        if (crate->bobTimer > CRATE_BOB_TIME) {
            crate->bobTimer = CRATE_BOB_TIME;
        }
        obj->segment.trans.rotation.z_rotation = (s16) (Sinf(crate->bobTimer << 11) * 2048.0f) & 0xFFF0;
        obj->segment.trans.y_position = crate->groundY + Sinf(crate->bobTimer << 10) * 16.0f;
        crate->bobbing = TRUE;
    } else {
        obj->segment.trans.y_position = crate->groundY;
        crate->bobbing = FALSE;
    }
    if (crate->support != NULL) {
        if ((OBJ_CRATE(crate->support)->motion & 3) || OBJ_CRATE(crate->support)->bobbing) {
            crate->falling = TRUE;
        } else if (crate->motion & 3) {
            crate->falling = TRUE;
        } else {
            crate->falling = FALSE;
        }
    } else {
        crate->falling = TRUE;
    }
    if (!crate->grounded && crate->falling) {
        radius = obj->segment.trans.scale * 20.0f;
        obj->segment.unk20 -= 0.5f * (f32) updateRate;
        start.x = obj->segment.trans.x_position;
        start.y = crate->groundY + radius;
        start.z = obj->segment.trans.z_position;
        end.x = obj->segment.trans.x_position;
        end.y = crate->groundY + radius + obj->segment.unk20 * (f32) updateRate;
        end.z = obj->segment.trans.z_position;
        trackMakePolylist(1, &start, &end, &radius, 0xCE000000, 0, NULL);
        if (trackGetIntersect(obj, &start, &end, radius, 32, &result)) {
            if (result.unk25 & 2) {
                crate->grounded = TRUE;
                crate->motion = 0;
                obj->segment.unk20 = 0.0f;
            } else if (result.unk25 & 0x10) {
                crate->support = result.object;
                obj->segment.unk20 = (end.y - start.y) / (f32) updateRate;
            }
        } else {
            crate->support = NULL;
            obj->segment.unk20 = (end.y - start.y) / (f32) updateRate;
        }
        if (obj->segment.unk20 > 0.0f) {
            crate->motion = CRATE_MOTION_UP;
        } else if (obj->segment.unk20 < 0.0f) {
            crate->motion = CRATE_MOTION_DOWN;
        } else if (obj->segment.unk20 == 0.0f) {
            if (crate->motion & CRATE_MOTION_UP) {
                crate->motion = CRATE_MOTION_DOWN;
            } else if (crate->motion & CRATE_MOTION_DOWN) {
                crate->motion = 0;
            }
        }
        obj->segment.trans.x_position = end.x;
        crate->groundY = end.y - radius;
        obj->segment.trans.z_position = end.z;
    }
}

void flyingdebrisInit(Object *obj, FlyingDebrisEntry *entry) {
    obj->segment.trans.rotation.y_rotation = entry->yaw;
    obj->segment.trans.rotation.x_rotation = entry->pitch;
    OBJ_VELOCITY(obj)->z = -entry->speed;
    mathOneFloatPY(&obj->segment.trans.rotation, OBJ_VELOCITY(obj));
    obj->unk84 = entry->triggers;
    OBJ_GRAVITY(obj) = entry->gravity;
    OBJ_LIFE(obj) = entry->life << 3;
}

void flyingdebrisControl(Object *obj, s32 updateRate) {
    s32 i;

    OBJ_LIFE(obj) -= updateRate << 3;
    if (OBJ_LIFE(obj) <= 0) {
        objFreeObject(obj);
    } else {
        i = updateRate;
        while (i--) {
            obj->segment.trans.x_position += obj->segment.unk1C;
            obj->segment.trans.y_position += obj->segment.unk20;
            obj->segment.trans.z_position += obj->segment.unk24;
            obj->segment.unk20 += OBJ_GRAVITY(obj);
        }
        OBJ_BLOCK(obj) = trackGetBlock(obj->segment.trans.x_position, obj->segment.trans.y_position,
                                       obj->segment.trans.z_position);
        obj->segment.trans.rotation.x_rotation += updateRate << 11;
        obj->segment.trans.rotation.z_rotation += updateRate << 11;
        partUpdateTriggers(obj, updateRate);
    }
}

void damagecrateChangeHitsmin(s32 objectID, s16 hitsMin) {
    damagecrateGetStages(objectID)->hitsMin = hitsMin;
}

void damagecrateRepair(Object *obj) {
    DamageCrate *crate;

    crate = (DamageCrate *) obj->racer;
    crate->hits = damagecrateGetStages(OBJ_ID(obj))->hits;
}
