#include "common.h"
#include "game/race.h"
#include "game/random.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "psyq/gte.h"

void DrawSpinningScenery(s32 timer, s32 animate) {
    Matrix yaw;
    Matrix spin;
    s32 busyCourse;
    s32 start;
    s32 end;
    s32 i;
    s32 model;

    busyCourse = (g_CourseIndex & 3) != 0;
    if (busyCourse) {
        start = 1;
        end = 4;
    } else {
        start = 0;
        end = 1;
    }

    for (i = start; i < end; i++) {
        if (animate) {
            g_SpinningSceneryAngle[i] += g_SpinningSceneryRate[busyCourse];
        }
        g_SpinningSceneryAngle[i] &= 0xFFF;

        BuildRotMatrixY(&yaw, g_SpinningScenery[i].yaw);
        MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &yaw);
        BuildRotMatrixZ(&spin, g_SpinningSceneryAngle[i]);
        MulMatrix2(&yaw, &spin);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, (Vec4 *)&g_SpinningScenery[i], &spin);
        SCRATCH_ENV_MODE4 = 0;
        SubmitCourseModel2(SCRATCHPAD, g_CourseModelCount > 0x3E ? 0x3E : 1);
    }

    if ((timer & 0x1FF) == 0 && animate) {
        g_SpinningSceneryRate[0] = Random15() & 0x1F;
        g_SpinningSceneryRate[1] = Random15() & 0x3F;
    }
}
