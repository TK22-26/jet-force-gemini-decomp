#ifdef MODERN_CC
.set gp=64
#endif

#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"
#include "asm_macros.h"

.text

LEAF(Cosf)
    addiu      a0, a0, 0x4000
    /* Fall through */

XLEAF(Sinf)
    la         t2, D_800A7D94_A8994
    srl        t0, a0, 4
    andi       t1, a0, 0x4000
    andi       t0, 0x3FF
    beqz       t1, .L80049F64
    andi       t1, a0, 0xF
    beqz       t1, .L80049F60
    addiu      t0, 0x1
    .L80049F60:
    ori        t1, zero, 0x400
    sub        t0, t1, t0
    .L80049F64:
    sll        t0, 2
    addu       t2, t0
    andi       t1, a0, 0x8000
    lwc1       fv0, 0x0(t2)
    beqz       t1, .L80049F7C
    neg.s      fv0
    .L80049F7C:
    jr         ra
END(Cosf)
#ifdef MODERN_CC
.size Sinf, . - Sinf
#endif

/**
 * Computes the arctangent of y/x (atan2) and returns the angle in binary angle measurement (BAM).
 * BAM uses 16-bit unsigned values where 0x0000 = 0°, 0x4000 = 90°, 0x8000 = 180°, 0xC000 = 270°.
 * This function handles all quadrants correctly by examining the signs of both arguments.
 *
 * Official name: Arctanf
 * u16 Arctanf(f32 y, f32 x);
 *
 * Arguments:
 *   fa0 (a0) - y component
 *   fa1 (a1) - x component
 * Returns:
 *   v0 - angle in BAM format (0x0000 - 0xFFFF)
 */
LEAF(Arctanf)
    li         v0, 0              /* Initialize angle offset to 0 */
    mtc1       zero, fv0          /* Load 0.0 into floating point register */

    /* Check if y == 0 */
    c.eq.s     fa0, fv0
    bc1f       .y_not_zero

    /* Check if x == 0 (if both are zero, return 0) */
    c.eq.s     fa1, fv0
    bc1t       .return_angle

.y_not_zero:
    /* Check if y < 0 (y is negative) */
    c.lt.s     fa0, fv0
    bc1t       .y_negative

    /* y is positive, check if x < 0 (Quadrant II) */
    c.lt.s     fa1, fv0
    bc1f       .normalize_to_quadrant_i

    /* Quadrant II: y > 0, x < 0 */
    neg.s      fa1                /* Make x positive (absolute value) */
    li         v0, 0x4000         /* Base angle offset = 90° */
    j          .swap_xy           /* Swap to normalize for table lookup */

.y_negative:
    /* y is negative, make it positive (absolute value) */
    neg.s      fa0

    /* Check if x < 0 (Quadrant III) */
    c.lt.s     fa1, fv0
    bc1t       .quadrant_iii

    /* Quadrant IV: y < 0, x > 0 */
    li         v0, 0xC000         /* Base angle offset = 270° (-90°) */
.swap_xy:
    /* Swap x and y for table lookup optimization */
    mov.s      fa0f, fa0
    mov.s      fa0, fa1
    mov.s      fa1, fa0f
    b          .normalize_to_quadrant_i

.quadrant_iii:
    /* Quadrant III: y < 0, x < 0 */
    neg.s      fa1                /* Make x positive (absolute value) */
    li         v0, 0x8000         /* Base angle offset = 180° */

.normalize_to_quadrant_i:
    /* At this point, both values are positive */
    /* Compare y and x to determine lookup strategy */
    c.lt.s     fa0, fa1

    bc1f      .x_greater_than_y

    /* Case: y < x, compute atan(y/x) directly */
    div.s      ft3, fa0, fa1      /* ft3 = y / x */
    li.s       fv0f, 2048.0       /* Scale factor for table index */
    la         t0, gArcTanTable   /* Load arctangent lookup table address */
    mul.s      ft3, fv0f          /* Scale ratio to table range */
    cvt.w.s    ft3                /* Convert to integer */
    mfc1       t1, ft3            /* Move to CPU register */
    andi       t1, 0xFFE          /* Mask to even index (table is 16-bit halfwords) */
    add        t0, t1             /* Add offset to table base */
    lh         t0, 0x0(t0)        /* Load table value */
    addu       v0, t0             /* Add to angle offset */
    andi       v0, 0xFFFF         /* Mask to 16-bit */
    jr         ra

.x_greater_than_y:
    /* Case: y >= x, compute 90° - atan(x/y) for better precision */
    div.s      ft3, fa1, fa0      /* ft3 = x / y */
    li.s       fv0f, 2048.0       /* Scale factor for table index */
    la         t0, gArcTanTable   /* Load arctangent lookup table address */
    addiu      v0, 0x4000         /* Add 90° to offset */
    mul.s      ft3, fv0f          /* Scale ratio to table range */
    cvt.w.s    ft3                /* Convert to integer */
    mfc1       t1, ft3            /* Move to CPU register */
    andi       t1, 0xFFE          /* Mask to even index (table is 16-bit halfwords) */
    add        t0, t1             /* Add offset to table base */
    lh         t0, 0x0(t0)        /* Load table value */
    subu       v0, t0             /* Subtract table value from 90° + offset */
    andi       v0, 0xFFFF         /* Mask to 16-bit */

.return_angle:
    jr         ra
END(Arctanf)

/* Wrap a difference of signed 16-bit angles by one full revolution.
 * The two ties at +/-0x8000 are mapped to opposite endpoints. */
LEAF(mathDiffAngle)
    lui        t0, 1
    sub        v0, a1, a0
    bge        v0,  0x8000, .greater_than_8000
    blt        v0, -0x7FFF, .not_greater_than_minus_8000
    jr         ra     /* Return v0 as is */
    .greater_than_8000:
    sub        v0, t0
    jr         ra     /* Return v0 - 0x10000 */
    .not_greater_than_minus_8000:
    add        v0, t0
    jr         ra     /* Return v0 + 0x10000 */
END(mathDiffAngle)
