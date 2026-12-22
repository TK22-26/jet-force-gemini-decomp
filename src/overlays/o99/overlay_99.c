// RunLink resolves these imports on load. Keep the original header prototypes.
#define osTvType rl_osTvType
#define objAnimSetFrame rl_objAnimSetFrame
#define hitPlayer rl_hitPlayer
#define objFreeObject rl_objFreeObject
#define Arctanf rl_Arctanf
#define mathRnd rl_mathRnd
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define objMoveXYZnocheck rl_objMoveXYZnocheck
#define objMoveXYZ rl_objMoveXYZ
#define trackGetHeights rl_trackGetHeights
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "math/math.h"

typedef enum FrogState {
    FROG_IDLE,
    FROG_HOP,
    FROG_SQUASH,
    FROG_SQUASHED,
    FROG_UNSQUASH,
    FROG_BURST
} FrogState;

typedef struct FrogEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 radius;
    /* 0x0C */ u8 type;
} FrogEntry;

typedef struct Frog {
    /* 0x00 */ Vec3f home;
    /* 0x0C */ f32 radius;
    /* 0x10 */ f32 radiusSquared;
    /* 0x14 */ u8 state;
    /* 0x15 */ u8 type;
    /* 0x16 */ s16 timer;
    /* 0x18 */ s8 hopTimer;
    /* 0x19 */ s8 ignoreTimer;
    /* 0x1A */ s16 angle;
    /* 0x1C */ f32 hopLength;
    /* 0x20 */ f32 x;
    /* 0x24 */ f32 z;
    /* 0x28 */ f32 hopX;
    /* 0x2C */ f32 hopZ;
    /* 0x30 */ f32 squash;
    /* 0x34 */ f32 burstWidth;
    /* 0x38 */ f32 burstHeight;
    /* 0x3C */ s32 opacity;
} Frog;

typedef struct TrackHeight {
    /* 0x00 */ f32 y;
} TrackHeight;

s32 objAnimSetFrame(Object *obj, f32 frame);
s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
void objFreeObject(Object *obj);
void objMoveXYZnocheck(void);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
s32 trackGetHeights(f32 x, f32 z, s32 flags, TrackHeight ***heights);
void partUpdateTriggers(Object *obj, s32 updateRate);

void frogInit(Object *obj, FrogEntry *entry) {
    Frog *frog;

    frog = (Frog *) obj->racer;
    frog->type = entry->type;
    frog->home.x = obj->segment.trans.x_position;
    frog->home.y = obj->segment.trans.y_position;
    frog->home.z = obj->segment.trans.z_position;
    frog->radius = entry->radius;
    frog->radiusSquared = frog->radius * frog->radius;
    frog->state = FROG_IDLE;
    frog->x = obj->segment.trans.x_position;
    frog->z = obj->segment.trans.z_position;
    frog->squash = 1.0f;
    frog->burstWidth = 1.0f;
    frog->burstHeight = 1.0f;
    frog->ignoreTimer = 0;
    frog->opacity = 256;
    obj->segment.pad3A[0] = 0;
}

void frogControl(Object *obj, s32 updateRate) {
    Frog *frog;
    s32 i;
    s32 hop;
    s32 found; // Also holds the ignore timer.
    UNUSED s32 pad;
    f32 rate;
    f32 tvRate;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 speed;
    Object *players[8];
    TrackHeight **heights;

    rate = updateRate;
    tvRate = rate;
    if (osTvType == OS_TV_TYPE_PAL) {
        tvRate = rate * 1.2f;
    }
    frog = (Frog *) obj->racer;
    switch (frog->state) {
        case FROG_IDLE:
            objAnimSetFrame(obj, 0);
            hop = FALSE;
            found = frog->ignoreTimer;
            if (found > 0) {
                frog->ignoreTimer = found - updateRate;
            }
            if (hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                          96.0f, 1, players) > 0) {
                dx = obj->segment.trans.x_position - players[0]->segment.trans.x_position;
                dy = obj->segment.trans.y_position - players[0]->segment.trans.y_position;
                dz = obj->segment.trans.z_position - players[0]->segment.trans.z_position;
                if (frog->ignoreTimer <= 0 && (dx * dx) + (dy * dy) + (dz * dz) < 1600.0f) {
                    if (frog->type != 0) {
                        objFreeObject(obj);
                        return;
                    }
                    frog->state = FROG_SQUASH;
                } else {
                    frog->hopLength = 72.0f;
                    if (frog->type != 0) {
                        frog->hopLength *= 1.34f;
                    }
                    frog->angle = Arctanf(-dx, -dz) + 0x8000;
                    hop = TRUE;
                }
            } else {
                frog->timer -= updateRate;
                if (frog->timer < 0) {
                    hop = TRUE;
                    frog->hopLength = mathRnd(40, 72);
                    frog->angle = obj->segment.trans.rotation.y_rotation + mathRnd(-0x4000, 0x4000);
                }
            }
            if (hop) {
                for (i = 0, found = FALSE; i < 4 && !found; i++) {
                    frog->hopX = Sinf(frog->angle) * frog->hopLength;
                    frog->hopZ = Cosf(frog->angle) * -frog->hopLength;
                    dx = obj->segment.trans.x_position + frog->hopX - frog->home.x;
                    dz = obj->segment.trans.z_position + frog->hopZ - frog->home.z;
                    if ((dx * dx) + (dz * dz) < frog->radiusSquared) {
                        found = TRUE;
                    } else {
                        frog->angle += 0x4000;
                    }
                }
                if (!found) {
                    dx = frog->home.x - obj->segment.trans.x_position;
                    dz = frog->home.z - obj->segment.trans.z_position;
                    frog->angle = Arctanf(dx, dz);
                }
                frog->state = FROG_HOP;
                frog->x = obj->segment.trans.x_position;
                frog->z = obj->segment.trans.z_position;
                frog->hopTimer = 32;
                obj->segment.trans.rotation.y_rotation = -frog->angle;
            }
            break;
        case FROG_HOP:
            frog->hopTimer -= updateRate;
            found = frog->ignoreTimer;
            if (found > 0) {
                frog->ignoreTimer = found - updateRate;
            }
            if (frog->hopTimer < 0) {
                frog->state = FROG_IDLE;
                frog->timer = mathRnd(0, 300);
                frog->hopTimer = 0;
            }
            objAnimSetFrame(obj, (32.0f - frog->hopTimer) * 0.03125f);
            speed = (Cosf(frog->hopTimer << 10) + 1.0f) * 0.5f;
            obj->segment.trans.x_position = frog->x;
            obj->segment.trans.z_position = frog->z;
            obj->segment.unk1C = frog->hopX * speed;
            obj->segment.unk24 = frog->hopZ * speed;
            objMoveXYZnocheck();
            objMoveXYZ(obj, obj->segment.unk1C, 0.0f, obj->segment.unk24);
            if (trackGetHeights(obj->segment.trans.x_position, obj->segment.trans.z_position, 0x800, &heights)) {
                obj->segment.trans.y_position = 0.0f;
                objMoveXYZnocheck();
                objMoveXYZ(obj, 0.0f, heights[0]->y, 0.0f);
            }
            if (frog->ignoreTimer <= 0 && (frog->hopTimer < 6 || frog->hopTimer > 26)) {
                if (hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position,
                              obj->segment.trans.z_position, 40.0f, 0, players)) {
                    if (frog->type != 0) {
                        objFreeObject(obj);
                        return;
                    }
                    frog->state = FROG_SQUASH;
                }
            }
            break;
        case FROG_SQUASH:
            frog->squash -= 0.15f * tvRate;
            if (frog->squash < 0.05f) {
                frog->squash = 0.05f;
                frog->state = FROG_SQUASHED;
                frog->timer = 40;
            }
            break;
        case FROG_SQUASHED:
            frog->timer -= updateRate;
            if (frog->timer < 0) {
                frog->state = FROG_UNSQUASH;
            }
            break;
        case FROG_UNSQUASH:
            if (frog->squash > 1.0f) {
                frog->squash = 1.0f;
                frog->state = FROG_IDLE;
                frog->timer = 0;
                frog->ignoreTimer = 60;
            } else {
                frog->squash += 0.15f * tvRate;
            }
            break;
        case FROG_BURST:
            obj->unk84 = 1;
            partUpdateTriggers(obj, updateRate);
            frog->burstWidth += 0.3f * rate;
            frog->burstHeight -= 0.1f * rate;
            if (frog->burstHeight < 0.3f) {
                frog->burstHeight = 0.3f;
                frog->opacity -= updateRate << 5;
                if (frog->opacity <= 0) {
                    frog->opacity = 0;
                    objFreeObject(obj);
                }
            }
            break;
    }
}
