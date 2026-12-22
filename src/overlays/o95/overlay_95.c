// RunLink resolves these imports on load. Keep the original header prototypes.
#define bzero rl_bzero
#define amSndStop rl_amSndStop
#define amSndPlay rl_amSndPlay
#define mathRnd rl_mathRnd
#define mathOneFloatPY rl_mathOneFloatPY
#define trackNearestIntersection rl_trackNearestIntersection
#define texAnimateSprite rl_texAnimateSprite
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define addObjectLight rl_addObjectLight
#define killLight rl_killLight
#define multiPlayerGame rl_multiPlayerGame
#define objSetupObject rl_objSetupObject
#define sqrtf rl_sqrtf
#define objGetObjList rl_objGetObjList
#define squadsPlayerShootsSquaddie rl_squadsPlayerShootsSquaddie
#define SetSquaddieOnFire rl_SetSquaddieOnFire
#define texDPInit rl_texDPInit
#define camDoSprite rl_camDoSprite
#define mmFree rl_mmFree

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "lights.h"
#include "math/math.h"
#include "memory.h"
#include "menu.h"
#include "objects.h"
#include "runLink.h"
#include "textures.h"
#include "track.h"

#define FLAME_COUNT 30
#define FLAME_INTERVAL 2 // Updates between two flames
#define FLAME_LIFE 60
#define FLAME_FADE_DELAY 45
#define FLAME_FADE_SPEED 17
#define FLAME_GROWTH 1.04f
#define FLAME_SPACING 10.0f
#define FLAME_HIT_SIZE 4.0f
#define FLAME_ANIM_FLAGS 9
#define FLAME_ANIM_SPEED 20

#define MAX_FLAMETHROWERS 4

#define BEHAVIOR_PLAYER 1
#define BEHAVIOR_SQUADDIE 24
#define BEHAVIOR_78 78
#define BEHAVIOR_91 91
#define BEHAVIOR_166 166
#define BEHAVIOR_167 167

#define OBJECT_FLAME_SMOKE 322
#define SOUND_FLAMETHROWER 1
#ifdef VERSION_pal
#define FLAME_DAMAGE 5
#else
#define FLAME_DAMAGE 6
#endif

/* Size: 0x34 bytes */
typedef struct Flame {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f velocity;
    /* 0x18 */ f32 scale;
    /* 0x1C */ f32 frame;
    /* 0x20 */ Vec3f ownerVelocity;
    /* 0x2C */ s16 life;
    /* 0x2E */ s16 fadeDelay;
    /* 0x30 */ u8 fadeSpeed;
    /* 0x31 */ u8 opacity;
} Flame;

/* Size: 0x624 bytes */
typedef struct Flamethrower {
    /* 0x000 */ Object *owner;
    /* 0x004 */ UnkLight *light;
    /* 0x008 */ Flame flames[FLAME_COUNT];
    /* 0x620 */ u32 next : 6; // Flame used for the next shot
    /*       */ u32 count : 6;
    /*       */ u32 timer : 6;
    /*       */ u32 released : 1;
    /*       */ u32 pad620_0 : 13;
} Flamethrower;

typedef struct FlamethrowerPlayer {
    /* 0x000 */ u8 pad0[0xC0];
    /* 0x0C0 */ SoundHandle sound;
    /* 0x0C4 */ u8 padC4[0x53A - 0xC4];
    /* 0x53A */ u16 soundId;
    /* 0x53C */ u8 pad53C[0x564 - 0x53C];
    /* 0x564 */ Flamethrower *flamethrower;
    /* 0x568 */ u8 pad568[0x56F - 0x568];
    /* 0x56F */ s8 damage;
    /* 0x570 */ Object *attacker;
} FlamethrowerPlayer;

// Data of behaviors 166 and 167.
typedef struct FlameTarget {
    /* 0x00 */ u8 pad0[0x9A];
    /* 0x9A */ s16 hit;
} FlameTarget;

typedef struct FlameOwnerHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ TextureSprite **sprites;
} FlameOwnerHeader;

typedef struct FlameHit {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ Vec4f plane;
    /* 0x20 */ f32 distance;
    /* 0x24 */ s32 batchFlags;
    /* 0x28 */ s32 surfaceType;
} FlameHit;

typedef struct FlameSmokeEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 padA[0x4];
    /* 0x0E */ u8 unkE;
    /* 0x10 */ f32 unk10;
} FlameSmokeEntry;

typedef struct FlameLight {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ Vec3f pos;
    /* 0x24 */ u8 pad24[0x43 - 0x24];
    /* 0x43 */ u8 intensity;
    /* 0x44 */ f32 intensityF;
} FlameLight;

#define FLAME_SPRITES(obj) (((FlameOwnerHeader *) (obj)->segment.header)->sprites)

ObjectHeader48 gFlameLight = { 1, 3, 0x71, -1, 0, 0, 0, 0, 256, 100, 255, 255, 100, 150, 32, 0, 0 };
s32 __MODULE00095 = 95;

const char D_overlay_95_00001850_1FB6870[] = "Hit\n";

Flamethrower *gFlamethrowers[MAX_FLAMETHROWERS];
s32 gFlamethrowerCount;

extern s32 rl___MODULE00095; // The same word, reached through the import table.

void bzero(void *data, int size);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void squadsPlayerShootsSquaddie(Object *obj, Object *player);
void SetSquaddieOnFire(Object *obj);

void flamethrowerInit(Object *obj, Flamethrower *flamethrower) {
    bzero(flamethrower, sizeof(Flamethrower));
    flamethrower->owner = obj;
    gFlamethrowers[gFlamethrowerCount] = flamethrower;
    gFlamethrowerCount++;
}

void flamethrowerFire(Flamethrower *flamethrower, f32 x, f32 y, f32 z, s16 yaw, s16 pitch, s32 updateRate) {
    FlameHit hit;
    Object *owner;
    FlamethrowerPlayer *player;
    Flame *flame;
    s32 steps;
    Vec3s rotation;
    s32 i;
    s32 animFlags;
    Vec4f start;
    TextureSprite *sprite;

    owner = flamethrower->owner;
    animFlags = FLAME_ANIM_FLAGS;
    start.w = 0.0f;
    start.x = x;
    start.y = y;
    start.z = z;
    if (owner->behaviorId == BEHAVIOR_PLAYER) {
        player = (FlamethrowerPlayer *) owner->racer;
        if (player->soundId != SOUND_FLAMETHROWER) {
            if (player->sound != NULL) {
                amSndStop(player->sound);
            }
            amSndPlay(SOUND_FLAMETHROWER, &player->sound);
            player->soundId = SOUND_FLAMETHROWER;
        }
        sprite = FLAME_SPRITES(owner)[3];
    } else {
        sprite = FLAME_SPRITES(owner)[0];
    }
    flamethrower->timer += updateRate;
    while (flamethrower->timer >= FLAME_INTERVAL) {
        flame = &flamethrower->flames[flamethrower->next];
        if (flame->life <= 0) {
            flame->life = FLAME_LIFE;
            flame->scale = (mathRnd(0, 3000) * 0.0001f) + 1.0f;
            flame->fadeDelay = FLAME_FADE_DELAY;
            flame->opacity = 255;
            flame->fadeSpeed = FLAME_FADE_SPEED;
            flame->pos.x = x;
            flame->pos.y = y;
            flame->pos.z = z;
            flame->frame = mathRnd(0, sprite->numberOfFrames);
            flame->ownerVelocity.x = owner->segment.unk1C;
            flame->ownerVelocity.y = owner->segment.unk20;
            flame->ownerVelocity.z = owner->segment.unk24;
            rotation.y_rotation = yaw;
            rotation.x_rotation = pitch;
            rotation.z_rotation = 0;
            flame->velocity.x = 0.0f;
            flame->velocity.y = 0.0f;
            flame->velocity.z = -2.0f;
            mathOneFloatPY(&rotation, &flame->velocity);
            steps = flamethrower->timer - FLAME_INTERVAL;
            if (steps != 0) {
                flame->life -= steps;
                flame->fadeDelay -= steps;
                for (i = 0; i < steps; i++) {
                    flame->scale *= FLAME_GROWTH;
                }
                flame->pos.x += (flame->velocity.x + flame->ownerVelocity.x) * steps;
                flame->pos.y += (flame->velocity.y + flame->ownerVelocity.y) * steps;
                flame->pos.z += (flame->velocity.z + flame->ownerVelocity.z) * steps;
                if (trackNearestIntersection(0, (Vec3f *) &start, &flame->pos, &hit, 0, 0)) {
                    flame->pos.x = hit.pos.x;
                    flame->pos.y = hit.pos.y;
                    flame->pos.z = hit.pos.z;
                }
                texAnimateSprite(sprite, &animFlags, FLAME_ANIM_SPEED, &flame->frame, updateRate);
            }
            if (flamethrower->next == FLAME_COUNT - 1) {
                flamethrower->next = 0;
            } else {
                flamethrower->next++;
            }
            flamethrower->count++;
        }
        flamethrower->timer -= FLAME_INTERVAL;
    }
}

void flamethrowerUpdate(Flamethrower *flamethrower, f32 x, f32 y, f32 z, s32 updateRate) {
    FlameHit hit;
    s32 i;
    s32 j;
    Object *owner;
    Flame *flame;
    f32 rate;
    s32 fade;
    Object *obj;
    TextureSprite *sprite;
    Vec3f start;
    s32 animFlags;
    FlameSmokeEntry entry;

    owner = flamethrower->owner;
    animFlags = FLAME_ANIM_FLAGS;
    if (flamethrower->count != 0) {
        runlinkSetDestructTimer(rl___MODULE00095, 2, 2);
    }
    if (flamethrower->count != 0) {
        if (flamethrower->light == NULL) {
            flamethrower->light = (UnkLight *) addObjectLight(NULL, &gFlameLight);
        }
        if (flamethrower->light != NULL) {
            i = flamethrower->count << 4;
            if (i > 255) {
                i = 255;
            }
            ((FlameLight *) flamethrower->light)->intensity = i;
            ((FlameLight *) flamethrower->light)->intensityF = i;
            ((FlameLight *) flamethrower->light)->pos.x = x;
            ((FlameLight *) flamethrower->light)->pos.y = y;
            ((FlameLight *) flamethrower->light)->pos.z = z;
        }
    } else if (flamethrower->light != NULL) {
        killLight(flamethrower->light);
        flamethrower->light = NULL;
    }
    if (flamethrower->count != 0) {
        if (flamethrower->released) {
            for (i = 0, flame = flamethrower->flames; i < FLAME_COUNT; i++, flame++) {
                if (flame->life > 0) {
                    flame->fadeDelay = 0;
                    flame->fadeSpeed = flame->opacity / flame->life;
                }
            }
        }
        if (owner->behaviorId == BEHAVIOR_PLAYER) {
            sprite = FLAME_SPRITES(owner)[3];
        } else {
            sprite = FLAME_SPRITES(owner)[0];
        }
        for (flame = flamethrower->flames, i = 0; i < FLAME_COUNT; i++, flame++) {
            if (flame->life > 0) {
                flame->life -= updateRate;
                if (flame->life <= 0) {
                    flamethrower->count--;
                } else {
                    if (flame->fadeDelay <= 0) {
                        fade = flame->fadeSpeed * updateRate;
                        if (fade < flame->opacity) {
                            flame->opacity -= fade;
                        } else {
                            flame->opacity = 0;
                        }
                    } else {
                        flame->fadeDelay -= updateRate;
                    }
                    rate = updateRate;
                    for (j = 0; j < updateRate; j++) {
                        flame->scale *= FLAME_GROWTH;
                    }
                    start.x = flame->pos.x;
                    start.y = flame->pos.y;
                    start.z = flame->pos.z;
                    flame->pos.x += (flame->velocity.x + flame->ownerVelocity.x) * rate;
                    flame->pos.y += (flame->velocity.y + flame->ownerVelocity.y) * rate;
                    flame->pos.z += (flame->velocity.z + flame->ownerVelocity.z) * rate;
                    if (trackNearestIntersection(0, &start, &flame->pos, &hit, 0, 0)) {
                        flame->pos.x = hit.pos.x;
                        flame->pos.y = hit.pos.y;
                        flame->pos.z = hit.pos.z;
                        obj = hit.obj;
                        if (obj != NULL) {
                            if (obj->behaviorId == BEHAVIOR_91) {
                                obj->unk88 += updateRate << 4;
                            } else if (obj->behaviorId == BEHAVIOR_78 && hit.obj->unk5C != NULL) {
                                obj->unk5C->unk12A = 1;
                                obj->unk5C->unk130 += updateRate << 4;
                            }
                        }
                    }
                    texAnimateSprite(sprite, &animFlags, FLAME_ANIM_SPEED, &flame->frame, updateRate);
                }
            }
        }
        if (!multiPlayerGame && mathRnd(0, 3) == 0) {
            i = flamethrower->next - mathRnd(1, 4);
            if (i < 0) {
                i += FLAME_COUNT;
            }
            flame = &flamethrower->flames[i];
            if (flame->life > 40) {
                entry.objectID = OBJECT_FLAME_SMOKE;
                entry.size = sizeof(FlameSmokeEntry);
                entry.unk3 = 0;
                entry.x = flame->pos.x;
                entry.y = flame->pos.y;
                entry.z = flame->pos.z;
                entry.unkE = 0;
                entry.unk10 = 0.0f;
                obj = objSetupObject((LevelObjectEntryCommon *) &entry, 1);
                obj->segment.unk3C = 0;
            }
        }
    }
}

// Pulls each flame towards the one fired after it, so the stream bends with the player.
void flamethrowerConstrain(Flamethrower *flamethrower) {
    s32 index;
    s32 steps;
    s32 i;
    Flame *first;
    Flame *prev;
    Flame *flame;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 x;
    f32 y;
    f32 z;
    f32 distance;
    f32 limit;
    f32 length;
    f32 scale;

    if (flamethrower->count != 0) {
        index = flamethrower->next - 1;
        if (index < 0) {
            index += FLAME_COUNT;
        }
        limit = 2.0f;
        prev = &flamethrower->flames[index];
        first = prev;
        index--;
        for (i = 1; i < flamethrower->count; i++) {
            if (index < 0) {
                index += FLAME_COUNT;
            }
            flame = &flamethrower->flames[index];
            steps = prev->life - flame->life;
            if (steps >= 4) {
                // A gap of two emission intervals leaves this flame unconstrained.
                // The stream still advances and widens below.
            } else {
                x = prev->pos.x + (first->velocity.x * steps);
                y = prev->pos.y + (first->velocity.y * steps);
                z = prev->pos.z + (first->velocity.z * steps);
                dx = flame->pos.x - x;
                dy = flame->pos.y - y;
                dz = flame->pos.z - z;
                distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                if (distance > limit) {
                    scale = limit / distance;
                    x = (scale * dx) + x;
                    y = (scale * dy) + y;
                    z = (scale * dz) + z;
                    x -= prev->pos.x;
                    y -= prev->pos.y;
                    z -= prev->pos.z;
                    length = sqrtf((x * x) + (y * y) + (z * z));
                    dx = flame->pos.x - prev->pos.x;
                    dy = flame->pos.y - prev->pos.y;
                    dz = flame->pos.z - prev->pos.z;
                    distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                    if (length == 0.0f) {
                        scale = 0.0f;
                    } else {
                        scale = distance / length;
                    }
                    flame->pos.x = prev->pos.x + (scale * x);
                    flame->pos.y = prev->pos.y + (scale * y);
                    flame->pos.z = prev->pos.z + (scale * z);
                }
                dx = flame->pos.x - prev->pos.x;
                dy = flame->pos.y - prev->pos.y;
                dz = flame->pos.z - prev->pos.z;
                distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                if (distance != FLAME_SPACING) {
                    if (distance == 0.0f) {
                        scale = 0.0f;
                    } else {
                        scale = FLAME_SPACING / distance;
                    }
                    flame->pos.x = prev->pos.x + (scale * dx);
                    flame->pos.y = prev->pos.y + (scale * dy);
                    flame->pos.z = prev->pos.z + (scale * dz);
                }
            }
            if (i >= 4) {
                limit += 0.3f;
            }
            prev = flame;
            index--;
        }
    }
}

void flamethrowerHits(Flamethrower *flamethrower) {
    s32 i;
    s32 j;
    Object *owner;
    s32 first;
    s32 last;
    s32 index;
    Object **objects;
    FlameTarget *target;
    FlamethrowerPlayer *player;
    Object *obj;
    Flame *flame;
    Flame *farthest;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 radius;
    f32 range;

    owner = flamethrower->owner;
    range = 0.0f;
    farthest = NULL;
    if (owner->behaviorId == BEHAVIOR_PLAYER) {
        if (flamethrower->count != 0) {
            for (i = 1, index = flamethrower->next - 1; i < flamethrower->count; i++) {
                if (index < 0) {
                    index += FLAME_COUNT;
                }
                flame = &flamethrower->flames[index];
                dx = owner->segment.trans.x_position - flame->pos.x;
                dy = owner->segment.trans.y_position - flame->pos.y;
                dz = owner->segment.trans.z_position - flame->pos.z;
                distance = (dx * dx) + (dy * dy) + (dz * dz);
                if (distance > range) {
                    range = distance;
                    farthest = flame;
                }
                index--;
            }
            if (farthest != NULL) {
                radius = farthest->scale * FLAME_HIT_SIZE;
                range += radius * radius;
                objects = objGetObjList(&first, &last);
                for (i = first; i < last; i++) {
                    obj = objects[i];
                    if (obj->behaviorId != BEHAVIOR_SQUADDIE) {
                        if (obj->behaviorId == BEHAVIOR_PLAYER && obj != owner) {
                            player = (FlamethrowerPlayer *) obj->racer;
                        } else if (obj->behaviorId == BEHAVIOR_166 || obj->behaviorId == BEHAVIOR_167) {
                            target = (FlameTarget *) obj->racer;
                        } else {
                            obj = NULL;
                        }
                    }
                    if (obj != NULL) {
                        dx = owner->segment.trans.x_position - obj->segment.trans.x_position;
                        dy = owner->segment.trans.y_position - obj->segment.trans.y_position;
                        dz = owner->segment.trans.z_position - obj->segment.trans.z_position;
                        if ((dx * dx) + (dy * dy) + (dz * dz) <= range) {
                            index = flamethrower->next - 1;
                            for (j = 1; j < flamethrower->count; j++) {
                                if (index < 0) {
                                    index += FLAME_COUNT;
                                }
                                flame = &flamethrower->flames[index];
                                dx = obj->segment.trans.x_position - flame->pos.x;
                                dy = obj->segment.trans.y_position - flame->pos.y;
                                dz = obj->segment.trans.z_position - flame->pos.z;
                                radius = flame->scale * FLAME_HIT_SIZE;
                                if (obj->unk4C != NULL) {
                                    radius += obj->unk4C->unk24;
                                }
                                radius *= radius;
                                if ((dx * dx) + (dy * dy) + (dz * dz) <= radius) {
                                    if (obj->behaviorId == BEHAVIOR_SQUADDIE) {
                                        squadsPlayerShootsSquaddie(obj, owner);
                                        SetSquaddieOnFire(obj);
                                    } else if (obj->behaviorId == BEHAVIOR_PLAYER) {
                                        player->damage = FLAME_DAMAGE;
                                        if (flamethrower->owner != NULL &&
                                            flamethrower->owner->behaviorId == BEHAVIOR_PLAYER) {
                                            player->attacker = flamethrower->owner;
                                        }
                                    } else {
                                        target->hit = TRUE;
                                    }
                                    break;
                                }
                                index--;
                            }
                        }
                    }
                }
            }
        }
    }
}

void flamethrowerDraw(Object *obj, Flamethrower *flamethrower, Gfx **dList, Mtx **mtx, Vertex **vtx) {
    u32 i;
    s32 index;
    Flame *flame;
    f32 spacing;
    Object particle;
    s32 pad[4];
    Gfx *gfx;
    Mtx *matrix;
    Vertex *vertex;
    TextureSprite *sprite;

    gfx = *dList;
    matrix = *mtx;
    vertex = *vtx;
    particle.segment.trans.rotation.y_rotation = 0;
    particle.segment.trans.rotation.x_rotation = 0;
    particle.segment.trans.rotation.z_rotation = 0;
    texDPInit(&gfx);
    gDPPipeSync(gfx++);
    gDPSetEnvColor(gfx++, 255, 255, 255, 255);
    if (obj->behaviorId == BEHAVIOR_PLAYER) {
        sprite = FLAME_SPRITES(obj)[3];
    } else {
        sprite = FLAME_SPRITES(obj)[0];
    }
    index = flamethrower->next - 1;
    spacing = 0.0f;
    for (i = 0; i < flamethrower->count; i++) {
        if (index < 0) {
            index += FLAME_COUNT;
        }
        if (spacing <= 0.0f) {
            flame = &flamethrower->flames[index];
            if (flame->life > 0) {
                particle.segment.unk28 = flame->frame;
                particle.segment.trans.x_position = flame->pos.x;
                particle.segment.trans.y_position = flame->pos.y;
                particle.segment.trans.z_position = flame->pos.z;
                particle.segment.trans.scale = flame->scale;
                gDPPipeSync(gfx++);
                gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, flame->opacity);
                camDoSprite(&gfx, &matrix, &vertex, (ObjectSegment1 *) &particle, (Sprite *) sprite, 2,
                            flame->opacity);
            }
            spacing += flame->scale;
        }
        spacing -= 1.5f;
        index--;
    }
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    texDPInit(&gfx);
    *dList = gfx;
    *mtx = matrix;
    *vtx = vertex;
}

void _AutoExit00095(void) {
    s32 i;
    Flamethrower *flamethrower;
    Object *owner;
    FlamethrowerPlayer *player;

    i = gFlamethrowerCount;
    while (i--) {
        flamethrower = gFlamethrowers[i];
        owner = flamethrower->owner;
        if (owner->behaviorId == BEHAVIOR_PLAYER) {
            player = (FlamethrowerPlayer *) owner->racer;
            if (player->flamethrower->light != NULL) {
                killLight(player->flamethrower->light);
            }
            mmFree(player->flamethrower);
            player->flamethrower = NULL;
        }
    }
}
