// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetPlayerNo rl_objGetPlayerNo
#define changeWeather rl_changeWeather

#include "common.h"
#include "objects.h"
#include "weather.h"

typedef struct WeatherEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 radius;
    /* 0x0C */ s16 velX;
    /* 0x0E */ s16 velY;
    /* 0x10 */ s16 velZ;
    /* 0x12 */ u8 intensity;
    /* 0x13 */ u8 opacity;
    /* 0x14 */ s16 shiftTime;
} WeatherEntry;

// Object field 0x88 holds the squared trigger radius for this behavior.
#define WEATHER_RADIUS_SQUARED(obj) (*(f32 *) &(obj)->unk88)

Object *objGetPlayerNo(s32 playerNo);

void weatherInit(Object *obj, WeatherEntry *entry) {
    f32 radius;

    radius = entry->radius;
    radius *= radius;
    WEATHER_RADIUS_SQUARED(obj) = radius;
}

void weatherControl(Object *obj, s32 updateRate) {
    Object *player;
    WeatherEntry *entry;
    f32 dx;
    f32 dz;
    f32 radiusSquared;

    player = objGetPlayerNo(0);
    if (player != NULL) {
        dx = obj->segment.trans.x_position - player->segment.trans.x_position;
        dz = obj->segment.trans.z_position - player->segment.trans.z_position;
        radiusSquared = WEATHER_RADIUS_SQUARED(obj);
        entry = (WeatherEntry *) obj->segment.unk3C;
        if (dx * dx + dz * dz <= radiusSquared) {
            changeWeather(entry->velX << 8, entry->velY << 8, entry->velZ << 8, entry->intensity * 257,
                          entry->opacity * 257, entry->shiftTime);
        }
    }
}
