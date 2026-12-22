#ifndef _OVERLAYS_OVERLAY3_H_
#define _OVERLAYS_OVERLAY3_H_

#include <PR/ultratypes.h>
#include "structs.h"

void ReallyAddInterestingEvent(u32 source, s16 x, s16 y, s16 z, u8 arg4, u8 arg5, u8 arg6);
void CopyStaticsToSquads(void *arg0, Object *arg1);
void BindRegionsToObjects(void);
void AIJunctionControl(Object *obj, s32 updateRate);
void SquaddieControl(Object *arg0, s32 arg1);
void squadsAddToActiveSquaddies(DisactivatedSquaddie *arg0);

#endif
