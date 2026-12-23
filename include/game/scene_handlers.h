#ifndef GAME_SCENE_HANDLERS_H
#define GAME_SCENE_HANDLERS_H

/* Functions reached only through the handler tables in the data files
 * (g_SceneHandlers, g_GameModeHandlers, g_PrologueSteps, ...). */
void EnterAttractDemo(void);
void EnterAttractScene(void);
void EnterBgmSelectScreen(void);
void EnterCourseSelectScreen(void);
void EnterFrontend(void);
void EnterLostRaceScreen(void);
void EnterPrizeScreen(void);
void EnterPrologue(void);
void EnterRaceEndScreen(void);
void EnterRaceScene(void);
void EnterRecordEntry(void);
void EnterRoundScreen(void);
void ExitBgmSelect(void);
void ReturnFromClassFmv(void);
void ReturnFromEndingFmv(void);
void ShopScreenNoOp(void);
void TickPrologueStep(void);
void UpdateAttractDemoRace(void);
void UpdateAttractDemoScene(void);
void UpdateAttractDemoStart(void);
void UpdateBgmSelect(void);
void UpdateBgmSelectFadeIn(void);
void UpdateBgmSelectLoad(void);
void UpdateBgmSelectScene(void);
void UpdateBootLogoScene(void);
void UpdateClassRecordBrowse(void);
void UpdateClassRecordMenu(void);
void UpdateEndingStill(void);
void UpdateLostRaceScreen(void);
void UpdateMenuMode(void);
void UpdateOptionMenuFade(void);
void UpdateOptionRootMenu(void);
void UpdateOptionScene(void);
void UpdatePrizeMoneyScreen(void);
void UpdatePrologue(void);
void UpdatePrologueLoadStep0(void);
void UpdatePrologueLoadStep1(void);
void UpdatePrologueLoadStep2(void);
void UpdateRaceEndScreen(void);
void UpdateRaceScene(void);
void UpdateRecordEntry(void);
void UpdateReplayScene(void);
void UpdateRoundScreen(void);
void UpdateScreenAdjustScreen(void);
void UpdateSoundOptionMenu(void);
void UpdateSoundSettingAdjust(void);

#endif
