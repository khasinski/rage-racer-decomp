#include "common.h"
#include "game/asset.h"
#include "game/vector.h"
#include "game/track.h"
#include "game/race.h"
#include "game/car.h"
#include "game/render.h"
#include "game/render_internal.h"

void SeedFinishCameraAlt(void *source) {
    GameCarRuntime *car = source;
    s32 yaw;

    g_CameraCar = *car;

    g_CameraCar.x = g_TrackPoints[car->trackPointIndex].x;
    g_CameraCar.z = g_TrackPoints[car->trackPointIndex].z;
    g_CameraCar.y = g_TrackPoints[car->trackPointIndex].y - 0x30;
    g_CameraCar.speed = 0;
    yaw = g_GrandPrixSeries << 11;
    yaw += 0xC00;
    yaw -= g_TrackPoints[car->trackPointIndex].angle;
    g_CameraCar.headingAngle = yaw;
    g_CameraCarSeedYaw = yaw;
    g_CameraCar.bodyYaw = yaw;
}
