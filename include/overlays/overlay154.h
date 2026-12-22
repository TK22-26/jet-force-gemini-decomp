#ifndef _OVERLAYS_OVERLAY154_H_
#define _OVERLAYS_OVERLAY154_H_

#include <PR/ultratypes.h>
#include "structs.h"

u8 GetClosestPatrolNode(f32 x, f32 y, f32 z, s32 group);
u8 GetNextNodeNumber(u8 state, u8 current, u8 previous);

#endif
