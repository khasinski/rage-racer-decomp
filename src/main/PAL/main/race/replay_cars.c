#include "common.h"
#include <stdio.h>
#include "game/race.h"
#include "game/state.h"
#include "game/track.h"
#include "game/car.h"
#include "game/audio.h"
#include "game/save_internal.h"
#include "game/race_internal.h"
#include "game/player_car_internal.h"


void SeedReplayCars(void) {
    ReplayCarAddress primary;
    ReplayCarAddress secondary;

    InitShuttleScenery();

    primary.player = &g_PlayerCar;
    secondary.rivals = g_Cars;
    ApplyReplayFrameAndTilt(g_ReplayReadCursor, primary.state, secondary.state);

    g_PlayerCar.trackPointIndex = FindTrackSegment(primary.runtime, g_PlayerCar.trackPointIndex);
    SeedCarLapProgress(primary.runtime, 1);
    AccumulateLapProgress(primary.runtime);
    ResetCarTrackState(primary.runtime);

    if (g_GrandPrixMode == 1) {
        g_Cars[0].trackPointIndex =
            FindTrackSegment(secondary.runtime, g_Cars[0].trackPointIndex);
        SeedCarLapProgress(secondary.runtime, 1);
        AccumulateLapProgress(secondary.runtime);
        ResetCarTrackState(secondary.runtime);
    }
}

void UpdateReplayCars(void) {
    void *ptr = &g_PlayerCar;

    AccumulateLapProgress(ptr);
    ResetCarTrackState(ptr);

    if (g_GrandPrixMode == 1) {
        ptr = g_Cars;
        AccumulateLapProgress(ptr);
        ResetCarTrackState(ptr);
    }

    RequestTrackTexturePage(g_PlayerCar.trackSection);
}

s32 GetTrackZoneBlend(s32 position) {
    TrackZone *zones;
    s32 i;
    s32 start;
    s32 end;
    s32 status;

    zones = g_TrackEventData->zones;
    if (g_RaceSeries != 0) {
        position = g_TrackLength - position;
    }

    status = 0;
    g_TrackZoneCode = 0;
    g_ReverbZoneDepth = 0;
    g_TrackZoneDark = 0;

    for (i = 0; i < 20; i++) {
        start = zones[i].start;
        end = zones[i].end;
        if (start == -1) {
            break;
        }
        if (start < position && position < end) {
            if (position < start + 0x100) {
                status = 1;
            } else if (end - 0x100 < position) {
                status = 2;
            } else {
                status = 3;
            }

            g_TrackZoneCode = zones[i].code;
            switch (g_TrackZoneCode) {
            case 0:
                g_TrackZoneDark = 3;
                break;
            case 2:
                status = 4;
                /* fall through */
            case -3:
                if (status == 2) {
                    status = 3;
                }
                g_TrackZoneCode = 1;
                break;
            default:
                if (g_TrackZoneCode < 0) {
                    g_TrackZoneCode = -g_TrackZoneCode;
                    status = 3;
                }
                break;
            }
            g_ReverbZoneDepth = zones[i].value;
        }
        if (status > 0) {
            break;
        }
    }

    switch (status) {
    case 1:
        return position - start;
    case 2:
        return end - position;
    case 3:
        return 0x100;
    default:
        return 0;
    }
}

void ExitRaceScene(s32 sceneId) {
    g_SceneId = sceneId;
    ForceAllEffectVoicesEnabled(0);
    SetReverbDepth(0, 0);
    if (g_SceneId == 6) {
        RequestSelectBgmAssets();
    }
    printf(&g_MsgGameExit);
}

void UpdateSplitTimes(PlayerCarRuntime *car, s32 grandPrixMode, s32 lapEvent) {
    s32 slot;
    s32 nextSlot;
    s32 delta;
    s32 value;
    s32 tile;
    s32 timeout;
    s32 threshold;
    PlayerCarRaceState *raceState;

    raceState = GetPlayerCarRaceState(car);

    if (lapEvent == 2 || grandPrixMode != 0) {
        return;
    }

    slot = g_SectorIndex;
    if (slot >= 0) {
        if ((car->lap - 1) * g_TrackLength + g_SectorEndDistance[slot] <=
                (car->progressB + car->progressA) ||
            lapEvent != 0) {
            g_SectorTimes[slot] = g_LapTimeMs;
            if (g_LapTimeMs <= 0x927BE) {
                if (lapEvent != 0) {
                    delta = g_RefLapTime - g_LapTimeMs;
                } else {
                    delta = g_RefSectorTimes.values[slot] - g_LapTimeMs;
                }

                g_SplitSign = 1;
                if (delta < 0) {
                    g_SplitSign = -1;
                    delta = -delta;
                    if (lapEvent == 0) {
                        PlaySoundCue(0x3F);
                    }
                } else if (delta > 0 && lapEvent == 0) {
                    PlaySoundCue(0x3E);
                }
                g_SplitDelta = delta;
            } else {
                g_SplitSign = 0;
            }

            g_SplitTimer = 0;
            nextSlot = g_SectorIndex;
            nextSlot++;
            nextSlot %= 3;
            g_SectorIndex = nextSlot;

            if (lapEvent != 0) {
                g_SplitSector = 2;
                g_SplitTargetTime = g_RefLapTime;
                g_RefLapTime = g_BestLapThisRace;
            } else {
                nextSlot += 2;
                nextSlot %= 3;
                g_SplitSector = nextSlot;
                g_SplitTargetTime = g_RefSectorTimes.values[nextSlot];
            }

            g_LastSectorTime = g_SectorTimes[(g_SectorIndex + 2) % 3];
            goto split_update_done;
        }
    }

    if (g_SectorIndex == -2 && lapEvent != 0) {
        g_SectorIndex = 0;
        g_SplitSign = 0;
        g_SplitTargetTime = g_BestSectorTimes[g_RaceSeries][g_CourseIndex][0];
        g_SplitTimer = 0x3C;
        g_SplitSector = (u16)g_SectorIndex;
    } else {
    nextSlot = g_SectorIndex;
    if (nextSlot >= 0 && g_LapCount >= raceState->timing.fields.lap) {
        if (g_SplitTimer < 0x3C) {
            g_SplitTimer++;
            if (g_SplitTimer == 0x3C) {
                g_SplitTargetTime = g_RefSectorTimes.values[nextSlot];
                g_SplitSign = 0;
                g_SplitSector = (u16)g_SectorIndex;
            }
        }
    } else {
        g_SplitSector = 0;
        g_SplitTimer = 0;
        g_SplitSign = 0;
        g_SplitTargetTime = g_RefSectorTimes.values[0];
    }
split_update_done:

}
    if (g_SplitTimer >= 0x3C) {
        threshold = 0x927BE;
        value = g_LapTimeMs;

    } else if (g_SectorIndex >= 0) {
        if (g_SplitSign != 0) {
            if (g_LapCount >= g_PlayerCar.lap) {
                value = g_SplitDelta;
                if (g_SplitSign > 0) {
                    tile = 0x7810;
                } else {
                    tile = 0x780F;
                }
                DrawTimeValue(0x80, 0x50, value, tile, 0x3E8);
            }
        }
        threshold = 0x927BE;
        value = g_LastSectorTime;
    } else {
        goto replay_split_current_done;
    }

    if (value <= threshold) {
        tile = 0x78CC;
    } else {
        tile = 0x7890;
    }
    DrawTimeValue(0x12, 0x2A, value, tile, 0x3E8);

replay_split_current_done:
    timeout = 0x3E8;
    DrawTimeValue(0x12, 0x20, g_SplitTargetTime, 0x78CC, timeout);
    DrawSplitDelta(g_SplitSector, g_SplitSign);

    DrawTimeValue(
        0xFA,
        0x7C,
        g_BestTotalTimes[g_RaceSeries][g_CourseIndex][grandPrixMode],
        0x78CC,
        timeout);
}
