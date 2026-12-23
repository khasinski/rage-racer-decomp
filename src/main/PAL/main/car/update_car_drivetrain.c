#include "common.h"
#include "asm_macros.h"
#include "game/state.h"
#include "game/track.h"
#include "game/race.h"
#include "game/car.h"
#include "game/car_internal.h"
#include "game/track_internal.h"
#include "game/render.h"

/* The PAL release scales down how much a neGcon's wheel angle slows the car. */
#if defined(VERSION_NTSC)
#define NEGCON_STEER_DRAG(steer) (steer)
#else
#define NEGCON_STEER_DRAG(steer) ((steer) * 5 / 6)
#endif

/* A corner wider than this counts as the car's reference radius. With a limit
 * of 0 the measured radius never has any effect. */
#if defined(VERSION_NTSC) && !defined(VERSION_USA)
#define MAX_TURN_RADIUS 5049
#else
#define MAX_TURN_RADIUS 0
#endif

/* Pedal latch: 1 on the frame the pedal goes down, 2 while it stays down. */
static inline void UpdatePedalLatch(s16 *latch, s16 *input) {
    if (*latch == 0) {
        if (*input > 0x84) {
            *latch = 1;
        }
    } else if (*latch == 1) {
        *latch = 2;
    } else if (*input < 0x7C) {
        *latch = 0;
    }
}

/* Steering grip: throttle unloads the front wheels, braking loads them. */
static inline void UpdateSteeringGrip(PlayerCarRuntime *car, GameCarDrive *drive) {
    s32 grip;

    grip = 380 - drive->acceleratorInput.value * 100 / 256;
    grip += drive->brakeInput * 100 / 256;
    if (drive->motionState == CAR_MOTION_TAKEOFF) {
        s32 curve = g_TrackPoints[car->trackPointIndex].arcRef & 3;

        if (drive->trackCurveMode != curve && drive->trackCurveMode != 0) {
            drive->trackCurveBias--;
        } else if (drive->trackCurveMode == curve || curve == 0) {
            if (drive->trackCurveMode != 0) {
                drive->trackCurveBias += 2;
            }
        }
        if (drive->trackCurveBias > 30) {
            drive->trackCurveBias = 30;
        } else if (drive->trackCurveBias < -30) {
            drive->trackCurveBias = -30;
        }
        grip += g_CarSpec->baseSteeringGrip - drive->trackCurveBias * 10;
        drive->steeringGrip = grip;
    } else {
        if (drive->trackCurveMode != (g_TrackPoints[car->trackPointIndex].arcRef & 3) &&
            drive->trackCurveMode != 0) {
            s32 camber = g_TrackPoints[car->trackPointIndex].crossSlope;

            if (camber < -50) {
                camber = -50;
            } else if (camber > 50) {
                camber = 50;
            }
            if ((g_TrackPoints[car->trackPointIndex].arcRef & 3) == 1) {
                grip += -(camber * 60) / 20;
            } else {
                grip += camber * 60 / 20;
            }
        }
        drive->steeringGrip = (drive->steeringGrip + grip * drive->steeringGripResponse / 1000) / 2;
    }
}

/* Hand over to the handler of the current motion state; no movement before the start. */
static inline void RunMotionState(PlayerCarRuntime *car, GameCarDrive *drive) {
    if (g_RacePhase >= 2) {
        s32 motionState = drive->motionState;

        switch (motionState) {
        case CAR_MOTION_DRIVING:
            UpdateCarDriving(car);
            break;
        case CAR_MOTION_TAKEOFF:
            UpdateCarLaunch(car);
            break;
        case CAR_MOTION_AIRBORNE:
            UpdateCarAirborne(car);
            break;
        case CAR_MOTION_STANDING_START:
            UpdateCarStandingStart(car);
            break;
        }
    } else {
        car->speed = 0;
    }
}

/* Radius of the corner the car is in, or the reference radius on a straight. */
static inline s32 GetTurnRadius(PlayerCarRuntime *car) {
    s32 radius;
    s32 arc;
    u16 arcRef = g_TrackPoints[car->trackPointIndex].arcRef;

    arc = arcRef & 3;
    if (arc > 0) {
        GameTrackArcCenter *centre = &g_TrackArcCenters[(s16)arcRef >> 4];
        s32 dx = car->x - centre->x;
        s32 dz = car->z - centre->z;
        s32 angle = Atan2(dx, dz);

        radius = (rcos(angle) * dx + rsin(angle) * dz) / 4096;
    } else {
        radius = g_CarSpec->referenceTurnRadius * 100;
    }
    if (radius > MAX_TURN_RADIUS) {
        radius = g_CarSpec->referenceTurnRadius * 100;
    }
    if (radius <= 0) {
        radius = g_CarSpec->referenceTurnRadius * 100;
    }
    return radius;
}

/* The gear changed: cut the drive and aim the revs at the new gear. */
static inline void BeginGearShift(PlayerCarRuntime *car, GameCarDrive *drive, GameCarSpec *spec) {
    s32 *gearRatio = spec->gearRatio;
    s32 targetSpeed;
    s16 load;

    g_ShiftTargetSpeed = car->speed * 10000 / (gearRatio[drive->gear] * 1168 / 160);
    load = car->acceleration;
    drive->engineLoad = load;
    if (drive->manual != 0 && drive->gearDisp < drive->gear && g_RoadGrade < 0) {
        /* Shifting up on a climb costs speed in the high gears. */
        if (drive->gear >= 4) {
            if (drive->gear == 4) {
                drive->engineLoad = load * (100 - -g_RoadGrade / 120) / 100;
                g_ShiftTargetSpeed = (100 - -g_RoadGrade / 120) * g_ShiftTargetSpeed / 100;
            } else if (drive->gear == 5) {
                drive->engineLoad = load * (100 - -g_RoadGrade / 48) / 100;
                g_ShiftTargetSpeed = (100 - -g_RoadGrade / 48) * g_ShiftTargetSpeed / 100;
            } else if (drive->gear >= 6) {
                drive->engineLoad = load * (100 - g_RoadGrade * -7 / 240) / 100;
                g_ShiftTargetSpeed = (100 - g_RoadGrade * -7 / 240) * g_ShiftTargetSpeed / 100;
            }
        }
    }
    targetSpeed = g_ShiftTargetSpeed;
    if (drive->gearDisp > drive->gear) {
        targetSpeed += 500;
    }
    g_ShiftTargetSpeed = targetSpeed;
    drive->shiftSpeedDelta = g_ShiftTargetSpeed - drive->engineRpm;
    drive->clutch = 10;
    drive->drivetrainCoupled = 0;
}

/* Slide the revs to the new gear's speed, then reconnect the drive. */
static inline void ContinueGearShift(GameCarDrive *drive) {
    drive->clutch--;
    if (drive->clutch <= 0) {
        drive->drivetrainCoupled = 1;
        drive->engineLoad = 0;
        drive->clutch = 0;
    } else if (drive->manual != 0) {
        drive->engineRpm = g_ShiftTargetSpeed - drive->shiftSpeedDelta * drive->clutch / 15;
    } else {
        drive->engineRpm = g_ShiftTargetSpeed - drive->shiftSpeedDelta * drive->clutch / 10;
    }
}

/* In the air the revs glide towards the speed of the selected gear. */
static inline void UpdateAirborneRpm(PlayerCarRuntime *car, GameCarDrive *drive) {
    drive->jumpTimer--;
    if (drive->jumpTimer < 0) {
        drive->jumpTimer = 0;
    }
    if (drive->gearDisp != drive->gear) {
        s32 *gearRatio = g_CarSpec->gearRatio;

        g_ShiftTargetRpm = car->speed * 160 / 1168 * 10000 / gearRatio[drive->gear];
        drive->shiftRpmDelta = g_ShiftTargetRpm - drive->engineRpm;
    }
    drive->engineRpm = drive->shiftRpmDelta * drive->jumpTimer / 20 + g_ShiftTargetRpm;
}

/* Acceleration from the drive torque; none reaches the wheels mid-shift. */
static inline void UpdateGroundedSpeed(PlayerCarRuntime *car, GameCarDrive *drive) {
    if (drive->clutch > 0) {
        car->acceleration = drive->engineLoad;
    } else if (drive->jumpTimer > 0) {
        car->acceleration = drive->engineLoad;
    } else {
        car->acceleration = drive->drivetrainTorque / 0x20000;
        if (drive->manual == 0) {
            car->acceleration = car->acceleration * g_CarSpec->automaticAccelerationScale / 1000;
        }
    }
    if (g_GripLossTimer > 0) {
        car->acceleration /= 2;
    }
    car->speed = car->speed * 94 / 100;
}

/* Per-frame engine, gearbox and speed update of the player's car. */
void UpdateCarDrivetrain(PlayerCarRuntime *car) {
    GameCarDrive *drive = &car->drive;
    GameCarSpec *spec = g_CarSpec;
    s32 *torqueCurve = g_GearTorqueCurve[car->drive.gear].values;
    s32 *gearLoads = spec->gearLoad;
    s32 gearLoad = gearLoads[car->drive.gear];
    s32 resistance;
    s32 torque;
    s32 rpmLoss;
    s32 lossScale;
    s32 rpmGain;
    s32 dragDivisor;
    s32 pitch;
    s32 value; /* angle, slope force, then corner drag */
    s32 i;
    s32 unused[8];

    if (g_RacePhase < 2) {
        /* Before the start the engine revs freely on its own curve. */
        car->drive.gearDisp = car->drive.gear;
        gearLoad = spec->gearLoad[1];
        torqueCurve = g_GearTorqueCurve[0].values;
    } else if (car->drive.motionState == CAR_MOTION_STANDING_START &&
               (car->drive.acceleratorInput.value < 0x40 || car->drive.brakeInput >= 0x80)) {
        torqueCurve = g_GearTorqueCurve[0].values;
    }

    UpdatePedalLatch(&drive->acceleratorLatch, &drive->acceleratorInput.value);
    UpdatePedalLatch(&drive->brakeLatch, &drive->brakeInput);
    UpdateSteeringGrip(car, drive);

    /* The gap between the engine's and the wheels' torque drags the revs. */
    torque = gearLoad * drive->engineRpm - drive->drivetrainTorque;
    resistance = 0;
    rpmLoss = 0;
    if (drive->motionState == CAR_MOTION_TAKEOFF) {
        rpmLoss = torque / 4096;
    } else if (torque >= -12499) {
        if (torque > 100000) {
            rpmLoss = torque / 256 * 70 / 200;
        }
    } else if (drive->motionState == CAR_MOTION_STANDING_START) {
        rpmLoss = torque / 768;
    } else {
        rpmLoss = torque / 2048;
    }

    if (drive->engineRpm >= spec->revLimit) {
        lossScale = 0;
        torque = (spec->revLimit - drive->engineRpm) * 4 / 5;
    } else {
        s32 rpmBand = drive->engineRpm / 1000;
        s32 first;
        s32 last;

        if (rpmBand == 0 || g_TorqueBandEnd[rpmBand - 1] == 0) {
            first = 0;
        } else {
            first = g_TorqueBandEnd[rpmBand - 1] - 1;
        }
        last = g_TorqueBandEnd[rpmBand];
        for (i = first; i < last; i++) {
            if (drive->engineRpm >= spec->torqueBand.values[i] &&
                drive->engineRpm <= spec->torqueBand.values[i + 1]) {
                s32 width = spec->torqueBand.values[i + 1] - spec->torqueBand.values[i];

                if (width <= 0) {
                    width = 1;
                }
                torque = ((drive->engineRpm - spec->torqueBand.values[i]) * torqueCurve[i + 1] +
                          (spec->torqueBand.values[i + 1] - drive->engineRpm) * torqueCurve[i]) /
                         (width * 10);
                break;
            }
        }
        if (torque < 0) {
            torque = 0;
        }

        if (rpmBand == 0) {
            first = 0;
        } else {
            first = 0;
            if (g_TorqueLossBandEnd[rpmBand - 1] != 0) {
                first = g_TorqueLossBandEnd[rpmBand - 1] - 1;
            }
        }
        last = g_TorqueLossBandEnd[rpmBand];
        lossScale = 0;
        for (i = first; i < last; i++) {
            if (drive->engineRpm >= spec->torqueLossRpm[i] &&
                drive->engineRpm <= spec->torqueLossRpm[i + 1]) {
                s32 width = spec->torqueLossRpm[i + 1] - spec->torqueLossRpm[i];

                if (width <= 0) {
                    width = 1;
                }
                lossScale = ((drive->engineRpm - spec->torqueLossRpm[i]) * spec->torqueLossValue[i + 1] +
                             (spec->torqueLossRpm[i + 1] - drive->engineRpm) * spec->torqueLossValue[i]) /
                            width;
                break;
            }
        }
        if (lossScale >= 100) {
            lossScale = 100;
        } else if (lossScale <= 0) {
            lossScale = 0;
        }
        if (drive->gear == 1 && drive->engineRpm < g_CarSpec->redline) {
            lossScale *= 2;
        }
    }

    if (drive->motionState == CAR_MOTION_TAKEOFF || drive->motionState == CAR_MOTION_STANDING_START) {
        drive->jumpTimer = 0;
        drive->clutch = 0;
    } else if (drive->motionState == CAR_MOTION_AIRBORNE && drive->jumpTimer >= 0) {
        rpmLoss = 0;
        UpdateAirborneRpm(car, drive);
    } else if (drive->gearDisp != drive->gear) {
        BeginGearShift(car, drive, spec);
        rpmLoss = 0;
    } else {
        ContinueGearShift(drive);
    }

    rpmGain = torque * drive->acceleratorInput.value * drive->drivetrainCoupled / 256;
    if (g_GripLossTimer > 0) {
        g_GripLossTimer--;
    } else {
        g_GripLossTimer = 0;
    }
    if (car->shiftState == 0) {
        resistance += drive->engineRpm / 256;
    }
    rpmLoss += drive->brakeInput * drive->engineRpm / 8192;
    if (torque > 0) {
        if (drive->acceleratorInput.value < 0x7F) {
            rpmLoss += torque / 2;
        }
    } else {
        rpmLoss -= torque / 2;
    }

    /* Sliding sideways and turning the wheel both slow the car down. */
    drive->steeringLoadAngle = GetAngleDistance(car->bodyYaw, car->headingAngle);
    if (drive->steeringLoadAngle > 0x400) {
        drive->steeringLoadAngle = 0x800 - drive->steeringLoadAngle;
    }
    resistance += drive->steeringLoadAngle / 256;
    if (drive->motionState != CAR_MOTION_TAKEOFF && g_PadType == 0x41) {
        s32 assist = g_CarSpec->negconSteeringAssistScale * drive->steeringGripResponse / 1000;

        if (assist <= 0) {
            assist = 1;
        }
        if (drive->steerPos >= 0) {
            resistance += NEGCON_STEER_DRAG(drive->steerPos) / assist;
        } else {
            resistance -= NEGCON_STEER_DRAG(drive->steerPos) / assist;
        }
    }

    /* Road grade under the car, along its heading. */
    value = GetAngleDistance(car->headingAngle, 0xC00 - g_TrackPoints[car->trackPointIndex].angle);
    pitch = (g_TrackPoints[car->trackPointIndex].surfacePitch * (0x400 - car->segmentFraction) +
             g_TrackPoints[(car->trackPointIndex + 1) % g_TrackPointCount].surfacePitch *
                 car->segmentFraction) /
            1024;
    pitch = pitch * rcos(value) / 4096;
    if (pitch < -238) {
        pitch = -238;
    } else if (pitch > 238) {
        pitch = 238;
    }
    value = -rsin(pitch) * 1800 / 0xA000;
    g_RoadGrade = pitch;
    if (pitch < 0) {
        resistance += value;
    } else {
        resistance += value / 10;
    }

    if (g_RacePhase == 2 && drive->motionState == CAR_MOTION_STANDING_START) {
        resistance += (g_StandingStartSpin & 0x1F) * 5;
    }
    if (g_DriveBoostTimer > 0) {
        resistance += g_DriveBoostTimer * 20 + 200;
        g_DriveBoostTimer--;
    }
    if (drive->motionState == CAR_MOTION_TAKEOFF) {
        rpmGain = rpmGain * 4 / 5;
    }

    /* Air drag grows with the square of the speed. */
    {
        s32 roadSpeed = car->speed * 160 / 1168;

        dragDivisor = g_CarSpec->speedDragDivisor * 1000 / g_DragScale;
        if (dragDivisor <= 0) {
            dragDivisor = 1;
        }
        resistance += roadSpeed * roadSpeed / dragDivisor;
    }
    g_DragScale = 1000;
    if (car->shiftState == 0) {
        resistance = resistance * (100 - lossScale) / 100;
    } else {
        rpmGain *= 2;
        resistance = 0;
    }

    if (drive->jumpTimer <= 0 && drive->clutch <= 0) {
        drive->engineRpm += rpmGain - rpmLoss - resistance;
    }
    if (drive->engineRpm < 0) {
        drive->engineRpm = 0;
    } else if (drive->engineRpm > 15000) {
        drive->engineRpm = 15000;
    }
    drive->drivetrainTorque = gearLoad * drive->engineRpm;

    if (drive->motionState == CAR_MOTION_TAKEOFF) {
        s32 speedScale;
        s32 radius = GetTurnRadius(car);

        value = g_CarSpec->referenceTurnRadius * 100 / radius;
        if (value <= 0) {
            value = 1;
        }
        speedScale = 9980 - value;
        car->speed = (speedScale - resistance * 2 - drive->brakeInput * 20 / 256) * car->speed / 10000;
        car->acceleration = drive->drivetrainTorque / 0x200000;
    } else if (car->shiftState != 0) {
        car->acceleration = 0;
        car->speed = car->speed * 999 / 1000;
    } else {
        UpdateGroundedSpeed(car, drive);
    }

    if (car->speed < 8) {
        car->headingAngle = car->bodyYaw;
    }
    RunMotionState(car, drive);
    if (car->speed < 8) {
        car->headingAngle = car->bodyYaw;
    }
}
