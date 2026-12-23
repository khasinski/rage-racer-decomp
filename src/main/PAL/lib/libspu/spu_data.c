#include <sys/types.h>

#include "common.h"
#include "psyq/spu.h"
#include "psyq/spu_internal.h"
#include "psyq/spu_internal_types.h"

long g_UnusedSpuStartWord = 0;

long g_SpuTransferMode = 0;

long g_SpuRevState = 0;

long g_SpuRevReserveWa = 0;

long g_SpuRevWorkAreaAddr = 0;

s32 g_UnusedSpuRevWord = 0;

SpuRevAttrState g_SpuRevAttr = { 0, 0, 0, 0, 0 };

u16 g_UnusedSpuVoicePitches[] = {
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
};

long g_SpuTransferEvent = 0;

u_long g_SpuKeyStatus = 0;

long g_SpuZeroBuf[256] = { 0 };

long g_SpuIsStarted = 0;

long g_SpuWaitCount = 0;

u_short g_SpuTransferStartAddr = 0;

volatile SpuRegisterMap *g_SpuRegBase = (volatile SpuRegisterMap *)0x1F801C00;

volatile u_long *g_SpuDmaMadr = (volatile u_long *)0x1F8010C0;

volatile u_long *g_SpuDmaBcr = (volatile u_long *)0x1F8010C4;

volatile u_long *g_SpuDmaChcr = (volatile u_long *)0x1F8010C8;

volatile long *g_SpuDpcr = (volatile long *)0x1F8010F0;

volatile u_long *g_SpuDelayReg = (volatile u_long *)0x1F801014;

long g_SpuTransferByIo = 0;

long g_SpuInTransfer = 0;

long g_SpuMemMode = 2;

long _spu_mem_mode_unitM = 3;

long g_SpuMemModeUnit = 8;

long _spu_mem_mode_plus = 7;

long g_SpuTransferCompleted = 1;

void (* volatile g_SpuTransferCallback)(void) = 0;

void (* volatile g_SpuIrqCallback)(void) = 0;

long g_SpuDummyAdpcmBlock[] = { 0x7070707, 0x7070707, 0x7070707, 0x7070707 };

long g_SpuTransferIsRead = 0;

long g_SpuDmaTransferAddr = 0;

long g_SpuDmaBlockCount = 0;

long _spu_AllocBlockNum = 0;

long _spu_AllocLastNum = 0;

SpuMallocEntry *_spu_memList = 0;

long g_SpuRevWorkAreaStartAddr[] = {
    65534, 64296, 64536, 63224, 61956, 59972, 57640, 53240,
    53240, 63616,     2,  1240,   984,  2312,  3580,  5564,
     7896, 12296, 12296,  1920,
};

SpuReverbRegAttr g_SpuRevAttrTable[] = {
    {
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0,
    },
    {
             0,    125,     91,  28032,  21688, -16688,      0,      0,
        -17792,  22528,  21248,   1238,    819,   1008,    551,    884,
           495,    820,    437,      0,      0,      0,      0,      0,
             0,      0,      0,    436,    310,    184,     92, -32768,
        -32768,
    },
    {
             0,     51,     37,  28912,  20392, -17184,  17424, -16144,
        -25600,  21120,  20160,    996,    795,    932,    687,    882,
           614,    796,    605,    604,    398,    559,    309,    466,
           183,    399,    181,    180,    128,     76,     38, -32768,
        -32768,
    },
    {
             0,    177,    127,  28912,  20392, -17184,  17680, -16656,
        -19264,  21120,  20160,   2308,   1899,   2084,   1631,   1954,
          1558,   1900,   1517,   1516,   1070,   1295,    773,   1122,
           695,   1071,    613,    612,    434,    256,    128, -32768,
        -32768,
    },
    {
             0,    227,    169,  28512,  20392, -17184,  17680, -16656,
        -22912,  22144,  21184,   3579,   2904,   3337,   2620,   3033,
          2419,   2905,   2266,   2265,   1513,   2028,   1200,   1775,
           978,   1514,    797,    796,    568,    340,    170, -32768,
        -32768,
    },
    {
             0,    421,    313,  24576,  20480,  19456, -18432, -17408,
        -16384,  24576,  23552,   5562,   4539,   5314,   4285,   4540,
          3521,   4544,   3523,   3520,   2497,   3012,   1985,   2560,
          1741,   2498,   1473,   1472,   1050,    628,    314, -32768,
        -32768,
    },
    {
             0,    829,    561,  32256,  20480, -19456, -20480,  19456,
        -20480,  24576,  21504,   7894,   6705,   7444,   6203,   7106,
          5810,   6706,   5615,   5614,   4181,   4916,   3885,   4598,
          3165,   4182,   2785,   2784,   1954,   1124,    562, -32768,
        -32768,
    },
    {
             0,      1,      1,  32767,  32767,      0,      0,      0,
        -32512,      0,      0,   8191,   4095,   4101,      5,      0,
             0,   4101,      5,      0,      0,      0,      0,      0,
             0,      0,      0,   4100,   4098,      4,      2, -32768,
        -32768,
    },
    {
             0,      1,      1,  32767,  32767,      0,      0,      0,
             0,      0,      0,   8191,   4095,   4101,      5,      0,
             0,   4101,      5,      0,      0,      0,      0,      0,
             0,      0,      0,   4100,   4098,      4,      2, -32768,
        -32768,
    },
    {
             0,     23,     19,  28912,  20392, -17184,  17680, -16656,
        -31488,  24448,  21696,    881,    687,    741,    479,    688,
           471,    856,    618,    470,    286,    301,    177,    287,
            89,    416,    227,     88,     64,     40,     20, -32768,
        -32768,
    },
};
