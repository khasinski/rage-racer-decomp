#ifndef GAME_FMV_H
#define GAME_FMV_H

#include "common.h"
#include "psyq/gpu.h"

typedef enum FmvPlaybackState {
    FMV_PLAYBACK_INVALID = -1,
    FMV_PLAYBACK_START,
    FMV_PLAYBACK_DECODE,
    FMV_PLAYBACK_FINISH
} FmvPlaybackState;

typedef struct FmvDecodeContext {
    volatile u32 *vlcBuffers[2];
    s32 vlcIndex;
    volatile u32 *stripBuffers[2];
    s32 stripIndex;
    Rect displayRects[2];
    s32 rectIndex; /* display rect being decoded into */
    Rect slice;    /* VRAM strip the MDEC output goes to next */
    s32 decodeComplete;
} FmvDecodeContext;

typedef char FmvDecodeContextSizeCheck[
    sizeof(FmvDecodeContext) == 0x38 ? 1 : -1];

typedef struct FmvWorkBuffers {
    volatile u32 vlc[2][0xA000];
    volatile u32 strips[2][0xB40];
    u8 ring[1];
} FmvWorkBuffers;

extern FmvDecodeContext g_FmvDecodeContext;
extern volatile u32 *g_FmvRingBuffer;
extern FmvPlaybackState g_FmvState;

void StartFmvPlayback(FmvWorkBuffers *buffers);
void SetupFmvBuffers(FmvWorkBuffers *buffers);
void InitFmvContext(volatile FmvDecodeContext *ctx, s32 width, s32 height,
                    s32 displayX, s32 displayWidth);
void OpenFmvStream();
s32 PresentFmvFrame(FmvDecodeContext *ctx);
void *GetFmvFrame(FmvDecodeContext *ctx);
/* Some regional callers omit the unused location argument. */
void StartStreamRead();
void WaitFmvDecode(FmvDecodeContext *ctx, s32 mode);

#endif
