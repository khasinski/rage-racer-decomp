#include "common.h"
#include "game/state.h"
#include "game/menu.h"
#include "game/race.h"
#include "game/audio.h"
#include "game/screens.h"
#include "game/sound.h"
#include "game/car.h"



/* Scene 19: counts the prize money and then the class-clear bonus into the save block. */
void UpdatePrizeMoneyScreen(void) {
    s32 prizeStep = g_PrizeCountStep;
    s32 bonusStep = g_BonusCountStep;

    if (g_PadHeld & PAD_CONFIRM) {
        prizeStep <<= 2;
        bonusStep <<= 2;
    }

    switch (g_PrizeScreenState) {
    case PRIZE_SCREEN_STATE_INTRO_FADE_IN:
        g_SceneTimer -= 8;
        DrawFullscreenFadeTile(g_SceneTimer, 0x49);
        if (g_SceneTimer == 0) {
            g_PrizeScreenState = PRIZE_SCREEN_STATE_WAIT_FOR_INTRO_CONFIRM;
        }
        DrawRaceTimePanel(0);
        break;
    case PRIZE_SCREEN_STATE_WAIT_FOR_INTRO_CONFIRM:
        DrawRaceTimePanel(0);
        if (g_PadPressed & PAD_CONFIRM) {
            g_PrizeScreenState = PRIZE_SCREEN_STATE_HIDE_RACE_TIME;
            g_SceneTimer = 0;
        }
        break;
    case PRIZE_SCREEN_STATE_HIDE_RACE_TIME:
        g_SceneTimer += 8;
        DrawRaceTimePanel(g_SceneTimer);
        if (g_SceneTimer >= 129U) {
            g_PrizeScreenState = PRIZE_SCREEN_STATE_SHOW_PRIZE_PANEL;
        }
        break;
    case PRIZE_SCREEN_STATE_SHOW_PRIZE_PANEL:
        g_SceneTimer -= 8;
        DrawPrizeMoneyPanel(g_SceneTimer);
        if (g_SceneTimer == 0) {
            g_PrizeScreenState = PRIZE_SCREEN_STATE_COUNT_PRIZE;
        }
        break;
    case PRIZE_SCREEN_STATE_COUNT_PRIZE:
        g_SceneTimer++;
        if (g_SceneTimer > 120U) {
            if (g_PrizeAmount != 0) {
                PlaySoundCue((g_PadHeld & PAD_CONFIRM) ? 0x10 : 0xF);
                if (g_PrizeAmount >= prizeStep) {
                    g_PrizeAmount -= prizeStep;
                    g_RaceProgress->money.value += prizeStep;
                } else {
                    g_RaceProgress->money.value += g_PrizeAmount;
                    g_PrizeAmount = 0;
                }
            }
        }
        if (g_PrizeAmount == 0) {
            g_SceneTimer = 0;
            if (g_PromotionBonus != 0) {
                g_PrizeScreenState = PRIZE_SCREEN_STATE_WAIT_FOR_BONUS_CONFIRM;
            } else {
                g_PrizeScreenState = PRIZE_SCREEN_STATE_WAIT_TO_FINISH;
            }
        }
        DrawPrizeMoneyPanel(0);
        break;
    case PRIZE_SCREEN_STATE_WAIT_FOR_BONUS_CONFIRM:
        PlaySoundCue(0x11);
        if (g_PadPressed & PAD_CONFIRM) {
            g_PrizeScreenState = PRIZE_SCREEN_STATE_COUNT_BONUS;
        }
        DrawPrizeMoneyPanel(0);
        break;
    case PRIZE_SCREEN_STATE_COUNT_BONUS:
        TickClassClearFanfare();
        if (g_PromotionBonus == 0) {
            g_PrizeScreenState = PRIZE_SCREEN_STATE_WAIT_TO_FINISH;
        } else {
            PlaySoundCue((g_PadHeld & PAD_CONFIRM) ? 0x10 : 0xF);
            if (g_PromotionBonus >= bonusStep) {
                g_PromotionBonus -= bonusStep;
                g_RaceProgress->money.value += bonusStep;
            } else {
                g_RaceProgress->money.value += g_PromotionBonus;
                g_PromotionBonus = 0;
            }
            if (g_PromotionBonus == 0) {
                g_PrizeScreenState = PRIZE_SCREEN_STATE_WAIT_TO_FINISH;
            }
        }
        DrawPrizeMoneyPanel(0);
        break;
    case PRIZE_SCREEN_STATE_WAIT_TO_FINISH:
        TickClassClearFanfare();
        PlaySoundCue(0x11);
        if ((g_PadPressed & PAD_CONFIRM) && g_ClassClearFanfareTimer == 0) {
            if (g_ClassCompleted == 0) {
                RequestSelectBgmAssets();
            }
            g_PrizeScreenState = PRIZE_SCREEN_STATE_FADE_OUT;
        }
        DrawPrizeMoneyPanel(0);
        break;
    case PRIZE_SCREEN_STATE_FADE_OUT:
#if !defined(VERSION_JAPAN)
        if (g_SeriesCleared != 0) {
            g_SceneTimer++;
        } else
#endif
        {
            g_SceneTimer += 2;
        }
        DrawFullscreenFadeTile(g_SceneTimer, 0x49);
        if (g_SceneTimer >= 0x100U) {
            AdvanceGrandPrixClass();
        }
        DrawPrizeMoneyPanel(0);
        break;
    }
    DrawGrandprixIntro();
}
