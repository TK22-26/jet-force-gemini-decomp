#include "PR/R4300.h"
#include "sys/asm.h"
#include "sys/regdef.h"

/* Each nonzero halfword in the refraction buffer is a displacement and
 * a brightness adjustment. First resolve the samples while the screen
 * is intact, then copy just the affected runs back to the screen.
 * Skips in overlay 2 holds alternating byte counts to skip and copy.
 */
#define VIEW_BYTES (320*240*2)
#define BATCH 8
#define FRAME 72
#define RETURN 20

.globl refractBuffers
.lcomm refractBuffers, 8
.globl refractCurrentBuffer
.lcomm refractCurrentBuffer, 4
.globl refractDelay
.lcomm refractDelay, 4
.globl refractWhichBuffer
.lcomm refractWhichBuffer, 4

#define remaining t0
#define cursor    t1
#define screen    t2
#define limit     t3
#define runs      t4
#define record    t5
#define pair      t6
#define runStart  t7
#define skipStart t8
#define buffer    t9

/* Each pixel holds x in bits 15..11 and y in 5..1, both biased by 16.
 * Brightness in 10..6 adds the same value to the green and blue fields.
 * The addition wraps at 16 bits. There is no per-channel saturation. */
#define UNPACK \
    srl     a1, a0, 11; \
    sll     a2, a0, 26; \
    srl     a2, a2, 27; \
    andi    a3, a0, 0x7c0
#define CENTER \
    addiu   a1, a1, -16; \
    addiu   a2, a2, -16
#define BRIGHTNESS \
    srl     v0, a3, 5; \
    addu    v0, v0, a3
#define STORE_PIXEL(offset) \
    lhu     a0, offset(a0); \
    addu    a0, a0, v0; \
    sh      a0, offset(cursor)

#define PROBE(i, hit)              \
    lw      pair, (4*i)(cursor);   \
    bnez    pair, hit

#define TRAILING_SKIP              \
    bgeu    skipStart, limit, copy; \
    subu    a1, cursor, skipStart;  \
    b       finishSkip

#define FOUND(label, i)            \
label:                             \
    addiu   cursor, cursor, (4*i); \
    bltu    cursor, limit, found;  \
    TRAILING_SKIP

#define WORD(i)                    \
    lw      pair, (4*i)(cursor);   \
    sw      pair, (4*i)(screen)

.text
LEAF(refractOutputAssembler)
    lw      a0, refractDelay
    beqz    a0, ready
    addiu   a0, a0, -1
    sw      a0, refractDelay
    jr      ra

ready:
    addiu   sp, sp, -FRAME
    sw      ra, RETURN(sp)
    lw      a0, refractWhichBuffer
    sll     a0, a0, 2
    lw      buffer, refractBuffers(a0)
    beqz    buffer, done
    move    cursor, buffer
    lw      screen, currentScreen
    addu    limit, cursor, VIEW_BYTES
    la      runs, Skips
    move    record, runs
    move    skipStart, cursor

/* Test eight adjacent words before checking the end pointer. After a
 * run the probes can extend up to seven words beyond the visible area.
 * Preserve the original order of the loads and the different exits. */
scan:
    PROBE(0, found)
    PROBE(1, hit1)
    PROBE(2, hit2)
    PROBE(3, hit3)
    PROBE(4, hit4)
    PROBE(5, hit5)
    PROBE(6, hit6)
    PROBE(7, hit7)
    addiu   cursor, cursor, (BATCH*4)
    bltu    cursor, limit, scan
    TRAILING_SKIP
    FOUND(hit1, 1)
    FOUND(hit2, 2)
    FOUND(hit3, 3)
    FOUND(hit4, 4)
    FOUND(hit5, 5)
    FOUND(hit6, 6)
    FOUND(hit7, 7)
found:
    subu    a0, cursor, skipStart
    addu    screen, screen, a0
    sw      a0, 0(record)
    addiu   record, record, 4
    move    runStart, screen
sample:
    /* A zero halfword in a nonzero pair stays zero when the pair is copied. */
    /* Row stride is 512 + 128, column stride is two bytes. */
    srl     a0, pair, 16
    beqz    a0, rightPixel
    UNPACK
    CENTER
    BRIGHTNESS
    sll     a1, a1, 1
    sll     a0, a2, 7
    sll     a3, a2, 9
    addu    a1, a1, screen
    addu    a2, a0, a3
    addu    a0, a1, a2
    STORE_PIXEL(0)
rightPixel:
    andi    a0, pair, 0xffff
    beqz    a0, nextWord
    UNPACK
    CENTER
    BRIGHTNESS
    sll     a1, a1, 1
    sll     a0, a2, 7
    sll     a3, a2, 9
    addu    a1, a1, screen
    addu    a2, a0, a3
    addu    a0, a1, a2
    STORE_PIXEL(2)
nextWord:
    addiu   cursor, cursor, 4
    bltu    cursor, limit, nextSample
    subu    a0, cursor, skipStart
    sw      a0, 0(record)
    addiu   record, record, 4
    b       finishRun
nextSample:
    lw      pair, 0(cursor)
    addiu   screen, screen, 4
    bnez    pair, sample
finishRun:
    /* The next scan starts past the zero word that ended this run. */
    move    skipStart, cursor
    addiu   cursor, cursor, 4
    subu    a0, screen, runStart
    sw      a0, 0(record)
    addiu   record, record, 4
    bltu    cursor, limit, scan
    bgeu    skipStart, limit, copy
    subu    a1, cursor, skipStart
finishSkip:
    sw      a1, 0(record)

/* The second pass copies groups of eight and then any last words. */
copy:
    lw      a0, 0(runs)
    lw      a1, currentScreen
    addu    cursor, buffer, a0
    addu    screen, a1, a0
    bgeu    cursor, limit, done
    la      record, Skips
    addiu   record, record, 4
copyRun:
    lw      remaining, 0(record)
    addiu   record, record, 4
    div     remaining, remaining, 4
    blt     remaining, BATCH, copyWord
copyBatch:
    WORD(0)
    WORD(1)
    WORD(2)
    WORD(3)
    WORD(4)
    WORD(5)
    WORD(6)
    WORD(7)
    addiu   cursor, cursor, (BATCH*4)
    addiu   screen, screen, (BATCH*4)
    addiu   remaining, remaining, -BATCH
    bgeu    remaining, BATCH, copyBatch
    beqz    remaining, advance
copyWord:
    WORD(0)
    addiu   remaining, remaining, -1
    addiu   cursor, cursor, 4
    addiu   screen, screen, 4
    bnez    remaining, copyWord
advance:
    lw      a0, 0(record)
    addiu   record, record, 4
    addu    cursor, cursor, a0
    addu    screen, screen, a0
    bltu    cursor, limit, copyRun
    b       done
done:
    lw      ra, RETURN(sp)
    addiu   sp, sp, FRAME
    jr      ra
END(refractOutputAssembler)

