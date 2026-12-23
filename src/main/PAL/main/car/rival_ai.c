#include "common.h"
#include "game/car.h"
#include "game/car_internal.h"
#include "game/player_car_internal.h"
#include "game/state.h"
#include "game/track.h"
#include "game/race.h"
#include "game/audio.h"

/* Slot after the eleven g_Cars entries: the traffic scan treats it as g_PlayerCar. */
#define PLAYER_SLOT 11

/*
 * Steers a rival around the cars ahead of it. Every car within `range` along the
 * track adds weight to one of three lanes across this car's own width; the car
 * then drifts towards whichever side is clear. Slot 11 stands for the player.
 */
void UpdateCarTrafficAvoidance(GameCarRuntime *car, s32 carIndex) {
    GameCarAiBlock *ai = GetCarAiBlock(car);
    s32 blockedLeft = 0;
    s32 blockedRight = 0;
    s32 i;
    GameCarRuntime *other;
    s32 laneWeight[4];
    s32 progress = car->trackProgress;
    s32 lateral = car->trackLateralOffset;
    s16 speed = car->speed;
    s32 range;
    s16 lateralMin;
    s16 lateralMax;
    s32 otherLateral;
    s16 closingSpeed;
    s16 avoiding;
    s32 lateralDelta;
    s16 side;
    s32 gap;
    s16 bucket;

    car->avoidanceStep = 0;
    car->nearbyCarCount = 0;
    laneWeight[0] = laneWeight[1] = laneWeight[2] = laneWeight[3] = 0;
    range = car->speed * 2 + 0xC00;
    lateralMin = lateral - 0x30;
    lateralMax = lateral + 0x30;

    for (i = 0, other = g_Cars; i <= PLAYER_SLOT; i++, other++) {
        if (g_SceneId != 0xC && i == PLAYER_SLOT) {
            break;
        }
        if (i == carIndex || other->activeFlag == -1) {
            continue;
        }

        if (i == PLAYER_SLOT) {
            gap = g_PlayerCar.trackProgress + g_TrackLength;
            otherLateral = g_PlayerCar.trackLateralOffset;
            if (carIndex < 4) {
                closingSpeed = 0;
            } else {
                closingSpeed = g_PlayerCar.speed;
            }
            avoiding = 0;
            range = 0x1800 - g_PlayerCar.speed * 2;
        } else {
            otherLateral = other->trackLateralOffset;
            gap = other->trackProgress + g_TrackLength;
            closingSpeed = other->speed;
            avoiding = ai->avoidanceActive;
        }

        lateralDelta = otherLateral - lateral;
        side = lateralDelta;
        gap = (gap - progress) % g_TrackLength;
        closingSpeed -= speed;

        if (gap > 0 && gap < range) {
            ai->nearbyCarCount++;
            if (otherLateral > lateralMin && otherLateral < lateralMax) {
                if (closingSpeed <= 0 || avoiding != 0) {
                    ai->avoidanceActive = 1;
                    bucket = (lateralDelta + 0x30) / 32;
                    if (i == PLAYER_SLOT) {
                        if (gap < 0xC00) {
                            laneWeight[bucket] += 0xC00 - gap;
                        } else {
                            laneWeight[bucket] += 0xC00;
                        }
                    } else {
                        laneWeight[bucket] += range - gap;
                    }
                }
            }
            if (gap < 0x200) {
                if (side > 0x40) {
                    blockedRight += 0xC00 - gap;
                } else if (side < -0x40) {
                    blockedLeft += 0xC00 - gap;
                }
            }
        } else if (gap > g_TrackLength - 0x400) {
            ai->nearbyCarCount++;
        }
    }

    laneWeight[3] = laneWeight[0] + laneWeight[1] + laneWeight[2];
    if (laneWeight[3] > 0) {
        if (blockedLeft == 0 && lateral > 0x50) {
            ai->avoidanceTargetOffset = -0x50;
            ai->avoidanceStep = -8 - ai->avoidanceActive * 2;
        } else if (blockedRight == 0 && lateral < -0x50) {
            ai->avoidanceTargetOffset = 0x50;
            ai->avoidanceStep = ai->avoidanceActive * 2 + 8;
        } else if (laneWeight[0] <= laneWeight[1] && laneWeight[0] <= laneWeight[2] && blockedLeft == 0) {
            ai->avoidanceTargetOffset = -0x50;
            ai->avoidanceStep = -6 - ai->avoidanceActive * 2;
        } else if (laneWeight[2] <= laneWeight[1] && laneWeight[2] <= laneWeight[0] && blockedRight == 0) {
            ai->avoidanceTargetOffset = 0x50;
            ai->avoidanceStep = ai->avoidanceActive * 2 + 6;
        }
        if (laneWeight[3] > 1000) {
            ai->accelerationLimit = ai->accelerationLimit * 30 / 100;
        }
    } else {
        ai->avoidanceStep = 0;
        ai->avoidanceActive = 0;
        ai->avoidanceTargetOffset = ai->aiLateralOffset;
    }

    ai->aiLateralOffset += ai->avoidanceStep;
}

void SlowRivalAhead(GameCarRuntime *car, s32 carIndex) {
    s32 progress = car->progressA + car->progressB;
    GameCarRuntime *ahead = g_RankedCars[carIndex - 1];

    if (ahead->progressA + ahead->progressB - progress < 0x2800) {
        return;
    }
    if (ahead->speed > 900) {
        ahead->accelerationLimit = ahead->accelerationLimit * 85 / 100;
    }
}

/*
 * Ranks the first four cars by race progress (`progressA + progressB`) and
 * publishes the ordering into g_RankedCars: slot 0 the leader, slot 3 the
 * last of the four, slots 1/2 the middle pair in order. UpdateRivalRubberBand reads
 * the result to rubber-band the AI.
 */
void RankContenders(void) {
    s32 i;
    s32 best;
    s32 worst;
    s32 progress[4];
    s16 order[4];

    for (i = 0; i < 4; i++) {
        progress[i] = g_Cars[i].progressA + g_Cars[i].progressB;
    }

    order[0] = 0;
    order[3] = 0;
    best = progress[0];
    worst = progress[0];
    for (i = 1; i < 4; i++) {
        if (progress[i] > best) {
            best = progress[i];
            order[0] = i;
        } else if (progress[i] < worst) {
            worst = progress[i];
            order[3] = i;
        }
    }

    g_RankedCars[0] = &g_Cars[order[0]];
    g_RankedCars[3] = &g_Cars[order[3]];

    for (i = 0; i < 4; i++) {
        if (i != order[0] && i != order[3]) {
            order[1] = i;
            break;
        }
    }
    for (i = 0; i < 4; i++) {
        if (i != order[0] && i != order[3] && i != order[1]) {
            order[2] = i;
            break;
        }
    }

    if (progress[order[1]] > progress[order[2]]) {
        g_RankedCars[1] = &g_Cars[order[1]];
        g_RankedCars[2] = &g_Cars[order[2]];
    } else {
        g_RankedCars[1] = &g_Cars[order[2]];
        g_RankedCars[2] = &g_Cars[order[1]];
    }
}

/*
 * Rubber-bands the four contenders against the player and announces them. Walks
 * them from last to first: the first one found ahead is slowed down in
 * proportion to its lead, and the ones already passed get the "right behind
 * you" calls. g_RivalCueFlags keeps one said-it bit per rival in each
 * direction so that a call is not repeated.
 */
void UpdateRivalRubberBand(void) {
    s32 playerProgress;
    s32 nearLead;
    s32 farLead;
    s32 rank;
    s32 shift;
    s32 behindBit;
    s16 *cooldown;

    playerProgress = g_PlayerCar.progressA + g_PlayerCar.progressB;
    if ((g_CourseIndex & 3) == 3) {
        nearLead = 0xC00;
        farLead = 0x1400;
    } else {
        nearLead = 0x600;
        farLead = 0xE00;
    }

    if (g_RacePhase >= 4) {
        return;
    }

    rank = 3;
    behindBit = 0x20;
    cooldown = &g_RivalCueCooldown3;
    shift = 4;
    for (; rank >= 0; cooldown--, shift--, rank--) {
        s32 lead = g_RankedCars[rank]->progressA + g_RankedCars[rank]->progressB - playerProgress;

        if (lead >= 0) {
            if (rank == 0) {
                g_RivalCueFlags &= ~1;
            }
            g_ClosestRivalRank = rank;
            if (lead > farLead) {
                g_RivalCueFlags &= ~(0x200 >> shift);
                if (g_RankedCars[rank]->speed > 800) {
                    g_RankedCars[rank]->accelerationLimit = g_RankedCars[rank]->accelerationLimit * 90 / 100;
                }
                return;
            }
            if (lead > nearLead) {
                s32 frames;

                if (g_RankedCars[rank]->speed > 1000) {
                    g_RankedCars[rank]->accelerationLimit = g_RankedCars[rank]->accelerationLimit * 98 / 100;
                }
                frames = *cooldown;
                g_RivalCueFlags |= behindBit >> shift;
                if (frames > 300) {
                    *cooldown = 0;
                }
                return;
            }
            if (!(g_RivalCueFlags & (0x200 >> shift))) {
                s32 cueBit;
                s32 flags;

                switch ((u32)g_SceneTimer % 3) {
                default:
                case 0:
                    if (g_RivalCueEnabled != 0) {
                        PlaySoundCue(0x32);
                    }
                    cueBit = 0x200;
                    break;
                case 1:
                    if (g_RivalCueEnabled != 0) {
                        PlaySoundCue(0x33);
                    }
                    cueBit = 0x200;
                    break;
                case 2:
                    if (g_RivalCueEnabled != 0) {
                        PlaySoundCue(0x34);
                    }
                    cueBit = 0x200;
                    break;
                }
                flags = g_RivalCueFlags;
                *cooldown = 0;
                g_RivalCueFlags = (cueBit >> shift) | flags;
                return;
            }
            (*cooldown)++;
            return;
        }

        if (rank == 0 && !(g_RivalCueFlags % 2) && lead < -0x1C00) {
            if (g_RivalCueEnabled != 0 && g_RacePosition == 1) {
                PlaySoundCue(0x2D);
            }
            g_RivalCueFlags = (g_RivalCueFlags & ~0x10) | 1;
        } else if (lead >= -0x7FF && !(g_RivalCueFlags & (behindBit >> shift))) {
            if (g_SceneTimer % 2) {
                if (g_RivalCueEnabled != 0) {
                    PlaySoundCue(0x2F);
                }
            } else {
                if (g_RivalCueEnabled != 0) {
                    PlaySoundCue(0x30);
                }
            }
            g_RivalCueFlags |= behindBit >> shift;
        } else if (lead < -0x1000) {
            g_RivalCueFlags &= ~(behindBit >> shift);
        } else if (lead < -0x800) {
            if (*cooldown > 300) {
                if (g_SceneTimer % 2) {
                    if (g_RivalCueEnabled != 0) {
                        PlaySoundCue(0x37);
                    }
                } else {
                    if (g_RivalCueEnabled != 0) {
                        PlaySoundCue(0x36);
                    }
                }
                *cooldown = 0;
            }
        }
    }
}
