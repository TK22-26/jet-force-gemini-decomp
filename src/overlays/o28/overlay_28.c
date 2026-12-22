// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitInitObjectHit rl_hitInitObjectHit
#define changeLightColourCycle rl_changeLightColourCycle
#define turnLightOff rl_turnLightOff
#define turnLightOn rl_turnLightOn
#define changeLightIntensity rl_changeLightIntensity
#define mathRnd rl_mathRnd
#define partUpdateTriggers rl_partUpdateTriggers
#define matrix_SCL_RPY_XYZ rl_matrix_SCL_RPY_XYZ
#define mathMtxXFMF rl_mathMtxXFMF
#define trackNearestIntersection rl_trackNearestIntersection
#define sqrtf rl_sqrtf
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define objSetupObject rl_objSetupObject
#define objGetObjList rl_objGetObjList
#define levelGetNumber rl_levelGetNumber
#define mainGetNumberOfCameras rl_mainGetNumberOfCameras
#define camGetListPtr rl_camGetListPtr
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define amSndStopXYZ rl_amSndStopXYZ

#include "common.h"
#include "audio.h"
#include "camera.h"
#include "level.h"
#include "lights.h"
#include "main.h"
#include "math/math.h"
#include "objects.h"
#include "track.h"

#define BEAM_STRANDS 3
#define BEAM_POINTS 9
#define BEAM_SEGMENTS (BEAM_POINTS - 1)
#define BEAM_VERTICES (BEAM_STRANDS * 2 * BEAM_POINTS * 2)
#define BEAM_TRIANGLES (BEAM_STRANDS * 2 * BEAM_SEGMENTS * 2)

typedef struct Shrinkbeam {
    /* 0x000 */ Triangle triangles[BEAM_TRIANGLES];
    /* 0x600 */ Vertex vertices[BEAM_VERTICES];
    /* 0xA38 */ Object *owner;
    /* 0xA3C */ s32 unkA3C[BEAM_STRANDS];
    /* 0xA48 */ Vec3f end;
    /* 0xA54 */ f32 flashScale;
    /* 0xA58 */ f32 width;
    /* 0xA5C */ f32 pulse;
    /* 0xA60 */ f32 pulseSpeed;
    /* 0xA64 */ s16 angle[BEAM_STRANDS];
    /* 0xA6A */ s16 angleSpeed[BEAM_STRANDS];
    /* 0xA70 */ s16 angleStep[BEAM_STRANDS];
    /* 0xA76 */ s16 flashAngle;
    /* 0xA78 */ s16 length;
    /* 0xA7A */ s16 maxLength;
    /* 0xA7C */ u8 damage;
    /* 0xA7D */ u8 active;
    /* 0xA7E */ u8 wasActive;
    /* 0xA7F */ u8 flashTimer;
    /* 0xA80 */ u8 padA80;
    /* 0xA81 */ u8 brightness;
    /* 0xA82 */ u8 type;
    /* 0xA83 */ u8 colour;
} Shrinkbeam;

/* Size: 0x2C bytes */
typedef struct ShrinkbeamEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 padA[0x10 - 0xA];
    /* 0x10 */ Object *owner;
    /* 0x14 */ s16 angle[BEAM_STRANDS];
    /* 0x1A */ s16 angleSpeed[BEAM_STRANDS];
    /* 0x20 */ s16 angleStep[BEAM_STRANDS];
    /* 0x26 */ s16 maxLength;
    /* 0x28 */ u8 damage;
    /* 0x29 */ u8 type;
    /* 0x2A */ u8 colour;
} ShrinkbeamEntry;

typedef struct TrackbeamEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 yaw;
    /* 0x0C */ s16 pitch;
    /* 0x0E */ s16 maxLength;
    /* 0x10 */ u8 damage;
    /* 0x14 */ Object *owner;
} TrackbeamEntry;

typedef struct Trackbeam {
    /* 0x00 */ Object *beam;
} Trackbeam;

/* Size: 0x2C bytes */
typedef struct TrackIntersection {
    /* 0x00 */ Object *obj;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ u8 pad10[0x20 - 0x10];
    /* 0x20 */ f32 distance;
    /* 0x24 */ u8 pad24[0x2C - 0x24];
} TrackIntersection;

typedef struct BeamGlow {
    /* 0x00 */ u8 pad0[0x3B];
    /* 0x3B */ u8 opacity;
} BeamGlow;

#define OBJ_LIGHTS(obj) ((obj)->unk74)
#define OBJ_GLOWS(obj) (*(BeamGlow ***) (obj)->pad78)
#define OBJ_BEAM(obj) ((Shrinkbeam *) (obj)->racer)
#define OBJ_BEAM_LENGTH(obj) (*(s32 *) (obj)->pad8C)

f32 widthcoeffs[BEAM_POINTS] = { 0.6f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 0.6f, 0.8f, 0.0f };
static SoundMask *sBeamSound = NULL;
static s16 sLightColours[2] = { 33, 56 };

extern f32 rl_widthcoeffs[BEAM_POINTS];
extern void rl_shrinkbeamControl(Object *obj, s32 updateRate);

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 arg10, u16 flags);
void partUpdateTriggers(Object *obj, s32 updateRate);
Camera *camGetListPtr(void);

void shrinkbeamInit(Object *obj, ShrinkbeamEntry *entry) {
    s32 i;
    s32 j;
    s32 k;
    s32 v;
    s32 nextV;
    s32 vertex;
    s32 strand;
    Object *owner;
    Shrinkbeam *beam;
    Triangle *tri;
    ObjectLight *light;
    Vertex *vtx;

    beam = OBJ_BEAM(obj);
    owner = entry->owner;
    if (owner != NULL) {
        obj->segment.trans.x_position = owner->segment.trans.x_position;
        obj->segment.trans.y_position = owner->segment.trans.y_position;
        obj->segment.trans.z_position = owner->segment.trans.z_position;
        obj->segment.trans.rotation.x = owner->segment.trans.rotation.x;
        obj->segment.trans.rotation.y = owner->segment.trans.rotation.y;
        obj->segment.trans.rotation.z = owner->segment.trans.rotation.z;
    }
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = 0.0f;
    for (k = 0; k < BEAM_STRANDS; k++) {
        beam->angle[k] = entry->angle[k];
        beam->angleSpeed[k] = entry->angleSpeed[k];
        beam->angleStep[k] = entry->angleStep[k];
        beam->unkA3C[k] = 0;
    }
    beam->length = 0;
    beam->owner = owner;
    beam->damage = entry->damage;
    beam->maxLength = entry->maxLength;
    beam->wasActive = FALSE;
    beam->flashTimer = 0;
    beam->width = 0.1f;
    beam->pulse = 0.05f;
    beam->pulseSpeed = 0.1f;
    beam->brightness = 255;
    beam->active = FALSE;
    beam->type = entry->type;
    beam->colour = entry->colour;
    vtx = beam->vertices;
    for (k = 0; k < BEAM_VERTICES; k++) {
        vtx->r = 255;
        vtx->g = 255;
        vtx->b = 255;
        vtx->a = 255;
        vtx++;
    }
    tri = beam->triangles;
    for (strand = 0; strand < BEAM_STRANDS; strand++) {
        for (j = 0; j < 2; j++) {
            v = 0;
            vertex = 0;
            for (k = 0; k < BEAM_SEGMENTS; k++) {
                nextV = (((k + 1) * 64) / 8 - 1) << 5;
                tri->flags = BACKFACE_DRAW;
                tri->vi0 = vertex;
                tri->vi1 = vertex + 1;
                tri->vi2 = vertex + 2;
                tri->uv0.u = 15 << 5;
                tri->uv0.v = v;
                tri->uv1.u = 0;
                tri->uv1.v = v;
                tri->uv2.u = 15 << 5;
                tri->uv2.v = nextV;
                tri++;
                tri->flags = BACKFACE_DRAW;
                tri->vi0 = vertex + 1;
                tri->vi1 = vertex + 3;
                tri->vi2 = vertex + 2;
                tri->uv0.u = 0;
                tri->uv0.v = v;
                tri->uv1.u = 0;
                tri->uv1.v = nextV;
                tri->uv2.u = 15 << 5;
                tri->uv2.v = nextV;
                tri++;
                v = nextV;
                vertex += 2;
            }
        }
    }
    hitInitObjectHit(obj, beam->damage, 1, 4, 0, 0, 0, 20.0f, 20.0f, -1.0f, 1.0f, 17);
    if (OBJ_GLOWS(obj)[0] != NULL) {
        if (OBJ_GLOWS(obj)[0] != NULL) {
            OBJ_GLOWS(obj)[0]->opacity = 0;
        }
    }
    light = OBJ_LIGHTS(obj)[0];
    if (light != NULL) {
        changeLightColourCycle(light, sLightColours[beam->colour]);
        turnLightOff((UnkLight *) OBJ_LIGHTS(obj)[0]);
    }
}

void shrinkbeamControl(Object *obj, s32 updateRate) {
    TrackIntersection hit;
    Shrinkbeam *beam;
    s32 i;
    s32 j;
    s32 k;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 blocked;
    s32 count;
    f32 dist;
    f32 scale;
    f32 pos[3];
    Matrix mtx;
    f32 radius;
    f32 width;
    f32 offset;
    f32 centreX;
    f32 centreY;
    s32 angle;
    s16 z;
    s16 zStep;
    f32 centre[BEAM_POINTS * 2];
    s16 bulge;
    s16 bulgeStep;
    ObjectLight *light;
    BeamGlow *glow;
    Triangle *tri;
    Vertex *vtxH;
    Vertex *vtxV;

    beam = OBJ_BEAM(obj);
    if (beam->active) {
        if (!beam->wasActive) {
            if (OBJ_GLOWS(obj)[0] != NULL) {
                if (OBJ_GLOWS(obj)[0] != NULL) {
                    OBJ_GLOWS(obj)[0]->opacity = 128;
                }
            }
            beam->brightness = 255;
        }
        for (i = 0; i < updateRate; i++) {
            beam->width *= 1.1f;
            beam->length += (beam->maxLength - beam->length) / 4;
        }
        if (beam->width > 3.0f) {
            beam->width = 3.0f;
        }
        beam->wasActive = TRUE;
    } else if (beam->type != 1 && (beam->length > 0 || beam->width > 0.1f)) {
        for (i = 0; i < updateRate; i++) {
            beam->length = (beam->length * 9) / 10;
            beam->width *= 0.95f;
        }
        if (beam->width < 0.1f) {
            beam->width = 0.1f;
        }
        if (beam->length < 10) {
            beam->length = 0;
            if (beam->width == 0.1f) {
                beam->end.x = obj->segment.trans.x_position;
                beam->end.y = obj->segment.trans.y_position;
                beam->end.z = obj->segment.trans.z_position;
                return;
            }
        }
        beam->wasActive = FALSE;
    } else {
        beam->wasActive = FALSE;
        light = OBJ_LIGHTS(obj)[0];
        if (light != NULL) {
            turnLightOff((UnkLight *) light);
        }
        if (OBJ_GLOWS(obj)[0] != NULL) {
            if (OBJ_GLOWS(obj)[0] != NULL) {
                OBJ_GLOWS(obj)[0]->opacity = 0;
            }
        }
        beam->end.x = obj->segment.trans.x_position;
        beam->end.y = obj->segment.trans.y_position;
        beam->end.z = obj->segment.trans.z_position;
        return;
    }
    if (beam->flashTimer == 0 && beam->length > beam->maxLength - 10 && mathRnd(0, 2) == 0) {
        beam->flashScale = mathRnd(0, 1000) / 1000.0f + 0.8f;
        beam->flashAngle = mathRnd(0, 0xFFFF);
        beam->flashTimer = mathRnd(4, 6);
    } else {
        beam->flashAngle += updateRate << 8;
        if (beam->flashTimer < updateRate) {
            beam->flashTimer = 0;
        } else {
            beam->flashTimer -= updateRate;
        }
    }
    if (beam->width == 3.0f) {
        beam->pulse += beam->pulseSpeed * updateRate;
        if (beam->pulse > 1.5f) {
            beam->pulse = 3.0f - beam->pulse;
            beam->pulseSpeed = -beam->pulseSpeed;
        } else if (beam->pulse < 0.05f) {
            beam->pulse = 0.1f - beam->pulse;
            beam->pulseSpeed = -beam->pulseSpeed;
        }
    } else {
        beam->pulse *= 0.9f;
        if (beam->pulse < 0.05f) {
            beam->pulse = 0.05f;
        }
    }
    if (beam->brightness > 100) {
        beam->brightness -= updateRate * 2;
    }
    if (OBJ_GLOWS(obj)[0] != NULL) {
        glow = OBJ_GLOWS(obj)[0];
        if (glow != NULL && glow->opacity != 0) {
            if (glow->opacity > 100) {
                obj->unk84 = 2;
                partUpdateTriggers(obj, 8);
            }
            for (j = 0; j < updateRate; j++) {
                glow->opacity = (glow->opacity * 9) / 10;
            }
            if (glow->opacity < 10) {
                glow->opacity = 0;
            }
        }
    }
    if (beam->length != 0) {
        light = OBJ_LIGHTS(obj)[0];
        if (light != NULL) {
            turnLightOn((UnkLight *) light);
        }
        light = OBJ_LIGHTS(obj)[0];
        i = (beam->length * 255) / beam->maxLength;
        if (light != NULL) {
            changeLightIntensity((UnkLight *) light, i);
            OBJ_LIGHTS(obj)[0]->home.z = -(beam->length * 3) / 4;
        }
        tri = beam->triangles;
        for (i = 0; i < BEAM_TRIANGLES; i++) {
            tri->uv0.v -= updateRate << 5;
            tri->uv1.v -= updateRate << 5;
            tri->uv2.v -= updateRate << 5;
            tri++;
            if (tri->uv0.v < -0x800) {
                tri->uv0.v += 0x1000;
                tri->uv1.v += 0x1000;
                tri->uv2.v += 0x1000;
            }
        }
        matrix_SCL_RPY_XYZ(&obj->segment.trans, mtx);
        mathMtxXFMF(mtx, 0.0f, 0.0f, -beam->length, &beam->end.x, &beam->end.y, &beam->end.z);
        blocked = trackNearestIntersection(obj, &obj->segment.trans.position, &beam->end, &hit, 0, 0);
        if (blocked) {
            beam->end.x = hit.pos.x;
            beam->end.y = hit.pos.y;
            beam->end.z = hit.pos.z;
            dx = beam->end.x - obj->segment.trans.x_position;
            dy = beam->end.y - obj->segment.trans.y_position;
            dz = beam->end.z - obj->segment.trans.z_position;
            dist = sqrtf(dx * dx + dy * dy + dz * dz);
        } else {
            dist = beam->length;
        }
        if (beam->type == 0) {
            bulgeStep = 0xE00;
        } else {
            bulgeStep = 0x1000;
        }
        zStep = -dist / BEAM_SEGMENTS;
        count = 0;
        for (j = 0; j < BEAM_STRANDS; j++) {
            // Reset phase and distance together. The original form of this block is unknown.
            do {
                bulge = 0;
                z = 0;
            } while (0);
            k = 0;
            angle = beam->angle[j];
            vtxH = &beam->vertices[j * (BEAM_POINTS * 4)];
            vtxV = &beam->vertices[j * (BEAM_POINTS * 4) + BEAM_POINTS * 2];
            beam->angle[j] += updateRate * beam->angleSpeed[j];
            scale = (f32) beam->length / beam->maxLength;
            for (i = 0; i < BEAM_POINTS; i++) {
                radius = Sinf(bulge) * 20.0f * scale;
                bulge += bulgeStep;
                pos[0] = Sinf(angle) * radius;
                pos[1] = Cosf(angle) * radius;
                pos[2] = 0.0f;
                if (j == 0) {
                    centre[count++] = pos[0];
                    centre[count++] = pos[1];
                    pos[0] = 0.0f;
                    pos[1] = 0.0f;
                }
                width = rl_widthcoeffs[i] * scale;
                centreX = centre[k++];
                centreY = centre[k++];
                offset = 18.0f * width;
                vtxH->x = pos[0] - offset + centreX;
                vtxH->y = pos[1] + centreY;
                vtxH->z = z;
                vtxH++;
                vtxH->x = pos[0] + offset + centreX;
                vtxH->y = pos[1] + centreY;
                vtxH->z = z;
                vtxH++;
                vtxV->x = pos[0] + centreX;
                vtxV->y = pos[1] - offset + centreY;
                vtxV->z = z;
                vtxV++;
                vtxV->x = pos[0] + centreX;
                vtxV->y = pos[1] + offset + centreY;
                vtxV->z = z;
                vtxV++;
                angle += beam->angleStep[j];
                z += zStep;
            }
        }
        if (blocked) {
            pos[0] = obj->segment.trans.x_position;
            pos[1] = obj->segment.trans.y_position;
            pos[2] = obj->segment.trans.z_position;
            obj->segment.trans.x_position = beam->end.x;
            obj->segment.trans.y_position = beam->end.y;
            obj->segment.trans.z_position = beam->end.z;
            obj->unk84 = 3;
            partUpdateTriggers(obj, updateRate);
            obj->segment.trans.x_position = pos[0];
            obj->segment.trans.y_position = pos[1];
            obj->segment.trans.z_position = pos[2];
        }
        if (obj->unk4C != NULL) {
            obj->unk4C->unk6 = beam->damage * updateRate;
        }
    }
}

void trackbeamInit(Object *obj, TrackbeamEntry *entry) {
    ShrinkbeamEntry beamEntry;
    Trackbeam *trackbeam;

    trackbeam = (Trackbeam *) obj->racer;
    beamEntry.objectID = 0xB6;
    beamEntry.size = sizeof(ShrinkbeamEntry);
    beamEntry.x = entry->x;
    beamEntry.y = entry->y;
    beamEntry.z = entry->z;
    if (entry->objectID == 0x1BD) {
        beamEntry.colour = 1;
    } else {
        beamEntry.colour = 0;
    }
    if (entry->size == 10) {
        beamEntry.damage = 1;
        beamEntry.maxLength = 250;
        beamEntry.owner = obj;
    } else {
        beamEntry.damage = entry->damage;
        beamEntry.maxLength = entry->maxLength;
        beamEntry.owner = entry->owner;
    }
    beamEntry.angle[0] = 0;
    beamEntry.angleSpeed[0] = 0x800;
    beamEntry.angleStep[0] = 0x2000;
    beamEntry.angle[1] = 0x4000;
    beamEntry.angleSpeed[1] = -0x1200;
    beamEntry.angleStep[1] = 0x2000;
    beamEntry.angle[2] = 0;
    beamEntry.angleSpeed[2] = 0x800;
    beamEntry.angleStep[2] = -0x2000;
    beamEntry.type = 1;
    trackbeam->beam = objSetupObject((LevelObjectEntryCommon *) &beamEntry, OBJECT_SPAWN_UNK01);
    trackbeam->beam->segment.unk3C = 0;
    obj->segment.trans.rotation.x = entry->yaw;
    obj->segment.trans.rotation.y = entry->pitch;
    trackbeam->beam->segment.trans.rotation.x = entry->yaw;
    trackbeam->beam->segment.trans.rotation.y = entry->pitch;
    OBJ_BEAM_LENGTH(obj) = beamEntry.maxLength;
    rl_shrinkbeamControl(trackbeam->beam, 2);
}

void trackbeamControl(Object *obj, s32 updateRate) {
    Trackbeam *trackbeam;
    Object *beam;

    trackbeam = (Trackbeam *) obj->racer;
    beam = trackbeam->beam;
    if (obj->segment.trans.flags & 0x400) {
        OBJ_BEAM(beam)->length = 0;
        OBJ_BEAM(beam)->active = FALSE;
    } else {
        OBJ_BEAM(beam)->length = OBJ_BEAM_LENGTH(obj);
        OBJ_BEAM(beam)->maxLength = OBJ_BEAM_LENGTH(obj);
        OBJ_BEAM(beam)->active = TRUE;
    }
    beam->segment.trans.x_position = obj->segment.trans.x_position;
    beam->segment.trans.y_position = obj->segment.trans.y_position;
    beam->segment.trans.z_position = obj->segment.trans.z_position;
    beam->segment.trans.rotation.x = obj->segment.trans.rotation.x;
    beam->segment.trans.rotation.y = obj->segment.trans.rotation.y;
    beam->segment.trans.rotation.z = obj->segment.trans.rotation.z;
}

/* One looping sound follows the active beam nearest to any of the cameras. */
void shrinkbeamSoundUpdate(void) {
    s32 i;
    s32 j;
    s32 first;
    s32 last;
    s32 cameraCount;
    Object **objects;
    Object *obj;
    Object *nearest;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 best;
    Shrinkbeam *beam;
    Camera *cameras;

    best = 1000000000.0f;
    nearest = NULL;
    if (levelGetNumber() == 0xD4) {
        return;
    }
    cameraCount = mainGetNumberOfCameras();
    cameras = camGetListPtr();
    objects = objGetObjList(&first, &last);
    for (i = 0; i < cameraCount; i++) {
        for (j = first; j < last; j++) {
            obj = objects[j];
            if (obj->behaviorId == 0x98) {
                beam = OBJ_BEAM(obj);
                if (beam->length > 0) {
                    dx = cameras[i].trans.x_position - obj->segment.trans.x_position;
                    dy = cameras[i].trans.y_position - obj->segment.trans.y_position;
                    dz = cameras[i].trans.z_position - obj->segment.trans.z_position;
                    if (dx * dx + dy * dy + dz * dz < best) {
                        best = dx * dx + dy * dy + dz * dz;
                        nearest = obj;
                    }
                }
            }
        }
    }
    if (nearest != NULL) {
        if (sBeamSound == NULL) {
            amSndPlayXYZ(155, nearest->segment.trans.x_position, nearest->segment.trans.y_position,
                         nearest->segment.trans.z_position, 1, &sBeamSound);
        } else {
            amSndSetXYZ(sBeamSound, nearest->segment.trans.x_position, nearest->segment.trans.y_position,
                        nearest->segment.trans.z_position);
        }
    } else if (sBeamSound != NULL) {
        amSndStopXYZ(sBeamSound);
    }
}

void _AutoExit00028(void) {
    if (sBeamSound != NULL) {
        amSndStopXYZ(sBeamSound);
    }
}
