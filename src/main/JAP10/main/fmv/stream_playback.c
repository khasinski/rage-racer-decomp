#include "common.h"
#include <stdio.h>
#include "game/render.h"
#include "game/fmv.h"
#include "game/asset.h"
#include "psyq/cd.h"
#include "game/race.h"
#include "game/state.h"
#include "psyq/gpu.h"
#include "psyq/kernel.h"
#include "game/fmv_internal.h"

s32 PresentFmvFrame(FmvDecodeContext *ctx) {
    s32 retries = 0x800000;
    void *data;

    while ((data = GetFmvFrame(ctx)) == 0) {
        if (--retries == 0) {
            return;
        }
    }

    ctx->vlcIndex = ctx->vlcIndex == 0;
    MdecUnpackStatus(data, ctx->vlcBuffers[ctx->vlcIndex]);
    return StFreeRing(data);
}

void *GetFmvFrame(FmvDecodeContext *ctx) {
    StRingEventRecord *data;
    StRingEventRecord *header;
    s32 retries;

    retries = 0x800000;
    while (StGetNext(&data, &header) != 0) {
        if (--retries == 0) {
            return 0;
        }
    }

    if (header->frame >= g_StreamSectorCount) {
        g_FmvStreamEnded = 1;
    }
    if (g_GameClock >= g_StreamSectorLimit) {
        g_FmvStreamEnded = 1;
    }
    if (g_FmvFrameWidth != header->width || g_FmvFrameHeight != header->height) {
        Rect rect;

        g_FmvFrameWidth = header->width;
        g_FmvFrameHeight = header->height;
        rect.x = 0;
        rect.y = 0;
        rect.w = g_FmvFrameWidth * 3 / 2;
        rect.h = 0x1E0;
        ClearImage(&rect, 0, 0, 0);
    }

    /* Centred vertically in 240 lines; 24-bit pixels take 3/2 VRAM words. */
    ctx->displayRects[0].y = g_DispEnv0Rect.y + (0xF0 - g_FmvFrameHeight) / 2;
    ctx->displayRects[1].y = g_DispEnv1Rect.y + (0xF0 - g_FmvFrameHeight) / 2;
    ctx->displayRects[0].w = ctx->displayRects[1].w = g_FmvFrameWidth * 3 / 2;
    ctx->slice.h = ctx->displayRects[0].h = ctx->displayRects[1].h = g_FmvFrameHeight;
    g_DispEnv0Rect.w = g_DispEnv1Rect.w = g_FmvFrameWidth;
    g_DispEnv0Rect.h = g_DispEnv1Rect.h = g_FmvFrameHeight;
    return data;
}

void WaitFmvDecode(FmvDecodeContext *ctx, s32 mode) {
    volatile s32 timeout = 0x800000;

    while (ctx->decodeComplete == 0) {
        if (--timeout == 0) {
            printf("time out in decoding !\n");
            ctx->decodeComplete = 1;
            ctx->rectIndex = ctx->rectIndex == 0;
            ctx->slice.x = ctx->displayRects[ctx->rectIndex].x;
            ctx->slice.y = ctx->displayRects[ctx->rectIndex].y;
        }
    }
    ctx->decodeComplete = 0;
}

void StartStreamRead(void *loc) {
outer:
    while (CdSync(1, 0) == 0) {
    }

send:
    while (CdControl(0x15, g_StreamLoc, 0) == 0) {
    }

poll:
    switch (CdSync(1, 0)) {
    case 0:
        goto poll;
    case 2:
        break;
    default:
        goto send;
    }

    if (CdRead2(0x1C0) == 0) {
        goto outer;
    }
}
