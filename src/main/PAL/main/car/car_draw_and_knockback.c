#include "common.h"
#include "game/car.h"
#include "game/race.h"
#include "game/state.h"
#include "game/render.h"
#include "game/random.h"

/*
 * Resets every rival for the race (or the attract demo) from its grid table;
 * slots with a negative value stay empty.
 */
void BuildStartingGrid(void) {
    s32 i;
    RaceGridSlot *slots;
    GameCarRuntime *car = g_Cars;

    g_ClosestRivalRank = 3;
    if (g_SceneId == 0xB) {
        slots = g_RaceGridSlots;
        g_RaceSeries = g_GrandPrixSeries;
        for (i = 0; i < 11; i++, car++) {
            car->activeFlag = 0;
            car->facingBackwards = *(s32 *)&g_RaceSeries;
            if (slots[i].value >= 0) {
                ClearCarMotionState(car);
                car->activeFlag = 1;
                InitRivalCar(car, i, slots);
                InitRivalCarAi(car, i, slots);
            } else {
                car->activeFlag = 0;
            }
        }
    } else {
        slots = g_AttractGridSlots;
        g_RaceSeries = g_GrandPrixSeries;
        for (i = 0; i < 11; i++, car++) {
            car->activeFlag = 0;
            car->facingBackwards = *(s32 *)&g_RaceSeries;
            if (slots[i].value >= 0) {
                ClearCarMotionState(car);
                car->activeFlag = 1;
                InitRivalCar(car, i, slots);
                InitRivalCarAi(car, i, slots);
            } else {
                car->activeFlag = 0;
            }
        }
    }

    SeedCarRouteMarkers();
}

void DrawCars(void) {
    s32 i;
    GameCarRuntime *car = g_Cars;

    SelectModelBank(1);
    for (i = 0; i < 11; i++, car++) {
        if (car->activeFlag != -1 && car->aiEnabled == 1) {
            DrawCar(GetCarRenderObject(car));
        }
    }
}

void DrawPlayerCarOnly(void) {
    SelectModelBank(1);
    DrawCar(GetCarRenderObject(g_Cars));
}

void ClearCarMotionState(GameCarRuntime *car) {
    car->collisionFlag = 0;
    car->motionMode = 0;
    car->motionModeTimer = 0;
    car->motionValue.value = 0;
    car->motionActive = 0;
    car->motionTimer = 0;
    car->velocityX = 0;
    car->velocityZ = 0;
    car->tiltCounter = 0;
    car->reserved8E = 0;
    car->verticalPitch = 0;
    car->bodyKickOffset = 0;
    car->verticalRoll = 0;
    car->reserved96 = 0;
    car->verticalMotionState = 0;
    car->verticalMotionTimer = 0;
    car->verticalMotionRate = 0;
    car->verticalTargetY = 0;
}

/*
 * Weight transfer: the body leans back (negative) while revving past the
 * redline, more so in the low gears, dips forward under braking or sliding, and
 * otherwise settles back to level.
 */
void UpdateCarTiltCounter(GameCarRuntime *car) {
    GameCarAiBlock *ai = GetCarAiBlock(car);

    if (g_RacePhase < 2) {
        car->tiltCounter = 8;
        return;
    }

    if (car->verticalMotionState == 0) {
        if (car->engineRpm >= g_CarSpec->redline && car->acceleratorInput > 0x80 &&
            car->slideInput.halves.low == 0) {
            car->tiltCounter -= 4;
            if (car->tiltCounter < -((9 - car->currentGear) * 5)) {
                car->tiltCounter = -((9 - car->currentGear) * 5);
            }
            return;
        }
        if ((ai->brakeInput > 0x80 || ai->slideInput.halves.low > 0) && car->speed > 0x50) {
            car->tiltCounter += 2;
            if (car->tiltCounter > 8) {
                car->tiltCounter = 8;
            }
            return;
        }
    }

    car->tiltCounter = car->tiltCounter * 3 / 4;
}

/*
 * Applies and decays the collision shake: while motionActive/motionTimer are
 * set, subtracts the knock-back velocity from the car position and damps it by
 * 7/8 each frame.
 */
void ApplyCarKnockback(GameCarRuntime *car) {
    u32 timer;

    if (car->motionActive != 0) {
        timer = car->motionTimer - 1;
        car->motionTimer = timer;
        if ((s16)timer <= 0) {
            car->motionActive = 0;
            car->motionTimer = 0;
        }

        car->x -= car->velocityX;
        car->z -= car->velocityZ;
        car->velocityX = car->velocityX * 7 / 8;
        car->velocityZ = car->velocityZ * 7 / 8;
    }
}

/* Direction away from the wall on the car's side of the track. */
static inline s32 GetPushAngle(s32 lateral, s32 wallAngle) {
    return (lateral < 0 ? wallAngle - 0x400 : wallAngle + 0x400) & 0xFFF;
}

static inline s32 ScaleTrig(s32 trig, s16 length) {
    return trig * length / 4096;
}

/*
 * Collision / boundary response: sets the car's knock-back motion vector
 * (velocityX / velocityZ, motionTimer, motionActive). Modes 0-1 bounce it off
 * the wall in proportion to its sideways speed, 2-3 give a fixed small push off
 * the wall, 4 takes half of the (x, z) impulse passed in.
 */
void SetCarKnockback(GameCarRuntime *car, s32 x, s32 z, s32 mode) {
    s16 angle;
    s16 wallAngle;
    s16 speed;

    car->motionActive = 1;
    if (mode < 2) {
        wallAngle = 0xC00 - car->trackHeading.half.low;
        angle = GetPushAngle(car->trackLateralOffset, wallAngle);
        if (car->speed > 800) {
            if (car->speed > 1800) {
                speed = 1800;
            } else {
                speed = car->speed;
            }
            speed = speed * rsin(GetAngleDistance(wallAngle, car->bodyYaw)) / 65536 + 10;
        } else {
            speed = rsin(GetAngleDistance(wallAngle, car->bodyYaw)) * 50 / 4096 + 10;
        }
        x = ScaleTrig(rsin(angle), speed);
        z = ScaleTrig(rcos(angle), speed);
        car->motionTimer = 30;
    } else if (mode < 4) {
        wallAngle = 0xC00 - car->trackHeading.half.low;
        angle = GetPushAngle(car->trackLateralOffset, wallAngle);
        x = rsin(angle) * 20 / 4096;
        z = rcos(angle) * 20 / 4096;
        car->motionTimer = 15;
    } else {
        x /= 2;
        z /= 2;
        car->motionTimer = 15;
    }

    car->velocityX = x;
    car->velocityZ = z;
}

void StartCarBodyKick(s32 strength, GameCarRuntime *car) {
    s32 angle;

    car->motionMode = strength;
    switch (strength) {
    case 1:
        car->motionModeTimer = 30;
        car->motionValue.value = car->verticalMotionTimer * 8;
        break;
    case 2:
        angle = GetAngleDistance(InterpolateTrackAngle(car->trackPointIndex), car->bodyYaw);
        if (angle > 0x400) {
            angle = 0x800 - angle;
        }
        if (car->speed < 0x140) {
            car->motionValue.value = 0;
        } else {
            car->motionValue.value = (car->speed - 0x140) * angle / 4096;
        }
        car->motionModeTimer = 30;
        if (Random15() & 0x80) {
            car->motionValue.value = -car->motionValue.value;
        }
        break;
    }
}
