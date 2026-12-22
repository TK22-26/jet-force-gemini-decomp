#ifdef MODERN_CC
.set gp=64
#endif

#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"
#include "asm_macros.h"

.text

LEAF(pointListRPY)
    addiu      sp, sp, -0x8
    sd         ra, 0x0(sp)
    blez       a0, .L80049A88
    move       t9, a0
    mtc1       zero, fv0
    lh         a0, 0x0(a1)
    jal        Sinf
    mov.s      ft0, fv0
    jal        Cosf
    mov.s      ft0f, fv0
    lh         a0, 0x2(a1)
    jal        Sinf
    mov.s      ft1, fv0
    jal        Cosf
    mov.s      ft1f, fv0
    lh         a0, 0x4(a1)
    jal        Sinf
    mov.s      ft2, fv0
    jal        Cosf
    mov.s      ft2f, fv0
    .L80049A00:
    lwc1       ft3, 0x0(a2)
    lwc1       ft3f, 0x4(a2)
    lwc1       fa0, 0x8(a2)
    addiu      t9, -1
    addiu      a2, 0xC
    mul.s      fa1, ft3, ft2f
    mul.s      fa1f, ft3f, ft2
    mul.s      ft4, ft3f, ft2f
    mul.s      ft4f, ft3, ft2
    sub.s      ft3, fa1, fa1f
    add.s      ft3f, ft4, ft4f
    mul.s      fa1, ft3f, ft1f
    mul.s      fa1f, fa0, ft1
    mul.s      ft4, fa0, ft1f
    mul.s      ft4f, ft3f, ft1
    sub.s      ft3f, fa1, fa1f
    mul.s      fa1, ft3, ft0f
    add.s      fa0, ft4, ft4f
    mul.s      fa1f, fa0, ft0
    mul.s      ft4, fa0, ft0f
    mul.s      ft4f, ft3, ft0
    add.s      ft3, fa1, fa1f
    sub.s      fa0, ft4, ft4f
    swc1       ft3, 0(a3)
    swc1       ft3f, 4(a3)
    swc1       fa0, 8(a3)
    addiu      a3, 0xC
    bnez       t9, .L80049A00
    .L80049A88:
    ld         ra, 0x0(sp)
    addiu      sp, sp, 0x8
    jr         ra
END(pointListRPY)

LEAF(splinePos)
    lwc1       ft3, 0x10(sp)
    mtc1       a2, ft4
    mtc1       a3, ft5
    li.s       fv0, -0.56
    li.s       fv0f, 1.44
    li.s       fv1, -1.44
    li.s       fv1f, 0.56
    li.s       ft0, 1.12
    li.s       ft0f, -2.44
    li.s       ft1, 1.88
    li.s       ft1f, -0.56
    li.s       ft2, -0.56
    li.s       ft2f, 0.56
    mul.s      ft3f, ft3, ft3
    mul.s      fv0, fa0
    mul.s      fv0f, fv0f, fa1
    mul.s      fv1, ft4
    mul.s      fv1f, ft5
    mul.s      ft0, fa0
    add.s      fv0, fv0f
    add.s      fv1, fv1f
    add.s      fv0, fv1
    mul.s      ft0f, fa1
    mul.s      ft1, ft4
    add.s      ft0, ft0f
    mul.s      ft1f, ft5
    mul.s      fa1f, ft3, ft3f
    mul.s      ft2, fa0
    add.s      ft1, ft1f
    add.s      ft0, ft1
    mul.s      ft2f, ft4
    add.s      ft2, ft2f
    mul.s      ft2, ft3
    mul.s      fa1f, fv0
    mul.s      ft3f, ft0
    add.s      fa1, ft2
    add.s      fa1f, ft3f
    add.s      fv0, fa1, fa1f
    jr         ra
END(splinePos)

LEAF(matrixScale)
    mtc1       a2, ft3
    lwc1       fv0, 0x0(a3)
    lwc1       fv0f, 0x4(a3)
    lwc1       fv1, 0x8(a3)
    lwc1       fv1f, 0x10(a3)
    lwc1       ft0, 0x14(a3)
    lwc1       ft0f, 0x18(a3)
    lwc1       ft1, 0x20(a3)
    lwc1       ft1f, 0x24(a3)
    lwc1       ft2, 0x28(a3)
    mul.s      fv0, fa0
    mul.s      fv0f, fa0
    mul.s      fv1, fa0
    mul.s      fv1f, fa1
    mul.s      ft0, fa1
    mul.s      ft0f, fa1
    mul.s      ft1, ft3
    mul.s      ft1f, ft3
    mul.s      ft2, ft3
    swc1       fv0, 0x0(a3)
    swc1       fv0f, 0x4(a3)
    swc1       fv1, 0x8(a3)
    swc1       fv1f, 0x10(a3)
    swc1       ft0, 0x14(a3)
    swc1       ft0f, 0x18(a3)
    swc1       ft1, 0x20(a3)
    swc1       ft1f, 0x24(a3)
    swc1       ft2, 0x28(a3)
    jr         ra
END(matrixScale)

LEAF(matrixTranslate)
    lwc1       fv0, 0x0(a3)
    lwc1       fv0f, 0x4(a3)
    lwc1       fv1, 0x8(a3)
    lwc1       fv1f, 0x10(a3)
    lwc1       ft0, 0x14(a3)
    lwc1       ft0f, 0x18(a3)
    lwc1       ft1, 0x20(a3)
    lwc1       ft1f, 0x24(a3)
    lwc1       ft2, 0x28(a3)
    lwc1       ft2f, 0x30(a3)
    lwc1       ft3, 0x34(a3)
    lwc1       ft3f, 0x38(a3)
    mtc1       a2, fa0f
    mul.s      fv0, fa0
    mul.s      fv1f, fa0
    mul.s      ft1, fa0
    mul.s      fv0f, fa1
    mul.s      ft0, fa1
    mul.s      ft1f, fa1
    mul.s      fv1, fa0f
    mul.s      ft0f, fa0f
    mul.s      ft2, fa0f
    add.s      fv0, fv1f
    add.s      fv0, ft1
    add.s      fv0, ft2f
    add.s      fv0f, ft0
    add.s      fv0f, ft1f
    add.s      fv0f, ft3
    add.s      fv1, ft0f
    add.s      fv1, ft2
    add.s      fv1, ft3f
    swc1       fv0, 0x30(a3)
    swc1       fv0f, 0x34(a3)
    swc1       fv1, 0x38(a3)
    jr         ra
END(matrixTranslate)

LEAF(matrixRoll)
    addiu      sp, sp, -0x8
    sd         ra, 0x0(sp)
    jal        Sinf
    mov.s      fv0f, fv0
    jal        Cosf
    lwc1       fv1, 0x0(a1)
    lwc1       fv1f, 0x4(a1)
    lwc1       ft0, 0x8(a1)
    lwc1       ft0f, 0x10(a1)
    lwc1       ft1, 0x14(a1)
    lwc1       ft1f, 0x18(a1)
    mul.s      ft2, fv1, fv0
    mul.s      ft2f, ft0f, fv0f
    mul.s      ft3, fv1f, fv0
    mul.s      ft3f, ft1, fv0f
    mul.s      fa0, ft0, fv0
    mul.s      fa0f, ft1f, fv0f
    add.s      ft3, ft3f
    mul.s      ft0f, fv0
    mul.s      fv1, fv0f
    add.s      fa0, fa0f
    mul.s      ft1, fv0
    mul.s      fv1f, fv0f
    mul.s      ft1f, fv0
    mul.s      ft0, fv0f
    add.s      ft2, ft2f
    sub.s      ft0f, fv1
    sub.s      ft1, fv1f
    sub.s      ft1f, ft0
    swc1       ft2, 0x0(a1)
    swc1       ft3, 0x4(a1)
    swc1       fa0, 0x8(a1)
    swc1       ft0f, 0x10(a1)
    swc1       ft1, 0x14(a1)
    swc1       ft1f, 0x18(a1)
    ld         ra, 0x0(sp)
    addiu      sp, sp, 0x8
    jr         ra
END(matrixRoll)

LEAF(matrixPitch)
    addiu      sp, sp, -0x8
    sd         ra, 0x0(sp)
    jal        Sinf
    mov.s      fv0f, fv0
    jal        Cosf
    lwc1       fv1, 0x10(a1)
    lwc1       ft0f, 0x20(a1)
    lwc1       fv1f, 0x14(a1)
    lwc1       ft0, 0x18(a1)
    lwc1       ft1, 0x24(a1)
    lwc1       ft1f, 0x28(a1)
    mul.s      ft2, fv1, fv0
    mul.s      ft2f, ft0f, fv0f
    mul.s      ft3, fv1f, fv0
    mul.s      ft3f, ft1, fv0f
    mul.s      fa0, ft0, fv0
    mul.s      fa0f, ft1f, fv0f
    add.s      ft3, ft3f
    mul.s      ft0f, fv0
    mul.s      fv1, fv0f
    add.s      fa0, fa0f
    mul.s      ft1, fv0
    mul.s      fv1f, fv0f
    mul.s      ft1f, fv0
    mul.s      ft0, fv0f
    add.s      ft2, ft2f
    sub.s      ft0f, fv1
    sub.s      ft1, fv1f
    sub.s      ft1f, ft0
    swc1       ft3, 0x14(a1)
    swc1       fa0, 0x18(a1)
    swc1       ft0f, 0x20(a1)
    swc1       ft1, 0x24(a1)
    swc1       ft2, 0x10(a1)
    swc1       ft1f, 0x28(a1)
    ld         ra, 0x0(sp)
    addiu      sp, sp, 0x8
    jr         ra
END(matrixPitch)

LEAF(matrixYaw)
    addiu      sp, sp, -0x8
    sd         ra, 0x0(sp)
    jal        Sinf
    mov.s      fv0f, fv0
    jal        Cosf
    lwc1       fv1, 0x0(a1)
    lwc1       fv1f, 0x4(a1)
    lwc1       ft0, 0x8(a1)
    lwc1       ft0f, 0x20(a1)
    lwc1       ft1, 0x24(a1)
    lwc1       ft1f, 0x28(a1)
    mul.s      ft2, fv1, fv0
    mul.s      ft2f, ft0f, fv0f
    mul.s      ft3, fv1f, fv0
    mul.s      ft3f, ft1, fv0f
    mul.s      fa0, ft0, fv0
    mul.s      fa0f, ft1f, fv0f
    sub.s      ft3, ft3f
    mul.s      ft0f, fv0
    mul.s      fv1, fv0f
    sub.s      fa0, fa0f
    mul.s      ft1, fv0
    mul.s      fv1f, fv0f
    mul.s      ft1f, fv0
    mul.s      ft0, fv0f
    sub.s      ft2, ft2f
    add.s      ft0f, fv1
    add.s      ft1, fv1f
    add.s      ft1f, ft0
    swc1       ft2, 0x0(a1)
    swc1       ft3, 0x4(a1)
    swc1       fa0, 0x8(a1)
    swc1       ft0f, 0x20(a1)
    swc1       ft1, 0x24(a1)
    swc1       ft1f, 0x28(a1)
    ld         ra, 0x0(sp)
    addiu      sp, sp, 0x8
    jr         ra
END(matrixYaw)
