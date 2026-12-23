#include "common.h"
#include "game/memcard.h"
#include "game/menu.h"
#include "game/scene_handlers.h"
#include "game/screens.h"
#include "game/state.h"

void (*g_SceneHandlers[])(void) = {
    0,
    UpdateBootLogoScene,
    EnterFrontend,
    EnterTitleScreen,
    UpdateFrontend,
    UpdateFmv,
    InitMenuMode,
    ReturnFromClassFmv,
    UpdateMenuMode,
    EnterRoundScreen,
    UpdateRoundScreen,
    EnterRaceScene,
    UpdateRaceScene,
    EnterLostRaceScreen,
    UpdateLostRaceScreen,
    EnterRaceEndScreen,
    UpdateRaceEndScreen,
    UpdateReplayScene,
    EnterPrizeScreen,
    UpdatePrizeMoneyScreen,
    EnterRecordEntry,
    UpdateRecordEntry,
    EnterAttractScene,
    UpdateOptionScene,
    EnterMemoryCardMenu,
    EnterMemoryCardMenuFromLoad,
    UpdateMemoryCardMenu,
    EnterBgmSelectScreen,
    UpdateBgmSelectScene,
    EnterAttractDemo,
    UpdateAttractDemoScene,
    EnterPrologue,
    TickPrologueStep,
    ReturnFromEndingFmv,
    UpdateEndingStill,
    0,
};
