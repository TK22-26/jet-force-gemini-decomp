#ifndef _HIT_H_
#define _HIT_H_

#include <PR/ultratypes.h>
#include "structs.h"

void hitFree(void);
void hitReset(void);

s32 hitPlayerKilledPlayer(Object *killer, Object *victim);

#endif
