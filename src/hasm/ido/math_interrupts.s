#ifdef MODERN_CC
.set gp=64
#endif

#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"
#include "asm_macros.h"

.data

EXPORT(gIntDisFlag)
    .byte 0x00

EXPORT(rngSeed)
    .word 0x5141564D /* 'QAVM' */

/* Second copy retained at the original offset. */
EXPORT(gPrevRNGSeed)
    .word 0x5141564D /* 'QAVM' */

.text

LEAF(disableInterrupts)
    lb         t0, gIntDisFlag
    .set noreorder
    beqz       t0, .L80048E24
    .set reorder
    MFC0(      t0, C0_SR)
    and        t1, t0, -2
    MTC0(      t1, C0_SR)
    andi       v0, t0, 0x1
    NOP
    .L80048E24:
    jr         ra
END(disableInterrupts)

LEAF(enableInterrupts)
    lb         t0, gIntDisFlag
    .set noreorder
    beqz       t0, .L80048E4C
    .set reorder
    MFC0(      t0, C0_SR)
    or         t0, t0, a0
    MTC0(      t0, C0_SR)
    NOP
    NOP
    .L80048E4C:
    jr         ra
END(enableInterrupts)

LEAF(setIntDisFlag)
    sb         a0, gIntDisFlag
    jr         ra
END(setIntDisFlag)
