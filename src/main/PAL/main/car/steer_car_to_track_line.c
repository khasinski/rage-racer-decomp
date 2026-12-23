#include "common.h"
#include "game/vector.h"
#include "game/car.h"
#include "game/track.h"
#include "game/render.h"
#include "game/audio.h"
#include "game/random.h"

/*
 * AI route steering: projects a target point ahead of (or behind, per the
 * launchDirection) the car on the track centre-line, offset
 * laterally, and steers the car's heading toward it. The heading correction is
 * divided by the spec block's steerResponse.
 */
void SteerCarToTrackLine(PlayerCarRuntime *car) {
    s32 lateral = car->trackLateralOffset;
    s16 response = g_CarSpec->steerResponse;
    s32 pointIndex = car->trackPointIndex;
    s32 index;
    s32 coords[3];
    s32 angle;
    s32 targetAngle;

    if (car->drive.launchDirection != 0) {
        index = pointIndex + 2;
    } else {
        index = pointIndex - 2;
    }
    index = WrapTrackPointIndex(index);

    InterpolateTrackPoint(index, coords, car->segmentFraction);
    angle = 0x1000 - SmoothTrackAngle(index, car->segmentFraction);
    coords[0] += rsin(angle) * lateral / 4096;
    coords[2] += rcos(angle) * lateral / 4096;

    targetAngle = 0x400 - Atan2(coords[0] - car->x, coords[2] - car->z);
    if (car->shiftState == 0) {
        s32 divisor = response;

        if (divisor <= 0) {
            divisor = 1;
        }
        car->headingAngle += GetAngleDelta(car->headingAngle, targetAngle) * 20 / divisor;
    }
}

/*
 * Car motion-state handler for motionState == CAR_MOTION_TAKEOFF: the one-frame takeoff of a jump.
 * Turns the launch spin UpdateCarDriving seeded into clamped yaw, recomputes revs /
 * tacho / world velocity, then sets route+0x38 = 0x14 and route+0x98 = 2 to hand
 * the car to the airborne handler UpdateCarAirborne.
 */
void UpdateCarLaunch(PlayerCarRuntime *car) {
    GameCarDrive *drive;
    s32 spin;
    s32 slip;
    s32 sinYaw;
    s32 cosYaw;
    s32 coords[3];

    spin = abs(car->drive.spinRate);
    slip = GetAngleDistance(car->bodyYaw, car->headingAngle);
    drive = &car->drive;
    if (slip >= 0x600) {
        car->speed = car->speed * 990 / 1000;
    }

    if (car->shiftState == 0) {
        s32 volume = slip <= 0x200 ? slip / 8 + 0x40 : 0x7F;
        s32 pitch = slip <= 0x200 ? slip * 3 + 0x1800 : 0x1E00;

        SetIndexedEffectVoice(0, pitch, volume);
    } else {
        SetIndexedEffectVoice(-1, 0, 0);
    }

    if (slip < 0x80 && spin < 0x800) {
        drive->launchEnergy -= (0x800 - spin) * 4000 / 256;
    }
    if (car->speed < 400) {
        drive->launchEnergy -= (400 - car->speed) * 100;
    }

    if (drive->launchEnergy > 0) {
        s32 force;

        drive->bodyLiftOffset += 10;
        if (drive->bodyLiftOffset >= 100) {
            drive->bodyLiftOffset = 100;
        }

        slip = GetAngleDelta(car->bodyYaw, drive->targetHeading) * 98 / 100;
        force = slip * (drive->steeringLoadAngle + 0x800);
        slip = force / 2048;
        drive->spinRate += slip * 16;

        if (drive->steerPos > -128 && drive->steerPos < 128) {
            if (GetAngleDistance(car->bodyYaw, car->headingAngle) < 0x200) {
                drive->spinRate = drive->spinRate * 31 / 32;
                drive->spinRate += GetAngleDelta(car->bodyYaw, car->headingAngle);
            } else if (spin < 0x800) {
                drive->spinRate += slip / 2;
            }
        }
        if (drive->spinRate > 0x3600) {
            drive->spinRate = 0x3600;
        }
        if (drive->spinRate < -0x3600) {
            drive->spinRate = -0x3600;
        }

        car->bodyYaw += drive->spinRate / 256;
        drive->launchEnergy -= 64;
        slip = GetAngleDistance(car->bodyYaw, car->headingAngle);
        drive->launchEnergy -= slip * slip / 65536;
        drive->launchEnergy -= (0x3600 - spin) / 64;
        if (car->speed < drive->speedScale / 2) {
            drive->launchEnergy -= (drive->speedScale / 2 - car->speed) / 8;
        }
        drive->launchEnergy -= drive->brakeInput * 4;
        drive->launchEnergy -= (0x100 - drive->acceleratorInput.value) * 4;
        car->speed -= drive->brakeInput * 10 / 256;
        car->speed -= (0x100 - drive->acceleratorInput.value) * 10 / 256;
    } else {
        drive->spinRate = drive->spinRate * 15 / 16;
        if (spin < 0x1000) {
            s32 offset;
            s32 torque;

            torque = (100 - (drive->gear - 1) * 4) * 10000;
            drive->drivetrainTorque = torque * car->speed / 100;
            drive->yawOffset = GetAngleDelta(car->headingAngle, car->bodyYaw);
            drive->launchHeading = car->headingAngle;
            car->headingAngle = car->bodyYaw;

            offset = abs(drive->yawOffset);
            if (offset <= 0x400) {
                offset = offset * offset;
            } else {
                offset = 0x800 - offset;
                offset = offset * offset;
            }
            drive->launchSpeed = offset * car->speed / 0x100000;
            drive->spinRate = 0;

            {
                s32 *gearRatio = g_CarSpec->gearRatio;
                s32 *gearLoad = g_CarSpec->gearLoad;
                s32 rpm = car->speed * 160 / 1168 * 10000 / gearRatio[drive->gear];
                s16 oldRpm = drive->engineRpm;

                drive->jumpTimer = 20;
                drive->motionState = CAR_MOTION_AIRBORNE;
                g_ShiftTargetRpm = rpm;
                drive->shiftRpmDelta = g_ShiftTargetRpm - oldRpm;
                drive->engineLoad = rpm * gearLoad[drive->gear] / 0x20000;
            }
            if (drive->manual == 0) {
                drive->engineLoad = drive->engineLoad * 985 / 1000;
            }
            if (drive->shiftRpmDelta > -100 && drive->shiftRpmDelta < 100) {
                g_ShiftSoundLevel = 1;
            } else {
                g_ShiftSoundLevel = 0;
            }
        }
    }

    drive->targetHeading = car->bodyYaw;
    SteerCarToTrackLine(car);

    slip = GetAngleDistance(car->bodyYaw, car->headingAngle);
    if (slip > 0x400) {
        s32 loss = (0x3600 - spin) * 4;

        loss = loss * car->acceleration;
        loss = loss * (slip - 0x400);
        car->acceleration = car->acceleration / 2 + loss / (0x3600 * 0x400);
    } else {
        car->acceleration = (0x200 - slip) * car->acceleration / 512;
    }

    {
        s32 heading = car->headingAngle;

        AdvanceCarPosition(car);
        car->headingAngle = heading;
    }

    sinYaw = rsin(car->bodyYaw);
    cosYaw = rcos(car->bodyYaw);
    drive->accelPos = rsin(car->headingAngle) * car->speed / 256;
    drive->brakePos = rcos(car->headingAngle) * car->speed / 256;
}

/*
 * Car motion handler for motionState == CAR_MOTION_AIRBORNE (airborne / jump): decays velocity and
 * spin, advances the car (AdvanceCarPosition), and lands it when it returns to the
 * ground. The drive sub-block is the GameCarDrive view beginning at +0xBC.
 */
void UpdateCarAirborne(PlayerCarRuntime *car) {
    GameCarDrive *drive = &car->drive;
    s32 sinYaw;
    s32 cosYaw;
    s32 local[3];
    s32 turn;
    s32 yaw;

    if (g_ShiftSoundLevel == 0) {
        SetIndexedEffectVoice(0, car->drive.yawOffset <= 0x200 ? car->drive.yawOffset * 3 + 0x1800 : 0x1E00,
                              drive->jumpTimer * 2 + 80);
    } else {
        SetIndexedEffectVoice(0, 0x1800, g_ShiftSoundLevel + 25);
    }

    turn = GetAngleDelta(car->bodyYaw, drive->targetHeading);
    yaw = car->bodyYaw;
    car->bodyYaw = turn / 5 + yaw;
    AdvanceCarPosition(car, yaw);

    sinYaw = rsin(car->bodyYaw);
    cosYaw = rcos(car->bodyYaw);

    drive->accelPos = rsin(car->headingAngle + drive->yawOffset) * car->speed / 256;
    drive->brakePos = rcos(car->headingAngle + drive->yawOffset) * car->speed / 256;

    local[0] = (cosYaw * drive->accelPos - sinYaw * drive->brakePos) / 4096;
    local[2] = (sinYaw * drive->accelPos + cosYaw * drive->brakePos) / 4096;

    drive->accelPos = rsin(drive->launchHeading) * drive->launchSpeed / 256 + sinYaw * local[2] / 4096;
    drive->brakePos = rcos(drive->launchHeading) * drive->launchSpeed / 256 + cosYaw * local[2] / 4096;

    if (drive->acceleratorLatch != 1 && drive->brakeLatch != 1 && drive->acceleratorInput.value < 128) {
        drive->groundedFrames++;
    } else {
        drive->groundedFrames = 0;
    }

    drive->spinRate = drive->spinRate * 31 / 32;
    drive->launchSpeed = drive->launchSpeed * 31 / 32;
    drive->yawOffset = drive->yawOffset * 31 / 32;
    drive->bodyLiftOffset = drive->bodyLiftOffset * 2 / 3;
    if (drive->yawOffset > 0x600) {
        car->speed = car->speed * 4 / 5;
    }

    if (drive->jumpTimer <= 0) {
        SetIndexedEffectVoice(-1, 0, 0);
        car->bodyYaw -= drive->spinRate;
        g_ShiftSoundLevel = 0;
        drive->shiftRpmDelta = 0;
        drive->yawOffset = 0;
        drive->launchSpeed = 0;
        drive->motionState = CAR_MOTION_DRIVING;
        drive->bodyLiftOffset = 0;
    }
}

void UpdateCarStandingStart(PlayerCarRuntime *car) {
    GameCarDrive *drive = &car->drive;
    s32 sinYaw;
    s32 cosYaw;
    s32 turn;
    s32 yaw;
    s32 local[3];

    turn = GetAngleDelta(car->bodyYaw, drive->targetHeading);
    yaw = car->bodyYaw;
    car->bodyYaw = turn / 5 + yaw;
    AdvanceCarPosition(car, yaw);

    sinYaw = rsin(car->bodyYaw);
    cosYaw = rcos(car->bodyYaw);

    drive->accelPos = rsin(car->headingAngle) * car->speed / 256;
    drive->brakePos = rcos(car->headingAngle) * car->speed / 256;

    local[0] = (cosYaw * drive->accelPos - sinYaw * drive->brakePos) / 4096;
    local[2] = (sinYaw * drive->accelPos + cosYaw * drive->brakePos) / 4096;
    drive->accelPos = sinYaw * local[2] / 16384;
    drive->brakePos = cosYaw * local[2] / 16384;

    SetIndexedEffectVoice(0, 0x1A80,
                          (0x60 - (g_StandingStartSpin & 0x1F) * 2) * drive->acceleratorInput.value / 256);
    car->speed = car->speed / 10;

    if (g_StandingStartSpin > 10) {
        s32 throttle = drive->acceleratorInput.value;
        s32 rpm = drive->engineRpm;
        s32 decay = throttle + 32;

        g_StandingStartSpin -= drive->brakeInput * 2;
        if (rpm < 2000) {
            decay = throttle + 1032;
        }
        if (throttle < 127 && rpm > 2000) {
            decay += 127;
        }
        drive->standingStartBounceY = (Random15() & 3) * decay / 256;
        drive->standingStartBounceX = (Random15() & 7) * decay / 256;
        g_StandingStartSpin -= decay;
        if (g_StandingStartSpin <= 0) {
            drive->standingStartBounceY = 0;
            drive->standingStartBounceX = 0;
            drive->motionState = CAR_MOTION_DRIVING;
            SetIndexedEffectVoice(-1, 0, 0);
        }
    } else {
        SetIndexedEffectVoice(-1, 0, 0);
        drive->motionState = CAR_MOTION_DRIVING;
        drive->standingStartBounceY = 0;
        drive->standingStartBounceX = 0;
    }
}

/*
 * Finds the track segment whose (rotated, half-width) quad currently contains
 * the car. Starting at `startIndex` it spirals outward over neighbouring segments
 * (step alternately added/subtracted), and for each builds the segment quad from
 * the two endpoints' angle plus their left/right half-widths and
 * runs four half-plane cross-product tests (NormalClip). Returns the
 * containing segment index, or -1 (snapping the car onto the track) if none.
 * corners[0] is the car-relative point; corners[1..4] are the quad corners.
 */
s32 FindTrackSegment(GameCarRuntime *car, s32 startIndex) {
    DVecValue corners[5];
    s32 step = 0;
    s32 x = car->x;
    s32 z = car->z;
    s32 i = startIndex;

    while (1) {
        GameTrackPoint *point = &g_TrackPoints[i];
        GameTrackPoint *next = &g_TrackPoints[(i + 1) % g_TrackPointCount];
        s32 px = point->x;
        s32 pz = point->z;
        s32 dx = next->x - px;
        s32 dz = next->z - pz;
        s16 cosNear;
        s16 sinNear;
        s16 cosFar;
        s16 sinFar;
        s16 nearLeft;
        s16 nearRight;
        s16 farLeft;
        s16 farRight;

        corners[0].components.vx = x - px;
        corners[0].components.vy = z - pz;

        cosNear = rcos(0xC00 - point->angle);
        sinNear = rsin(0xC00 - point->angle);
        cosFar = rcos(0xC00 - next->angle);
        sinFar = rsin(0xC00 - next->angle);
        nearLeft = point->leftHalfWidth * 2;
        nearRight = point->rightHalfWidth * 2;
        farRight = next->rightHalfWidth * 2;
        farLeft = next->leftHalfWidth * 2;

        corners[1].components.vx = nearLeft * cosNear / 4096;
        corners[1].components.vy = -nearLeft * sinNear / 4096;
        corners[2].components.vx = -nearRight * cosNear / 4096;
        corners[2].components.vy = nearRight * sinNear / 4096;
        corners[3].components.vx = dx + farLeft * cosFar / 4096;
        corners[3].components.vy = dz - farLeft * sinFar / 4096;
        corners[4].components.vx = dx - farRight * cosFar / 4096;
        corners[4].components.vy = dz + farRight * sinFar / 4096;

        if (NormalClip(corners[1].packed, corners[2].packed, corners[0].packed) >= 0 &&
            NormalClip(corners[2].packed, corners[4].packed, corners[0].packed) >= 0 &&
            NormalClip(corners[4].packed, corners[3].packed, corners[0].packed) > 0 &&
            NormalClip(corners[3].packed, corners[1].packed, corners[0].packed) >= 0) {
            break;
        }

        step++;
        if (step % 2) {
            i += step;
        } else {
            i -= step;
        }
        i = i >= 0 ? i % g_TrackPointCount : (i + g_TrackPointCount) % g_TrackPointCount;
        if (i == startIndex) {
            car->x = g_TrackPoints[i].x;
            car->z = g_TrackPoints[i].z;
            i = -1;
            break;
        }
    }

    return i;
}
