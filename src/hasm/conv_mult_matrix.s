.include "macro.inc"

.set noat
.set noreorder
.set fp=64
.text

/* camTick passes a list of { Matrix *mtx, s16 count } in a1. A nonpositive
 * count ends the list. a0 is unused. Convert each affine transform in place
 * from four rows of floats to the integer and fractional planes of Mtx.
 * All twelve inputs must be live before the first store.
 */
.equ MTX_SIZE, 64
.equ PLANE_SIZE, MTX_SIZE / 2
.equ MTX_INTEGER, -MTX_SIZE
.equ MTX_FRACTION, MTX_INTEGER + PLANE_SIZE
.equ FIXED_SCALE_HI, 0x4780  /* 65536.0f */

.macro load_component reg, row, col
    lwc1    \reg, (16 * \row + 4 * \col)($t3)
.endm

/* t3 has advanced to the following matrix by the time a result is ready. */
.macro store_component row, col
    sh      $t4, MTX_FRACTION + (8 * \row + 2 * \col)($t3)
    srl     $t4, $t4, 16
    sh      $t4, MTX_INTEGER + (8 * \row + 2 * \col)($t3)
.endm

/* Scale the following component while rounding this one in the current FCSR mode. */
.macro convert_component row, col, value, next
    cvt.w.s $f12, \value
    mul.s   \next, \next, $f13
    mfc1    $t4, $f12
    nop
    store_component \row, \col
.endm

glabel conv_mult_matrix
    lui     $at, FIXED_SCALE_HI
    mtc1    $at, $f13
    li      $t1, 1

alabel matrixConvertNextBatch
.next_batch:
    lh      $t0, 4($a1)
    blez    $t0, .done
     nop
    lw      $t3, 0($a1)
    sll     $t0, $t0, 6
    addu    $t0, $t0, $t3

.next_matrix:
    load_component $f0, 0, 0
    load_component $f1, 0, 1
    load_component $f2, 0, 2
    mul.s   $f0, $f0, $f13
    load_component $f3, 1, 0
    load_component $f6, 2, 0
    load_component $f4, 1, 1
    load_component $f5, 1, 2
    load_component $f7, 2, 1
    load_component $f8, 2, 2
    cvt.w.s $f12, $f0
    load_component $f9,  3, 0
    load_component $f10, 3, 1
    load_component $f11, 3, 2

    /* Fill the constant fourth column (0, 0, 0, 1) during the first row. */
    mul.s   $f1, $f1, $f13
    mfc1    $t4, $f12
    addiu   $t3, $t3, MTX_SIZE
    sh      $zero, MTX_FRACTION + 6($t3)
    store_component 0, 0

    cvt.w.s $f12, $f1
    sh      $zero, MTX_INTEGER + 6($t3)
    sh      $zero, MTX_FRACTION + 14($t3)
    sh      $zero, MTX_INTEGER + 14($t3)
    mul.s   $f2, $f2, $f13
    mfc1    $t4, $f12
    sh      $zero, MTX_FRACTION + 22($t3)
    sh      $zero, MTX_INTEGER + 22($t3)
    store_component 0, 1

    cvt.w.s $f12, $f2
    sh      $zero, MTX_FRACTION + 30($t3)
    sh      $t1, MTX_INTEGER + 30($t3)
    mul.s   $f3, $f3, $f13
    mfc1    $t4, $f12
    nop
    store_component 0, 2

    convert_component 1, 0, $f3, $f4
    convert_component 1, 1, $f4, $f5
    convert_component 1, 2, $f5, $f6
    convert_component 2, 0, $f6, $f7
    convert_component 2, 1, $f7, $f8
    convert_component 2, 2, $f8, $f9
    convert_component 3, 0, $f9, $f10

    /* Finish the translation row. The last integer halfword fills the branch slot. */
    cvt.w.s $f12, $f10
    mfc1    $t4, $f12
    mul.s   $f11, $f11, $f13
    store_component 3, 1

    cvt.w.s $f12, $f11
    mfc1    $t4, $f12
    nop
    sh      $t4, MTX_FRACTION + 28($t3)
    srl     $t4, $t4, 16
    bne     $t0, $t3, .next_matrix
     sh     $t4, MTX_INTEGER + 28($t3)

    j       .next_batch
     addiu  $a1, $a1, 8
.done:
    jr      $ra
     nop
endlabel conv_mult_matrix
