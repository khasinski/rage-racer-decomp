#include "common.h"
#include "game/cd.h"
#include "game/cd_internal.h"
#include "psyq/cd.h"

/* CD-DA tracks 2 to 17 hold the music; track 1 is the data track. */
#define CD_FIRST_MUSIC_TRACK 2
#define CD_TRACK_COUNT 18

void SetCdMixPreset(s32 preset) {
    g_CdMixPreset = preset;
    SetCdVolume(g_CdVolume);
}

void BuildCdTrackTable(void) {
    s32 i;

    g_CdTocEntryCount = CdGetToc(g_CdTrackLocs);
    for (i = 1; i <= g_CdTocEntryCount; i++) {
        CdIntToPos(CdPosToInt_Local(&g_CdTrackLocs[i]) + 60, &g_CdTrackLocs[i]);
    }

#if !defined(VERSION_DEMO)
    for (i = CD_FIRST_MUSIC_TRACK; i < CD_TRACK_COUNT; i++) {
        if (DsSearchFile(&g_CdSearchFile, g_CdAudioFileNames[i]) == 0) {
            break;
        }
        g_CdTrackLocs[i] = g_CdSearchFile.pos;
    }
    g_CdTocEntryCount = CD_TRACK_COUNT - CD_FIRST_MUSIC_TRACK;
#endif
}
