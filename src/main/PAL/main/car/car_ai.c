#include "common.h"
#include "game/car.h"
#include "game/car_internal.h"
#include "game/track.h"
#include "game/race.h"
#include "psyq/gte.h"

/* Shake of the body after a collision or a hard landing: a decaying sine on pitch and roll. */
void UpdateCarBodyKick(GameCarRuntime *car) {
    s32 amplitude;
    s32 wave;

    if (car->motionMode == 0) {
        return;
    }

    car->motionModeTimer--;
    if (car->motionModeTimer == 0) {
        car->motionMode = 0;
        car->bodyKickOffset = 0;
    }

    amplitude = car->motionModeTimer * car->motionValue.value / 128;
    wave = rsin(car->motionModeTimer * 3 * 4096 / 30) * amplitude / 2048;

    switch (car->motionMode) {
    case 1:
    case 5:
        car->bodyKickOffset = wave + amplitude;
        car->bodyPitch += car->bodyKickOffset;
        car->bodyKickOffset = wave + amplitude / 2;
        car->bodyRoll += car->bodyKickOffset / 2;
        break;
    case 2:
        if (car->verticalMotionState == 0) {
            car->bodyRoll += wave;
        }
        break;
    case 3:
        car->bodyKickOffset = wave + amplitude;
        car->bodyPitch += car->bodyKickOffset;
        break;
    case 4:
        car->bodyRoll += wave;
        break;
    }
}

/* Strength of the crest the car crossed this frame, or 0. Slow cars do not jump. */
s32 GetCarCrestTrigger(GameCarRuntime *car) {
    TrackEventData *eventData = g_TrackEventData;
    s32 progress;
    s32 behind;
    s32 direction;
    s32 ahead;
    s32 crossed;
    s32 i;

    if (car->speed < 800) {
        return 0;
    }

    progress = car->trackProgress;
    behind = car->previousTrackProgress;
    direction = car->facingBackwards;
    if (g_RaceSeries != 0) {
        progress = g_TrackLength - progress;
        behind = g_TrackLength - behind;
    }
    if (behind < progress) {
        ahead = progress;
    } else {
        ahead = behind;
        behind = progress;
    }
    if (ahead - behind >= 0x1000) {
        ahead = 0;
        behind = 0;
    }

    crossed = 0;
    for (i = 0; i < 8; i++) {
        if (eventData->crestEvents[direction][i].motionValue == -1) {
            break;
        }
        if (ahead >= eventData->crestEvents[direction][i].progress && behind < eventData->crestEvents[direction][i].progress) {
            crossed = 1;
            break;
        }
    }
    if (crossed) {
        return eventData->crestEvents[direction][i].motionValue;
    }
    return 0;
}

/*
 * Hop over a crest: crossing one starts the jump (verticalMotionState 1 = the
 * car leaves the ground, 2 = it only dips) from the current pitch, roll and
 * height; afterwards the nose keeps tilting further down each frame.
 */
void UpdateCarCrestHop(GameCarRuntime *car) {
    s32 value;

    if (car->verticalMotionState != 0) {
        value = car->verticalMotionTimer * car->verticalMotionTimer / 6;
        if (car->verticalPitch >= 300) {
            value >>= 8;
        }
        car->verticalPitch += value;
        car->verticalRoll += value / 4;
        car->bodyPitch = car->verticalPitch;
        car->bodyRoll = car->verticalRoll;
        return;
    }

    value = GetCarCrestTrigger(car);
    if (value == 0) {
        return;
    }

    car->verticalMotionState = 1;
    if (value > 0) {
        car->verticalMotionState = 1;
        car->verticalMotionRate = value * car->speed / -4800;
    } else {
        car->verticalMotionState = 2;
        car->verticalMotionRate = -value;
    }
    car->verticalMotionTimer = 0;
    car->verticalPitch = car->bodyPitch;
    car->verticalRoll = car->bodyRoll;
    car->verticalTargetY = car->y;
}

/*
 * Sideways slide through a fast corner: `pitch` starts it above speed 960, then
 * the yaw follows the decaying slide and settles back to 0.
 */
void UpdateCarSlideAngle(GameCarRuntime *car, s32 pitch) {
    GameCarAiBlock *ai = GetCarAiBlock(car);

    if (car->slideInput.value == 0) {
        if (car->yawRate == 0 && pitch != 0) {
            if (car->speed <= 960) {
                return;
            }
            car->slideInput.value = pitch * car->speed / 800;
            if (g_RaceSeries != 0) {
                car->slideInput.value = -car->slideInput.value;
            }
            car->yawRate = 0;
            return;
        }
        if (ai->slideInput.value == 0) {
            goto settle;
        }
    }
    ai->slideInput.value = ai->slideInput.value * 31 / 32;
    ai->yawRate -= ai->slideInput.value / 2;
    if (ai->yawRate >= 700) {
        ai->yawRate = 700;
    } else if (ai->yawRate <= -700) {
        ai->yawRate = -700;
    }
    return;
settle:
    if (ai->yawRate != 0) {
        ai->yawRate = ai->yawRate * 30 / 32;
        if (ai->yawRate == 0) {
            ai->markerDirection = 0;
        }
    }
}

void ApplyCarRacingLineHint(GameCarRuntime *car, s32 carIndex) {
    GameCarAiBlock *ai = GetCarAiBlock(car);
    TrackRacingLineHint *hint;
    s32 progress;

    progress = car->trackProgress >> 4;
    hint = &g_TrackEventData->racingLineHints[g_RaceSeries][car->routeIndex];
    if (progress < 0x20) {
        car->routeIndex = 0;
        progress = 0;
    }

    if (progress >= hint->start && progress <= hint->end) {
        if (carIndex < 4 && car->nearbyCarCount == 0) {
            if (car->aiLateralOffset > hint->minHeight && car->aiLateralOffset < hint->maxHeight) {
                car->aiLateralOffset += hint->heightAdjustment;
            }
        }
        return;
    }
    if (progress > hint->end) {
        ai->routeIndex++;
        if (g_TrackEventData->racingLineHints[g_RaceSeries][ai->routeIndex].start == -1) {
            ai->routeIndex = 0;
        }
        ai->racingLineHintState = 0;
        return;
    }
    car->racingLineHintState = 0;
}

void SeedCarRouteMarkers(void) {
    s32 car;
    s32 key;

    for (car = 0; car < 11; car++) {
        s32 progress = g_Cars[car].trackProgress >> 4;

        g_Cars[car].routeMarkerActive = 1;
        for (key = 0; key < 48; key++) {
            if (progress >= g_TrackEventData->aiSpeedKeys[g_RaceSeries][key].progress) {
                g_Cars[car].routeMarkerIndex = key;
                break;
            }
            if (g_TrackEventData->aiSpeedKeys[g_RaceSeries][key].progress == -1) {
                g_Cars[car].routeMarkerIndex = 0;
                break;
            }
        }
    }
}

void UpdateCarAiTargetSpeed(GameCarRuntime *car, s32 carIndex) {
    GameCarAiBlock *ai;
    TrackAiSpeedKey *keys[2];
    s16 progress[4];
    s16 speed[2];
    s16 pitch;
    s32 position;
    s32 marker;
    s32 span;

    ai = GetCarAiBlock(car);
    position = car->trackProgress >> 4;
    marker = car->routeMarkerIndex;

    if (position < 0x20) {
        car->routeMarkerIndex = 0;
    }
    if (marker < 0) {
        car->routeMarkerIndex = 0;
    }

    keys[0] = &g_TrackEventData->aiSpeedKeys[g_RaceSeries][marker];
    keys[1] = &g_TrackEventData->aiSpeedKeys[g_RaceSeries][marker + 1];
    progress[0] = keys[0]->progress;
    progress[1] = keys[1]->progress;
    if (carIndex < 4) {
        speed[0] = keys[0]->targetSpeeds[carIndex];
        speed[1] = keys[1]->targetSpeeds[carIndex];
    } else {
        speed[0] = keys[0]->targetSpeeds[3] * (85 - carIndex) / 100;
        speed[1] = keys[1]->targetSpeeds[3] * (85 - carIndex) / 100;
    }

    pitch = 0;
    if (position >= progress[0] && position <= progress[1]) {
        span = progress[1] - progress[0];
        pitch = keys[0]->pitch;
        if (span <= 0) {
            span = 1;
        }
        ai->accelerationLimit =
            (speed[0] + (speed[1] - speed[0]) * (position - progress[0]) / span) * 1168 / 160 * 6 /
            100;
    } else {
        if (position > progress[1]) {
            ai->markerDirection = 1;
            ai->markerCounter++;
            if (position < 0x20) {
                ai->markerCounter = 0;
            }
        } else {
            ai->markerDirection = 1;
            ai->markerCounter--;
            if (position < 0x20) {
                ai->markerCounter = 0;
            }
        }
    }

    if (ai->markerDirection != 0) {
        UpdateCarSlideAngle(car, pitch);
    }
}

s32 CollideRivalCars(GameCarRuntime *car, s32 index) {
    s16 rotation[4];
    s32 transformed[3];
    Matrix matrix;
    s16 velocityDelta[2];
    CarCollisionPoint quads[4][4];
    CarCollisionPoint samples[5];
    CarCollisionPoint carCorners[4];
    CarCollisionPoint otherCorners[4];
    GameCarRuntime *other;
    s32 nextIndex;
    s32 carProgress;
    s32 carLateralOffset;
    s32 hit;
    s32 corner;
    s32 quadIndex;
    s32 distance;
    s32 progressDelta;

    other = &g_Cars[index + 1];
    hit = 0;
    carProgress = car->trackProgress;
    carLateralOffset = car->trackLateralOffset;

    for (nextIndex = index + 1; nextIndex < 11; nextIndex++, other++) {
        if (other->activeFlag != -1 && other->verticalMotionState == car->verticalMotionState) {
            progressDelta =
                (other->trackProgress + g_TrackLength - carProgress) % g_TrackLength;
            distance = other->trackLateralOffset - carLateralOffset;
            if (distance < 0) {
                distance = -distance;
            }
            if (distance < 100 &&
                (progressDelta < 200 || g_TrackLength - 200 < progressDelta)) {
                velocityDelta[0] = other->x - car->x;
                velocityDelta[1] = other->z - car->z;

                rotation[0] = car->bodyPitch;
                rotation[2] = car->bodyRoll;
                rotation[1] = car->bodyYaw;
                RotMatrix(rotation, &matrix);
                SetRotMatrix(&matrix);

                for (corner = 0; corner < 4; corner++) {
                    rotation[0] = g_CarCollisionCorners[corner].x;
                    rotation[2] = g_CarCollisionCorners[corner].z;
                    rotation[1] = 0;
                    TransformCollisionVector(rotation, transformed);
                    carCorners[corner].x = transformed[0] >> 2;
                    carCorners[corner].z = transformed[2] >> 2;
                    quads[corner][corner] = carCorners[corner];
                }

                quads[0][1].x = quads[1][0].x = (carCorners[0].x + carCorners[1].x) / 2;
                quads[0][1].z = quads[1][0].z = (carCorners[0].z + carCorners[1].z) / 2;
                quads[0][2].x = quads[2][0].x = (carCorners[0].x + carCorners[2].x) / 2;
                quads[0][2].z = quads[2][0].z = (carCorners[0].z + carCorners[2].z) / 2;
                quads[1][3].x = quads[3][1].x = (carCorners[1].x + carCorners[3].x) / 2;
                quads[1][3].z = quads[3][1].z = (carCorners[1].z + carCorners[3].z) / 2;
                quads[2][3].x = quads[3][2].x = (carCorners[2].x + carCorners[3].x) / 2;
                quads[2][3].z = quads[3][2].z = (carCorners[2].z + carCorners[3].z) / 2;
                quads[0][3].x = quads[1][2].x = quads[2][1].x = quads[3][0].x =
                    (quads[0][1].x + quads[2][3].x) / 2;
                quads[0][3].z = quads[1][2].z = quads[2][1].z = quads[3][0].z =
                    (quads[0][1].z + quads[2][3].z) / 2;

                rotation[0] = other->bodyPitch;
                rotation[2] = other->bodyRoll;
                rotation[1] = other->bodyYaw;
                RotMatrix(rotation, &matrix);
                SetRotMatrix(&matrix);

                for (corner = 0; corner < 4; corner++) {
                    rotation[0] = g_CarCollisionCorners[corner].x;
                    rotation[2] = g_CarCollisionCorners[corner].z;
                    rotation[1] = 0;
                    TransformCollisionVector(rotation, transformed);
                    otherCorners[corner].x =
                        (transformed[0] >> 2) + velocityDelta[0];
                    otherCorners[corner].z =
                        (transformed[2] >> 2) + velocityDelta[1];
                }

                samples[0].x =
                    (otherCorners[0].x + otherCorners[1].x) / 2;
                samples[0].z =
                    (otherCorners[0].z + otherCorners[1].z) / 2;
                samples[1].x =
                    (otherCorners[0].x + otherCorners[2].x) / 2;
                samples[1].z =
                    (otherCorners[0].z + otherCorners[2].z) / 2;
                samples[2].x =
                    (otherCorners[1].x + otherCorners[3].x) / 2;
                samples[2].z =
                    (otherCorners[1].z + otherCorners[3].z) / 2;
                samples[3].x =
                    (otherCorners[2].x + otherCorners[3].x) / 2;
                samples[3].z =
                    (otherCorners[2].z + otherCorners[3].z) / 2;
                samples[4].x =
                    (samples[0].x + samples[2].x) / 2;
                samples[4].z =
                    (samples[0].z + samples[2].z) / 2;

                for (corner = 0; corner < 4; corner++) {
                    for (quadIndex = 0; quadIndex < 4; quadIndex++) {
                        hit = IsPointInQuad(
                            GetCarCollisionPointPacked(&quads[quadIndex][2]),
                            GetCarCollisionPointPacked(&quads[quadIndex][3]),
                            GetCarCollisionPointPacked(&quads[quadIndex][0]),
                            GetCarCollisionPointPacked(&quads[quadIndex][1]),
                            GetCarCollisionPointPacked(&otherCorners[corner]));
                        if (hit > 0) {
                            hit = quadIndex + 1;
                            break;
                        }
                    }
                    if (hit > 0) {
                        break;
                    }
                }

                if (hit <= 0) {
                    for (corner = 0; corner < 5; corner++) {
                        for (quadIndex = 0; quadIndex < 4; quadIndex++) {
                            hit = IsPointInQuad(
                                GetCarCollisionPointPacked(&quads[quadIndex][2]),
                                GetCarCollisionPointPacked(&quads[quadIndex][3]),
                                GetCarCollisionPointPacked(&quads[quadIndex][0]),
                                GetCarCollisionPointPacked(&quads[quadIndex][1]),
                                GetCarCollisionPointPacked(&samples[corner]));
                            if (hit > 0) {
                                hit = quadIndex + 1;
                                break;
                            }
                        }
                        if (hit > 0) {
                            break;
                        }
                    }
                }
                if (hit > 0) {
                    break;
                }
            }
        }
    }

    if (hit > 0) {
        if (hit < 3) {
            velocityDelta[0] = (s16)(other->worldVelocityX - car->worldVelocityX) / 32;
            velocityDelta[1] = (s16)(other->worldVelocityZ - car->worldVelocityZ) / 32;
            SetCarKnockback(car, 0, 0, 4);
            SetCarKnockback(
                other, velocityDelta[0], velocityDelta[1], 4);
            car->collisionFlag = 1;
            car->acceleration = (car->acceleration * 90) / 100;
            other->collisionFlag = 1;
        } else {
            velocityDelta[0] = (s16)(other->worldVelocityX - car->worldVelocityX) / 32;
            velocityDelta[1] = (s16)(other->worldVelocityZ - car->worldVelocityZ) / 32;
            SetCarKnockback(
                car, -velocityDelta[0], -velocityDelta[1], 4);
            SetCarKnockback(other, 0, 0, 4);
            other->acceleration = (other->acceleration * 90) / 100;
            car->collisionFlag = 1;
            other->collisionFlag = 1;
        }
    }
    return hit;
}
