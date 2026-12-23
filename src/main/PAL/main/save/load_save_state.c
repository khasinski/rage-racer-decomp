#include "common.h"
#include "game/car.h"
#include "game/memcard.h"
#include "game/race.h"
#include "game/menu.h"
#include "psyq/gpu.h"
#include "game/input_internal.h"
#include "game/save_internal.h"

s32 LoadSaveStateBlock(GameSaveBlock *block) {
    s32 i;
    s32 j;
    s32 k;
    u32 checksum = 0;
    u16 *halfwords;

    halfwords = (u16 *)block;
    for (checksum = i = 0; (u32)i < 0x7FE; i++) {
        checksum += halfwords[i];
    }
    printf(g_MsgSaveChecksumOk);
    checksum = ~checksum;
    printf(g_FmtSaveChecksum, block->checksum, checksum);
    if (block->checksum != checksum) {
        return 0;
    }

    g_PadMappingIndex = block->padMappingIndex;
    g_NegconMappingIndex = block->negconMappingIndex;
    g_NegconSteerNeutral = block->negconSteerNeutral;
    g_NegconSteerPlay = block->negconSteerPlay;
    g_NegconNeutral[0] = block->negconNeutralI;
    g_NegconNeutral[1] = block->negconNeutralII;
    g_NegconNeutral[2] = block->negconNeutralL;
    g_NegconMaxTwist = block->negconMaxTwist;
    g_GrandPrixSave.course = block->grandPrixProgress.course;
    g_GrandPrixSave.carIndex = block->grandPrixProgress.carIndex;
    g_GrandPrixSave.classIndex = block->grandPrixProgress.classIndex;
    g_GrandPrixSave.maxClassReached = block->grandPrixProgress.maxClassReached;
    g_GrandPrixSave.money.value = block->grandPrixProgress.money;
    g_ExtraGrandPrixSave.course = block->extraGrandPrixProgress.course;
    g_ExtraGrandPrixSave.carIndex = block->extraGrandPrixProgress.carIndex;
    g_ExtraGrandPrixSave.classIndex = block->extraGrandPrixProgress.classIndex;
    g_ExtraGrandPrixSave.maxClassReached = block->extraGrandPrixProgress.maxClassReached;
    g_ExtraGrandPrixSave.money.value = block->extraGrandPrixProgress.money;
    g_TimeAttackSave.course = block->timeAttackProgress.course;
    g_TimeAttackSave.carIndex = block->timeAttackProgress.carIndex;
    g_TimeAttackSave.classIndex = block->timeAttackProgress.classIndex;
    g_TimeAttackSave.maxClassReached = block->timeAttackProgress.maxClassReached;
    g_TimeAttackSave.money.value = block->timeAttackProgress.money;
    g_BgmSelection = block->bgmSelection;
    g_AdvancedSeriesUnlocked = block->advancedUnlocked;
    g_MaxClassReached[0] = block->maxClassReached[0];
    g_MaxClassReached[1] = block->maxClassReached[1];

    for (i = 0; i < 13; i++) {
        g_GrandPrixCars[i].modelVariant = block->carSetup[0][i].modelVariant;
        g_GrandPrixCars[i].tireCompound = block->carSetup[0][i].tireCompound;
        g_GrandPrixCars[i].transmission = block->carSetup[0][i].transmission;
        g_GrandPrixCars[i].paintColor1 = block->carSetup[0][i].paintColor1;
        g_GrandPrixCars[i].paintColor2 = block->carSetup[0][i].paintColor2;
        g_GrandPrixCars[i].enabled = block->carSetup[0][i].enabled;
        g_ExtraGrandPrixCars[i].modelVariant = block->carSetup[1][i].modelVariant;
        g_ExtraGrandPrixCars[i].tireCompound = block->carSetup[1][i].tireCompound;
        g_ExtraGrandPrixCars[i].transmission = block->carSetup[1][i].transmission;
        g_ExtraGrandPrixCars[i].paintColor1 = block->carSetup[1][i].paintColor1;
        g_ExtraGrandPrixCars[i].paintColor2 = block->carSetup[1][i].paintColor2;
        g_ExtraGrandPrixCars[i].enabled = block->carSetup[1][i].enabled;
        g_TimeAttackCars[i].modelVariant = block->carSetup[2][i].modelVariant;
        g_TimeAttackCars[i].tireCompound = block->carSetup[2][i].tireCompound;
        g_TimeAttackCars[i].transmission = block->carSetup[2][i].transmission;
        g_TimeAttackCars[i].paintColor1 = block->carSetup[2][i].paintColor1;
        g_TimeAttackCars[i].paintColor2 = block->carSetup[2][i].paintColor2;
        g_TimeAttackCars[i].enabled = block->carSetup[2][i].enabled;
    }

    for (i = 0; i < 11; i++) {
        g_ClassRecords[i].place = block->classRecords[i].grade;
        g_ClassRecords[i].clears = block->classRecords[i].clears;
    }

    for (i = 0; i < 0x10; i++) {
        g_TeamLogoClut[i] = block->teamLogoClut[i];
    }

    for (i = 0; i < 0x400; i++) {
        g_TeamLogoCanvas.halfwords[i] = block->teamLogoCanvas[i];
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            g_BestLapTimes[i][j][0] = block->bestLapTimes[i][j][0];
            g_BestTotalTimes[i][j][0] = block->bestTotalTimes[i][j][0];
        }
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 5; k++) {
                g_RankingRecords[i][j][k] = block->rankingRecords[i][j][k];
                g_TimeRecords[i][j][k] = block->timeRecords[i][j][k];
            }
        }
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 3; k++) {
                g_BestSectorTimes[i][j][k] = block->bestSectorTimes[i][j][k];
            }
        }
    }

    g_BgmVolumeSetting = block->bgmVolume;
    g_BgmVolumeSetting = g_BgmVolumeSetting < 0 ? 0 : g_BgmVolumeSetting > 0xF ? 0xF : g_BgmVolumeSetting;
    g_SfxVolumeSetting = block->sfxVolume;
    g_SfxVolumeSetting = g_SfxVolumeSetting < 0 ? 0 : g_SfxVolumeSetting > 0xF ? 0xF : g_SfxVolumeSetting;
    g_MonoOutput = block->monoOutput;
    if (g_MonoOutput != 0) {
        g_MonoOutput = 1;
    }

    /* g_GrandPrixCourseProgress / g_ExtraGrandPrixCourseProgress unaligned copies */
    memcpy(&g_GrandPrixCourseProgress, block->grandPrixCourseProgress, 8);
    memcpy(&g_ExtraGrandPrixCourseProgress, block->extraGrandPrixCourseProgress, 8);

    LoadPadButtonMapping(g_PadMappingIndex, g_NegconMappingIndex);
    ApplyAudioSettings();
    LoadImage(&g_TeamLogoRect.rect, &g_TeamLogoCanvas);
    LoadImage(&g_TeamLogoClutRect, g_TeamLogoClut);
    return 1;
}
