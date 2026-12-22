// RunLink resolves these imports on load. Keep the original header prototypes.
#define securitybuffer rl_securitybuffer
#define romCopy rl_romCopy

#include "common.h"
#include "main.h"
#include "pi.h"

#define CARTDMATEST3_ADDRESS 0xF80 // ROM offset inside the IPL3 boot code (0x40-0xFFF)
#define CARTDMATEST3_EXPECTED1 0x6E5F923A
#define CARTDMATEST3_EXPECTED2 0xFB0BE5F6

s32 osCartDmaTest3_6105(void) {
    if (securitybuffer != NULL) {
        romCopy(CARTDMATEST3_ADDRESS, securitybuffer, 16);
        if (((u32 *) securitybuffer)[0] == CARTDMATEST3_EXPECTED1 &&
            ((u32 *) securitybuffer)[1] == CARTDMATEST3_EXPECTED2) {
            return TRUE;
        }
    }
    return FALSE;
}
