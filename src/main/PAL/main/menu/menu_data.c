#include "common.h"
#include "game/menu.h"
#include "game/scene_handlers.h"
#include "game/vector.h"
#include "psyq/gte.h"

Vec4 g_MenuViewScale = { 4096, 8192, 4096, 0 };

s32 g_CarPriceTable[] = {
       2600,   11300,   70500,  361500,   14500,   69400,  329300,  143300,
     583700,       0,    1600,   13200,   61900,  310000,    4000,   10600,
      69900,  362500,   15200,   62400,  331400,  136700,  577000,   20000,
      77500,  405700,  151600,  559700,  695900, 2143500, 2836800, 6666666,
};

Matrix g_MenuColorMatrix = { { { 3072, 4096, 4096 }, { 3072, 4096, 4096 }, { 3072, 4096, 4096 } }, { 0, 0, 0 } };

Matrix g_MenuLightMatrix = { { { 0, -1024, 2048 }, { 682, -1024, -512 }, { -682, -1024, -512 } }, { 0, 0, 0 } };

char *g_CarManufacturerNames[] = {
         "AGE",      "AGE",      "AGE",    "GNADE",
     "LEIZARD",  "LEIZARD",  "LEIZARD", "ASSOLUTO",
    "ASSOLUTO", "ASSOLUTO",      "AGE",  "LEIZARD",
    "ASSOLUTO",
};

char *g_EngineSpecLabels[] = {
    "CAR-0", "CAR-1", "CAR-2", "CAR-3", "CAR-4", "CAR-5", "CAR-6", "CAR-7",
    "CAR-8", "CAR-9", "CAR-A", "CAR-B", "CAR-C",
};

s32 g_LogoSampleCharIndex = 0;

s32 g_LogoSampleBackIndex = 0;

s32 g_UnusedLogoSampleWord = 0;

s32 g_LogoSampleSavedIndex = 0;

s32 g_PaintColorIndex = 0;

void (*g_MenuScreenUpdate[])(void) = {
    EnterCourseSelectScreen,
    UpdateCourseSelectScreen,
    UpdateRankingScreen,
    EnterCarSelectScreen,
    UpdateCarSelectScreen,
    UpdateCustomizeScreen,
    UpdateDesignModeScreen,
    UpdateTeamLogoScreen,
    UpdateLogoSampleScreen,
    UpdateTeamNameScreen,
    UpdatePaintColorScreen,
    UpdateCarShopScreen,
    UpdateEngineerShopScreen,
    0,
};

s32 (*g_MenuScreenDraw[])(s32 step) = {
    ShopScreenNoOp,
    DrawCourseSelectScreen,
    DrawRankingScreen,
    ShopScreenNoOp,
    DrawCarSelectScreen,
    DrawCustomizeScreen,
    DrawDesignModeScreen,
    DrawTeamLogoScreen,
    DrawLogoSampleScreen,
    DrawTeamNameScreen,
    DrawPaintColorScreen,
    DrawCarShopScreen,
    DrawEngineerShopScreen,
    ShopScreenNoOp,
};
