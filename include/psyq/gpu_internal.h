#ifndef RAGE_PC_PSYQ_GPU_INTERNAL_H
#define RAGE_PC_PSYQ_GPU_INTERNAL_H

#include "common.h"
#include "psyq/gpu_cache_types.h"
#include "psyq/gpu.h"

typedef struct GpuLastCallback {
    void (*cb)(long, long);
    long arg;
    long tag;
} GpuLastCallback;

typedef struct GpuMovePacket {
    u_long tag;
    u_long code;
    u_long src;
    u_long dst;
    u_long wh;
} GpuMovePacket;

extern long g_AddQueueIntrMask;
extern u_long g_ClearImagePacket[];
extern GpuDisplayEnvironmentCache g_DispEnvCache;
extern u_char g_DrawSyncCbPending[];
extern volatile long g_DrawSyncCallback;
extern long g_ExecQueueIntrMask;
extern void (*GPU_printf)(char *, ...);
extern DrawEnv g_DrawEnvCache;
/* The driver entry points; g_GpuFuncs views the table as GpuCallbacks. */
extern void *g_GpuJumpTable[];
extern GpuCallbacks *g_GpuFuncs;
extern u_char g_GraphDebug;
extern volatile u_char g_GraphQueue;
extern u_char g_GraphReverse;
extern u_char g_GraphType;
extern short g_VramHeight;
extern short g_VramWidth;
/* VRAM size by graphics-chip type. */
extern u_long g_VramHeightTable[];
extern u_long g_VramWidthTable[];
extern volatile u_long *g_GpuGp1;
extern volatile u_long *g_GpuDmaBcr;
extern volatile u_long *g_GpuDmaChcr;
extern volatile u_long *g_GpuDmaMadr;
extern volatile u_long *g_GpuDpcr;
extern volatile u_long *g_GpuGp0;
extern u_char g_GpuGp1Mirror[];
extern volatile GpuLastCallback g_GpuLastCb;
extern long g_GpuLastCbArg;
extern long g_GpuLastCbData;
extern volatile QEntry g_GpuQueue[];
extern volatile long g_GpuQueueReadIdx;
extern volatile long g_GpuQueueWriteIdx;
extern long g_GpuResetIntrMask;
extern long g_GpuTimeoutDeadline;
extern long g_GpuTimeoutPolls;
extern GpuMovePacket g_MoveImagePacket;
extern volatile u_long *g_OtcDmaBcr;
extern volatile u_long *g_OtcDmaChcr;
extern volatile u_long *g_OtcDmaMadr;
/* Empty packet that ends every ordering table. */
extern u_long g_OtagTerminator[];

/* The whole environment record; g_GraphType, g_VramWidth and the rest above
 * name its fields one by one. */
extern GfxState g_GpuEnv __asm__("g_GpuFuncs");

static __inline__ long Min(long value, long limit) {
    return value > limit ? limit : value;
}

#endif
