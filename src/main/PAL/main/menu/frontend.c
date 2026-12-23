#include "common.h"
#include "game/prim.h"
#include "game/asset.h"
#include "game/audio.h"
#include "game/menu.h"
#include "game/menu_internal.h"
#include "game/frontend_internal.h"
#include "game/race.h"
#include "game/random.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/screens.h"
#include "game/state.h"
#include "psyq/cd.h"
#include "psyq/gpu.h"
#if defined(VERSION_NTSC)
/* Japanese build: the demo-handoff countdown parks g_SceneTimer at 540
 * (0x21c) rather than PAL's 460, the same wall-clock at 60 fps. */

#define FRAME_CONTEXT_ENVIRONMENT(offset)                                      \
    (*(volatile GameFrameEnvironmentHeader *)(g_FrameContexts[0].bytes + (offset)))
#endif

void UpdateMainMenuExit(void) {
    s32 value;
    GameRaceProgress *ptr;

    value = g_TitlePulse + 1;
    g_TitlePulse = value;
    DrawFullscreenFadeTile(value * 2, 0x59);

    if (g_TitlePulse >= 0x81) {
        switch (g_TitleMenuSelection) {
        case 0:
        case 1:
            ptr = g_RaceProgress;
            g_GrandPrixMode = 1;
            if (ptr->maxClassReached == -1) {
                ptr->maxClassReached = 0;
                g_SceneId = 0x1F;
                g_GrandPrixSeries = 0;
            } else {
                g_SceneId = 6;
            }
            break;
        case 2:
            g_GrandPrixMode = 0;
            g_SceneId = 6;
            break;
        case 3:
            g_SceneId = 0x19;
            break;
        case 4:
            g_SceneId = 0x16;
            break;
        }
    }

    DrawMainMenuRows();
}



void UpdateTitleAttract(void) {
    u8 *ot;
    u8 *prim;
    s32 fade;
    s32 clut;

    fade = 0x7F - g_MainMenuSlide * 2;
    fade = fade < 0x30 ? 0x30 : fade >= 0x80 ? 0x7F : fade;
    ot = g_DrawBuffer + 0xD0;
    prim = SCRATCH_PRIM_CURSOR_AS(u8);
    prim = GameQueueShadedSprite(ot, prim, 0x28, 0xA0, 0xF0, 0x18, 0, 0x88, 0x7DC0, fade);
    prim = GameQueueShadedSprite(ot, prim, 0x20, 0xB8, 0x100, 0x10, 0, 0xF0, 0x7DC1, fade);
    prim = GameQueueShadedSprite(ot, prim, 0x11A, 0xAF, 0xC, 8, 0xE0, 0xB0, 0x7DC0, fade);
    prim = QueueDrawModePrim(ot, prim, 0x19);

    clut = 0x7E00;
    if (g_ClassWinCount >= 0xB) {
        clut = 0x7D80;
    }
    prim = GameQueueShadedSprite(ot, prim, 0x34, 0x18, 0x6C, 0x88, 0, 0, clut, fade);
    SCRATCH_PRIM_CURSOR_AS(u8) = GameQueueShadedTexturedRect(ot, prim, 0xA0, 0x18, -0x6C, 0x88, 0, 0, clut, 0x99, fade);
}


void UpdateFrontend(void) {
    u32 state;
    s32 b, m4;

    g_AnimTimer++;
    Random15();

    if (g_TitleAttractTimer > 0) {
        g_TitleAttractTimer--;
    }
    if (g_TitleAttractTimer == 0) {
        if (CdControl(9, 0, 0) == 1) {
            g_TitleAttractTimer--;
        }
    }
    if (g_TitleExitTimer != 0) {
        if (--g_TitleExitTimer == 0) {
            PlaySoundCue(0x1a);
        }
    }

    state = g_SceneTimer;
#if defined(VERSION_PAL)
    if (state < 0x1cc) {
#else
    if (state < 0x21c) {
#endif
        g_SceneTimer = state + 1;
    } else {
        if (!(g_FrontendState == FRONTEND_STATE_MENU_EXIT) &&
            !(g_AttractCycleCount % 2)) {
#if defined(VERSION_PAL)
        if (state == 0x1cc) {
#else
        if (state == 0x21c) {
#endif
            g_GrandPrixSeries = 0;
            g_GrandPrixClass = (Random15() & 0xfff) % 5;
            b = Random15() & 0xfff;
            m4 = b % 4;
            g_CourseIndex = m4;
            if (g_GrandPrixClass < 2 && m4 == 3) {
                g_CourseIndex = (Random15() & 0xfff) % 3;
            }
            RequestTrackLoad();
            g_SceneTimer++;
#if defined(VERSION_PAL)
        } else if (state == 0x1cd) {
#else
        } else if (state == 0x21d) {
#endif
            if (g_AssetLoadState == 0) {
                RequestRaceStart();
                g_SceneTimer++;
            }
#if defined(VERSION_PAL)
        } else if (state == 0x1ce) {
#else
        } else if (state == 0x21e) {
#endif
            if (g_AssetLoadState == 0) {
#if defined(VERSION_PAL)
                g_SceneTimer = 0x1cf;
#else
                g_SceneTimer = 0x21f;
#endif
            }
        }
        }
    }
    state = g_SceneTimer;
    if (state == 0xf) {
        SetDispMask(1);
        state = g_SceneTimer;
    }
    if (state == 1) {
        SetupDisplay240(0, 0, 0);
    }

    g_FrontendDrawHandlers[g_FrontendState]();

    if (g_FrontendIdleTimer < 900) {
        g_FrontendIdleTimer++;
    } else {
        if (g_AttractCycleCount % 2) {
            BeginIntroFmv(3);
            g_AttractCycleCount++;
        } else {
#if defined(VERSION_PAL)
            if (g_SceneTimer == 0x1cf) {
#else
            if (g_SceneTimer == 0x21f) {
#endif
                g_GrandPrixMode = 1;
                g_SceneId = 0x1d;
                g_AttractCycleCount++;
            }
        }
    }

    UpdateTitleAttract();
}

#if defined(VERSION_NTSC)
#undef FRAME_CONTEXT_ENVIRONMENT
#endif