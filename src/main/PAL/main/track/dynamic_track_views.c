#include "common.h"
#include "game/race.h"
#include "game/random.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/player_car_internal.h"
#include "game/track_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/track.h"
#include "game/vector.h"
#include "psyq/gte.h"

/* Flies the camera car along the track for the wheel mode scene:
 * it heads for the centre line two points on, picks up speed while updateMotion
 * is set, and the pad turns the view. The view then goes to the scratchpad and
 * the player car takes over the camera car's place on the track. */
void UpdateFreeLookCamera(void *car, s32 updateMotion) {
    ScratchCamera *view = SCRATCH_CAMERA;
    LVec forward;
    s32 target[3];
    s16 markerClamp[2];
    SVec ahead;
    LVec step;
    Matrix rotation;
    Matrix work;
    s32 index;
    s32 angle;
    s32 distance;
    s32 point;
    s32 wrapped;

    point = g_CameraCar.trackPointIndex;
    if (g_GrandPrixSeries != 0) {
        index = point + 2;
    } else {
        index = point - 2;
    }
    wrapped = index;
    if (index < 0) {
        wrapped = index + g_TrackPointCount;
    }
    index = wrapped % g_TrackPointCount;

    InterpolateTrackPoint(index, target, g_CameraCar.segmentFraction);
    angle = 0x400 - Atan2(target[0] - g_CameraCar.x, target[2] - g_CameraCar.z);
    g_CameraCarHeading += GetAngleDelta(g_CameraCarHeading, angle);
    g_CameraCar.bodyYaw = g_CameraCarHeading;

    if (updateMotion != 0) {
        if (g_CameraCarSpeedRamp < 50) {
            g_CameraCarSpeedRamp += 3;
        }
        g_CameraCarSpeed = (g_CameraCarSpeed + g_CameraCarSpeedRamp) * 94 / 100;
        g_CameraCarStepX = rsin(g_CameraCarHeading) * g_CameraCarSpeed / 256;
        g_CameraCarStepZ = rcos(g_CameraCarHeading) * g_CameraCarSpeed / 256;
        g_CameraCar.x += g_CameraCarStepX / 256;
        g_CameraCar.z += g_CameraCarStepZ / 256;

        if (ReadStablePadHeld() & PAD_UP) {
            g_FreeCameraAngleOffset[0] -= 8;
        } else if (ReadStablePadHeld() & PAD_DOWN) {
            g_FreeCameraAngleOffset[0] += 8;
        }
        if (ReadStablePadHeld() & PAD_LEFT) {
            g_FreeCameraAngleOffset[1] -= 16;
        } else if (ReadStablePadHeld() & PAD_RIGHT) {
            g_FreeCameraAngleOffset[1] += 16;
        }
    }
    if (g_FreeCameraAngleOffset[0] >= 0) {
        g_FreeCameraAngleOffset[0] = 0;
    } else if (g_FreeCameraAngleOffset[0] < -255) {
        g_FreeCameraAngleOffset[0] = -256;
    }

    g_CameraCar.bodyYaw += g_FreeCameraAngleOffset[1];
    AccumulateLapProgress(&g_CameraCar);
    markerClamp[0] = 0;
    markerClamp[1] = 0;
    UpdateCarTrackState(&g_CameraCar, g_CameraCar.trackPointIndex, markerClamp);

    view->position = *(Vec4 *)&g_CameraCar.x;
    view->position.y -= 48;
    view->angle = *(Vec4 *)&g_CameraCar.bodyPitch;
    view->angle.x += g_FreeCameraAngleOffset[0];

    BuildRotMatrixY(&rotation, view->angle.y);
    BuildRotMatrixX(&work, view->angle.x);
    MulMatrix2(&work, &rotation);
    BuildRotMatrixZ(&work, view->angle.z);
    MulMatrix2(&work, &rotation);

    ahead.vx = 0;
    ahead.vy = 0;
    ahead.vz = 0x18C0;
    work.m[0][0] = rotation.m[0][0];
    work.m[0][1] = rotation.m[1][0];
    work.m[0][2] = rotation.m[2][0];
    work.m[1][0] = rotation.m[0][1];
    work.m[1][1] = rotation.m[1][1];
    work.m[1][2] = rotation.m[2][1];
    work.m[2][0] = rotation.m[0][2];
    work.m[2][1] = rotation.m[1][2];
    work.m[2][2] = rotation.m[2][2];
    ApplyMatrix(&work, &ahead, &step);

    target[0] = (step.x >> 4) + view->position.x;
    target[1] = (step.y >> 4) + view->position.y;
    target[2] = (step.z >> 4) + view->position.z;
    forward.x = target[0] - view->position.x;
    forward.y = target[1] - view->position.y;
    forward.z = target[2] - view->position.z;
    view->angle.y = 0x400 - Atan2(forward.x, forward.z);
    distance = SquareRoot12(forward.x * forward.x + forward.z * forward.z);
    view->angle.x = 0x400 - Atan2(forward.y, distance >> 6);

    g_PlayerCar.trackSection = g_CameraCar.trackSection;
    g_PlayerCar.progressA = g_CameraCar.progressA;
    g_PlayerCar.progressB = g_CameraCar.progressB;
    g_PlayerCar.trackProgress = g_CameraCar.trackProgress;
    SetCameraRotMatrix();
}

/* Draws a course model with an additive tint; model 1 stands in for models the
 * course does not have. */
static inline void SubmitTintedCourseModel(s32 tint, s32 model) {
    SCRATCH_ENV_MODE4 = tint;
    SubmitCourseModel(SCRATCHPAD, model < g_CourseModelCount ? model : 1);
}

void DrawStartGridScenery(s32 timer) {
    Matrix rotation;
    Vec4 position;
    s32 frame;
    s32 stride;

    if (g_RacePhase < 2 && timer > 80) {
        BuildRotMatrixY(&rotation, g_StartGridSceneryAngle[g_RaceSeries]);
        MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotation);
        if (timer - 90 > 0) {
            /* Fifteen models make one stride; each stride moves it on. */
            position = g_StartGridSceneryPos[g_RaceSeries];
            frame = (timer - 90) / 3;
            position.x += g_StartGridSceneryStep[g_RaceSeries].x * (stride = frame / 15);
            position.z += g_StartGridSceneryStep[g_RaceSeries].y * stride;
            if (g_CourseIndex % 4 == 3) {
                position.z += 0x5000;
            }
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
            SubmitTintedCourseModel(0, frame % 15 + 0x28);
        } else {
            position = g_StartGridSceneryPos[g_RaceSeries];
            if (g_CourseIndex % 4 == 3) {
                position.z += 0x5000;
            }
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
            SubmitTintedCourseModel(0, 0x28);
        }
    }
}

void ResetFreeLookCamera(void) {
}

void DrawAnimatedScenery(s32 timer, s32 instance) {
    Matrix rotation;
    Matrix pitch;
    Vec4 position;

    position = g_AnimSceneryPos[instance];
    if ((g_CourseIndex & 3) == 3) {
        position.z += 0x5000;
    }
    if (g_GrandPrixClass == 5) {
        return;
    }
    if (!(g_VisibleCellMask[(position.z + 0x400) / 0x800] & (1 << (position.x + 0x400) / 0x800))) {
        return;
    }

    g_AnimSceneryFrame = timer / 4 % 16;
    if (g_AnimSceneryFrame == 0 && timer % 8 == 0 && g_RacePaused == 0) {
        g_AnimSceneryTint = 0;
        g_AnimSceneryRacePosition = g_RacePosition;
        g_AnimSceneryVariant = (Random15() & 7) / 3;
        if (g_AnimSceneryRacePosition > 3) {
            g_AnimSceneryRacePosition = 0;
        }
    }

    BuildRotMatrixY(&rotation, position.w);
    BuildRotMatrixX(&pitch, g_AnimSceneryPitch[instance]);
    MulMatrix(&rotation, &pitch);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotation);
    if (g_GrandPrixMode == 0) {
        return;
    }

    g_AnimSceneryTint = (timer >> 3 & 3) << 16;
    if (g_AnimSceneryRacePosition != 0) {
        if (g_AnimSceneryFrame < 13) {
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
            SubmitTintedCourseModel(0, g_AnimSceneryFrame + 10);
        } else {
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
            SubmitTintedCourseModel(0, g_AnimSceneryRacePosition);
        }
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(g_AnimSceneryTint, g_AnimSceneryVariant + 4);
    } else {
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(0, g_AnimSceneryFrame + 24);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(g_AnimSceneryTint, g_AnimSceneryVariant + 7);
    }
}

void DrawAnimatedScenery2(s32 timer, s32 instance, s32 isReplay, s32 animate) {
    Matrix rotation;
    Matrix pitch;
    Vec4 position;

    if (g_GrandPrixMode == 0) {
        return;
    }
    if (g_GrandPrixClass == 5) {
        return;
    }

    position = g_AnimSceneryPos[instance];
    if ((g_CourseIndex & 3) == 3) {
        position.z += 0x5000;
    }
    if (!(g_VisibleCellMask[(position.z + 0x400) / 0x800] & (1 << (position.x + 0x400) / 0x800))) {
        return;
    }

    g_AnimScenery2Frame = timer / 4 % 16;
    if (g_AnimScenery2Frame == 0 && timer % 8 == 0 && animate == 1) {
        g_AnimScenery2Tint = 0;
        g_AnimScenery2Variant = (Random15() & 7) / 3;
    }

    BuildRotMatrixY(&rotation, position.w);
    BuildRotMatrixX(&pitch, g_AnimSceneryPitch[instance]);
    MulMatrix(&rotation, &pitch);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotation);

    g_AnimScenery2Tint = (timer >> 3 & 3) << 16;
    if (isReplay != 0) {
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(0, g_AnimScenery2Frame + 10);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(g_AnimScenery2Tint, g_AnimScenery2Variant + 4);
    } else {
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(0, g_AnimScenery2Frame + 24);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &position, &rotation);
        SubmitTintedCourseModel(g_AnimScenery2Tint, g_AnimScenery2Variant + 7);
    }
}
