#include "common.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "game/player_car_internal.h"
#include "game/vector.h"
#include "psyq/gte.h"

/* The path camera eases an offset from the car (in car space) and an
 * orientation from one track camera node to the next over node->duration
 * frames. Both keep a start, a delta and a current value; the orientation has
 * three 12-bit angles and the pull-back distance.
 *
 * The chase camera keeps last frame's yaw in g_CamPathAngleDelta[CAMPATH_YAW]:
 * the two never run in the same frame. */
#define CAMPATH_PITCH 0
#define CAMPATH_YAW 1
#define CAMPATH_ROLL 2
#define CAMPATH_DIST 3

/* Track camera nodes choose one of modes 2 to 5; the first two are the views
 * the player drives with. */
enum {
    CAMERA_MODE_CAR,    /* driver's view, turned with the car body */
    CAMERA_MODE_CHASE,  /* behind the car, lagging its heading */
    CAMERA_MODE_FOLLOW, /* trackside, pulled part of the way to the car */
    CAMERA_MODE_PATH,   /* carried by the car, eased from node to node */
    CAMERA_MODE_SLIDE,  /* trackside, sliding from one point to another */
    CAMERA_MODE_ORBIT   /* circling the car */
};

/* One frame of turning right: the step grows with the square of the ramp, up
 * to the limit. */
static inline void StepChaseYawUp(s32 error) {
    g_ChaseYawStepLimit = error / 17 * 2 & 0xFFF;
    if (g_ChaseYawStepLimit > 0x40) {
        g_ChaseYawStepLimit = 0x40;
    }
    g_ChaseYawRampNeg = 0;
    g_ChaseYawRampPos += 8;
    g_ChaseYawStep = g_ChaseYawRampPos * g_ChaseYawRampPos / g_ChaseYawDamping;
    if (g_ChaseYawStepLimit < g_ChaseYawStep) {
        g_ChaseYawLag = g_ChaseYawStepLimit;
        g_ChaseYawRampPos = SquareRoot0(g_ChaseYawStepLimit * g_ChaseYawDamping);
    } else {
        g_ChaseYawLag = g_ChaseYawStep;
    }
}

/* The same to the left. */
static inline void StepChaseYawDown(s32 error) {
    g_ChaseYawStepLimit = error / 17 * 2 & 0xFFF;
    if (g_ChaseYawStepLimit > 0x40) {
        g_ChaseYawStepLimit = 0x40;
    }
    g_ChaseYawRampPos = 0;
    g_ChaseYawRampNeg += 8;
    g_ChaseYawStep = g_ChaseYawRampNeg * g_ChaseYawRampNeg / g_ChaseYawDamping;
    if (g_ChaseYawStepLimit < g_ChaseYawStep) {
        g_ChaseYawLag = -g_ChaseYawStepLimit;
        g_ChaseYawRampNeg = SquareRoot0(g_ChaseYawStepLimit * g_ChaseYawDamping);
    } else {
        g_ChaseYawLag = -g_ChaseYawStep;
    }
}

/* The faster the car, the quicker the chase camera turns after it. */
static inline void SetChaseYawDamping(void) {
    if (g_ChaseCarSpeed > 800) {
        g_ChaseYawDamping = 1250 - g_ChaseCarSpeed;
        if (g_ChaseYawDamping < 6) {
            g_ChaseYawDamping = 6;
        }
        g_ChaseYawDamping = (g_ChaseYawDamping * 8 / 50 + 8) / 10 + 1;
    } else {
        g_ChaseYawDamping = 1250 - g_ChaseCarSpeed;
        g_ChaseYawDamping =
            (g_ChaseYawDamping * 6 * g_ChaseYawDamping / 2500 - g_ChaseYawDamping * 70 / 50 + 224) / 10;
    }
}

/* Turns the chase camera towards the heading of the car, the shorter way. */
static inline void TurnChaseYaw(void) {
    s32 yawError;

    yawError = g_ChaseTargetYaw - g_CamPathAngleDelta[CAMPATH_YAW];
    if (yawError > 4) {
        if (yawError >= 0x800) {
            StepChaseYawDown(0x1000 - yawError);
        } else {
            StepChaseYawUp(g_ChaseTargetYaw - g_CamPathAngleDelta[CAMPATH_YAW]);
        }
    } else if (yawError < -4) {
        if (yawError < -0x7FF) {
            StepChaseYawUp(0x1000 - (g_CamPathAngleDelta[CAMPATH_YAW] - g_ChaseTargetYaw));
        } else {
            StepChaseYawDown(g_CamPathAngleDelta[CAMPATH_YAW] - g_ChaseTargetYaw);
        }
    } else {
        g_ChaseYawLag = 0;
        g_ChaseYawRampNeg = 0;
        g_ChaseYawRampPos = 0;
    }
}

/* Leaves in g_ChaseYawLag how far the camera still is behind the car. */
static inline void WrapChaseYaw(void) {
    s32 lag;

    g_ChaseYaw = (g_CamPathAngleDelta[CAMPATH_YAW] + g_ChaseYawLag) & 0xFFF;
    if (g_ChaseTargetYaw < g_ChaseYaw) {
        g_ChaseYawLag = g_ChaseTargetYaw - g_ChaseYaw;
        lag = g_ChaseYawLag;
        if (lag < -0x7FF) {
            lag += 0x1000;
        }
        g_ChaseYawLag = lag;
    } else {
        g_ChaseYawLag = g_ChaseTargetYaw - g_ChaseYaw;
        lag = g_ChaseYawLag;
        if (lag >= 0x800) {
            lag -= 0x1000;
        }
        g_ChaseYawLag = lag;
    }
}

static inline void CopyTransposed(Matrix *out, Matrix *in) {
    out->m[0][0] = in->m[0][0];
    out->m[0][1] = in->m[1][0];
    out->m[0][2] = in->m[2][0];
    out->m[1][0] = in->m[0][1];
    out->m[1][1] = in->m[1][1];
    out->m[1][2] = in->m[2][1];
    out->m[2][0] = in->m[0][2];
    out->m[2][1] = in->m[1][2];
    out->m[2][2] = in->m[2][2];
}

/* Heads for a new node from wherever the path camera is now, or from the node
 * itself when another camera was showing. */
static inline void StartCameraPath(s32 node) {
    g_CamPathNode = node;
    g_CamPathFrame = 0;
    if (g_CameraModePrev == CAMERA_MODE_PATH) {
        g_CamPathOffsetStart[0] = g_CamPathOffset[0];
        g_CamPathOffsetStart[1] = g_CamPathOffset[1];
        g_CamPathOffsetStart[2] = g_CamPathOffset[2];
        g_CamPathAngleStart[CAMPATH_PITCH] = g_CamPathAngle[CAMPATH_PITCH];
        g_CamPathAngleStart[CAMPATH_YAW] = g_CamPathAngle[CAMPATH_YAW];
        g_CamPathAngleStart[CAMPATH_ROLL] = g_CamPathAngle[CAMPATH_ROLL];
        g_CamPathAngleStart[CAMPATH_DIST] = g_CamPathAngle[CAMPATH_DIST];
    } else {
        g_CamPathOffsetStart[0] = g_TrackCameras[node].offset[0];
        g_CamPathOffsetStart[1] = g_TrackCameras[node].offset[1];
        g_CamPathOffsetStart[2] = g_TrackCameras[node].offset[2];
        g_CamPathAngleStart[CAMPATH_PITCH] = g_TrackCameras[node].data.orientation.pitch;
        g_CamPathAngleStart[CAMPATH_YAW] = g_TrackCameras[node].data.orientation.yaw;
        g_CamPathAngleStart[CAMPATH_ROLL] = g_TrackCameras[node].data.orientation.roll;
        g_CamPathAngleStart[CAMPATH_DIST] = g_TrackCameras[node].data.orientation.distance;
    }
}

void UpdateCamera(CameraViewMode viewMode, GameRenderObject *car) {
    SVec eyeOffset;
    LVec local;
    LVec world;
    Vec4 toCar;
    Matrix carRotation;
    Matrix work;
    Matrix cameraRotation;
    Matrix carToWorld;
    ScratchCamera *view;
    s32 previousNode;
    s32 node;
    s32 mode;
    u8 nodeChanged;
    s32 blend;
    s32 squaredX;
    s32 squaredZ;
    s32 *angle;
    s32 *pitch;
    s32 *chaseYaw;

    node = FindNearestTrackCamera(car);
    view = SCRATCH_CAMERA;
    previousNode = g_CameraNodeIndex;
    g_CameraNodeIndex = node;
    nodeChanged = node != previousNode;
    if (viewMode < CAMERA_VIEW_TRACK) {
        mode = viewMode;
    } else {
        mode = g_TrackCameras[node].mode;
    }

    switch (mode) {
    case CAMERA_MODE_CAR:
        view->position = *(Vec4 *)&car->x;
        view->angle = *(Vec4 *)&car->bodyPitch;
        BuildRotMatrixY(&carRotation, view->angle.y);
        BuildRotMatrixX(&work, view->angle.x);
        MulMatrix2(&work, &carRotation);
        BuildRotMatrixZ(&work, view->angle.z);
        MulMatrix2(&work, &carRotation);
        eyeOffset.vx = 0;
        eyeOffset.vy = -0x1C0;
        eyeOffset.vz = 0;
        CopyTransposed(&work, &carRotation);
        ApplyMatrix(&work, &eyeOffset, &toCar);
        view->position.x += toCar.x >> 4;
        view->position.y += toCar.y >> 4;
        view->position.z += toCar.z >> 4;
        view->angle.x += car->tiltCounter;
        g_CameraModePrev = CAMERA_MODE_CAR;
        break;

    case CAMERA_MODE_CHASE:
        view->position = *(Vec4 *)&car->x;
        g_ChaseTargetYaw = car->angleY & 0xFFF;
        g_ChaseCarSpeed = car->speed;
        if (g_CameraModePrev == CAMERA_MODE_CHASE) {
            chaseYaw = &g_CamPathAngleDelta[CAMPATH_YAW];
            *chaseYaw &= 0xFFF;
            g_ChaseYawRampNeg &= 0xFFF;
            g_ChaseYawRampPos &= 0xFFF;
        } else {
            g_CamPathAngleDelta[CAMPATH_YAW] = g_ChaseTargetYaw;
            g_ChaseYawRampNeg = 0;
            g_ChaseYawRampPos = 0;
        }
        SetChaseYawDamping();
        TurnChaseYaw();
        WrapChaseYaw();
        BuildRotMatrixY(&cameraRotation, -g_ChaseYawLag);
        BuildRotMatrixX(&work, -0x80);
        MulMatrix2(&work, &cameraRotation);
        g_CamPathAngleDelta[CAMPATH_YAW] = g_ChaseYaw;
        BuildRotMatrixY(&carRotation, car->angleY);
        BuildRotMatrixX(&work, car->bodyPitch);
        MulMatrix2(&work, &carRotation);
        BuildRotMatrixZ(&work, car->bodyRoll);
        MulMatrix2(&work, &carRotation);
        TransposeMatrix(&carRotation, &carToWorld);
        MulMatrix2(&cameraRotation, &carRotation);
        TransposeMatrix(&carRotation, &work);
        local.x = 0;
        local.y = -0x3C;
        local.z = 0x32;
        ApplyMatrixLV(&carToWorld, &local, &world);
        view->position.x += world.x;
        view->position.y += world.y;
        view->position.z += world.z;
        local.x = 0;
        switch (g_ChaseCameraPreset) {
        case 0:
            local.y = 0x3A;
            local.z = 0x118;
            break;
        case 1:
            local.y = 0x59;
            local.z = 0x140;
            break;
        case 2:
            local.y = 0x97;
            local.z = 0x190;
            break;
        }
        ApplyMatrixLV(&work, &local, &toCar);
        view->position.x -= toCar.x;
        view->position.y -= toCar.y;
        view->position.z -= toCar.z;
        toCar.w = SquareRoot0(toCar.x * toCar.x + toCar.z * toCar.z);
        view->angle.x = 0x400 - (Atan2(toCar.y + 0x28, toCar.w) & 0xFFF);
        view->angle.y = 0x400 - (Atan2(toCar.x, toCar.z) & 0xFFF);
        view->angle.z = car->bodyRoll - car->bodyRollVelocity;
        if (g_ChaseCameraPreset == 0) {
            view->angle.x -= 0x90;
        } else {
            view->angle.x -= 0x60;
        }
        g_CameraModePrev = CAMERA_MODE_CHASE;
        break;

    case CAMERA_MODE_FOLLOW:
        view->position = *(Vec4 *)&g_TrackCameras[node].data;
        BuildRotMatrixY(&carRotation, car->angleY);
        BuildRotMatrixX(&work, car->bodyPitch);
        MulMatrix2(&work, &carRotation);
        BuildRotMatrixZ(&work, car->bodyRoll);
        MulMatrix2(&work, &carRotation);
        TransposeMatrix(&carRotation, &carToWorld);
        local.x = g_TrackCameras[node].offset[0];
        local.y = g_TrackCameras[node].offset[1];
        local.z = g_TrackCameras[node].offset[2] + 0x32;
        ApplyMatrixLV(&carToWorld, &local, &world);
        toCar.x = view->position.x - (car->x + world.x);
        toCar.y = view->position.y - (car->y + world.y);
        toCar.z = view->position.z - (car->z + world.z);
        view->position.x -= toCar.x * g_TrackCameras[node].data.world.blend / 10000;
        view->position.y -= toCar.y * g_TrackCameras[node].data.world.blend / 10000;
        view->position.z -= toCar.z * g_TrackCameras[node].data.world.blend / 10000;
        toCar.x = view->position.x - (car->x + world.x);
        toCar.y = view->position.y - (car->y + world.y);
        toCar.z = view->position.z - (car->z + world.z);
        squaredX = toCar.x * toCar.x;
        squaredZ = toCar.z * toCar.z;
        view->angle.x = 0x400 - (Atan2(-toCar.y, SquareRoot0(squaredX + squaredZ)) & 0xFFF);
        view->angle.y = 0x400 - (Atan2(-toCar.x, -toCar.z) & 0xFFF);
        view->angle.z = 0;
        g_CameraModePrev = CAMERA_MODE_FOLLOW;
        break;

    case CAMERA_MODE_PATH:
        view->position = *(Vec4 *)&car->x;
        if (nodeChanged || g_CameraModePrev != CAMERA_MODE_PATH) {
            StartCameraPath(node);
            g_CamPathOffsetDelta[0] = g_TrackCameras[g_CamPathNode].offset[0] - g_CamPathOffsetStart[0];
            g_CamPathOffsetDelta[1] = g_TrackCameras[g_CamPathNode].offset[1] - g_CamPathOffsetStart[1];
            g_CamPathOffsetDelta[2] = g_TrackCameras[g_CamPathNode].offset[2] - g_CamPathOffsetStart[2];
            g_CamPathAngleDelta[CAMPATH_PITCH] =
                g_TrackCameras[g_CamPathNode].data.orientation.pitch - g_CamPathAngleStart[CAMPATH_PITCH];
            g_CamPathAngleDelta[CAMPATH_YAW] =
                g_TrackCameras[g_CamPathNode].data.orientation.yaw - g_CamPathAngleStart[CAMPATH_YAW];
            g_CamPathAngleDelta[CAMPATH_ROLL] =
                g_TrackCameras[g_CamPathNode].data.orientation.roll - g_CamPathAngleStart[CAMPATH_ROLL];
            g_CamPathAngleDelta[CAMPATH_DIST] =
                g_TrackCameras[g_CamPathNode].data.orientation.distance - g_CamPathAngleStart[CAMPATH_DIST];
            pitch = &g_CamPathAngleDelta[CAMPATH_PITCH];
            if (*pitch > 0) {
                if (*pitch >= 0x800) {
                    *pitch -= 0x1000;
                }
            } else if (*pitch < -0x7FF) {
                *pitch += 0x1000;
            }
            angle = &g_CamPathAngleDelta[CAMPATH_YAW];
            if (*angle > 0) {
                if (*angle >= 0x800) {
                    *angle -= 0x1000;
                }
            } else if (*angle < -0x7FF) {
                *angle += 0x1000;
            }
            angle = &g_CamPathAngleDelta[CAMPATH_ROLL];
            if (*angle > 0) {
                if (*angle >= 0x800) {
                    *angle -= 0x1000;
                }
            } else if (*angle < -0x7FF) {
                *angle += 0x1000;
            }
        } else if (g_CamPathFrame < g_TrackCameras[g_CamPathNode].duration) {
            g_CamPathFrame++;
        }
        blend = 0x1000 - rcos((g_CamPathFrame << 11) / g_TrackCameras[g_CamPathNode].duration);
        local.x = blend * g_CamPathOffsetDelta[0] / 0x2000 + g_CamPathOffsetStart[0];
        local.y = blend * g_CamPathOffsetDelta[1] / 0x2000 + g_CamPathOffsetStart[1];
        local.z = blend * g_CamPathOffsetDelta[2] / 0x2000 + g_CamPathOffsetStart[2];
        toCar.x = blend * g_CamPathAngleDelta[CAMPATH_PITCH] / 0x2000 + g_CamPathAngleStart[CAMPATH_PITCH];
        toCar.y = blend * g_CamPathAngleDelta[CAMPATH_YAW] / 0x2000 + g_CamPathAngleStart[CAMPATH_YAW];
        toCar.z = blend * g_CamPathAngleDelta[CAMPATH_ROLL] / 0x2000 + g_CamPathAngleStart[CAMPATH_ROLL];
        toCar.w = blend * g_CamPathAngleDelta[CAMPATH_DIST] / 0x2000 + g_CamPathAngleStart[CAMPATH_DIST];
        g_CamPathOffset[0] = local.x;
        g_CamPathOffset[1] = local.y;
        g_CamPathOffset[2] = local.z;
        g_CamPathAngle[CAMPATH_PITCH] = toCar.x & 0xFFF;
        g_CamPathAngle[CAMPATH_YAW] = toCar.y & 0xFFF;
        g_CamPathAngle[CAMPATH_ROLL] = toCar.z & 0xFFF;
        g_CamPathAngle[CAMPATH_DIST] = toCar.w;
        toCar.y -= car->angleY;
        BuildRotMatrixY(&cameraRotation, toCar.y);
        BuildRotMatrixX(&work, toCar.x);
        MulMatrix2(&work, &cameraRotation);
        BuildRotMatrixZ(&work, toCar.z);
        MulMatrix2(&work, &cameraRotation);
        BuildRotMatrixY(&carRotation, car->angleY);
        BuildRotMatrixX(&work, car->bodyPitch);
        MulMatrix2(&work, &carRotation);
        BuildRotMatrixZ(&work, car->bodyRoll);
        MulMatrix2(&work, &carRotation);
        TransposeMatrix(&carRotation, &carToWorld);
        MulMatrix2(&cameraRotation, &carRotation);
        TransposeMatrix(&carRotation, &work);
        local.z += 0x32;
        ApplyMatrixLV(&carToWorld, &local, &toCar);
        view->position.x += toCar.x;
        view->position.y += toCar.y;
        view->position.z += toCar.z;
        world.x = 0;
        world.y = 0;
        world.z = g_CamPathAngle[CAMPATH_DIST];
        ApplyMatrixLV(&work, &world, &toCar);
        view->position.x -= toCar.x;
        view->position.y -= toCar.y;
        view->position.z -= toCar.z;
        toCar.w = SquareRoot0(toCar.x * toCar.x + toCar.z * toCar.z);
        view->angle.x = 0x400 - (Atan2(toCar.y, toCar.w) & 0xFFF);
        view->angle.y = 0x400 - (Atan2(toCar.x, toCar.z) & 0xFFF);
        view->angle.z = 0;
        local.x = 0x1000;
        local.y = 0;
        local.z = 0;
        BuildRotMatrixY(&cameraRotation, -view->angle.y);
        ApplyMatrixLV(&cameraRotation, &local, &world);
        TransposeMatrix(&work, &cameraRotation);
        ApplyMatrixLV(&cameraRotation, &world, &local);
        view->angle.z = 0x400 - (Atan2(local.y, local.x) & 0xFFF);
        g_CameraModePrev = CAMERA_MODE_PATH;
        break;

    case CAMERA_MODE_SLIDE:
        view->position = *(Vec4 *)&g_TrackCameras[node].data;
        if (nodeChanged || g_CameraModePrev != CAMERA_MODE_SLIDE) {
            g_CamPathFrame = 0;
        } else if (g_CamPathFrame < g_TrackCameras[node].duration) {
            g_CamPathFrame++;
        }
        BuildRotMatrixY(&carRotation, car->angleY);
        BuildRotMatrixX(&work, car->bodyPitch);
        MulMatrix2(&work, &carRotation);
        BuildRotMatrixZ(&work, car->bodyRoll);
        MulMatrix2(&work, &carRotation);
        TransposeMatrix(&carRotation, &carToWorld);
        local.x = 0;
        local.y = g_TrackCameras[node].data.orientation.distance;
        local.z = 0x32;
        ApplyMatrixLV(&carToWorld, &local, &world);
        toCar.x = g_TrackCameras[node].offset[0] - view->position.x;
        toCar.y = g_TrackCameras[node].offset[1] - view->position.y;
        toCar.z = g_TrackCameras[node].offset[2] - view->position.z;
        view->position.x += toCar.x * g_CamPathFrame / g_TrackCameras[node].duration;
        view->position.y += toCar.y * g_CamPathFrame / g_TrackCameras[node].duration;
        view->position.z += toCar.z * g_CamPathFrame / g_TrackCameras[node].duration;
        toCar.x = view->position.x - (car->x + world.x);
        toCar.y = view->position.y - (car->y + world.y);
        toCar.z = view->position.z - (car->z + world.z);
        squaredX = toCar.x * toCar.x;
        squaredZ = toCar.z * toCar.z;
        view->angle.x = 0x400 - (Atan2(-toCar.y, SquareRoot0(squaredX + squaredZ)) & 0xFFF);
        view->angle.y = 0x400 - (Atan2(-toCar.x, -toCar.z) & 0xFFF);
        view->angle.z = 0;
        g_CameraModePrev = CAMERA_MODE_SLIDE;
        break;

    case CAMERA_MODE_ORBIT:
        view->position = *(Vec4 *)&car->x;
        BuildRotMatrixY(&cameraRotation, -g_OrbitCameraYaw);
        BuildRotMatrixY(&carRotation, car->angleY);
        BuildRotMatrixX(&work, car->bodyPitch);
        MulMatrix2(&work, &carRotation);
        BuildRotMatrixZ(&work, car->bodyRoll);
        MulMatrix2(&work, &carRotation);
        TransposeMatrix(&carRotation, &carToWorld);
        MulMatrix2(&cameraRotation, &carRotation);
        TransposeMatrix(&carRotation, &work);
        local.x = 0;
        local.y = 0;
        local.z = 0x32;
        ApplyMatrixLV(&carToWorld, &local, &world);
        view->position.x += world.x;
        view->position.y += world.y;
        view->position.z += world.z;
        local.x = 0;
        local.y = 0;
        local.z = g_OrbitCameraDistance;
        ApplyMatrixLV(&work, &local, &toCar);
        view->angle.x = 0x400 - (Atan2(toCar.y, g_OrbitCameraDistance) & 0xFFF);
        view->angle.y = 0x400 - (Atan2(toCar.x, toCar.z) & 0xFFF);
        view->angle.z = car->bodyRoll;
        view->position.x -= toCar.x;
        view->position.y -= toCar.y + 0x28;
        view->position.z -= toCar.z;
        g_CameraModePrev = CAMERA_MODE_ORBIT;
        break;
    }

    SetCameraRotMatrix();
    if (viewMode > CAMERA_VIEW_CAR && car == (GameRenderObject *)&g_PlayerCar) {
        SelectModelBank(0);
        DrawPlayerCarModel(car);
    }
}

/* The first word of the script is the first row of the sky tile map to draw;
 * 0 selects the sky of colour bands. */
void SetEnvironmentScript(u32 *script) {
    g_SkyRowBase = *script++;
    g_EnvScriptLength = *script++;
    g_EnvScriptCues = (GameEnvironmentCue *)script;
}
