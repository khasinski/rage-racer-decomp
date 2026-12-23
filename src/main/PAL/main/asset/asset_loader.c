/*
 * The disc asset loader: open RAGE.BIN, read a numbered asset into the load
 * buffer, and hand out its sub-blocks. SetTrackCameraTable looks like track
 * code from its name but is part of this: it installs sub-block 0 of the
 * loaded .2ND track pack as the TrackRenderTable base, and its only callers
 * are load_track_data_assets.c and race_assets.c. That name is why this unit
 * sat in track/ until 2026-08-03.
 */
#include "common.h"
#include <stdio.h>
#include "game/state.h"
#include "game/asset.h"
#include "game/render_internal.h"
#include "psyq/cd.h"
#include "game/car.h"
#include "game/render.h"
#include "psyq/gpu.h"

#ifdef VERSION_DEMO
#define RAGE_BIN_PATH "\\RAGE\\RAGE.BIN;1"
#else
#define RAGE_BIN_PATH "\\RAGE.BIN;1"
#endif

u8 g_CarModelBaseIndex[] = { 0, 4, 7, 9, 14, 18, 21, 23, 26, 28, 29, 30, 31, 0, 0, 0 };

u8 g_CarModelUnlockBase[] = { 1, 2, 3, 0, 1, 2, 3, 2, 3, 4, 5, 5, 5, 0, 0, 0 };

Rect g_CarImageRect = { 704, 0, 64, 256 };

char *g_AssetPaths[] = {
    "\\DATA\\LOGO.TMS",
    "\\DATA\\TITLE.TMS",
    "\\DATA\\RG3.VH",
    "\\DATA\\RG3.VB",
    "\\DATA\\RES.DAT",
    "\\DATA\\CAR.TMS",
#if !defined(VERSION_DEMO)
    "\\DATA\\SAVE.TMS",
#else
    "\\DATA\\DUMMY.BIN",
#endif
    "\\..\\PACK\\SELBGM.BIN",
    "\\..\\PACK\\SELECT.BIN",
#if !defined(VERSION_DEMO)
    "\\..\\PACK\\OPTION.BIN",
    "\\..\\PACK\\CAR_00.1ST",
    "\\..\\PACK\\CAR_00.2ND",
    "\\..\\PACK\\CAR_01.1ST",
    "\\..\\PACK\\CAR_01.2ND",
    "\\..\\PACK\\CAR_02.1ST",
    "\\..\\PACK\\CAR_02.2ND",
    "\\..\\PACK\\CAR_03.1ST",
    "\\..\\PACK\\CAR_03.2ND",
    "\\..\\PACK\\CAR_10.1ST",
    "\\..\\PACK\\CAR_10.2ND",
    "\\..\\PACK\\CAR_11.1ST",
    "\\..\\PACK\\CAR_11.2ND",
    "\\..\\PACK\\CAR_12.1ST",
    "\\..\\PACK\\CAR_12.2ND",
    "\\..\\PACK\\CAR_20.1ST",
    "\\..\\PACK\\CAR_20.2ND",
    "\\..\\PACK\\CAR_21.1ST",
    "\\..\\PACK\\CAR_21.2ND",
    "\\..\\PACK\\CAR_30.1ST",
    "\\..\\PACK\\CAR_30.2ND",
    "\\..\\PACK\\CAR_31.1ST",
    "\\..\\PACK\\CAR_31.2ND",
#else
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
#endif
    "\\..\\PACK\\CAR_32.1ST",
    "\\..\\PACK\\CAR_32.2ND",
#if !defined(VERSION_DEMO)
    "\\..\\PACK\\CAR_33.1ST",
    "\\..\\PACK\\CAR_33.2ND",
    "\\..\\PACK\\CAR_34.1ST",
    "\\..\\PACK\\CAR_34.2ND",
    "\\..\\PACK\\CAR_40.1ST",
    "\\..\\PACK\\CAR_40.2ND",
    "\\..\\PACK\\CAR_41.1ST",
    "\\..\\PACK\\CAR_41.2ND",
    "\\..\\PACK\\CAR_42.1ST",
    "\\..\\PACK\\CAR_42.2ND",
    "\\..\\PACK\\CAR_43.1ST",
    "\\..\\PACK\\CAR_43.2ND",
    "\\..\\PACK\\CAR_50.1ST",
    "\\..\\PACK\\CAR_50.2ND",
    "\\..\\PACK\\CAR_51.1ST",
    "\\..\\PACK\\CAR_51.2ND",
    "\\..\\PACK\\CAR_52.1ST",
    "\\..\\PACK\\CAR_52.2ND",
    "\\..\\PACK\\CAR_60.1ST",
    "\\..\\PACK\\CAR_60.2ND",
    "\\..\\PACK\\CAR_61.1ST",
    "\\..\\PACK\\CAR_61.2ND",
    "\\..\\PACK\\CAR_70.1ST",
    "\\..\\PACK\\CAR_70.2ND",
    "\\..\\PACK\\CAR_71.1ST",
    "\\..\\PACK\\CAR_71.2ND",
    "\\..\\PACK\\CAR_72.1ST",
    "\\..\\PACK\\CAR_72.2ND",
    "\\..\\PACK\\CAR_80.1ST",
    "\\..\\PACK\\CAR_80.2ND",
    "\\..\\PACK\\CAR_81.1ST",
    "\\..\\PACK\\CAR_81.2ND",
    "\\..\\PACK\\CAR_90.1ST",
    "\\..\\PACK\\CAR_90.2ND",
    "\\..\\PACK\\CAR_A0.1ST",
    "\\..\\PACK\\CAR_A0.2ND",
    "\\..\\PACK\\CAR_B0.1ST",
    "\\..\\PACK\\CAR_B0.2ND",
    "\\..\\PACK\\CAR_C0.1ST",
    "\\..\\PACK\\CAR_C0.2ND",
    "\\DATA\\GP0.TMS",
    "\\DATA\\GP1.TMS",
#else
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
#endif
    "\\DATA\\GP2.TMS",
#if !defined(VERSION_DEMO)
    "\\DATA\\GP3.TMS",
    "\\DATA\\GP4.TMS",
    "\\DATA\\GP10.TMS",
    "\\DATA\\GP5.TMS",
    "\\DATA\\GP6.TMS",
    "\\DATA\\GP7.TMS",
    "\\DATA\\GP8.TMS",
    "\\DATA\\GP9.TMS",
    "\\DATA\\GP11.TMS",
#else
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
#endif
    "\\..\\PACK\\VOICE.BIN",
#if !defined(VERSION_DEMO)
    "\\..\\PACK\\BIG1.1ST",
    "\\..\\PACK\\BIG1.2ND",
    "\\..\\PACK\\MID1.1ST",
    "\\..\\PACK\\MID1.2ND",
    "\\..\\PACK\\HI1.1ST",
    "\\..\\PACK\\HI1.2ND",
    "\\..\\PACK\\OVAL1.1ST",
    "\\..\\PACK\\OVAL1.2ND",
    "\\..\\PACK\\BIG2.1ST",
    "\\..\\PACK\\BIG2.2ND",
    "\\..\\PACK\\MID2.1ST",
    "\\..\\PACK\\MID2.2ND",
    "\\..\\PACK\\HI2.1ST",
    "\\..\\PACK\\HI2.2ND",
    "\\..\\PACK\\OVAL2.1ST",
    "\\..\\PACK\\OVAL2.2ND",
#else
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
#endif
    "\\..\\PACK\\BIG3.1ST",
    "\\..\\PACK\\BIG3.2ND",
#if !defined(VERSION_DEMO)
    "\\..\\PACK\\MID3.1ST",
    "\\..\\PACK\\MID3.2ND",
    "\\..\\PACK\\HI3.1ST",
    "\\..\\PACK\\HI3.2ND",
    "\\..\\PACK\\OVAL3.1ST",
    "\\..\\PACK\\OVAL3.2ND",
    "\\..\\PACK\\BIG4.1ST",
    "\\..\\PACK\\BIG4.2ND",
    "\\..\\PACK\\MID4.1ST",
    "\\..\\PACK\\MID4.2ND",
    "\\..\\PACK\\HI4.1ST",
    "\\..\\PACK\\HI4.2ND",
    "\\..\\PACK\\OVAL4.1ST",
    "\\..\\PACK\\OVAL4.2ND",
    "\\..\\PACK\\BIG5.1ST",
    "\\..\\PACK\\BIG5.2ND",
    "\\..\\PACK\\MID5.1ST",
    "\\..\\PACK\\MID5.2ND",
    "\\..\\PACK\\HI5.1ST",
    "\\..\\PACK\\HI5.2ND",
    "\\..\\PACK\\OVAL5.1ST",
    "\\..\\PACK\\OVAL5.2ND",
    "\\..\\PACK\\BIG6.1ST",
    "\\..\\PACK\\BIG6.2ND",
    "\\..\\PACK\\MID6.1ST",
    "\\..\\PACK\\MID6.2ND",
    "\\..\\PACK\\HI6.1ST",
    "\\..\\PACK\\HI6.2ND",
    "\\..\\PACK\\OVAL6.1ST",
    "\\..\\PACK\\OVAL6.2ND",
#else
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
    "\\DATA\\DUMMY.BIN",
#endif
};

GameCdLoadEntry g_StreamCdEntries[] = {
#if defined(VERSION_PAL)
    { { 0 }, 1800 },
    { { 0x2F10 }, 150 },
    { { 0x353D }, 150 },
    { { 0x3B6A }, 150 },
    { { 0x4197 }, 150 },
    { { 0x47C4 }, 150 },
    { { 0x4DF1 }, 150 },
    { { 0x541E }, 150 },
    { { 0x5A4B }, 150 },
    { { 0x6078 }, 150 },
    { { 0x66A5 }, 1500 },
#elif !defined(VERSION_PAL) && !defined(VERSION_JAP10)
    { { 0 }, 2160 },
    { { 0x2F17 }, 300 },
    { { 0x3540 }, 300 },
    { { 0x3B69 }, 300 },
    { { 0x4192 }, 300 },
    { { 0x47BB }, 300 },
    { { 0x4DE4 }, 300 },
    { { 0x540D }, 300 },
    { { 0x5A36 }, 300 },
    { { 0x605F }, 300 },
    { { 0x6688 }, 1500 },
#else
    { { 0 }, 2160 },
    { { 0x2F17 }, 300 },
    { { 0x3549 }, 300 },
    { { 0x3B7B }, 300 },
    { { 0x41AD }, 300 },
    { { 0x47DF }, 300 },
    { { 0x4E11 }, 300 },
    { { 0x5443 }, 300 },
    { { 0x5A75 }, 300 },
    { { 0x60A7 }, 300 },
    { { 0x66D9 }, 1499 },
#endif
};

s16 g_CdLoadPhase = 0;

AssetRequestType g_AssetRequestType = 0;

Rect g_TrackTextureRowRect = { 576, 0, 448, 1 };

Rect g_TrackTextureRect = { 576, 256, 448, 256 };

Rect g_TeamLogoClutLoadRect = { 80, 485, 16, 1 };

GpuRectPacked g_TeamLogoClutMoveRect = { 0xEC03F0, 16, 1 };


void SetTrackCameraTable(void *table) {
    g_TrackRenderTable = table;
}

void ResetAssetLoader(void) {
    if (g_CdLoadPhase == 4) {
        CdReadBreak();
    }

    g_CdLoadPhase = 0;
    g_AssetLoadState = 0;
    g_AssetRequestType = ASSET_REQUEST_IDLE;
}

s32 EnableCdAudioMode(void) {
    u8 value;

    if (CdSync(1, 0) == 0) {
        return 0;
    }

    value = 7;
    return CdControl(0xE, &value, 0);
}

s32 LoadAsset(s32 assetIndex, void *dst) {
    s32 result;
    s32 size;

    switch (g_CdLoadPhase) {
    case 0:
        printf("Now Loading [%s]->[0x%08x] ... ", g_AssetPaths[assetIndex], dst);
        if (CdSync(1, 0) != 0) {
            g_CdLoadPhase = 1;
        }
        return 0;

    case 1:
        CdControlF(2, &g_AssetCdEntries[assetIndex]);
        g_CdLoadPhase = 2;
        return 0;

    case 2:
        if (CdSync(1, 0) != 0) {
            g_CdLoadPhase = 3;
        }
        return 0;

    case 3:
        if (CdRead((g_AssetCdEntries[assetIndex].size + CD_SECTOR_MASK) >> 11, dst, CdlModeSpeed) != 0) {
            g_CdLoadPhase = 4;
        }
        return 0;

    case 4:
        result = CdReadSync(1, 0);
        if (result == 0) {
            g_CdLoadPhase = 5;
            return 0;
        }
        if (result == -1) {
            g_CdLoadPhase = 6;
        }
        return 0;

    case 5:
        size = (g_AssetCdEntries[assetIndex].size >> 2) << 2;
        printf("read:%d\n", size);
        g_CdLoadPhase = 0;
        return size;

    case 6:
        printf("File read error:%s\n", g_AssetPaths[assetIndex], dst);
        g_CdLoadPhase = 0;
        break;
    }

    return 0;
}

void LoadAssetBlocking(s32 assetIndex, void *dst) {
    while (LoadAsset(assetIndex, dst) == 0) {
    }
}

void LoadDiscArchiveIndex(void) {
    CdlFILE file;
    s32 sectors;
    s32 base;
    s32 i;
    s32 status;
    s32 *src;
    GameCdLoadEntry *dst;
    GameCdLoadEntry *stream;

    printf("Now Loading [%s]->[0x%08x] ... ", RAGE_BIN_PATH, g_LoadBuffer);
    if (DsSearchFile(&file, RAGE_BIN_PATH) == 0) {
        printf("File not found: %s\n", RAGE_BIN_PATH);
    }

    sectors = 1;
    do {
        CdControl(2, &file.pos, 0);
        CdRead(sectors, g_LoadBuffer, CdlModeSpeed);
        do {
            status = CdReadSync(1, 0);
        } while (status > 0);
    } while (status != 0);

    printf("read:%dsector\n", sectors);
    base = CdPosToInt_Local(&file.pos);
    src = g_LoadBuffer;
    dst = g_AssetCdEntries;
    for (i = 0; i < 135; i++) {
        CdIntToPos(base + *src, &dst->position.location);
        dst->size = src[1];
        src += 2;
        dst++;
    }

    printf("Now Searching [%s] ... ", "\\RAGE.STR;1");
    if (DsSearchFile(&file, "\\RAGE.STR;1") == 0) {
        printf("File not found: %s\n", "\\RAGE.STR;1");
    } else {
        printf("Search ok!\n");
    }

    base = CdPosToInt_Local(&file.pos);
    stream = g_StreamCdEntries;
    for (i = 0; i < 11; i++) {
        CdIntToPos(base + stream->position.sectorOffset,
                   &stream->position.location);
        stream++;
    }
}

void InitAssetSystem(void) {
    void *ptr;

    LoadDiscArchiveIndex();
    ptr = &g_LoadBuffer;
    LoadAssetBlocking(0, ptr);
    UploadImageAsset(ptr);
}

s32 RequestBootAssets(void) {
    if (g_AssetLoadState != 0) {
        return 1;
    }

    if (g_AssetRequestType == ASSET_REQUEST_BOOT) {
        g_AssetRequestType = ASSET_REQUEST_IDLE;
        return 0;
    }

    g_AssetRequestType = ASSET_REQUEST_BOOT;
    g_AssetLoadState = 1;
    return 1;
}
