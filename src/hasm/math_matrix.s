.include "macro.inc"

.set noat
.set noreorder
.set fp=64
.text

/* ObjectTransform offsets, shared by the forward and reverse transforms. */
.equ YAW,       0
.equ PITCH,     2
.equ ROLL,      4
.equ SCALE,     8
.equ POSITION, 12
.equ ONE_HI, 0x3F80

/* Sinf leaves the angle in a0. Cosf adds a quarter turn and enters Sinf.
 * Both leave the transform, destination and preceding pairs intact.
 */
.macro trig_pair field, sine, cosine
    jal     Sinf
     lh     $a0, \field($a2)
    jal     Cosf
     mov.s  \sine, $f0
    mov.s   \cosine, $f0
.endm

.macro read_transform
    addiu   $sp, $sp, -8
    sw      $ra, 4($sp)
    move    $a2, $a0
    trig_pair YAW,   $f2, $f3
    trig_pair PITCH, $f4, $f5
    trig_pair ROLL,  $f6, $f7
.endm

.macro finish_transform
    lw      $ra, 4($sp)
    addiu   $sp, $sp, 8
    jr      $ra
     nop
.endm

.macro put row, col, value
    swc1    \value, (16 * \row + 4 * \col)($a1)
.endm

.macro clear row, col
    sw      $zero, (16 * \row + 4 * \col)($a1)
.endm

.macro scale_axis component
    mul.s   \component, \component, $f19
.endm

/* Roll, pitch, yaw, then copy the translation to the last row.
 * The y column is (sin(roll) cos(pitch), cos(roll) cos(pitch), -sin(pitch)).
 * In the scaled variant each of the nine products is scaled once after
 * summation. The unscaled variant can write the y column earlier.
 */
.macro roll_pitch_yaw scaled, sy=$f2, cy=$f3, spitch=$f4, cp=$f5, sr=$f6, cr=$f7
    read_transform
    mul.s   $f8, \sr, \sy
    .if \scaled
        lwc1    $f19, SCALE($a2)
    .endif
    lui     $at, ONE_HI
    .if !\scaled
        clear 0, 3
    .endif
    mul.s   $f9, \sr, \cy
    .if \scaled
        clear 0, 3
    .endif
    clear 1, 3
    .if !\scaled
        clear 2, 3
    .endif
    mul.s   $f10, \sy, \cr
    .if \scaled
        clear 2, 3
    .endif
    clear 3, 0
    .if !\scaled
        clear 3, 1
    .endif
    mul.s   $f11, \cr, \cy
    .if \scaled
        clear 3, 1
    .endif
    clear 3, 2

    /* Retain a second copy of sr * sy for the diagonal in row 1. */
    mul.s   $f12, \sr, \sy
    nop
    mul.s   $f13, \sr, \cp
    nop
    mul.s   $f14, \cr, \cp
    nop
    mul.s   $f15, \sy, \cp
    neg.s   $f16, \spitch
    .if !\scaled
        put 0, 1, $f13
    .endif
    mul.s   $f17, \cp, \cy
    .if \scaled
        nop
    .else
        put 1, 1, $f14
        put 2, 1, $f16
    .endif
    mul.s   $f0, $f8, \spitch
    .if \scaled
        nop
    .else
        put 2, 0, $f15
    .endif
    mul.s   $f1, $f9, \spitch
    .if \scaled
        nop
    .else
        put 2, 2, $f17
    .endif
    mul.s   $f2, $f10, \spitch
    add.s   $f0, $f0, $f11
    mul.s   $f3, $f11, \spitch
    .if \scaled
        sub.s   $f1, $f1, $f10
        scale_axis $f0
        nop
        scale_axis $f13
        sub.s   $f2, $f2, $f9
        scale_axis $f1
        put 0, 0, $f0
        add.s   $f3, $f3, $f12
        mtc1    $at, $f4
        put 0, 1, $f13
        scale_axis $f2
        put 0, 2, $f1
        scale_axis $f14
        nop
        scale_axis $f3
        put 1, 0, $f2
        scale_axis $f15
        put 1, 1, $f14
        put 1, 2, $f3
        put 3, 3, $f4
        scale_axis $f16
        put 2, 0, $f15
        scale_axis $f17
        put 2, 1, $f16
        put 2, 2, $f17
    .else
        put 0, 0, $f0
        sub.s   $f1, $f1, $f10
        sub.s   $f2, $f2, $f9
        put 0, 2, $f1
        add.s   $f3, $f3, $f12
        mtc1    $at, $f4
        put 1, 0, $f2
        put 1, 2, $f3
        put 3, 3, $f4
    .endif
    .irp col, 0, 1, 2
        lw  $t0, POSITION + 4 * \col($a2)
        sw  $t0, 48 + 4 * \col($a1)
    .endr
    finish_transform
.endm

glabel matrix_SCL_RPY_XYZ
    roll_pitch_yaw 1
endlabel matrix_SCL_RPY_XYZ

glabel matrix_RPY_XYZ
    roll_pitch_yaw 0
endlabel matrix_RPY_XYZ

/* Translate before rotation by dotting the position with each basis column. */
.macro translate_column col, x, y, z
    mul.s   $f0, $f5, \x
    nop
    mul.s   $f1, $f6, \y
    add.s   $f0, $f0, $f1
    mul.s   $f1, $f7, \z
    add.s   $f0, $f0, $f1
    put 3, \col, $f0
.endm

/* In the opposite order the middle row is
 * (-cos(pitch) sin(roll), cos(pitch) cos(roll), sin(pitch)).
 * f14 and f15 hold the shared products containing sin(pitch).
 */
.macro yaw_pitch_roll scaled, sy=$f2, cy=$f3, spitch=$f4, cp=$f5, sr=$f6, cr=$f7
    read_transform
    mul.s   $f8, \cy, \cr
    lui     $at, ONE_HI
    .if !\scaled
        clear 0, 3
    .endif
    mul.s   $f9, \cy, \sr
    .if \scaled
        nop
    .else
        clear 1, 3
        clear 2, 3
    .endif
    mul.s   $f10, \cp, \cr
    nop
    mul.s   $f11, \sy, \cr
    nop
    mul.s   $f12, \sy, \sr
    nop
    mul.s   $f13, \cy, \cp
    nop
    mul.s   $f14, \sy, \spitch
    nop
    mul.s   $f15, \cy, \spitch
    neg.s   $f16, \cp
    mul.s   $f17, \sy, $f16
    nop
    mul.s   $f18, $f16, \sr
    .if \scaled
        lwc1    $f19, SCALE($a2)
        clear 0, 3
    .else
        nop
    .endif
    mul.s   $f0, $f14, \sr
    .if \scaled
        clear 1, 3
        clear 2, 3
    .else
        put 0, 2, $f17
    .endif
    mul.s   $f1, $f14, \cr
    .if \scaled
        nop
    .else
        put 1, 0, $f18
    .endif
    mul.s   $f2, $f15, \sr
    sub.s   $f8, $f8, $f0
    mul.s   $f3, $f15, \cr
    .if \scaled
        add.s   $f9, $f9, $f1
        scale_axis $f8
        mtc1    $at, $f1
        add.s   $f11, $f11, $f2
        put 3, 3, $f1
        sub.s   $f12, $f12, $f3
        scale_axis $f9
        put 0, 0, $f8
        scale_axis $f17
        put 0, 1, $f9
        scale_axis $f18
        put 0, 2, $f17
        scale_axis $f10
        put 1, 0, $f18
        scale_axis \spitch
        nop
        scale_axis $f11
        put 1, 1, $f10
        put 1, 2, \spitch
        scale_axis $f12
        put 2, 0, $f11
        scale_axis $f13
    .else
        put 0, 0, $f8
        add.s   $f11, $f11, $f2
        put 1, 2, \spitch
        add.s   $f9, $f9, $f1
        mtc1    $at, $f1
        put 2, 0, $f11
        sub.s   $f12, $f12, $f3
        put 0, 1, $f9
        put 1, 1, $f10
        put 3, 3, $f1
    .endif
    put 2, 1, $f12
    put 2, 2, $f13

    lwc1    $f5, POSITION($a2)
    lwc1    $f6, POSITION + 4($a2)
    lwc1    $f7, POSITION + 8($a2)
    translate_column 0, $f8,  $f18, $f11
    translate_column 1, $f9,  $f10, $f12
    translate_column 2, $f17, $f4,  $f13
    finish_transform
.endm

glabel matrix_XYZ_YPR_SCL
    yaw_pitch_roll 1
endlabel matrix_XYZ_YPR_SCL

glabel matrix_XYZ_YPR
    yaw_pitch_roll 0
endlabel matrix_XYZ_YPR

/* Multiply the four rows at a0 by the vector at a1. Retain the vector
 * across all rows, so a1 and a2 may refer to the same four floats.
 */
.macro project_row row
    .if \row == 0
        lwc1    $f4, 0($a1)
    .endif
    lwc1    $f8, (16 * \row)($a0)
    .if \row == 0
        lwc1    $f5, 4($a1)
    .endif
    lwc1    $f9, (16 * \row + 4)($a0)
    .if \row == 0
        mul.s   $f16, $f4, $f8
        lwc1    $f6, 8($a1)
    .endif
    lwc1    $f10, (16 * \row + 8)($a0)
    .if \row == 0
        mul.s   $f17, $f5, $f9
        lwc1    $f7, 12($a1)
    .else
        mul.s   $f16, $f4, $f8
    .endif
    lwc1    $f11, (16 * \row + 12)($a0)
    .if \row != 0
        mul.s   $f17, $f5, $f9
    .endif
    add.s   $f18, $f16, $f17
    mul.s   $f16, $f6, $f10
    add.s   $f18, $f18, $f16
    mul.s   $f16, $f7, $f11
    add.s   $f18, $f18, $f16
    .if \row == 3
        jr      $ra
    .endif
    swc1    $f18, (4 * \row)($a2)
.endm

glabel matrixTransposeVectorMultiply
    .irp row, 0, 1, 2, 3
        project_row \row
    .endr
endlabel matrixTransposeVectorMultiply
