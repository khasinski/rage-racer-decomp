#ifndef GAME_TEST_MODE_H
#define GAME_TEST_MODE_H

#include "common.h"

/* Test harness state left in the pre-release build only. */
#if defined(VERSION_DEMO)
extern s32 g_TestFrameCount;
extern s32 g_TestFrameLimit;
extern s32 g_TestMode;
extern s32 g_TestParam;
extern u16 g_TestExitFlags;
#endif

#endif
