#include <sys/types.h>

#include "common.h"
#include "psyq/kernel.h"
#include "psyq/gpu.h"
#include "psyq/gpu_internal.h"

long Gpu_DrawSync(long mode) {
    long pending;

    if (mode == 0) {
        Gpu_ArmTimeout();
        while (g_GpuQueueWriteIdx != g_GpuQueueReadIdx) {
            Gpu_ExecuteQueue();
            if (Gpu_CheckTimeout() != 0) {
                return -1;
            }
        }
        while ((*g_GpuDmaChcr & 0x01000000) || !(*g_GpuGp1 & 0x04000000)) {
            if (Gpu_CheckTimeout() != 0) {
                return -1;
            }
        }
        return 0;
    }

    pending = (g_GpuQueueWriteIdx - g_GpuQueueReadIdx) & 0x3F;
    if (pending != 0) {
        Gpu_ExecuteQueue();
    }
    if ((*g_GpuDmaChcr & 0x01000000) || !(*g_GpuGp1 & 0x04000000)) {
        return pending == 0 ? 1 : pending;
    }
    return pending;
}

void Gpu_ArmTimeout(void) { g_GpuTimeoutDeadline = VSync(-1) + 240; g_GpuTimeoutPolls = 0; }
