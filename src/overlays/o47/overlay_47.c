// RunLink resolves these imports on load. Keep the original header prototypes.
#define animscroll rl_animscroll
#define trackAddTextureScroll rl_trackAddTextureScroll
#define animlight rl_animlight
#define changeLightColour rl_changeLightColour
#define changeLightIntensity rl_changeLightIntensity
#define playing rl_playing
#define partUpdateTriggers rl_partUpdateTriggers
#define trackGetBlock rl_trackGetBlock
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define animpath rl_animpath
#define Powerf rl_Powerf
#define objAnimDframe rl_objAnimDframe
#define animcamera rl_animcamera
#define texAnimateSprite rl_texAnimateSprite
#define modGenAnimMatrices rl_modGenAnimMatrices
#define lightObject rl_lightObject
#define objMakeGunMtx rl_objMakeGunMtx
#define objAnimTextures rl_objAnimTextures
#define objSetupObject rl_objSetupObject
#define camPushFloatModelMtx rl_camPushFloatModelMtx
#define mathRpyXyzMtx rl_mathRpyXyzMtx
#define camPushMuzzleMtx rl_camPushMuzzleMtx
#define mainGetGameFlag rl_mainGetGameFlag
#define mathRnd rl_mathRnd
#define hoovergemCreate rl_hoovergemCreate
#define mathOneFloatPY rl_mathOneFloatPY
#define bloodSpurtAdd rl_bloodSpurtAdd
#define fontUseFont rl_fontUseFont
#define fontBackground rl_fontBackground
#define front_text rl_front_text
#define fontStringWidth rl_fontStringWidth
#define fontColour rl_fontColour
#define fxDrawWindow rl_fxDrawWindow
#define fontPrintXY rl_fontPrintXY

#include "common.h"
#include "font.h"
#include "lights.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"
#include "overlays/animseq.h"
#include "textures.h"

#ifdef VERSION_pal
#define ANIM_FPS_F 50.0f
#define ANIM_FRAME_STEP(rate) ((rate) * 1.2f)
#else
#define ANIM_FPS_F 60.0f
#define ANIM_FRAME_STEP(rate) (rate)
#endif

#define ANIM_SCROLL_COUNT 8
#define ANIM_LIGHT_COUNT 12
#define ANIM_CAMERA_COUNT 4
#define ANIM_CAPTION_COUNT 5
#define CAPTION_HEIGHT 24
#define CAPTION_ALIGNMENT 12 // Centred on both axes

#define ANIM_SCROLL_FREE 255
#define ANIM_PLAYER_BEHAVIOR 51
#define HOOVERGEM_BITS 255
#define PHYSICAL_MASK 0x7FFFFFFF

enum AnimPathFlags {
    ANIM_PATH_PLAYING = 0x01,
    ANIM_PATH_CAMERA = 0x02,
    ANIM_PATH_HELD = 0x04,
    ANIM_PATH_LOCKED = 0x08,
    ANIM_PATH_LOOPED = 0x80
};

// Values read from a path node by animseqSampleCurve.
enum AnimChannel {
    ANIM_CHANNEL_X,
    ANIM_CHANNEL_Y,
    ANIM_CHANNEL_Z,
    ANIM_CHANNEL_YAW,
    ANIM_CHANNEL_PITCH,
    ANIM_CHANNEL_ROLL,
    ANIM_CHANNEL_SCALE
};

// How a path turns its object.
enum AnimRotationMode {
    ANIM_ROTATE_NODES,
    ANIM_ROTATE_SPIN,
    ANIM_ROTATE_TANGENT,
    ANIM_ROTATE_TARGET
};

/* Size: 0x2C bytes */
typedef struct AnimNode {
    /* 0x00 */ s16 rotation[3];
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 linear;
    /* 0x08 */ f32 scale;
    /* 0x0C */ f32 x;
    /* 0x10 */ f32 y;
    /* 0x14 */ f32 z;
    /* 0x18 */ s16 spin[3];
    /* 0x1E */ u8 unk1E;
    /* 0x20 */ f32 speed;
    /* 0x24 */ struct AnimNode *prev;
    /* 0x28 */ struct AnimNode *next;
} AnimNode;

typedef struct AnimObjectHeader {
    /* 0x00 */ f32 scale;
    /* 0x04 */ u8 pad4[0x10];
    /* 0x14 */ u16 flags;
    /* 0x16 */ u8 pad16[0x8];
    /* 0x1E */ s8 modelType; // 0 for models, 1 for sprites
    /* 0x1F */ u8 pad1F[0x35];
    /* 0x54 */ f32 shadowScale;
} AnimObjectHeader;

typedef struct AnimObjectShadow {
    /* 0x00 */ f32 scale;
} AnimObjectShadow;

typedef struct AnimObjectLighting {
    /* 0x00 */ f32 brightness;
} AnimObjectLighting;

typedef struct AnimObjectPhit {
    /* 0x000 */ u8 pad0[0x118];
    /* 0x118 */ Vec3f prevPosition;
    /* 0x124 */ s16 prevRoll;
    /* 0x126 */ s16 prevPitch;
    /* 0x128 */ s16 prevYaw;
    /* 0x12A */ u8 pad12A[0x4];
    /* 0x12E */ s16 prevValid;
} AnimObjectPhit;

typedef struct AnimObjectChildren {
    /* 0x00 */ s32 count;
    /* 0x04 */ struct AnimObject *objects[10];
} AnimObjectChildren;

// Behavior data of an animated player.
typedef struct AnimPlayer {
    /* 0x00 */ Matrix gunMtx;
    /* 0x40 */ Vec3f muzzle;
} AnimPlayer;

// The parts of Object used by path playback.
typedef struct AnimObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x4];
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 animFrame;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 block;
    /* 0x30 */ u8 pad30[0x9];
    /* 0x39 */ u8 opacity;
    /* 0x3A */ s8 modelIndex;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ AnimObjectHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ s16 objectId;
    /* 0x4C */ u8 pad4C[0x4];
    /* 0x50 */ AnimObjectShadow *shadow;
    /* 0x54 */ AnimObjectLighting *lighting;
    /* 0x58 */ u8 pad58[0x4];
    /* 0x5C */ AnimObjectPhit *phit;
    /* 0x60 */ AnimObjectChildren *children;
    /* 0x64 */ u8 pad64[0x4];
    /* 0x68 */ AnimPlayer *player;
    union {
        /* 0x6C */ ModelInstance_JFG **models;
        /* 0x6C */ TextureSprite **sprites;
    };
    /* 0x70 */ u8 pad70[0x18];
    /* 0x88 */ struct AnimObject *owner;
    /* 0x8C */ s32 weapon;
} AnimObject;

typedef struct AnimSeqPath {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 targetId;
    /* 0x02 */ s16 objectId;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ AnimObject *obj;
    /* 0x0C */ f32 animSpeed;
    /* 0x10 */ f32 turnRate;
    /* 0x14 */ u8 animReversed;
    /* 0x15 */ u8 rotationMode;
    /* 0x16 */ u8 flags;
    /* 0x17 */ u8 nodeCount;
    /* 0x18 */ AnimNode *curNode;
    /* 0x1C */ f32 position; // From 0 to 1 between the current node and the next
    /* 0x20 */ AnimNode *nodes;
    /* 0x24 */ u8 opacityFrom;
    /* 0x25 */ u8 opacityTo;
    /* 0x26 */ u8 opacityTime;
    /* 0x27 */ u8 opacityCount;
    /* 0x28 */ u8 unk28;
    /* 0x29 */ u8 unk29;
    /* 0x2A */ s16 scaleTimer;
    /* 0x2C */ f32 scale;
    /* 0x30 */ f32 scaleSpeed;
} AnimSeqPath;

/* Size: 0x14 bytes */
typedef struct AnimScroll {
    /* 0x00 */ u8 texture;
    /* 0x01 */ u8 remainder; // Low bits of the last offsets, one in each nibble
    /* 0x02 */ s16 timer;
    /* 0x04 */ s32 speedU;
    /* 0x08 */ s32 accelU;
    /* 0x0C */ s32 speedV;
    /* 0x10 */ s32 accelV;
} AnimScroll;

/* Size: 0x10 bytes */
typedef struct AnimLight {
    /* 0x00 */ s32 light; // KSEG0 address. The top bit is clear for a flare.
    /* 0x04 */ u8 red;
    /* 0x05 */ u8 targetRed;
    /* 0x06 */ u8 green;
    /* 0x07 */ u8 targetGreen;
    /* 0x08 */ u8 blue;
    /* 0x09 */ u8 targetBlue;
    /* 0x0A */ u8 intensity;
    /* 0x0B */ u8 targetIntensity;
    /* 0x0C */ s16 timer;
    /* 0x0E */ s16 duration;
} AnimLight;

typedef struct AnimFlare {
    /* 0x00 */ u8 pad0[0x38];
    /* 0x38 */ u8 red;
    /* 0x39 */ u8 green;
    /* 0x3A */ u8 blue;
    /* 0x3B */ u8 intensity;
} AnimFlare;

/* Size: 0x24 bytes */
typedef struct BulletSpawn {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 damage;
    /* 0x0B */ u8 lifetime;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 pitch;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ s8 unk13;
    /* 0x14 */ f32 speed;
    /* 0x18 */ AnimObject *owner;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} BulletSpawn;

/* Size: 0x0C bytes */
typedef struct FlashSpawn {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 index;
    /* 0x0B */ u8 unkB;
} FlashSpawn;

/* Size: 0x0C bytes */
typedef struct AnimCaption {
    /* 0x00 */ s16 timer;
    /* 0x02 */ u16 textId;
    /* 0x04 */ u16 x;
    /* 0x06 */ u16 y;
    /* 0x08 */ u8 red;
    /* 0x09 */ u8 green;
    /* 0x0A */ u8 blue;
    /* 0x0B */ u8 alpha;
} AnimCaption;

extern s32 playing;
extern AnimSeqPath **animpath;
extern AnimObject *animcamera[ANIM_CAMERA_COUNT];
extern AnimScroll animscroll[ANIM_SCROLL_COUNT];
extern AnimLight animlight[ANIM_LIGHT_COUNT];
extern char **front_text;

void trackAddTextureScroll(s32 textureIndex, s32 uSpeed, s32 vSpeed);
void partUpdateTriggers(AnimObject *obj, s32 updateRate);
s32 trackGetBlock(f32 x, f32 y, f32 z);
s32 objAnimDframe(AnimObject *obj, f32 speed, f32 updateRate);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void lightObject(AnimObject *obj, ModelInstance_JFG *modInst, AnimObjectLighting *lighting, f32 *joints);
s32 objMakeGunMtx(AnimObject *obj, ModelInstance_JFG *modInst, ObjectModel_JFG *model, s32 weapon, Matrix mtx, f32 *x,
                  f32 *y, f32 *z);
void objAnimTextures(AnimObject *obj, ObjectModel_JFG *model, ModelInstance_JFG *modInst, s32 updateRate);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix mf);
void camPushMuzzleMtx(Gfx **dList, Mtx **mtx, Vec3f *point, Matrix rotation);
void mathRpyXyzMtx(Matrix dest, ObjectTransform *trans);
s32 mainGetGameFlag(s32 flag);
void hoovergemCreate(f32 x, f32 y, f32 z, s16 yaw, s16 pitch, f32 speed, f32 scale);
void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 colour, f32 scale);
void fxDrawWindow(Gfx **gfx, u8 style, s32 x, s32 y, s32 width, s32 height, u32 colour);

// This exported function is also called through the import table.
extern void rl_animseqSampleCurve(AnimNode *node, f32 position, f32 *value, f32 *slope, s32 channel);

const char D_overlay_47_000025D0_1F67D38[] = "x = %d, y = %d, width = %d, alpha = %d\n";

// Rotations of the muzzle flash. animseqMuzzleFlash selects one by object ID.
Vec3s gMuzzleRotationDefault = { { { -0x1500, 0x700, 0x3000 } } };
Vec3s gMuzzleRotation1 = { { { -0x1500, 0x700, 0x3000 } } };
Vec3s gMuzzleRotation2 = { { { -0x2A00, 0x3E00, -0x7800 } } };
Vec3s gMuzzleRotation3 = { { { -0x1500, 0x700, 0x3000 } } };
Vec3s gMuzzleRotation4 = { { { -0x1500, 0x700, 0x3000 } } };
Vec3s gMuzzleRotation5 = { { { -0x2A00, 0x3E00, -0x7800 } } };

AnimCaption gCaptions[ANIM_CAPTION_COUNT];

void animseqUpdateTextureScrollers(s32 updateRate) {
    s32 i;
    s32 step;
    s32 u;
    s32 v;
    AnimScroll *scroll;

    scroll = animscroll;
    i = ANIM_SCROLL_COUNT;
    while (i--) {
        if (scroll->texture != ANIM_SCROLL_FREE) {
            step = scroll->timer;
            if (scroll->timer != 0) {
                if (updateRate < scroll->timer) {
                    step = updateRate;
                }
                scroll->speedU += scroll->accelU * step;
                scroll->speedV += scroll->accelV * step;
                scroll->timer -= step;
            }
            u = ((scroll->speedU * updateRate) >> 8) + (scroll->remainder & 0xF);
            v = ((scroll->speedV * updateRate) >> 8) + (scroll->remainder >> 4);
            trackAddTextureScroll(scroll->texture, u >> 3, v >> 3);
            scroll->remainder = u & 7;
            scroll->remainder |= (v & 7) << 4;
        }
        scroll++;
    }
}

void animseqUpdateLightChangers(s32 updateRate) {
    s32 i;
    s32 red;
    s32 green;
    s32 blue;
    s32 intensity;
    s32 fraction;
    s32 light;
    AnimLight *change;
    AnimFlare *flare;

    change = animlight;
    i = ANIM_LIGHT_COUNT;
    while (i--) {
        light = change->light;
        if (light != 0) {
            red = change->targetRed;
            green = change->targetGreen;
            blue = change->targetBlue;
            intensity = change->targetIntensity;
            if (updateRate >= change->timer) {
                change->light = 0;
            } else {
                change->timer -= updateRate;
                fraction = (change->timer << 16) / change->duration;
                red += ((change->red - change->targetRed) * fraction) >> 16;
                green += ((change->green - change->targetGreen) * fraction) >> 16;
                blue += ((change->blue - change->targetBlue) * fraction) >> 16;
                intensity += ((change->intensity - change->targetIntensity) * fraction) >> 16;
            }
            if (light < 0) {
                changeLightColour((UnkLight *) light, red, green, blue);
                changeLightIntensity((UnkLight *) light, intensity);
            } else {
                flare = (AnimFlare *) (light | 0x80000000);
                flare->red = red;
                flare->green = green;
                flare->blue = blue;
                flare->intensity = intensity;
            }
        }
        change++;
    }
}

/* Evaluates one channel of the curve between a node and the next. Either result can be NULL. */
void animseqSampleCurve(AnimNode *node, f32 position, f32 *value, f32 *slope, s32 channel) {
    s32 i;
    s32 j;
    s32 isAngle;
    f32 difference;
    f32 d;
    f32 c;
    f32 b;
    f32 a;
    f32 points[4];
    AnimNode *prev;
    AnimNode *next;
    AnimNode *last;

    prev = node->prev;
    next = node->next;
    last = next->next;
    isAngle = FALSE;
    switch (channel) {
        case ANIM_CHANNEL_X:
            points[0] = prev->x;
            points[1] = node->x;
            points[2] = next->x;
            points[3] = last->x;
            break;
        case ANIM_CHANNEL_Y:
            points[0] = prev->y;
            points[1] = node->y;
            points[2] = next->y;
            points[3] = last->y;
            break;
        case ANIM_CHANNEL_Z:
            points[0] = prev->z;
            points[1] = node->z;
            points[2] = next->z;
            points[3] = last->z;
            break;
        case ANIM_CHANNEL_YAW:
            isAngle = TRUE;
            points[0] = prev->rotation[0];
            points[1] = node->rotation[0];
            points[2] = next->rotation[0];
            points[3] = last->rotation[0];
            break;
        case ANIM_CHANNEL_PITCH:
            isAngle = TRUE;
            points[0] = prev->rotation[1];
            points[1] = node->rotation[1];
            points[2] = next->rotation[1];
            points[3] = last->rotation[1];
            break;
        case ANIM_CHANNEL_ROLL:
            isAngle = TRUE;
            points[0] = prev->rotation[2];
            points[1] = node->rotation[2];
            points[2] = next->rotation[2];
            points[3] = last->rotation[2];
            break;
        default:
            points[0] = prev->scale;
            points[1] = node->scale;
            points[2] = next->scale;
            points[3] = last->scale;
            break;
    }
    if (isAngle) {
        // Take the short way around between each pair of angles.
        for (i = 0; i < 3; i++) {
            difference = points[i + 1] - points[i];
            if (difference > 32768.0f) {
                for (j = i + 1; j < 4; j++) {
                    points[j] -= 65536.0f;
                }
            } else if (difference < -32768.0f) {
                for (j = i + 1; j < 4; j++) {
                    points[j] += 65536.0f;
                }
            }
        }
    }
    if (node->linear) {
        if (value != NULL) {
            *value = points[1] + (points[2] - points[1]) * position;
        }
        if (slope != NULL) {
            *slope = points[2] - points[1];
        }
    } else {
        d = points[1];
        c = -0.56f * points[0] + 0.56f * points[2];
        b = 1.12f * points[0] + -2.44f * points[1] + 1.88f * points[2] + -0.56f * points[3];
        a = -0.56f * points[0] + 1.44f * points[1] + -1.44f * points[2] + 0.56f * points[3];
        if (value != NULL) {
            *value = ((a * position + b) * position + c) * position + d;
        }
        if (slope != NULL) {
            *slope = (a * 3.0f * position + b * 2.0f) * position + c;
        }
    }
}

s16 animseqInterpolateAngle(f32 amount, s16 from, s16 to) {
    s32 difference;
    s32 reverse;

    difference = (to - from) & 0xFFFF;
    reverse = (from - to) & 0xFFFF;
    if (reverse < difference) {
        difference = -reverse;
    }
    return from + (s32) (difference * amount);
}

void animseqUpdatePathAnimAndOpacity(AnimSeqPath *path, AnimObject *obj, s32 updateRate);
void animseqPreparePathObject(AnimSeqPath *path, AnimObject *obj, s32 updateRate);

void animseqUpdatePath(AnimSeqPath *path, f32 delta, s32 updateRate, s32 ticks) {
    AnimNode *node;
    s16 yaw;
    s16 pitch;
    s16 roll;
    f32 speed;
    f32 nextSpeed;
    f32 average;
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 remaining;
    f32 travelled;
    f32 position;
    f32 newPosition;
    f32 step;
    f32 stepChange;
    f32 distance;
    f32 time;
    f32 frames;
    s32 tries;
    AnimObject *obj;
    AnimSeqPath *targetPath;
    AnimObject *target;
    AnimObjectPhit *phit;

    if (path == NULL) {
        return;
    }
    if (path->obj == NULL) {
        return;
    }
    if (delta < 0.0f) {
        return;
    }
    obj = path->obj;
    frames = delta * ANIM_FPS_F;
    phit = obj->phit;
    if (phit != NULL && phit->prevValid == 0) {
        phit->prevPosition.x = obj->trans.x_position;
        phit->prevPosition.y = obj->trans.y_position;
        phit->prevPosition.z = obj->trans.z_position;
        phit->prevYaw = obj->trans.rotation.s[0];
        phit->prevPitch = obj->trans.rotation.s[1];
        phit->prevRoll = obj->trans.rotation.s[2];
        phit->prevValid = TRUE;
    }
    animseqUpdatePathAnimAndOpacity(path, obj, ticks);
    if ((path->flags & ANIM_PATH_HELD) || playing < 0) {
        animseqPreparePathObject(path, obj, ticks);
        partUpdateTriggers(obj, updateRate);
        return;
    }
    node = path->curNode;
    position = path->position;
    if (delta == 0.0f) {
        rl_animseqSampleCurve(node, position, &obj->trans.x_position, NULL, ANIM_CHANNEL_X);
        rl_animseqSampleCurve(node, position, &obj->trans.y_position, NULL, ANIM_CHANNEL_Y);
        rl_animseqSampleCurve(node, position, &obj->trans.z_position, NULL, ANIM_CHANNEL_Z);
        obj->block = trackGetBlock(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position);
    } else if (node->speed != 0.0f || node->next->speed != 0.0f) {
        speed = node->speed + position * (node->next->speed - node->speed);
        step = 0.01f;
        stepChange = 0.005f;
        remaining = delta;
        tries = 0;
        obj->velocity.x = obj->trans.x_position;
        obj->velocity.y = obj->trans.y_position;
        obj->velocity.z = obj->trans.z_position;
        travelled = 0.0f;
        // Search for the position reached after the elapsed time.
        while (tries < 9 && (position != 1.0f || node->next != node->next->next)) {
            if (position == 1.0f) {
                node = node->next;
                step = 0.01f;
                stepChange = 0.005f;
                position = 0.0f;
                tries = 0;
            }
            newPosition = position + step;
            if (newPosition > 1.0f) {
                newPosition = 1.0f;
                nextSpeed = node->next->speed;
                x = node->next->x;
                y = node->next->y;
                z = node->next->z;
            } else {
                nextSpeed = node->speed + newPosition * (node->next->speed - node->speed);
                rl_animseqSampleCurve(node, newPosition, &x, NULL, ANIM_CHANNEL_X);
                rl_animseqSampleCurve(node, newPosition, &y, NULL, ANIM_CHANNEL_Y);
                rl_animseqSampleCurve(node, newPosition, &z, NULL, ANIM_CHANNEL_Z);
            }
            dx = x - obj->trans.x_position;
            dy = y - obj->trans.y_position;
            dz = z - obj->trans.z_position;
            distance = sqrtf(dx * dx + dy * dy + dz * dz);
            average = (speed + nextSpeed) * 0.5f;
            if (average > 0.0f) {
                time = distance / average;
                remaining -= time;
                if ((remaining > -0.00001f && remaining < 0.00001f) || tries == 8) {
                    tries = 9;
                    obj->trans.x_position = x;
                    obj->trans.y_position = y;
                    obj->trans.z_position = z;
                    obj->block = trackGetBlock(x, y, z);
                    travelled += distance;
                    position = newPosition;
                } else if (tries == 0 && remaining > 0.0f) {
                    obj->trans.x_position = x;
                    obj->trans.y_position = y;
                    obj->trans.z_position = z;
                    obj->block = trackGetBlock(x, y, z);
                    travelled += distance;
                    position = newPosition;
                    speed = nextSpeed;
                } else {
                    if (remaining > 0.0f) {
                        step += stepChange;
                    } else {
                        step -= stepChange;
                    }
                    remaining += time;
                    stepChange *= 0.5f;
                    tries++;
                }
            } else {
                tries = 9;
            }
        }
        obj->velocity.x = (obj->trans.x_position - obj->velocity.x) / frames;
        obj->velocity.y = (obj->trans.y_position - obj->velocity.y) / frames;
        obj->velocity.z = (obj->trans.z_position - obj->velocity.z) / frames;
    }
    path->position = position;
    path->curNode = node;
    if (path->scaleTimer != 0) {
        if (updateRate < path->scaleTimer) {
            path->scale += path->scaleSpeed * frames;
            path->scaleTimer -= updateRate;
        } else {
            path->scale += path->scaleSpeed * path->scaleTimer;
            path->scaleTimer = 0;
        }
    }
    rl_animseqSampleCurve(node, position, &dx, NULL, ANIM_CHANNEL_SCALE);
    obj->trans.scale = obj->header->scale * path->scale * dx;
    if (obj->shadow != NULL) {
        obj->shadow->scale = obj->header->shadowScale * dx;
    }
    yaw = obj->trans.rotation.s[0];
    pitch = obj->trans.rotation.s[1];
    roll = obj->trans.rotation.s[2];
    switch (path->rotationMode) {
        case ANIM_ROTATE_SPIN:
            dx = (node->next->spin[0] - node->spin[0]) * position + node->spin[0];
            dy = (node->next->spin[1] - node->spin[1]) * position + node->spin[1];
            dz = (node->next->spin[2] - node->spin[2]) * position + node->spin[2];
            yaw += (s16) (dx * frames);
            pitch += (s16) (dy * frames);
            roll += (s16) (dz * frames);
            break;
        case ANIM_ROTATE_TANGENT:
            rl_animseqSampleCurve(node, position, NULL, &dx, ANIM_CHANNEL_X);
            rl_animseqSampleCurve(node, position, NULL, &dy, ANIM_CHANNEL_Y);
            rl_animseqSampleCurve(node, position, NULL, &dz, ANIM_CHANNEL_Z);
            yaw = Arctanf(dx, dz) - 0x8000;
            pitch = Arctanf(dy, sqrtf(dx * dx + dy * dy + dz * dz));
            rl_animseqSampleCurve(node, position, &dz, NULL, ANIM_CHANNEL_ROLL);
            roll = dz;
            break;
        case ANIM_ROTATE_TARGET:
            targetPath = animpath[path->targetId];
            if (targetPath != NULL) {
                target = targetPath->obj;
                if (target != NULL) {
                    dx = target->trans.x_position - obj->trans.x_position;
                    dy = target->trans.y_position - obj->trans.y_position;
                    dz = target->trans.z_position - obj->trans.z_position;
                    yaw = Arctanf(dx, dz) - 0x8000;
                    pitch = Arctanf(dy, sqrtf(dx * dx + dy * dy + dz * dz));
                    roll = 0;
                }
            }
            break;
        default:
            rl_animseqSampleCurve(node, position, &dx, NULL, ANIM_CHANNEL_YAW);
            rl_animseqSampleCurve(node, position, &dy, NULL, ANIM_CHANNEL_PITCH);
            rl_animseqSampleCurve(node, position, &dz, NULL, ANIM_CHANNEL_ROLL);
            yaw = dx;
            pitch = dy;
            roll = dz;
            break;
    }
    if (path->turnRate != 1.0f) {
        position = 1.0f - Powerf(1.0f - path->turnRate, updateRate);
        obj->trans.rotation.s[0] = animseqInterpolateAngle(position, obj->trans.rotation.s[0], yaw);
        obj->trans.rotation.s[1] = animseqInterpolateAngle(position, obj->trans.rotation.s[1], pitch);
        obj->trans.rotation.s[2] = animseqInterpolateAngle(position, obj->trans.rotation.s[2], roll);
    } else {
        obj->trans.rotation.s[0] = yaw;
        obj->trans.rotation.s[1] = pitch;
        obj->trans.rotation.s[2] = roll;
    }
    animseqPreparePathObject(path, obj, updateRate);
    partUpdateTriggers(obj, updateRate);
}

/* Advances the animation and the opacity of an object on a path. */
void animseqUpdatePathAnimAndOpacity(AnimSeqPath *path, AnimObject *obj, s32 updateRate) {
    if (obj->header->modelType == 0) {
        if (path->animReversed) {
            objAnimDframe(obj, -path->animSpeed, ANIM_FRAME_STEP(updateRate));
        } else {
            objAnimDframe(obj, path->animSpeed, ANIM_FRAME_STEP(updateRate));
        }
    }
    if (path->opacityCount < path->opacityTime) {
        path->opacityCount += updateRate;
        if (path->opacityCount >= path->opacityTime) {
            path->opacityCount = path->opacityTime;
        }
        obj->opacity = path->opacityFrom +
                       (path->opacityTo - path->opacityFrom) * path->opacityCount / path->opacityTime;
        if (obj->opacity < 255) {
            obj->trans.flags |= 4;
        } else if (!(obj->header->flags & 4)) {
            obj->trans.flags &= ~4;
        }
    }
    if (path->flags & ANIM_PATH_CAMERA) {
        animcamera[0] = obj;
    }
}

/* Prepares the model or sprite of an object on a path for drawing. */
void animseqPreparePathObject(AnimSeqPath *path, AnimObject *obj, s32 updateRate) {
    s32 speed;
    s32 flags;
    TextureSprite *sprite;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelInstance_JFG *gunInst;
    AnimPlayer *player;
    AnimObject *gun;

    if (obj->header->modelType == 1) {
        sprite = obj->sprites[obj->modelIndex];
        if (sprite != NULL) {
            speed = path->animSpeed * ANIM_FPS_F;
            flags = 9;
            if (path->animReversed) {
                flags = 11;
            }
            texAnimateSprite(sprite, &flags, speed, &obj->animFrame, updateRate);
        }
    } else if (obj->header->modelType == 0) {
        modInst = obj->models[obj->modelIndex];
        if (modInst->unkA) {
            model = modInst->objModel;
            if (model->unk4E) {
                modGenAnimMatrices(modInst, model, (Object *) obj, 1.0f, 0.0f);
                lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
            } else {
                if (model->unk11) {
                    modInst->unkB = 1 - modInst->unkB;
                }
                lightObject(obj, modInst, obj->lighting, modInst->unk10[modInst->unkB]);
            }
            if (obj->behaviorId == ANIM_PLAYER_BEHAVIOR && obj->children != NULL) {
                player = obj->player;
                objMakeGunMtx(obj, modInst, model, obj->weapon, player->gunMtx, &player->muzzle.x, &player->muzzle.y,
                              &player->muzzle.z);
                gun = obj->children->objects[0];
                if (gun != NULL) {
                    gunInst = gun->models[obj->weapon];
                    if (gunInst != NULL) {
                        gunInst->unkA = updateRate;
                    }
                }
            }
            if (model->unk11 > 0) {
                objAnimTextures(obj, model, modInst, modInst->unkA);
            }
            modInst->unkA = 0;
        }
    }
}

void animseqAddChangeLight(void *light, s32 red, s32 green, s32 blue, s32 intensity, f32 time, s32 isLight) {
    s32 i;
    AnimLight *change;

    if (light != NULL) {
        change = animlight;
        i = ANIM_LIGHT_COUNT;
        while (i--) {
            if (change->light == 0) {
                if (isLight) {
                    LightSource *source = light;

                    change->light = (s32) light;
                    change->red = source->red;
                    change->green = source->green;
                    change->blue = source->blue;
                    change->intensity = source->intensity;
                } else {
                    change->light = (s32) light & PHYSICAL_MASK;
                    change->red = ((AnimFlare *) light)->red;
                    change->green = ((AnimFlare *) light)->green;
                    change->blue = ((AnimFlare *) light)->blue;
                    change->intensity = ((AnimFlare *) light)->intensity;
                }
                change->targetRed = red;
                change->targetGreen = green;
                change->targetBlue = blue;
                change->targetIntensity = intensity;
                change->timer = time * (ANIM_FPS_F * 0.01f);
                change->duration = change->timer;
                return;
            }
            change++;
        }
    }
}

void animseqFireBullet(AnimObject *obj, s32 index, s32 damage, s32 speed, s32 yaw, s32 pitch, s32 lifetime) {
    BulletSpawn bullet;
    FlashSpawn flash;
    ModelInstance_JFG *modInst;
    AnimPlayer *player;
    AnimObject *shot;
    AnimObject *muzzleFlash;
    UNUSED s32 unused;

    modInst = obj->models[obj->modelIndex];
    if (modInst != NULL) {
        bullet.common.objectID = 80;
        bullet.common.size = sizeof(BulletSpawn);
        bullet.common.flags = 0;
        if (obj->behaviorId == ANIM_PLAYER_BEHAVIOR) {
            player = obj->player;
            bullet.common.x = player->muzzle.x;
            bullet.common.y = player->muzzle.y;
            bullet.common.z = player->muzzle.z;
        } else if (index < modInst->objModel->unk2D) {
            bullet.common.x = modInst->unk68[index].x;
            bullet.common.y = modInst->unk68[index].y;
            bullet.common.z = modInst->unk68[index].z;
        } else {
            bullet.common.x = obj->trans.x_position;
            bullet.common.y = obj->trans.y_position;
            bullet.common.z = obj->trans.z_position;
        }
        bullet.damage = damage;
        bullet.lifetime = lifetime;
        bullet.yaw = yaw;
        bullet.pitch = pitch;
        bullet.unk10 = 0;
        bullet.unk11 = 0;
        bullet.speed = speed;
        bullet.owner = obj;
        bullet.unk1C = 0;
        bullet.unk20 = 0;
        bullet.unk12 = 0;
        bullet.unk13 = -1;
        shot = (AnimObject *) objSetupObject(&bullet.common, 1);
        if (shot != NULL) {
            shot->unk3C = 0;
        }
        flash.common.objectID = 172;
        flash.common.size = sizeof(FlashSpawn);
        flash.common.x = bullet.common.x;
        flash.common.y = bullet.common.y;
        flash.common.z = bullet.common.z;
        flash.index = index;
        if (obj->behaviorId != ANIM_PLAYER_BEHAVIOR || damage == 1) {
            flash.unkB = 0;
        } else {
            flash.unkB = 2;
        }
        muzzleFlash = (AnimObject *) objSetupObject(&flash.common, 1);
        if (muzzleFlash != NULL) {
            muzzleFlash->unk3C = 0;
            muzzleFlash->owner = obj;
            muzzleFlash->weapon = 1;
        }
    }
}

void animseqMuzzleFlash(Gfx **dList, Mtx **mtx, AnimObject *obj) {
    ObjectTransform trans;
    Matrix rotationMtx;
    Vec3s *rotation;
    AnimPlayer *player;

    player = obj->player;
    switch (obj->objectId) {
        case 675:
            rotation = &gMuzzleRotation5;
            break;
        case 674:
            rotation = &gMuzzleRotation4;
            break;
        case 673:
            rotation = &gMuzzleRotation3;
            break;
        case 196:
        case 282:
        case 438:
        case 502:
        case 698:
            rotation = &gMuzzleRotation2;
            break;
        case 198:
        case 281:
        case 437:
        case 500:
        case 516:
        case 697:
            rotation = &gMuzzleRotation1;
            break;
        default:
            rotation = &gMuzzleRotationDefault;
            break;
    }
    camPushFloatModelMtx(dList, mtx, player->gunMtx);
    trans.rotation.s[0] = rotation->s[0];
    trans.rotation.s[1] = rotation->s[1];
    trans.rotation.s[2] = rotation->s[2];
    trans.scale = 1.0f;
    trans.x_position = 0.0f;
    trans.y_position = 0.0f;
    trans.z_position = 0.0f;
    mathRpyXyzMtx(rotationMtx, &trans);
    camPushMuzzleMtx(dList, mtx, &player->muzzle, rotationMtx);
}

void animseqReleaseBits(s32 pathId, s32 count, s32 type, s32 yaw, s32 pitch, s32 yawRange, s32 pitchRange, s32 speed,
                        s32 speedRange) {
    s32 brightness;
    Vec3s rotation;
    f32 scale;
    Vec3f direction;
    AnimSeqPath *path;
    AnimObject *obj;

    path = animpath[pathId];
    scale = 1.0f;
    if (path != NULL) {
        obj = path->obj;
        if (obj != NULL) {
            if (type == HOOVERGEM_BITS) {
                if (mainGetGameFlag(89)) {
                    scale = 5.0f;
                } else {
                    scale = 40.0f;
                }
                while (count--) {
                    hoovergemCreate(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position,
                                    mathRnd(-yawRange, yawRange) + yaw, mathRnd(-pitchRange, pitchRange) + pitch,
                                    (mathRnd(-speedRange, speedRange) + speed) * -0.01f, scale);
                }
            } else {
                switch (type) {
                    case 0:
                        type = 0;
                        break;
                    case 1:
                        type = 1;
                        break;
                    case 2:
                        type = 1;
                        scale = 0.5f;
                        break;
                    case 3:
                        type = 5;
                        scale = 0.75f;
                        break;
                    case 4:
                        type = 4;
                        break;
                    default:
                        type = 2;
                        break;
                }
                if (obj->lighting != NULL) {
                    brightness = obj->lighting->brightness * 255.0f;
                } else {
                    brightness = 255;
                }
                while (count--) {
                    rotation.s[0] = mathRnd(-yawRange, yawRange) + yaw;
                    rotation.s[1] = mathRnd(-pitchRange, pitchRange) + pitch;
                    direction.z = (mathRnd(-speedRange, speedRange) + speed) * -0.01f;
                    mathOneFloatPY(&rotation, &direction);
                    bloodSpurtAdd(obj->trans.x_position, obj->trans.y_position, obj->trans.z_position, direction.x,
                                  direction.y, direction.z, brightness, type, scale);
                }
            }
        }
    }
}

void animseqInitCaptions(void) {
    s32 i;
    AnimCaption *caption;

    for (i = 0, caption = gCaptions; i < ANIM_CAPTION_COUNT; i++, caption++) {
        caption->alpha = 0;
        caption->timer = 0;
    }
}

void animseqStartCaption(s32 textId, s32 time, s32 x, s32 y, s32 red, s32 green, s32 blue) {
    s32 i;
    AnimCaption *caption;

    for (i = 0, caption = gCaptions; i < ANIM_CAPTION_COUNT; i++, caption++) {
        if (caption->alpha == 0 && caption->timer <= 0) {
            caption->textId = textId;
            caption->timer = time;
            caption->x = x;
            caption->y = y;
            caption->red = red;
            caption->green = green;
            caption->blue = blue;
            caption->alpha = 0;
            return;
        }
    }
}

void animseqUpdateCaptions(s32 updateRate) {
    s32 i;
    s32 alpha;
    AnimCaption *caption;

    caption = gCaptions;
    for (i = 0; i < ANIM_CAPTION_COUNT; i++, caption++) {
        if (caption->timer > 0 || caption->alpha > 0) {
            if (caption->timer > 0) {
                caption->timer -= updateRate;
                alpha = caption->alpha + updateRate * 8;
                if (alpha > 255) {
                    caption->alpha = 255;
                } else {
                    caption->alpha = alpha;
                }
            } else if (caption->alpha > 0) {
                alpha = caption->alpha - updateRate * 8;
                if (alpha < 0) {
                    caption->alpha = 0;
                } else {
                    caption->alpha = alpha;
                }
            }
        }
    }
}

void animseqPrintCaptions(Gfx **dList) {
    s32 i;
    s32 x;
    s32 y;
    s32 width;
    AnimCaption *caption;

    caption = gCaptions;
    fontUseFont(FONT_LARGE);
    fontBackground(0, 0, 0, 0);
    for (i = 0; i < ANIM_CAPTION_COUNT; i++, caption++) {
        if (caption->alpha > 0) {
            width = fontStringWidth(front_text[caption->textId], FONT_LARGE, TRUE) + 40;
            x = caption->x - (width >> 1);
            y = caption->y - 12;
            fontColour(0, 0, 0, 255, caption->alpha);
            fxDrawWindow(dList, 0, x, y, width, CAPTION_HEIGHT, caption->alpha >> 1);
            fontPrintXY(dList, caption->x + 1, caption->y + 1, front_text[caption->textId], CAPTION_ALIGNMENT);
            fontColour(caption->red, caption->green, caption->blue, 255, caption->alpha);
            fontPrintXY(dList, caption->x, caption->y, front_text[caption->textId], CAPTION_ALIGNMENT);
        }
    }
}
