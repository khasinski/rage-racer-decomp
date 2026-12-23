#include <sys/types.h>

#include "common.h"
#include "psyq/cd_internal.h"
#include "psyq/kernel.h"
#include "psyq/press_internal.h"

volatile u32 *g_InterruptStatus = (volatile u32 *)0x1F801018;

volatile u32 *g_InterruptMask = (volatile u32 *)0x1F801020;

volatile u_long *g_DmaDpcr = (volatile u_long *)0x1F8010F0;

u_char *g_DmaDicr = (u_char *)0x1F8010F4;

volatile u32 *g_MdecOutDmaControl = (volatile u32 *)0x1F801098;

volatile u32 *g_UnusedMdecOutDmaMadr = (volatile u32 *)0x1F801090;

volatile u32 *g_UnusedGpuDmaChcr = (volatile u32 *)0x1F8010A8;

volatile u32 *g_UnusedGpuDmaMadr = (volatile u32 *)0x1F8010A0;

volatile u32 *g_CdDmaControl = (volatile u32 *)0x1F8010B8;

volatile u32 *g_UnusedCdDmaMadr = (volatile u32 *)0x1F8010B0;

volatile u32 *g_UnusedPioDmaChcr = (volatile u32 *)0x1F8010D8;

volatile u32 *g_UnusedPioDmaMadr = (volatile u32 *)0x1F8010D0;

volatile u32 *g_UnusedIrqStatus = (volatile u32 *)0x1F801070;

volatile u32 *g_UnusedIrqMask = (volatile u32 *)0x1F801074;

s32 g_StInterruptState = 0;

s32 g_UnusedStWord = 0;

volatile long *g_VSyncGpuStat = (volatile long *)0x1F801814;

volatile long *g_Timer1CountReg = (volatile long *)0x1F801110;

volatile long g_VSyncTimerBase = 0;

long g_VSyncCountBase = 0;

u_short g_IntrState[] = { 0, 0 };

KernelCallback g_IntrCallbacks[11] = { 0 };

u_short g_IntrCallbackMask = 0;

u_short g_IntrSavedIrqMask = 0;

u_long g_IntrSavedDpcr = 0;

u_long g_UnusedIntrWord = 0;

u_short g_IntrJmpBufSp[2070] = { 0 };

void *g_IntrOperations[] = {
    "$Id: intr.c,v 1.73 1995/11/10 05:29:40 suzu Exp $",
    0,
    SetKernelInterruptCallback,
    InitKernelInterrupts,
    StopKernelInterrupts,
    0,
    StartKernelInterrupts,
    g_IntrState,
};

KernelCallback *g_IntrRpNode = g_IntrOperations;

volatile u_short *g_IrqStatus = (volatile u_short *)0x1F801070;

volatile u_short *g_IrqMask = (volatile u_short *)0x1F801074;

volatile u_long *g_KernelDpcr = (volatile u_long *)0x1F8010F0;

long g_IntrStuckCount = 0;

void *g_VSyncCallbacks[8] = { 0 };

volatile long g_VSyncCount = 0;

u_long *g_Timer1ModeReg = (u_long *)0x1F801114;

volatile u_long *g_DmaIrqControl = (volatile u_long *)0x1F8010F4;

u_long g_DmaCallbacks[8] = { 0 };

u_long *g_DmaChannelRegs = (u_long *)0x1F801080;

long g_DmaInterruptState = 0;

#if !defined(VERSION_DEMO)
/* What the SN Systems start-up code sets the stack and the heap from. */
u32 _stacksize = 0x8000;
u32 _ramsize = 0x800000;
#endif
