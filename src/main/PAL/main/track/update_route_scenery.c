#include "common.h"
#include "game/vector.h"
#include "psyq/gte.h"
#include "game/render.h"
#include "game/track.h"
#include "game/race.h"

#include "game/track_internal.h"

void UpdateRouteScenery(void) {
    Matrix yaw;
    Matrix rotation;
    SVec forward;
    LVec step;
    s32 unused[4];
    SceneryMotionData *data;
    SceneryMotionKeyframe *key;
    s32 remaining;

    data = g_RouteSceneryData;
    if (g_RouteScenery.timer <= 0) {
        return;
    }
    g_RouteScenery.timer++;
    g_RouteScenery.keyframeTime++;
    if (g_RouteSceneryKeyframe[g_RouteScenery.keyframeIndex].duration == g_RouteScenery.keyframeTime) {
        g_RouteScenery.keyframeIndex++;
        g_RouteScenery.keyframeTime = 0;
    }
    if (g_RouteSceneryKeyframe[g_RouteScenery.keyframeIndex].duration == -1) {
        g_RouteScenery.keyframeIndex = 0;
        g_RouteSceneryKeyframe = &data->keyframes[*data->firstKeyframe[g_RaceSeries]];
        g_RouteScenery.rotationX = g_RouteSceneryKeyframe->rotationX;
        g_RouteScenery.rotationY = g_RouteSceneryKeyframe->rotationY;
        g_RouteScenery.rotationZ = g_RouteSceneryKeyframe->rotationZ;
        g_RouteScenery.position = (data->start + g_RaceSeries)->position;
        g_RouteScenery.timer = 1;
        g_RouteScenery.keyframeTime = 0;
    }

    key = &g_RouteSceneryKeyframe[g_RouteScenery.keyframeIndex];
    remaining = key->duration - g_RouteScenery.keyframeTime;
    g_RouteScenery.rotationX = (key[1].rotationX * g_RouteScenery.keyframeTime + key->rotationX * remaining) / key->duration;
    g_RouteScenery.rotationY = (key[1].rotationY * g_RouteScenery.keyframeTime + key->rotationY * remaining) / key->duration;
    g_RouteScenery.rotationZ = (key[1].rotationZ * g_RouteScenery.keyframeTime + key->rotationZ * remaining) / key->duration;
    forward.vx = 0;
    forward.vy = 0;
    forward.vz = -key->speed * 4;
    BuildRotMatrixY(&yaw, 0x800 - g_RouteScenery.rotationY);
    BuildRotMatrixX(&rotation, g_RouteScenery.rotationX);
    MulMatrix2(&yaw, &rotation);
    BuildRotMatrixZ(&yaw, g_RouteScenery.rotationZ);
    MulMatrix(&rotation, &yaw);
    ApplyMatrix(&rotation, &forward, &step);
    g_RouteScenery.position.x += step.x / 4;
    g_RouteScenery.position.y += step.y / 4;
    g_RouteScenery.position.z += step.z / 4;
}
