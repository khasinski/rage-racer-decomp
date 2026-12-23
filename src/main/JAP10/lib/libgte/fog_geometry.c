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

/*
 * Original PSY-Q hardware initialiser.  The COP0/COP2 transfers are the
 * hardware interface, while the two symbols keep the JAP10 layout movable.
 */
void InitGeom(void) {
    asm volatile(
        ".set noreorder\n"
        ".set noat\n"
        "lui $1,%hi(g_InitGeomSavedRa)\n"
        "sw $31,%lo(g_InitGeomSavedRa)($1)\n"
        ".word 0x0C000000\n"
        ".reloc .-4,R_MIPS_26,_patch_gte\n"
        "nop\n"
        "lui $31,%hi(g_InitGeomSavedRa)\n"
        "lw $31,%lo(g_InitGeomSavedRa)($31)\n"
        "nop\n"
        "mfc0 $2,$12\n"
        "lui $3,0x4000\n"
        "or $2,$2,$3\n"
        "mtc0 $2,$12\n"
        "nop\n"
        "addiu $8,$0,0x155\n"
        "ctc2 $8,$29\n"
        "nop\n"
        "addiu $8,$0,0x100\n"
        "ctc2 $8,$30\n"
        "nop\n"
        "addiu $8,$0,0x3E8\n"
        "ctc2 $8,$26\n"
        "nop\n"
        "addiu $8,$0,0xEF9E\n"
        "ctc2 $8,$27\n"
        "nop\n"
        "lui $8,0x140\n"
        "ctc2 $8,$28\n"
        "nop\n"
        "ctc2 $0,$24\n"
        "ctc2 $0,$25\n"
        "nop");
}
