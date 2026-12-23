#include "common.h"
#include <stdio.h>
#include "psyq/gpu.h"
#include "psyq/kernel.h"
#include "game/render.h"
#include "psyq/gpu_internal.h"

/* libgpu ResetGraph. Own trace strings g_FmtGpuResetGraphTrace "ResetGraph:jtb=%08x,env=%08x"
 * and g_FmtGpuResetGraph "ResetGraph(%d)..."; mode&7 of 0 or 3 does the full reset. */
void ResetGraph(s32 mode) {
    s32 maskedMode;
    u8 *graphState;
    s32 graphType;
    u8 *clearEnv;
    s32 fillValue;

    maskedMode = mode & 7;
    if ((maskedMode == 0) || (maskedMode == 3)) {
        graphState = &g_GraphType;
        printf("ResetGraph:jtb=%08x,env=%08x\n", g_GpuJumpTable, graphState);
        MemFill(graphState, 0, 0x80);
        KernelCallbackSlot3();
        GPU_cw((void *)((u32)g_GpuFuncs & 0xFFFFFF));
        graphType = Gpu_Reset(maskedMode != 0);
        clearEnv = graphState + 0x10;
        *(volatile u8 *)graphState = graphType;
        {
            s32 st0 = *(volatile u8 *)graphState;
            u16 v;
            s32 st1;

            g_GraphQueue = 1;
            v = *(u16 *)&g_VramWidthTable[st0];
            st1 = *(volatile u8 *)graphState;
            fillValue = -1;
            g_VramWidth = v;
            g_VramHeight = *(u16 *)&g_VramHeightTable[st1];
        }
        MemFill(clearEnv, fillValue, 0x5C);
        MemFill(graphState + 0x6C, -1, 0x14);
        graphType = *(volatile u8 *)graphState;
    } else {
        if (g_GraphDebug >= 2) {
            GPU_printf("ResetGraph(%d)...\n", mode);
        }
        g_GpuFuncs->resetGraph(1);
    }
}


s32 SetGraphReverse(s32 mode) {
    u8 *state = &g_GraphReverse;
    s32 newValue = mode;
    s32 old = *state;
    GpuCallbacks *callbacks;
    GpuCallbacks *callbacks2;
    s32 value;
    s32 command;

    if (g_GraphDebug >= 2) {
        GPU_printf("SetGraphReverse(%d)...\n", newValue);
    }

    callbacks = g_GpuFuncs;
    *state = newValue;
    value = callbacks->read(8);
    if (*state != 0) {
        command = value | 0x08000080;
    } else {
        command = value | 0x08000000;
    }
    g_GpuFuncs->submit(command);

    if (g_GraphType == 2) {
        callbacks2 = g_GpuFuncs;
        if (g_GraphReverse != 0) {
            command = 0x20000501;
        } else {
            command = 0x20000504;
        }
        callbacks2->submit(command);
    }

    return old;
}


s32 SetGraphDebug(u8 level) {
    u8 *ptr = &g_GraphDebug;
    u8 old = *ptr;

    *ptr = level;
    if (level != 0) {
        void (*func)(char *, ...) = GPU_printf;
        s32 a1;
        s32 a2;
        s32 a3;
        char *fmt;

        a1 = *ptr;
        a2 = g_GraphType;
        a3 = g_GraphReverse;
        fmt = "SetGraphDebug:level:%d,type:%d reverse:%d\n";
        func(fmt, a1, a2, a3);
    }
    return old;
}
