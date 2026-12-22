#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"

/*
 * Collision polygon gathering for the track.
 *
 * World coordinates are whole units. Boxes hold six signed halfwords,
 * minimum XYZ then maximum XYZ. Leave reordering enabled. IDO fills the
 * delay slots and selects likely branches.
 *
 * Private contract between the three routines: the mask helpers write only
 * v0, v1, a1-a3, t0-t5 and at. trackMakePolylist keeps its cursors in a0,
 * t6, t7 and t9 across both calls.
 */

#define FAR             100000  /* Outside every track coordinate */
#define BOX_MARGIN      5       /* Slack added to the query and to each box */
#define ALWAYS_IGNORED  0x800
#define ALWAYS_IGNORED2 0x80
#define MAX_BLOCKS      10

/* TrackBoundingBox */
#define BOX_X1          0
#define BOX_Y1          2
#define BOX_Z1          4
#define BOX_X2          6
#define BOX_Y2          8
#define BOX_Z2          10
#define BOX_SIZE        12

/* Track */
#define TRACK_BLOCKS    0x04
#define TRACK_BOXES     0x08
#define TRACK_NUMBLOCKS 0x1A

/* Track block, LevelModelSegment in DKR */
#define BLOCK_BATCHES   0x0C
#define BLOCK_XZMASKS   0x10
#define BLOCK_YMASKS    0x14
#define BLOCK_FACETS    0x18
#define BLOCK_NUMBATCH  0x28
#define BLOCK_SIZE      0x48

/* Triangle batch. The following batch holds the end of the triangle range. */
#define BATCH_FACES     0x08
#define BATCH_FLAGS     0x0C
#define BATCH_SIZE      0x10

#define LEVEL_MAXPOLYS  0xEA
#define FACET_SHIFT     3

/* trackMakePolylist frame */
#define FRAME           0xC0
#define OUT_ARG4        0x10
#define SAVE_S0         0x14
#define SAVE_S1         0x18
#define SAVE_S2         0x1C
#define SAVE_S3         0x20
#define SAVE_S4         0x24
#define SAVE_S5         0x28
#define SAVE_S6         0x2C
#define SAVE_S7         0x30
#define SAVE_FP         0x34
#define SAVE_RA         0x38
#define XZ_MASKS        0x3C
#define BLOCKS          0x64
#define Y_MASKS         0x8C
#define QUERY_MIN       0x98
#define QUERY_MAX       0xA4
#define IGNORE_FLAGS    0xB0
#define FORCE_FLAGS     0xB4
#define IGNORE_OBJECT   0xB8

/* Raise hi and lower lo to include coord +/- radius (t6). */
#define INCLUDE(coord, lo, hi, lower, done) \
    add     t7, coord, t6;                  \
    ble     t7, hi, lower;                  \
    move    hi, t7;                         \
lower:                                      \
    sub     t7, coord, t6;                  \
    bge     t7, lo, done;                   \
    move    lo, t7;                         \
done:

#define ORDER(lo, hi, done) \
    bge     hi, lo, done;   \
    move    t0, lo;         \
    move    lo, hi;         \
    move    hi, t0;         \
done:

/* Skip a block when the query misses its enlarged box on one axis. */
#define REJECT_AXIS(near, far, lo, hi, reject) \
    lh      v0, far(a0);                       \
    lh      v1, near(a0);                      \
    addiu   v0, v0, BOX_MARGIN;                \
    addiu   v1, v1, -BOX_MARGIN;               \
    blt     v0, lo, reject;                    \
    bgt     v1, hi, reject

.text

/* s32 trackMakePolylist(s32 count, Vec3f *start, Vec3f *end, f32 *radius,
 *                       s32 ignoreFlags, s32 forceFlags, Object *ignore)
 */
    .globl  trackMakePolylist
    .ent    trackMakePolylist, 0
trackMakePolylist:
    .frame  sp, FRAME, ra
    lw      t9, 16(sp)
    lw      t8, 20(sp)
    lw      t7, 24(sp)
    add     sp, sp, -FRAME
    li      t0, FAR
    li      t1, -FAR
    or      t9, t9, ALWAYS_IGNORED
    or      t9, t9, ALWAYS_IGNORED2
    sw      s5, SAVE_S5(sp)
    sw      s4, SAVE_S4(sp)
    sw      s3, SAVE_S3(sp)
    sw      s2, SAVE_S2(sp)
    sw      s1, SAVE_S1(sp)
    sw      s0, SAVE_S0(sp)
    sw      t9, IGNORE_FLAGS(sp)
    sw      ra, SAVE_RA(sp)
    sw      fp, SAVE_FP(sp)
    sw      s7, SAVE_S7(sp)
    sw      s6, SAVE_S6(sp)
    move    s0, t0
    move    s3, t1
    move    s1, t0
    move    s4, t1
    move    s2, t0
    move    s5, t1
    sw      t8, FORCE_FLAGS(sp)
    sw      t7, IGNORE_OBJECT(sp)
    beqz    a0, polyQuery
    sll     t0, a0, 3
    sll     t1, a0, 2
    add     a0, t0, t1
    add     a0, a0, a1

polySweep:
    lwc1    $f0, 0(a1)
    lwc1    $f2, 4(a1)
    lwc1    $f4, 8(a1)
    lwc1    $f6, 0(a2)
    lwc1    $f8, 4(a2)
    lwc1    $f10, 8(a2)
    lwc1    $f12, 0(a3)
    trunc.w.s $f0, $f0
    trunc.w.s $f2, $f2
    trunc.w.s $f4, $f4
    trunc.w.s $f6, $f6
    trunc.w.s $f8, $f8
    trunc.w.s $f10, $f10
    trunc.w.s $f12, $f12
    mfc1    t0, $f0
    mfc1    t1, $f2
    mfc1    t2, $f4
    mfc1    t3, $f6
    mfc1    t4, $f8
    mfc1    t5, $f10
    mfc1    t6, $f12
    INCLUDE(t0, s0, s3, polyStartX, polyStartXDone)
    INCLUDE(t1, s1, s4, polyStartY, polyStartYDone)
    INCLUDE(t2, s2, s5, polyStartZ, polyStartZDone)
    INCLUDE(t3, s0, s3, polyEndX, polyEndXDone)
    INCLUDE(t4, s1, s4, polyEndY, polyEndYDone)
    INCLUDE(t5, s2, s5, polyEndZ, polyEndZDone)
    addiu   a1, a1, 12
    addiu   a2, a2, 12
    addiu   a3, a3, 4
    blt     a1, a0, polySweep

    ORDER(s0, s3, polyOrderedX)
    ORDER(s1, s4, polyOrderedY)
    ORDER(s2, s5, polyOrderedZ)
    li      t0, BOX_MARGIN
    sub     s0, s0, t0
    sub     s1, s1, t0
    sub     s2, s2, t0
    add     s3, s3, t0
    add     s4, s4, t0
    add     s5, s5, t0

polyQuery:
    lw      t7, IGNORE_OBJECT(sp)
    mtc1    s0, $f0
    mtc1    s1, $f2
    mtc1    s2, $f4
    mtc1    s3, $f6
    mtc1    s4, $f8
    mtc1    s5, $f10
    cvt.s.w $f0, $f0
    cvt.s.w $f2, $f2
    cvt.s.w $f4, $f4
    cvt.s.w $f6, $f6
    cvt.s.w $f8, $f8
    cvt.s.w $f10, $f10
    sw      t7, OUT_ARG4(sp)
    add     a0, sp, QUERY_MIN
    add     a1, sp, QUERY_MAX
    swc1    $f0, 0(a0)
    swc1    $f2, 4(a0)
    swc1    $f4, 8(a0)
    swc1    $f6, 0(a1)
    swc1    $f8, 4(a1)
    swc1    $f10, 8(a1)
    move    a2, t9
    move    a3, t8
    jal     hitMakePolylist

    lw      t0, track
    add     s6, sp, XZ_MASKS
    add     t9, sp, Y_MASKS
    add     s7, sp, BLOCKS
    move    fp, zero
    lh      t7, TRACK_NUMBLOCKS(t0)
    lw      a0, TRACK_BOXES(t0)
    lw      t6, TRACK_BLOCKS(t0)
    beqz    t7, polyBlocksDone
polyBlock:
    REJECT_AXIS(BOX_X1, BOX_X2, s0, s3, polyNextBlock)
    REJECT_AXIS(BOX_Y1, BOX_Y2, s1, s4, polyNextBlock)
    REJECT_AXIS(BOX_Z1, BOX_Z2, s2, s5, polyNextBlock)
    move    a1, s0
    move    a2, s2
    move    a3, s3
    sw      s5, OUT_ARG4(sp)
    jal     getXZCompareMask
    sw      v0, 0(s6)
    move    a1, s1
    move    a2, s4
    jal     getYCompareMask
    sb      v0, 0(t9)
    sw      t6, 0(s7)
    addiu   fp, fp, 1
    addiu   t9, t9, 1
    addiu   s6, s6, 4
    addiu   s7, s7, 4
    beq     fp, MAX_BLOCKS, polyBlocksDone
polyNextBlock:
    add     t7, t7, -1
    addiu   a0, a0, BOX_SIZE
    addiu   t6, t6, BLOCK_SIZE
    bnez    t7, polyBlock

polyBlocksDone:
    move    s3, zero
    beqz    fp, polyComplete
    lw      a0, level
    lw      s2, PLlist
    lw      ra, PLgrps
    lw      t8, PLpolys
    add     s6, sp, XZ_MASKS
    add     t9, sp, Y_MASKS
    add     s7, sp, BLOCKS
    lh      a0, LEVEL_MAXPOLYS(a0)

polyGather:
    lw      t7, 0(s7)
    lw      t6, 0(s6)
    lb      t4, 0(t9)
    lhu     s4, BLOCK_NUMBATCH(t7)
    and     t0, t7, 0x7FFFFFFF
    sw      t0, 0(s2)
    move    t2, zero
    addiu   s3, s3, 1
    addiu   s2, s2, 4
    addiu   t8, t8, 2
    addiu   ra, ra, 2
    lw      t5, BLOCK_BATCHES(t7)
    lw      s1, BLOCK_XZMASKS(t7)
    lw      t3, BLOCK_YMASKS(t7)
    lw      s0, BLOCK_FACETS(t7)
polyBatch:
    lw      t0, BATCH_FLAGS(t5)
    lw      t1, FORCE_FLAGS(sp)
    and     t1, t0, t1
    bnez    t1, polyUseBatch
    lw      t1, IGNORE_FLAGS(sp)
    and     t1, t0, t1
    bnez    t1, polyNextBatch
polyUseBatch:
    lhu     s5, BATCH_FACES(t5)
    addiu   t0, t5, BATCH_SIZE
    lhu     t1, BATCH_FACES(t0)
    sll     v0, s5, 2
    sll     t0, s5, FACET_SHIFT
    sll     t1, t1, 2
    add     a1, s1, t1
    add     a2, s1, v0
    add     a3, s0, t0
    add     v1, t3, s5
polyTriangle:
    lw      v0, 0(a2)
    and     v0, v0, t6
    and     t0, v0, 0xFFFF
    beqz    t0, polyNextTriangle
    li      t1, 0xFFFF0000
    and     t1, v0, t1
    beqz    t1, polyNextTriangle
    lb      v0, 0(v1)
    and     v0, v0, t4
    and     v0, v0, 0xFF
    beqz    v0, polyNextTriangle
    sw      a3, 0(s2)
    addiu   s3, s3, 1
    sh      t2, 0(ra)
    sh      s5, 0(t8)
    addiu   s2, s2, 4
    addiu   t8, t8, 2
    addiu   ra, ra, 2
    bge     s3, a0, polyFull
polyNextTriangle:
    addiu   a2, a2, 4
    addiu   s5, s5, 1
    addiu   v1, v1, 1
    addiu   a3, a3, 8
    bne     a2, a1, polyTriangle
polyNextBatch:
    addiu   t2, t2, 1
    addiu   t5, t5, BATCH_SIZE
    bne     s4, t2, polyBatch
    add     fp, fp, -1
    addiu   s6, s6, 4
    addiu   t9, t9, 1
    addiu   s7, s7, 4
    bnez    fp, polyGather
    j       polyComplete
polyFull:
    li      v0, 1
    j       polyReturn
polyComplete:
    move    v0, zero
polyReturn:
    lw      ra, SAVE_RA(sp)
    sw      s3, PLno
    lw      fp, SAVE_FP(sp)
    lw      s7, SAVE_S7(sp)
    lw      s6, SAVE_S6(sp)
    lw      s5, SAVE_S5(sp)
    lw      s4, SAVE_S4(sp)
    lw      s3, SAVE_S3(sp)
    lw      s2, SAVE_S2(sp)
    lw      s1, SAVE_S1(sp)
    lw      s0, SAVE_S0(sp)
    addiu   sp, sp, FRAME
    jr      ra
END(trackMakePolylist)

/* Clamp a query coordinate to one side of the box. */
#define AT_LEAST(value, limit, done) \
    bge     value, limit, done;      \
    move    value, limit;            \
done:

#define AT_MOST(value, limit, done) \
    ble     value, limit, done;     \
    move    value, limit;           \
done:

/* t2 = cell width, t0 and t4 = inclusive edges of the first cell. */
#define FIRST_CELL(first, last, shift) \
    sub     t2, last, first;           \
    sra     t2, t2, shift;             \
    addiu   t2, t2, 1;                 \
    add     t4, t2, first;             \
    move    t0, first

/* Set v1 in v0 when the cell touches lo..hi, then move one cell up. */
#define MARK_CELL(lo, hi, skip) \
    blt     t4, lo, skip;       \
    bgt     t0, hi, skip;       \
    or      v0, v0, v1;         \
skip:                           \
    sll     v1, v1, 1;          \
    add     t4, t4, t2;         \
    add     t0, t0, t2

/* s32 getXZCompareMask(TrackBoundingBox *box, s32 minX, s32 minZ, s32 maxX, s32 maxZ)
 * Bits 0-15 are sixteenths of the box along X, bits 16-31 along Z.
 */
LEAF(getXZCompareMask)
    move    v0, zero
    beqz    a0, xzDone
    lw      t5, 16(sp)
    lh      t0, BOX_X1(a0)
    lh      t1, BOX_Z1(a0)
    lh      t2, BOX_X2(a0)
    lh      t3, BOX_Z2(a0)
    AT_LEAST(a3, t0, xzMaxXLow)
    AT_LEAST(a1, t0, xzMinXLow)
    AT_LEAST(t5, t1, xzMaxZLow)
    AT_LEAST(a2, t1, xzMinZLow)
    AT_MOST(a3, t2, xzMaxXHigh)
    AT_MOST(a1, t2, xzMinXHigh)
    AT_MOST(t5, t3, xzMaxZHigh)
    AT_MOST(a2, t3, xzMinZHigh)
    sub     t2, t2, t0
    sra     t2, t2, 4
    addiu   t2, t2, 1
    li      v1, 1
    add     t4, t2, t0
xzNextX:
    MARK_CELL(a1, a3, xzSkipX)
    blt     v1, 0x10000, xzNextX
    FIRST_CELL(t1, t3, 4)
xzNextZ:
    MARK_CELL(a2, t5, xzSkipZ)
    bnez    v1, xzNextZ
xzDone:
    jr      ra
END(getXZCompareMask)

/* s32 getYCompareMask(TrackBoundingBox *box, s32 minY, s32 maxY)
 * Bits 0-7 are eighths of the box along Y.
 */
LEAF(getYCompareMask)
    move    v0, zero
    beqz    a0, yDone
    lh      t0, BOX_Y1(a0)
    lh      t1, BOX_Y2(a0)
    AT_LEAST(a2, t0, yMaxLow)
    AT_LEAST(a1, t0, yMinLow)
    AT_MOST(a2, t1, yMaxHigh)
    AT_MOST(a1, t1, yMinHigh)
    FIRST_CELL(t0, t1, 3)
    li      v1, 1
yNext:
    MARK_CELL(a1, a2, ySkip)
    blt     v1, 0x100, yNext
yDone:
    jr      ra
END(getYCompareMask)

/*
 * void trackLightAsm(Track *track, TrackLight *light, u8 *visibleSegments);
 *
 * Brighten the precalculated track vertices inside one spherical light.
 * Positions and radii are in world units. The light holds 32 RGB triples,
 * ordered from its outer edge to its centre. Each vertex channel becomes the
 * larger of its current value and the light's value, so lights never add up.
 *
 * The first pass collects the visible segments whose boxes touch the light's
 * cube. The second pass visits their vertices.
 *
 * This is a leaf with its own frame: saved registers start at 0(sp), followed
 * by the list. The list holds LIST_MAX segments and is NOT bounds checked.
 *
 * Leave reordering enabled. IDO fills the delay slots and selects likely
 * branches. Arithmetic uses odd single registers (FR = 1).
 */

/* Track */
#define TRACK_SEGMENTS      0x04
#define TRACK_NUM_SEGMENTS  0x1A

/* Track_Unk4, one segment of the track */
#define SEGMENT_VERTICES    0x00
#define SEGMENT_NUM_VERTS   0x24
#define SEGMENT_RELIT       0x32
#define SEGMENT_COLOURS     0x34
#define SEGMENT_SIZE        0x48

/* TrackSegmentColours: one dirty bit per vertex, lowest bit first */
#define COLOURS_DIRTY       0x04
#define DIRTY_SIZE          2
#define DIRTY_MASK          0xFFFF

/* TrackBoundingBox: s16 minimum[3], maximum[3] */
#define BOX_MIN             0
#define BOX_MAX             6
#define BOX_SIZE            12

/* Vertex: s16 position[3], u8 colour[3], u8 alpha */
#define VERTEX_RGB          6
#define VERTEX_SIZE         10

/* TrackLight */
#define LIGHT_POS           0x00
#define LIGHT_RADIUS        0x0C
#define LIGHT_RADIUS_SQ     0x14
#define LIGHT_INNER_SQ      0x18
#define LIGHT_FALLOFF       0x1C    /* 31.99 / (radius - inner radius) */
#define LIGHT_RAMP          0x20
#define RAMP_CENTRE         (31 * 3)

#define FRAME_SIZE          256
#define LIST                32
#define LIST_MAX            ((FRAME_SIZE - LIST) / 4)

/* Arguments, and values that last for the whole call */
#define track       a0
#define light       a1
#define visible     a2
#define ramp        v1
#define minX        s0
#define minY        s1
#define minZ        s2
#define extent      s3      /* radius, then diameter in the second pass */
#define segment     s6
#define listPtr     s7
#define listCount   t5
#define lightX      $f1
#define lightY      $f2
#define lightZ      $f3
#define radius      $f7
#define radiusSq    $f8
#define innerSq     $f9
#define falloff     $f10

/* First pass */
#define box         a3
#define boxesLeft   t4
#define maxX        t6
#define maxY        t7
#define maxZ        t8

/* Second pass */
#define dirtyPtr    a3
#define vertsLeft   t4
#define vertex      v0
#define dirty       t9
#define bit         s5
#define relit       s4
#define shade       t3
#define dist        $f11

#define EACH_SAVED(op)  \
    op  s0, 0(sp);      \
    op  s1, 4(sp);      \
    op  s2, 8(sp);      \
    op  s3, 12(sp);     \
    op  s4, 16(sp);     \
    op  s5, 20(sp);     \
    op  s6, 24(sp);     \
    op  s7, 28(sp)

/* Reject a box that ends before the light's cube, or starts after it. */
#define ENDS_BEFORE(axis, low, value)       \
    lh      value, BOX_MAX+2*axis(box);     \
    blt     value, low, nextBox

#define STARTS_AFTER(axis, high, value)     \
    lh      value, BOX_MIN+2*axis(box);     \
    bgt     value, high, nextBox

#define LOAD_RGB(r, g, b, offset, base)     \
    lbu     r, offset+0(base);              \
    lbu     g, offset+1(base);              \
    lbu     b, offset+2(base)

#define RAISE_CHANNEL(channel, old, new, done)  \
    bge     old, new, done;                     \
    sb      new, VERTEX_RGB+channel(vertex)

.text

LEAF(trackLightAsm)
    /* A light whose centre is black has no effect. No frame exists yet. */
    addiu   ramp, light, LIGHT_RAMP
    LOAD_RGB(t0, t1, t2, RAMP_CENTRE, ramp)
    bnez    t0, begin
    bnez    t1, begin
    bnez    t2, begin
    jr      ra

begin:
    addiu   sp, sp, -FRAME_SIZE
    EACH_SAVED(sw)

    /* Enclose the light in an integer cube, truncating toward zero. */
    lwc1    lightX, LIGHT_POS+0(light)
    lwc1    lightY, LIGHT_POS+4(light)
    lwc1    lightZ, LIGHT_POS+8(light)
    lwc1    radius, LIGHT_RADIUS(light)
    trunc.w.s $f0, radius
    trunc.w.s $f4, lightX
    trunc.w.s $f5, lightY
    trunc.w.s $f6, lightZ
    mfc1    extent, $f0
    mfc1    minX, $f4
    mfc1    minY, $f5
    mfc1    minZ, $f6
    add     maxX, minX, extent
    add     maxY, minY, extent
    add     maxZ, minZ, extent
    sub     minX, minX, extent
    sub     minY, minY, extent
    sub     minZ, minZ, extent

    lh      boxesLeft, TRACK_NUM_SEGMENTS(track)
    li      listCount, 0
    addiu   listPtr, sp, LIST
    lw      segment, TRACK_SEGMENTS(track)
    lw      box, TRACK_BOXES(track)
    beqz    boxesLeft, done

testBox:
    lb      t0, 0(visible)
    addiu   boxesLeft, boxesLeft, -1
    beqz    t0, nextBox
    ENDS_BEFORE(0, minX, t1)
    ENDS_BEFORE(1, minY, t2)
    ENDS_BEFORE(2, minZ, t3)
    STARTS_AFTER(0, maxX, t1)
    STARTS_AFTER(1, maxY, t2)
    STARTS_AFTER(2, maxZ, t3)
    sw      segment, 0(listPtr)
    addiu   listPtr, listPtr, 4
    addiu   listCount, listCount, 1
nextBox:
    addiu   box, box, BOX_SIZE
    addiu   segment, segment, SEGMENT_SIZE
    addiu   visible, visible, 1
    bnez    boxesLeft, testBox

    beqz    listCount, done
    lwc1    radiusSq, LIGHT_RADIUS_SQ(light)
    lwc1    innerSq, LIGHT_INNER_SQ(light)
    lwc1    falloff, LIGHT_FALLOFF(light)
    addiu   listPtr, sp, LIST
    sll     extent, extent, 1

lightSegment:
    lw      segment, 0(listPtr)
    addiu   listCount, listCount, -1
    li      relit, 0
    lw      t0, SEGMENT_COLOURS(segment)
    lh      vertsLeft, SEGMENT_NUM_VERTS(segment)
    li      bit, 1
    lw      dirtyPtr, COLOURS_DIRTY(t0)
    lw      vertex, SEGMENT_VERTICES(segment)
    lhu     dirty, 0(dirtyPtr)
    beqz    vertsLeft, nextSegment

lightVertex:
    lh      t6, 0(vertex)
    lh      t7, 2(vertex)
    lh      t8, 4(vertex)
    addiu   vertsLeft, vertsLeft, -1

    /* An unsigned compare tests both faces of the cube on each axis. */
    subu    t0, t6, minX
    subu    t1, t7, minY
    subu    t2, t8, minZ
    bgtu    t0, extent, nextVertex
    bgtu    t1, extent, nextVertex
    bgtu    t2, extent, nextVertex

    mtc1    t6, $f4
    mtc1    t7, $f5
    mtc1    t8, $f6
    cvt.s.w $f4, $f4
    cvt.s.w $f5, $f5
    cvt.s.w $f6, $f6
    sub.s   $f4, $f4, lightX
    sub.s   $f5, $f5, lightY
    sub.s   $f6, $f6, lightZ
    mul.s   $f4, $f4, $f4
    mul.s   $f5, $f5, $f5
    mul.s   $f6, $f6, $f6
    add.s   dist, $f4, $f5
    add.s   dist, dist, $f6
    c.lt.s  dist, radiusSq
    bc1f    nextVertex

    addiu   shade, ramp, RAMP_CENTRE
    li      relit, 1
    or      dirty, dirty, bit
    c.lt.s  dist, innerSq
    bc1t    fullShade

    /* Read the vertex colour while the square root is in progress. */
    sqrt.s  dist, dist
    LOAD_RGB(t6, t7, t8, VERTEX_RGB, vertex)
    sub.s   dist, radius, dist
    mul.s   dist, dist, falloff
    trunc.w.s $f0, dist
    mfc1    shade, $f0
    sll     t2, shade, 1
    addu    shade, shade, t2
    addu    shade, shade, ramp
    b       applyShade
fullShade:
    LOAD_RGB(t6, t7, t8, VERTEX_RGB, vertex)
applyShade:
    LOAD_RGB(t0, t1, t2, 0, shade)
    RAISE_CHANNEL(0, t6, t0, testGreen)
testGreen:
    RAISE_CHANNEL(1, t7, t1, testBlue)
testBlue:
    RAISE_CHANNEL(2, t8, t2, nextVertex)

nextVertex:
    sll     bit, bit, 1
    andi    bit, bit, DIRTY_MASK
    bnez    bit, sameWord
    /* The signed reload is harmless: only the low half is stored again. */
    sh      dirty, 0(dirtyPtr)
    lh      dirty, DIRTY_SIZE(dirtyPtr)
    addiu   dirtyPtr, dirtyPtr, DIRTY_SIZE
    li      bit, 1
sameWord:
    addiu   vertex, vertex, VERTEX_SIZE
    bnez    vertsLeft, lightVertex

    /* After a multiple of 16 vertices this rewrites the following halfword. */
    sh      dirty, 0(dirtyPtr)
    lbu     t0, SEGMENT_RELIT(segment)
    or      t0, t0, relit
    sb      t0, SEGMENT_RELIT(segment)
nextSegment:
    addiu   listPtr, listPtr, 4
    bnez    listCount, lightSegment

done:
    EACH_SAVED(lw)
    addiu   sp, sp, FRAME_SIZE
    jr      ra
END(trackLightAsm)
