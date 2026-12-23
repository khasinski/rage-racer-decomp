#include "common.h"
#include "psyq/gpu.h"
#include "psyq/gpu_internal.h"

u_long _get_mode(long dfe, long dtd, u_long tpage) {
    volatile u_char *modep = &g_GraphType;
    u_long value;
    u_long cmd;

    value = *modep;
    value = value - 1;
    value = value < 2U;

    if (value != 0) {
        cmd = 0xE1000000;
        if (dtd != 0) {
            cmd = 0xE1000800;
        }
        value = tpage & 0x27FF;
        if (dfe != 0) {
            value |= 0x1000;
        }
    } else {
        cmd = 0xE1000000;
        if (dtd != 0) {
            cmd = 0xE1000200;
        }
        value = tpage & 0x9FF;
        if (dfe != 0) {
            value |= 0x400;
        }
    }

    return cmd | value;
}

u_long Gpu_BuildDrawAreaTopLeftCmd(short x, short y) {
    x = x < 0 ? 0 : Min(x, g_GpuEnv.vramWidth - 1);
    y = y < 0 ? 0 : Min(y, g_GpuEnv.vramHeight - 1);

    if ((u_long)(g_GpuEnv.graphType - 1) < 2) {
        return 0xE3000000 | ((y & 0xFFF) << 12) | (x & 0xFFF);
    }
    return 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

u_long Gpu_BuildDrawAreaBottomRightCmd(short x, short y) {
    x = x < 0 ? 0 : Min(x, g_GpuEnv.vramWidth - 1);
    y = y < 0 ? 0 : Min(y, g_GpuEnv.vramHeight - 1);

    if ((u_long)(g_GpuEnv.graphType - 1) < 2) {
        return 0xE4000000 | ((y & 0xFFF) << 12) | (x & 0xFFF);
    }
    return 0xE4000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

u_long Gpu_BuildDrawOffsetCmd(long x, long y) {
    if ((u_long)(g_GpuEnv.graphType - 1) < 2) {
        return 0xE5000000 | ((y & 0xFFF) << 12) | (x & 0xFFF);
    }
    return 0xE5000000 | ((y & 0x7FF) << 11) | (x & 0x7FF);
}

u_long Gpu_BuildTexWindowCmd(GpuTexWindow *tw) {
    u_long pad[4];

    if (tw != 0) {
        pad[0] = (tw->x & 0xFF) >> 3;
        pad[2] = (-tw->w & 0xFF) >> 3;
        pad[1] = (tw->y & 0xFF) >> 3;
        pad[3] = (-tw->h & 0xFF) >> 3;
        return 0xE2000000 | (pad[1] << 0xF) | (pad[0] << 0xA) |
               (pad[3] << 5) | pad[2];
    }

    return 0;
}

u_long get_dx(DispEnv *env) {
    switch (g_GpuEnv.graphType) {
    case 1:
        return g_GraphReverse ? 0x400 - env->disp.x - env->disp.w : env->disp.x;
    case 2:
        return g_GraphReverse ? 0x400 - env->disp.x - env->disp.w / 2 : env->disp.x / 2;
    default:
        return env->disp.x;
    }
}

u_long _status(void) {
    return *g_GpuGp1;
}

long Gpu_ClearOTagDma(u_long *ot, long count) {
    *g_GpuDpcr |= 0x08000000;
    *g_OtcDmaChcr = 0;
    *g_OtcDmaMadr = (u_long)&ot[count - 1];
    *g_OtcDmaBcr = count;
    *g_OtcDmaChcr = 0x11000002;
    Gpu_ArmTimeout();
    while (*g_OtcDmaChcr & 0x01000000) {
        if (Gpu_CheckTimeout() != 0) {
            return -1;
        }
    }
    return count;
}
