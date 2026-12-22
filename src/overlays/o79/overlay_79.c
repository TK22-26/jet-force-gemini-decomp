// RunLink resolves this import on load.
#define hitInitObjectHit rl_hitInitObjectHit

#include "common.h"
#include "objects.h"

// Parameter meanings are unconfirmed. The types follow this call site.
void hitInitObjectHit(Object *obj, s32 arg1, s32 arg2, s32 arg3, s16 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8,
                      f32 arg9, f32 arg10, u16 arg11);

void buoyInit(Object *obj, LevelObjectEntryCommon *entry, s32 arg2) {
    hitInitObjectHit(obj, -1, 1, 1, 0, 0, 0, 30.0f, 30.0f, -1.0f, 1.0f, 17);
}

void buoyControl(Object *obj, s32 updateRate) {
    obj->segment.unk28 += updateRate * 8.0f;
}
