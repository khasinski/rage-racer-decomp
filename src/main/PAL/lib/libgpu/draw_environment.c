#include "common.h"
#include "psyq/gpu.h"
#include "psyq/gpu_internal.h"

DispEnv *GetDispEnv(DispEnv *env) { MemCopy((u_char *)env, (u_char *)&g_DispEnvCache, 0x14); return env; }

u_long GetODE(void) {
    u_long ret;

    ret = g_GpuFuncs->status();
    return ret >> 31;
}

void SetTexWindow(DrawPacket *pkt, void *window) {
    pkt->code = 2;
    pkt->x0y0 = Gpu_BuildTexWindowCmd(window);
    pkt->x1y1 = 0;
}

void SetDrawArea(DrawPacket *pkt, Rect *rect) {
    pkt->code = 2;
    pkt->x0y0 = Gpu_BuildDrawAreaTopLeftCmd(rect->x, rect->y);
    pkt->x1y1 = Gpu_BuildDrawAreaBottomRightCmd((short)(rect->x + rect->w - 1), (short)(rect->y + rect->h - 1));
}

void SetDrawOffset(DrawPacket *pkt, short *offset) {
    pkt->code = 2;
    pkt->x0y0 = Gpu_BuildDrawOffsetCmd(offset[0], offset[1]);
    pkt->x1y1 = 0;
}

void SetDrawStp(DrawPacket *pkt, long ofs, u_long stp) {
    u_long cmd;

    pkt->code = 2;
    cmd = 0xE6000000;
    if (ofs != 0) {
        cmd = 0xE6000002;
    }
    pkt->x0y0 = cmd | (stp != 0);
    pkt->x1y1 = 0;
}

void SetDrawMode(DrawPacket *pkt, long dfe, long dtd, long tpage, void *window) {
    pkt->code = 2;
    pkt->x0y0 = _get_mode(dfe, dtd, (u_short)tpage);
    pkt->x1y1 = Gpu_BuildTexWindowCmd(window);
}

void Gpu_BuildDrawEnvCmds(void *packetArg, DrawEnvPacketSource *env) {
    u_long *packet = packetArg;
    long count;
    Rect clear;

    packet[1] = Gpu_BuildDrawAreaTopLeftCmd(env->clip.x, env->clip.y);
    packet[2] = Gpu_BuildDrawAreaBottomRightCmd(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    packet[3] = Gpu_BuildDrawOffsetCmd(env->ofs[0], env->ofs[1]);
    packet[4] = _get_mode(env->dfe, env->dtd, env->tpage);
    packet[5] = Gpu_BuildTexWindowCmd(&env->tw);
    packet[6] = 0xE6000000;
    count = 7;
    if (env->isbg != 0) {
        clear.x = env->clip.x;
        clear.y = env->clip.y;
        clear.w = env->clip.w;
        clear.h = env->clip.h;

        clear.w = clear.w < 0 ? 0 : Min(clear.w, g_GpuEnv.vramWidth - 1);
        clear.h = clear.h < 0 ? 0 : Min(clear.h, g_GpuEnv.vramHeight - 1);
        if ((clear.x & 0x3F) != 0 || (clear.w & 0x3F) != 0) {
            clear.x -= env->ofs[0];
            clear.y -= env->ofs[1];
            packet[count++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            packet[count++] = *(u_long *)&clear.x;
            packet[count++] = *(u_long *)&clear.w;
            clear.x += env->ofs[0];
            clear.y += env->ofs[1];
        } else {
            packet[count++] = 0x02000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            packet[count++] = *(u_long *)&clear.x;
            packet[count++] = *(u_long *)&clear.w;
        }
    }
    ((u_char *)packet)[3] = count - 1;
}
