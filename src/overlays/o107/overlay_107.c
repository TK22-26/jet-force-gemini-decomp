// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitPlayer rl_hitPlayer
#define objSetupObject rl_objSetupObject
#define objFreeObject rl_objFreeObject
#define instQueueMsg rl_instQueueMsg
#define initColourCycle rl_initColourCycle
#define addObjectLight rl_addObjectLight
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define amSndPlayXYZ rl_amSndPlayXYZ
#define turnLightOff rl_turnLightOff
#define amSndStopXYZ rl_amSndStopXYZ
#define turnLightOn rl_turnLightOn
#define updateColourCycle rl_updateColourCycle
#define changeLightColour rl_changeLightColour
#define objMoveXYZ rl_objMoveXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define objTvTimes rl_objTvTimes
#define amSndSetVolXYZ rl_amSndSetVolXYZ
#define changeLightIntensity rl_changeLightIntensity
#define texDPTextureX rl_texDPTextureX
#define camPushModelMtx rl_camPushModelMtx
#define camPopModelMtx rl_camPopModelMtx
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define camDoSprite rl_camDoSprite
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "lights.h"
#include "math/math.h"
#include "objects.h"
#include "textures.h"

#define OBJECT_INVINCIBILITY_SHIELD 0x133

#define SOUND_INVINCIBILITY_SHIELD 0xF9
#define MSG_INVINCIBILITY 0x89

#define SHIELD_BANDS 3
#define SHIELD_SEGMENTS 8
#define SHIELD_VERTICES ((SHIELD_SEGMENTS + 1) * 2)
#define SHIELD_CIRCLE_STEPS 32

typedef struct InvincibilityEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s8 duration;    // Seconds.
    /* 0x0B */ s8 respawnTime; // Seconds. Zero removes the pickup once collected.
} InvincibilityEntry;

// Stored in the object from 0x88.
typedef struct InvincibilityPickup {
    /* 0x00 */ s16 duration;
    /* 0x02 */ s16 respawnTime;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 opacity; // Zero while waiting to respawn.
} InvincibilityPickup;

/* Size: 0x58 bytes */
typedef struct InvincibilityShieldEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 height;
    /* 0x0C */ s16 offsetY;
    /* 0x0E */ s16 waveAngle[SHIELD_BANDS];
    /* 0x14 */ s16 waveSpeed[SHIELD_BANDS];
    /* 0x1A */ s16 angleStep[SHIELD_BANDS];
    /* 0x20 */ s16 waveStep[SHIELD_BANDS];
    /* 0x26 */ s16 angle[SHIELD_BANDS];
    /* 0x2C */ s16 angleSpeed[SHIELD_BANDS];
    /* 0x32 */ s16 colourCycle[SHIELD_BANDS];
    /* 0x38 */ s16 pulseAngle[SHIELD_BANDS];
    /* 0x3E */ s16 pulseSpeed[SHIELD_BANDS];
    /* 0x44 */ f32 pulseSize[SHIELD_BANDS];
    /* 0x50 */ s16 unk50;
    /* 0x54 */ Object *owner;
} InvincibilityShieldEntry;

typedef struct ShieldLight {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ Vec3f position;
} ShieldLight;

typedef struct Object_InvincibilityShield {
    /* 0x000 */ Vertex vertices[2 * SHIELD_BANDS * SHIELD_VERTICES];
    /* 0x438 */ s16 height;
    /* 0x43A */ s16 offsetY;
    /* 0x43C */ s16 waveAngle[SHIELD_BANDS];
    /* 0x442 */ s16 waveSpeed[SHIELD_BANDS];
    /* 0x448 */ s16 angleStep[SHIELD_BANDS];
    /* 0x44E */ s16 waveStep[SHIELD_BANDS];
    /* 0x454 */ Object *owner;
    /* 0x458 */ s16 angle[SHIELD_BANDS];
    /* 0x45E */ s16 angleSpeed[SHIELD_BANDS];
    /* 0x464 */ s16 pulseAngle[SHIELD_BANDS];
    /* 0x46A */ s16 pulseSpeed[SHIELD_BANDS];
    /* 0x470 */ f32 pulseSize[SHIELD_BANDS];
    /* 0x47C */ f32 radius[SHIELD_BANDS];
    /* 0x488 */ unkResetColourCycle colours[SHIELD_BANDS];
    /* 0x4B8 */ f32 targetWidth;
    /* 0x4BC */ f32 targetHeight;
    /* 0x4C0 */ s16 targetOffsetY;
    /* 0x4C2 */ s16 timer;
    /* 0x4C4 */ f32 widthScale;
    /* 0x4C8 */ f32 heightScale;
    /* 0x4CC */ f32 sparkX[SHIELD_BANDS];
    /* 0x4D8 */ f32 sparkY[SHIELD_BANDS];
    /* 0x4E4 */ f32 sparkZ[SHIELD_BANDS];
    /* 0x4F0 */ s16 sparkAngle[SHIELD_BANDS];
    /* 0x4F6 */ s16 vertexSet;
    /* 0x4F8 */ UnkLight *lights[SHIELD_BANDS];
    /* 0x504 */ SoundMask *sound;
} Object_InvincibilityShield;

typedef struct InvinciblePlayer {
    /* 0x000 */ u8 pad0[0x5BC];
    /* 0x5BC */ Object *shield;
    /* 0x5C0 */ u8 pad5C0[0x5C8 - 0x5C0];
    /* 0x5C8 */ s16 invincibleTimer;
} InvinciblePlayer;

typedef struct ShieldHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ void **assets; // The band texture, then the spark sprite.
} ShieldHeader;

#define OBJ_PICKUP(obj) ((InvincibilityPickup *) &(obj)->unk88)
#define OBJ_SHIELD(obj) ((Object_InvincibilityShield *) (obj)->racer)
#define OBJ_HEADER(obj) ((ShieldHeader *) (obj)->segment.header)

s32 hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 arg4, Object **players);
void objFreeObject(Object *obj);
void instQueueMsg(InvinciblePlayer *player, s32 message);
s32 objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);

s16 gShieldSparkAngles[SHIELD_BANDS] = { 0x1000, 0, 0x3000 };
InvincibilityShieldEntry gShieldEntry = {
    { OBJECT_INVINCIBILITY_SHIELD, sizeof(InvincibilityShieldEntry), 0, 0, 0, 0 },
    100,
    120,
    { -0x8000, -0x8000, 0x4000 },
    { 0x300, 0x400, 0x200 },
    { -2, 3, 1 },
    { 0x800, 0x1000, 0x500 },
    { 15, 0, 4 },
    { -0xA0, 0x100, 0xA0 },
    { 15, 17, 10 },
    { 0, 0x4000, -0x8000 },
    { 0x100, 0x80, 0x200 },
    { 0.1f, 0.15f, 0.075f },
    17,
    NULL,
};

Triangle gShieldTriangles[SHIELD_SEGMENTS * 2];
s16 gShieldCircle[SHIELD_CIRCLE_STEPS][2];
u8 gShieldLoaded;

#ifdef VERSION_pal
#define INVINCIBILITY_TICKS_PER_SECOND 50
#else
#define INVINCIBILITY_TICKS_PER_SECOND 60
#endif

void invincibilityInit(Object *obj, InvincibilityEntry *entry) {
    InvincibilityPickup *pickup;

    pickup = OBJ_PICKUP(obj);
    pickup->duration = entry->duration * INVINCIBILITY_TICKS_PER_SECOND;
    pickup->respawnTime = entry->respawnTime * INVINCIBILITY_TICKS_PER_SECOND;
    pickup->timer = 0;
    pickup->opacity = 255;
}

void invincibilityControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 count;
    Object *players[8];
    InvinciblePlayer *player;
    InvincibilityPickup *pickup;

    pickup = OBJ_PICKUP(obj);
    count = hitPlayer(obj->segment.trans.x_position, obj->segment.trans.y_position, obj->segment.trans.z_position,
                      40.0f, 0, players);
    if (pickup->opacity == 0) {
        pickup->timer -= updateRate;
        if (pickup->timer <= 0) {
            pickup->timer = 0;
            if (count == 0) {
                pickup->opacity = updateRate;
            }
        }
    } else {
        obj->segment.trans.rotation.y_rotation += updateRate << 8;
        pickup->opacity += updateRate * 4;
        if (pickup->opacity > 255) {
            pickup->opacity = 255;
        }
        if (count != 0) {
            for (i = 0; i < count; i++) {
                player = (InvinciblePlayer *) players[i]->racer;
                if (player->invincibleTimer == 0) {
                    if (player->shield == NULL) {
                        gShieldEntry.owner = players[i];
                        gShieldEntry.common.x = players[i]->segment.trans.x_position;
                        gShieldEntry.common.y = players[i]->segment.trans.y_position;
                        gShieldEntry.common.z = players[i]->segment.trans.z_position;
                        player->shield = objSetupObject(&gShieldEntry.common, OBJECT_SPAWN_UNK01);
                        if (player->shield != NULL) {
                            player->shield->segment.unk3C = 0;
                        }
                    }
                    if (player->shield != NULL) {
                        OBJ_SHIELD(player->shield)->timer = pickup->duration;
                    }
                    player->invincibleTimer = pickup->duration;
                    pickup->timer = pickup->respawnTime;
                    if (pickup->timer != 0) {
                        pickup->opacity = 0;
                    } else {
                        objFreeObject(obj);
                    }
                    instQueueMsg(player, MSG_INVINCIBILITY);
                }
            }
        }
    }
}

void invincibilityShieldInit(Object *obj, InvincibilityShieldEntry *entry) {
    s32 i;
    s32 u;
    s32 vertex;
    s32 angle;
    s32 uStep;
    s32 v;
    Triangle *triangle;
    ObjectHeader48 light;
    Object_InvincibilityShield *shield;

    shield = OBJ_SHIELD(obj);
    for (i = 0; i < SHIELD_BANDS; i++) {
        shield->waveAngle[i] = entry->waveAngle[i];
        shield->waveSpeed[i] = entry->waveSpeed[i];
        shield->angleStep[i] = entry->angleStep[i];
        shield->waveStep[i] = entry->waveStep[i];
        shield->angle[i] = entry->angle[i];
        shield->angleSpeed[i] = entry->angleSpeed[i];
        shield->pulseAngle[i] = entry->pulseAngle[i];
        shield->pulseSpeed[i] = entry->pulseSpeed[i];
        shield->pulseSize[i] = entry->pulseSize[i];
        initColourCycle(&shield->colours[i], entry->colourCycle[i]);
        shield->sparkAngle[i] = gShieldSparkAngles[i];
        light.unk0 = 1;
        light.unk1 = 3;
        light.unk2 = 0x40;
        light.unk4 = 0;
        light.unk3 = -1;
        light.unk6 = 0;
        light.unk8 = 0;
        light.unkA = 0;
        light.unk13 = 255;
        light.unkC = 120;
        light.unkE = 120;
        light.unk14 = -1;
        light.unk16 = 0;
        light.unk17 = 0;
        shield->lights[i] = (UnkLight *) addObjectLight(NULL, &light);
    }
    shield->height = entry->height;
    shield->offsetY = entry->offsetY;
    shield->widthScale = 1.0f;
    shield->heightScale = 1.0f;
    shield->targetWidth = 1.0f;
    shield->targetHeight = 1.0f;
    shield->targetOffsetY = shield->offsetY;
    shield->owner = entry->owner;
    if (!gShieldLoaded) {
        triangle = gShieldTriangles;
        uStep = 252;
        v = 480;
        u = SHIELD_SEGMENTS * uStep;
        vertex = 0;
        for (i = 0; i < SHIELD_SEGMENTS; i++) {
            triangle->flags = BACKFACE_DRAW;
            triangle->vi0 = vertex;
            triangle->vi1 = vertex + 2;
            triangle->vi2 = vertex + 1;
            triangle->uv0.u = u;
            triangle->uv0.v = 0;
            triangle->uv1.u = u - uStep;
            triangle->uv1.v = 0;
            triangle->uv2.u = u;
            triangle->uv2.v = v;
            triangle++;
            triangle->flags = BACKFACE_DRAW;
            triangle->vi0 = vertex + 2;
            triangle->vi1 = vertex + 1;
            triangle->vi2 = vertex + 3;
            triangle->uv0.u = u - uStep;
            triangle->uv0.v = 0;
            triangle->uv1.u = u;
            triangle->uv1.v = v;
            triangle->uv2.u = u - uStep;
            triangle->uv2.v = v;
            triangle++;
            vertex += 2;
            u -= uStep;
        }
        angle = 0;
        for (i = 0; i < SHIELD_CIRCLE_STEPS; i++) {
            gShieldCircle[i][0] = Sinf(angle) * 100.0f;
            gShieldCircle[i][1] = Cosf(angle) * 100.0f;
            angle += 0x10000 / SHIELD_CIRCLE_STEPS;
        }
    }
    amSndPlayXYZ(SOUND_INVINCIBILITY_SHIELD, obj->segment.trans.x_position, obj->segment.trans.y_position,
                 obj->segment.trans.z_position, 1, &shield->sound);
}

void invincibilityShieldControl(Object *obj, s32 updateRate) {
    Object_InvincibilityShield *shield;
    s32 i;
    s32 j;
    s32 angle;
    s32 opacity;
    s32 fullTime;
    s16 x;
    s16 z;
    s16 waveAngle;
    s32 y;
    f32 width;
    f32 height;
    Vertex *vertex;
    Object *owner;
    UnkLight *light;

    shield = OBJ_SHIELD(obj);
    owner = shield->owner;
    if (shield->timer > 0) {
        shield->timer -= updateRate;
        if (shield->timer <= 0) {
            obj->segment.opacity = 0;
            for (i = 0; i < SHIELD_BANDS; i++) {
                light = shield->lights[i];
                if (light != NULL) {
                    turnLightOff(light);
                }
            }
            if (shield->sound != NULL) {
                amSndStopXYZ(shield->sound);
            }
        } else {
            if (shield->sound == NULL) {
                amSndPlayXYZ(SOUND_INVINCIBILITY_SHIELD, obj->segment.trans.x_position, obj->segment.trans.y_position,
                             obj->segment.trans.z_position, 1, &shield->sound);
            }
            for (i = 0; i < SHIELD_BANDS; i++) {
                light = shield->lights[i];
                if (light != NULL) {
                    turnLightOn(light);
                }
            }
            for (i = 0; i < SHIELD_BANDS; i++) {
                shield->angle[i] += shield->angleSpeed[i] * updateRate;
                shield->angle[i] &= 0x1FFF;
                shield->waveAngle[i] += shield->waveSpeed[i] * updateRate;
                shield->pulseAngle[i] += shield->pulseSpeed[i] * updateRate;
                shield->radius[i] = Sinf(shield->pulseAngle[i]) * shield->pulseSize[i] + 1.0f;
                updateColourCycle(&shield->colours[i], updateRate);
                light = shield->lights[i];
                if (light != NULL) {
                    changeLightColour(light, shield->colours[i].unk8, shield->colours[i].unk9, shield->colours[i].unkA);
                }
            }
            objMoveXYZ(obj, owner->segment.trans.x_position - obj->segment.trans.x_position,
                       owner->segment.trans.y_position - obj->segment.trans.y_position,
                       owner->segment.trans.z_position - obj->segment.trans.z_position);
            amSndSetXYZ(shield->sound, obj->segment.trans.x_position, obj->segment.trans.y_position,
                        obj->segment.trans.z_position);
            fullTime = objTvTimes(120);
            opacity = shield->timer * 254 / fullTime;
            if (opacity >= 255) {
                obj->segment.opacity = 254;
            } else {
                obj->segment.opacity = opacity;
            }
            amSndSetVolXYZ(shield->sound, obj->segment.opacity >> 1);
            for (i = 0; i < updateRate; i++) {
                shield->widthScale += (shield->targetWidth - shield->widthScale) * 0.125f;
                shield->heightScale += (shield->targetHeight - shield->heightScale) * 0.125f;
                shield->offsetY += (shield->targetOffsetY - shield->offsetY) >> 2;
                for (j = 0; j < SHIELD_BANDS; j++) {
                    shield->sparkAngle[j] += updateRate << 8;
                }
            }
            shield->vertexSet ^= 1;
            vertex = &shield->vertices[shield->vertexSet * (SHIELD_BANDS * SHIELD_VERTICES)];
            for (i = 0; i < SHIELD_BANDS; i++) {
                angle = shield->angle[i] >> 8;
                waveAngle = shield->waveAngle[i];
                width = shield->radius[i] * shield->widthScale;
                height = shield->height * shield->heightScale;
                for (j = 0; j < SHIELD_SEGMENTS + 1; j++) {
                    angle = (shield->angleStep[i] + angle) & (SHIELD_CIRCLE_STEPS - 1);
                    waveAngle += shield->waveStep[i];
                    x = gShieldCircle[angle][0] * width;
                    z = gShieldCircle[angle][1] * width;
                    y = (s16) (s32) (Sinf(waveAngle) * height);
                    y += shield->offsetY;
                    vertex->x = x;
                    vertex->y = y + 40;
                    vertex->z = z;
                    vertex->r = 255;
                    vertex->g = 255;
                    vertex->b = 255;
                    vertex->a = 128;
                    vertex++;
                    vertex->x = x;
                    vertex->y = y - 40;
                    vertex->z = z;
                    vertex->r = 255;
                    vertex->g = 255;
                    vertex->b = 255;
                    vertex->a = 128;
                    vertex++;
                }
                shield->sparkX[i] =
                    (s16) (gShieldCircle[angle][0] * width * obj->segment.trans.scale) + obj->segment.trans.x_position;
                shield->sparkY[i] = (s16) (Sinf(waveAngle) * height + shield->offsetY) * obj->segment.trans.scale +
                                    obj->segment.trans.y_position;
                shield->sparkZ[i] =
                    (s16) (gShieldCircle[angle][1] * width * obj->segment.trans.scale + obj->segment.trans.z_position);
                light = shield->lights[i];
                if (light != NULL) {
                    ((ShieldLight *) light)->position.x = shield->sparkX[i];
                    ((ShieldLight *) light)->position.y = shield->sparkY[i];
                    ((ShieldLight *) light)->position.z = shield->sparkZ[i];
                    changeLightIntensity(light, obj->segment.opacity);
                }
            }
        }
    }
}

void invincibilityShieldTransform(Object *obj, f32 width, f32 height, s32 offsetY) {
    Object_InvincibilityShield *shield;

    shield = OBJ_SHIELD(obj);
    shield->targetWidth = width;
    shield->targetHeight = height;
    shield->targetOffsetY = offsetY;
}

void objDrawInvincibilityShield(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj) {
    Object_InvincibilityShield *shield;
    Object *owner;
    Gfx *gfx;
    Mtx *matrix;
    Vertex *vertex;
    Vertex *vertices;
    s32 i;
    f32 x;
    f32 y;
    f32 z;
    f32 scale;

    if (obj->segment.opacity != 0) {
        gfx = *dList;
        matrix = *mtx;
        vertex = *vtx;
        shield = OBJ_SHIELD(obj);
        owner = shield->owner;
        obj->segment.trans.x_position = owner->segment.trans.x_position;
        obj->segment.trans.y_position = owner->segment.trans.y_position;
        obj->segment.trans.z_position = owner->segment.trans.z_position;
        texDPTextureX(&gfx, (TextureHeader *) OBJ_HEADER(obj)->assets[0], 0x207, 0);
        gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, obj->segment.opacity);
        vertices = &shield->vertices[shield->vertexSet * (SHIELD_BANDS * SHIELD_VERTICES)];
        for (i = 0; i < SHIELD_BANDS; i++) {
            camPushModelMtx(&gfx, &matrix, &obj->segment.trans, 1.0f, 0.0f);
            gDPSetEnvColor(gfx++, shield->colours[i].unk8, shield->colours[i].unk9, shield->colours[i].unkA,
                           obj->segment.opacity);
            gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(vertices), SHIELD_VERTICES, 0);
            gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(gShieldTriangles), SHIELD_SEGMENTS * 2, TRIN_ENABLE_TEXTURE);
            vertices += SHIELD_VERTICES;
            camPopModelMtx(&gfx);
        }
        x = obj->segment.trans.x_position;
        y = obj->segment.trans.y_position;
        z = obj->segment.trans.z_position;
        scale = obj->segment.trans.scale;
        obj->segment.trans.scale = 0.6f;
        for (i = 0; i < SHIELD_BANDS; i++) {
            obj->segment.trans.rotation.z_rotation = shield->sparkAngle[i];
            obj->segment.trans.x_position = shield->sparkX[i];
            obj->segment.trans.y_position = shield->sparkY[i];
            obj->segment.trans.z_position = shield->sparkZ[i];
            sprSetIA2ColOverride(255, 255, 255, shield->colours[i].unk8, shield->colours[i].unk9,
                                 shield->colours[i].unkA);
            camDoSprite(&gfx, &matrix, &vertex, (ObjectSegment1 *) obj, (Sprite *) OBJ_HEADER(obj)->assets[1], 0x206,
                        obj->segment.opacity);
        }
        sprClearIA2ColOverride();
        obj->segment.trans.x_position = x;
        obj->segment.trans.y_position = y;
        obj->segment.trans.z_position = z;
        obj->segment.trans.scale = scale;
        obj->segment.trans.rotation.z_rotation = 0;
        *dList = gfx;
        *mtx = matrix;
        *vtx = vertex;
    }
}
