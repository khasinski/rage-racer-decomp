#include "common.h"


void SetFogNear(s32 near, s32 projection) {
    SetDQA(-((near * 5) << 6) / projection);
    SetDQB(0x1400000);
}


/* CORDIC in hyperbolic mode. x and y hold every step; step 4 runs twice, which
 * the hyperbolic iteration needs in order to converge. */
s32 CordicRotate(s32 value) {
    s32 x[8];
    s32 y[8];
    s32 i;
    s32 temp;
    s32 nextX;
    s32 nextY;
    s32 lastX;

    x[1] = value + 0x5D50AD;
    y[1] = value - 0x5D50AD;

    for (i = 1; i < 7; i++) {
        if (i != 4) {
            temp = y[i];
            if (temp >= 0) {
                x[i + 1] = x[i] - (temp >> i);
                y[i + 1] = y[i] - (x[i] >> i);
            } else {
                x[i + 1] = (temp >> i) + x[i];
                y[i + 1] = (x[i] >> i) + y[i];
            }
        } else {
            temp = y[4];
            if (temp >= 0) {
                lastX = x[4];
                nextX = lastX - (temp >> 4);
                nextY = temp - (lastX >> 4);
                x[4] = nextX;
                y[4] = nextY;
                if (nextY >= 0) {
                    x[5] = nextX - (nextY >> 4);
                    y[5] = nextY - (nextX >> 4);
                } else {
                    x[5] = (nextY >> 4) + nextX;
                    y[5] = (nextX >> 4) + nextY;
                }
            } else {
                lastX = x[4];
                nextX = (temp >> 4) + lastX;
                nextY = (lastX >> 4) + temp;
                x[4] = nextX;
                y[4] = nextY;
                if (nextY >= 0) {
                    x[5] = nextX - (nextY >> 4);
                    y[5] = nextY - (nextX >> 4);
                } else {
                    x[5] = (nextY >> 4) + nextX;
                    y[5] = (nextX >> 4) + nextY;
                }
            }
        }
    }

    return x[7];
}

s32 SquareRoot12(s32 square) {
    s32 bits;
    s32 shift;
    s32 value;
    s32 ret;

    if (square == 0) {
        return 0;
    }

    bits = 8 - Lzc(square);
    if (bits >= 0) {
        shift = bits >> 1;
        value = square >> (shift * 2);
    } else {
        shift = (bits >> 1) + 1;
        value = square << -(((bits >> 1) + 1) * 2);
    }

    shift -= 6;
    if (shift < 0) {
        ret = CordicRotate(value) >> -shift;
    } else {
        ret = CordicRotate(value) << shift;
    }

    return ret;
}

/* InitGeom: COP0 and GTE control registers, hand-written in the original.
 * Excluded from progress. See src/main/PAL/lib/libgte/fog_geometry.s. */
HANDWRITTEN_ASM("src/main/PAL/lib/libgte", fog_geometry);

/*
 * HANDWRITTEN_ASM - excluded from progress; see README.md.
 *
 * Symbol:   SquareRoot0
 * Address:  0x800689A8 (PAL/main, retail range [0x591A8, 0x5922C))
 * Reason:   GTE-LZC fixed-point square-root helper. Reads leading-sign-bit
 *           count from LZCR ($31), normalises the operand by an even shift,
 *           looks up a mantissa table at 0x80094B1C, then rescales by half the
 *           exponent. The algorithm is expressible in C, but the retail bytes
 *           are not compiler output.
 * Evidence:
 *   - `li at,32; beq v0,at` holds $1 (assembler temp) as a live comparison
 *     operand across the branch. GCC reserves $1 and never allocates it to a
 *     value -> invalid register for compiler-generated C.
 *   - Trapping `addi`/`sub` (4x: 0x2c,0x34,0x4c,0x54). The rebuilt cc1-psx
 *     (both 2.6.3 and 2.7.2) only ever emits non-trapping `addiu`/`subu`;
 *     verified against every committed matched function.
 *   - Dead `andi t0,v0,1` (0x1c): result never consumed; no -O2 compiler
 *     emits a pure dead computation here.
 *   - Unconditional `b` (beq $0,$0) at 0x44 where the compiler emits `j`.
 *   - Unfilled branch delay slots (nop at 0x18 after beq, 0x3c after bltz).
 *   - Two independent `jr ra` epilogues (0x74 and 0x7c) rather than a single
 *     shared/cross-jumped return.
 * Why C+PSYQ macros are insufficient: the trapping arithmetic and the live use
 *   of $1 cannot be produced by the available compilers, so no C source can be
 *   byte-exact. A register-pinned C rewrite reaches the correct registers and
 *   algorithm but still floors at ~22 instruction diffs from these tool-level
 *   differences.
 * Current representation: generated assembly stub (INCLUDE_ASM).
 * Revisit condition: an original PSY-Q ccpsx (trapping-arith) cc1 becomes
 *   available to the build, or the routine is confirmed as a shippable
 *   library .s.
 */
