// RunLink resolves these imports on load. Keep the original header prototypes.
#define securitybuffer rl_securitybuffer
#define romCopy rl_romCopy

#include "common.h"
#include "main.h"
#include "overlays/overlay98.h"
#include "pi.h"

#define CARTDMATEST4_ADDRESS 0xDC0 // ROM offset inside the IPL3 boot code (0x40-0xFFF)
#define CARTDMATEST4_EXPECTED1 0xB06DA99E
#define CARTDMATEST4_EXPECTED2 0x5A0B4670

s32 osCartDmaTest4_6105(void) {
    if (securitybuffer != NULL) {
        romCopy(CARTDMATEST4_ADDRESS, securitybuffer, 16);
        if (((u32 *) securitybuffer)[0] == CARTDMATEST4_EXPECTED1 &&
            ((u32 *) securitybuffer)[1] == CARTDMATEST4_EXPECTED2) {
            return TRUE;
        }
    }
    return FALSE;
}
