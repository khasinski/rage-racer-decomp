#include "common.h"
#include "game/car.h"
#include "game/car_internal.h"

s32 g_ShiftTargetSpeed = 0;

s32 g_RoadGrade = 0;

s32 g_UnusedCarWords[] = { 0, 0, 0 };

CarHullPoint g_PlayerHullPoints[6] = {
    { 0xFFE0, 64 },
    { 32, 64 },
    { 0xFFE8, 0xFFB8 },
    { 24, 0xFFB8 },
    { 0xFFE0, 16 },
    { 32, 16 },
};

CarHullPoint g_OpponentHullCorners[4] = { { 0xFFE6, 96 }, { 26, 96 }, { 0xFFE6, 0xFFF0 }, { 26, 0xFFF0 } };

CarHullPoint g_CarCornerOffsets[4] = { { 0xFFF1, 20 }, { 15, 20 }, { 0xFFF8, 0xFFF6 }, { 8, 0xFFF6 } };

LaunchSpeedThreshold g_LaunchSpeedThresholds[] = { { 960, 320 }, { 960, 320 }, { 960, 320 }, { 960, 320 }, { 960, 320 } };

s16 g_LaunchEnergyThresholds[] = { 450, 900, 1000, 1300, 1550, 0 };
