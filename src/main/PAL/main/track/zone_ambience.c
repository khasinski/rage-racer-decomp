#include "common.h"
#include "game/race.h"
#include "game/player_car_internal.h"
#include "game/track.h"
#include "game/audio.h"

void UpdateZoneAmbience(s32 position) {
    TrackAmbienceZone *zones;
    s32 maxVolume;
    s32 voice;
    s32 volume;
    s32 i;
    s32 start;
    s32 end;
    s32 flags;

    zones = g_TrackEventData->ambienceZones;
    switch (g_GrandPrixClass % 5) {
    default:
    case 0:
    case 5:
        maxVolume = 0;
        voice = 0;
        break;
    case 1:
    case 2:
        maxVolume = 0x60;
        voice = 0;
        break;
    case 3:
    case 4:
        maxVolume = 0x60;
        voice = 1;
        break;
    }

    if (g_RaceSeries != 0) {
        position = g_TrackLength - position;
    }

    volume = 0;
    for (i = 0; i < 4; i++) {
        start = zones[i].start;
        end = zones[i].end;
        if (start == -1) {
            break;
        }
        if (position >= start && position <= end) {
            flags = zones[i].flags;
            if (position < start + 800 && (flags & 1) > 0) {
                volume = maxVolume * (position - start) / 800;
            } else if (position > end - 800 && (flags & 2) > 0) {
                volume = maxVolume * (end - position) / 800;
            } else {
                volume = maxVolume;
            }
            break;
        }
    }

    SetStereoSoundCue(voice, (s16)volume, (s16)volume);
}


void TriggerRaceCues(void) {
    TrackRaceCueData *cues = &g_TrackEventData->raceCues;
    s32 cue;
    s32 i;

    if (!(g_RaceCueFlags & 8) &&
        g_PlayerCar.trackSection == (cues->finish + g_RaceSeries)->trackSection &&
        g_PlayerCar.lap == g_LapCount) {
        g_RaceCueFlags |= 8;
        if (g_WrongWayTimer < 10) {
            PlaySoundCue(0x2A);
        }
    }

    if (g_WrongWayTimer != 0) {
        return;
    }

    for (i = 0; i < 3; i++) {
        if (!(g_RaceCueFlags & (0x10 << i))) {
            cue = g_RaceSeries * 3 + i;
            if ((cues->speed[0] + cue)->trackSection == -1) {
                return;
            }
            if (g_PlayerCar.trackSection == (cues->speed[0] + cue)->trackSection) {
                if ((cues->speed[0] + cue)->speedPercent * g_PlayerCar.drive.speedScale / 100 < g_PlayerCar.speed &&
                    (s16)g_PlayerCar.motionTimer <= 0) {
                    g_RaceCueFlags |= 0x10 << i;
                    PlaySoundCue(0x23);
                }
                return;
            }
        }
    }
}
