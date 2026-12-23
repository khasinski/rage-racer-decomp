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

/* Ramps the acceleration up to its limit; a collision or slipstream boost ramps it faster. */
static inline void UpdateBoostedAcceleration(GameCarRuntime *car, GameCarAiBlock *ai) {
    if (car->boostTimer > 0) {
        if (car->boostTimer > car->boostAccelerationThreshold && car->speed > 800) {
            car->acceleration = 0;
        } else if (car->acceleration <= ai->accelerationLimit) {
            car->acceleration += ai->boostAcceleration;
        } else {
            car->acceleration = ai->accelerationLimit;
        }
        ai->boostTimer--;
    } else if (car->acceleration <= car->accelerationLimit) {
        car->acceleration += car->accelerationStep;
    } else {
        car->acceleration = car->accelerationLimit;
    }
}

static inline void SetInverseRotation(Matrix *out, const Matrix *in) {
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

/* Rolls the body away from the turn, damped by 7/8 a frame, and applies the yaw rate to the wheels. */
static inline void UpdateSteeringRoll(GameCarRuntime *car, GameCarAiBlock *ai) {
    if (car->steeringAngle > 0x40) {
        car->bodyRollVelocity -= 6;
    } else if (car->steeringAngle < -0x40) {
        car->bodyRollVelocity += 6;
    }
    if (car->bodyRollVelocity != 0) {
        car->bodyRollVelocity = car->bodyRollVelocity * 7 / 8;
    }
    car->steeringAngle += ai->yawRate;
    if (car->steeringAngle >= 300) {
        car->steeringAngle = 300;
    } else if (car->steeringAngle <= -300) {
        car->steeringAngle = -300;
    }
}

/* Follows the crest height until the ground drops away faster than the car was rising. */
static inline void HoldCrestHeight(GameCarRuntime *car, s32 ground) {
    if (car->verticalTargetY >= ground - car->verticalMotionRate) {
        car->y = car->verticalTargetY;
    } else {
        car->verticalMotionState = 3;
        car->verticalMotionRate = car->verticalMotionTimer;
        car->y = car->verticalTargetY;
    }
}

/*
 * One frame of the rival field in an interactive race. Cars 4..10 split their
 * traffic-avoidance work across alternating frames.
 */
void UpdateRaceCars(void) {
    Vec4 position;
    Matrix unusedMatrix;  /* never referenced, but the frame has room for it */
    CarTrackLimits limits;
    Matrix rotation;
    Matrix work;
    SVec tailOffset;
    Matrix unusedMatrix2;
    s16 step;
    s16 i;
    GameCarRuntime *car;
    GameCarAiBlock *ai;

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        car->reservedF8 = 0;
        car->bodyYaw = car->baseBodyYaw;
        car->collisionFlag &= 1;
    }
    RankContenders();

    for (i = 0; i < 11; i++) {
        if (i >= 4 && (i & 1) != (g_AnimTimer & 1)) {
            continue;
        }
        if (g_Cars[i].activeFlag != -1) {
            UpdateCarTrafficAvoidance(&g_Cars[i], i);
        }
    }
    for (i = 0, car = g_Cars; i < 10; i++, car++) {
        CollideRivalCars(car, i);
    }
    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        UpdateCarAiTargetSpeed(car, i);
        ApplyCarRacingLineHint(car, i);
        ClampCarLateralOffset(car, i);
        SteerCarAlongRoute(car);
    }

    UpdateRivalRubberBand();
    for (i = g_ClosestRivalRank; i > 0; i--) {
        SlowRivalAhead(g_RankedCars[i], i);
    }

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        if (car->activeFlag != -1) {
            ai = GetCarAiBlock(car);
            UpdateBoostedAcceleration(car, ai);
            car->speed = car->speed * 94 / 100;
            car->speed += car->acceleration;
            car->bodyYaw += GetAngleDelta(car->bodyYaw, ai->targetYaw) / 5;
        }
    }

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        ai = GetCarAiBlock(car);
        if (car->activeFlag != -1) {
            car->baseBodyYaw = car->bodyYaw;
            car->worldVelocityX = rsin(car->headingAngle) * car->speed / 256;
            car->worldVelocityZ = rcos(car->headingAngle) * car->speed / 256;
            if (i < 4) {
                car->x -= car->motionX;
                car->z -= car->motionZ;
                if (car->yawRate < 0) {
                    step = -car->yawRate / 6;
                } else {
                    step = car->yawRate / 6;
                }
                BuildRotMatrixY(&rotation, car->bodyYaw);
                BuildRotMatrixX(&work, car->bodyPitch);
                MulMatrix2(&work, &rotation);
                BuildRotMatrixZ(&work, car->bodyRoll);
                MulMatrix2(&work, &rotation);
                tailOffset.vx = 0;
                tailOffset.vy = 0;
                tailOffset.vz = -step - 50;
                SetInverseRotation(&work, &rotation);
                ApplyMatrix(&work, &tailOffset, &car->motionX);
                car->x += car->motionX;
                car->z += car->motionZ;
            }
            position.x = ai->worldVelocityX * 6 / 1280 + car->x;
            position.z = ai->worldVelocityZ * 6 / 1280 + car->z;
            /* y and w of `position` are never set: UpdateCarTrackState recomputes y. */
            *GetCarVector4(car) = position;
            UpdateSteeringRoll(car, ai);
            car->bodyYaw += ai->yawRate;
        }
    }

    limits.rightInset = 60;
    limits.leftInset = -60;
    for (i = 0; i < 11; i++) {
        if (g_Cars[i].activeFlag != -1) {
            AccumulateLapProgress(&g_Cars[i]);
        }
    }
    for (i = 0; i < 11; i++) {
        if (g_Cars[i].activeFlag != -1) {
            if ((s16)g_Cars[i].motionTimer > 0) {
                ApplyCarKnockback(&g_Cars[i]);
            }
            UpdateCarTrackState(&g_Cars[i], g_Cars[i].trackPointIndex, &limits);
        }
    }

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        if (car->activeFlag != -1) {
            s32 ground;

            step = car->speed * 3;
            if (step > 0x1000) {
                step = 0x249;
            }
            car->wheelRotation = (car->wheelRotation + step) & 0xFFF;
            if (car->speed > 800) {
                car->wheelRotation |= 0x1000;
            }
            ground = car->y - 8;
            CopyCarBodyRotationToModel(car);
            car->bodyRoll += car->bodyRollVelocity;
            car->modelY = car->y;
            if (car->verticalMotionState != 0) {
                s16 frame;

                car->verticalMotionTimer++;
                if (car->verticalMotionState == 1) {
                    frame = car->verticalMotionTimer;
                    car->y += car->verticalMotionRate * frame + frame * frame * 72 / 100;
                    if (car->y >= ground) {
                        car->verticalMotionState = 0;
                    }
                } else if (car->verticalMotionState == 2) {
                    HoldCrestHeight(car, ground);
                } else {
                    frame = car->verticalMotionTimer - car->verticalMotionRate;
                    car->y = car->verticalTargetY + frame * frame * 216 / 100;
                    if (car->y >= ground) {
                        car->verticalMotionState = 0;
                    }
                }
                if (car->verticalMotionState == 0) {
                    car->y = ground + 8;
                    car->verticalPitch = 0;
                    car->verticalRoll = 0;
                    car->verticalMotionState = 0;
                    StartCarBodyKick(1, car);
                }
            }
            if (car->collisionFlag == 0) {
                UpdateCarBodyKick(car);
                UpdateCarCrestHop(car);
            } else {
                car->speed = car->speed * 97 / 100 * 97 / 100;
            }
        }
    }
}

/* Fall per frame squared, in 1/100 units, of a car thrown up by a crest: 6/5 larger
 * in the PAL build, matching its 50 Hz frame. */
#if defined(VERSION_PAL)
#define ATTRACT_JUMP_GRAVITY 72
#else
#define ATTRACT_JUMP_GRAVITY 60
#endif

/* Runs the corresponding all-cars pass for attract and replay scenes. */
void UpdateAttractCars(void) {
    Vec4 position;
    Matrix unusedMatrix;  /* never referenced, but the frame has room for it */
    CarTrackLimits limits;
    Matrix rotation;
    Matrix work;
    SVec tailOffset;
    Matrix unusedMatrix2;
    s16 step;
    s16 i;
    GameCarRuntime *car;
    GameCarAiBlock *ai;

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        car->reservedF8 = 0;
        car->collisionFlag = 0;
        car->bodyYaw = car->baseBodyYaw;
        car->progressA %= g_TrackLength;
    }

    for (i = 0; i < 11; i++) {
        if (g_Cars[i].activeFlag != -1) {
            UpdateCarTrafficAvoidance(&g_Cars[i], i);
        }
    }
    for (i = 0, car = g_Cars; i < 10; i++, car++) {
        CollideRivalCars(car, i);
    }
    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        UpdateCarAiTargetSpeed(car, i);
        ApplyCarRacingLineHint(car, i);
        ClampCarLateralOffset(car, i);
        SteerCarAlongRoute(car);
    }

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        if (car->activeFlag != -1) {
            ai = GetCarAiBlock(car);
            if (car->acceleration < car->accelerationLimit) {
                car->acceleration += car->accelerationStep;
            } else {
                car->acceleration = car->accelerationLimit;
            }
            car->speed = car->speed * 94 / 100;
            car->speed += car->acceleration;
            car->bodyYaw += GetAngleDelta(car->bodyYaw, ai->targetYaw) / 5;
        }
    }

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        ai = GetCarAiBlock(car);
        if (car->activeFlag != -1) {
            car->baseBodyYaw = car->bodyYaw;
            car->worldVelocityX = rsin(car->headingAngle) * car->speed / 256;
            car->worldVelocityZ = rcos(car->headingAngle) * car->speed / 256;
            if (i < 4) {
                car->x -= car->motionX;
                car->z -= car->motionZ;
                if (car->yawRate < 0) {
                    step = -car->yawRate / 6;
                } else {
                    step = car->yawRate / 6;
                }
                BuildRotMatrixY(&rotation, car->bodyYaw);
                BuildRotMatrixX(&work, car->bodyPitch);
                MulMatrix2(&work, &rotation);
                BuildRotMatrixZ(&work, car->bodyRoll);
                MulMatrix2(&work, &rotation);
                tailOffset.vx = 0;
                tailOffset.vy = 0;
                tailOffset.vz = -step - 50;
                SetInverseRotation(&work, &rotation);
                ApplyMatrix(&work, &tailOffset, &car->motionX);
                car->x += car->motionX;
                car->z += car->motionZ;
            }
#if defined(VERSION_PAL)
            position.x = ai->worldVelocityX * 6 / 1280 + car->x;
            position.z = ai->worldVelocityZ * 6 / 1280 + car->z;
#else
            position.x = ai->worldVelocityX / 256 + car->x;
            position.z = ai->worldVelocityZ / 256 + car->z;
#endif
            /* y and w of `position` are never set: UpdateCarTrackState recomputes y. */
            *GetCarVector4(car) = position;
            UpdateSteeringRoll(car, ai);
            car->bodyYaw += ai->yawRate;
        }
    }

    limits.rightInset = 60;
    limits.leftInset = -60;
    for (i = 0; i < 11; i++) {
        if (g_Cars[i].activeFlag != -1) {
            AccumulateLapProgress(&g_Cars[i]);
        }
    }
    for (i = 0; i < 11; i++) {
        if (g_Cars[i].activeFlag != -1) {
            if ((s16)g_Cars[i].motionTimer > 0) {
                ApplyCarKnockback(&g_Cars[i]);
            }
            UpdateCarTrackState(&g_Cars[i], g_Cars[i].trackPointIndex, &limits);
        }
    }

    for (i = 0, car = g_Cars; i < 11; i++, car++) {
        if (car->activeFlag != -1) {
            s32 ground;

            step = car->speed * 3;
            if (step > 0x1000) {
                step = 0x249;
            }
            car->wheelRotation = (car->wheelRotation + step) & 0xFFF;
            if (car->speed > 800) {
                car->wheelRotation |= 0x1000;
            }
            ground = car->y - 8;
            CopyCarBodyRotationToModel(car);
            car->bodyRoll += car->bodyRollVelocity;
            car->modelY = car->y;
            if (car->verticalMotionState != 0) {
                s16 frame;

                car->verticalMotionTimer++;
                if (car->verticalMotionState == 1) {
                    frame = car->verticalMotionTimer;
                    car->y += car->verticalMotionRate * frame + frame * frame * ATTRACT_JUMP_GRAVITY / 100;
                    if (car->y >= ground) {
                        car->verticalMotionState = 0;
                    }
                } else if (car->verticalMotionState == 2) {
                    HoldCrestHeight(car, ground);
                } else {
                    frame = car->verticalMotionTimer - car->verticalMotionRate;
                    car->y = car->verticalTargetY + frame * frame * (ATTRACT_JUMP_GRAVITY * 3) / 100;
                    if (car->y >= ground) {
                        car->verticalMotionState = 0;
                    }
                }
                if (car->verticalMotionState == 0) {
                    car->y = ground + 8;
                    car->verticalPitch = 0;
                    car->verticalRoll = 0;
                    car->verticalMotionState = 0;
                    StartCarBodyKick(1, car);
                }
            }
            if (car->collisionFlag == 0) {
                UpdateCarBodyKick(car);
                UpdateCarCrestHop(car);
            } else {
                car->speed = car->speed * 97 / 100 * 97 / 100;
            }
        }
    }
}
