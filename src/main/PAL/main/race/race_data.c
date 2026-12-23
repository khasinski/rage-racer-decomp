#include "common.h"
#include "game/car.h"
#include "game/race.h"
#include "game/wheel_mode.h"

WheelModeSeed g_WheelModeSeeds[] = {
    { 23850, 13850, 369, -182 },
    { 23850, 13850, 386, -134 },
    { 23850, 13850, 421, -180 },
    { 24411, 13650, 276, -148 },
    { 24411, 13650, 292, -101 },
    { 24411, 13650, 328, -146 },
    { 24188, 13634, 365, -144 },
    { 24188, 13634, 313, -146 },
    { 24188, 13634, 329, -98 },
    { 40077, 10320, 352, 77 },
};

/* Nothing reads these two. */
s32 g_UnusedRaceWords[] = { 1326, 1193 };

ReverbZone g_ReverbZones[2][2] = { { { 49111, 56417 }, { 115755, 123708 } }, { { 39132, 46128 }, { 105632, 113488 } } };

RaceGridSlot g_RaceGridSlots[] = { { 0 }, { 1 }, { 2 }, { 3 }, { 4 }, { 5 }, { 6 }, { 7 }, { 8 }, { 9 }, { 10 }, { -1 } };

RaceGridSlot g_AttractGridSlots[] = { { 0 }, { 1 }, { 2 }, { 3 }, { 4 }, { 5 }, { 6 }, { 7 }, { 8 }, { 9 }, { 10 }, { -1 } };

/* Nothing reads the rest of this block. */
s32 g_UnusedAttractWords[90] = { 63381, 69063, -5898140, 98304, 106496, 160, -1, -1, 65537 };

CarCollisionPoint g_CarCollisionCorners[4] = { { -96, 512 }, { 96, 512 }, { -96, -128 }, { 96, -128 } };

/* Nothing reads this either. */
s32 g_UnusedSceneryRecords[] = { 47735, 5964, 12666, 0, 4915280, 48184, 5979, 12503, 1, 983130, 0, 0, 0, 1, 65535 };
