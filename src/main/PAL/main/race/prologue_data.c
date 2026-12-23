#include "common.h"
#include "game/race.h"
#include "game/race_internal.h"
#include "game/scene_handlers.h"
#include "game/state.h"

const char g_TextNowLoading[] = "NOW LOADING";

s16 g_AttractTitleDelays[] = { 15, 256 };

void (*g_AttractDemoSteps[])(void) = { UpdateAttractDemoStart, UpdateAttractDemoRace, 0 };

PrologueLine g_PrologueLines[] = {
#if defined(VERSION_PAL)
    { 36, 6, "NO ONE KNOWS HOW THE RACE BEGAN" },
    { 36, 23, "OR HOW ITS DRIVERS BECAME KNOWN" },
    { 100, 40, "AS RAGE RACERS." },
    { 24, 66, "THEY LIVE DANGEROUSLY CLOSE TO THE" },
    { 28, 83, "EDGE; PUSHING BOTH THEIR CARS AND" },
    { 12, 100, "THEMSELVES TO THE LIMIT. THEY FEED ON" },
    { 32, 116, "THE BURNING FIRE OF COMPETITION;" },
    { 32, 133, "ARE FUELED BY THE RUSH OF SPEED;" },
    { 32, 150, "AND SHARE AN OVERWHELMING DESIRE" },
    { 112, 166, "FOR VICTORY." },
    { 40, 193, "FOR THESE ELITE FEW, THE WHOLE" },
    { 24, 210, "WORLD IS THEIR SPEEDWAY; BUT THERE" },
    { 52, 226, "CAN ONLY BE ONE ULTIMATE..." },
    { 116, 253, "RAGE RACER!" },
#elif defined(VERSION_USA)
    { 36, 8, "NO ONE KNOWS HOW THE RACE BEGAN" },
    { 36, 28, "OR HOW ITS DRIVERS BECAME KNOWN" },
    { 100, 48, "AS RAGE RACERS." },
    { 24, 80, "THEY LIVE DANGEROUSLY CLOSE TO THE" },
    { 28, 100, "EDGE; PUSHING BOTH THEIR CARS AND" },
    { 12, 120, "THEMSELVES TO THE LIMIT. THEY FEED ON" },
    { 32, 140, "THE BURNING FIRE OF COMPETITION;" },
    { 32, 160, "ARE FUELED BY THE RUSH OF SPEED;" },
    { 32, 180, "AND SHARE AN OVERWHELMING DESIRE" },
    { 112, 200, "FOR VICTORY." },
    { 40, 232, "FOR THESE ELITE FEW, THE WHOLE" },
    { 24, 252, "WORLD IS THEIR SPEEDWAY; BUT THERE" },
    { 52, 272, "CAN ONLY BE ONE ULTIMATE..." },
    { 116, 304, "RAGE RACER!" },
#else
    { 104, 8, "RAGE RACER...." },
    { 56, 32, "THE DEEP PRIMITIVE ROARING" },
    { 52, 48, "EXHAUST NOTES TITILLATE THE" },
    { 52, 64, "BASE INSTINCTS OF THOSE WHO" },
    { 48, 80, "BECOME KNOWN AS RAGE RACERS." },
    { 60, 104, "NO-ONE KNOWS HOW THE RACE" },
    { 40, 120, "STARTED OR HOW THE CONTESTANTS" },
    { 48, 136, "BECOME KNOWN AS RAGE RACERS." },
    { 40, 160, "CONTESTANTS DANGEROUSLY LIVING" },
    { 36, 176, "ON THE EDGE. THOSE WHO LIVE FOR" },
    { 44, 192, "THE MOMENT AND LOVE THE HEADY" },
    { 40, 208, "PERFUME OF NITRO,SMOKED RUBBER" },
    { 64, 224, "AND HOT ASPHALT. MEETING" },
    { 40, 240, "TOGETHER FOR ONE PURPOSE TO BE" },
    { 80, 256, "THE BEST THERE IS..." },
    { 96, 272, "THE ULTIMATE...." },
    { 88, 296, "THE #1 RAGE RACER." },
#endif
};

PrologueCameraCut g_PrologueCameraCuts[] = {
#if defined(VERSION_PAL)
    { 155, 4 },
    { 228, 5 },
    { 299, 6 },
    { 391, 7 },
    { 516, 8 },
    { 609, 0 },
    { 650, 1 },
    { 800, 9 },
    { 891, 10 },
    { 931, 2 },
#elif defined(VERSION_USA) || defined(VERSION_DEMO)
    { 186, 4 },
    { 274, 5 },
    { 359, 6 },
    { 470, 7 },
    { 620, 8 },
    { 741, 0 },
    { 780, 1 },
    { 960, 9 },
    { 1070, 10 },
    { 1118, 2 },
#else
    { 186, 4 },
    { 274, 5 },
    { 359, 6 },
    { 446, 7 },
    { 604, 8 },
    { 695, 0 },
    { 780, 1 },
    { 950, 9 },
    { 1035, 10 },
    { 1118, 2 },
#endif
    { 0, 0 },
};

void (*g_PrologueSteps[])(void) = {
    UpdatePrologueLoadStep0,
    UpdatePrologueLoadStep1,
    UpdatePrologueLoadStep2,
    UpdatePrologue,
    0,
};
