#include "common.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "game/track_camera_internal.h"

/*
 * Installs the track-point table from a loaded blob: word 0 is the point count,
 * the rest is the GameTrackPoint array. Publishes g_TrackPoints (points),
 * g_TrackPointCount (count) and g_TrackArcCenters (marker array right after the points), then
 * sums every point's segmentLength into the total track length g_TrackLength and
 * derives g_TrackSectionCount = (total >> 8) + 1.
 */
void InstallTrackPoints(TrackPointTable *trackData) {
    s32 i;

    g_TrackPointCount = trackData->count;
    g_TrackPoints = trackData->points;
    g_TrackLength = 0;
    g_TrackArcCenters = (GameTrackArcCenter *)&g_TrackPoints[g_TrackPointCount];
    for (i = 0; i < g_TrackPointCount; i++) {
        g_TrackLength += (s16)g_TrackPoints[i % g_TrackPointCount].segmentLength;
    }
    g_TrackSectionCount = (g_TrackLength >> 8) + 1;
}
