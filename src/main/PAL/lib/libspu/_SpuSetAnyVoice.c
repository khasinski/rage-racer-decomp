#include <sys/types.h>

#include "common.h"
#include "psyq/spu.h"
#include "psyq/spu_internal.h"

u_long _SpuSetAnyVoice(long mode, u_long voiceBits, long regLow, long regHigh) {
    volatile u_short *reg_hi = (volatile u_short *)g_SpuRegBase + regHigh;
    volatile u_short *reg_lo = (volatile u_short *)g_SpuRegBase + regLow;
    u_long voices = ((*reg_hi & 0xFF) << 16) | *reg_lo;

    switch (mode) {
    case 1:
        voices |= voiceBits & 0xFFFFFF;
        *reg_lo |= voiceBits;
        *reg_hi |= (voiceBits >> 16) & 0xFF;
        break;
    case 0:
        voices &= ~(voiceBits & 0xFFFFFF);
        *reg_lo &= ~voiceBits;
        *reg_hi &= ~((voiceBits >> 16) & 0xFF);
        break;
    }
    return voices & 0xFFFFFF;
}
