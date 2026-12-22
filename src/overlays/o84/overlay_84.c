// RunLink resolves this import on load.
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "objects.h"

#ifdef VERSION_pal
#define CRATER_TICKS_PER_SECOND 50.0f
#else
#define CRATER_TICKS_PER_SECOND 60.0f
#endif

typedef struct CraterEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotation;
    /* 0x0C */ f32 duration; // Seconds before the fade starts
    /* 0x10 */ f32 scale;
} CraterEntry;

typedef struct CraterData {
    /* 0x00 */ f32 timer;
} CraterData;

// Object field 0x50. Only the leading scale is used here.
typedef struct CraterShadow {
    /* 0x00 */ f32 scale;
} CraterShadow;

void objFreeObject(Object *obj);

void craterInit(Object *obj, CraterEntry *entry) {
    CraterData *data;
    CraterShadow *shadow;

    data = (CraterData *) obj->racer;
    shadow = *(CraterShadow **) obj->pad4C;
    shadow->scale *= entry->scale;
    obj->segment.trans.rotation.y_rotation = entry->rotation;
    data->timer = entry->duration;
}

void craterControl(Object *obj, s32 updateRate) {
    CraterData *data;
    s32 fade;

    data = (CraterData *) obj->racer;
    if (data->timer > 0.0f) {
        data->timer -= updateRate / CRATER_TICKS_PER_SECOND;
    } else {
        fade = updateRate * 2;
        if (obj->segment.opacity < fade) {
            obj->segment.opacity = 0;
        } else {
            obj->segment.opacity -= fade;
        }
        if (obj->segment.opacity == 0) {
            objFreeObject(obj);
        }
    }
}
