#ifndef PSYQ_GPU_DRIVER_H
#define PSYQ_GPU_DRIVER_H

#include "psyq/gpu.h"

/* Driver entry points reached only through g_GpuJumpTable. */
u_long _status(void);
long _addque(void *callback, void *data, long size);
long Gpu_LoadImage(GpuRectPacked *rect, u_long *src);
long Gpu_StoreImage(GpuRectPacked *rect, u_long *dst);

#endif
