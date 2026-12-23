#include "common.h"
#include "game/prim.h"
#include "game/car.h"
#include "game/race.h"
#include "game/render.h"
#include "game/replay.h"
#include "game/replay_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/player_car_internal.h"
#include "game/track_internal.h"

/* Japanese build: the replay cut points scale with the frame rate,
 * 0x384/0x606 against PAL's 0x2EE/0x505. */

#if defined(VERSION_PAL)
#define REPLAY_GP_FRAMES 0x2EE
#define REPLAY_TIME_ATTACK_FRAMES 0x505
#else
#define REPLAY_GP_FRAMES 0x384
#define REPLAY_TIME_ATTACK_FRAMES 0x606
#endif

#define AVG(a, b) (((a) + (b)) / 2)


void ApplyReplayFrame(s32 subframe, ReplayCarState *playerObj, ReplayCarState *rivalObj) {
    s32 index;
    ReplayGrandPrixFrame *gpFrame;
    ReplayTimeAttackFrame *timeAttackFrame;
    if (g_GrandPrixMode != 0) {
        u16 playerModel = g_ReplayPlayerModel.model;
        u16 rivalModel = g_ReplayRivalModel.model;
        playerObj->modelIndex = playerModel;
        rivalObj->modelIndex = rivalModel;
        if ((subframe & 1) == 0) {
            index = subframe >> 1;
            gpFrame = &g_ReplayFramesGp[index];
            playerObj->x = gpFrame->x0;
            playerObj->y = gpFrame->y0;
            playerObj->z = gpFrame->z0;
            playerObj->modelY = gpFrame->modelY0;
            playerObj->bodyPitch = gpFrame->bodyPitch0;
            playerObj->bodyYaw = gpFrame->bodyYaw0;
            playerObj->bodyRoll = gpFrame->bodyRoll0;
            playerObj->wheelRotation = gpFrame->wheelRotation0;
            playerObj->steeringAngle = gpFrame->steeringAngle0;
            rivalObj->x = gpFrame->x1;
            rivalObj->y = gpFrame->y1;
            rivalObj->z = gpFrame->z1;
            rivalObj->modelY = gpFrame->modelY1;
            rivalObj->bodyPitch = gpFrame->bodyPitch1;
            rivalObj->bodyYaw = gpFrame->bodyYaw1;
            rivalObj->bodyRoll = gpFrame->bodyRoll1;
            rivalObj->wheelRotation = gpFrame->wheelRotation1;
            rivalObj->steeringAngle = gpFrame->steeringAngle1;
        } else {
            subframe = subframe >> 1;
            subframe += 1;
            if (subframe == REPLAY_GP_FRAMES) {
                subframe = 0;
            }
            gpFrame = &g_ReplayFramesGp[subframe];
            playerObj->x = AVG(gpFrame->x0, playerObj->x);
            playerObj->y = AVG(gpFrame->y0, playerObj->y);
            playerObj->z = AVG(gpFrame->z0, playerObj->z);
            playerObj->modelY = AVG(gpFrame->modelY0, playerObj->modelY);
            playerObj->bodyPitch = AVG(gpFrame->bodyPitch0, playerObj->bodyPitch);
            playerObj->bodyYaw = AVG(gpFrame->bodyYaw0, playerObj->bodyYaw);
            playerObj->bodyRoll = AVG(gpFrame->bodyRoll0, playerObj->bodyRoll);
            playerObj->wheelRotation = AVG(gpFrame->wheelRotation0, playerObj->wheelRotation);
            playerObj->steeringAngle = AVG(gpFrame->steeringAngle0, playerObj->steeringAngle);
            rivalObj->x = AVG(gpFrame->x1, rivalObj->x);
            rivalObj->y = AVG(gpFrame->y1, rivalObj->y);
            rivalObj->z = AVG(gpFrame->z1, rivalObj->z);
            rivalObj->modelY = AVG(gpFrame->modelY1, rivalObj->modelY);
            rivalObj->bodyPitch = AVG(gpFrame->bodyPitch1, rivalObj->bodyPitch);
            rivalObj->bodyYaw = AVG(gpFrame->bodyYaw1, rivalObj->bodyYaw);
            rivalObj->bodyRoll = AVG(gpFrame->bodyRoll1, rivalObj->bodyRoll);
            rivalObj->wheelRotation = AVG(gpFrame->wheelRotation1, rivalObj->wheelRotation);
            rivalObj->steeringAngle = AVG(gpFrame->steeringAngle1, rivalObj->steeringAngle);
        }
        playerObj->tiltCounter = gpFrame->tiltCounter;
    } else {
        playerObj->modelIndex = g_ReplayPlayerModel.model;
        if ((subframe & 1) == 0) {
            index = subframe >> 1;
            timeAttackFrame = &g_ReplayFramesTimeAttack[index];
            playerObj->x = timeAttackFrame->x;
            playerObj->y = timeAttackFrame->y;
            playerObj->z = timeAttackFrame->z;
            playerObj->modelY = timeAttackFrame->modelY;
            playerObj->bodyPitch = timeAttackFrame->bodyPitch;
            playerObj->bodyYaw = timeAttackFrame->bodyYaw;
            playerObj->bodyRoll = timeAttackFrame->bodyRoll;
            playerObj->wheelRotation = timeAttackFrame->wheelRotation;
            playerObj->steeringAngle = timeAttackFrame->steeringAngle;
        } else {
            subframe = subframe >> 1;
            subframe += 1;
            if (subframe == REPLAY_TIME_ATTACK_FRAMES) {
                subframe = 0;
            }
            timeAttackFrame = &g_ReplayFramesTimeAttack[subframe];
            playerObj->x = AVG(timeAttackFrame->x, playerObj->x);
            playerObj->y = AVG(timeAttackFrame->y, playerObj->y);
            playerObj->z = AVG(timeAttackFrame->z, playerObj->z);
            playerObj->modelY = AVG(timeAttackFrame->modelY, playerObj->modelY);
            playerObj->bodyPitch = AVG(timeAttackFrame->bodyPitch, playerObj->bodyPitch);
            playerObj->bodyYaw = AVG(timeAttackFrame->bodyYaw, playerObj->bodyYaw);
            playerObj->bodyRoll = AVG(timeAttackFrame->bodyRoll, playerObj->bodyRoll);
            playerObj->wheelRotation = AVG(timeAttackFrame->wheelRotation, playerObj->wheelRotation);
            playerObj->steeringAngle = AVG(timeAttackFrame->steeringAngle, playerObj->steeringAngle);
        }
        playerObj->tiltCounter = timeAttackFrame->tiltCounter;
    }
}

void ApplyReplayFrameAndTilt(s32 subframe, ReplayCarState *playerObj, ReplayCarState *rivalObj) {
    s32 next;
    ReplayGrandPrixFrame *gpFrame;
    ReplayTimeAttackFrame *timeAttackFrame;

    ApplyReplayFrame(subframe, playerObj, rivalObj);

    if (g_GrandPrixMode != 0) {
        if ((subframe & 1) == 0) {
            subframe >>= 1;
            gpFrame = &g_ReplayFramesGp[subframe];
        } else {
            subframe >>= 1;
            next = subframe + 1;
            if (next == REPLAY_GP_FRAMES) {
                next = 0;
            }
            gpFrame = &g_ReplayFramesGp[next];
        }
        playerObj->trackPointIndex = gpFrame->trackPointIndex0;
        rivalObj->trackPointIndex = gpFrame->trackPointIndex1;
    } else {
        if ((subframe & 1) == 0) {
            subframe >>= 1;
            timeAttackFrame = &g_ReplayFramesTimeAttack[subframe];
        } else {
            subframe >>= 1;
            next = subframe + 1;
            if (next == REPLAY_TIME_ATTACK_FRAMES) {
                next = 0;
            }
            timeAttackFrame = &g_ReplayFramesTimeAttack[next];
        }
        playerObj->trackPointIndex = timeAttackFrame->trackPointIndex;
    }
}

void RecordReplayFrame(void) {
    ReplayCarAddress player;
    ReplayCarAddress rivals;

    if (g_GrandPrixMode != 0) {
        player.player = &g_PlayerCar;
        rivals.rivals = g_Cars;
        StoreReplayCarFrame(g_ReplayWriteCursor, player.source, rivals.source);
    } else {
        player.player = &g_PlayerCar;
        StoreReplayTimeAttackFrame(g_ReplayWriteCursor, player.source);
    }

    g_ReplayWriteCursor++;
    if (g_ReplayWriteCursor == g_ReplayFrameCount) {
        g_ReplayWriteCursor = 0;
        g_ReplayBufferWrapped = 1;
    }
}

void BeginReplay(void) {
    s32 mode;

    g_FadeLevel = 0xFF;
    g_SceneTimer = 0;
    g_FadeStep = -4;

    if (g_ReplayBufferWrapped != 0) {
        g_ReplayReadCursor = (g_ReplayWriteCursor & -2) + 2;
    } else {
        g_ReplayReadCursor = 0;
        g_ReplayFrameCount = g_ReplayWriteCursor - 2;
    }

    if (!(g_ReplayReadCursor < g_ReplayFrameCount)) {
        g_ReplayReadCursor = 0;
    }

    if (g_GrandPrixMode != 0) {
        mode = g_GrandPrixClass;
        if (mode != 5) {
            SeekEnvironmentScript(g_EnvScriptClock - 1800);
        }
    } else {
        mode = g_GrandPrixClass;
        if (mode != 5) {
            SeekEnvironmentScript(g_EnvScriptClock - 3000);
        }
    }

    SeedReplayCars();
}

void DrawReplayBadge(void) {
    u8 *volatile *scratch;
    u8 *base;
    u8 *next;
    u8 *value;

    if ((g_SceneTimer & 0x10) && (g_SeriesCleared == 0)) {
        scratch = SCRATCH_PRIM_CURSOR_SLOT;
        value = *scratch;
        base = g_DrawBuffer + 0xCC;
        next = GameQueueSprite(base, value, 0x10, 0x10, 0x48, 0x10, 0, 0x68, 0x780D);
        *scratch = QueueDrawModePrim(base, next, 9);
    }
}
