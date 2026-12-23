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
 * Race-intro flyby: eases the view from one scripted keyframe to the next while
 * looking at the car, then fades into the driver's own viewpoint.
 */
void RunRaceIntroCamera(PlayerCarRuntime *car, s32 mode) {
    ScratchCamera *camera = SCRATCH_CAMERA;
    s32 eyeHeight = 28;
    Vec4 delta;

    if (mode < 90) {
        if (mode < 2) {
            /* The loader's declaration is volatile; the camera reads it plainly. */
            RaceIntroCameraScript **script = (RaceIntroCameraScript **)&g_RaceIntroCameraScript;

            g_RaceIntroCameraCursor = &(*script)->keys[(*script)->firstKeyIndex[g_RaceSeries]];
            *SCRATCH_VIEW_POSITION_BLOCK = *(Vec4 *)g_RaceIntroCameraCursor;
            g_RaceIntroCameraDelta.vx = -g_RaceIntroCameraCursor[0].x.word + g_RaceIntroCameraCursor[1].x.word;
            g_RaceIntroCameraDelta.vy = -g_RaceIntroCameraCursor[0].y.word + g_RaceIntroCameraCursor[1].y.word;
            g_RaceIntroCameraDelta.vz = -g_RaceIntroCameraCursor[0].z.word + g_RaceIntroCameraCursor[1].z.word;
            g_RaceIntroCameraTimer = g_RaceIntroCameraCursor->duration;
        } else if (mode == g_RaceIntroCameraCursor->startFrame) {
            g_RaceIntroCameraCursor++;
            g_RaceIntroCameraTimer = g_RaceIntroCameraCursor->duration;
            if (g_RaceIntroCameraCursor->mode == 1) {
                g_RaceIntroCameraDelta.vx = -g_RaceIntroCameraCursor->x.word + car->x;
                g_RaceIntroCameraDelta.vy = -g_RaceIntroCameraCursor->y.word + (car->y - eyeHeight);
                g_RaceIntroCameraDelta.vz = -g_RaceIntroCameraCursor->z.word + car->z;
            } else {
                g_RaceIntroCameraDelta.vx = -g_RaceIntroCameraCursor[0].x.word + g_RaceIntroCameraCursor[1].x.word;
                g_RaceIntroCameraDelta.vy = -g_RaceIntroCameraCursor[0].y.word + g_RaceIntroCameraCursor[1].y.word;
                g_RaceIntroCameraDelta.vz = -g_RaceIntroCameraCursor[0].z.word + g_RaceIntroCameraCursor[1].z.word;
            }
        }

        g_RaceIntroCameraTimer--;
        if (g_RaceIntroCameraTimer <= 0) {
            g_RaceIntroCameraTimer = 0;
        }

        if (g_RaceIntroCameraCursor->mode == 0) {
            camera->position.x = g_RaceIntroCameraCursor->x.word
                + g_RaceIntroCameraDelta.vx * rcos((g_RaceIntroCameraTimer << 10) / g_RaceIntroCameraCursor->duration) / 4096;
            camera->position.y = g_RaceIntroCameraCursor->y.word
                + g_RaceIntroCameraDelta.vy * rcos((g_RaceIntroCameraTimer << 10) / g_RaceIntroCameraCursor->duration) / 4096;
            camera->position.z = g_RaceIntroCameraCursor->z.word
                + g_RaceIntroCameraDelta.vz * rcos((g_RaceIntroCameraTimer << 10) / g_RaceIntroCameraCursor->duration) / 4096;

            delta.x = rsin(car->bodyYaw) / 128 + car->x - camera->position.x;
            delta.y = car->y - eyeHeight - camera->position.y;
            delta.z = rcos(car->bodyYaw) / 128 + car->z - camera->position.z;
            camera->angle.y = 0x400 - Atan2(delta.x, delta.z);
            camera->angle.x = 0x400 - Atan2(delta.y, SquareRoot12(delta.x * delta.x + delta.z * delta.z) >> 6);
            camera->angle.z = 0;
            SetCameraRotMatrix();
            SelectModelBank(0);
            DrawPlayerCarModel(car);
        } else {
            DrawFullscreenFadeTile(g_RaceIntroCameraTimer * 26, 0x29);
            camera->position = *(Vec4 *)&car->x;
            camera->position.y -= eyeHeight;
            camera->angle = *(Vec4 *)&car->bodyPitch;
            SetCameraRotMatrix();
        }
    } else {
        UpdateCamera(car, 0);
    }
}

void SeedFinishCamera(PlayerCarRuntime *car) {
    s32 yaw;

    g_CameraCar = *(GameCarRuntime *)car;

    g_CameraCar.x = g_TrackPoints[car->trackPointIndex].x;
    g_CameraCar.z = g_TrackPoints[car->trackPointIndex].z;
    g_CameraCar.y = g_TrackPoints[car->trackPointIndex].y - 0x40;
    g_CameraCar.speed += 0x40;
    yaw = car->facingBackwards << 11;
    yaw += 0xC00;
    yaw -= g_TrackPoints[car->trackPointIndex].angle;
    g_CameraCar.headingAngle = yaw;
    g_CameraCarSeedYaw = yaw;
    g_CameraCar.bodyYaw = yaw;
}
