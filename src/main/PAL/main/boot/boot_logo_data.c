#include "common.h"
#include "game/state.h"
#include "psyq/gte.h"

BootLogoState g_BootLogoState = 0;

#if defined(VERSION_PAL)
s32 g_BootLogoTimer = 0;
#endif

#if defined(VERSION_PAL)
s32 g_BootLogoHoldTimer = 150;
#endif

Matrix g_DefaultColorMatrix = { { { 4096, 4096, 4096 }, { 4096, 4096, 4096 }, { 4096, 4096, 4096 } }, { 0, 0, 0 } };

Matrix g_DefaultLightMatrix = { { { 0, 0, -2048 }, { 682, -1024, -512 }, { -682, -1024, -512 } }, { 0, 0, 0 } };
