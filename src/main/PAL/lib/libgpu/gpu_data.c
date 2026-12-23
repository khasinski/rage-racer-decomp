#include <stdio.h>
#include <sys/types.h>

#include "common.h"
#include "game/render.h"
#include "psyq/gpu.h"
#include "psyq/gpu_cache_types.h"
#include "psyq/gpu_driver.h"
#include "psyq/gpu_internal.h"

void *g_GpuJumpTable[] = {
    "$Id: sys.c,v 1.120 1996/05/01 12:09:07 noda Exp $",
    _addque,
    Gpu_AddQueue,
    Gpu_ClearImage,
    Gpu_WriteGp1,
    Gpu_WriteGp0Words,
    Gpu_StartDmaTransfer,
    Gpu_StoreImage,
    Gpu_LoadImage,
    Gpu_ExecuteQueue,
    Gpu_GetControlMirrorByte,
    Gpu_ClearOTagDma,
    _param,
    Gpu_Reset,
    _status,
    Gpu_DrawSync,
};

GpuCallbacks *g_GpuFuncs = (GpuCallbacks *)g_GpuJumpTable;

void (*GPU_printf)(char *, ...) = printf;

u_char g_GraphType = 0;

volatile u_char g_GraphQueue = 0;

u_char g_GraphDebug = 0;

u_char g_GraphReverse = 0;

short g_VramWidth = 0;

short g_VramHeight = 0;

u_char g_DrawSyncCbPending[] = { 0, 0, 0, 0 };

volatile long g_DrawSyncCallback = 0;

DrawEnv g_DrawEnvCache = {
    { 0, 0, 0, 0 },
    { 0, 0 },
    { 0, 0, 0, 0 },
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    { 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
};

GpuDisplayEnvironmentCache g_DispEnvCache = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };

u_long g_VramWidthTable[] = { 1024, 1024, 1024, 1024, 1024 };

u_long g_VramHeightTable[] = { 512, 1024, 1024, 512, 1024 };

GpuMovePacket g_MoveImagePacket = { 0x4FFFFFF, 0x80000000, 0, 0, 0 };

u_long g_OtagTerminator[] = { 0x4FFFFFF, 0, 0, 0, 0 };

volatile u_long *g_GpuGp0 = (volatile u_long *)0x1F801810;

volatile u_long *g_GpuGp1 = (volatile u_long *)0x1F801814;

volatile u_long *g_GpuDmaMadr = (volatile u_long *)0x1F8010A0;

volatile u_long *g_GpuDmaBcr = (volatile u_long *)0x1F8010A4;

volatile u_long *g_GpuDmaChcr = (volatile u_long *)0x1F8010A8;

volatile u_long *g_OtcDmaMadr = (volatile u_long *)0x1F8010E0;

volatile u_long *g_OtcDmaBcr = (volatile u_long *)0x1F8010E4;

volatile u_long *g_OtcDmaChcr = (volatile u_long *)0x1F8010E8;

volatile u_long *g_GpuDpcr = (volatile u_long *)0x1F8010F0;

volatile GpuLastCallback g_GpuLastCb = { 0, 0, 0 };

s32 g_UnusedGpuWord = 0;

volatile long g_GpuQueueWriteIdx = 0;

volatile long g_GpuQueueReadIdx = 0;

long g_AddQueueIntrMask = 0;

long g_ExecQueueIntrMask = 0;

long g_GpuResetIntrMask = 0;

long g_GpuTimeoutDeadline = 0;

long g_GpuTimeoutPolls = 0;
