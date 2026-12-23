#include "common.h"
#include "game/render.h"
#include "game/track_internal.h"
#include "game/race.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "psyq/gte.h"

void DrawFlybyScenery(void) {
    Matrix yaw;
    Matrix tilt;
    FlybySceneryState *state;

    state = &g_FlybyScenery;
    if (state->timer > 0) {
        BuildRotMatrixY(&yaw, 0x800 - state->rotationY);
        BuildRotMatrixX(&tilt, state->rotationX);
        MulMatrix2(&yaw, &tilt);
        MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &tilt);
        BuildRotMatrixZ(&yaw, state->rotationZ);
        MulMatrix2(&tilt, &yaw);
        SelectModelBank(2);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &state->position, &yaw);
        SCRATCH_ENV_MODE4 = 0;
        SubmitModel(SCRATCHPAD, g_ModelBankCount < 1);
    }
}

/* Starts the route scenery; its timer stays 0 while it is not running. */
void SeedRouteScenery(void) {
    SceneryMotionData *data = g_RouteSceneryData;

    g_RouteScenery.lap = 1;
    g_RouteScenery.timer = 1;
    g_RouteScenery.position = (data->start + g_RaceSeries)->position;
    g_RouteScenery.keyframeIndex = 0;
    g_RouteScenery.keyframeTime = 0;
    g_RouteSceneryKeyframe = &data->keyframes[*data->firstKeyframe[g_RaceSeries]];
    g_RouteScenery.rotationX = g_RouteSceneryKeyframe->rotationX;
    g_RouteScenery.rotationY = g_RouteSceneryKeyframe->rotationY;
    g_RouteScenery.rotationZ = g_RouteSceneryKeyframe->rotationZ;
}
