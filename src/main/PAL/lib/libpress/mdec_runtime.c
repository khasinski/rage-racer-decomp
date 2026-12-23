#include <sys/types.h>
#include <stdio.h>

#include "common.h"
#include "psyq/cd.h"
#include "psyq/press_internal.h"

void MDEC_reset(long mode) {
    switch (mode) {
    case 0:
        *g_MdecCtrlReg = 0x80000000;
        *g_MdecInDmaChcr = 0;
        *g_MdecOutDmaChcr = 0;
        *g_MdecCtrlReg = 0x60000000;
        MDEC_in((volatile u_long *)g_MdecQuantCmd, 0x20);
        MDEC_in((volatile u_long *)g_MdecIdctCmd, 0x20);
        break;
    case 1:
        *g_MdecCtrlReg = 0x80000000;
        *g_MdecInDmaChcr = 0;
        *g_MdecOutDmaChcr = 0;
        *g_MdecOutDmaChcr;
        *g_MdecCtrlReg = 0x60000000;
        break;
    default:
        printf("MDEC_rest:bad option(%d)\n", mode);
        break;
    }
}

void MDEC_in(volatile u_long *buf, long words) {
    MDEC_in_sync();
    *g_MdecDpcr |= 0x88;
    *g_MdecInDmaMadr = (u_long)(buf + 1);
    *g_MdecInDmaBcr = ((u_long)words >> 5 << 16) | 0x20;
    *g_MdecCmdReg = *buf;
    *g_MdecInDmaChcr = 0x01000201;
}

void MDEC_out(volatile u_long *buf, long words) {
    MDEC_out_sync();
    *g_MdecDpcr |= 0x88;
    *g_MdecOutDmaChcr = 0;
    *g_MdecOutDmaMadr = (u_long)buf;
    *g_MdecOutDmaBcr = ((u_long)words >> 5 << 16) | 0x20;
    *g_MdecOutDmaChcr = 0x01000200;
}

long MDEC_in_sync(void) {
    volatile long timeout;

    timeout = 0x100000;
    if (*g_MdecCtrlReg & 0x20000000) {
        do {
            if (--timeout == -1) {
                MDEC_timeout("MDEC_in_sync");
                return -1;
            }
        } while (*g_MdecCtrlReg & 0x20000000);
    }
    return 0;
}

long MDEC_out_sync(void) {
    volatile long timeout;

    timeout = 0x100000;
    if (*g_MdecOutDmaChcr & 0x01000000) {
        do {
            if (--timeout == -1) {
                MDEC_timeout("MDEC_out_sync");
                return -1;
            }
        } while (*g_MdecOutDmaChcr & 0x01000000);
    }
    return 0;
}

static __inline__ void PrintMdecState(void) {
    u_long status;

    status = *g_MdecCtrlReg;
    printf("\t DMA=(%d,%d), ADDR=(0x%08x->0x%08x)\n", (*g_MdecInDmaChcr >> 24) & 1, (*g_MdecOutDmaChcr >> 24) & 1, *g_MdecInDmaMadr, *g_MdecOutDmaMadr);
    printf("\t FIFO=(%d,%d),BUSY=%d,DREQ=(%d,%d),RGB24=%d,STP=%d\n",
                  (~status >> 31) & 1,
                  (status >> 30) & 1,
                  (status >> 29) & 1,
                  (status >> 28) & 1,
                  (status >> 27) & 1,
                  (status >> 25) & 1,
                  (status >> 23) & 1);
}

long MDEC_timeout(u_char *name) {
    register long ret;

    printf("%s timeout:\n", name);
    PrintMdecState();

    *g_MdecCtrlReg = 0x80000000;
    *g_MdecInDmaChcr = 0;
    *g_MdecOutDmaChcr = 0;

    ret = 0;
    *g_MdecOutDmaChcr;
    *g_MdecCtrlReg = 0x60000000;

    return ret;
}

#if !defined(VERSION_NTSC)
/* The VLC decoder and the buffer-size word the original placed inside
 * .text. See src/main/PAL/lib/libpress/mdec_runtime.s. */
HANDWRITTEN_ASM("src/main/PAL/lib/libpress", mdec_runtime);
#endif
