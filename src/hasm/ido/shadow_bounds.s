#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"

/*
 * These four projection helpers use single floats in adjacent registers.
 * Leave reordering enabled. IDO fills the delay slots and selects likely
 * branches. The two bounding-box routines require a nonempty point list.
 */

#define SHADOW_POINT_SIZE  16
#define SHADOW_EDGE_SIZE   32
#define EDGE_VERTICES      32
#define EDGES               4

/* X bounds in f0:f1, Z in f2:f3. Vec2f and ShadowPoint have different strides. */
#define SEED_BOUNDS(z)      \
    lwc1    $f0, 0(a1);     \
    lwc1    $f2, z(a1);     \
    mov.s   $f1, $f0;       \
    mov.s   $f3, $f2

#define EXPAND(lo, hi, component, upper, done) \
    c.lt.s  component, lo;                     \
    bc1f    upper;                             \
    mov.s   lo, component;                     \
    b       done;                              \
upper:                                         \
    c.le.s  component, hi;                     \
    bc1t    done;                              \
    mov.s   hi, component

#define NEXT_POINT(stride, z, done) \
    addiu   a0, a0, -1;             \
    beqz    a0, done;               \
    addiu   a1, a1, stride;         \
    lwc1    $f4, 0(a1);             \
    lwc1    $f5, z(a1)

.text

/* Compare inclusive XZ extents with the box in f12, f14, a2, a3. */
LEAF(shadowBoxPolyOverlap)
    lw      a0, 16(sp)
    lw      a1, 20(sp)
    mtc1    a2, $f13
    mtc1    a3, $f15
    SEED_BOUNDS(8)
    li      v0, 0
overlapNext:
    NEXT_POINT(SHADOW_POINT_SIZE, 8, overlapTest)
    EXPAND($f0, $f1, $f4, overlapMaxX, overlapZ)
overlapZ:
    EXPAND($f2, $f3, $f5, overlapMaxZ, overlapNext)
    b       overlapNext
overlapTest:
    c.le.s  $f12, $f1
    bc1f    overlapDone
    c.le.s  $f14, $f3
    bc1f    overlapDone
    c.lt.s  $f13, $f0
    bc1t    overlapDone
    c.lt.s  $f15, $f2
    bc1t    overlapDone
    li      v0, 1
overlapDone:
    jr      ra
END(shadowBoxPolyOverlap)

/* Write minX, minZ, maxX, maxZ through the final four arguments. */
LEAF(shadowBoundingBox)
    lw      t0, 16(sp)
    lw      t1, 20(sp)
    SEED_BOUNDS(4)
boundsNext:
    NEXT_POINT(8, 4, boundsDone)
    EXPAND($f0, $f1, $f4, boundsMaxX, boundsZ)
boundsZ:
    EXPAND($f2, $f3, $f5, boundsMaxZ, boundsNext)
    b       boundsNext
boundsDone:
    swc1    $f0, 0(a2)
    swc1    $f2, 0(a3)
    swc1    $f1, 0(t0)
    swc1    $f3, 0(t1)
    jr      ra
END(shadowBoundingBox)

/* Signed area relative to the directed edge (x0,z0) -> (x1,z1).
 * The object position stays in f0 and f1 throughout the three tests.
 */
#define EDGE_AREA(x0, z0, x1, z1, area, dz, dx, relz) \
    sub.s   area, $f0, x0;                             \
    sub.s   dz, z1, z0;                                \
    sub.s   dx, x1, x0;                                \
    sub.s   relz, $f1, z0;                             \
    mul.s   area, area, dz;                            \
    mul.s   dx, dx, relz;                              \
    sub.s   area, area, dx

#define NONNEGATIVE(area, flag, done) \
    li      flag, 0;                  \
    c.lt.s  area, $f16;               \
    bc1t    done;                     \
    li      flag, 1

/* Keep the highest plane under the object's XZ position. */
LEAF(shadowYHeight)
    lw      a2, 0(a0)
    lwc1    $f0, 12(a2)
    lwc1    $f1, 20(a2)
    lwc1    $f2, 0(a1)
    lwc1    $f3, 8(a1)
    addiu   a1, a1, SHADOW_POINT_SIZE
    lwc1    $f4, 0(a1)
    lwc1    $f5, 8(a1)
    addiu   a1, a1, SHADOW_POINT_SIZE
    lwc1    $f6, 0(a1)
    lwc1    $f7, 8(a1)
    EDGE_AREA($f2, $f3, $f4, $f5, $f8, $f9, $f10, $f11)
    EDGE_AREA($f4, $f5, $f6, $f7, $f12, $f13, $f14, $f15)
    mtc1    zero, $f16
    NONNEGATIVE($f8, t0, heightSecond)
heightSecond:
    NONNEGATIVE($f12, t1, heightCompare)
heightCompare:
    bne     t0, t1, heightDone
    EDGE_AREA($f6, $f7, $f2, $f3, $f8, $f9, $f10, $f11)
    lw      a2, 8(a0)
    NONNEGATIVE($f8, t0, heightThird)
heightThird:
    bne     t0, t1, heightDone
    /* y = -((A*x + C*z) + D) / B */
    lwc1    $f2, 0(a2)
    lwc1    $f3, 4(a2)
    lwc1    $f4, 8(a2)
    lwc1    $f5, 12(a2)
    lwc1    $f6, 24(a0)
    mul.s   $f2, $f2, $f0
    mul.s   $f4, $f4, $f1
    add.s   $f2, $f2, $f4
    add.s   $f2, $f2, $f5
    neg.s   $f2, $f2
    div.s   $f2, $f2, $f3
    c.lt.s  $f2, $f6
    bc1t    heightDone
    swc1    $f2, 24(a0)
heightDone:
    jr      ra
END(shadowYHeight)

/* The two projection loops add D before C*z, preserving single rounding. */
#define PROJECT_Y(vertex, stride, count, again) \
    lwc1    $f0, 0(vertex);                     \
    lwc1    $f1, 8(vertex);                     \
    lw      t0, 12(vertex);                     \
    lwc1    $f2, 0(t0);                         \
    lwc1    $f3, 4(t0);                         \
    lwc1    $f4, 8(t0);                         \
    lwc1    $f5, 12(t0);                        \
    mul.s   $f0, $f0, $f2;                      \
    mul.s   $f1, $f1, $f4;                      \
    add.s   $f0, $f0, $f5;                      \
    add.s   $f0, $f0, $f1;                      \
    neg.s   $f0, $f0;                           \
    div.s   $f0, $f0, $f3;                      \
    swc1    $f0, 4(vertex);                     \
    addiu   vertex, vertex, stride;             \
    addiu   count, count, -1;                  \
    bnez    count, again

LEAF(shadowMakeYs)
    beqz    a0, makeEdges
makeVertex:
    PROJECT_Y(a1, SHADOW_POINT_SIZE, a0, makeVertex)
makeEdges:
    li      t1, (EDGE_VERTICES * SHADOW_EDGE_SIZE)
    li      t2, EDGES
makeEdge:
    lw      t3, 0(a2)
    move    t4, a3
    addiu   a2, a2, 4
    addiu   t2, t2, -1
    beqz    t3, makeEdgeNext
makeEdgeVertex:
    PROJECT_Y(t4, SHADOW_EDGE_SIZE, t3, makeEdgeVertex)
makeEdgeNext:
    addu    a3, a3, t1
    bnez    t2, makeEdge
    jr      ra
END(shadowMakeYs)
