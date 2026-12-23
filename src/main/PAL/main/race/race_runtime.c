#include "common.h"
#include "game/track_internal.h"
#include "game/prim.h"
#include "game/audio.h"
#include "game/car.h"
#include "game/player_car_internal.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/vector.h"
#include "game/wheel_mode.h"
#include "psyq/gpu.h"
#include "psyq/gte.h"

/* Whether the player car is inside the +/-0x40 box around a WheelMode wheel. */
s32 IsCarNearWheelModeWheel(WheelModeWheel *wheel) {
    return g_PlayerCar.x - 0x40 < wheel->motion.x && wheel->motion.x < g_PlayerCar.x + 0x40 &&
           g_PlayerCar.z - 0x40 < wheel->motion.y && wheel->motion.y < g_PlayerCar.z + 0x40;
}

/*
 * Steps the six WheelMode wheels. A standing wheel hit by the car counts as a
 * hit, plays cue 0xA and takes off with twice the player's velocity; a rolling
 * one loses 1/16 of its speed per frame while tipping over to 0x400, and
 * retires to state 2 once it stops.
 */
void UpdateWheelModeWheels(void) {
    WheelModeWheel *wheel;
    s32 i;

    if (g_WheelModeCooldown != 0) {
        g_WheelModeCooldown--;
    }

    for (wheel = g_WheelModeWheels, i = 0; i < 6; i++, wheel++) {
        if (wheel->active == 0) {
            if (IsCarNearWheelModeWheel(wheel)) {
                g_WheelModeHitCount++;
                PlaySoundCue(0xA);
                wheel->active = 1;
                wheel->motion.velocity = g_PlayerVelocity[0];
                wheel->motion.velocity.x *= 2;
                wheel->motion.velocity.z *= 2;
                wheel->motion.velocityMagnitude =
                    (wheel->motion.velocity.x * wheel->motion.velocity.x +
                     wheel->motion.velocity.z * wheel->motion.velocity.z) / 0x2000;
            }
        } else if (wheel->active == 1) {
            wheel->motion.x += wheel->motion.velocity.x / 0x100;
            wheel->motion.y += wheel->motion.velocity.z / 0x100;
            wheel->motion.velocity.x = wheel->motion.velocity.x * 15 / 16;
            wheel->motion.velocity.z = wheel->motion.velocity.z * 15 / 16;
            wheel->motion.rotationY += wheel->motion.velocityMagnitude / 0x100;
            wheel->motion.velocityMagnitude = wheel->motion.velocityMagnitude * 15 / 16;

            if (wheel->motion.rotationZ < 0x400) {
                wheel->motion.rotationZ += 0x80;
            } else {
                wheel->motion.rotationZ = 0x400;
            }

            if (wheel->motion.velocity.x == 0 && wheel->motion.velocity.z == 0 &&
                wheel->motion.velocityMagnitude == 0) {
                wheel->active = 2;
            }
        }
    }
}

/*
 * Draws the six WheelMode wheels: model 2 of the player's car bank, submitted
 * twice, the second time turned by 0x800 (180 degrees).
 */
void DrawWheelModeWheels(void) {
    Matrix yaw;
    Matrix tilt;
    WheelModeWheel *wheel;
    s32 model;
    s32 i;

    model = 2;
    SelectModelBank(0);
    for (i = 0, wheel = g_WheelModeWheels; i < 6; i++, wheel++) {
        BuildRotMatrixY(&yaw, wheel->motion.rotationY);
        MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &yaw);
        BuildRotMatrixZ(&tilt, wheel->motion.rotationZ);
        MulMatrix(&yaw, &tilt);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &wheel->motion, &yaw);
        g_ScratchRenderMode = 0;
        SubmitModel(SCRATCHPAD, model < g_ModelBankCount ? model : 1);

        BuildRotMatrixY(&tilt, 0x800);
        MulMatrix2(&yaw, &tilt);
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &wheel->motion, &tilt);
        g_ScratchRenderMode = 0;
        SubmitModel(SCRATCHPAD, model < g_ModelBankCount ? model : 1);
    }
}

/* How many of the six WheelMode wheels have been hit. */
s32 CountHitWheelModeWheels(void) {
    WheelModeWheel *wheel = g_WheelModeWheels;
    s32 count;
    s32 i;

    count = 0;
    wheel = g_WheelModeWheels;
    for (i = 0; i < 6; i++, wheel++) {
        count += wheel->active != 0;
    }

    return count;
}

void DrawLapNumber(void) {
    u8 *cursor;
    SPRT *sprite;
    s32 lap;
    s32 divisor;
    s32 digits;
    s32 offset;
    s32 value;

    cursor = SCRATCH_PRIM_CURSOR_AS(u8);
    sprite = (SPRT *)cursor;
    lap = g_PlayerCar.lap;
    divisor = 1;
    digits = 0;
    offset = 0;

    while (1) {
        value = lap / divisor;
        if (value == 0 && digits > 0) {
            break;
        }
        SetSprt(cursor);
        SetShadeTex(cursor, 1);
        sprite->v0 = 0x48;
        sprite->w = 0x18;
        sprite->h = 0x20;
        sprite->y0 = 0x10;
        sprite->clut = 0x780B;
        sprite->x0 = 0x120 - offset;
        sprite->u0 = value % 10 * 24;
        divisor *= 10;
        offset += 0x18;
        digits++;
        cursor += sizeof(SPRT);
        AddPrim(g_DrawBuffer + 0xCC, sprite++);
    }

    SCRATCH_PRIM_CURSOR_AS(u8) = cursor;
    SCRATCH_PRIM_CURSOR_AS(u8) = QueueDrawModePrim(g_DrawBuffer + 0xCC, cursor, 9);
}

void UpdateWheelModeScene(void) {
    s32 nextScene = 0;
    u32 sceneTimer;

    g_SceneTimer++;
    if ((u32)g_SceneTimer <= 60) {
        DrawFullscreenFadeTile(255 - (g_SceneTimer - 6) * 11, 0x49);
    }
    if ((u32)g_SceneTimer > 570 && g_WheelModeSceneLatch == 0) {
        g_WheelModeSceneLatch = 1;
    }

    if (g_PlayerCar.progressB + g_PlayerCar.progressA >= g_PlayerCar.lap * g_TrackLength && g_PlayerCar.lap <= 256) {
        g_PlayerCar.lap++;
        SeedWheelModeWheels();
    }
    if (g_PlayerCar.lap > 256 && g_RacePhase == 2) {
        g_RacePhase = 4;
        g_RaceFadeTimer = 0;
    }

    if (g_RacePhase == 5) {
        if (g_RaceFadeTimer > 0) {
            DrawRaceEndBanner(g_RaceFadeTimer * 3);
            DrawFullscreenFadeTile(g_RaceFadeTimer * 3, 0x49);
            nextScene = 6;
        }
        if (g_RaceFadeTimer > 100) {
            ExitRaceScene(nextScene);
        }
        g_RaceFadeTimer++;
    } else if (g_RacePhase == 4) {
        DrawText8x8(0x5C, 0x78, &g_TextCongratulations, 0x7811);
        DrawFullscreenFadeTile(g_RaceFadeTimer * 2, 0x29);
        g_RaceFadeTimer++;
        if (g_RaceFadeTimer <= 200) {
            g_RaceFadeTimer++;
        } else {
            ExitRaceScene(6);
        }
    }

    sceneTimer = g_SceneTimer;
    g_AnimTimer++;
    if (sceneTimer >= 90 && g_RacePhase == 0) {
        g_RacePhase = 1;
    } else if (g_RacePhase == 0) {
        RunRaceIntroCamera(&g_PlayerCar, sceneTimer);
        g_WheelModeSceneLatch = 0;
        g_WheelModeHitCount = 0;
    } else if (g_RacePhase == 1 && (u32)g_SceneTimer > 210) {
        BeginCarStandingStart(&g_PlayerCar, sceneTimer);
        g_RacePhase = 2;
    }

    if (g_RacePhase < 4) {
        DrawStartCountdown(g_SceneTimer);
        PlayCountdownCues(g_SceneTimer);
    }

    if (g_RacePhase > 0) {
        UpdatePlayerCar(&g_PlayerCar);
    } else if (g_RacePhase == 0) {
        UpdateLoadedAudioVoices(0, 1);
    }
    DrawLapNumber();

    if (g_RacePhase > 0) {
        UpdateCamera(CAMERA_VIEW_CAR, &g_PlayerCar);
    }

    RequestTrackTexturePage(g_PlayerCar.trackSection);
    UpdateEnvironment();
    DrawSkyBackground();
    SCRATCH_ENV_MODE4 = g_IsEnvironmentMode4;
    DrawTerrainCells();
    DrawCourseObjects();
    DrawCourseScenery(g_CourseIndex & 3, g_SceneTimer, 1);
    GetTrackZoneBlend(g_PlayerCar.trackProgress);
    SetReverbDepth(g_ReverbZoneDepth, g_ReverbZoneDepth);
    DrawPlayerTachometer();
    UpdateTrackEventSound(g_PlayerCar.trackSection);
    if (g_RacePhase < 3) {
        UpdateWheelModeWheels();
        DrawWheelModeWheels();
    }
}

void ApplyTrackReverbZone(s32 position) {
    s32 depth;
    s32 i;

    depth = 0;
    if (position < 0) {
        position += g_TrackLength;
    }

    for (i = 0; i < 2; i++) {
        if (g_ReverbZones[g_RaceSeries][i].start < position && position < g_ReverbZones[g_RaceSeries][i].end) {
            depth = 0x46;
            break;
        }
    }

    SetReverbDepth(depth, depth);
}

/*
 * Volume and pan of a WheelMode sound source at (0x29DD, 0x6EF3), as in
 * UpdatePointAmbience. The results are never used: there is no return
 * statement and nothing calls this.
 */
s32 GetWheelModeAngle(s32 position) {
    s32 distance;
    s32 volume;
    s32 angle;
    s32 pan;
    s32 left;
    s32 right;

    distance = g_TrackLength + 0xB875;
    distance -= position;
    distance %= g_TrackLength;
    if (distance < 0x1A97) {
        volume = 0x80 - distance / 100;
    } else {
        distance = g_TrackLength - distance;
        if (distance < 0x801) {
            volume = 0x80 - distance / 10;
        } else {
            volume = 0;
        }
    }

    if (volume != 0) {
        pan = 0x40;
        volume = 0xC00 - Atan2(0x29DD - SCRATCH_VIEW_X, 0x6EF3 - SCRATCH_VIEW_Z);
        angle = (SCRATCH_VIEW_ANGLE_Y - (volume & 0xFFF)) & 0xFFF;
        left = volume + pan * rsin(angle) / 4096;
        right = volume + -pan * rsin(angle) / 4096;
    }
}

/*
 * Puts a rival on the grid: model from the grid slot, start position from the
 * course's rival start table (entry 0 is the player), heading along the track,
 * everything else at rest.
 */
void InitRivalCar(GameCarRuntime *car, s32 slot, RaceGridSlot *slots) {
    TrackEventData *events;
    s32 unused[4];
    CarTrackLimits limits;
    s32 yaw;

    car->initializedFlag = 1;
    car->modelIndex = slots[slot].halves.modelId;
    events = g_TrackEventData;
    car->collisionFlag = 0;
    car->aiEnabled = 1;
    car->rivalModelId = slots[slot].halves.modelId;
    car->trackPointIndex = events->rivalStarts[g_RaceSeries][slot + 1].trackPointIndex;
    car->x = events->rivalStarts[g_RaceSeries][slot + 1].x;
    car->z = events->rivalStarts[g_RaceSeries][slot + 1].z;
    car->y = 0;
    car->trackPointIndex = FindTrackSegment(car, car->trackPointIndex);
    car->bodyPitch = 0;
    yaw = 0xC00 - (g_RaceSeries << 11);
    yaw -= g_TrackPoints[car->trackPointIndex].angle;
    car->bodyYaw = yaw & 0xFFF;
    car->bodyRoll = 0;
    car->bodyRollVelocity = 0;
    car->progressB = 0;
    car->progressA = 0;
    car->trackProgress = 0;
    car->speed = 0;
    car->acceleration = 0;
    car->worldVelocityZ = 0;
    car->reservedCC = 0;
    car->worldVelocityX = 0;
    car->reservedE0 = 0;
    car->reservedDC = 0;
    car->reservedD8 = 0;
    car->motionZ = 0;
    car->motionY = 0;
    car->motionX = 0;
    car->routeIndex = 0;
    car->reserved116 = 0;
    car->reserved110 = 0;
    car->yawRate = 0;
    car->routeMarkerActive = 0;
    car->slideInput.value = 0;
    car->baseBodyYaw = car->bodyYaw;
    car->targetYaw = car->bodyYaw;
    car->headingAngle = car->bodyYaw;
    car->reservedF8 = 0;
    car->avoidanceActive = 0;
    car->reservedC4 = 0;
    car->routeMarkerIndex = 0;
    SeedCarLapProgress(car, events->rivalStarts[g_RaceSeries][slot + 1].modelId);

    car->activeFlag = events->rivalStarts[g_RaceSeries][slot + 1].modelId;
    if (car->activeFlag != -1) {
        limits.rightInset = 20;
        limits.leftInset = -20;
        UpdateCarTrackState(car, car->trackPointIndex, &limits);
        car->modelY = car->y;
        car->previousTrackProgress = car->trackProgress;
    }

    car->avoidanceStep = 0;
    car->aiLateralOffset = car->avoidanceTargetOffset = car->initialLateralOffset = car->trackLateralOffset;
    CopyCarBodyRotationToModel(car);
    car->reserved40 = 0;
    car->steeringAngle = 0;
    car->wheelRotation = 0;
    car->modelY = car->y;
}

void InitRivalCarAi(GameCarRuntime *car, s32 slot, RaceGridSlot *slots) {
    TrackEventData *events;
    GameCarAiBlock *ai;
    s32 config;

    config = slots[slot].value;
    events = g_TrackEventData;
    if (config >= 12) {
        config = 0;
    }

    car->targetSpeed = events->rivalAiConfigs[g_RaceSeries][config].speed * 1168 / 160;
    car->accelerationStep = events->rivalAiConfigs[g_RaceSeries][config].accelerationStep;
    car->boostAccelerationThreshold = events->rivalAiConfigs[g_RaceSeries][config].boostAccelerationThreshold;
    car->collisionBoostDuration = events->rivalAiConfigs[g_RaceSeries][config].collisionBoostDuration;
    car->boostAcceleration = events->rivalAiConfigs[g_RaceSeries][config].boostAcceleration;
    ai = GetCarAiBlock(car);
    car->boostTimer = 0;
    if (car->boostAccelerationThreshold < 0) {
        car->boostAccelerationThreshold = 0;
    } else if (car->boostAccelerationThreshold > 10) {
        car->boostAccelerationThreshold = 10;
    }
    if (ai->collisionBoostDuration < 0) {
        ai->collisionBoostDuration = 0;
    }
    if (ai->boostAcceleration <= 0) {
        ai->boostAcceleration = 0;
    } else if (ai->boostAcceleration > 15) {
        ai->boostAcceleration = 15;
    }
    ai->minimumSpeed = events->rivalAiConfigs[g_RaceSeries][config].minimumSpeed;
    if (ai->minimumSpeed <= 0x3C) {
        ai->minimumSpeed = 0x3C;
    }
    ai->engineRpmLow = events->rivalAiConfigs[g_RaceSeries][config].initialEngineRpm;
    if (ai->engineRpmLow <= 0) {
        ai->engineRpmLow = 0;
    }
    ai->accelerationLimit = ai->targetSpeed * 6 / 100;
    if (slot >= 4) {
        ai->gridTargetProgress = g_TrackLength / 12 + g_TrackLength / 40 * (slot - 4);
    } else {
        ai->gridTargetProgress = g_TrackLength / 12;
    }
}
