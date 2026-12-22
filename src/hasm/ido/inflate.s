/*
 * Resident DEFLATE decoder.
 *
 * This is the decoding half of gzip's inflate.c (inflate_block, _dynamic,
 * _fixed, _stored, _codes) written for the R4300. huft_build and the
 * buffer globals are C and live in rzip.c. Every routine keeps the bit
 * buffer, bit count and input pointer in registers and writes them back to
 * the globals before another routine needs them.
 *
 * Assemble with IDO at -O2 for MIPS II or later. The assembler fills the
 * delay slots and interleaves the loads, so the source is in logical order.
 * The three EXPORT labels mark internal branch targets.
 */
#include "sys/asm.h"
#include "sys/regdef.h"

#define NESTED(name, framesize, link) \
        .globl  name                ;\
        .ent    name, 0             ;\
name:   .frame  sp, framesize, link

/* struct huft: one decoding table entry, eight bytes */
#define HUFT_SHIFT      3
#define HUFT_E          0       /* extra bits or operation */
#define HUFT_B          1       /* bits in this code */
#define HUFT_N          4       /* literal, length base or distance base */
#define HUFT_T          4       /* or pointer to the next table */

/* values of huft.e */
#define E_EOB           15      /* end of block */
#define E_LITERAL       16      /* above this: next table of (e - 16) bits */

#define BORDER_CODES    19      /* bit length codes */
#define LITERAL_CODES   257     /* first length code */
#define FIXED_LITERALS  288
#define FIXED_DISTANCES 30

#define LBITS           9       /* lookup bits, literal/length table */
#define DBITS           6       /* lookup bits, distance table */

/* Make at least n bits available in b. k counts the valid bits and in is
 * the input pointer. Clobbers v0.
 */
#define NEEDBITS(n, b, k, in)    \
        bgeu    k, n, 92f       ;\
91:     lbu     v0, 0(in)       ;\
        addiu   in, in, 1       ;\
        sllv    v0, v0, k       ;\
        or      b, b, v0        ;\
        addiu   k, k, 8         ;\
        blt     k, n, 91b       ;\
92:

#define DUMPBITS(n, b, k)        \
        srlv    b, b, n         ;\
        sub     k, k, n

/* entry = table + index */
#define HUFT_ENTRY(entry, table, index) \
        sll     index, index, HUFT_SHIFT ;\
        addu    entry, table, index

/* Copy count bytes, count > 0. The first count % 4 go one at a time and
 * the rest four to a pass. Bytes are used throughout because a match can
 * overlap its own output. Clobbers v0, v1 and the two temporaries.
 */
#define COPY(dst, src, count, x, y, z, done) \
        andi    v0, count, 3    ;\
        beqz    v0, 94f         ;\
        sub     count, count, v0 ;\
93:     lbu     x, 0(src)       ;\
        addi    v0, v0, -1      ;\
        addi    src, src, 1     ;\
        addi    dst, dst, 1     ;\
        sb      x, -1(dst)      ;\
        bnez    v0, 93b         ;\
        beqz    count, done     ;\
94:     lbu     v0, 0(src)      ;\
        sb      v0, 0(dst)      ;\
        lbu     v1, 1(src)      ;\
        sb      v1, 1(dst)      ;\
        lbu     y, 2(src)       ;\
        sb      y, 2(dst)       ;\
        lbu     z, 3(src)       ;\
        sb      z, 3(dst)       ;\
        addiu   src, src, 4     ;\
        addiu   dst, dst, 4     ;\
        addiu   count, count, -4 ;\
        bnez    count, 94b

.extern rzip_inflate_input  4
.extern rzip_inflate_output 4
.extern rzip_bit_buffer     4
.extern rzip_num_bits       4
.extern rzip_hufts          4

.rdata

/* Order of the bit length code lengths */
EXPORT(gzip_border)
        .byte   16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
        .align  1
/* Copy lengths for literal codes 257..285 */
EXPORT(gzip_cplens)
        .half   3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31
        .half   35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0
/* Extra bits for literal codes 257..285, 99 is invalid */
EXPORT(gzip_cplext)
        .byte   0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2
        .byte   3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 99, 99
        .align  1
/* Copy offsets for distance codes 0..29 */
EXPORT(gzip_cpdist)
        .half   1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193
        .half   257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145
        .half   8193, 12289, 16385, 24577
/* Extra bits for distance codes */
EXPORT(gzip_cpdext)
        .byte   0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6
        .byte   7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
/* (1 << n) - 1 */
EXPORT(gzip_mask_bits)
        .half   0x0000
        .half   0x0001, 0x0003, 0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff
        .half   0x01ff, 0x03ff, 0x07ff, 0x0fff, 0x1fff, 0x3fff, 0x7fff, 0xffff

.text

/*
 * s32 inflate_block(void)
 *
 * Decode one block. Returns 0 after the last block and 1 otherwise.
 */
#define n       t0
#define type    t1
#define bb      t2
#define bk      t3
#define in      t4
#define last    s0

#define BLOCK_FRAME     32

NESTED(inflate_block, BLOCK_FRAME, ra)
        subu    sp, sp, BLOCK_FRAME
        sw      ra, 28(sp)
        sw      last, 24(sp)
        sw      zero, rzip_hufts
        lw      in, rzip_inflate_input
        lw      bb, rzip_bit_buffer
        lw      bk, rzip_num_bits

        li      n, 1
        NEEDBITS(n, bb, bk, in)
        andi    last, bb, 1
        DUMPBITS(n, bb, bk)

        li      n, 2
        NEEDBITS(n, bb, bk, in)
        andi    type, bb, 3
        DUMPBITS(n, bb, bk)

        sw      in, rzip_inflate_input
        sw      bb, rzip_bit_buffer
        sw      bk, rzip_num_bits

        beq     type, 2, dynamic
        beq     type, 1, fixed
        jal     inflate_stored
        j       inflateFinishBlock
fixed:
        jal     inflate_fixed
        j       inflateFinishBlock
dynamic:
        jal     inflate_dynamic
EXPORT(inflateFinishBlock)
        li      v0, 1
        sub     v0, v0, last
        lw      last, 24(sp)
        lw      ra, 28(sp)
        addu    sp, sp, BLOCK_FRAME
        j       ra
END(inflate_block)

#undef n
#undef type
#undef bb
#undef bk
#undef in
#undef last

/*
 * void inflate_dynamic(void)
 *
 * Read a pair of Huffman tables, build them and decode the block.
 */
#define DYN_FRAME       0x540
#define DYN_E           16      /* huft_build arguments 5 to 7 */
#define DYN_T           20
#define DYN_M           24
#define DYN_TL          0x34    /* literal/length table */
#define DYN_BL          0x38    /* and its lookup bits */
#define DYN_TD          0x3C    /* distance table */
#define DYN_BD          0x40    /* and its lookup bits */
#define DYN_LL          0x44    /* code lengths */

#define n       t0
#define j_      t1
#define nb      t2
#define len     t2
#define bl      t5
#define tl      t6
#define ll      t7
#define mask    t8
#define left    t9
#define border  t9
#define nd      s0
#define nl      s1
#define bb      s2
#define bk      s3
#define in      s4

NESTED(inflate_dynamic, DYN_FRAME, ra)
        subu    sp, sp, DYN_FRAME
        sw      ra, 0x30(sp)
        sw      s4, 0x2C(sp)
        sw      s3, 0x28(sp)
        sw      s2, 0x24(sp)
        sw      s1, 0x20(sp)
        sw      s0, 0x1C(sp)
        lw      in, rzip_inflate_input
        lw      bb, rzip_bit_buffer
        lw      bk, rzip_num_bits

        /* table sizes */
        li      n, 5
        NEEDBITS(n, bb, bk, in)
        andi    nl, bb, 0x1F
        addiu   nl, nl, LITERAL_CODES
        DUMPBITS(n, bb, bk)
        NEEDBITS(n, bb, bk, in)
        andi    nd, bb, 0x1F
        addiu   nd, nd, 1
        DUMPBITS(n, bb, bk)
        li      n, 4
        NEEDBITS(n, bb, bk, in)
        andi    nb, bb, 0xF
        addiu   nb, nb, 4
        DUMPBITS(n, bb, bk)

        /* bit length code lengths, unsent ones are zero */
        or      j_, zero, nb
        la      border, gzip_border
        add     ll, sp, DYN_LL
        beqz    nb, unsent
sent:
        li      n, 3
        NEEDBITS(n, bb, bk, in)
        andi    v0, bb, 7
        lbu     v1, 0(border)
        sll     v1, v1, 2
        addu    v1, v1, ll
        sw      v0, 0(v1)
        DUMPBITS(n, bb, bk)
        addiu   border, border, 1
        addiu   nb, nb, -1
        bnez    nb, sent
        bgeu    j_, BORDER_CODES, border_table
unsent:
        lbu     v1, 0(border)
        sll     v1, v1, 2
        addu    v1, v1, ll
        sw      zero, 0(v1)
        addiu   border, border, 1
        addiu   j_, j_, 1
        blt     j_, BORDER_CODES, unsent

border_table:
        /* huft_build(ll, 19, 19, NULL, NULL, &tl, &bl) with bl = 7 */
        li      bl, 7
        sw      bl, DYN_BL(sp)
        add     a0, sp, DYN_LL
        li      a1, BORDER_CODES
        li      a2, BORDER_CODES
        li      a3, 0
        sw      zero, DYN_E(sp)
        add     t0, sp, DYN_TL
        sw      t0, DYN_T(sp)
        add     t1, sp, DYN_BL
        sw      t1, DYN_M(sp)
        jal     huft_build

        /* literal and distance code lengths */
        add     t0, sp, DYN_TL
        lw      tl, 0(t0)
        add     t1, sp, DYN_BL
        lw      bl, 0(t1)
        la      v0, gzip_mask_bits
        sll     v1, bl, 1
        add     v0, v0, v1
        add     left, nl, nd
        lh      mask, 0(v0)
        add     ll, sp, DYN_LL
        li      len, 0
EXPORT(inflateDecodeCodeLengths)
        beqz    left, lengths_done
        NEEDBITS(bl, bb, bk, in)
        and     v0, bb, mask
        sll     v0, v0, HUFT_SHIFT
        addu    t1, tl, v0
        lhu     t0, HUFT_N(t1)
        lbu     v0, HUFT_B(t1)
        DUMPBITS(v0, bb, bk)
        blt     t0, 16, literal_length
        beq     t0, 16, repeat_last
        beq     t0, 17, repeat_zero_short

        /* 18: 11 to 138 zero lengths */
        li      n, 7
        NEEDBITS(n, bb, bk, in)
        andi    j_, bb, 0x7F
        addiu   j_, j_, 11
        DUMPBITS(n, bb, bk)
        subu    left, left, j_
1:      sw      zero, 0(ll)
        addiu   ll, ll, 4
        addiu   j_, j_, -1
        bnez    j_, 1b
        li      len, 0
        j       inflateDecodeCodeLengths

literal_length:
        sw      t0, 0(ll)
        addiu   ll, ll, 4
        addiu   left, left, -1
        or      len, zero, t0
        j       inflateDecodeCodeLengths

        /* 16: repeat the last length 3 to 6 times */
repeat_last:
        li      n, 2
        NEEDBITS(n, bb, bk, in)
        andi    j_, bb, 3
        addi    j_, j_, 3
        DUMPBITS(n, bb, bk)
        subu    left, left, j_
1:      sw      len, 0(ll)
        addiu   ll, ll, 4
        addiu   j_, j_, -1
        bnez    j_, 1b
        j       inflateDecodeCodeLengths

        /* 17: 3 to 10 zero lengths */
repeat_zero_short:
        li      n, 3
        NEEDBITS(n, bb, bk, in)
        andi    j_, bb, 7
        addi    j_, j_, 3
        DUMPBITS(n, bb, bk)
        subu    left, left, j_
1:      sw      zero, 0(ll)
        addiu   ll, ll, 4
        addiu   j_, j_, -1
        bnez    j_, 1b
        li      len, 0
        j       inflateDecodeCodeLengths

lengths_done:
        sw      in, rzip_inflate_input
        sw      bb, rzip_bit_buffer
        sw      bk, rzip_num_bits

        /* huft_build(ll, nl, 257, cplens, cplext, &tl, &bl) */
        li      t0, LBITS
        sw      t0, DYN_BL(sp)
        add     a0, sp, DYN_LL
        or      a1, zero, nl
        li      a2, LITERAL_CODES
        la      a3, gzip_cplens
        la      v0, gzip_cplext
        sw      v0, DYN_E(sp)
        add     v1, sp, DYN_TL
        sw      v1, DYN_T(sp)
        add     t0, sp, DYN_BL
        sw      t0, DYN_M(sp)
        jal     huft_build

        /* huft_build(ll + nl, nd, 0, cpdist, cpdext, &td, &bd) */
        li      t0, DBITS
        sw      t0, DYN_BD(sp)
        add     a0, sp, DYN_LL
        sll     v0, nl, 2
        addu    a0, a0, v0
        or      a1, zero, nd
        li      a2, 0
        la      a3, gzip_cpdist
        la      v0, gzip_cpdext
        sw      v0, DYN_E(sp)
        add     v1, sp, DYN_TD
        sw      v1, DYN_T(sp)
        add     t0, sp, DYN_BD
        sw      t0, DYN_M(sp)
        jal     huft_build

        lw      a0, DYN_TL(sp)
        lw      a1, DYN_TD(sp)
        lw      a2, DYN_BL(sp)
        lw      a3, DYN_BD(sp)
        jal     inflate_codes

        lw      ra, 0x30(sp)
        lw      s4, 0x2C(sp)
        lw      s3, 0x28(sp)
        lw      s2, 0x24(sp)
        lw      s1, 0x20(sp)
        lw      s0, 0x1C(sp)
        addu    sp, sp, DYN_FRAME
        j       ra
END(inflate_dynamic)

#undef n
#undef j_
#undef nb
#undef len
#undef bl
#undef tl
#undef ll
#undef mask
#undef left
#undef border
#undef nd
#undef nl
#undef bb
#undef bk
#undef in

/*
 * void inflate_fixed(void)
 *
 * Build the tables that DEFLATE defines for type 1 blocks and decode.
 */
#define FIX_FRAME       0x530
#define FIX_E           16
#define FIX_T           20
#define FIX_M           24
#define FIX_RA          0x1C
#define FIX_TL          0x20
#define FIX_BL          0x24
#define FIX_TD          0x28
#define FIX_BD          0x2C
#define FIX_LBITS       0x38    /* see the note at the stores */
#define FIX_DBITS       0x40
#define FIX_LL          0x44

#define count   t0
#define len     t1
#define ll      t3

/* Store len in the next four entries */
#define PUT4                     \
        sw      len, 0(ll)      ;\
        sw      len, 4(ll)      ;\
        sw      len, 8(ll)      ;\
        sw      len, 12(ll)

/* Fill 4 * quads entries */
#define FILL(quads, bits)        \
        li      count, quads    ;\
        li      len, bits       ;\
1:      PUT4                    ;\
        addiu   ll, ll, 16      ;\
        addiu   count, count, -1 ;\
        bnez    count, 1b

NESTED(inflate_fixed, FIX_FRAME, ra)
        subu    sp, sp, FIX_FRAME
        sw      ra, FIX_RA(sp)

        add     ll, sp, FIX_LL
        FILL(36, 8)             /* 0..143 */
        FILL(28, 9)             /* 144..255 */
        FILL(6, 7)              /* 256..279 */
        li      len, 8          /* 280..287 */
        PUT4
        sw      len, 16(ll)
        sw      len, 20(ll)
        sw      len, 24(ll)
        sw      len, 28(ll)

        /* The lookup bits are stored in inflate_dynamic's slots, while
         * huft_build is given FIX_BL and FIX_BD, which stay uninitialized.
         */
        li      t0, 7
        sw      t0, FIX_LBITS(sp)
        add     a0, sp, FIX_LL
        li      a1, FIXED_LITERALS
        li      a2, LITERAL_CODES
        la      a3, gzip_cplens
        la      v0, gzip_cplext
        sw      v0, FIX_E(sp)
        add     v1, sp, FIX_TL
        sw      v1, FIX_T(sp)
        add     t0, sp, FIX_BL
        sw      t0, FIX_M(sp)
        jal     huft_build

        add     ll, sp, FIX_LL
        li      count, FIXED_DISTANCES / 3
        li      len, 5
1:      sw      len, 0(ll)
        sw      len, 4(ll)
        sw      len, 8(ll)
        addiu   ll, ll, 12
        addiu   count, count, -1
        bnez    count, 1b

        sw      len, FIX_DBITS(sp)
        add     a0, sp, FIX_LL
        li      a1, FIXED_DISTANCES
        li      a2, 0
        la      a3, gzip_cpdist
        la      v0, gzip_cpdext
        sw      v0, FIX_E(sp)
        add     v1, sp, FIX_TD
        sw      v1, FIX_T(sp)
        add     t0, sp, FIX_BD
        sw      t0, FIX_M(sp)
        jal     huft_build

        lw      a0, FIX_TL(sp)
        lw      a1, FIX_TD(sp)
        lw      a2, FIX_BL(sp)
        lw      a3, FIX_BD(sp)
        jal     inflate_codes

        lw      ra, FIX_RA(sp)
        addu    sp, sp, FIX_FRAME
        j       ra
END(inflate_fixed)

#undef count
#undef len
#undef ll

/*
 * void inflate_stored(void)
 *
 * Copy an uncompressed block. The complement of the length is discarded
 * without being checked. A length of zero is not handled: the copy would
 * run past the end, since it tests the count after each four bytes.
 */
#define n       t0
#define count   t1
#define bb      t4
#define bk      t5
#define out     t6
#define in      t7

LEAF(inflate_stored)
        lw      in, rzip_inflate_input
        lw      out, rzip_inflate_output
        lw      bb, rzip_bit_buffer
        lw      bk, rzip_num_bits

        /* go to a byte boundary */
        andi    n, bk, 7
        DUMPBITS(n, bb, bk)

        li      n, 16
        NEEDBITS(n, bb, bk, in)
        andi    count, bb, 0xFFFF
        DUMPBITS(n, bb, bk)
        NEEDBITS(n, bb, bk, in)
        DUMPBITS(n, bb, bk)

        COPY(out, in, count, t2, t2, t3, stored_done)
stored_done:
        sw      in, rzip_inflate_input
        sw      out, rzip_inflate_output
        sw      bb, rzip_bit_buffer
        sw      bk, rzip_num_bits
        j       ra
END(inflate_stored)

#undef n
#undef count
#undef bb
#undef bk
#undef out
#undef in

/*
 * void inflate_codes(huft *tl, huft *td, s32 bl, s32 bd)
 *
 * Decode literals and matches until the end of block code.
 */
#define tl      a0
#define td      a1
#define bl      a2
#define bd      a3
#define masks   t3
#define md      t4
#define ml      t5
#define count   t6
#define t       t7
#define e       t8
#define bb      t9
#define bk      s0
#define out     s1
#define in      s2

/* dst = b & mask_bits[e] */
#define EXTRA_BITS(dst)          \
        sll     v0, e, 1        ;\
        addu    v0, v0, masks   ;\
        lhu     dst, 0(v0)      ;\
        and     dst, dst, bb

LEAF(inflate_codes)
        subu    sp, sp, 16
        sw      s2, 8(sp)
        sw      s1, 4(sp)
        sw      s0, 0(sp)
        lw      in, rzip_inflate_input
        lw      out, rzip_inflate_output
        lw      bb, rzip_bit_buffer
        lw      bk, rzip_num_bits

        la      masks, gzip_mask_bits
        sll     v0, bl, 1
        addu    v1, masks, v0
        lhu     ml, 0(v1)
        sll     t0, bd, 1
        addu    t1, masks, t0
        lhu     md, 0(t1)

EXPORT(inflateDecodeNextSymbol)
        NEEDBITS(bl, bb, bk, in)
        and     v0, bb, ml
        HUFT_ENTRY(t, tl, v0)
        lbu     e, HUFT_E(t)
        ble     e, E_LITERAL, code_found
code_next_table:
        lb      v1, HUFT_B(t)
        DUMPBITS(v1, bb, bk)
        addi    e, e, -16
        NEEDBITS(e, bb, bk, in)
        EXTRA_BITS(t1)
        lw      t0, HUFT_T(t)
        sll     t1, t1, HUFT_SHIFT
        add     t, t0, t1
        lbu     e, HUFT_E(t)
        bgtu    e, E_LITERAL, code_next_table
code_found:
        lbu     v0, HUFT_B(t)
        DUMPBITS(v0, bb, bk)
        bne     e, E_LITERAL, not_literal
        lhu     v0, HUFT_N(t)
        sb      v0, 0(out)
        addiu   out, out, 1
        j       inflateDecodeNextSymbol

not_literal:
        beq     e, E_EOB, codes_done

        /* match length */
        NEEDBITS(e, bb, bk, in)
        EXTRA_BITS(t1)
        lhu     t0, HUFT_N(t)
        addu    count, t0, t1
        DUMPBITS(e, bb, bk)

        /* match distance */
        NEEDBITS(bd, bb, bk, in)
        and     v0, md, bb
        HUFT_ENTRY(t, td, v0)
        lbu     e, HUFT_E(t)
        ble     e, E_LITERAL, distance_found
distance_next_table:
        lbu     t0, HUFT_B(t)
        DUMPBITS(t0, bb, bk)
        addi    e, e, -16
        NEEDBITS(e, bb, bk, in)
        EXTRA_BITS(t1)
        lw      t0, HUFT_T(t)
        HUFT_ENTRY(t, t0, t1)
        lbu     e, HUFT_E(t)
        bgtu    e, E_LITERAL, distance_next_table
distance_found:
        lbu     v0, HUFT_B(t)
        DUMPBITS(v0, bb, bk)
        NEEDBITS(e, bb, bk, in)
        EXTRA_BITS(t1)
        lhu     v1, HUFT_N(t)
        sub     t0, out, v1
        sub     t0, t0, t1
        DUMPBITS(e, bb, bk)

        COPY(out, t0, count, t2, t1, t2, inflateDecodeNextSymbol)
        j       inflateDecodeNextSymbol

codes_done:
        sw      in, rzip_inflate_input
        sw      out, rzip_inflate_output
        sw      bb, rzip_bit_buffer
        sw      bk, rzip_num_bits
        lw      s2, 8(sp)
        lw      s1, 4(sp)
        lw      s0, 0(sp)
        addu    sp, sp, 16
        j       ra
END(inflate_codes)
