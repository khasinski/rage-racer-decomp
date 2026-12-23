#include "common.h"
#include <stdio.h>
#include "psyq/gpu.h"
#include "psyq/kernel.h"
#include "game/render.h"
#include "psyq/gpu_internal.h"

void SetDrawTPage(u_char *prim, long dfe, long dtd, long tpage) {
s32 encoded;
    s32 mode;

    prim[3] = 1;
    mode = GetGraphType();
    if ((mode == 1) || (GetGraphType() == 2)) {
        s32 value = 0xE1000000;

        if (dtd != 0) {
            value = 0xE1000800;
        }
        encoded = tpage & 0x27FF;
        if (dfe != 0) {
            encoded |= 0x1000;
        }
        { s32 rel = encoded; encoded = value | rel; }
    } else {
        encoded = 0xE1000000 | (dtd ? 0x200 : 0) |
                  (dfe ? 0x400 : 0) | (tpage & 0x9FF);
    }
    *(u32 *)&prim[4] = encoded;
}

void SetDrawLoad(u8 *p, u8 *rect) {
    s32 sign;
    s32 value;
    s32 size;

    sign = *(s16 *)&rect[4];
    value = sign * *(s16 *)&rect[6];
    value += 1;
    sign = (u32)value >> 31;
    value += sign;
    value >>= 1;
    size = value + 4;
    if ((u32)(value - 1) >= 0xB) {
        size = 0;
    }

    *(u32 *)&p[4] = 0x01000000;
    p[3] = size;
    *(u32 *)&p[8] = 0xA0000000;
    *(u32 *)&p[0xC] = *(u32 *)&rect[0];
    *(u32 *)&p[0x10] = *(u32 *)&rect[4];
}

s32 MargePrim(u8 *p0, u8 *p1) {
    s32 value;

    value = p0[3] + p1[3] + 1;
    if (value >= 0x21) {
        return -1;
    }
    p0[3] = value;
    *(u32 *)p1 = 0;
    return 0;
}

void DumpDrawEnv(DrawEnv *env) {
    s32 mode;
    u32 value;

    GPU_printf("clip (%3d,%3d)-(%d,%d)\n", env->clip.x, env->clip.y, env->clip.w, env->clip.h);
    GPU_printf("ofs  (%3d,%3d)\n", env->ofs[0], env->ofs[1]);
    GPU_printf("tw   (%d,%d)-(%d,%d)\n", env->tw.x, env->tw.y, env->tw.w, env->tw.h);
    GPU_printf("dtd   %d\n", env->dtd);
    GPU_printf("dfe   %d\n", env->dfe);

    mode = GetGraphType();
    switch (0) { default:
    if (mode == 1) {
    } else {

    mode = GetGraphType();
    if (mode != 2) {
        break;
    }

    }
    value = env->tpage;
    GPU_printf(g_FmtGpuTPage, (value >> 9) & 3, (value >> 7) & 3, (value * 64) & 0x7C0, (value * 8) & 0x300);
    return;

    }
    value = env->tpage;
    GPU_printf(g_FmtGpuTPage, (value >> 7) & 3, (value >> 5) & 3, (value * 64) & 0x7C0, ((value * 16) & 0x100) + ((value >> 2) & 0x200));
}

void DumpDispEnv(DispEnv *env) {
    GPU_printf("disp   (%3d,%3d)-(%d,%d)\n", env->disp.x, env->disp.y, env->disp.w, env->disp.h);
    GPU_printf("screen (%3d,%3d)-(%d,%d)\n", env->screen.x, env->screen.y, env->screen.w, env->screen.h);
    GPU_printf("isinter %d\n", env->isinter);
    GPU_printf("isrgb24 %d\n", env->isrgb24);
}
