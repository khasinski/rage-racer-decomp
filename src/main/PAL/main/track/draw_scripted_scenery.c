#include "common.h"
#include "game/vector.h"
#include "game/race.h"
#include "game/audio.h"
#include "game/menu.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "game/player_car_internal.h"
#include "psyq/gte.h"

void DrawScriptedScenery(s32 flags) {
    switch (g_GrandPrixClass % 5) {
    case 0:
        if (flags != 0) {
            UpdateRouteScenery();
        }
        DrawRouteScenery();
        break;
    case 1:
    case 2:
        if (flags != 0) {
            UpdateRouteScenery();
            UpdateFlybyScenery();
        }
        DrawRouteScenery();
        DrawFlybyScenery();
        break;
    case 3:
    case 4:
        if (flags != 0) {
            UpdateRouteScenery();
            UpdateFlybyScenery();
            UpdatePathScenerySound();
        }
        DrawRouteScenery();
        DrawFlybyScenery();
        DrawPathScenery();
        break;
    case 5:
        break;
    }
}

/* The path scenery runs along two keyframe tracks of its own, one for position
 * and one for rotation. A key lasts until the track's frame counter reaches its
 * span; the move to the next key is eased over its rate in frames. A negative
 * rate only sets a flag. The key with span -1 says where to loop. */
void InitPathScenery(void) {
    s32 posKey;
    s32 rotKey;
    s16 rate;

    posKey = g_PathSceneryPosData->firstKey[g_RaceSeries];
    rotKey = g_PathSceneryRotData->firstKey[g_RaceSeries];
    g_PathSceneryClock.rotFrame = 0;
    g_PathSceneryClock.posFrame = 0;
    g_PathSceneryPosKeys = &g_PathSceneryPosData->keys[posKey];
    g_PathSceneryRotKeys = &g_PathSceneryRotData->keys[rotKey];
    g_PathSceneryTransform.position = g_PathSceneryPosKeys->position;
    g_PathSceneryTransform.rotation = g_PathSceneryRotKeys->rotation;
    g_PathSceneryCursors.posPhase = 0;
    g_PathSceneryCursors.rotPhase = 0;
    g_PathSceneryCursors.posSpan = g_PathSceneryPosKeys->fields.span;
    g_PathSceneryCursors.rotSpan = g_PathSceneryRotKeys->fields.span;
    g_PathSceneryCursors.posRate = g_PathSceneryPosKeys->fields.rate;
    g_PathSceneryCursors.rotRate = g_PathSceneryRotKeys->fields.rate;

    rate = g_PathSceneryPosKeys->fields.rate;
    if (rate < 0) {
        rate = -rate;
        g_PathSceneryCursors.posRate = rate;
        g_PathSceneryClock.posRateNeg = 1;
    } else {
        if (rate == 0) {
            rate = 1;
        }
        g_PathSceneryCursors.posRate = rate;
        g_PathSceneryClock.posRateNeg = 0;
    }

    rate = g_PathSceneryRotKeys->fields.rate;
    if (rate < 0) {
        rate = -rate;
        g_PathSceneryCursors.rotRate = rate;
        g_PathSceneryClock.rotRateNeg = 1;
    } else {
        if (rate == 0) {
            rate = 1;
        }
        g_PathSceneryCursors.rotRate = rate;
        g_PathSceneryClock.rotRateNeg = 0;
    }

    g_PathSceneryCursors.volume = 0;
    g_PathSceneryCursors.posIndex = 0;
    g_PathSceneryCursors.rotIndex = 0;
    g_PathSceneryHalfDelta[0] = (g_PathSceneryPosKeys[1].fields.x - g_PathSceneryPosKeys[0].fields.x) / 2;
    g_PathSceneryHalfDelta[1] = (g_PathSceneryPosKeys[1].fields.y - g_PathSceneryPosKeys[0].fields.y) / 2;
    g_PathSceneryHalfDelta[2] = (g_PathSceneryPosKeys[1].fields.z - g_PathSceneryPosKeys[0].fields.z) / 2;
    g_PathSceneryRotHalfDelta[0] = (g_PathSceneryRotKeys[1].fields.x - g_PathSceneryRotKeys[0].fields.x) / 2;
    g_PathSceneryRotHalfDelta[1] = (g_PathSceneryRotKeys[1].fields.y - g_PathSceneryRotKeys[0].fields.y) / 2;
    g_PathSceneryRotHalfDelta[2] = (g_PathSceneryRotKeys[1].fields.z - g_PathSceneryRotKeys[0].fields.z) / 2;
}

/* Keys around the current one, and how far the move between them has got, as a
 * half turn. */
#define POSITION_KEY(offset) g_PathSceneryPosKeys[g_PathSceneryCursors.posIndex + (offset)].fields
#define ROTATION_KEY(offset) g_PathSceneryRotKeys[g_PathSceneryCursors.rotIndex + (offset)].fields
#define POSITION_ANGLE ((g_PathSceneryCursors.posPhase << 11) / g_PathSceneryCursors.posRate)
#define ROTATION_ANGLE ((g_PathSceneryCursors.rotPhase << 11) / g_PathSceneryCursors.rotRate)

/* Moves the path scenery on by a frame and plays its sound, cue 0: louder when
 * near, higher when coming closer. */
void UpdatePathScenerySound(void) {
    PathSceneryCursors *cursors;
    LVec toPlayer;
    s16 rate;
    s32 volume;
    s32 pitch;
    s32 change;

    if (g_PathSceneryClock.posFrame == g_PathSceneryCursors.posSpan) {
        g_PathSceneryCursors.posPhase = 0;
        g_PathSceneryCursors.posIndex++;
        if (POSITION_KEY(0).span == -1) {
            g_PathSceneryCursors.posIndex = POSITION_KEY(0).loopIndex;
            g_PathSceneryClock.posFrame = 0;
            if (g_PathSceneryCursors.posIndex > 0) {
                g_PathSceneryClock.posFrame = POSITION_KEY(-1).span;
            }
        }
        rate = POSITION_KEY(0).rate;
        if (rate < 0) {
            rate = -rate;
            g_PathSceneryCursors.posRate = rate;
            g_PathSceneryClock.posRateNeg = 1;
        } else {
            if (rate == 0) {
                rate = 1;
            }
            g_PathSceneryCursors.posRate = rate;
            g_PathSceneryClock.posRateNeg = 0;
        }
        g_PathSceneryCursors.posSpan = POSITION_KEY(0).span;
        g_PathSceneryHalfDelta[0] = (POSITION_KEY(1).x - POSITION_KEY(0).x) / 2;
        g_PathSceneryHalfDelta[1] = (POSITION_KEY(1).y - POSITION_KEY(0).y) / 2;
        g_PathSceneryHalfDelta[2] = (POSITION_KEY(1).z - POSITION_KEY(0).z) / 2;
    } else {
        g_PathSceneryCursors.posPhase++;
    }

    if (g_PathSceneryCursors.posPhase <= g_PathSceneryCursors.posRate) {
        if (g_PathSceneryCursors.posPhase <= g_PathSceneryCursors.posRate / 2) {
            g_PathSceneryTransform.position.w[0] =
                POSITION_KEY(1).x - g_PathSceneryHalfDelta[0] * rcos(POSITION_ANGLE) / 4096 - g_PathSceneryHalfDelta[0];
            g_PathSceneryTransform.position.w[1] =
                POSITION_KEY(1).y - g_PathSceneryHalfDelta[1] * rcos(POSITION_ANGLE) / 4096 - g_PathSceneryHalfDelta[1];
            g_PathSceneryTransform.position.w[2] =
                POSITION_KEY(1).z - g_PathSceneryHalfDelta[2] * rcos(POSITION_ANGLE) / 4096 - g_PathSceneryHalfDelta[2];
        } else {
            g_PathSceneryTransform.position.w[0] =
                POSITION_KEY(0).x + g_PathSceneryHalfDelta[0] * rsin(POSITION_ANGLE - 0x400) / 4096 + g_PathSceneryHalfDelta[0];
            g_PathSceneryTransform.position.w[1] =
                POSITION_KEY(0).y + g_PathSceneryHalfDelta[1] * rsin(POSITION_ANGLE - 0x400) / 4096 + g_PathSceneryHalfDelta[1];
            g_PathSceneryTransform.position.w[2] =
                POSITION_KEY(0).z + g_PathSceneryHalfDelta[2] * rsin(POSITION_ANGLE - 0x400) / 4096 + g_PathSceneryHalfDelta[2];
        }
    } else {
        g_PathSceneryTransform.position = g_PathSceneryPosKeys[g_PathSceneryCursors.posIndex + 1].position;
    }

    if (g_PathSceneryClock.rotFrame == g_PathSceneryCursors.rotSpan) {
        g_PathSceneryCursors.rotPhase = 0;
        g_PathSceneryCursors.rotIndex++;
        if (ROTATION_KEY(0).span == -1) {
            g_PathSceneryCursors.rotIndex = ROTATION_KEY(0).loopIndex;
            g_PathSceneryClock.rotFrame = 0;
            if (g_PathSceneryCursors.rotIndex > 0) {
                g_PathSceneryClock.rotFrame = ROTATION_KEY(-1).span;
            }
        }
        rate = ROTATION_KEY(0).rate;
        if (rate < 0) {
            rate = -rate;
            g_PathSceneryCursors.rotRate = rate;
            g_PathSceneryClock.rotRateNeg = 1;
        } else {
            if (rate == 0) {
                rate = 1;
            }
            g_PathSceneryCursors.rotRate = rate;
            g_PathSceneryClock.rotRateNeg = 0;
        }
        g_PathSceneryCursors.rotRate = ROTATION_KEY(0).rate;
        g_PathSceneryCursors.rotSpan = ROTATION_KEY(0).span;
        g_PathSceneryRotHalfDelta[0] = (ROTATION_KEY(1).x - ROTATION_KEY(0).x) / 2;
        g_PathSceneryRotHalfDelta[1] = (ROTATION_KEY(1).y - ROTATION_KEY(0).y) / 2;
        g_PathSceneryRotHalfDelta[2] = (ROTATION_KEY(1).z - ROTATION_KEY(0).z) / 2;
    } else {
        g_PathSceneryCursors.rotPhase++;
    }

    if (g_PathSceneryCursors.rotPhase <= g_PathSceneryCursors.rotRate) {
        if (g_PathSceneryCursors.rotPhase <= g_PathSceneryCursors.rotRate / 2) {
            g_PathSceneryTransform.rotation.vx =
                ROTATION_KEY(1).x - g_PathSceneryRotHalfDelta[0] * rcos(ROTATION_ANGLE) / 4096 - g_PathSceneryRotHalfDelta[0];
            g_PathSceneryTransform.rotation.vy =
                ROTATION_KEY(1).y - g_PathSceneryRotHalfDelta[1] * rcos(ROTATION_ANGLE) / 4096 - g_PathSceneryRotHalfDelta[1];
            g_PathSceneryTransform.rotation.vz =
                ROTATION_KEY(1).z - g_PathSceneryRotHalfDelta[2] * rcos(ROTATION_ANGLE) / 4096 - g_PathSceneryRotHalfDelta[2];
        } else {
            g_PathSceneryTransform.rotation.vx =
                ROTATION_KEY(0).x + g_PathSceneryRotHalfDelta[0] * rsin(ROTATION_ANGLE - 0x400) / 4096 + g_PathSceneryRotHalfDelta[0];
            g_PathSceneryTransform.rotation.vy =
                ROTATION_KEY(0).y + g_PathSceneryRotHalfDelta[1] * rsin(ROTATION_ANGLE - 0x400) / 4096 + g_PathSceneryRotHalfDelta[1];
            g_PathSceneryTransform.rotation.vz =
                ROTATION_KEY(0).z + g_PathSceneryRotHalfDelta[2] * rsin(ROTATION_ANGLE - 0x400) / 4096 + g_PathSceneryRotHalfDelta[2];
        }
    } else {
        g_PathSceneryTransform.rotation = g_PathSceneryRotKeys[g_PathSceneryCursors.rotIndex + 1].rotation;
    }

    g_PathSceneryClock.posFrame++;
    g_PathSceneryClock.rotFrame++;
    toPlayer.x = g_PlayerCar.x - g_PathSceneryTransform.position.w[0];
    toPlayer.y = g_PlayerCar.y - g_PathSceneryTransform.position.w[1];
    toPlayer.z = g_PlayerCar.z - g_PathSceneryTransform.position.w[2];

    if (toPlayer.x < 0x1000 && toPlayer.z < 0x1000 && toPlayer.x > -0x1000 && toPlayer.z > -0x1000) {
        change = SquareRoot12(toPlayer.x * toPlayer.x / 4 + toPlayer.y * toPlayer.y / 8 +
                              toPlayer.z * toPlayer.z / 4) >> 10;
        volume = 100 - change;
        if (volume > 100) {
            volume = 100;
        }
        if (volume < 0) {
            volume = 0;
        }
        cursors = &g_PathSceneryCursors;
        change = volume - cursors->volume;
        if (change < -20) {
            change = -20;
        }
        if (change > 20) {
            change = 20;
        }
        pitch = (change / 2 + 60) << 7;
        g_PathSceneryCursors.volume = volume;
    } else {
        volume = 0;
        g_PathSceneryCursors.volume = 0;
        pitch = 0;
    }

    if (g_RacePhase >= 3) {
        pitch = 0;
        volume = 0;
    }
    SetPitchedSoundCue(0, pitch, volume);
}
