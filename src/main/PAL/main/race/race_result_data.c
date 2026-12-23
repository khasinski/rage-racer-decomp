#include "common.h"
#include "game/race.h"
#include "game/race_internal.h"
#include "game/render.h"

s16 g_CarModelBankTable[][2] = {
    { 0, 0 },
    { 5, 0 },
    { 10, 0 },
    { 15, 0 },
    { 20, 0 },
    { 20, 1 },
    { 25, 0 },
    { 25, 1 },
    { 30, 0 },
    { 30, 1 },
    { 30, 2 },
};

u8 g_CarModelByCourse[][11] = {
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 },
    { 1, 2, 0, 3, 4, 5, 6, 7, 8, 9, 10 },
    { 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10 },
    { 3, 0, 1, 2, 4, 5, 6, 7, 8, 9, 10 },
};

char *g_GrandPrixNames[] = {
         "CALME",      "BRISE",     "RAFALE",    "MISTRAL",
       "TEMPETE",     "DIABLE",    "AISANCE",  "AGITATION",
    "IRRITATION",     "COLERE",       "RAGE",
};

char *g_CourseNames[] = { "MYTHICAL COAST", "OVER PASS CITY", "LAKESIDE GATE", "THE EXTREME OVAL" };

ResultPanelArt g_ResultPanelArt = {
    { { 36, 48, 0 }, { 26, 64, 48 }, { 28, 56, 112 } },
    { 0, 0x7813, 0x78CE, 0x78CD },
    { 0, 0x7853, 0x784B, 0x788B, 0 },
};

ResultPlaceBarPosition g_ClassPlaceBarSizes[] = { { 184, 24 }, { 176, 28 }, { 168, 36 }, { 0, 0 } };

#if !defined(VERSION_JAPAN)
s16 g_ChanceDigits[] = { 48, 49, 50, 51, 52, 53 };
#else
s16 g_ChanceDigits[] = { 48, 49, 50, 51 };
#endif
