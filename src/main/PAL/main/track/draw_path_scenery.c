#include "common.h"
#include "game/audio.h"
#include "game/race.h"
#include "game/player_car_internal.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "psyq/gte.h"

/* The looping prop's live orientation: three 12-bit angles copied wholesale out
 * of the current rotation keyframe by InitPathScenery, which sees the same
 * eight bytes as one Blk8. */
void DrawPathScenery(void) {
    Matrix yaw;
    Matrix tilt;
    s32 unused[4];

    BuildRotMatrixY(&yaw, 0x800 - g_PathSceneryTransform.rotation.vy);
    BuildRotMatrixX(&tilt, g_PathSceneryTransform.rotation.vx);
    MulMatrix2(&yaw, &tilt);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &tilt);
    BuildRotMatrixZ(&yaw, g_PathSceneryTransform.rotation.vz);
    MulMatrix2(&tilt, &yaw);

    SelectModelBank(1);
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &g_PathSceneryTransform.position, &yaw);
    SCRATCH_ENV_MODE4 = 0;
    SubmitModel(SCRATCHPAD, g_ModelBankCount > 0x23 ? 0x23 : 1);

    BuildRotMatrixY(&tilt, (g_SceneTimer * 331) & 0xFFF);
    MulMatrix2(&yaw, &tilt);
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &g_PathSceneryTransform.position, &tilt);
    g_ScratchRenderMode = 0;
    SubmitModel(SCRATCHPAD, g_ModelBankCount > 0x24 ? 0x24 : 1);
}


void UpdateTrackEventSound(s16 trackSection) {
    TrackEventSoundZone *zones = g_TrackEventData->eventSoundZones;
    s32 flags;
    s32 i;
    s32 swing;
    s32 viewYaw;
    s32 angle;
    s32 left;
    s32 right;

    flags = 0;
    for (i = 0; i < 30; i++) {
        if (trackSection >= zones[i].start && trackSection <= zones[i].end) {
            flags = zones[i].flags;
            break;
        }
        if (zones[i].start == -1) {
            break;
        }
    }

    if (flags != 0) {
        swing = g_PlayerField3C;
        if (swing < 0) {
            swing += 0x100;
            if (swing > 0) {
                swing = 0;
            }
        } else {
            swing -= 0x100;
            if (swing < 0) {
                swing = 0;
            }
        }
        if (swing != 0) {
            swing = swing * g_PlayerSpeed / 12775;
            viewYaw = SCRATCH_VIEW_ANGLE_Y - 0xC00;
            angle = (viewYaw + g_TrackPoints[g_PlayerCar.trackPointIndex].angle) & 0xFFF;
            if (swing < 0 && (flags & 2) > 0) {
                left = -(swing + swing * rcos(angle) / 4096);
                right = -(swing + -swing * rcos(angle) / 4096);
            } else if (swing > 0 && (flags & 1) > 0) {
                right = swing + swing * rcos(angle) / 4096;
                left = swing + -swing * rcos(angle) / 4096;
            } else {
                right = 0;
                left = 0;
            }
        } else {
            right = 0;
            left = 0;
        }
        if (g_MirrorMode) {
            SetPanVoiceTargetVolume(right, left);
        } else {
            SetPanVoiceTargetVolume(left, right);
        }
    } else {
        SetPanVoiceTargetVolume(0, 0);
    }
}


void UpdatePointAmbience(s32 position) {
    TrackPointAmbienceZone *zones;
    s32 i;
    s32 start;
    s32 end;
    s16 fadeIn;
    s16 fadeOut;
    s16 volume;
    s16 pan;
    s16 left;
    s16 right;
    s32 x;
    s32 z;
    s32 sound;
    s32 viewYaw;

    zones = g_TrackEventData->pointAmbienceZones;
    if (g_RaceSeries != 0) {
        position = g_TrackLength - position;
    }

    left = 0;
    right = 0;
    volume = 0;
    for (i = 0; i < 2; i++) {
        start = zones[i].start;
        end = zones[i].end;
        if (start == -1) {
            break;
        }
        fadeIn = zones[i].fadeInDistance;
        fadeOut = zones[i].fadeOutDistance;
        if (position >= start && position <= end) {
            if (position < start + fadeIn) {
                volume = (position - start) * 48 / fadeIn;
            } else if (position > end - fadeOut) {
                volume = (end - position) * 48 / fadeOut;
            } else {
                volume = 0x30;
            }
            /* the emitter's world position, despite the field names */
            x = zones[i].leftVolume;
            z = zones[i].rightVolume;
            sound = zones[i].phase;
            break;
        }
    }

    if (volume != 0) {
        x -= SCRATCH_VIEW_X;
        z -= SCRATCH_VIEW_Z;
        pan = volume - (SquareRoot12(x * x / 4 + z * z / 4) >> 11);
        if (pan > volume) {
            pan = volume;
        }
        if (pan < 0) {
            pan = 0;
        }
        i = Atan2(x, z);
        viewYaw = SCRATCH_VIEW_ANGLE_Y - 0xC00;
        i = (viewYaw + i) & 0xFFF;
        left = volume + pan * rsin(i) / 4096 + 0x20;
        right = volume + -pan * rsin(i) / 4096 + 0x20;
        if (sound < 0) {
            sound = -sound;
        }
    }

    if (sound == 1) {
        if (g_MirrorMode != 0) {
            SetStereoSoundCue(2, left, right);
        } else {
            SetStereoSoundCue(2, right, left);
        }
    } else {
        if (g_MirrorMode != 0) {
            SetStereoSoundCue(3, left, right);
        } else {
            SetStereoSoundCue(3, right, left);
        }
    }
}
