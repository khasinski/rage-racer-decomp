#include <sys/types.h>

#include "common.h"
#include "psyq/gpu.h"
#include "psyq/gpu_internal.h"

long Gpu_ClearImage(Rect *rect, u_long rgb) {
    rect->w = rect->w < 0 ? 0 : Min(rect->w, g_GpuEnv.vramWidth - 1);
    rect->h = rect->h < 0 ? 0 : Min(rect->h, g_GpuEnv.vramHeight - 1);

    if ((rect->x & 0x3F) != 0 || (rect->w & 0x3F) != 0) {
        u_long *restore = &g_ClearImagePacket[8];

        g_ClearImagePacket[0] = ((u_long)restore & 0xFFFFFF) | 0x07000000;
        g_ClearImagePacket[1] = 0xE3000000;
        g_ClearImagePacket[2] = 0xE4FFFFFF;
        g_ClearImagePacket[3] = 0xE5000000;
        g_ClearImagePacket[4] = 0xE6000000;
        g_ClearImagePacket[5] = 0x60000000 | (rgb & 0xFFFFFF);
        g_ClearImagePacket[6] = *(u_long *)&rect->x;
        g_ClearImagePacket[7] = *(u_long *)&rect->w;
        *restore = 0x03FFFFFF;
        g_ClearImagePacket[9] = 0xE3000000 | _param(3);
        g_ClearImagePacket[10] = 0xE4000000 | _param(4);
        g_ClearImagePacket[11] = 0xE5000000 | _param(5);
    } else {
        g_ClearImagePacket[0] = 0x04FFFFFF;
        g_ClearImagePacket[1] = 0xE6000000;
        g_ClearImagePacket[2] = 0x02000000 | (rgb & 0xFFFFFF);
        g_ClearImagePacket[3] = *(u_long *)&rect->x;
        g_ClearImagePacket[4] = *(u_long *)&rect->w;
    }
    Gpu_StartDmaTransfer(&g_ClearImagePacket[0]);
    return 0;
}

/* Driver-table slot +0x20: the worker LoadImage enqueues. Clips the rect,
 * issues GP0(A0h) and pushes the odd words by hand, the rest by DMA2. */
#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (hi) < (v) ? (hi) : (v))
long Gpu_LoadImage(GpuRectPacked *rect, u_long *src) {
    long area;
    long size;
    long blocks;
    long mode;

    Gpu_ArmTimeout();
    mode = 0;
    rect->w = CLAMP(rect->w, 0, g_GpuEnv.vramWidth);
    rect->h = CLAMP(rect->h, 0, g_GpuEnv.vramHeight);
    area = (rect->w * rect->h + 1) / 2;
    if (area <= 0) {
        return -1;
    }
    size = area % 16;
    blocks = area / 16;
    while ((*g_GpuGp1 & 0x04000000) == 0) {
        if (Gpu_CheckTimeout() != 0) {
            return -1;
        }
    }
    *g_GpuGp1 = 0x04000000;
    *g_GpuGp0 = 0x01000000;
    *g_GpuGp0 = mode ? 0xB0000000 : 0xA0000000;
    *g_GpuGp0 = rect->xy;
    *g_GpuGp0 = *(u_long *)&rect->w;
    for (size--; size != -1; size--) {
        *g_GpuGp0 = *src++;
    }
    if (blocks != 0) {
        *g_GpuGp1 = 0x04000002;
        *g_GpuDmaMadr = (u_long)src;
        *g_GpuDmaBcr = (blocks << 16) | 0x10;
        *g_GpuDmaChcr = 0x01000201;
    }
    return 0;
}

/* Driver-table slot +0x1C: the worker StoreImage enqueues. The GP0(C0h)
 * mirror image of Gpu_LoadImage. */
long Gpu_StoreImage(GpuRectPacked *rect, u_long *dst) {
    long area;
    long size;
    long blocks;

    Gpu_ArmTimeout();
    rect->w = CLAMP(rect->w, 0, g_GpuEnv.vramWidth);
    rect->h = CLAMP(rect->h, 0, g_GpuEnv.vramHeight);
    area = (rect->w * rect->h + 1) / 2;
    if (area <= 0) {
        return -1;
    }
    size = area % 16;
    blocks = area / 16;

    while ((*g_GpuGp1 & 0x04000000) == 0) {
        if (Gpu_CheckTimeout() != 0) {
            return -1;
        }
    }
    *g_GpuGp1 = 0x04000000;
    *g_GpuGp0 = 0x01000000;
    *g_GpuGp0 = 0xC0000000;
    *g_GpuGp0 = rect->xy;
    *g_GpuGp0 = *(u_long *)&rect->w;
    while ((*g_GpuGp1 & 0x08000000) == 0) {
        if (Gpu_CheckTimeout() != 0) {
            return -1;
        }
    }
    for (size--; size != -1; size--) {
        *dst++ = *g_GpuGp0;
    }
    if (blocks != 0) {
        *g_GpuGp1 = 0x04000003;
        *g_GpuDmaMadr = (u_long)dst;
        *g_GpuDmaBcr = (blocks << 16) | 0x10;
        *g_GpuDmaChcr = 0x01000200;
    }
    return 0;
}
