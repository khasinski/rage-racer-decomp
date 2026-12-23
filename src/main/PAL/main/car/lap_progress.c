#include "common.h"
#include "game/car.h"
#include "game/track.h"
#include "game/race.h"

/* Seeds the launch-spin value from how far the revs sit above the power peak;
 * a car already in gear 2 or higher also starts losing grip. */
void BeginCarStandingStart(PlayerCarRuntime *car, s32 sceneTimer) {
    s32 value;
    s16 index;

    value = ((g_EngineRpm - g_PeakOutputRpm) * 10000) / g_CarSpec->revLimit;
    g_StandingStartState = 0;

    if (value < 0) {
        value = g_EngineRpm - 1000;
        if (g_EngineRpm < 2000) {
            value = 0;
        }
    } else {
        index = car->drive.gear;
        value *= g_PeakOutputValue / ((index * 200) + 300);
        car->drive.drivetrainTorque = car->drive.drivetrainTorque / index;
        if (car->drive.gear >= 2) {
            g_GripLossTimer = 200;
        }
    }

    g_StandingStartSpin = value;
}

/*
 * Walks the track-point ring from the event's start point to the car's current
 * point, summing segment lengths into progressA. `mode` picks which way round
 * to walk.
 */
void SeedCarLapProgress(GameCarRuntime *car, s32 mode) {
    s32 direction = g_RaceSeries;
    s32 target = car->trackPointIndex;
    s32 progress = 0;
    s32 index;
    s32 wrapped;

    car->progressA = 0;
    if (direction != 0) {
        index = g_TrackEventData->trackWalkStart;
        if (mode == 1) {
            s32 next;

            while (1) {
                index++;
                next = index % g_TrackPointCount;
                if (target == next) {
                    break;
                }
                progress += (s16)g_TrackPoints[next].segmentLength;
            }
        } else {
            while (1) {
                wrapped = index < 0 ? index + g_TrackPointCount : index;
                progress -= (s16)g_TrackPoints[wrapped % g_TrackPointCount].segmentLength;
                if (target == wrapped) {
                    break;
                }
                index--;
            }
        }
    } else {
        index = g_TrackEventData->trackWalkStart;
        if (mode == 0) {
            s32 next;

            do {
                index++;
                next = index % g_TrackPointCount;
                progress -= (s16)g_TrackPoints[next].segmentLength;
            } while (target != next);
        } else {
            while (1) {
                wrapped = index < 0 ? index + g_TrackPointCount : index;
                if (target == wrapped) {
                    break;
                }
                progress += (s16)g_TrackPoints[wrapped % g_TrackPointCount].segmentLength;
                index--;
            }
        }
    }
    car->progressA = progress;
}

static inline s32 WrapNegativePointIndex(s32 index) {
    if (index < 0) {
        index += g_TrackPointCount;
    }
    return index;
}

/*
 * Lap-progress accumulator. Relocates the car's trackPointIndex to the segment
 * that now contains it (FindTrackSegment), then walks the intervening points and
 * adds (forward) or subtracts (backward) their segmentLength into
 * car->progressA (progress). The two mirror-image branches select forward vs
 * reverse lap direction from the direction flag g_RaceSeries.
 */
void AccumulateLapProgress(GameCarRuntime *car) {
    s32 newIndex;
    s32 distance;
    s32 i;
    s32 behind;
    s32 ahead;

    distance = 1;
    newIndex = FindTrackSegment(car, car->trackPointIndex);
    if (newIndex < 0) {
        car->activeFlag = -1;
        return;
    }

    if (g_RaceSeries == 0) {
        while (newIndex != car->trackPointIndex) {
            behind = car->trackPointIndex - distance;
            behind = WrapNegativePointIndex(behind);
            ahead = (car->trackPointIndex + distance) % g_TrackPointCount;
            if (newIndex == behind) {
                for (i = 0; i < distance; i++) {
                    behind = car->trackPointIndex - i;
                    behind = WrapNegativePointIndex(behind);
                    car->progressA += (s16)g_TrackPoints[behind].segmentLength;
                }
                break;
            }
            if (newIndex == ahead) {
                for (i = 1; i <= distance; i++) {
                    car->progressA -= (s16)g_TrackPoints[(car->trackPointIndex + i) % g_TrackPointCount].segmentLength;
                }
                break;
            }
            distance++;
        }
    } else {
        while (newIndex != car->trackPointIndex) {
            behind = car->trackPointIndex - distance;
            behind = WrapNegativePointIndex(behind);
            ahead = (car->trackPointIndex + distance) % g_TrackPointCount;
            if (newIndex == ahead) {
                for (i = 0; i < distance; i++) {
                    car->progressA += (s16)g_TrackPoints[(car->trackPointIndex + i) % g_TrackPointCount].segmentLength;
                }
                break;
            }
            if (newIndex == behind) {
                for (i = 1; i <= distance; i++) {
                    behind = car->trackPointIndex - i;
                    behind = WrapNegativePointIndex(behind);
                    car->progressA -= (s16)g_TrackPoints[behind].segmentLength;
                }
                break;
            }
            distance++;
        }
    }
    car->trackPointIndex = newIndex;
}
