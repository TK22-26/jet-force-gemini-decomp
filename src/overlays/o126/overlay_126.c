// RunLink resolves these imports on load. Keep the original header prototypes.
#define initColourCycle rl_initColourCycle
#define addObjectLight rl_addObjectLight
#define objGetPlayerlist rl_objGetPlayerlist
#define objGetAnimPlayerlist rl_objGetAnimPlayerlist
#define turnLightOff rl_turnLightOff
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define updateColourCycle rl_updateColourCycle
#define turnLightOn rl_turnLightOn
#define changeLightColour rl_changeLightColour
#define changeLightIntensity rl_changeLightIntensity
#define partUpdateTriggers rl_partUpdateTriggers
#define setupClearScreen rl_setupClearScreen
#define amSndStop rl_amSndStop
#define amSndPlay rl_amSndPlay
#define amSndSetPitchDirect rl_amSndSetPitchDirect
#define texDPTextureX rl_texDPTextureX
#define mathTranslateMtx rl_mathTranslateMtx
#define matrixScale rl_matrixScale
#define matrixYaw rl_matrixYaw
#define camPushFloatModelMtx rl_camPushFloatModelMtx
#define camRestoreModelMtx rl_camRestoreModelMtx
#define viGetCurrentSize rl_viGetCurrentSize
#define frontDrawRectangle rl_frontDrawRectangle

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "fx.h"
#include "gameVi.h"
#include "lights.h"
#include "math/math.h"
#include "textures.h"

#define TELEPORT_RING_COUNT 4
#define TELEPORT_BAND_COUNT 3
#define TELEPORT_SEGMENT_COUNT 8
#define TELEPORT_BAND_VERTICES (TELEPORT_SEGMENT_COUNT * 2)
#define TELEPORT_BAND_TRIANGLES (TELEPORT_SEGMENT_COUNT * 2)

#define TELEPORT_FLASH_TIME 356
#define TELEPORT_END_TIME 360

#define SOUND_TELEPORT_FLASH 219
#define SOUND_TELEPORT_HUM 220

typedef struct TeleportEffectEntry {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ s16 tiltSpeed[TELEPORT_RING_COUNT];
    /* 0x12 */ s16 yawSpeed[TELEPORT_RING_COUNT];
    /* 0x1A */ u8 delay[TELEPORT_RING_COUNT];
    /* 0x1E */ u8 colourCycle[TELEPORT_RING_COUNT];
    /* 0x22 */ s16 height;
    /* 0x24 */ u16 radius;    // Percentage of the object scale.
    /* 0x26 */ u16 thickness; // Percentage of the object scale.
} TeleportEffectEntry;

/* Size: 0xFCC bytes */
typedef struct TeleportEffect {
    /* 0x000 */ Vertex vertices[2][TELEPORT_RING_COUNT][TELEPORT_BAND_COUNT][TELEPORT_BAND_VERTICES];
    /* 0xF00 */ s16 tilt[TELEPORT_RING_COUNT];
    /* 0xF08 */ s16 tiltSpeed[TELEPORT_RING_COUNT];
    /* 0xF10 */ s16 yaw[TELEPORT_RING_COUNT];
    /* 0xF18 */ s16 yawSpeed[TELEPORT_RING_COUNT];
    /* 0xF20 */ f32 ringY[TELEPORT_RING_COUNT];
    /* 0xF30 */ UnkLight *lights[TELEPORT_RING_COUNT];
    /* 0xF40 */ u8 opacity[TELEPORT_RING_COUNT];
    /* 0xF44 */ u8 delay[TELEPORT_RING_COUNT];
    /* 0xF48 */ unkResetColourCycle colourCycles[TELEPORT_RING_COUNT];
    /* 0xF88 */ s16 pulse[TELEPORT_RING_COUNT];
    /* 0xF90 */ s16 height;
    /* 0xF94 */ f32 radius;
    /* 0xF98 */ f32 thickness;
    /* 0xF9C */ f32 ringScale[TELEPORT_RING_COUNT];
    /* 0xFAC */ f32 fallSpeed[TELEPORT_RING_COUNT]; // Zero once the ring has landed.
    /* 0xFBC */ f32 intensity;
    /* 0xFC0 */ Object *player;
    /* 0xFC4 */ SoundHandle sound;
    /* 0xFC8 */ u8 buffer;
    /* 0xFC9 */ u8 flashed;
    /* 0xFCA */ s16 timer;
} TeleportEffect;

typedef struct TeleportObjectHeader {
    /* 0x00 */ f32 scale;
} TeleportObjectHeader;

// Position of a light in LightSource.
typedef struct TeleportLight {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ Vec3f position;
} TeleportLight;

#define OBJ_TRIGGERS(obj) (*(u32 *) &(obj)->unk84) // Particle trigger bits.
#define OBJ_SCALE(obj) (((TeleportObjectHeader *) (obj)->segment.header)->scale)

u8 gTeleportTrianglesReady = FALSE;
UnkScreenStruct gTeleportFlash = { 64, 255, 255, 255, 1, 5 };
s16 tvals[TELEPORT_BAND_COUNT][2] = {
    { 0, 192 },
    { 192, 256 },
    { 256, 480 },
};

extern s16 rl_tvals[TELEPORT_BAND_COUNT][2]; // The same table, reached through the import table.

Triangle gTeleportTriangles[TELEPORT_BAND_COUNT][TELEPORT_BAND_TRIANGLES];

Object **objGetPlayerlist(s32 *count);
Object **objGetAnimPlayerlist(s32 *count);
void partUpdateTriggers(Object *obj, s32 updateRate);
void amSndSetPitchDirect(ALSoundState *handle, f32 pitch);
void mathTranslateMtx(Matrix mtx, f32 x, f32 y, f32 z);
void matrixYaw(s16 angle, Matrix mtx);
void camPushFloatModelMtx(Gfx **dList, Mtx **mtx, Matrix mf);
void frontDrawRectangle(Gfx **gfx, s32 x1, s32 y1, s32 x2, s32 y2, u32 colour);

void teleportEffectInit(Object *obj, TeleportEffectEntry *entry) {
    s32 i;
    s32 j;
    s32 vertex;
    s32 u;
    s16 angle;
    s16 pulse;
    s32 pad;
    s32 pad2;
    Triangle *triangle;
    ObjectHeader48 light;
    TeleportEffect *effect;

    effect = (TeleportEffect *) obj->racer;
    pulse = 0;
    if (!gTeleportTrianglesReady) {
        triangle = &gTeleportTriangles[0][0];
        for (i = 0; i < TELEPORT_BAND_COUNT; i++) {
            u = 63 << 5;
            vertex = 0;
            angle = 0;
            for (j = 0; j < TELEPORT_SEGMENT_COUNT; j++) {
                triangle->flags = BACKFACE_DRAW;
                triangle->vi0 = vertex;
                triangle->vi1 = (vertex + 2) % TELEPORT_BAND_VERTICES;
                triangle->vi2 = (vertex + 1) % TELEPORT_BAND_VERTICES;
                triangle->uv0.u = u;
                triangle->uv0.v = rl_tvals[i][0];
                triangle->uv1.u = u - 252;
                triangle->uv1.v = rl_tvals[i][0];
                triangle->uv2.u = u;
                triangle->uv2.v = rl_tvals[i][1];
                triangle++;
                triangle->flags = BACKFACE_DRAW;
                triangle->vi0 = (vertex + 2) % TELEPORT_BAND_VERTICES;
                triangle->vi1 = (vertex + 1) % TELEPORT_BAND_VERTICES;
                triangle->vi2 = (vertex + 3) % TELEPORT_BAND_VERTICES;
                triangle->uv0.u = u - 252;
                triangle->uv0.v = rl_tvals[i][0];
                triangle->uv1.u = u;
                triangle->uv1.v = rl_tvals[i][1];
                triangle->uv2.u = u - 252;
                triangle->uv2.v = rl_tvals[i][1];
                triangle++;
                vertex += 2;
                u -= 252;
                angle += 0x10000 / TELEPORT_SEGMENT_COUNT;
            }
        }
        gTeleportTrianglesReady = TRUE;
    }
    effect->height = entry->height >> 1;
    effect->radius = OBJ_SCALE(obj) * entry->radius / 100.0f;
    effect->thickness = OBJ_SCALE(obj) * entry->thickness / 100.0f;
    effect->flashed = FALSE;
    effect->intensity = 0.5f;
    for (j = 0; j < TELEPORT_RING_COUNT; j++) {
        effect->pulse[j] = pulse;
        pulse += 0x1000;
        effect->tilt[j] = -0x4000;
        effect->tiltSpeed[j] = entry->tiltSpeed[j];
        effect->yaw[j] = 0;
        effect->yawSpeed[j] = entry->yawSpeed[j];
        effect->delay[j] = entry->delay[j];
        effect->opacity[j] = 0;
        effect->ringY[j] = (s16) (obj->segment.trans.y_position + entry->height);
        effect->fallSpeed[j] = 1.0f;
        effect->ringScale[j] = effect->radius - 0.2f;
        initColourCycle(&effect->colourCycles[j], entry->colourCycle[j]);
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
        effect->lights[j] = (UnkLight *) addObjectLight(NULL, &light);
    }
}

void teleportEffectControl(Object *obj, s32 updateRate) {
    s32 i;
    s32 j;
    s32 k;
    s32 count;
    s32 angle;
    Vertex *vertex;
    f32 bandY[TELEPORT_BAND_COUNT][2];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 startY;
    f32 nearest;
    f32 rate;
    UnkLight *light;
    TeleportEffect *effect;
    Object *player;
    Object **players;
    f32 speed;
    f32 top;
    f32 distance;
    f32 savedY;
    s32 pad;

    effect = (TeleportEffect *) obj->racer;
    nearest = 100000000.0f;
    if (effect->player == NULL) {
        players = objGetPlayerlist(&count);
        for (j = 0; j < 2; j++) {
            for (i = 0; i < count; i++) {
                player = players[i];
                dx = player->segment.trans.x_position - obj->segment.trans.x_position;
                dy = player->segment.trans.y_position - obj->segment.trans.y_position;
                dz = player->segment.trans.z_position - obj->segment.trans.z_position;
                distance = dx * dx + dy * dy + dz * dz;
                if (distance < nearest) {
                    nearest = distance;
                    effect->player = player;
                }
            }
            players = objGetAnimPlayerlist(&count);
        }
    }
    effect->buffer ^= 1;
    vertex = &effect->vertices[effect->buffer][0][0][0];
    rate = updateRate;
    for (i = 0; i < TELEPORT_RING_COUNT; i++) {
        effect->pulse[i] += updateRate << 8;
        light = effect->lights[i];
        if (updateRate < effect->delay[i]) {
            effect->delay[i] -= updateRate;
            turnLightOff(light);
        } else {
            effect->delay[i] = 0;
            startY = effect->ringY[i];
            if (effect->fallSpeed[i] == 0.0f) {
                effect->tilt[i] += effect->tiltSpeed[i] * updateRate * effect->intensity;
                effect->pulse[i] += updateRate << 8;
                effect->yaw[i] += effect->yawSpeed[i] * updateRate;
                effect->ringScale[i] = effect->radius + 0.2f * Sinf(effect->pulse[i]) + Cosf(effect->tilt[i]) * 0.2f;
                effect->ringY[i] = (s16) (obj->segment.trans.y_position + effect->height +
                                          Sinf(effect->tilt[i]) * effect->height);
            } else {
                effect->ringY[i] -= rate * effect->fallSpeed[i];
                effect->fallSpeed[i] += rate * 0.1f;
                if (effect->ringY[i] < obj->segment.trans.y_position) {
                    effect->ringY[i] = obj->segment.trans.y_position;
                    effect->fallSpeed[i] = 0.0f;
                }
            }
            for (count = 0; count < updateRate; count++) {
                effect->opacity[i] += (255 - effect->opacity[i]) >> 3;
            }
            effect->opacity[i] = 255;
            updateColourCycle(&effect->colourCycles[i], updateRate);
            ((TeleportLight *) light)->position.x = obj->segment.trans.x_position;
            ((TeleportLight *) light)->position.y = effect->ringY[i];
            ((TeleportLight *) light)->position.z = obj->segment.trans.z_position;
            turnLightOn(light);
            changeLightColour(light, effect->colourCycles[i].unk8, effect->colourCycles[i].unk9,
                              effect->colourCycles[i].unkA);
            changeLightIntensity(light, effect->opacity[i]);
            bandY[0][0] = 8.0f;
            bandY[0][1] = 1.0f;
            bandY[1][0] = 1.0f;
            bandY[1][1] = -1.0f;
            bandY[2][0] = -1.0f;
            bandY[2][1] = -8.0f;
            speed = (effect->ringY[i] - startY) / (f32) updateRate;
            if (speed < 0.0f) {
                if (speed < -0.4f) {
                    speed = -0.4f;
                }
                bandY[0][0] *= 1 - speed;
                bandY[2][1] = -4.0f;
            } else {
                if (speed > 0.4f) {
                    speed = 0.4f;
                }
                bandY[2][1] *= 1 + speed;
                bandY[0][0] = 4.0f;
            }
            for (j = 0; j < TELEPORT_BAND_COUNT; j++) {
                angle = 0;
                for (k = 0; k < TELEPORT_SEGMENT_COUNT; k++) {
                    vertex->x = Sinf(angle) * 15.0f;
                    vertex->y = bandY[j][0];
                    vertex->z = Cosf(angle) * 15.0f;
                    vertex->r = 255;
                    vertex->g = 255;
                    vertex->b = 255;
                    vertex->a = 255;
                    vertex++;
                    vertex->x = Sinf(angle) * 15.0f;
                    vertex->y = bandY[j][1];
                    vertex->z = Cosf(angle) * 15.0f;
                    vertex->r = 255;
                    vertex->g = 255;
                    vertex->b = 255;
                    vertex->a = 255;
                    vertex++;
                    angle += 0x10000 / TELEPORT_SEGMENT_COUNT;
                }
            }
        }
    }
    effect->intensity += 0.01f * updateRate;
    effect->timer += updateRate;
    if (effect->timer >= TELEPORT_FLASH_TIME) {
        savedY = obj->segment.trans.y_position;
        obj->segment.trans.y_position += effect->ringY[0];
        OBJ_TRIGGERS(obj) = 1;
        partUpdateTriggers(obj, updateRate);
        obj->segment.trans.y_position = savedY;
        if (!effect->flashed) {
            setupClearScreen(&gTeleportFlash);
            top = savedY + effect->height * 2.0f;
            dy = effect->height * 2.0f / 5.0f;
            effect->flashed = TRUE;
            OBJ_TRIGGERS(obj) = 3;
            for (i = 0; i < 20; i++) {
                partUpdateTriggers(obj, 2);
                obj->segment.trans.y_position += dy;
                if (obj->segment.trans.y_position > top) {
                    obj->segment.trans.y_position = top - (obj->segment.trans.y_position - top);
                    dy = -dy;
                } else if (obj->segment.trans.y_position < savedY) {
                    obj->segment.trans.y_position = savedY - obj->segment.trans.y_position + savedY;
                    dy = -dy;
                }
            }
        }
        if (effect->timer >= TELEPORT_END_TIME) {
            effect->timer = TELEPORT_END_TIME;
            effect->player->segment.trans.flags |= 0x400;
            if (effect->sound != NULL) {
                amSndStop(effect->sound);
            }
        }
    } else {
        if (effect->sound == NULL) {
            amSndPlay(SOUND_TELEPORT_HUM, &effect->sound);
        }
        amSndSetPitchDirect(effect->sound, effect->timer / 360.0f + 0.5f);
#ifdef VERSION_pal
        if (effect->timer > 310) {
#else
        if (effect->timer > 300) {
#endif
            amSndPlay(SOUND_TELEPORT_FLASH, NULL);
        }
    }
    if (effect->intensity >= 5.0f) {
        effect->intensity = 5.0f;
    }
}

void teleportEffectDraw(Gfx **dList, Mtx **mtx, Vertex **vtx, Object *obj) {
    Gfx *gfx;
    Mtx *mtxPtr;
    Vertex *vtxPtr;
    Matrix mf;
    s32 i;
    s32 j;
    s32 swapped;
    s32 temp;
    s32 ring;
    Vertex *vertex;
    s32 order[TELEPORT_RING_COUNT];
    f32 savedY;
    TeleportEffect *effect;
    s32 width;
    s32 height;
    Triangle *triangle;
    s32 alpha;

    gfx = *dList;
    mtxPtr = *mtx;
    vtxPtr = *vtx;
    effect = (TeleportEffect *) obj->racer;
    if (effect->timer < TELEPORT_FLASH_TIME) {
        texDPTextureX(&gfx, (TextureHeader *) obj->sprites[0], 0x207, 0);
        savedY = obj->segment.trans.y_position;
        for (j = 0; j < TELEPORT_RING_COUNT; j++) {
            order[j] = j;
        }
        do {
            swapped = FALSE;
            for (j = 0; j < TELEPORT_RING_COUNT - 1; j++) {
                i = order[j + 1];
                temp = order[j];
                if (effect->ringScale[i] < effect->ringScale[temp]) {
                    order[j] = i;
                    order[j + 1] = temp;
                    swapped = TRUE;
                }
            }
        } while (swapped);
        for (i = 0; i < TELEPORT_RING_COUNT; i++) {
            ring = order[i];
            vertex = &effect->vertices[0][ring][0][0] + effect->buffer * 192;
            if (effect->opacity[ring] != 0) {
                obj->segment.trans.rotation.y_rotation = effect->yaw[ring];
                obj->segment.trans.y_position = effect->ringY[ring] + savedY;
                mathTranslateMtx(mf, obj->segment.trans.x_position, effect->ringY[ring], obj->segment.trans.z_position);
                matrixScale(effect->ringScale[ring], effect->thickness, effect->ringScale[ring], mf);
                matrixYaw(effect->yaw[ring], mf);
                camPushFloatModelMtx(&gfx, &mtxPtr, mf);
                gDPPipeSync(gfx++);
                gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, effect->opacity[ring]);
                gDPSetEnvColor(gfx++, effect->colourCycles[ring].unk8, effect->colourCycles[ring].unk9,
                               effect->colourCycles[ring].unkA, effect->opacity[ring]);
                triangle = &gTeleportTriangles[0][0];
                for (j = 0; j < TELEPORT_BAND_COUNT; j++) {
                    gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(vertex), TELEPORT_BAND_VERTICES, 0);
                    gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(triangle), TELEPORT_BAND_TRIANGLES,
                               TRIN_ENABLE_TEXTURE);
                    vertex += TELEPORT_BAND_VERTICES;
                    triangle += TELEPORT_BAND_TRIANGLES;
                }
            }
        }
        camRestoreModelMtx(&gfx);
        obj->segment.trans.y_position = savedY;
        viGetCurrentSize(&width, &height);
        if (!(effect->intensity > 4.8f)) {
            alpha = effect->intensity * 255.0f / 10.0f;
            frontDrawRectangle(&gfx, 0, 0, width, height, alpha | 0xFFFFFF00);
        }
    }
    *dList = gfx;
    *mtx = mtxPtr;
    *vtx = vtxPtr;
}
