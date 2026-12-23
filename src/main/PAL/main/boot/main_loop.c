#include "common.h"
#include <stdio.h>
#include "game/asset.h"
#include "game/audio.h"
#include "game/cd.h"
#include "game/memcard.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/input_internal.h"
#include "psyq/cd.h"
#include "psyq/gpu.h"
#include "psyq/kernel.h"
#include "psyq/snd.h"

/* Scene handlers, indexed by g_SceneId. */

/*
 * The PS-EXE `main`. Boots the subsystems, then never returns: each pass picks
 * the frame context, resets its two ordering tables and the scratchpad packet
 * cursor, runs the CD / sequencer / loader services and the current scene
 * handler, waits for the frame deadline, swaps the display and refreshes the
 * pad.
 */
void MainLoop(void) {
    s32 frameLimit;
    s32 elapsed;
    s32 ticks;

    __main();
    KernelCallbackSlot3();
    BiosSetMemSize(2);
    CdInit();
    InitSubsystems();
    InitAssetSystem();
    ResetGraph(3);
    InitCdAudio();
    g_FrameSyncThreshold = 0x80;
    SetDispMask(0);
#if defined(VERSION_PAL)
    SetupDisplay240(0, 0, 0);
#else
    /* NTSC-U alone hands the frame to the 480-line setup here; PAL and both
     * Japanese builds use the 240-line path. */
    SetupDisplay480(0, 0, 0);
#endif
    g_SceneTimer = 0;
    g_SceneId = 1;
    RequestBootAssets();
    g_GameClock = 0;
    g_FrameCounter = 0;
    for (;;) {
        s32 parity = g_FrameCounter & 1;
        u8 *frame = g_FrameContexts[0].bytes + parity * GAME_FRAME_CONTEXT_SIZE;

        g_DrawBuffer = frame;
        g_FrameParity = parity;
        SCRATCH_OT_BASE_AS(u8) = frame + 0xCC;
        {
            GameFrameContext *frameAddress;
            frameAddress = (GameFrameContext *)frame;
            SCRATCH_PRIM_CURSOR_AS(u8) = frameAddress->layout.primitiveBuffer;
            ClearOTagR(frameAddress->layout.orderingTables[0], GAME_FRAME_OT_LENGTH);
        }
        {
            ClearOTagR(((GameFrameContext *)g_DrawBuffer)->layout.orderingTables[1], GAME_FRAME_OT_LENGTH);
        }
        TickCdAudio();
        TickSequenceAudio();
        ServiceAssetLoad();
        AdvanceSaveHeaderCounter();
        g_SceneHandlers[g_SceneId]();
        DrawSync(0);
        StepTrackTextureSwap();
        frameLimit = g_FrameSyncThreshold;
        while (VSync(1) < frameLimit) {
        }
        elapsed = VSync(1);
        ticks = g_GameClock + 1;
        g_GameClock = ticks + elapsed / 256;
        VSync(0);
        {
            PutDrawEnv(&((GameFrameContext *)g_DrawBuffer)->environment.draw);
        }
        {
            PutDispEnv(&((GameFrameContext *)g_DrawBuffer)->environment.display);
        }
        {
            DrawOTag(&((GameFrameContext *)g_DrawBuffer)->layout.orderingTables[0][GAME_FRAME_OT_LENGTH - 1]);
        }
        {
            DrawOTag(&((GameFrameContext *)g_DrawBuffer)->layout.orderingTables[1][GAME_FRAME_OT_LENGTH - 1]);
        }
        UpdatePadState();
        g_FrameCounter = g_FrameCounter + 1;
    }
}
