#include "common.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"

/* Expands the HUD sprite descriptions into both frame contexts. The Time Trial
 * HUD has one sprite fewer. row runs over lapTimes[] and on into labels[]. */
void BuildRaceHudPrims(s32 mode) {
    s32 col;
    s32 row;

    if (mode != 0) {
        for (row = 0; row < 12; row++) {
            for (col = 0; col < 2; col++) {
                BuildSpriteFromDesc(&g_FrameContexts[col].layout.raceHud.lapTimes[row], &g_RaceHudSpriteDescsGp[row]);
                if (g_GrandPrixClass == 5 && row == 11) {
                    g_FrameContexts[col].layout.raceHud.labels[5].u0 += 0xE8;
                }
            }
        }
    } else {
        for (row = 0; row < 11; row++) {
            for (col = 0; col < 2; col++) {
                BuildSpriteFromDesc(&g_FrameContexts[col].layout.raceHud.lapTimes[row], &g_RaceHudSpriteDescsTimeTrial[row]);
            }
        }
    }
}
