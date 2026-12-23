#include "common.h"
#include "game/state.h"
#include <stdio.h>
#include "game/vector.h"
#include "game/track.h"
#include "game/car.h"
#include "game/car_internal.h"
#include "game/input_internal.h"
#include "game/race.h"
#include "game/menu.h"
#include "game/render.h"
#include "psyq/gte.h"
#include "game/audio.h"

void InitPlayerCar(PlayerCarRuntime *car) {
    CarTrackLimits trackState;
    int scaledGearRatio;
    Matrix rotationMatrix;
    Matrix axisMatrix;
    SVec rotationOffset;
    GameCarDrive *drive;
    TrackEventData *eventData;
    s32 i;
    s32 headingBase;
    s32 divisor;
    s16 *revLimitPtr;
    s32 peakRpm;
    s32 value;
    s32 j;

    eventData = g_TrackEventData;
    printf(g_MsgInitCar);
    value = g_GrandPrixSeries;
    g_RacePhase = 2;
    g_RaceSeries = value & 1;
    BuildTachoNeedleQuad();
    ClearCarMotionState(car);
    g_AutoShiftCooldown = 0;
    g_TrackZoneDark = 0;
    g_ShiftSoundLevel = 0;
    g_RoadGrade = 0;
    car->modelIndex = 0x17;
    car->drive.brakePos = 0;
    car->drive.reserved0C = 0;
    car->drive.accelPos = 0;
    car->drive.reserved20 = 0;
    car->drive.steerPos = 0;
    car->drive.reserved18 = 0;
    car->motionZ = 0;
    car->motionY = 0;
    car->motionX = 0;
    car->wheelRotation = 0;
    car->steeringAngle = 0;
    car->reserved40 = 0;
    car->speed = 0;
    car->acceleration = 0;
    car->lap = 0;
    car->drive.bodyLiftOffset = 0;
    car->progressA = 0;
    car->progressB = 0;
    car->trackProgress = 0;
    printf(g_MsgHTbl);
    car->trackPointIndex = eventData->rivalStarts[ReadStableRaceSeries()][0].trackPointIndex;
    car->x = eventData->rivalStarts[ReadStableRaceSeries()][0].x;
    car->z = eventData->rivalStarts[ReadStableRaceSeries()][0].z;
    car->y = 0;
    car->trackPointIndex = FindTrackSegment(car, car->trackPointIndex);
    car->bodyPitch = 0;
    headingBase = 0xC00 - (ReadStableRaceSeries() << 11);
    car->bodyYaw = (headingBase - g_TrackPoints[car->trackPointIndex].angle) & 0xFFF;
    car->bodyRoll = 0;
    car->bodyRollVelocity = 0;
    car->previousTrackPointIndex = car->trackPointIndex;
    car->headingAngle = car->bodyYaw;
    car->drive.targetHeading = car->headingAngle;
    SeedCarLapProgress(GetPlayerCarRuntime(car), 0);
    trackState.rightInset = 0;
    trackState.leftInset = 0;
    UpdateCarTrackState(car, car->trackPointIndex, &trackState);
    car->previousTrackProgress = car->trackProgress;
    CopyPlayerBodyRotationToModel(car);
    car->modelY = car->y;
    BuildRotMatrixY(&rotationMatrix, car->bodyYaw);
    BuildRotMatrixX(&axisMatrix, car->bodyPitch);
    MulMatrix2(&axisMatrix, &rotationMatrix);
    BuildRotMatrixZ(&axisMatrix, car->bodyRoll);
    MulMatrix2(&axisMatrix, &rotationMatrix);
    rotationOffset.vx = 0;
    rotationOffset.vy = 0;
    axisMatrix.m[0][0] = rotationMatrix.m[0][0];
    axisMatrix.m[0][1] = rotationMatrix.m[1][0];
    axisMatrix.m[0][2] = rotationMatrix.m[2][0];
    axisMatrix.m[1][0] = rotationMatrix.m[0][1];
    axisMatrix.m[1][1] = rotationMatrix.m[1][1];
    axisMatrix.m[1][2] = rotationMatrix.m[2][1];
    axisMatrix.m[2][0] = rotationMatrix.m[0][2];
    axisMatrix.m[2][1] = rotationMatrix.m[1][2];
    axisMatrix.m[2][2] = rotationMatrix.m[2][2];
    rotationOffset.vz = -car->drive.bodyLiftOffset - 0x32;
    ApplyMatrix(&axisMatrix, &rotationOffset, &car->motionX);
    car->drive.hudLapHighlightRow = -1;
    car->drive.motionState = CAR_MOTION_STANDING_START;
    car->drive.engineLoad = 0;
    car->drive.drivetrainCoupled = 1;
    car->drive.shiftSpeedDelta = 0;
    car->drive.steeringGrip = 0;
    car->drive.trackCurveBias = 0;
    car->drive.trackCurveMode = 0;
    car->drive.jumpTimer = 0;
    car->drive.clutch = 0;
    car->drive.groundedFrames = 0;
    car->drive.launchEnergy = 0;
    car->drive.standingStartBounceY = 0;
    car->drive.standingStartBounceX = 0;
    car->drive.gear = 1;
    car->drive.engineRpm = 0;
    car->drive.reserved80 = 0;
    car->drive.drivetrainTorque = 0;
    car->drive.reserved7C = 0;
    car->drive.bodyLiftOffset = 0;
    car->drive.racePosition = 1;
    car->x = car->x + car->motionX;
    car->z = car->z + car->motionZ;
    car->facingBackwards = IsCarFacingBackwards(car);
    car->drive.jumpTimer = 0;
    car->drive.clutch = 0;
    car->drive.gearDisp = 1;
    car->drive.shiftRpmDelta = 0;
    g_ShiftTargetRpm = 0;
    drive = &car->drive;
    printf(g_MsgInit0);
    if (g_CarSpec->topGear < 6) {
        if (g_CarSpec->topGear <= 0) {
            g_CarSpec->topGear = 6;
        }
    } else {
        g_CarSpec->topGear = 6;
    }
    drive->speedScale = (g_CarSpec->tachometer.speedScale * 0x490) / 160;
    printf(g_MsgInit1);
    j = 0;
    for (i = 0; i < 16; i++) {
        g_GearTorqueCurve[0].values[i] = g_CarSpec->torqueCurve[i] / 20;
        if (j < g_GearTorqueCurve[0].values[i]) {
            g_PeakOutputRpm = i;
            j = g_GearTorqueCurve[0].values[i];
        }
    }

    g_PeakOutputValue = j;
    peakRpm = g_CarSpec->torqueBand.halves[g_PeakOutputRpm * 2];
    g_RedlineToPeakRpmHalf = (((s16)peakRpm) - g_CarSpec->redline) / 2;
    revLimitPtr = &g_CarSpec->revLimit;
    g_PeakToRevLimitRpmHalf = ((*revLimitPtr) - ((s16)peakRpm)) / 2;
    g_PeakOutputRpm = peakRpm;
    printf(g_MsgInit1b);
    printf(g_FmtDecimalLine, g_CarSpec->topGear);
    for (j = 0; j < 6; j++) {
        scaledGearRatio = (g_CarSpec->gearRatio[j + 1] * 0x490) / 160;
        g_CarSpec->gearLoad[j + 1] = (((scaledGearRatio * 6) / 100) << 17) / 10000;
        value = (g_CarSpec->torqueScale[j] * g_CarSpec->gearRatio[j + 1]) / 100;
        divisor = value;
        divisor = (divisor > 0) ? divisor : g_CarSpec->gearRatio[j + 1];
        for (i = 0; i < 16; i++) {
            g_GearTorqueCurve[j + 1].values[i] = g_CarSpec->torqueCurve[i] / divisor;
        }
    }

    if (g_CarSpec->baseSteeringGrip < 2) {
        g_CarSpec->baseSteeringGrip = 1;
    }
    printf(g_MsgInit2);
    /* For every 1000 rpm, the first curve sample at or above it. */
    for (j = 0; j < 10; j++) {
        for (i = 0; i < 16; i++) {
            if (g_CarSpec->torqueBand.values[i] / ((j + 1) * 1000) > 0) {
                g_TorqueBandEnd[j] = i;
                break;
            }
        }
        for (i = 0; i < 10; i++) {
            if (g_CarSpec->torqueLossRpm[i] / ((j + 1) * 1000) > 0) {
                g_TorqueLossBandEnd[j] = i;
                break;
            }
        }
    }
    printf(g_MsgInit4);
    drive->launchEnergyThreshold = g_LaunchEnergyThresholds[drive->launchThresholdIndex % 5] * 0xE;
    drive->steeringGripResponse = g_CarSpec->steeringGripResponse;
    printf(g_MsgInit5);
    car->shiftState = 0;
    drive->brakeLatch = 0;
    drive->acceleratorLatch = 0;
    g_EngineRpmJitter = 0;
    g_EngineRpm = 0;
    g_EngineRpmSnapshot = 0;
    g_StandingStartSpin = 0;
    g_DriveBoostTimer = 0;
    if (drive->manual != 0) {
        g_HudGlyphClut = 0x7800;
    } else {
        g_HudGlyphClut = 0x78CF;
    }
    g_DragScale = 0x3E8;
    g_SteerHoldFrames = 0;
    g_GripLossTimer = 0;
    g_WrongWayTimer = 0;
    g_PlayerAutoSteer = 0;
    printf(g_MsgInit6);
    printf(g_FmtLongLine, car->progressA);
    printf(g_MsgInitOk);
}

/*
 * Wrong-way / spin check: compares the car's headingAngle against the current
 * track point's forward direction (0xC00 - track angle) and returns whether the
 * delta falls inside the 0x401..0x7FF window (i.e. facing roughly backwards).
 */
s32 IsCarFacingBackwards(PlayerCarRuntime *car) {
    s32 trackHeading = 0xC00 - g_TrackPoints[car->trackPointIndex].angle;
    s32 difference = (car->headingAngle - trackHeading) & 0xFFF;

    return difference > 0x400 && difference < 0xC00;
}

/* How far one frame of held steering turns the wheels. */
#if defined(VERSION_NTSC)
#define STEERING_STEP 1280
#else
#define STEERING_STEP 1536
#endif

/*
 * Steering and body roll of the player's car. Digital pads (0x41) and the
 * neGcon (0x23) steer it; before the start the wheels stay straight, and once
 * the race is over the car steers itself along the middle of the track.
 */
void UpdateCarBodyRoll(PlayerCarRuntime *car) {
    GameCarDrive *drive = &car->drive;
    s16 phase = g_RacePhase;
    s32 left, right;
    s32 steer, turn, homing;

    if (phase < 2) {
        drive->steerPos = 0;
        car->steeringAngle = 0;
    } else if (phase < 4 && g_PlayerAutoSteer == 0) {
        if (g_PadType == 0x41) {
            if (g_MirrorMode != 0) {
                right = ReadStablePadHeld() & (s16)g_PadButtonMapping[0];
                left = ReadStablePadHeld() & (s16)g_PadButtonMapping[1];
            } else {
                left = ReadStablePadHeld() & (s16)g_PadButtonMapping[0];
                right = ReadStablePadHeld() & (s16)g_PadButtonMapping[1];
            }

            if (left != 0) {
                drive->trackCurveMode = car->facingBackwards != 0 ? 1 : 2;
                if (drive->steerPos > 0) {
                    drive->steerPos = 0;
                } else if (drive->steerPos > -4096) {
                    drive->steerPos -= STEERING_STEP;
                }
                car->bodyRollVelocity -= 6;
            } else if (right != 0) {
                drive->trackCurveMode = car->facingBackwards != 0 ? 2 : 1;
                if (drive->steerPos < 0) {
                    drive->steerPos = 0;
                } else if (drive->steerPos < 4096) {
                    drive->steerPos += STEERING_STEP;
                }
                car->bodyRollVelocity += 6;
            } else {
                drive->trackCurveMode = 0;
                drive->steerPos /= 3;
            }
            car->steeringAngle = -drive->steerPos;
            if (car->bodyRollVelocity != 0) {
                car->bodyRollVelocity = car->bodyRollVelocity * 7 / 8;
            }
        } else if (g_PadType == 0x23) {
            s32 twist = g_NegconSteer * 13 * 512 / g_NegconSteerRange[g_NegconMaxTwist];

            if (g_MirrorMode != 0) {
                twist = -twist;
            }
            if (twist < 0) {
                drive->trackCurveMode = car->facingBackwards != 0 ? 1 : 2;
                steer = drive->steerPos;
                if (steer > 0) {
                    drive->steerPos = 0;
                    car->steeringAngle = 0;
                } else if (steer > twist - 256) {
                    if (steer > 4096) {
                        steer = 4096;
                    }
                    drive->steerPos -= rcos(steer / 8) / 4;
                    car->steeringAngle += STEERING_STEP;
                } else {
                    drive->steerPos = steer / 3;
                }
                car->bodyRollVelocity -= 6;
            } else if (twist > 0) {
                drive->trackCurveMode = car->facingBackwards != 0 ? 2 : 1;
                steer = drive->steerPos;
                if (steer < 0) {
                    drive->steerPos = 0;
                    car->steeringAngle = 0;
                } else if (steer < twist + 256) {
                    drive->steerPos += rcos((steer < -4096 ? -4096 : steer) / 8) / 4;
                    car->steeringAngle -= STEERING_STEP;
                } else {
                    drive->steerPos = steer / 3;
                }
                car->bodyRollVelocity += 6;
            } else {
                drive->trackCurveMode = 0;
                car->steeringAngle /= 2;
                drive->steerPos /= 6;
            }
            if (car->bodyRollVelocity != 0) {
                car->bodyRollVelocity = car->bodyRollVelocity * 7 / 8;
            }
        } else {
            car->bodyRollVelocity = 0;
            drive->steerPos = 0;
        }
    } else {
        s32 heading = (car->facingBackwards << 11) + 3072;

        turn = GetAngleDelta(car->bodyYaw, heading - car->trackHeading.value) * 32;
        homing = 4096 - rcos(car->trackLateralOffset * 2);
        if (car->speed < 800) {
            homing *= 6;
        } else {
            homing *= 4;
        }
        if (car->speed > 80) {
            if (car->facingBackwards != 0) {
                if (car->trackLateralOffset < 0) {
                    homing = -homing;
                }
            } else {
                if (car->trackLateralOffset > 0) {
                    homing = -homing;
                }
            }
            homing += turn;
        } else {
            drive->steerPos = 0;
            homing = 0;
        }
        if (homing < -4096) {
            homing = -4096;
        }
        if (homing > 4096) {
            homing = 4096;
        }
        drive->steerPos = homing;
        car->steeringAngle = homing;
        car->bodyRollVelocity = homing / 128;
    }

    if (car->speed < 800) {
        car->bodyRollVelocity = car->bodyRollVelocity * car->speed / 800;
    }
}

/*
 * Point-in-quad test: returns 1 if point `pt` is inside the quad with corners
 * p0,p1,p3,p2 (four chained half-plane sign checks via NormalClip), else 0.
 */
s32 IsPointInQuad(s32 p0, s32 p1, s32 p2, s32 p3, s32 pt) {
    s32 result;
    s32 ret = 0;

    if (NormalClip(p0, p1, pt) >= 0) {
        if (NormalClip(p1, p3, pt) >= 0) {
            if (NormalClip(p3, p2, pt) >= 0) {
                result = NormalClip(p2, p0, pt) >= 0;
                ret = result;
            }
        }
    }

    return ret;
}

/*
 * Player against the rivals: the player's hull is split into four quads (1-2
 * front, 3-4 rear) and the corners, edge midpoints and quarter points of each
 * nearby rival are tested against them. Returns the quad that was hit, or 0.
 */
s32 CollidePlayerWithCars(PlayerCarRuntime *car) {
    SVec rotation;
    s32 opponentY;
    Vec4 transformed;
    Matrix rotationMatrix;
    CarCollisionPoint velocityDelta;
    CarCollisionPoint playerOutline[6];
    CarCollisionPoint playerGrid[4][4];
    CarCollisionPoint opponentSamples[5];
    CarCollisionPoint opponentEdgePoints[4];
    CarCollisionPoint opponentCorners[4];
    GameCarRuntime *opponent;
    s32 index;
    s32 sampleIndex;
    s32 quadIndex;
    s32 cornerIndex;
    s32 collisionRegion;
    s32 progressDelta;
    s32 playerProgress;
    s32 playerTrackOffset;
    s32 playerY;
    s32 trackDelta;
    if (g_GrandPrixMode == 0) {
        return 0;
    }
    opponent = g_Cars;
    collisionRegion = 0;
    rotation.vx = car->bodyPitch;
    rotation.vz = car->bodyRoll;
    rotation.vy = car->bodyYaw;
    RotMatrix(&rotation, &rotationMatrix);
    for (index = 0; index < 6; index++) {
        rotation.vx = g_PlayerHullPoints[index].x;
        rotation.vz = g_PlayerHullPoints[index].z;
        rotation.vy = 0;
        ApplyMatrix(&rotationMatrix, &rotation, &transformed);
        playerOutline[index].x = transformed.x >> 1;
        playerOutline[index].z = transformed.z >> 1;
        if (index < 4) {
            playerGrid[index][index] = playerOutline[index];
        }
    }

    playerGrid[0][1].x = playerGrid[1][0].x = (playerOutline[0].x + playerOutline[1].x) / 2;
    playerGrid[0][1].z = playerGrid[1][0].z = (playerOutline[0].z + playerOutline[1].z) / 2;
    playerGrid[0][2].x = playerGrid[2][0].x = playerOutline[4].x;
    playerGrid[0][2].z = playerGrid[2][0].z = playerOutline[4].z;
    playerGrid[1][3].x = playerGrid[3][1].x = playerOutline[5].x;
    playerGrid[1][3].z = playerGrid[3][1].z = playerOutline[5].z;
    playerGrid[2][3].x = playerGrid[3][2].x = (playerOutline[2].x + playerOutline[3].x) / 2;
    playerGrid[2][3].z = playerGrid[3][2].z = (playerOutline[2].z + playerOutline[3].z) / 2;
    playerGrid[0][3].x = playerGrid[1][2].x = playerGrid[2][1].x = playerGrid[3][0].x =
        (playerOutline[4].x + playerOutline[5].x) / 2;
    playerGrid[0][3].z = playerGrid[1][2].z = playerGrid[2][1].z = playerGrid[3][0].z =
        (playerOutline[4].z + playerOutline[5].z) / 2;
    playerProgress = car->trackProgress;
    playerTrackOffset = car->trackLateralOffset;
    playerY = car->y;
    for (index = 0; index < 11; index++, opponent++) {
        if (opponent->activeFlag != -1) {
            s32 heightDelta;

            opponent->collisionFlag = 0;
            progressDelta = (opponent->trackProgress + g_TrackLength - playerProgress) % g_TrackLength;
            opponentY = opponent->y;
            trackDelta = opponent->trackLateralOffset - playerTrackOffset;
            if (trackDelta < 0) {
                trackDelta = -trackDelta;
            }
            heightDelta = opponentY - playerY;
            if (heightDelta < 0) {
                heightDelta = -heightDelta;
            }
            if ((opponent->verticalMotionState == car->shiftState) || (heightDelta < 0x1A)) {
                if (trackDelta < 100 && (progressDelta < 200 || progressDelta > g_TrackLength - 200) &&
                    heightDelta < 60) {
                    if (progressDelta < 200 && trackDelta < 50) {
                        /* Right behind a rival: slipstream. */
                        g_DragScale = 700;
                    }
                    velocityDelta.x = opponent->x - car->x;
                    velocityDelta.z = opponent->z - car->z;
                    rotation.vx = opponent->bodyPitch;
                    rotation.vz = opponent->bodyRoll;
                    rotation.vy = opponent->bodyYaw;
                    RotMatrix(&rotation, &rotationMatrix);
                    for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                        rotation.vx = g_OpponentHullCorners[cornerIndex].x;
                        rotation.vz = g_OpponentHullCorners[cornerIndex].z;
                        rotation.vy = 0;
                        ApplyMatrix(&rotationMatrix, &rotation, &transformed);
                        opponentCorners[cornerIndex].x = (transformed.x >> 1) + (velocityDelta.x / 2);
                        opponentCorners[cornerIndex].z = (transformed.z >> 1) + (velocityDelta.z / 2);
                    }

                    opponentSamples[0].x = (opponentCorners[0].x + opponentCorners[1].x) / 2;
                    opponentSamples[0].z = (opponentCorners[0].z + opponentCorners[1].z) / 2;
                    opponentSamples[1].x = (opponentCorners[0].x + opponentCorners[2].x) / 2;
                    opponentSamples[1].z = (opponentCorners[0].z + opponentCorners[2].z) / 2;
                    opponentSamples[2].x = (opponentCorners[1].x + opponentCorners[3].x) / 2;
                    opponentSamples[2].z = (opponentCorners[1].z + opponentCorners[3].z) / 2;
                    opponentSamples[3].x = (opponentCorners[2].x + opponentCorners[3].x) / 2;
                    opponentSamples[3].z = (opponentCorners[2].z + opponentCorners[3].z) / 2;
                    opponentSamples[4].x = (opponentSamples[0].x + opponentSamples[2].x) / 2;
                    opponentSamples[4].z = (opponentSamples[0].z + opponentSamples[2].z) / 2;
                    opponentEdgePoints[0].x = (opponentCorners[0].x + opponentSamples[1].x) / 2;
                    opponentEdgePoints[0].z = (opponentCorners[0].z + opponentSamples[1].z) / 2;
                    opponentEdgePoints[1].x = (opponentCorners[1].x + opponentSamples[2].x) / 2;
                    opponentEdgePoints[1].z = (opponentCorners[1].z + opponentSamples[2].z) / 2;
                    opponentEdgePoints[2].x = (opponentCorners[2].x + opponentSamples[1].x) / 2;
                    opponentEdgePoints[2].z = (opponentCorners[2].z + opponentSamples[1].z) / 2;
                    opponentEdgePoints[3].x = (opponentCorners[3].x + opponentSamples[2].x) / 2;
                    opponentEdgePoints[3].z = (opponentCorners[3].z + opponentSamples[2].z) / 2;
                    for (sampleIndex = 0; sampleIndex < 4; sampleIndex++) {
                        for (quadIndex = 0; quadIndex < 4; quadIndex++) {
                            collisionRegion = IsPointInQuad(GetCarCollisionPointPacked(&playerGrid[quadIndex][2]),
                                                            GetCarCollisionPointPacked(&playerGrid[quadIndex][3]),
                                                            GetCarCollisionPointPacked(&playerGrid[quadIndex][0]),
                                                            GetCarCollisionPointPacked(&playerGrid[quadIndex][1]),
                                                            GetCarCollisionPointPacked(&opponentCorners[sampleIndex]));
                            if (collisionRegion > 0) {
                                collisionRegion = quadIndex + 1;
                                break;
                            }
                        }

                        if (collisionRegion > 0) {
                            goto collision_found;
                        }
                    }

                    for (sampleIndex = 0; sampleIndex < 5; sampleIndex++) {
                        for (quadIndex = 0; quadIndex < 4; quadIndex++) {
                            collisionRegion = IsPointInQuad(GetCarCollisionPointPacked(&playerGrid[quadIndex][2]),
                                                            GetCarCollisionPointPacked(&playerGrid[quadIndex][3]),
                                                            GetCarCollisionPointPacked(&playerGrid[quadIndex][0]),
                                                            GetCarCollisionPointPacked(&playerGrid[quadIndex][1]),
                                                            GetCarCollisionPointPacked(&opponentSamples[sampleIndex]));
                            if (collisionRegion > 0) {
                                collisionRegion = quadIndex + 1;
                                break;
                            }
                        }

                        if (collisionRegion > 0) {
                            goto collision_found;
                        }
                    }

                    for (sampleIndex = 0; sampleIndex < 4; sampleIndex++) {
                        for (quadIndex = 0; quadIndex < 4; quadIndex++) {
                            collisionRegion =
                                IsPointInQuad(GetCarCollisionPointPacked(&playerGrid[quadIndex][2]),
                                              GetCarCollisionPointPacked(&playerGrid[quadIndex][3]),
                                              GetCarCollisionPointPacked(&playerGrid[quadIndex][0]),
                                              GetCarCollisionPointPacked(&playerGrid[quadIndex][1]),
                                              GetCarCollisionPointPacked(&opponentEdgePoints[sampleIndex]));
                            if (collisionRegion > 0) {
                                collisionRegion = quadIndex + 1;
                                break;
                            }
                        }

                        if (collisionRegion > 0) {
                            goto collision_found;
                        }
                    }

                } else if (trackDelta < 50 && progressDelta < 1000) {
                    g_DragScale = 1000 - (1000 - progressDelta) / 4;
                }
            }
        }
    }

    if (collisionRegion <= 0) {
        return collisionRegion;
    }
collision_found:
    if (((s16)car->motionTimer < 0xB) && (g_RacePhase < 3)) {
        s32 cue;
        if (trackDelta > -30 && trackDelta < 30) {
            cue = 0xA;
            if (collisionRegion >= 3) {
                cue = 0xD;
            }
        } else {
            cue = 0xC;
            if ((collisionRegion & 1) != g_MirrorMode) {
                cue = 0xB;
            }
        }
        PlaySoundCue(cue);
    }

    trackDelta = car->trackLateralOffset - opponent->trackLateralOffset;
    g_GripLossTimer = 0;
    if (trackDelta < 0) {
        trackDelta = -trackDelta;
    }
    if (collisionRegion < 3) {
        if (car->facingBackwards != ReadStableRaceSeries()) {
            car->drive.drivetrainTorque = 0;
            car->acceleration = 0;
        } else {
            car->acceleration = car->acceleration / 2;
            car->drive.drivetrainTorque = car->drive.drivetrainTorque * 80 / 100;
        }
        if (car->speed - opponent->speed > 400) {
            g_GripLossTimer = 30;
        } else {
            g_GripLossTimer = 15;
        }
        velocityDelta.x = (s16)(opponent->worldVelocityX - car->drive.accelPos) / 32;
        velocityDelta.z = (s16)(opponent->worldVelocityZ - car->drive.brakePos) / 32;
        if (car->facingBackwards != ReadStableRaceSeries() && car->speed > 80 && g_WrongWayTimer >= 10) {
            SetCarKnockback(opponent, 0, 0, 4);
            SetCarKnockback(car, 0, 0, 4);
        } else {
            if (car->speed > 40) {
                SetCarKnockback(car, 0, 0, 4);
            } else {
                SetCarKnockback(car, -velocityDelta.x, -velocityDelta.z, 4);
            }
            SetCarKnockback(opponent, velocityDelta.x, velocityDelta.z, 4);
        }
    } else {
        opponent->speed = opponent->speed / 2;
        opponent->acceleration = opponent->acceleration / 2;
        opponent->boostTimer = opponent->collisionBoostDuration;
        velocityDelta.x = (s16)(opponent->worldVelocityX - car->drive.accelPos) / 32;
        velocityDelta.z = (s16)(opponent->worldVelocityZ - car->drive.brakePos) / 32;
        velocityDelta.x -= opponent->velocityX;
        velocityDelta.z -= opponent->velocityZ;
        if (car->facingBackwards != ReadStableRaceSeries() && car->speed > 80 && g_WrongWayTimer >= 10) {
            SetCarKnockback(opponent, 0, 0, 4);
            SetCarKnockback(car, 0, 0, 4);
        } else {
            SetCarKnockback(car, -velocityDelta.x, -velocityDelta.z, 4);
            SetCarKnockback(opponent, 0, 0, 4);
        }
    }
    opponent->collisionFlag = 1;
    return collisionRegion;
}
