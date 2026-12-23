#include "common.h"
#include "game/asset.h"
#include "game/race.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "game/vector.h"
#include "psyq/gte.h"

void DrawRouteScenery(void) {
    Matrix yaw;
    Matrix tilt;

    BuildRotMatrixY(&yaw, 0x800 - g_RouteScenery.rotationY);
    BuildRotMatrixX(&tilt, g_RouteScenery.rotationX);
    MulMatrix2(&yaw, &tilt);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &tilt);
    BuildRotMatrixZ(&yaw, g_RouteScenery.rotationZ);
    MulMatrix2(&tilt, &yaw);
    SelectModelBank(1);
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &g_RouteScenery.position, &yaw);
    SCRATCH_ENV_MODE4 = 0;
    SubmitModel(SCRATCHPAD, g_ModelBankCount > 0x25 ? 0x25 : 1);
}

void InitShuttleScenery(void) {
    GameShuttleScenery *entry = &g_ShuttleScenery[0];

    if ((g_CourseIndex & 3) == 2) {
        g_ShuttleScenery[1].pathIndex = 2;
        g_ShuttleScenery[1].position = g_ShuttlePathPoints[2].endpoint[0];
        g_ShuttleScenery[1].angleX = g_ShuttlePathAngles[g_ShuttleScenery[1].pathIndex].vx;
        g_ShuttleScenery[1].angleY = g_ShuttlePathAngles[g_ShuttleScenery[1].pathIndex].vy;
        g_ShuttleScenery[1].angleZ = g_ShuttlePathAngles[g_ShuttleScenery[1].pathIndex].vz;
        g_ShuttleScenery[1].startEndpoint = 0;
        g_ShuttleScenery[1].travelStep = 0;
        g_ShuttleScenery[1].dwellCounter = g_ShuttlePathDwellMax[g_ShuttleScenery[1].pathIndex];
        entry->pathIndex = 1;
    } else {
        entry->pathIndex = 0;
    }
    entry->position = g_ShuttlePathPoints[entry->pathIndex].endpoint[0];
    entry->angleX = g_ShuttlePathAngles[entry->pathIndex].vx;
    entry->angleY = g_ShuttlePathAngles[entry->pathIndex].vy;
    entry->angleZ = g_ShuttlePathAngles[entry->pathIndex].vz;
    entry->startEndpoint = 0;
    entry->travelStep = 0;
    entry->dwellCounter = g_ShuttlePathDwellMax[entry->pathIndex];
}
