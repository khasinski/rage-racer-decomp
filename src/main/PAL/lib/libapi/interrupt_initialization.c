#include "psyq/kernel.h"

/* The register save is setjmp, and has to be called by that name for the
 * compiler to treat it as one. */
long setjmp(void *env) __asm__("SaveKernelRegisters");

void *InitKernelInterrupts(void) {
    if (g_IntrEnv.initialized) {
        return 0;
    }
    *g_IrqStatus = *g_IrqMask = 0;
    *g_KernelDpcr = 0x33333333;
    clearKernelInterruptState((u_long *)&g_IntrEnv, sizeof(IntrEnv) / 4);
    if (setjmp(g_IntrEnv.jmpBuf) != 0) {
        intrDispatch();
    }
    g_IntrEnv.jmpBuf[1] = (u_long)&g_IntrEnv.stack[1004];
    HookEntryInt(g_IntrEnv.jmpBuf);
    g_IntrEnv.initialized = 1;
    g_IntrRpNode[5] = (KernelCallback)startIntrVSync();
    g_IntrRpNode[1] = (KernelCallback)startIntrDMA();
    SysEnqIntRP(g_IntrRpNode);
    ExitCriticalSection();
    return &g_IntrEnv;
}
