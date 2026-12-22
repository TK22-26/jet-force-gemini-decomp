#ifndef _TRACK_H_
#define _TRACK_H_

#include <PR/ultratypes.h>
#include "math/math.h"

struct Object;

s32 trackMakePolylist(s32 count, Vec3f *start, Vec3f *end, f32 *radius, u32 ignoreFlags, u32 forceFlags,
                      struct Object *ignore);
s32 trackPolyHeight(f32, f32, f32 *, s32);
void trackSetFog(s32 fogIdx, s16 near, s16 far, s16 arg3, u8 red, u8 green, u8 blue, s8 arg7);
void trackSetFogOff(s32 playerID);
void trackFadeFog(s32 fogIdx, s32 red, s32 green, s32 blue, s32 near, s32 far, f32 timer);
s32 trackNearestIntersection(struct Object *obj, Vec3f *start, Vec3f *end, void *arg3, s32 ignoreFlags, s32 onlyFlags);
void trackFreeAll(void);

#endif
