#include "common.h"
#include "game/audio.h"
#include "game/menu.h"
#include "game/race.h"
#include "game/random.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "game/player_car_internal.h"
#include "game/vector.h"
#include "psyq/gte.h"

void DrawStaticScenery(s32 shifted) {
    Matrix rotation;
    SceneryPlacement position;

    position = g_StaticScenery[0];
    if (shifted != 0) {
        position.z += 0x5000;
    }
    if (g_VisibleCellMask[(position.z + 0x400) / 0x800] & (1 << (position.x + 0x400) / 0x800)) {
        BuildRotMatrixY(&rotation, g_StaticScenery[0].yaw);
        MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotation);
        if (g_IsEnvironmentMode4 != 0) {
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, (Vec4 *)&position, &rotation);
            SCRATCH_ENV_MODE4 = 0;
            SubmitCourseModel(SCRATCHPAD, g_CourseModelCount > 0x3A ? 0x3A : 1);
        } else {
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, (Vec4 *)&position, &rotation);
            SCRATCH_ENV_MODE4 = 0;
            SubmitCourseModel2(SCRATCHPAD, g_CourseModelCount > 0x39 ? 0x39 : 1);
        }
    }
}

void DrawHighClassScenery(void) {
    Matrix rotation;
    Vec4 unused;
    

    BuildRotMatrixY(&rotation, g_StaticScenery[1].yaw);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotation);
    if (g_IsEnvironmentMode4 != 0) {
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, (Vec4 *)&g_StaticScenery[1], &rotation);
        SCRATCH_ENV_MODE4 = 0x10000;
        SubmitCourseModel(SCRATCHPAD, g_CourseModelCount > 0x3F ? 0x3F : 1);
    } else {
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, (Vec4 *)&g_StaticScenery[1], &rotation);
        SCRATCH_ENV_MODE4 = 0;
        SubmitCourseModel2(SCRATCHPAD, g_CourseModelCount > 0x3F ? 0x3F : 1);
    }
}

void DrawCourseScenery(s32 course, s32 timer, s32 animate) {
    DrawAnimatedScenery(timer, 0);
    if (g_GrandPrixClass == 5) {
        animate = 0;
    }

    switch (course) {
    case 0:
        DrawSpinningScenery(timer, animate);
        if (g_GrandPrixClass >= 4) {
            DrawHighClassScenery();
        }
        DrawStaticScenery(0);
        break;
    case 1:
        if (g_GrandPrixClass >= 2) {
            DrawSpinningScenery(timer, animate);
        }
        if (animate != 0) {
            UpdateShuttleScenery(0);
        }
        DrawShuttleScenery(0);
        DrawStaticScenery(0);
        break;
    case 2:
        if (animate != 0) {
            UpdateShuttleScenery(0);
            UpdateShuttleScenery(1);
        }
        DrawShuttleScenery(0);
        DrawShuttleScenery(1);
        DrawStaticScenery(0);
        break;
    case 3:
        DrawAnimatedScenery(timer, 1);
        DrawStaticScenery(1);
        break;
    }
}

void DrawCourseScenery2(s32 timer, s32 animate) {
    if (g_GrandPrixClass == 5) {
        animate = 0;
    }
    DrawAnimatedScenery2(timer, 0, g_SceneId == 0x11, animate);

    switch (g_CourseIndex & 3) {
    case 0:
        DrawSpinningScenery(timer, animate);
        if (g_GrandPrixClass >= 4) {
            DrawHighClassScenery();
        }
        DrawStaticScenery(0);
        break;
    case 1:
        if (g_GrandPrixClass >= 2) {
            DrawSpinningScenery(timer, animate);
        }
        if (animate != 0) {
            UpdateShuttleScenery(0);
        }
        DrawShuttleScenery(0);
        DrawStaticScenery(0);
        break;
    case 2:
        if (animate != 0) {
            UpdateShuttleScenery(0);
            UpdateShuttleScenery(1);
        }
        DrawShuttleScenery(0);
        DrawShuttleScenery(1);
        DrawStaticScenery(0);
        break;
    case 3:
        DrawAnimatedScenery2(timer, 1, g_SceneId == 0x11, animate);
        DrawStaticScenery(1);
        break;
    }
}

void SeedFlybyScenery(void) {
    SceneryMotionData *data = g_FlybySceneryData;
    FlybySceneryState *state = &g_FlybyScenery;

    state->lap = Random15() % g_LapCount + 1;
    if (state->lap <= 0) {
        state->lap = g_LapCount - 1;
    } else if (state->lap > g_LapCount) {
        state->lap = g_LapCount;
    }

    state->timer = 0;
    state->soundEnabled = 1;
    state->position = (data->start + g_RaceSeries)->position;
    g_FlybySceneryKeyframe = &data->keyframes[*data->firstKeyframe[g_RaceSeries]];
    state->volume = 0;
}

/*
 * Ticks the course's one scripted airborne prop and its engine sound; the model
 * is submitted elsewhere. Armed by a scene-counter match, then runs 451 frames,
 * integrating position from a keyframed heading and feeding a distance-attenuated
 * volume to SetPitchedSoundCue.
 */
void UpdateFlybyScenery(void) {
    Matrix mtxY;
    Matrix mtxX;
    s16 dir[4];
    s32 step[4];
    s32 delta[4];
    SceneryMotionData *data;
    FlybySceneryState *state;
    s32 series;
    s32 recordIndex;
    SceneryMotionKeyframe *kf;
    Matrix *mx;
    s32 dt;
    s32 cue;
    s32 pitch;
    s32 vol;
    s32 dist;
    s32 dx;
    s32 dy;
    s32 dz;

    data = g_FlybySceneryData;
    state = &g_FlybyScenery;

    if (g_PlayerCar.lap == state->lap) {
        series = g_RaceSeries;
        if (g_PlayerCar.trackSection == (series + data->triggerSection)[0][0]) {
            state->soundEnabled = 1;
            state->timer = 1;
            state->keyframeTime = 0;
            state->lap = 0;
            state->keyframeIndex = 0;
            state->position = (series + data->start)->position;
            state->rotationZ = 0;
            state->rotationY = 0;
            state->rotationX = 0;
            recordIndex = (g_RaceSeries + data->firstKeyframe)[0][0];
            g_FlybySceneryKeyframe = &data->keyframes[recordIndex];
        }
    }

    if (state->timer > 0) {
        state->timer = state->timer + 1;
        state->keyframeTime = state->keyframeTime + 1;
        if (state->timer >= 0x1C3) {
            state->timer = 0;
        }
        if (g_FlybySceneryKeyframe[state->keyframeIndex].duration ==
            state->keyframeTime) {
            state->keyframeIndex = state->keyframeIndex + 1;
            state->keyframeTime = 0;
        }
        if (g_FlybySceneryKeyframe[state->keyframeIndex].duration == -1) {
            state->keyframeIndex = 0;
        }
        kf = g_FlybySceneryKeyframe;
        state->rotationX =
            (kf[state->keyframeIndex + 1].rotationX * state->keyframeTime +
             kf[state->keyframeIndex].rotationX *
                 (dt = kf[state->keyframeIndex].duration - state->keyframeTime)) /
            kf[state->keyframeIndex].duration;
        state->rotationY =
            (kf[state->keyframeIndex + 1].rotationY * state->keyframeTime +
             kf[state->keyframeIndex].rotationY * dt) /
            kf[state->keyframeIndex].duration;
        state->rotationZ =
            (kf[state->keyframeIndex + 1].rotationZ * state->keyframeTime +
             kf[state->keyframeIndex].rotationZ * dt) /
            kf[state->keyframeIndex].duration;
        dir[0] = 0;
        dir[1] = 0;
        dir[2] = -kf[state->keyframeIndex].speed * 4;
        BuildRotMatrixY(&mtxY, 0x800 - state->rotationY);
        mx = &mtxX;
        BuildRotMatrixX(mx, state->rotationX);
        MulMatrix2(&mtxY, mx);
        BuildRotMatrixZ(&mtxY, state->rotationZ);
        MulMatrix(mx, &mtxY);
        ApplyMatrix(mx, dir, step);
        state->position.x = step[0] / 4 + state->position.x;
        state->position.y = step[1] / 4 + state->position.y;
        state->position.z = step[2] / 4 + state->position.z;
        if (state->soundEnabled == 1) {
            delta[0] = dx = g_PlayerCar.x - state->position.x;
            delta[1] = dy = g_PlayerCar.y - state->position.y;
            delta[2] = dz = g_PlayerCar.z - state->position.z;
            dist = SquareRoot12(dx * dx / 8 + dy * dy / 16 + dz * dz / 8) >> 12;
            if (dist < 0) {
                state->soundEnabled = 0;
                dist = 0x74;
            }
            vol = 0x74 - dist;
            if (vol >= 0x75) {
                vol = 0x74;
            }
            if (vol < 0) {
                vol = 0;
            }
            pitch = 0x1900;
            state->volume = vol;
        } else {
            vol = 0;
            state->volume = 0;
            pitch = 0;
        }
    } else {
        vol = 0;
        state->volume = 0;
        pitch = 0;
    }

    if (g_RacePhase >= 3) {
        pitch = 0;
        vol = 0;
    }

    switch (g_CourseIndex & 3) {
    default:
        cue = 1;
        pitch = 0;
        vol = 0;
        break;
    case 0:
        cue = 1;
        break;
    case 1:
        cue = 1;
        pitch = 0;
        vol = 0;
        break;
    case 3:
        cue = 2;
        break;
    case 2:
        cue = 2;
        break;
    }
    SetPitchedSoundCue(cue, pitch, vol);
}
