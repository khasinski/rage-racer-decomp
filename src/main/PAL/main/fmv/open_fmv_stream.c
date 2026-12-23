#include "common.h"
#include "game/fmv.h"
#include "game/asset.h"
#include "psyq/gpu.h"
#include "game/render.h"
#include "game/fmv_decode_internal.h"
#include "game/fmv_internal.h"
#include "psyq/press_internal.h"


void OpenFmvStream(s32 callback) {
    DecDCTReset(0);
    DecDCToutCallback(callback);
    StSetRing(g_FmvRingBuffer, 0x20);
    StSetStream(1, 1, -1, 0, 0);
#if !defined(VERSION_JAP10)
    StartStreamRead(g_StreamLoc);
#else
    StartStreamRead();
#endif
}

/* MDEC output callback: copies the finished strip to VRAM and starts the next one,
 * or switches to the other display buffer once the frame is complete. */
void UploadFmvSlice(void) {
    Rect rect;
    s32 stripIndex;

    if (g_StInterruptPending != 0) {
        StCdInterrupt();
        g_StInterruptPending = 0;
    }

    stripIndex = g_FmvDecodeContext.stripIndex;
    rect = g_FmvDecodeContext.slice;
    g_FmvDecodeContext.stripIndex = g_FmvDecodeContext.stripIndex == 0;
    g_FmvDecodeContext.slice.x += g_FmvDecodeContext.slice.w;
    if (g_FmvDecodeContext.slice.x <
        g_FmvDecodeContext.displayRects[g_FmvDecodeContext.rectIndex].x +
            g_FmvDecodeContext.displayRects[g_FmvDecodeContext.rectIndex].w) {
        DecDCTout(g_FmvDecodeContext.stripBuffers[g_FmvDecodeContext.stripIndex],
                  g_FmvDecodeContext.slice.w * g_FmvDecodeContext.slice.h / 2);
    } else {
        g_FmvDecodeContext.decodeComplete = 1;
        g_FmvDecodeContext.rectIndex = g_FmvDecodeContext.rectIndex == 0;
        g_FmvDecodeContext.slice.x = g_FmvDecodeContext.displayRects[g_FmvDecodeContext.rectIndex].x;
        g_FmvDecodeContext.slice.y = g_FmvDecodeContext.displayRects[g_FmvDecodeContext.rectIndex].y;
    }

    LoadImage(&rect, (void *)g_FmvDecodeContext.stripBuffers[stripIndex]);
}
