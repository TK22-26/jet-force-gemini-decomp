.include "macro.inc"

.set noat
.set noreorder
.set gp=64
.text

/* Vertex lighting for object models. lightObject selects one of three
 * routines from the number of active lights. lightMakeJointPositions has
 * already rotated each light into the space of every joint, giving signed
 * bytes (x, y, z) at directions[light][joint], where 127 is a unit vector.
 *
 * Face groups. Each starts with { u8 count, u8 joint } and a zero count
 * ends the stream. One record follows for each distinct normal:
 *
 *     bits 31-16  byte offset of the normal
 *     bits 15-12  number of extra vertices sharing the result
 *     bits 11-0   first vertex
 *     then one 12-bit vertex index per extra, padded to a whole byte
 *
 * Records are byte aligned, hence the unaligned loads. All the extra
 * indices are fetched as a single doubleword, which holds five at most.
 * The fetch always reads eight bytes, even past a shorter record.
 *
 * Normals are { s8 x, y, z; u8 red, green, blue }. The dot product of a
 * normal and a direction peaks at 127 * 127, just below 1 << 14.
 */
.equ MESH_NORMAL_COLOUR, 3
.equ MESH_VTX_COLOUR,    6   /* 10-byte vertex: s16 x, y, z; u8 r, g, b, a */
.equ MESH_GROUP_SIZE,    2
.equ MESH_RECORD_SIZE,   4
.equ MESH_INDEX_MASK,    0xFFF
.equ MESH_INDEX_BITS,    12
.equ MESH_EXTRA_MASK,    0xF
/* Bits in the record header, plus seven to round the size up to a byte. */
.equ MESH_RECORD_ROUND,  8 * MESH_RECORD_SIZE + 7

/* ObjectLightEntry. A dot product beyond the limit saturates at MAX. Below
 * it the level is MIN + ((dot * GAIN) >> 14). Facing away gives MIN. The
 * single-light routine scales at the limit itself and the others saturate,
 * which agree because LIMIT * GAIN is (MAX - MIN) << 14.
 */
.equ MESH_LIGHT_LIMIT, 0x0C
.equ MESH_LIGHT_GAIN,  0x10
.equ MESH_LIGHT_MAX,   0x15
.equ MESH_LIGHT_MIN,   0x17
.equ MESH_LIGHT_TABLE, 0x18       /* 128 RGBx colours, indexed by level / 2 */
.equ MESH_LIGHT_SIZE,  0x20
.equ MESH_LIGHT_DOT_SHIFT, 14
.equ MESH_LIGHT_TABLE_MASK, 0xFE

/* ra and every saved register go at the bottom of the frame. None of the
 * routines makes a call, so there is no outgoing argument area.
 */
.equ MESH_FRAME, 40
.equ MESH_ARGS,  MESH_FRAME + 16
.equ MESH_RA,    0
.equ MESH_S0,    4
.equ MESH_FP,    36

.macro mesh_save_s numbers:vararg
    .irp n, \numbers
        sw  $s\n, (MESH_S0 + 4 * \n)($sp)
    .endr
.endm

.macro mesh_return
    .irp n, 0, 1, 2, 3, 4, 5, 6, 7
        lw  $s\n, (MESH_S0 + 4 * \n)($sp)
    .endr
    lw      $fp, MESH_FP($sp)
    jr      $ra
     addiu  $sp, $sp, MESH_FRAME
.endm

/* sum += a * b. The caller leaves two instructions between the preceding
 * mflo and this multiply, as the VR4300 requires.
 */
.macro mesh_dot_add sum, a, b, product
    mult    \a, \b
    mflo    \product
    add     \sum, \sum, \product
.endm

/* Complete x*nx + y*ny + z*nz after the caller has started x*nx. */
.macro mesh_dot_finish sum, y, ny, z, nz
    mflo    \sum
    nop
    nop
    mesh_dot_add \sum, \y, \ny, \y
    nop
    mesh_dot_add \sum, \z, \nz, \z
.endm

/* Split a record into the first vertex address and the extra count. The
 * many-light routine doubles the index by addition, the others by a shift.
 */
.macro mesh_first_vertex record, vertex, extras, scratch, by_adding=0
    andi    \vertex, \record, MESH_INDEX_MASK
    sll     \scratch, \vertex, 3
    .if \by_adding
        addu    \vertex, \vertex, \vertex
    .else
        sll     \vertex, \vertex, 1
    .endif
    addu    \vertex, \vertex, \scratch
    srl     \extras, \record, MESH_INDEX_BITS
    addu    \vertex, \vertex, $a0
    andi    \extras, \extras, MESH_EXTRA_MASK
.endm

/* Fetch the packed indices and find the record size, (12n + 32 + 7) / 8. */
.macro mesh_fetch_extras indices, extras, size
    sll     \size, \extras, 1
    addu    \size, \size, \extras
    sll     \size, \size, 2
    ldl     \indices, MESH_RECORD_SIZE($a1)
    addiu   \size, \size, MESH_RECORD_ROUND
    srl     \size, \size, 3
    ldr     \indices, (MESH_RECORD_SIZE + 7)($a1)
.endm

/* Address the vertex named by the top 12 bits. Shifting right by 51 leaves
 * twice the index, so adding four times that gives the 10-byte stride.
 */
.macro mesh_next_vertex indices, vertex, scratch
    dsrl32  \vertex, \indices, (64 - MESH_INDEX_BITS - 1) - 32
    andi    \vertex, \vertex, MESH_INDEX_MASK << 1
    sll     \scratch, \vertex, 2
    addu    \vertex, \vertex, \scratch
    addu    \vertex, \vertex, $a0
.endm

/* void lightSingleLight(Vertex *a0, u8 *groups a1, ObjectLightEntry *a2,
 *                       s8 (*directions)[3] a3, u8 *normals)
 *
 * White light. The level multiplies the normal's colour and alpha becomes
 * 255. Red and blue share one multiply.
 *
 *   t0 min   t1 limit   t2 max   t3 gain   t4 directions   fp normals
 *   s3-s5 direction     t7 records left    v0 record, then extras left
 *   s0 level            s2 material, then the finished RGBA
 *   s6 00FF00FF   t5 FF00FF00   s7 0000FF00   a2 00FF0000
 */
glabel lightSingleLight
    addiu   $sp, $sp, -MESH_FRAME
    mesh_save_s 6
    sw      $ra, MESH_RA($sp)
    mesh_save_s 0, 1, 2, 3, 4, 5, 7
    sw      $fp, MESH_FP($sp)
    lbu     $t0, MESH_LIGHT_MIN($a2)
    lw      $t1, MESH_LIGHT_LIMIT($a2)
    lbu     $t2, MESH_LIGHT_MAX($a2)
    lw      $t3, MESH_LIGHT_GAIN($a2)
    lui     $s6, 0x00FF
    lui     $a2, 0x00FF
    ori     $s6, $s6, 0x00FF
    lw      $fp, MESH_ARGS($sp)
    move    $t4, $a3
    srl     $s7, $a2, 8
    sll     $t5, $s6, 8
    li      $t7, -1                 /* no group yet */

alabel lightSingleNextRecord
.Lsingle_next:
    blezl   $t7, .Lsingle_group
     lbu    $t7, 0($a1)

alabel lightSingleReadRecord
    ulw     $v0, 0($a1)
    addiu   $t7, $t7, -1
    srl     $v1, $v0, 16
    addu    $v1, $v1, $fp
    lb      $t9, 0($v1)
    lb      $s0, 1($v1)
    lb      $s1, 2($v1)
    mult    $s3, $t9
    ulw     $s2, (MESH_NORMAL_COLOUR - 1)($v1)      /* z, red, green, blue */
    mflo    $t9
    nop
    nop
    mesh_dot_add $t9, $s4, $s0, $s0
    move    $s0, $t0
    mesh_dot_add $t9, $s5, $s1, $s1
    bltz    $t9, .Lsingle_shade
     slt    $at, $t1, $t9
    bnez    $at, .Lsingle_shade
     move   $s0, $t2
    mult    $t9, $t3
    mflo    $s1
    sra     $s1, $s1, MESH_LIGHT_DOT_SHIFT
    add     $s0, $s1, $t0

.Lsingle_shade:
    and     $t9, $s2, $s6
    mult    $t9, $s0
    and     $s2, $s2, $s7
    mesh_first_vertex $v0, $t6, $v0, $v1
    mflo    $s1
    and     $s1, $s1, $t5           /* red and blue, now one byte higher */
    nop
    mult    $s2, $s0
    mflo    $s2
    and     $s2, $s2, $a2
    or      $s2, $s2, $s1
    ori     $s2, $s2, 0xFF
    swl     $s2, MESH_VTX_COLOUR($t6)
    bnez    $v0, .Lsingle_extras
     swr    $s2, (MESH_VTX_COLOUR + 3)($t6)
    j       lightSingleNextRecord
     addiu  $a1, $a1, MESH_RECORD_SIZE

.Lsingle_extras:
    sll     $v1, $v0, 2
    sub     $v1, $v1, $v0
    sll     $v1, $v1, 2
    addiu   $v1, $v1, MESH_RECORD_ROUND
    ldl     $t9, MESH_RECORD_SIZE($a1)
    srl     $v1, $v1, 3
    ldr     $t9, (MESH_RECORD_SIZE + 7)($a1)
.Lsingle_extra:
    mesh_next_vertex $t9, $t6, $s0
    swl     $s2, MESH_VTX_COLOUR($t6)
    addiu   $v0, $v0, -1
    swr     $s2, (MESH_VTX_COLOUR + 3)($t6)
    bnez    $v0, .Lsingle_extra
     dsll   $t9, $t9, MESH_INDEX_BITS
    bgtz    $t7, .Lsingle_next
     addu   $a1, $a1, $v1
    lbu     $t7, 0($a1)

.Lsingle_group:
    beql    $t7, $zero, .Lsingle_done
     lw     $ra, MESH_RA($sp)
    lbu     $t8, 1($a1)
    addiu   $a1, $a1, MESH_GROUP_SIZE
    move    $s3, $t8
    sll     $t8, $t8, 1
    addu    $t8, $t8, $s3
    addu    $t8, $t8, $t4
    lb      $s3, 0($t8)
    lb      $s4, 1($t8)
    j       lightSingleReadRecord
     lb     $s5, 2($t8)
    lw      $ra, MESH_RA($sp)
.Lsingle_done:
    mesh_return
endlabel lightSingleLight

/* Extract a signed direction component from a word holding x, y, z, unused. */
.macro mesh_component reg, packed, index
    .if \index
        sll     \reg, \packed, 8 * \index
        sra     \reg, \reg, 24
    .else
        sra     \reg, \packed, 24
    .endif
.endm

/* Choose MAX or the scaled dot product, given at = (dot < limit). range holds
 * MAX << 8 | MIN. The caller deals with a negative dot product.
 */
.macro mesh_pair_level dot, gain, range, level, done
    beqz    $at, \done
     srl    \level, \range, 8
    mult    \dot, \gain
    andi    $t2, \range, 0xFF
    mflo    \level
    sra     \level, \level, MESH_LIGHT_DOT_SHIFT
    add     \level, \level, $t2
\done:
.endm

/* Finish one channel and raise the next one to the first light's level.
 * The next material byte is fetched while this product is pending.
 */
.macro mesh_pair_channel value, material, next, next_material, offset, ready
    mult    \value, \material
    slt     $at, \next, $t0
    lbu     \next_material, (MESH_NORMAL_COLOUR + \offset)($t8)
    mflo    \value
    srl     \value, \value, 8
    beqz    $at, \ready
     nop
    move    \next, $t0
\ready:
.endm

/* The coloured routines store single bytes and preserve the vertex alpha. */
.macro mesh_store_red_green vertex, red, green
    sb      \red, MESH_VTX_COLOUR(\vertex)
    sb      \green, (MESH_VTX_COLOUR + 1)(\vertex)
.endm

/* void lightTwoLights(Vertex *a0, u8 *groups a1, s8 (*directions)[3] a2,
 *                     s32 joints a3, ObjectLightEntry *white,
 *                     ObjectLightEntry *coloured, u8 *normals)
 *
 * The brighter of the white level and the coloured table entry is chosen
 * for each channel, then multiplied by the normal's colour.
 *
 *   s0 / s4 packed directions   s1 / s5 max << 8 | min
 *   s2 / s6 limits              s3 / s7 gains
 *   fp colour table   v1 normals   v0 records left   a3 bytes per light
 *   t9 record, then indices     t0 white level, then extras left
 */
glabel lightTwoLights
    lw      $t0, 16($sp)
    lw      $t1, 20($sp)
    lw      $v1, 24($sp)
    addiu   $sp, $sp, -MESH_FRAME
    sw      $ra, MESH_RA($sp)
    mesh_save_s 0, 1, 2, 3, 4, 5, 6, 7
    sw      $fp, MESH_FP($sp)
    lbu     $t2, MESH_LIGHT_MAX($t0)
    lbu     $s1, MESH_LIGHT_MIN($t0)
    lbu     $t3, MESH_LIGHT_MAX($t1)
    lbu     $s5, MESH_LIGHT_MIN($t1)
    sll     $t2, $t2, 8
    or      $s1, $s1, $t2
    addu    $t2, $a3, $a3
    sll     $t3, $t3, 8
    li      $v0, -1                 /* no group yet */
    addu    $a3, $a3, $t2
    lw      $s2, MESH_LIGHT_LIMIT($t0)
    lw      $s3, MESH_LIGHT_GAIN($t0)
    lw      $s6, MESH_LIGHT_LIMIT($t1)
    lw      $s7, MESH_LIGHT_GAIN($t1)
    lw      $fp, MESH_LIGHT_TABLE($t1)
    or      $s5, $s5, $t3

alabel lightPairNextRecord
    blezl   $v0, .Lpair_group
     lbu    $v0, 0($a1)

.Lpair_record:
    ulw     $t9, 0($a1)
    mesh_component $t3, $s0, 0
    sll     $t4, $s0, 8             /* y, sign extended below */
    srl     $t8, $t9, 16
    addu    $t8, $t8, $v1
    lb      $t0, 0($t8)
    lb      $t1, 1($t8)
    sra     $t4, $t4, 24
    mult    $t3, $t0
    lb      $t2, 2($t8)
    mesh_component $t5, $s0, 2
    mesh_component $t6, $s4, 0
    mesh_component $t7, $s4, 1
    addiu   $v0, $v0, -1
    mesh_dot_finish $t3, $t4, $t1, $t5, $t2
    nop
    mult    $t6, $t0
    andi    $t0, $s1, 0xFF
    mflo    $t6
    nop
    nop
    mult    $t7, $t1
    mesh_component $t1, $s4, 2
    mflo    $t7
    add     $t6, $t6, $t7
    nop
    mesh_dot_add $t6, $t1, $t2, $t1

    bltz    $t3, .Lpair_white
     slt    $at, $t3, $s2
    mesh_pair_level $t3, $s3, $s1, $t0, .Lpair_white
    bltz    $t6, .Lpair_coloured
     andi   $t1, $s5, 0xFF
    slt     $at, $t6, $s6
    mesh_pair_level $t6, $s7, $s5, $t1, .Lpair_coloured

    andi    $t1, $t1, MESH_LIGHT_TABLE_MASK
    sll     $t1, $t1, 1
    addu    $t1, $t1, $fp
    lbu     $t3, 0($t1)
    lbu     $t4, 1($t1)
    lbu     $t5, 2($t1)
    slt     $at, $t3, $t0
    beqz    $at, .Lpair_red
     lbu    $t6, MESH_NORMAL_COLOUR($t8)
    move    $t3, $t0
.Lpair_red:
    mesh_pair_channel $t3, $t6, $t4, $t7, 1, .Lpair_green
    mesh_pair_channel $t4, $t7, $t5, $t8, 2, .Lpair_blue
    mult    $t5, $t8
    mesh_first_vertex $t9, $t1, $t0, $t2
    mesh_store_red_green $t1, $t3, $t4
    mflo    $t5
    srl     $t5, $t5, 8
    bnez    $t0, .Lpair_extras
     sb     $t5, (MESH_VTX_COLOUR + 2)($t1)
    j       lightPairNextRecord
     addiu  $a1, $a1, MESH_RECORD_SIZE

.Lpair_extras:
    mesh_fetch_extras $t9, $t0, $t6
.Lpair_extra:
    mesh_next_vertex $t9, $t1, $t2
    addiu   $t0, $t0, -1
    dsll    $t9, $t9, MESH_INDEX_BITS
    mesh_store_red_green $t1, $t3, $t4
    bnez    $t0, .Lpair_extra
     sb     $t5, (MESH_VTX_COLOUR + 2)($t1)
    bnez    $v0, .Lpair_record
     addu   $a1, $a1, $t6
    lbu     $v0, 0($a1)

.Lpair_group:
    beql    $v0, $zero, .Lpair_done
     lw     $ra, MESH_RA($sp)
    lbu     $t1, 1($a1)
    addiu   $a1, $a1, MESH_GROUP_SIZE
    addu    $t2, $t1, $t1
    addu    $t1, $t1, $t2
    addu    $t1, $t1, $a2
    ulw     $s0, 0($t1)
    addu    $t1, $t1, $a3
    lwl     $s4, 0($t1)
    b       .Lpair_record
     lwr    $s4, 3($t1)
    lw      $ra, MESH_RA($sp)
.Lpair_done:
    mesh_return
endlabel lightTwoLights

/* Leave the level for the light at s7 in level, which already holds MIN.
 * finish is the first instruction after the choice. Copies in the likely
 * delay slots run only when taken, so each path executes it once.
 */
.macro mesh_light_level dot, level, limit, done, finish:vararg
    bltzl   \dot, \done
     \finish
    lw      \limit, MESH_LIGHT_LIMIT($s7)
    lbu     \level, MESH_LIGHT_MAX($s7)
    slt     $at, \dot, \limit
    beql    $at, $zero, \done
     \finish
    lw      $t1, MESH_LIGHT_GAIN($s7)
    lbu     $t2, MESH_LIGHT_MIN($s7)
    mult    \dot, $t1
    mflo    \dot
    sra     \dot, \dot, MESH_LIGHT_DOT_SHIFT
    addu    \level, \dot, $t2
    \finish
\done:
.endm

/* channel = max(channel, t4), using the same arrangement for next. */
.macro mesh_keep_brighter channel, done, next:vararg
    slt     $at, \channel, $t4
    beql    $at, $zero, \done
     \next
    move    \channel, $t4
    \next
\done:
.endm

/* void lightMultiLight(Vertex *a0, u8 *groups a1, ObjectLightEntry *lights a2,
 *                      u8 *normals a3, s8 (*directions)[3], s32 joints,
 *                      s32 count)
 *
 * The first light is white. Each later light looks up its own colour table
 * and the brightest value in each channel wins. The inner loop tests at the
 * end, so count must be at least two. lightObject passes three or four.
 *
 *   s0 directions   s1 bytes per light   s2 end of lights
 *   s3 first direction for the joint     s4-s6 normal
 *   s7 light        fp its direction     t5-t7 red, green, blue
 *   v1 records left     t9 record, then indices     v0 extras left
 */
glabel lightMultiLight
    addiu   $sp, $sp, -MESH_FRAME
    mesh_save_s 2
    lw      $s2, (MESH_ARGS + 8)($sp)
    li      $t1, MESH_LIGHT_SIZE
    mesh_save_s 1
    mult    $s2, $t1
    lw      $s1, (MESH_ARGS + 4)($sp)
    mesh_save_s 0
    sw      $ra, MESH_RA($sp)
    addu    $t0, $s1, $s1
    mesh_save_s 3, 4, 5, 6, 7
    mflo    $s2
    sw      $fp, MESH_FP($sp)
    lw      $s0, MESH_ARGS($sp)
    addu    $s2, $s2, $a2
    li      $v1, 0                  /* no group yet */
    addu    $s1, $s1, $t0
    blezl   $v1, .Lmulti_group
     lbu    $v1, 0($a1)

alabel lightMultiReadRecord
.Lmulti_record:
    ulw     $t9, 0($a1)
    move    $fp, $s3
    lb      $t0, 0($fp)
    srl     $t8, $t9, 16
    addu    $t8, $t8, $a3
    lb      $s4, 0($t8)
    lb      $s5, 1($t8)
    lb      $t1, 1($fp)
    mult    $t0, $s4
    lb      $s6, 2($t8)
    lb      $t2, 2($fp)
    move    $s7, $a2
    addiu   $v1, $v1, -1
    addu    $fp, $fp, $s1
    lbu     $t5, MESH_LIGHT_MIN($s7)
    mesh_dot_finish $t0, $t1, $s5, $t2, $s6
    mesh_light_level $t0, $t5, $t6, .Lmulti_white, addiu $s7, $s7, MESH_LIGHT_SIZE
    move    $t6, $t5
    move    $t7, $t5

.Lmulti_light:
    lb      $t0, 0($fp)
    lb      $t1, 1($fp)
    lb      $t2, 2($fp)
    mult    $t0, $s4
    lw      $t3, MESH_LIGHT_TABLE($s7)
    lbu     $t4, MESH_LIGHT_MIN($s7)
    mesh_dot_finish $t0, $t1, $s5, $t2, $s6
    mesh_light_level $t0, $t4, $t2, .Lmulti_lookup, andi $t4, $t4, MESH_LIGHT_TABLE_MASK
    sll     $t4, $t4, 1
    addu    $t3, $t3, $t4
    lbu     $t4, 0($t3)
    mesh_keep_brighter $t5, .Lmulti_red,   lbu $t4, 1($t3)
    mesh_keep_brighter $t6, .Lmulti_green, lbu $t4, 2($t3)
    mesh_keep_brighter $t7, .Lmulti_blue,  addiu $s7, $s7, MESH_LIGHT_SIZE
    bne     $s7, $s2, .Lmulti_light
     addu   $fp, $fp, $s1

    lbu     $t0, MESH_NORMAL_COLOUR($t8)
    lbu     $t1, (MESH_NORMAL_COLOUR + 1)($t8)
    lbu     $t2, (MESH_NORMAL_COLOUR + 2)($t8)
    mult    $t0, $t5
    mesh_first_vertex $t9, $t3, $v0, $t4, 1
    mflo    $t5
    srl     $t5, $t5, 8
    sb      $t5, MESH_VTX_COLOUR($t3)
    mult    $t1, $t6
    mflo    $t6
    srl     $t6, $t6, 8
    sb      $t6, (MESH_VTX_COLOUR + 1)($t3)
    mult    $t2, $t7
    mflo    $t7
    srl     $t7, $t7, 8
    bnez    $v0, .Lmulti_extras
     sb     $t7, (MESH_VTX_COLOUR + 2)($t3)
    bnez    $v1, .Lmulti_record
     addiu  $a1, $a1, MESH_RECORD_SIZE
    j       lightMultiReadGroup
     lbu    $v1, 0($a1)

.Lmulti_extras:
    mesh_fetch_extras $t9, $v0, $t0
.Lmulti_extra:
    mesh_next_vertex $t9, $t1, $t2
    addiu   $v0, $v0, -1
    mesh_store_red_green $t1, $t5, $t6
    sb      $t7, (MESH_VTX_COLOUR + 2)($t1)
    bnez    $v0, .Lmulti_extra
     dsll   $t9, $t9, MESH_INDEX_BITS
    bnez    $v1, .Lmulti_record
     addu   $a1, $a1, $t0
    lbu     $v1, 0($a1)

alabel lightMultiReadGroup
.Lmulti_group:
    beqz    $v1, .Lmulti_done
     lbu    $t0, 1($a1)
    addiu   $a1, $a1, MESH_GROUP_SIZE
    addu    $t1, $t0, $t0
    addu    $t0, $t0, $t1
    j       lightMultiReadRecord
     addu   $s3, $t0, $s0
.Lmulti_done:
    lw      $ra, MESH_RA($sp)
    mesh_return
endlabel lightMultiLight

.set fp=64
.text

/* Build a packed RGB ramp with samples at the midpoints of 128 bins.
 * The numerator at i is (2*i + 1)*component.  Take its high byte.
 * Red and blue occupy two non-overlapping 16-bit lanes.  Green fills
 * the gap. The least significant byte of each output word stays zero.
 */
.equ RAMP_SIZE, 128
.equ RB_LANES, 0xFF00FF00

.macro ramp_entry rb, green, rbmask, greenmask, dst, tmp, tmpg, count
    and     \tmp, \rb, \rbmask
    and     \tmpg, \green, \greenmask
    or      \tmp, \tmp, \tmpg
    addiu   \count, \count, -1
    sw      \tmp, 0(\dst)
.endm

.macro ramp red, green, blue, dst, rbnum, gnum, rbmask, gmask, count
    sll     \red, \red, 16
    lui     \rbmask, RB_LANES >> 16
    sll     \green, \green, 8
    or      \red, \red, \blue
    ori     \rbmask, \rbmask, RB_LANES & 0xFFFF
    /* Preserve the initial half-step before doubling the increments. */
    or      \rbnum, \red, $zero
    or      \gnum, \green, $zero
    srl     \gmask, \rbmask, 8
    sll     \red, \red, 1
    sll     \green, \green, 1
    addiu   \count, $zero, RAMP_SIZE
.ramp_sample:
    ramp_entry \rbnum, \gnum, \rbmask, \gmask, \dst, $t2, $t3, \count
    addu    \rbnum, \rbnum, \red
    addu    \gnum, \gnum, \green
    bnez    \count, .ramp_sample
     addiu  \dst, \dst, 4
.endm

glabel lightCreateLightTable
    ramp $a0, $a1, $a2, $a3, $t0, $t1, $t4, $t5, $t6
    jr      $ra
     nop
endlabel lightCreateLightTable

/* Rotate each light into each joint's basis. The result is an array
 * of signed byte triples indexed by [light][joint] in that order.
 */
.equ JOINT_BYTES, 64
.equ LIGHT_BYTES, 0x20
.equ DIRECTION_BYTES, 3
.equ NORMAL_SCALE, 127
.equ NORMAL_SCALE_HI, 0x42FE   /* 127.0f */

.macro load_axis base, row, x, y, z
    lwc1    \x, (16 * \row + 0)(\base)
    lwc1    \y, (16 * \row + 4)(\base)
    lwc1    \z, (16 * \row + 8)(\base)
.endm

/* Interleave the three dot products. Each result replaces the first
 * partial product of its row. The final row can consume the input in
 * place, leaving three registers for the squared components.
 */
.macro rotate_light x, y, z, length2
    load_axis $t2, 0, \z, $f16, $f17
    mul.s   \x, \z, $f0
    addiu   $t1, $t1, -1
    addiu   $t2, $t2, LIGHT_BYTES
    mul.s   $f10, $f16, $f1
    addiu   $t4, $zero, NORMAL_SCALE
    mul.s   $f11, $f17, $f2
    nop
    mul.s   \y, \z, $f3
    add.s   \x, \x, $f10
    mul.s   $f13, $f16, $f4
    nop
    mul.s   $f14, $f17, $f5
    add.s   \x, \x, $f11
    add.s   \y, \y, $f13
    mul.s   \z, \z, $f6
    add.s   \y, \y, $f14
    mul.s   $f16, $f16, $f7
    nop
    mul.s   $f17, $f17, $f8
    add.s   \z, \z, $f16
    mul.s   \length2, \x, \x
    nop
    mul.s   $f19, \y, \y
    add.s   \z, \z, $f17
    mul.s   $f20, \z, \z
    add.s   \length2, \length2, $f19
    add.s   \length2, \length2, $f20
.endm

.macro signed_direction dst, x, y, z, length2, zero, scale
    /* A degenerate vector points along positive X. */
    c.le.s  \length2, \zero
    bc1f    .positive_length
     nop
    sb      $t4, 0(\dst)
    sb      $zero, 1(\dst)
    b       .direction_ready
     sb     $zero, 2(\dst)
.positive_length:
    /* The shortcut compares squared length with 127, not 127 squared. */
    c.eq.s  \length2, \scale
    bc1tl   .convert_yz
     cvt.w.s $f10, \x
    sqrt.s  \length2, \length2
    div.s   \length2, \scale, \length2
    .irp component,\x,\y,\z
        mul.s \component, \component, \length2
        nop
    .endr
    cvt.w.s $f10, \x
.convert_yz:
    cvt.w.s $f13, \y
    mfc1    $t4, $f10
    cvt.w.s $f16, \z
    mfc1    $t5, $f13
    sb      $t4, 0(\dst)
    mfc1    $t6, $f16
    sb      $t5, 1(\dst)
    sb      $t6, 2(\dst)
.direction_ready:
.endm

glabel lightMakeJointPositions
    addiu   $sp, $sp, -16
    swc1    $f21, 4($sp)
    swc1    $f22, 8($sp)
    lui     $at, NORMAL_SCALE_HI
    mtc1    $zero, $f21
    mtc1    $at, $f22
    sll     $t7, $a2, 1
    swc1    $f20, 0($sp)
    lw      $t0, 32($sp)
    beqz    $a0, .joint_done
     addu   $t7, $t7, $a2
    beql    $a2, $zero, .joint_restore
     lwc1   $f20, 0($sp)
.joint:
    load_axis $a3, 0, $f0, $f1, $f2
    load_axis $a3, 1, $f3, $f4, $f5
    load_axis $a3, 2, $f6, $f7, $f8
    or      $t1, $a0, $zero
    or      $t2, $a1, $zero
    or      $t3, $t0, $zero
.joint_light:
    rotate_light $f9, $f12, $f15, $f18
    signed_direction $t3, $f9, $f12, $f15, $f18, $f21, $f22
    bnez    $t1, .joint_light
     addu   $t3, $t3, $t7
    addiu   $a2, $a2, -1
    addiu   $a3, $a3, JOINT_BYTES
    bnez    $a2, .joint
     addiu  $t0, $t0, DIRECTION_BYTES
.joint_done:
    lwc1    $f20, 0($sp)
.joint_restore:
    lwc1    $f21, 4($sp)
    lwc1    $f22, 8($sp)
    jr      $ra
     addiu  $sp, $sp, 16
endlabel lightMakeJointPositions

/* Reflection mapping stream in a1, one group per joint and shift pair.
 * u8 count (zero ends), u8 joint, u16 flags, then one record per normal:
 * s16 normal byte offset followed by one or more s16 destination offsets.
 * The low bit says the same UV word applies to another destination.
 */
.equ ENV_AXIS_U_X, 0x8000
.equ ENV_AXIS_V_Z, 0x4000
.equ ENV_SCALE_BITS, 7
.equ ENV_SCALE_MASK, (1 << ENV_SCALE_BITS) - 1
.equ ENV_FIXED_ONE, 32
.equ ENV_MORE, 1

.macro env_read_group stream, joints, index, options, ushift, vshift, ubias, vbias
    lhu     \options, 2(\stream)
    addiu   \ushift, $zero, 16
    addu    $t2, \index, \index
    addu    \index, \index, $t2
    addu    \index, \index, \joints
    srl     $t3, \options, ENV_SCALE_BITS
    andi    $t3, $t3, ENV_SCALE_MASK
    andi    $t4, \options, ENV_SCALE_MASK
    addiu   \vshift, $zero, 16
    addiu   \ubias, $zero, ENV_FIXED_ONE
    addiu   \vbias, $zero, ENV_FIXED_ONE
    addiu   \stream, \stream, 4
    lb      $s0, 0(\index)
    lb      $s1, 1(\index)
    lb      $s2, 2(\index)
    sub     \ushift, \ushift, $t3
    sub     \vshift, \vshift, $t4
    sllv    \ubias, \ubias, $t3
    sllv    \vbias, \vbias, $t4
    andi    $s3, \options, ENV_AXIS_U_X
    andi    $s4, \options, ENV_AXIS_V_Z
.endm

/* Decode a signed normal and take its dot product with the joint vector. */
.macro env_dot nx, ny, nz, dot
    addiu   $a1, $a1, 2
    addu    $t2, $t2, $a2
    lb      \nx, 0($t2)
    lb      \ny, 1($t2)
    lb      \nz, 2($t2)
    mult    \nx, $s0
    mflo    \dot
    nop
    nop
    mult    \ny, $s1
    mflo    $t4
    add     \dot, \dot, $t4
    nop
    mult    \nz, $s2
    mflo    $t5
    add     \dot, \dot, $t5
.endm

/* Choose Y or an alternate axis. The quantized numerator is
 * dot * normal[axis] - direction[axis] * 8192. The logical shift
 * and the final unmasked OR are significant for negative values.
 */
.macro env_axis flag, normal, direction, coord, scratch, shift, second
    bnez    \flag, .env_alt\@
    .if \second
     add    $t4, $t4, $t8
    .else
     nop
    .endif
    mult    $t3, $t1
    sll     \scratch, $s1, 13
    mflo    \coord
    b       .env_scale\@
     sub    \coord, \coord, \scratch
.env_alt\@:
    mult    $t3, \normal
    sll     \scratch, \direction, 13
    mflo    \coord
    nop
    nop
    sub     \coord, \coord, \scratch
.env_scale\@:
    srlv    \coord, \coord, \shift
.endm

.macro env_scatter base, stream, packed, offset, more
.env_store:
    lh      \offset, 0(\stream)
    addi    \stream, \stream, 2
    andi    \more, \offset, ENV_MORE
    xor     \offset, \offset, \more
    add     \offset, \offset, \base
    bnez    \more, .env_store
     sw     \packed, 0(\offset)
.endm

glabel lightEnviroMap
    addiu   $sp, $sp, -24
    sw      $ra, 0($sp)
    sw      $s0, 4($sp)
    sw      $s1, 8($sp)
    sw      $s2, 12($sp)
    sw      $s3, 16($sp)
    sw      $s4, 20($sp)
    lbu     $v0, 0($a1)
    beql    $v0, $zero, .env_end
     lw     $ra, 0($sp)
    lbu     $t0, 1($a1)
.env_group:
    env_read_group $a1, $a3, $t0, $t5, $t6, $t7, $t8, $t9
    lh      $t2, 0($a1)
.env_normal:
    env_dot $t0, $t1, $t2, $t3
    env_axis $s3, $t0, $s0, $t4, $t5, $t6, 0
    env_axis $s4, $t2, $s2, $t5, $t0, $t7, 1
    add     $t5, $t5, $t9
    sll     $t4, $t4, 16
    or      $t4, $t4, $t5
    env_scatter $a0, $a1, $t4, $t0, $t1
    addiu   $v0, $v0, -1
    bnel    $v0, $zero, .env_normal
     lh     $t2, 0($a1)
    lbu     $v0, 0($a1)
    bnel    $v0, $zero, .env_group
     lbu    $t0, 1($a1)
    lw      $ra, 0($sp)
.env_end:
    lw      $s0, 4($sp)
    lw      $s1, 8($sp)
    lw      $s2, 12($sp)
    lw      $s3, 16($sp)
    lw      $s4, 20($sp)
    jr      $ra
     addiu  $sp, $sp, 24
endlabel lightEnviroMap

/* Particle motion and software lines for the starfield and rain in overlay 5.
 *
 * These routines need the extended floating-point register file (Status.FR).
 * Odd numbered registers hold independent single-precision values throughout.
 *
 * An instruction indented by one space is in a branch delay slot. After a
 * branch-likely it runs only when the branch is taken. Several of those slots
 * hold the first instruction of the destination. The branch then enters just
 * after the other copy, which serves the path that falls through. Where that
 * path cannot be reached, the copy is unused. The period assembler produces
 * this arrangement when it fills delay slots itself. It is explicit here.
 */

/* ------------------------------------------------------------------------
 * void starfieldFastMove(s32 count, Vec3f *points, f32 dx, f32 dy, f32 dz,
 *                        f32 minX, f32 maxX, f32 sizeX,
 *                        f32 minY, f32 maxY, f32 sizeY,
 *                        f32 minZ, f32 maxZ, f32 sizeZ);
 *
 * Move each point by (dx, dy, dz) and wrap it into a box. Distances are world
 * units per call. The caller has already applied the frame rate.
 *
 *   axis   position   delta   min   max   size   moving
 *   x      f11        f12     f0    f1    f2     t0
 *   y      f13        f14     f3    f4    f5     t1
 *   z      f15        f16     f6    f7    f8     t2
 *
 * An axis with a delta of zero is neither wrapped nor stored. One period at
 * most is applied, so |delta| should not exceed the size of the box.
 * The count is tested after the first point and must be at least one.
 */
.equ SF_ARG_DZ,     0x10
.equ SF_ARG_BOUNDS, 0x14
.equ SF_POINT_SIZE, 12
.equ SF_ZERO, $f9

/* The nine bounds occupy f0 to f8 in argument order. */
.macro sf_load_bounds axis, min, max, size
    lwc1    \min,  (SF_ARG_BOUNDS + 12 * \axis)($sp)
    lwc1    \max,  (SF_ARG_BOUNDS + 12 * \axis + 4)($sp)
    lwc1    \size, (SF_ARG_BOUNDS + 12 * \axis + 8)($sp)
.endm

/* Advance one coordinate, then bring it back into min <= position < max. */
.macro sf_move_axis axis, position, delta, min, max, size
    add.s   \position, \position, \delta
    c.lt.s  \position, \min
    bc1fl   .Lsf_test_max\@
     c.lt.s \position, \max
    add.s   \position, \position, \size
    b       .Lsf_moved\@
     swc1   \position, (4 * \axis)($a1)
    c.lt.s  \position, \max             /* unused copy of the test above */
.Lsf_test_max\@:
    bc1tl   .Lsf_moved\@
     swc1   \position, (4 * \axis)($a1)
    sub.s   \position, \position, \size
    swc1    \position, (4 * \axis)($a1)
.Lsf_moved\@:
.endm

glabel starfieldFastMove
    mtc1    $zero, SF_ZERO
    mtc1    $a2, $f12
    mtc1    $a3, $f14
    lwc1    $f16, SF_ARG_DZ($sp)
    c.eq.s  $f12, SF_ZERO
    sf_load_bounds 0, $f0, $f1, $f2
    sf_load_bounds 1, $f3, $f4, $f5
    sf_load_bounds 2, $f6, $f7, $f8

    /* Decide once which axes move. */
    bc1t    .Lsf_x_known
     li     $t0, 0
    li      $t0, 1
.Lsf_x_known:
    c.eq.s  $f14, SF_ZERO
    li      $t1, 0
    bc1tl   .Lsf_y_known
     c.eq.s $f16, SF_ZERO
    li      $t1, 1
    c.eq.s  $f16, SF_ZERO
.Lsf_y_known:
    li      $t2, 0
    bc1tl   .Lsf_x_loaded
     lwc1   $f11, 0($a1)
    li      $t2, 1

.Lsf_next_point:
    lwc1    $f11, 0($a1)
.Lsf_x_loaded:
    lwc1    $f13, 4($a1)
    beqz    $t0, .Lsf_x_done
     lwc1   $f15, 8($a1)
    sf_move_axis 0, $f11, $f12, $f0, $f1, $f2
.Lsf_x_done:
    beqz    $t1, .Lsf_y_done
     nop
    sf_move_axis 1, $f13, $f14, $f3, $f4, $f5
.Lsf_y_done:
    beqzl   $t2, .Lsf_z_done
     addiu  $a0, $a0, -1
    sf_move_axis 2, $f15, $f16, $f6, $f7, $f8
    addiu   $a0, $a0, -1
.Lsf_z_done:
    bnez    $a0, .Lsf_next_point
     addiu  $a1, $a1, SF_POINT_SIZE
    jr      $ra
     nop
endlabel starfieldFastMove

/* ------------------------------------------------------------------------
 * void cpuLine(u16 *screen, s32 width, s32 height, s32 x0, s32 y0,
 *              s32 x1, s32 y1, u32 colour);
 *
 * Draw a line between two pixels of an RGBA5551 framebuffer, including both
 * ends. The colour is 0xRRGGBBSS. SS is a blend shift, not an opacity:
 *
 *   SS = 0    pixel = colour
 *   SS = n    pixel = (pixel * (2^n - 1) + colour) / 2^n, per channel
 *
 * Red and blue are blended together in one word and green in another. From
 * n = 6 their products overlap, so 5 is the largest shift that keeps the two
 * channels apart. The coverage bit is always set.
 *
 * The line is rejected when an end is outside the screen. Comparing unsigned
 * values also rejects negative coordinates. There is no partial clipping.
 *
 * No floating-point or saved register is changed. rainFastDraw relies on this.
 */
.equ CL_ARG_Y0,    0x10
.equ CL_ARG_X1,    0x14
.equ CL_ARG_Y1,    0x18
.equ CL_ARG_RED,   0x1C
.equ CL_ARG_GREEN, 0x1D
.equ CL_ARG_BLUE,  0x1E
.equ CL_ARG_SHIFT, 0x1F

.equ CL_PIXEL_SIZE,     2
.equ CL_RED_BLUE_MASK,  0xF83E
.equ CL_GREEN_MASK,     0x07C0
.equ CL_COVERAGE,       1

/* v0 and v1 begin as |dx| and |dy|, then become byte steps in the buffer. */
.equ CL_MAJOR_STEP, $v0     /* taken for every pixel */
.equ CL_MINOR_STEP, $v1     /* added when the error reaches zero */
.equ CL_Y0,         $t0
.equ CL_X1,         $t1
.equ CL_Y1,         $t2
.equ CL_MAJOR,      $t3     /* larger of |dx| and |dy| */
.equ CL_REMAINING,  $t4
.equ CL_MINOR,      $t5     /* smaller of |dx| and |dy| */
.equ CL_ERROR,      $t6     /* starts at -major / 2, rounded down */
.equ CL_RED_BLUE,   $t7
.equ CL_GREEN,      $t8
.equ CL_SCRATCH,    $t9

.macro cl_require_inside coordinate, limit
    sltu    CL_SCRATCH, \coordinate, \limit
    beqz    CL_SCRATCH, .Lcl_done
     nop
.endm

.macro cl_count_pixel
    add     CL_ERROR, CL_ERROR, CL_MINOR
    addiu   CL_REMAINING, CL_REMAINING, -1
.endm

/* Advance along the major axis. Take a minor step once the error is >= 0. */
.macro cl_advance
    bltz    CL_ERROR, .Lcl_advanced\@
     addu   $a0, $a0, CL_MAJOR_STEP
    sub     CL_ERROR, CL_ERROR, CL_MAJOR
    add     $a0, $a0, CL_MINOR_STEP
.Lcl_advanced\@:
.endm

/* channel = channel * (2^shift - 1). The shift is in a2. */
.macro cl_weight_channel channel, mask
    andi    \channel, $t0, \mask
    sllv    CL_SCRATCH, \channel, $a2
    subu    \channel, CL_SCRATCH, \channel
.endm

glabel cpuLine
    sltu    CL_SCRATCH, $a3, $a1
    lw      CL_Y0, CL_ARG_Y0($sp)
    lw      CL_X1, CL_ARG_X1($sp)
    beqz    CL_SCRATCH, .Lcl_done
     lw     CL_Y1, CL_ARG_Y1($sp)
    cl_require_inside CL_Y0, $a2
    cl_require_inside CL_X1, $a1
    cl_require_inside CL_Y1, $a2

    /* Reduce each channel to five bits while taking the absolute differences. */
    lbu     CL_RED_BLUE, CL_ARG_RED($sp)
    lbu     CL_SCRATCH, CL_ARG_BLUE($sp)
    lbu     CL_GREEN, CL_ARG_GREEN($sp)
    sll     CL_RED_BLUE, CL_RED_BLUE, 8
    srl     CL_SCRATCH, CL_SCRATCH, 2
    or      CL_RED_BLUE, CL_RED_BLUE, CL_SCRATCH
    sub     $v0, CL_X1, $a3
    sll     CL_GREEN, CL_GREEN, 3
    andi    CL_RED_BLUE, CL_RED_BLUE, CL_RED_BLUE_MASK
    bgez    $v0, .Lcl_have_dx
     andi   CL_GREEN, CL_GREEN, CL_GREEN_MASK
    sub     $v0, $a3, CL_X1
.Lcl_have_dx:
    sub     $v1, CL_Y1, CL_Y0
    bgezl   $v1, .Lcl_have_dy
     slt    $at, $v1, $v0
    sub     $v1, CL_Y0, CL_Y1
    slt     $at, $v1, $v0
.Lcl_have_dy:
    beqzl   $at, .Lcl_mostly_vertical
     move   CL_MAJOR, $v1

    /* |dy| < |dx|. Move right, with a row up or down as the minor step. */
    move    CL_MAJOR, $v0
    move    CL_MINOR, $v1
    move    CL_REMAINING, $v0
    slt     $at, $a3, CL_X1
    li      CL_MAJOR_STEP, CL_PIXEL_SIZE
    beqz    $at, .Lcl_right_to_left
     sll    CL_MINOR_STEP, $a1, 1
    slt     $at, CL_Y1, CL_Y0
    beqz    $at, .Lcl_draw
     nop
    b       .Lcl_draw
     neg    CL_MINOR_STEP, CL_MINOR_STEP
.Lcl_right_to_left:
    /* Start from the other end, so the major coordinate always increases. */
    slt     $at, CL_Y0, CL_Y1
    beqzl   $at, .Lcl_swap_y
     move   $a3, CL_X1
    neg     CL_MINOR_STEP, CL_MINOR_STEP
    move    $a3, CL_X1
.Lcl_swap_y:
    b       .Lcl_draw
     move   CL_Y0, CL_Y1

    /* |dy| >= |dx|. Move down, with a pixel left or right as the minor step. */
    move    CL_MAJOR, $v1               /* unused copy of the slot above */
.Lcl_mostly_vertical:
    move    CL_MINOR, $v0
    move    CL_REMAINING, $v1
    slt     $at, CL_Y0, CL_Y1
    sll     CL_MAJOR_STEP, $a1, 1
    beqz    $at, .Lcl_bottom_to_top
     li     CL_MINOR_STEP, CL_PIXEL_SIZE
    slt     $at, CL_X1, $a3
    beqz    $at, .Lcl_draw
     nop
    b       .Lcl_draw
     li     CL_MINOR_STEP, -CL_PIXEL_SIZE
.Lcl_bottom_to_top:
    slt     $at, $a3, CL_X1
    beqzl   $at, .Lcl_swap_x
     move   $a3, CL_X1
    li      CL_MINOR_STEP, -CL_PIXEL_SIZE
    move    $a3, CL_X1
.Lcl_swap_x:
    move    CL_Y0, CL_Y1

.Lcl_draw:
    /* screen += y * width + x, in pixels */
    mult    CL_Y0, $a1
    lbu     $a2, CL_ARG_SHIFT($sp)
    neg     CL_ERROR, CL_MAJOR
    sra     CL_ERROR, CL_ERROR, 1
    mflo    CL_SCRATCH
    add     CL_SCRATCH, CL_SCRATCH, $a3
    sll     CL_SCRATCH, CL_SCRATCH, 1
    bnez    $a2, .Lcl_blend
     addu   $a0, $a0, CL_SCRATCH

    or      CL_RED_BLUE, CL_RED_BLUE, CL_GREEN
    ori     CL_RED_BLUE, CL_RED_BLUE, CL_COVERAGE
    sh      CL_RED_BLUE, 0($a0)
.Lcl_next_solid:
    cl_count_pixel
    cl_advance
    bgezl   CL_REMAINING, .Lcl_next_solid
     sh     CL_RED_BLUE, 0($a0)
    jr      $ra
     nop

    /* The starting row and far end are no longer needed. Use t0 for the
     * pixel, t1 for red and blue, and t2 for green.
     */
.Lcl_blend:
    lhu     $t0, 0($a0)
.Lcl_next_blend:
    cl_count_pixel
    cl_weight_channel $t1, CL_RED_BLUE_MASK
    cl_weight_channel $t2, CL_GREEN_MASK
    add     $t1, $t1, CL_RED_BLUE
    add     $t2, $t2, CL_GREEN
    srlv    $t1, $t1, $a2
    srlv    $t2, $t2, $a2
    andi    $t1, $t1, CL_RED_BLUE_MASK
    andi    $t2, $t2, CL_GREEN_MASK
    or      $t0, $t1, $t2
    ori     $t0, $t0, CL_COVERAGE
    sh      $t0, 0($a0)
    cl_advance
    bgezl   CL_REMAINING, .Lcl_next_blend
     lhu    $t0, 0($a0)
.Lcl_done:
    jr      $ra
     nop
endlabel cpuLine

/* ------------------------------------------------------------------------
 * void rainFastDraw(u16 *screen, s32 width, s32 height, s32 count,
 *                   Vec3f *points, u32 *colours, s32 angle,
 *                   f32 velX, f32 velY, f32 velZ, f32 scale);
 *
 * Draw each drop as a line from its position to where it was two updates ago.
 * Rotate both ends about the vertical axis, project them and call cpuLine.
 * 0x10000 is a full turn. For an end (x, y, z):
 *
 *   side  = x cos + z sin
 *   depth = z cos - x sin           (negative in front of the viewer)
 *   column = width / 2  + side * (-scale / depth)
 *   row    = height / 2 - y    * (-scale / depth)
 *
 * Both depths must be less than -1. Drops crossing that plane are skipped.
 * Conversion to pixels uses the current rounding mode. A C cast would truncate.
 * The count is tested after the first drop and must be at least one.
 *
 * Private contracts: Sinf leaves the angle in a0 for Cosf. Neither changes
 * a1, a2 or f13. cpuLine preserves every floating-point register, so f11 to
 * f16 stay live across that call as well.
 *
 * Eight single registers are saved below the integer registers, in the
 * outgoing argument area. None of the callees store arguments there.
 */
.equ RF_FRAME,      0x40
.equ RF_SAVED_FPR,  0x00
.equ RF_SAVED_GPR,  0x20
.equ RF_SAVED_RA,   0x38

.equ RF_ARG_POINTS,  RF_FRAME + 0x10
.equ RF_ARG_COLOURS, RF_FRAME + 0x14
.equ RF_ARG_ANGLE,   RF_FRAME + 0x18
.equ RF_ARG_VEL_X,   RF_FRAME + 0x1C
.equ RF_ARG_VEL_Y,   RF_FRAME + 0x20
.equ RF_ARG_VEL_Z,   RF_FRAME + 0x24
.equ RF_ARG_SCALE,   RF_FRAME + 0x28

.equ RF_LINE_FRAME, 0x20    /* eight argument words for cpuLine */
.equ RF_TRAIL_HI,   0xC000  /* -2.0f, trail length in updates */
.equ RF_NEAR_HI,    0xBF80  /* -1.0f */
.equ RF_POINT_SIZE, 12

.equ RF_COUNT,   $s0
.equ RF_POINT,   $s1
.equ RF_COLOUR,  $s2
.equ RF_SCREEN,  $s3
.equ RF_WIDTH,   $s4
.equ RF_HEIGHT,  $s5

.equ RF_X, $f0
.equ RF_Y, $f1
.equ RF_Z, $f2
.equ RF_HEAD_DEPTH, $f5
.equ RF_HEAD_ZOOM,  $f6     /* -scale / depth */
.equ RF_TAIL_DEPTH, $f9
.equ RF_TAIL_ZOOM,  $f10
.equ RF_NEG_SCALE,  $f11
.equ RF_COS,     $f12
.equ RF_SIN,     $f13
.equ RF_TRAIL_X, $f14
.equ RF_TRAIL_Y, $f15
.equ RF_TRAIL_Z, $f16
.equ RF_HEAD_COLUMN, $f21
.equ RF_HEAD_ROW,    $f22
.equ RF_TAIL_COLUMN, $f23
.equ RF_TAIL_ROW,    $f24
.equ RF_CENTRE_X, $f25
.equ RF_CENTRE_Y, $f26
.equ RF_NEAR,     $f27

.macro rf_each_saved_float operation
    .irp n, 20, 21, 22, 23, 24, 25, 26, 27
        \operation $f\n, (RF_SAVED_FPR + 4 * (\n - 20))($sp)
    .endr
.endm

.macro rf_saved_word operation, n
    \operation $s\n, (RF_SAVED_GPR + 4 * \n)($sp)
.endm

.macro rf_skip_unless_visible depth
    c.lt.s  \depth, RF_NEAR
    bc1f    .Lrf_next
     nop
.endm

glabel rainFastDraw
    addiu   $sp, $sp, -RF_FRAME
    rf_saved_word sw, 3
    .irp n, 0, 1, 2, 4, 5
        rf_saved_word sw, \n
    .endr
    sw      $ra, RF_SAVED_RA($sp)
    move    RF_SCREEN, $a0
    rf_each_saved_float swc1
    move    RF_WIDTH, $a1
    move    RF_HEIGHT, $a2
    move    RF_COUNT, $a3
    lw      RF_POINT, RF_ARG_POINTS($sp)
    lw      RF_COLOUR, RF_ARG_COLOURS($sp)

    jal     Sinf
     lw     $a0, RF_ARG_ANGLE($sp)
    jal     Cosf
     mov.s  RF_SIN, $f0

    /* a1 and a2 still hold the screen size. Prepare its centre, the offset
     * of the tail and the negated scale together.
     */
    lui     $at, RF_TRAIL_HI
    lwc1    RF_TRAIL_X, RF_ARG_VEL_X($sp)
    mtc1    $at, $f17
    lwc1    RF_TRAIL_Y, RF_ARG_VEL_Y($sp)
    sra     $t0, $a1, 1
    mul.s   RF_TRAIL_X, RF_TRAIL_X, $f17
    mtc1    $t0, RF_CENTRE_X
    sra     $t1, $a2, 1
    lwc1    RF_TRAIL_Z, RF_ARG_VEL_Z($sp)
    mtc1    $t1, RF_CENTRE_Y
    lwc1    RF_NEG_SCALE, RF_ARG_SCALE($sp)
    cvt.s.w RF_CENTRE_X, RF_CENTRE_X
    mul.s   RF_TRAIL_Y, RF_TRAIL_Y, $f17
    lui     $at, RF_NEAR_HI
    mov.s   RF_COS, $f0
    neg.s   RF_NEG_SCALE, RF_NEG_SCALE
    cvt.s.w RF_CENTRE_Y, RF_CENTRE_Y
    mtc1    $at, RF_NEAR
    mul.s   RF_TRAIL_Z, RF_TRAIL_Z, $f17
    nop

.Lrf_next_drop:
    lwc1    RF_Z, 8(RF_POINT)
    lwc1    RF_X, 0(RF_POINT)
    lwc1    RF_Y, 4(RF_POINT)

    /* head depth = z cos - x sin */
    mul.s   $f17, RF_Z, RF_COS
    addiu   RF_POINT, RF_POINT, RF_POINT_SIZE
    addiu   RF_COUNT, RF_COUNT, -1
    mul.s   $f18, RF_X, RF_SIN
    sub.s   RF_HEAD_DEPTH, $f17, $f18
    rf_skip_unless_visible RF_HEAD_DEPTH

    /* The same for the tail, at (x, y, z) + trail */
    add.s   $f17, RF_Z, RF_TRAIL_Z
    add.s   $f18, RF_X, RF_TRAIL_X
    mul.s   $f17, $f17, RF_COS
    nop
    mul.s   $f18, $f18, RF_SIN
    sub.s   RF_TAIL_DEPTH, $f17, $f18
    rf_skip_unless_visible RF_TAIL_DEPTH

    /* Head side is f17 + f18. Tail side is f19 + f20. The tail height starts
     * in its row register. Build the argument frame for cpuLine meanwhile.
     */
    mul.s   $f17, RF_X, RF_COS
    add.s   $f19, RF_X, RF_TRAIL_X
    lw      $t0, 0(RF_COLOUR)
    mul.s   $f18, RF_Z, RF_SIN
    addiu   $sp, $sp, -RF_LINE_FRAME
    add.s   $f20, RF_Z, RF_TRAIL_Z
    move    $a0, RF_SCREEN
    move    $a1, RF_WIDTH
    add.s   RF_TAIL_ROW, RF_Y, RF_TRAIL_Y
    move    $a2, RF_HEIGHT
    mul.s   $f19, $f19, RF_COS
    div.s   RF_HEAD_ZOOM, RF_NEG_SCALE, RF_HEAD_DEPTH
    sw      $t0, CL_ARG_RED($sp)
    mul.s   $f20, $f20, RF_SIN
    add.s   RF_HEAD_COLUMN, $f17, $f18
    div.s   RF_TAIL_ZOOM, RF_NEG_SCALE, RF_TAIL_DEPTH
    add.s   RF_TAIL_COLUMN, $f19, $f20

    /* Apply perspective, then measure from the centre. Rows increase down. */
    mul.s   RF_HEAD_COLUMN, RF_HEAD_COLUMN, RF_HEAD_ZOOM
    nop
    mul.s   RF_TAIL_COLUMN, RF_TAIL_COLUMN, RF_TAIL_ZOOM
    nop
    mul.s   RF_HEAD_ROW, RF_Y, RF_HEAD_ZOOM
    nop
    mul.s   RF_TAIL_ROW, RF_TAIL_ROW, RF_TAIL_ZOOM
    add.s   RF_HEAD_COLUMN, RF_CENTRE_X, RF_HEAD_COLUMN
    sub.s   RF_HEAD_ROW, RF_CENTRE_Y, RF_HEAD_ROW
    cvt.w.s RF_HEAD_COLUMN, RF_HEAD_COLUMN
    add.s   RF_TAIL_COLUMN, RF_CENTRE_X, RF_TAIL_COLUMN
    mfc1    $a3, RF_HEAD_COLUMN
    cvt.w.s RF_HEAD_ROW, RF_HEAD_ROW
    sub.s   RF_TAIL_ROW, RF_CENTRE_Y, RF_TAIL_ROW

    /* Pass the converted integers straight from the floating registers. */
    swc1    RF_HEAD_ROW, CL_ARG_Y0($sp)
    cvt.w.s RF_TAIL_COLUMN, RF_TAIL_COLUMN
    cvt.w.s RF_TAIL_ROW, RF_TAIL_ROW
    swc1    RF_TAIL_COLUMN, CL_ARG_X1($sp)
    jal     cpuLine
     swc1   RF_TAIL_ROW, CL_ARG_Y1($sp)
    addiu   $sp, $sp, RF_LINE_FRAME
.Lrf_next:
    bnez    RF_COUNT, .Lrf_next_drop
     addiu  RF_COLOUR, RF_COLOUR, 4

    lw      $ra, RF_SAVED_RA($sp)
    rf_each_saved_float lwc1
    .irp n, 0, 1, 2, 3, 4, 5
        rf_saved_word lw, \n
    .endr
    jr      $ra
     addiu  $sp, $sp, RF_FRAME
endlabel rainFastDraw

/* Fill to the next object boundary. */
.balign 16
