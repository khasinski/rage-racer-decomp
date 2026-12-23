#include "common.h"
#include "game/render.h"

u8 g_CarMirrorBadgeStyles[] = { 0, 0, 0, 1, 2, 2, 2, 3, 3, 3, 0, 2, 3, 0, 0, 0 };

#if !defined(VERSION_DEMO)
u8 g_MirrorBadgeTexU[] = { 232, 48, 16, 80, 16, 40, 120, 16, 40, 160, 16, 48 };
#else
u8 g_MirrorBadgeTexU[] = { 232, 48, 16, 80, 16, 40, 120, 16, 40, 160, 16, 48, 0, 0, 0, 0 };
#endif
