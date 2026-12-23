#include "common.h"
#include <stdio.h>
#include "game/asset.h"
#include "game/track.h"
#include "game/track_internal.h"
#include "game/car.h"
#include "game/race.h"


void InstallResourceData(void *data) {
    printf(g_MsgResOk);
}
void SetCarSpec(GameCarSpec *spec) {
    g_CarSpec = spec;
}

/* The scenery and camera scripts are addressed relative to the offset table. */
void InstallTrackEventData(void *resourceData) {
    TrackEventData *eventData = resourceData;
    TrackEventOffsets *offsets = &eventData->offsets;

    g_TrackEventData = eventData;
    g_FlybySceneryData = ResolveAssetAddress(offsets, offsets->flybyScenery);
    g_RouteSceneryData = ResolveAssetAddress(offsets, offsets->routeScenery);
    g_RaceIntroCameraScript = ResolveAssetAddress(offsets, offsets->raceIntroCamera);
    g_PathSceneryPosData = ResolveAssetAddress(offsets, offsets->pathSceneryPosition);
    g_PathSceneryRotData = ResolveAssetAddress(offsets, offsets->pathSceneryRotation);
    printf(g_MsgEventOk);
}
