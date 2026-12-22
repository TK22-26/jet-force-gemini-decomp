// RunLink resolves these imports on load. Keep the original header prototypes.
#define amSndStop rl_amSndStop
#define amAmbientStop rl_amAmbientStop
#define amSndPlayDirect rl_amSndPlayDirect
#define scalevol rl_scalevol
#define gsSndpSetParam rl_gsSndpSetParam
#define gsSndpSetPriority rl_gsSndpSetPriority

#include "audio.h"
#include "audio_manager_1050.h"
#include "camera.h"
#include "common.h"
#include "gsSnd.h"

#define AUDIO_LINE_COUNT 4
#define AUDIO_LINE_VERTEX_COUNT 30
#define AUDIO_LINE_NO_VERTEX -100000.0f

typedef enum AudioLineType {
    AUDIO_LINE_SOUND,
    AUDIO_LINE_AMBIENT
} AudioLineType;

/* Size: 0x17C bytes. A sound played from the closest point of a path. */
typedef struct AudioLine {
    /* 0x000 */ f32 coords[AUDIO_LINE_VERTEX_COUNT * 3]; // X, Y and Z of each vertex.
    /* 0x168 */ ALSoundState *handle;
    /* 0x16C */ s32 soundId;
    /* 0x170 */ s32 range;
    /* 0x174 */ u8 type;
    /* 0x175 */ u8 volume;
    /* 0x176 */ u8 minVolume;
    /* 0x177 */ u8 pitch;
    /* 0x178 */ s8 lastVertex; // -1 while the line is empty. Also the number of segments.
    /* 0x179 */ u8 falloff;    // 0 is linear, otherwise squared.
    /* 0x17A */ u8 priority;
} AudioLine;

AudioLine gAudioLines[AUDIO_LINE_COUNT];

// GCC syntax checks define sqrtf as a macro, so name the import directly.
extern f32 rl_sqrtf(f32 value);
// These two exported functions are also called through the import table.
extern void rl_amAudioLinesReset(void);
extern s32 rl_amLineDefinitionComplete(u8 lineId);

s32 amAudioLineSegmentDistance(f32 x, f32 y, f32 z, f32 *segment, f32 *outX, f32 *outY, f32 *outZ);

void _AutoInit00044(void) {
    s32 i;

    for (i = 0; i < AUDIO_LINE_COUNT; i++) {
        gAudioLines[i].handle = NULL;
    }
    rl_amAudioLinesReset();
}

void amAudioLinesReset(void) {
    s32 i;
    s32 j;
    f32 *coords;

    for (i = 0; i < AUDIO_LINE_COUNT; i++) {
        gAudioLines[i].soundId = 0;
        if (gAudioLines[i].handle != NULL) {
            if (gAudioLines[i].type == AUDIO_LINE_SOUND) {
                amSndStop(gAudioLines[i].handle);
                gAudioLines[i].handle = NULL;
            } else {
                if (gAudioLines[i].type == AUDIO_LINE_AMBIENT) {
                    amAmbientStop();
                }
                gAudioLines[i].handle = NULL;
            }
        }
        gAudioLines[i].lastVertex = -1;
        coords = gAudioLines[i].coords;
        for (j = 0; j < AUDIO_LINE_VERTEX_COUNT; j++) {
            *coords++ = AUDIO_LINE_NO_VERTEX;
            *coords++ = AUDIO_LINE_NO_VERTEX;
            *coords++ = AUDIO_LINE_NO_VERTEX;
        }
    }
}

void amPlayAudioLines(Camera *cameras, s32 numCameras) {
    s32 i;
    s32 j;
    s32 volume;
    s32 pan;
    s32 ambientVolume;
    s32 k;
    s32 nearest;
    s32 newVolume;
    s32 fxMix;
    f32 pitch;
    f32 x;
    f32 y;
    f32 z;
    f32 ratio;
    s32 distances[AUDIO_LINE_VERTEX_COUNT];
    s32 total;
    s32 pans[AUDIO_LINE_VERTEX_COUNT];
    s32 weights[AUDIO_LINE_VERTEX_COUNT];
    s32 weightTotal;
    f32 *coords;
    AudioLine *line;

    ambientVolume = 0;
    for (i = 0; i < AUDIO_LINE_COUNT; i++) {
        line = &gAudioLines[i];
        if (line->soundId != 0 && rl_amLineDefinitionComplete(i)) {
            volume = 0;
            for (j = 0; j < numCameras; j++) {
                total = 0;
                nearest = line->range;
                coords = line->coords;
                for (k = 0; k < line->lastVertex; k++, coords += 3) {
                    distances[k] = amAudioLineSegmentDistance(
                        cameras[j].trans.x_position, cameras[j].trans.y_position, cameras[j].trans.z_position,
                        coords, &x, &y, &z);
                    pans[k] = 64;
                    if (distances[k] < nearest) {
                        nearest = distances[k];
                    }
                    total += distances[k];
                }
                if (line->falloff == 0) {
                    newVolume = (1.0f - ((f32) nearest / line->range)) * line->volume;
                } else {
                    ratio = (f32) (line->range - nearest) / line->range;
                    newVolume = ratio * ratio * line->volume;
                }
                if (newVolume >= volume) {
                    volume = newVolume;
                    if (line->lastVertex == 1) {
                        pan = pans[0];
                    } else {
                        weightTotal = 0;
                        for (k = 0, pan = 0; k < line->lastVertex; k++) {
                            weights[k] = total - distances[k];
                            weightTotal += weights[k];
                        }
                        for (k = 0; k < line->lastVertex; k++) {
                            pan += ((f32) weights[k] / weightTotal) * pans[k];
                        }
                    }
                    if (nearest < 400) {
                        pan = (pan - 64) * (nearest / 400.0f) + 64.0f;
                    }
                }
            }
            if (line->type == AUDIO_LINE_SOUND) {
                if (volume < line->minVolume) {
                    volume = line->minVolume;
                }
                if (volume > 10) {
                    pitch = line->pitch / 100.0f;
                    if ((u32) pan >> 24) {
                        pan &= 0xFF;
                        fxMix = 128;
                    } else {
                        fxMix = 0;
                    }
                    if (line->handle == NULL) {
                        amSndPlayDirect(line->soundId, volume, pan, pitch, fxMix, (void **) &line->handle);
                    } else if (line->handle != NULL) {
                        gsSndpSetParam(line->handle, AL_SNDP_VOL_EVT, scalevol(volume << 8));
                        gsSndpSetParam(line->handle, AL_SNDP_PITCH_EVT, *(u32 *) &pitch);
                        if (numCameras != 1) {
                            pan = 64;
                        }
                        gsSndpSetParam(line->handle, AL_SNDP_PAN_EVT, pan);
                        gsSndpSetPriority(line->handle, line->priority);
                    }
                } else if (line->handle != NULL) {
                    amSndStop(line->handle);
                }
            } else if (line->type == AUDIO_LINE_AMBIENT) {
                if (ambientVolume < volume) {
                    ambientVolume = volume;
                }
            }
        }
    }
}

void amAudioLineAddVertex(u8 type, u16 soundId, f32 x, f32 y, f32 z, u8 minVolume, u8 volume, u8 pitch, u8 priority,
                          u16 range, u8 falloff, u8 lineId, u8 vertexId) {
    AudioLine *line;

    if (lineId >= AUDIO_LINE_COUNT) {
        stubbed_printf("amAudioLineAddVertex: Exceeded maximum number of lines (%d)\n", AUDIO_LINE_COUNT);
        return;
    }
    if (vertexId >= AUDIO_LINE_VERTEX_COUNT) {
        stubbed_printf("amAudioLineAddVertex: Exceeded maximum number of line vertices (%d)\n",
                       AUDIO_LINE_VERTEX_COUNT);
        return;
    }
    line = &gAudioLines[lineId];
    line->coords[vertexId * 3] = x;
    line->coords[vertexId * 3 + 1] = y;
    line->coords[vertexId * 3 + 2] = z;
    if (vertexId == 0) {
        line->soundId = soundId;
        line->type = type;
        line->range = range;
        line->falloff = falloff;
        line->volume = volume;
        line->minVolume = minVolume;
        line->pitch = pitch;
        line->priority = priority;
    }
    if (line->lastVertex < vertexId) {
        line->lastVertex = vertexId;
    }
}

/* Finds the point of a segment closest to a position and returns its distance. */
s32 amAudioLineSegmentDistance(f32 x, f32 y, f32 z, f32 *segment, f32 *outX, f32 *outY, f32 *outZ) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 t;
    f32 distance;

    x1 = segment[0];
    y1 = segment[1];
    z1 = segment[2];
    x2 = segment[3];
    y2 = segment[4];
    z2 = segment[5];
    dx = x2 - x1;
    dy = y2 - y1;
    dz = z2 - z1;
    if (dx == 0.0f && dy == 0.0f && dz == 0.0f) {
        t = 0.0f;
    } else {
        t = (((x - x1) * dx) + ((y - y1) * dy) + ((z - z1) * dz)) / ((dx * dx) + (dy * dy) + (dz * dz));
    }
    if (t < 0.0f) {
        *outX = x1;
        *outY = y1;
        *outZ = z1;
        distance = rl_sqrtf(((x1 - x) * (x1 - x)) + ((y1 - y) * (y1 - y)) + ((z1 - z) * (z1 - z)));
    } else if (t > 1.0f) {
        *outX = x2;
        *outY = y2;
        *outZ = z2;
        distance = rl_sqrtf(((x2 - x) * (x2 - x)) + ((y2 - y) * (y2 - y)) + ((z2 - z) * (z2 - z)));
    } else {
        *outX = (t * dx) + x1;
        *outY = (t * dy) + y1;
        *outZ = (t * dz) + z1;
        distance = rl_sqrtf(((*outX - x) * (*outX - x)) + ((*outY - y) * (*outY - y)) +
                            ((*outZ - z) * (*outZ - z)));
    }
    return distance;
}

s32 amLineDefinitionComplete(u8 lineId) {
    s32 i;
    s32 complete;
    AudioLine *line;
    f32 *coords;

    complete = TRUE;
    line = &gAudioLines[lineId];
    coords = line->coords;
    if (line->lastVertex <= 0) {
        stubbed_printf("Audio line definition error (less than 2 vertices on line %d)\n", lineId);
        return FALSE;
    }
    for (i = 0; i < line->lastVertex; i++, coords += 3) {
        if (*coords == AUDIO_LINE_NO_VERTEX || *coords + 1 == AUDIO_LINE_NO_VERTEX ||
            *coords + 2 == AUDIO_LINE_NO_VERTEX) {
            stubbed_printf("Audio line definition error (line=%d, vertex=%d)\n", lineId, i);
            complete = FALSE;
        }
    }
    return complete;
}
