#include "common.h"
#include "game/asset.h"
#include "game/car.h"
#include "game/render_internal.h"
#include "game/save_internal.h"
#include "game/team_logo.h"
#include "psyq/gpu.h"

CarEntry g_SaveDefaults[13] = {
    { 0, 2, 0, 0, 0, 0, { 0, 0 } },
    { 0, 3, 0, 1, 1, 0, { 0, 0 } },
    { 0, 4, 1, 2, 2, 0, { 0, 0 } },
#if !defined(VERSION_DEMO)
    { 0, 1, 0, 3, 3, 1, { 0, 0 } },
#else
    { 2, 1, 0, 3, 3, 1, { 0, 0 } },
#endif
    { 0, 0, 0, 4, 4, 0, { 0, 0 } },
    { 0, 0, 0, 5, 5, 0, { 0, 0 } },
    { 0, 0, 1, 6, 6, 0, { 0, 0 } },
    { 0, 2, 0, 7, 7, 0, { 0, 0 } },
    { 0, 2, 1, 8, 8, 0, { 0, 0 } },
    { 0, 3, 1, 9, 9, 0, { 0, 0 } },
    { 0, 4, 0, 0, 0, 0, { 0, 0 } },
    { 0, 0, 1, 0, 0, 0, { 0, 0 } },
    { 0, 3, 1, 0, 0, 0, { 0, 0 } },
};

u8 g_DrawModeEnv[] = { 0, 0, 0, 0, 0, 1, 0, 1 };

s32 g_AssetLoadState = 0;

Rect g_TeamLogoClutRect = { 16, 480, 16, 1 };

TeamLogoRect g_TeamLogoRect = { { 656, 48, 16, 64 } };
