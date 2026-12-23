#include "common.h"
#include "game/asset.h"
#include "game/car.h"
#include "game/car_internal.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/track.h"
#include "game/vector.h"
#include "psyq/gte.h"

/*
 * Car route-steering update. Samples a look-ahead track point (two ahead or two
 * behind depending on the lap-direction flag g_RaceSeries), clamps the lateral
 * offset to the track half-width (`leftHalfWidth`/`rightHalfWidth`), projects the target point
 * off the centre-line along the inward normal (0x1000 - smoothed track angle),
 * then nudges the car's headingAngle toward that target (GetAngleDelta). Writes
 * the steer value into steeringAngle and the rival AI block at `aiEnabled`.
 */
void SteerCarAlongRoute(GameCarRuntime *car) {
    GameCarAiBlock *ai = GetCarAiBlock(car);
    s32 lateral = car->aiLateralOffset;
    s32 pointIndex = car->trackPointIndex;
    s32 index;
    s32 coords[3];
    s32 angle;
    s32 heading;

    car->reservedDC = 0;

    if (g_RaceSeries != 0) {
        index = pointIndex + 2;
    } else {
        index = pointIndex - 2;
    }
    index = WrapTrackPointIndex(index);

    if (lateral > g_TrackPoints[index].rightHalfWidth) {
        lateral = g_TrackPoints[index].rightHalfWidth * car->normalizedLateralOffset / 2048;
    } else if (lateral < -g_TrackPoints[index].leftHalfWidth) {
        lateral = -g_TrackPoints[index].leftHalfWidth * car->normalizedLateralOffset / 2048;
    }

    InterpolateTrackPoint(index, coords, car->segmentFraction);
    angle = 0x1000 - SmoothTrackAngle(index, car->segmentFraction);
    coords[0] += rsin(angle) * lateral / 4096;
    coords[2] += rcos(angle) * lateral / 4096;

    angle = 0x400 - Atan2(coords[0] - car->x, coords[2] - car->z);
    heading = (g_RaceSeries << 11) + 0xC00;
    heading -= car->trackHeading.value;
    car->steeringAngle = -GetAngleDelta(heading, angle) * 3;

    if (car->verticalMotionState == 0) {
        car->bodyYaw = ai->targetYaw = car->headingAngle =
            car->headingAngle + GetAngleDelta(car->headingAngle, angle);
    }
}
