#include "common.h"

#define RAMTEST4_ADDRESS 0x2E8 // 0xA00002E8
#define RAMTEST4_EXPECTED 0xC86E2000

s32 osRamTest4_6105(void) {
    if (IO_READ(RAMTEST4_ADDRESS) != RAMTEST4_EXPECTED) {
        return FALSE;
    }
    return TRUE;
}
