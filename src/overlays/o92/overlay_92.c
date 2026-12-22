// RunLink resolves these imports on load. Keep the original header prototypes.
#define mathOneFloatPY rl_mathOneFloatPY
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define objFreeObject rl_objFreeObject

#include "common.h"
#include "math/math.h"
#include "objects.h"
#include "runLink.h"
#include "track.h"

typedef struct FishFoodEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ s16 rotation[2];
    /* 0x0E */ s16 life;
    /* 0x10 */ f32 speed;
} FishFoodEntry;

typedef struct FishFood {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ s16 life;
    /* 0x0E */ u8 unkE; // Set while bit 0 of Object + 0x7C is set
    /* 0x0F */ u8 unkF;
} FishFood;

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ f32 unk4[7];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

#define OBJ_UNK8C(obj) (*(s32 *) (obj)->pad8C)

s32 __MODULE00092 = 92;
extern s32 rl___MODULE00092;

s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void objFreeObject(Object *obj);

void fishfoodInit(Object *obj, FishFoodEntry *entry) {
    FishFood *food;
    TrackIntersect result;
    Vec3f start;
    Vec3f end;
    f32 radius;

    food = (FishFood *) obj->racer;
    food->life = entry->life << 8;
    obj->segment.trans.scale = entry->life * 0.002f;
    obj->segment.unk24 = -1.0f;
    mathOneFloatPY((Vec3s *) entry->rotation, (Vec3f *) &obj->segment.unk1C);
    radius = 20.0f;
    start.x = obj->segment.trans.x_position - obj->segment.unk1C * radius;
    start.y = obj->segment.trans.y_position - obj->segment.unk20 * radius;
    start.z = obj->segment.trans.z_position - obj->segment.unk24 * radius;
    end.x = obj->segment.trans.x_position + obj->segment.unk1C * radius;
    end.y = obj->segment.trans.y_position + obj->segment.unk20 * radius;
    end.z = obj->segment.trans.z_position + obj->segment.unk24 * radius;
    radius = 10.0f;
    trackMakePolylist(1, &start, &end, &radius, 0, 0, 0);
    if (trackGetIntersect(NULL, &start, &end, radius, 1, &result)) {
        obj->segment.trans.x_position = end.x;
        obj->segment.trans.y_position = end.y;
        obj->segment.trans.z_position = end.z;
    }
#ifdef VERSION_pal
    entry->speed *= 1.2f;
#endif
    obj->segment.unk1C *= entry->speed;
    obj->segment.unk20 *= entry->speed;
    obj->segment.unk24 *= entry->speed;
    food->position.x = obj->segment.trans.x_position;
    food->position.y = obj->segment.trans.y_position;
    food->position.z = obj->segment.trans.z_position;
    food->unkE = 0;
    food->unkF = 0;
    obj->unk88 = food->life;
    OBJ_UNK8C(obj) = 0;
    *obj->unk7C &= ~2;
}

void fishfoodControl(Object *obj, s32 updateRate) {
    FishFood *food;
    u8 *flags;

    runlinkSetDestructTimer(rl___MODULE00092, 2, 2);
    food = (FishFood *) obj->racer;
    flags = obj->unk7C;
    food->life = obj->unk88;
    food->life -= updateRate;
    if (food->life <= 0) {
        obj->unk88 = 0;
        obj->segment.trans.scale = 0.0f;
        objFreeObject(obj);
    } else {
        obj->segment.trans.scale = food->life * 0.002f;
        obj->unk88 = food->life;
        if (*flags & 2) {
            OBJ_UNK8C(obj) = 1;
        } else {
            OBJ_UNK8C(obj) = 0;
        }
        if (*flags & 1) {
            obj->segment.trans.flags &= ~4;
            obj->segment.trans.flags |= 8;
            food->unkE = 1;
        } else {
            obj->segment.trans.flags &= ~8;
            obj->segment.trans.flags |= 4;
            food->unkE = 0;
        }
    }
}
