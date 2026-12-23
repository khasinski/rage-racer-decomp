#include "common.h"
#include "game/menu.h"
#include "game/menu_internal.h"
#include "game/menu_types.h"
#include "game/race.h"
#include "game/scene_handlers.h"
#include "game/state.h"
#include "game/vector.h"

OptionHintCaption g_OptionHintCaptions[] = {
    { 0, 72, 60, 64 },
    { 64, 72, 136, 140 },
    { 0, 96, 116, 120 },
    { 0, 120, 100, 104 },
    { 100, 120, 56, 60 },
    { 160, 144, 32, 36 },
    { 160, 144, 80, 82 },
};

u8 g_LastValidPadType = 65;

DVec g_ClassRecordCellPoints[] = {
    { 44, 184 },
    { 84, 184 },
    { 124, 184 },
    { 164, 184 },
    { 204, 184 },
    { 244, 232 },
    { 44, 280 },
    { 84, 280 },
    { 124, 280 },
    { 164, 280 },
    { 204, 280 },
};

ClassRecordSprite g_ClassRecordCellSprites[] = {
    { 0, 0, 96, 80, 0x7E48, 0x7E88, 0x7EC8, 0 },
    { 32, 0, 128, 80, 0x7E49, 0x7E89, 0x7EC9, 0 },
    { 64, 0, 160, 80, 0x7E4A, 0x7E8A, 0x7ECA, 0 },
    { 96, 0, 192, 80, 0x7E4B, 0x7E8B, 0x7ECB, 0 },
    { 128, 0, 224, 80, 0x7E4C, 0x7E8C, 0x7ECC, 0 },
    { 160, 0, 0, 160, 0x7E4D, 0x7E8D, 0x7ECD, 0 },
    { 192, 0, 32, 160, 0x7E4E, 0x7E8E, 0x7ECE, 0 },
    { 224, 0, 64, 160, 0x7E4F, 0x7E8F, 0x7ECF, 0 },
    { 0, 80, 96, 160, 0x7E50, 0x7E90, 0x7ED0, 0 },
    { 32, 80, 128, 160, 0x7E51, 0x7E91, 0x7ED1, 0 },
    { 64, 80, 160, 160, 0x7E52, 0x7E92, 0x7ED2, 0 },
};

Rgb g_ClassRecordNameSprites[] = {
    { 96, 108, 44 },
    { 140, 108, 40 },
    { 180, 108, 48 },
    { 0, 124, 52 },
    { 52, 124, 52 },
    { 152, 140, 44 },
    { 104, 124, 52 },
    { 156, 124, 64 },
    { 0, 140, 64 },
    { 64, 140, 48 },
    { 112, 140, 40 },
    { 0, 0, 0 },
};

void (*g_GameModeHandlers[])(void) = {
    UpdateOptionMenuFade,
    UpdateOptionRootMenu,
    UpdateClassRecordMenu,
    UpdateClassRecordBrowse,
    UpdateSoundOptionMenu,
    UpdateSoundSettingAdjust,
    UpdateScreenAdjustScreen,
    UpdateControllerConfigScreen,
    BeginNegconCalibration,
    UpdateNegconNeutralScreen,
    UpdateNegconSteerPlayScreen,
    UpdateNegconMaxTwistScreen,
    0,
};

s32 g_BgmRandomLabelTimer = 0;

s32 g_BgmRandomPlay = 0;

void (*g_BgmSelectSteps[])(void) = { UpdateBgmSelectLoad, UpdateBgmSelectFadeIn, UpdateBgmSelect, ExitBgmSelect, 0 };
