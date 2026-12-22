// RunLink resolves these imports on load. Keep the original header prototypes.
#define securitybuffer rl_securitybuffer
#define __osSiGetAccess rl___osSiGetAccess
#define __osSiRelAccess rl___osSiRelAccess
#define __osSiRawStartDma rl___osSiRawStartDma
#define __osContLastCmd rl___osContLastCmd
#define osWritebackDCache rl_osWritebackDCache
#define osInvalDCache rl_osInvalDCache

#include "common.h"
#include "main.h"
#include "overlays/overlay45.h"
#include "PRinternal/controller.h"
#include "PRinternal/siint.h"

void osCic6105SendData(u8 *challenge, OSMesgQueue *mq) {
    u32 i;
    u8 *pifRam = securitybuffer;

    // Must be on one line to match
    // clang-format off
    for (i = 0; i < 46; i++) { pifRam[i] = CONT_CMD_NOP; }
    // clang-format on
    pifRam[46] = 15;
    pifRam[47] = 15;
    for (i = 0; i < 16; i++) {
        pifRam[48 + i] = challenge[i];
    }
    __osSiGetAccess();
    __osContLastCmd = CONT_CMD_END;
    osWritebackDCache(pifRam, 64);
    __osSiRawStartDma(OS_WRITE, pifRam);
    __osSiRelAccess();
}

void osCic6105StartGetData(OSMesgQueue *mq) {
    __osSiGetAccess();
    __osContLastCmd = CONT_CMD_END;
    osInvalDCache(securitybuffer, 64);
    __osSiRawStartDma(OS_READ, securitybuffer);
    __osSiRelAccess();
}

void osCic6105GetReadData(u8 *response) {
    u8 *pifRam = securitybuffer;
    u32 i;

    for (i = 0; i < 16; i++) {
        response[i] = pifRam[48 + i];
    }
}
