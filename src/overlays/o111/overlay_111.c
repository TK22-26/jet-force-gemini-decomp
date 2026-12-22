// RunLink resolves these imports on load. Keep the original header prototypes.
#define __osPiGetAccess rl___osPiGetAccess
#define __osPiRelAccess rl___osPiRelAccess

#include "common.h"
#include "PRinternal/piint.h"

#define CARTTEST3_ADDRESS 0xB0000454
#define CARTTEST3_EXPECTED 0x109082B

s32 osCartTest3_6105(u32 devAddr) {
    u32 data;

    __osPiGetAccess();
    WAIT_ON_IOBUSY(data);
    data = IO_READ(devAddr | CARTTEST3_ADDRESS);
    __osPiRelAccess();
    if (data != CARTTEST3_EXPECTED) {
        return FALSE;
    }
    return TRUE;
}
