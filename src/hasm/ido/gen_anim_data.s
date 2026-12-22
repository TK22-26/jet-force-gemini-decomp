/*
 * Skeletal animation. Decode one or two packed key frames, apply the
 * caller's joint adjustments and build a matrix for every limb.
 *
 * u8 *gen_anim_data(Matrix **mtx, Matrix base, AnimState *anim,
 *                   ModelLimb *limbs, s32 limbCount, s16 *tiltList);
 *
 * On entry *mtx is the array to fill. On return it points past the last
 * matrix. The result is the table of per-joint actions. Its caller in
 * models.c ignores it.
 *
 * The routine is one body with two private subroutines embedded in it. The
 * single animation path and the shared finish lie after the subroutines:
 *
 *   gen_anim_data                 entry, two animation blend
 *   animComputeHalfAngleProducts  three angles to products of half-angle sines and cosines
 *   animDecodeKeyFrame            packed frame to angles, scales and a root position
 *   singlePose                    one animation, straight from Euler angles to matrices
 *   animBeginJointComposition     compose each joint with its parent
 *
 * The subroutines use the caller's saved registers and stack arguments and
 * return values in f6-f13, f18, f19 and f22-f24. They cannot be called from C.
 * All 32 single-precision registers are in use (Status.FR is set).
 *
 * The decoder is in program order and scheduled by the assembler. The rest
 * is scheduled by hand under noreorder. Indentation marks a delay slot.
 */
#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"
#include "asm_macros.h"

#define sineTable       D_800A7D94_A8994    /* quarter wave, 1025 floats */

#define jointMatrices   D_800A7980
#define matrixOut       D_800A7984
#define limbList        D_800A7988
#define jointAngles     D_800A798C
#define jointScales     D_800A7BCC
#define jointActions    D_800A7E0C

#define MAX_CHANNELS    288         /* 96 joints, three axes */

/* AnimState is ModelInstance_JFG from offset 0x20. Each pair is per animation. */
#define ANIM_FRAME_0    0x08
#define ANIM_FRAME_1    0x0C
#define ANIM_DATA_0     0x30
#define ANIM_DATA_1     0x34
#define ANIM_STRIDE_0   0x38        /* bytes to the next key frame, or 0 */
#define ANIM_STRIDE_1   0x3A
#define ANIM_BLEND      0x3E        /* weight of animation 1, of 1024 */
#define ANIM_TRACK_0    0x40
#define ANIM_TRACK_1    0x44

/* ModelLimb, 16 bytes */
#define LIMB_PARENT     0
#define LIMB_JOINT      1
#define LIMB_CHANNEL_0  2           /* row of jointAngles, per animation */
#define LIMB_CHANNEL_1  3
#define LIMB_X          4
#define LIMB_Y          8
#define LIMB_Z          12
#define LIMB_SIZE       16

/* Matrix rows, 64 bytes in all */
#define ROW0            0x00
#define ROW1            0x10
#define ROW2            0x20
#define ROW3            0x30

/* Two frames: integer registers, then the return address again and floats. */
#define INT_FRAME       0x28
#define FLOAT_FRAME     0x38
#define ARG_LIMB_COUNT  (INT_FRAME + FLOAT_FRAME + 0x10)
#define ARG_TILT_LIST   (INT_FRAME + FLOAT_FRAME + 0x14)

/* Upper halves of float constants */
#define F_1_1024        0x3A80
#define F_1_32768       0x3800
#define F_1             0x3F80
#define F_2             0x4000
#define F_30            0x41F0
#define F_1024          0x4480

/* A quarter turn is 1024 table steps, or 4096 bytes. */
#define QUARTER_STEPS   0x400
#define QUARTER_BYTES   0x1000
#define SINE_MASK       0xFFC

    .data

EXPORT(D_800A7980)                  /* jointMatrices */
    .word   0
EXPORT(D_800A7984)                  /* matrixOut */
    .word   0
EXPORT(D_800A7988)                  /* limbList */
    .word   0
EXPORT(D_800A798C)                  /* jointAngles */
    .half   0:MAX_CHANNELS
EXPORT(D_800A7BCC)                  /* jointScales, 0 is unscaled, 0x8000 is 1 */
    .half   0:MAX_CHANNELS
EXPORT(D_800A7E0C)                  /* jointActions, index of a handler */
    .byte   0:44
EXPORT(gen_anim_data_jump_table)
    .word   0
    .word   raiseJoint

/* An extra label inside hand-scheduled code. The assembler puts a nop before
 * .aent while noreorder is on. */
#define HAND_ENTRY(x)           \
    .set    reorder;            \
    XLEAF(x);                   \
    .set    noreorder

    .text

LEAF(gen_anim_data)
    .set    noreorder
    .set    noat
    lui     AT, %hi(matrixOut)
    sw      a0, %lo(matrixOut)(AT)
    lw      a0, 0(a0)
    addiu   sp, sp, -INT_FRAME
    sw      ra, 0x00(sp)
    sw      s0, 0x04(sp)
    sw      s1, 0x08(sp)
    sw      s2, 0x0C(sp)
    sw      s3, 0x10(sp)
    sw      s4, 0x14(sp)
    sw      s5, 0x18(sp)
    sw      s6, 0x1C(sp)
    sw      s7, 0x20(sp)
    addiu   sp, sp, -FLOAT_FRAME
    sw      a0, %lo(matrixOut - 4)(AT)  /* jointMatrices, through the same %hi */
    sw      ra, 0x00(sp)
    swc1    $f30, 0x2C(sp)
    lui     AT, %hi(limbList)
    swc1    $f20, 0x04(sp)
    swc1    $f21, 0x08(sp)
    swc1    $f22, 0x0C(sp)
    swc1    $f23, 0x10(sp)
    swc1    $f24, 0x14(sp)
    swc1    $f25, 0x18(sp)
    swc1    $f26, 0x1C(sp)
    swc1    $f27, 0x20(sp)
    swc1    $f28, 0x24(sp)
    swc1    $f29, 0x28(sp)
    swc1    $f31, 0x30(sp)
    sw      a3, %lo(limbList)(AT)
    mtc1    zero, $f30              /* 0.0 for the rest of the routine */

    /* Animation 0 goes to the start of the angle and scale tables. */
    lui     t1, %hi(jointScales)
    lui     t5, %hi(jointAngles)
    lw      a3, ANIM_TRACK_0(a2)
    addiu   t1, t1, %lo(jointScales)
    addiu   t5, t5, %lo(jointAngles)
    lw      t4, ANIM_DATA_0(a2)
    lh      s4, ANIM_STRIDE_0(a2)
    jal     animDecodeKeyFrame
     lwc1   $f4, ANIM_FRAME_0(a2)
    lh      t3, ANIM_BLEND(a2)
    blez    t3, singlePose
     nop

    /* Animation 1 follows on in both tables. Keep its start in f13 and f14. */
    mov.s   $f10, $f22
    mov.s   $f11, $f23
    mov.s   $f12, $f24
    mtc1    t5, $f13
    mtc1    t1, $f14
    lw      a3, ANIM_TRACK_1(a2)
    lw      t4, ANIM_DATA_1(a2)
    lh      s4, ANIM_STRIDE_1(a2)
    jal     animDecodeKeyFrame
     lwc1   $f4, ANIM_FRAME_1(a2)

    /* f28 is the weight of animation 1 and f27 that of animation 0.
     * root = root1 + (root0 - root1) * f27, completed after the scale loop. */
    lh      t6, ANIM_BLEND(a2)
    lui     AT, F_1024
    mfc1    s7, $f14                /* scales of animation 1 */
    mtc1    t6, $f20
    mfc1    t4, $f13                /* angles of animation 1 */
    sub.s   $f13, $f10, $f22
    lw      t1, ARG_LIMB_COUNT(sp)
    lui     t0, %hi(limbList)
    cvt.s.w $f20, $f20
    mtc1    AT, $f21
    lui     AT, F_1
    mtc1    AT, $f31
    lw      t0, %lo(limbList)(t0)
    sub.s   $f14, $f11, $f23
    lui     AT, F_2
    lui     s5, %hi(jointScales)
    div.s   $f28, $f20, $f21
    lui     t5, %hi(jointAngles)
    lui     s2, %hi(sineTable)
    sll     t2, t1, 4
    sub.s   $f15, $f12, $f24
    mtc1    AT, $f29
    addiu   s5, s5, %lo(jointScales)
    addiu   t5, t5, %lo(jointAngles)
    addiu   s2, s2, %lo(sineTable)
    addiu   t3, zero, SINE_MASK
    addiu   s6, zero, QUARTER_BYTES
    addu    s4, t2, t0              /* end of the limbs */
    sub.s   $f27, $f31, $f28
    mul.s   $f13, $f13, $f27
    nop
    mul.s   $f14, $f14, $f27
    nop
    mul.s   $f15, $f15, $f27
    nop

/* Blend each limb's three scales into the animation 0 entry. A zero scale
 * stands for one.
 *
 * Retail bug: the increment after the first load names the value (t2) and
 * not the pointer (s1). Every axis therefore reads animation 1's x scale,
 * two units too large. Preserve it, including the trapping add. */
blendLimbScales:
    lbu     t2, LIMB_CHANNEL_1(t0)
    sll     s1, t2, 1
    addu    s1, s1, t2
    sll     s1, s1, 1
    addu    s1, s1, s7
    lbu     t2, LIMB_CHANNEL_0(t0)
    sll     t7, t2, 1
    addu    t7, t7, t2
    sll     t7, t7, 1
    addu    s0, t7, s5
    addiu   t1, zero, 2
blendAxisScale:
    lhu     t2, 0(s1)
    bnez    t2, scaled1
     addi   t2, t2, 2
    ori     t2, t2, 0x8000
scaled1:
    lhu     t7, 0(s0)
    bnez    t7, scaled0
     addiu  s0, s0, 2
    ori     t7, t7, 0x8000
scaled0:
    subu    t2, t2, t7
    mult    t2, t6
    mflo    t2
    sra     t2, t2, 10
    addu    t2, t2, t7
    sh      t2, -2(s0)
    bnez    t1, blendAxisScale
     addiu  t1, t1, -1
    addiu   t0, t0, LIMB_SIZE
    bne     t0, s4, blendLimbScales
     nop

    add.s   $f22, $f13, $f22
    lui     t0, %hi(limbList)
    lui     s5, %hi(jointScales)
    lw      t1, ARG_LIMB_COUNT(sp)
    add.s   $f23, $f14, $f23
    lw      t0, %lo(limbList)(t0)
    addiu   s5, s5, %lo(jointScales)
    add.s   $f24, $f15, $f24

/* Gather the rotation components w, x and y. Its z is f16 - f17. */
#define QUATERNION(w, x, y)     \
    mul.s   $f14, $f7, $f18;    \
    add.s   w, $f10, $f11;      \
    mul.s   $f15, $f8, $f19;    \
    sub.s   x, $f12, $f13;      \
    mul.s   $f16, $f6, $f19;    \
    add.s   y, $f14, $f15;      \
    mul.s   $f17, $f9, $f18

/* Turn a nonzero scale in t2 into a factor in f0. f1 is 1/32768. */
#define ROW_FACTOR              \
    mtc1    t2, $f0;            \
    nop;                        \
    cvt.s.w $f0, $f0;           \
    mul.s   $f0, $f0, $f1

/* Scale a row and store two of its elements. The third store fills a slot. */
#define SCALE_ROW(row, a, b, c) \
    mul.s   a, a, $f0;          \
    nop;                        \
    swc1    a, row+0(t7);       \
    mul.s   b, b, $f0;          \
    swc1    b, row+4(t7);       \
    mul.s   c, c, $f0

/* Mix the two quaternions along the shorter arc and expand to a matrix. The
 * mixture is not normalized. */
blendLimb:
    lbu     s0, LIMB_CHANNEL_0(t0)
    sll     s1, s0, 1
    addu    s1, s1, s0
    sll     s1, s1, 1
    addu    t9, s5, s1              /* the blended scales */
    jal     animComputeHalfAngleProducts
     addu   s0, s1, t5
    lbu     s0, LIMB_CHANNEL_1(t0)
    sll     s1, s0, 1
    addu    s1, s1, s0
    sll     s1, s1, 1
    addu    s0, s1, t4
    QUATERNION($f20, $f21, $f25)
    jal     animComputeHalfAngleProducts
     sub.s  $f26, $f16, $f17
    QUATERNION($f4, $f5, $f6)
    sub.s   $f7, $f16, $f17

    /* f10 = dot(q0, q1), while q0 is weighted by f27 */
    mul.s   $f10, $f20, $f4
    nop
    mul.s   $f11, $f21, $f5
    nop
    mul.s   $f12, $f25, $f6
    add.s   $f10, $f10, $f11
    mul.s   $f13, $f26, $f7
    add.s   $f10, $f10, $f12
    mul.s   $f20, $f20, $f27
    add.s   $f10, $f10, $f13
    mul.s   $f21, $f21, $f27
    c.olt.s $f10, $f30
    mul.s   $f25, $f25, $f27
    bc1f    sameHemisphere
     nop
    sub.s   $f4, $f30, $f4
    sub.s   $f5, $f30, $f5
    sub.s   $f6, $f30, $f6
    sub.s   $f7, $f30, $f7
sameHemisphere:

    /* q = (w f10, x f11, y f12, z f13). f0, f1 and f2 are 2x, 2y and 2z. */
    mul.s   $f26, $f26, $f27
    nop
    mul.s   $f4, $f4, $f28
    lbu     s4, LIMB_JOINT(t0)
    mul.s   $f5, $f5, $f28
    add.s   $f10, $f20, $f4
    mul.s   $f6, $f6, $f28
    add.s   $f11, $f21, $f5
    mul.s   $f7, $f7, $f28
    add.s   $f12, $f25, $f6
    mul.s   $f0, $f11, $f29
    add.s   $f13, $f26, $f7
    mul.s   $f1, $f12, $f29
    sll     s4, s4, 6
    mul.s   $f2, $f13, $f29
    lui     t7, %hi(jointMatrices)
    lw      t7, %lo(jointMatrices)(t7)
    mul.s   $f3, $f10, $f0          /* 2wx */
    addu    t7, t7, s4
    mul.s   $f4, $f10, $f1          /* 2wy */
    lw      t6, LIMB_X(t0)
    mul.s   $f5, $f10, $f2          /* 2wz */
    lw      s0, LIMB_Y(t0)
    mul.s   $f6, $f11, $f0          /* 2xx */
    lw      s3, LIMB_Z(t0)
    mul.s   $f7, $f11, $f1          /* 2xy */
    nop
    mul.s   $f8, $f11, $f2          /* 2xz */
    add.s   $f20, $f7, $f5
    mul.s   $f17, $f13, $f2         /* 2zz */
    sub.s   $f21, $f8, $f4
    mul.s   $f15, $f12, $f1         /* 2yy */
    add.s   $f25, $f8, $f4
    mul.s   $f16, $f12, $f2         /* 2yz */
    add.s   $f19, $f15, $f17
    sub.s   $f19, $f31, $f19
    sub.s   $f26, $f16, $f3
    add.s   $f10, $f6, $f15
    sub.s   $f10, $f31, $f10
    add.s   $f4, $f16, $f3
    sub.s   $f2, $f7, $f5
    add.s   $f3, $f6, $f17
    sub.s   $f3, $f31, $f3

    /* Rows (f19 f20 f21), (f2 f3 f4), (f25 f26 f10), each with its own scale */
    lui     AT, F_1_32768
    mtc1    AT, $f1
    lhu     t2, 0(t9)
    bnez    t2, scaleRow0
     nop
    swc1    $f19, ROW0+0(t7)
    lhu     t2, 2(t9)
    swc1    $f20, ROW0+4(t7)
    bnez    t2, scaleRow1
     swc1   $f21, ROW0+8(t7)
storeRow1:
    swc1    $f2, ROW1+0(t7)
    lhu     t2, 4(t9)
    swc1    $f3, ROW1+4(t7)
    bnez    t2, scaleRow2
     swc1   $f4, ROW1+8(t7)
storeRow2:
    swc1    $f25, ROW2+0(t7)
    swc1    $f26, ROW2+4(t7)
    swc1    $f10, ROW2+8(t7)
HAND_ENTRY(animStoreBlendedJointOffset)
    addiu   t0, t0, LIMB_SIZE
    sw      t6, ROW3+0(t7)
    addiu   t1, t1, -1
    sw      s0, ROW3+4(t7)
    bnez    t1, blendLimb
     sw     s3, ROW3+8(t7)
    j       animBeginJointComposition
     nop

scaleRow0:
    ROW_FACTOR
    lhu     t2, 2(t9)
    SCALE_ROW(ROW0, $f19, $f20, $f21)
    beqz    t2, storeRow1
     swc1   $f21, ROW0+8(t7)
scaleRow1:
    ROW_FACTOR
    lhu     t2, 4(t9)
    SCALE_ROW(ROW1, $f2, $f3, $f4)
    beqz    t2, storeRow2
     swc1   $f4, ROW1+8(t7)
scaleRow2:
    ROW_FACTOR
    nop
    SCALE_ROW(ROW2, $f25, $f26, $f10)
    j       animStoreBlendedJointOffset
     swc1   $f10, ROW2+8(t7)

/*
 * s0 points to three s16 angles a, b and c. Take each as 0 to
 * 65535 and return, for the halves of the angles:
 *
 *   f6 = cos a cos b    f7 = cos a sin b    f8 = sin a cos b    f9 = sin a sin b
 *   f10 = f6 cos c      f11 = f9 sin c      f12 = f8 cos c      f13 = f7 sin c
 *   f18 = cos c         f19 = sin c
 *
 * In: s2 sine table, t3 SINE_MASK, s6 QUARTER_BYTES, f30 zero.
 * Uses t2, t6, t7 and s3.
 */

/* Table entries for an angle in t7, and for a quarter turn less that angle.
 * A negative angle is past half a turn, so its half is in quadrant 2. */
#define TABLE_OFFSET            \
    srl     t2, t7, 5;          \
    sll     t2, t2, 2;          \
    and     s3, t2, t3

#define HALF_SINCOS(sine, cosine, quadrant2, done) \
    bltz    t7, quadrant2;      \
     subu   s3, s6, s3;         \
    lwc1    sine, 0(t6);        \
    addu    t6, s3, s2;         \
    j       done;               \
     lwc1   cosine, 0(t6);      \
quadrant2:                      \
    lwc1    cosine, 0(t6);      \
    addu    t6, s3, s2;         \
    lwc1    sine, 0(t6);        \
    sub.s   cosine, $f30, cosine

HAND_ENTRY(animComputeHalfAngleProducts)
    lh      t7, 0(s0)
    TABLE_OFFSET
    addu    t6, s3, s2
    HALF_SINCOS($f1, $f0, halfA, animLookupSecondHalfAngle)
HAND_ENTRY(animLookupSecondHalfAngle)
    lh      t7, 2(s0)
    TABLE_OFFSET
    addu    t6, s3, s2
    HALF_SINCOS($f3, $f2, halfB, animLookupThirdHalfAngle)
HAND_ENTRY(animLookupThirdHalfAngle)
    lh      t7, 4(s0)
    mul.s   $f6, $f0, $f2
    srl     t2, t7, 5
    mul.s   $f7, $f0, $f3
    sll     t2, t2, 2
    mul.s   $f8, $f1, $f2
    and     s3, t2, t3
    mul.s   $f9, $f1, $f3
    addu    t6, s3, s2
    HALF_SINCOS($f19, $f18, halfC, animFinishHalfAngleProducts)
HAND_ENTRY(animFinishHalfAngleProducts)
    mul.s   $f10, $f6, $f18
    nop
    mul.s   $f11, $f9, $f19
    nop
    mul.s   $f12, $f8, $f18
    nop
    mul.s   $f13, $f7, $f19
    jr      ra
     nop
    .set    at
    .set    reorder

/*
 * animDecodeKeyFrame: interpolate between a key frame and its successor.
 *
 * In:  a3 track header       t4 key frame data, or null
 *      s4 bytes to the next  f4 frame number
 *      t5 angles to write    t1 scales to write
 * Out: f22, f23, f24 root position in 1/1024 units
 *      t5, t1 past the last angle and scale, but see tilt operation 4
 * Uses every other integer temporary and s0 to s7.
 *
 * The header is { s8 x; u8 rows; s8 y; u8 frames; s8 z; u8 stride; u8 xyBits;
 * u8 zBits }. The root coordinates are in units of two. One of the rows is the
 * root, so rows - 1 joints follow with three channels each. A channel has a u16:
 *
 *   0xFFE0  base angle
 *   0x0010  a scale follows: u8 base, then u8 with the bit count in 0x0F.
 *           The flag stays set in the angle that is written.
 *   0x000F  bits per key frame
 *
 * Key frames are packed bit strings, most significant bit first. Both are
 * read in step through 64-bit windows. A null t4 reads from jointAngles.
 */
#define key0        t4
#define key1        s4
#define window0     s3
#define window1     s7
#define bitsUsed    s2
#define fraction    t9              /* between key frames, of 1024 */
#define descriptor  t3
#define channels    t6
#define value0      s5
#define delta       t8

/* The top bits of each window */
#define PEEK(bits)                      \
    subu    t2, s6, bits;               \
    dsrl    value0, window0, t2;        \
    dsrl    delta, window1, t2

#define ADVANCE(bits)                   \
    dsll    window0, window0, bits;     \
    dsll    window1, window1, bits

/* Refill both windows if fewer than the requested bits are left. */
#define NEED(bits, ready)               \
    addu    bitsUsed, bitsUsed, bits;   \
    ble     bitsUsed, 64, ready;        \
    subu    bitsUsed, bitsUsed, bits;   \
    srl     window0, bitsUsed, 3;       \
    addu    key1, key1, window0;        \
    addu    key0, key0, window0;        \
    uld     window0, 0(key0);           \
    uld     window1, 0(key1);           \
    andi    bitsUsed, bitsUsed, 7;      \
    dsll    window0, window0, bitsUsed; \
    dsll    window1, window1, bitsUsed; \
    addu    bitsUsed, bitsUsed, bits

/* Read the value in key frame 0 and the scaled difference from key frame 1.
 * The scheduler breaks ties by source line, so the steps that follow this in
 * the root offsets have to stay on lines of their own. */
#define READ_DIFFERENCE(bits)           \
    PEEK(bits);                         \
    sub     delta, delta, value0;       \
    MULS(delta, delta, fraction)

XLEAF(animDecodeKeyFrame)
    bnez    key0, haveData
    la      key0, jointAngles
haveData:
    floor.w.s $f6, $f4
    lbu     channels, 1(a3)
    lbu     s1, 6(a3)
    cvt.s.w $f6, $f6
    addiu   channels, channels, -1
    sll     t7, channels, 1
    addu    channels, channels, t7
    lb      t7, 0(a3)
    addu    key1, key1, key0
    sub.s   $f4, $f4, $f6
    li.s    $f5, 1024.0
    uld     window0, 0(key0)
    uld     window1, 0(key1)
    mul.s   $f4, $f4, $f5
    move    t0, t5
    srl     s0, s1, 4
    addiu   descriptor, a3, 8
    li      s6, 64
    move    bitsUsed, zero
    sll     t7, t7, 11
    cvt.w.s $f4, $f4
    mfc1    fraction, $f4
    beqz    s0, rootX
    READ_DIFFERENCE(s0)
    sll     value0, value0, 10
    addu    value0, value0, delta
    addu    t7, t7, value0
    addu    bitsUsed, bitsUsed, s0
    ADVANCE(s0)
rootX:
    mtc1    t7, $f22
    lb      t7, 2(a3)
    andi    s0, s1, 0xF
    cvt.s.w $f22, $f22
    sll     t7, t7, 11
    beqz    s0, rootY
    READ_DIFFERENCE(s0)
    sll     value0, value0, 10
    addu    value0, value0, delta
    addu    t7, t7, value0
    addu    bitsUsed, bitsUsed, s0
    ADVANCE(s0)
rootY:
    lbu     s0, 7(a3)
    mtc1    t7, $f23
    lb      t7, 4(a3)
    andi    s0, s0, 0xF
    cvt.s.w $f23, $f23
    sll     t7, t7, 11
    beqz    s0, rootZ
    READ_DIFFERENCE(s0)
    sll     value0, value0, 10
    addu    value0, value0, delta
    addu    t7, t7, value0
    addu    bitsUsed, bitsUsed, s0
    ADVANCE(s0)
rootZ:
    mtc1    t7, $f24
    li      t7, 0xFFF0
    cvt.s.w $f24, $f24

nextChannel:
    lhu     s0, 0(descriptor)
    andi    s1, s0, 0xF
    and     s0, s0, t7
    beqz    s1, storeAngle
    NEED(s1, haveAngle)
haveAngle:
    /* Angles have 11 bits. Sign extend the difference to go the short way. */
    PEEK(s1)
    subu    delta, delta, value0
    sll     delta, delta, 21
    sra     delta, delta, 21
    MULS(delta, delta, fraction)
    sra     delta, delta, 10
    addu    value0, value0, delta
    sll     value0, value0, 5
    addu    s0, s0, value0
    ADVANCE(s1)
storeAngle:
    sh      s0, 0(t5)
    andi    s0, s0, 0x10
    bnez    s0, readScale
    addiu   channels, channels, -1
    sh      s0, 0(t1)               /* zero, for unscaled */
    addiu   t1, t1, 2
    addiu   t5, t5, 2
    addiu   descriptor, descriptor, 2
    bnez    channels, nextChannel

/*
 * Apply the tilt list to the new angles and scales. Each command is a u16
 * with an operation above a byte offset, then a u16 operand:
 *
 *   0  angle += operand            1  end
 *   2  angle = operand             3  angle[third u16] += angle * operand / 1024
 *   4  scale = operand             5  operand = angle, for the caller
 *
 * Angle offsets count from the angles just decoded, so a blended pose applies
 * them to both animations. Operation 4 counts from the start of jointScales.
 *
 * Retail bug: operation 4 forms that address in t1, the scale output pointer.
 * In a blended pose animation 1's scales are then written over animation 0's.
 */
XLEAF(animCheckJointAdjustments)
    lw      s3, ARG_TILT_LIST(sp)
    bnez    s3, animApplyJointAdjustment
    jr      ra

XLEAF(animApplyJointAdjustment)
    lhu     s0, 0(s3)
    lhu     s5, 2(s3)
    andi    t8, s0, 0xF000
    addiu   s3, s3, 4
    xor     s0, s0, t8
    bne     t8, 0x1000, tiltAdd
    jr      ra
tiltAdd:
    bnez    t8, tiltSet
    addu    s0, s0, t0
    lh      t8, 0(s0)
    add     s5, s5, t8
    sh      s5, 0(s0)
    j       animApplyJointAdjustment
tiltSet:
    bne     t8, 0x2000, tiltFollow
    addu    s0, s0, t0
    sh      s5, 0(s0)
    j       animApplyJointAdjustment
tiltFollow:
    bne     t8, 0x3000, tiltScale
    addu    s0, s0, t0
    lh      t8, 0(s0)
    lh      s0, 0(s3)
    addiu   s3, s3, 2
    mult    t8, s5
    addu    s0, s0, t0
    lh      t8, 0(s0)
    mflo    s5
    sra     s5, s5, 10
    add     s5, s5, t8
    sh      s5, 0(s0)
    j       animApplyJointAdjustment
tiltScale:
    bne     t8, 0x4000, tiltRead
    la      t1, jointScales
    addu    s0, s0, t1
    sh      s5, 0(s0)
    j       animApplyJointAdjustment
tiltRead:
    bne     t8, 0x5000, tiltDone
    addu    s0, s0, t0
    lh      t8, 0(s0)
    sh      t8, -2(s3)
    j       animApplyJointAdjustment
tiltDone:
    jr      ra

readScale:
    lbu     s1, 3(descriptor)
    lbu     s0, 2(descriptor)
    addiu   descriptor, descriptor, 4
    andi    s1, s1, 0xF
    addiu   t5, t5, 2
    sll     s0, s0, 8
    beqz    s1, storeScale
    NEED(s1, haveScale)
haveScale:
    READ_DIFFERENCE(s1)
    sll     value0, value0, 8
    srl     delta, delta, 2
    addu    value0, value0, delta
    addu    s0, s0, value0
    ADVANCE(s1)
storeScale:
    addiu   channels, channels, -1
    sh      s0, 0(t1)
    addiu   t1, t1, 2
    bnez    channels, nextChannel
    j       animCheckJointAdjustments

/*
 * One animation. For angles a, b and c the rows are
 *
 *   cos b cos c                       cos b sin c                       -sin b
 *   sin a cos c sin b - cos a sin c   sin a sin c sin b + cos a cos c   sin a cos b
 *   cos a cos c sin b + sin a sin c   cos a sin c sin b - sin a cos c   cos a cos b
 */

/* t2 is the angle in table steps. Set t7 to its quadrant and t2 to bytes. */
#define QUADRANT_SINCOS(sine, cosine, quadrant2, quadrant3, quadrant4, done) \
    beq     t7, s4, quadrant4;  \
     and    t4, t2, t3;         \
    beq     t7, s3, quadrant3;  \
     addu   t6, t4, t5;         \
    beq     t7, s2, quadrant2;  \
     subu   t4, s6, t4;         \
    lwc1    sine, 0(t6);        \
    addu    t6, t4, t5;         \
    j       done;               \
     lwc1   cosine, 0(t6);      \
quadrant2:                      \
    lwc1    cosine, 0(t6);      \
    addu    t6, t4, t5;         \
    lwc1    sine, 0(t6);        \
    j       done;               \
     sub.s  cosine, $f30, cosine; \
quadrant4:                      \
    addu    t6, t4, t5;         \
    lwc1    cosine, 0(t6);      \
    subu    t4, s6, t4;         \
    addu    t6, t4, t5;         \
    lwc1    sine, 0(t6);        \
    j       done;               \
     sub.s  sine, $f30, sine;   \
quadrant3:                      \
    lwc1    sine, 0(t6);        \
    subu    t4, s6, t4;         \
    addu    t6, t4, t5;         \
    lwc1    cosine, 0(t6);      \
    sub.s   sine, $f30, sine;   \
    sub.s   cosine, $f30, cosine

/* Turn a nonzero scale in t7 into a factor in f10. f21 is 1/32768. */
#define POSE_FACTOR             \
    mtc1    t7, $f10;           \
    nop;                        \
    cvt.s.w $f10, $f10;         \
    mul.s   $f10, $f10, $f21

    .set    noreorder
    .set    noat
singlePose:
    lui     t0, %hi(limbList)
    lw      t0, %lo(limbList)(t0)
    lui     a2, %hi(jointAngles)
    addiu   a2, a2, %lo(jointAngles)
    lui     a3, %hi(jointMatrices)
    lw      a3, %lo(jointMatrices)(a3)
    lw      s0, ARG_LIMB_COUNT(sp)
    sll     s0, s0, 4
    addu    s5, s0, t0              /* end of the limbs */
    addiu   s2, zero, QUARTER_STEPS
    sll     s3, s2, 1
    addu    s4, s2, s3
    lui     AT, F_1_32768
    mtc1    AT, $f21
    addiu   t3, zero, SINE_MASK
    addiu   s6, zero, QUARTER_BYTES
    lui     t5, %hi(sineTable)
    addiu   t5, t5, %lo(sineTable)
    lui     t8, %hi(jointScales)
    addiu   t8, t8, %lo(jointScales)

poseLimb:
    lbu     t7, LIMB_JOINT(t0)
    sll     t2, t7, 6
    lbu     t7, LIMB_CHANNEL_0(t0)
    addu    a0, t2, a3              /* the joint's matrix */
    sll     t1, t7, 1
    addu    t1, t1, t7
    sll     t1, t1, 1
    addu    s7, t8, t1              /* its scales */
    addu    t1, a2, t1              /* its angles */
    lhu     t2, 0(t1)
    srl     t2, t2, 4
    and     t7, t2, s4
    sll     t2, t2, 2
    QUADRANT_SINCOS($f1, $f0, poseA2, poseA3, poseA4, animLookupThirdJointAngle)
HAND_ENTRY(animLookupThirdJointAngle)
    lhu     t2, 4(t1)
    srl     t2, t2, 4
    and     t7, t2, s4
    sll     t2, t2, 2
    QUADRANT_SINCOS($f5, $f4, poseC2, poseC3, poseC4, animLookupSecondJointAngle)
HAND_ENTRY(animLookupSecondJointAngle)
    mul.s   $f6, $f1, $f5           /* sin a sin c */
    lhu     t2, 2(t1)
    mul.s   $f7, $f0, $f5           /* cos a sin c */
    lw      s0, LIMB_X(t0)
    srl     t2, t2, 4
    mul.s   $f8, $f1, $f4           /* sin a cos c */
    lw      s1, LIMB_Y(t0)
    and     t7, t2, s4
    sw      s0, ROW3+0(a0)
    mul.s   $f9, $f0, $f4           /* cos a cos c */
    lw      s0, LIMB_Z(t0)
    sll     t2, t2, 2
    QUADRANT_SINCOS($f3, $f2, poseB2, poseB3, poseB4, animBuildJointRotationRows)
HAND_ENTRY(animBuildJointRotationRows)
    mul.s   $f12, $f2, $f4
    sw      s0, ROW3+8(a0)
    addiu   t1, t1, 6
    lhu     t7, 0(s7)
    mul.s   $f13, $f2, $f5
    bnez    t7, scalePose0
     sw     s1, ROW3+4(a0)
    swc1    $f12, ROW0+0(a0)
    sub.s   $f14, $f30, $f3
    swc1    $f13, ROW0+4(a0)
finishPose0:
    mul.s   $f15, $f8, $f3
    swc1    $f14, ROW0+8(a0)
    sub.s   $f15, $f15, $f7
    lhu     t7, 2(s7)
    mul.s   $f16, $f6, $f3
    bnez    t7, scalePose1
     nop
    swc1    $f15, ROW1+0(a0)
    add.s   $f16, $f16, $f9
    mul.s   $f17, $f1, $f2
    swc1    $f16, ROW1+4(a0)
finishPose1:
    mul.s   $f18, $f9, $f3
    swc1    $f17, ROW1+8(a0)
    add.s   $f18, $f18, $f6
    lhu     t7, 4(s7)
    mul.s   $f19, $f7, $f3
    bnez    t7, scalePose2
     nop
    swc1    $f18, ROW2+0(a0)
    sub.s   $f19, $f19, $f8
    mul.s   $f20, $f0, $f2
    swc1    $f19, ROW2+4(a0)
    addiu   t0, t0, LIMB_SIZE
    bne     t0, s5, poseLimb
     swc1   $f20, ROW2+8(a0)
    j       animBeginJointComposition
     nop

/* The same rows with their scales. Each finishes the products in progress. */
scalePose0:
    POSE_FACTOR
    sub.s   $f14, $f30, $f3
    mul.s   $f12, $f12, $f10
    nop
    swc1    $f12, ROW0+0(a0)
    mul.s   $f13, $f13, $f10
    lhu     t7, 2(s7)
    mul.s   $f14, $f14, $f10
    beqz    t7, finishPose0
     swc1   $f13, ROW0+4(a0)
    mul.s   $f15, $f8, $f3
    swc1    $f14, ROW0+8(a0)
    sub.s   $f15, $f15, $f7
    mul.s   $f16, $f6, $f3
scalePose1:
    POSE_FACTOR
    add.s   $f16, $f16, $f9
    mul.s   $f15, $f15, $f10
    nop
    mul.s   $f17, $f1, $f2
    swc1    $f15, ROW1+0(a0)
    mul.s   $f16, $f16, $f10
    lhu     t7, 4(s7)
    mul.s   $f17, $f17, $f10
    beqz    t7, finishPose1
     swc1   $f16, ROW1+4(a0)
    mul.s   $f18, $f9, $f3
    swc1    $f17, ROW1+8(a0)
    add.s   $f18, $f18, $f6
    mul.s   $f19, $f7, $f3
scalePose2:
    POSE_FACTOR
    sub.s   $f19, $f19, $f8
    mul.s   $f18, $f18, $f10
    nop
    mul.s   $f20, $f0, $f2
    swc1    $f18, ROW2+0(a0)
    mul.s   $f19, $f19, $f10
    swc1    $f19, ROW2+4(a0)
    mul.s   $f20, $f20, $f10
    addiu   t0, t0, LIMB_SIZE
    bne     t0, s5, poseLimb
     swc1   $f20, ROW2+8(a0)

/*
 * Compose the joints. The limbs are ordered parent first. The first limb's
 * parent is the base matrix, moved by the root position in its own axes.
 *
 * The parent is in f0-f2, f3-f5, f6-f8 and f9-f11, by row. Each product is
 * left in f12-f23, so a limb whose parent is the preceding joint can move it
 * across without going to memory.
 */
HAND_ENTRY(animBeginJointComposition)
    lui     v0, %hi(jointActions)
    addiu   v0, v0, %lo(jointActions)
    or      v1, a1, zero
    or      s1, v0, zero
    lwc1    $f0, ROW0+0(v1)
    lui     s5, %hi(jointMatrices)
    lw      s5, %lo(jointMatrices)(s5)
    lwc1    $f1, ROW0+4(v1)
    lui     s0, %hi(limbList)
    lw      s0, %lo(limbList)(s0)
    lwc1    $f2, ROW0+8(v1)
    lwc1    $f3, ROW1+0(v1)
    lui     AT, F_1_1024
    mtc1    AT, $f12
    lwc1    $f4, ROW1+4(v1)
    mul.s   $f22, $f22, $f12
    lwc1    $f5, ROW1+8(v1)
    lwc1    $f6, ROW2+0(v1)
    mul.s   $f23, $f23, $f12
    lwc1    $f7, ROW2+4(v1)
    lwc1    $f8, ROW2+8(v1)
    mul.s   $f24, $f24, $f12
    lwc1    $f9, ROW3+0(v1)
    mul.s   $f12, $f22, $f0
    lwc1    $f10, ROW3+4(v1)
    mul.s   $f15, $f23, $f3
    lwc1    $f11, ROW3+8(v1)
    add.s   $f12, $f12, $f15
    lbu     s6, LIMB_JOINT(s0)      /* joint of the preceding product */
    mul.s   $f15, $f24, $f6
    lw      s2, ARG_LIMB_COUNT(sp)
    sll     s4, s2, 6
    addu    s4, s4, s5
    lui     s7, %hi(matrixOut)
    lw      s7, %lo(matrixOut)(s7)
    sw      s4, 0(s7)
    sll     s4, s6, 6
    addu    s7, s4, s5
    mul.s   $f13, $f22, $f1
    add.s   $f12, $f12, $f15
    mul.s   $f15, $f23, $f4
    add.s   $f9, $f9, $f12
    add.s   $f13, $f13, $f15
    mul.s   $f15, $f24, $f7
    lwc1    $f21, ROW0+0(s7)
    mul.s   $f14, $f22, $f2
    add.s   $f13, $f13, $f15
    mul.s   $f15, $f23, $f5
    lui     t1, %hi(jointScales)    /* not used */
    addiu   t1, t1, %lo(jointScales)
    add.s   $f14, $f14, $f15
    mul.s   $f15, $f24, $f8
    add.s   $f10, $f10, $f13
    add.s   $f14, $f14, $f15
    j       animMultiplyJointByParent
     add.s  $f11, $f11, $f14

HAND_ENTRY(animSelectParentMatrix)
    lbu     s3, LIMB_JOINT(s0)
    sll     s4, s3, 6
    addu    s7, s4, s5
    addu    s1, v0, s3
    lbu     s4, LIMB_PARENT(s0)
    beq     s4, s6, parentInRegisters
     or     s6, s3, zero
    lwc1    $f21, ROW0+0(s7)
    sll     v1, s4, 6
    addu    v1, v1, s5
    lwc1    $f0, ROW0+0(v1)
    lwc1    $f1, ROW0+4(v1)
    lwc1    $f2, ROW0+8(v1)
    lwc1    $f3, ROW1+0(v1)
    lwc1    $f4, ROW1+4(v1)
    lwc1    $f5, ROW1+8(v1)
    lwc1    $f6, ROW2+0(v1)
    lwc1    $f7, ROW2+4(v1)
    lwc1    $f8, ROW2+8(v1)
    lwc1    $f9, ROW3+0(v1)
    lwc1    $f10, ROW3+4(v1)
    j       animMultiplyJointByParent
     lwc1   $f11, ROW3+8(v1)
parentInRegisters:
    mov.s   $f0, $f12
    mov.s   $f1, $f13
    mov.s   $f2, $f14
    mov.s   $f3, $f15
    mov.s   $f4, $f16
    mov.s   $f5, $f17
    mov.s   $f6, $f18
    mov.s   $f7, $f19
    mov.s   $f8, $f20
    mov.s   $f9, $f21
    mov.s   $f10, $f22
    lwc1    $f21, ROW0+0(s7)
    mov.s   $f11, $f23

/* The x and y terms of a row (x, y, f30) while loading its z and the start
 * of the next row, leaving the first sum in outX. */
#define ROW_TERMS(row, x, y, next, nextX, nextY, outX) \
    mul.s   $f24, x, $f0;       \
    lwc1    $f30, row+8(s7);    \
    mul.s   $f26, x, $f1;       \
    lwc1    nextX, next+0(s7);  \
    mul.s   $f25, y, $f3;       \
    lwc1    nextY, next+4(s7);  \
    mul.s   $f27, y, $f4;       \
    add.s   outX, $f24, $f25;   \
    mul.s   $f24, $f30, $f6

/* Finish the second and third elements of a row. */
#define ROW_Y(y, outY)          \
    add.s   outY, $f25, $f26;   \
    mul.s   $f25, y, $f5;       \
    add.s   outY, outY, $f27

#define ROW_Z(outZ)             \
    add.s   outZ, $f24, $f25;   \
    mul.s   $f25, $f30, $f8;    \
    add.s   outZ, outZ, $f25

HAND_ENTRY(animMultiplyJointByParent)
    lwc1    $f22, ROW0+4(s7)
    ROW_TERMS(ROW0, $f21, $f22, ROW1, $f28, $f29, $f12)
    nop
    mul.s   $f25, $f30, $f7
    add.s   $f12, $f12, $f24
    mul.s   $f24, $f21, $f2
    swc1    $f12, ROW0+0(s7)
    ROW_Y($f22, $f13)
    ROW_Z($f14)
    swc1    $f13, ROW0+4(s7)

    ROW_TERMS(ROW1, $f28, $f29, ROW2, $f21, $f22, $f15)
    swc1    $f14, ROW0+8(s7)
    mul.s   $f25, $f30, $f7
    add.s   $f15, $f15, $f24
    mul.s   $f24, $f28, $f2
    swc1    $f15, ROW1+0(s7)
    ROW_Y($f29, $f16)
    ROW_Z($f17)
    swc1    $f16, ROW1+4(s7)

    ROW_TERMS(ROW2, $f21, $f22, ROW3, $f28, $f29, $f18)
    swc1    $f17, ROW1+8(s7)
    mul.s   $f25, $f30, $f7
    add.s   $f18, $f18, $f24
    mul.s   $f24, $f21, $f2
    ROW_Y($f22, $f19)
    swc1    $f18, ROW2+0(s7)
    ROW_Z($f20)
    swc1    $f19, ROW2+4(s7)

    /* The last row also adds the parent's position. */
    mul.s   $f24, $f28, $f0
    lwc1    $f30, ROW3+8(s7)
    mul.s   $f26, $f28, $f1
    add.s   $f24, $f24, $f9
    mul.s   $f25, $f29, $f3
    add.s   $f26, $f26, $f10
    mul.s   $f27, $f29, $f4
    add.s   $f21, $f24, $f25
    add.s   $f22, $f26, $f27
    mul.s   $f24, $f30, $f6
    swc1    $f20, ROW2+8(s7)
    mul.s   $f25, $f30, $f7
    add.s   $f21, $f21, $f24
    mul.s   $f24, $f28, $f2
    swc1    $f21, ROW3+0(s7)
    add.s   $f22, $f22, $f25
    add.s   $f24, $f24, $f11
    mul.s   $f25, $f29, $f5
    swc1    $f22, ROW3+4(s7)
    ROW_Z($f23)
    swc1    $f23, ROW3+8(s7)

    lbu     s3, 0(s1)
    addiu   s2, s2, -1
    bnez    s3, runAction
     sll    s3, s3, 2
HAND_ENTRY(animAdvanceJoint)
    bnez    s2, animSelectParentMatrix
     addiu  s0, s0, LIMB_SIZE

    lw      ra, 0x00(sp)
    lwc1    $f20, 0x04(sp)
    lwc1    $f21, 0x08(sp)
    lwc1    $f22, 0x0C(sp)
    lwc1    $f23, 0x10(sp)
    lwc1    $f24, 0x14(sp)
    lwc1    $f25, 0x18(sp)
    lwc1    $f26, 0x1C(sp)
    lwc1    $f27, 0x20(sp)
    lwc1    $f28, 0x24(sp)
    lwc1    $f29, 0x28(sp)
    lwc1    $f30, 0x2C(sp)
    lwc1    $f31, 0x30(sp)
    addiu   sp, sp, FLOAT_FRAME
    lw      ra, 0x00(sp)
    lw      s0, 0x04(sp)
    lw      s1, 0x08(sp)
    lw      s2, 0x0C(sp)
    lw      s3, 0x10(sp)
    lw      s4, 0x14(sp)
    lw      s5, 0x18(sp)
    lw      s6, 0x1C(sp)
    lw      s7, 0x20(sp)
    lui     v0, %hi(jointActions)
    addiu   sp, sp, INT_FRAME
    jr      ra
     addiu  v0, v0, %lo(jointActions)

/* Actions run on a joint's finished matrix and return to animAdvanceJoint.
 * Nothing in this file sets one. */
runAction:
    lui     s1, %hi(gen_anim_data_jump_table)
    addiu   s1, s1, %lo(gen_anim_data_jump_table)
    addu    s1, s1, s3
    lw      s1, 0(s1)
    jr      s1
     nop

/* Action 1: add 30 to y. */
raiseJoint:
    lui     AT, F_30
    lwc1    $f22, ROW3+4(s7)
    mtc1    AT, $f0
    nop
    add.s   $f22, $f22, $f0
    j       animAdvanceJoint
     swc1   $f22, ROW3+4(s7)
    .set    at
    .set    reorder
END(gen_anim_data)
