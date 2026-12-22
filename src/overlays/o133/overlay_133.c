// RunLink resolves these imports on load. Keep the original header prototypes.
#define __osPiGetAccess rl___osPiGetAccess
#define __osPiRelAccess rl___osPiRelAccess

#include "common.h"
#include "PRinternal/piint.h"

#define CARTTEST4_ADDRESS 0xB0000A5C
#define CARTTEST4_EXPECTED 0x1740FFF9

s32 osCartTest4_6105(u32 devAddr) {
    u32 data;

    __osPiGetAccess();
    WAIT_ON_IOBUSY(data);
    data = IO_READ(devAddr | CARTTEST4_ADDRESS);
    __osPiRelAccess();
    if (data != CARTTEST4_EXPECTED) {
        return FALSE;
    }
    return TRUE;
}
