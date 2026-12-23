#include "common.h"
#include "game/asset.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "psyq/gte.h"

void UpdateShuttleScenery(s32 instance) {
    GameShuttleScenery *entry = &g_ShuttleScenery[instance];
    s32 phase = entry->pathIndex;
    s32 side = entry->startEndpoint;
    s32 step = entry->travelStep;

    entry->position.x =
        (g_ShuttlePathPoints[phase].endpoint[side].x * (g_ShuttlePathTravelMax[phase] - step) +
         step * g_ShuttlePathPoints[phase].endpoint[1 - side].x) /
        g_ShuttlePathTravelMax[phase];
    entry->position.y =
        ((g_ShuttlePathTravelMax[phase] - step) *
             g_ShuttlePathPoints[phase].endpoint[side].y +
         step * g_ShuttlePathPoints[phase].endpoint[1 - side].y) /
        g_ShuttlePathTravelMax[phase];
    entry->position.z =
        ((g_ShuttlePathTravelMax[phase] - step) *
             g_ShuttlePathPoints[phase].endpoint[side].z +
         step * g_ShuttlePathPoints[phase].endpoint[1 - side].z) /
        g_ShuttlePathTravelMax[phase];

    if (entry->travelStep >= g_ShuttlePathTravelMax[phase]) {
        entry->travelStep = 0;
        entry->dwellCounter = 0;
        entry->startEndpoint ^= 1;
    } else if (entry->dwellCounter >= g_ShuttlePathDwellMax[phase]) {
        entry->travelStep++;
        entry->dwellCounter = g_ShuttlePathDwellMax[phase];
    } else {
        entry->dwellCounter++;
    }
}


void DrawShuttleScenery(s32 instance) {
    Matrix yaw;
    Matrix roll;
    GameShuttleScenery *entry = &g_ShuttleScenery[instance];
    s32 model;

    if ((g_VisibleCellMask[(entry->position.z + 0x400) / 0x800] & (1 << ((entry->position.x + 0x400) / 0x800))) ||
        g_CourseIndex == 2) {
        model = 0x3F;
        BuildRotMatrixY(&yaw, entry->angleY);
        BuildRotMatrixZ(&roll, entry->angleZ);
        MulMatrix2(&yaw, &roll);
        MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &roll);
        if ((g_CourseIndex & 3) >= 2) {
            model = 0x3C;
        }
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &entry->position, &roll);
        SCRATCH_ENV_MODE4 = 0;
        SubmitCourseModel(SCRATCHPAD, model < g_CourseModelCount ? model : 1);
    }
}
