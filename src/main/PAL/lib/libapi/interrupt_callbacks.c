#include <sys/types.h>

#include "common.h"
#include "psyq/kernel.h"

typedef KernelCallback Callback;

Callback SetKernelInterruptCallback(long irq, Callback handler) {
    Callback previous = g_IntrEnv.handlers[irq];
    long mask;

    if (handler != previous && g_IntrEnv.initialized) {
        mask = *g_IrqMask;
        *g_IrqMask = 0;
        if (handler != 0) {
            g_IntrEnv.handlers[irq] = handler;
            mask |= 1 << irq;
            g_IntrEnv.enabledMask |= 1 << irq;
        } else {
            g_IntrEnv.handlers[irq] = handler;
            mask &= ~(1 << irq);
            g_IntrEnv.enabledMask &= ~(1 << irq);
        }
        if (irq == 0) {
            ChangeClearRCnt(handler == 0);
            ChangeClearInterruptMask(3, handler == 0);
        }
        if (irq == 4) {
            ChangeClearInterruptMask(0, handler == 0);
        }
        if (irq == 5) {
            ChangeClearInterruptMask(1, handler == 0);
        }
        if (irq == 6) {
            ChangeClearInterruptMask(2, handler == 0);
        }
        *g_IrqMask = mask;
    }
    return previous;
}
