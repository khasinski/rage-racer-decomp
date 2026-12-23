#include "common.h"
#include "game/car.h"
#include "game/race.h"
#include "game/memcard.h"
#include "game/menu.h"
#include "game/input_internal.h"
#include "game/save_internal.h"

void StoreSaveStateBlock(GameSaveBlock *block) {
    s32 i;
    s32 j;
    s32 k;
    u32 checksum;
    u16 *halfwords;

    block->padMappingIndex = g_PadMappingIndex;
    block->negconMappingIndex = g_NegconMappingIndex;
    block->negconSteerNeutral = g_NegconSteerNeutral;
    block->negconSteerPlay = g_NegconSteerPlay;
    block->negconNeutralI = g_NegconNeutral[0];
    block->negconNeutralII = g_NegconNeutral[1];
    block->negconNeutralL = g_NegconNeutral[2];
    block->negconMaxTwist = g_NegconMaxTwist;
    block->grandPrixProgress.course = g_GrandPrixSave.course;
    block->grandPrixProgress.carIndex = g_GrandPrixSave.carIndex;
    block->grandPrixProgress.classIndex = g_GrandPrixSave.classIndex;
    block->grandPrixProgress.maxClassReached = g_GrandPrixSave.maxClassReached;
    block->grandPrixProgress.money = g_GrandPrixSave.money.value;
    block->extraGrandPrixProgress.course = g_ExtraGrandPrixSave.course;
    block->extraGrandPrixProgress.carIndex = g_ExtraGrandPrixSave.carIndex;
    block->extraGrandPrixProgress.classIndex = g_ExtraGrandPrixSave.classIndex;
    block->extraGrandPrixProgress.maxClassReached = g_ExtraGrandPrixSave.maxClassReached;
    block->extraGrandPrixProgress.money = g_ExtraGrandPrixSave.money.value;
    block->timeAttackProgress.course = g_TimeAttackSave.course;
    block->timeAttackProgress.carIndex = g_TimeAttackSave.carIndex;
    block->timeAttackProgress.classIndex = g_TimeAttackSave.classIndex;
    block->timeAttackProgress.maxClassReached = g_TimeAttackSave.maxClassReached;
    block->timeAttackProgress.money = g_TimeAttackSave.money.value;
    block->bgmSelection = g_BgmSelection;
    block->advancedUnlocked = g_AdvancedSeriesUnlocked;
    block->maxClassReached[0] = g_MaxClassReached[0];
    block->maxClassReached[1] = g_MaxClassReached[1];

    for (i = 0; i < 13; i++) {
        block->carSetup[0][i].modelVariant = g_GrandPrixCars[i].modelVariant;
        block->carSetup[0][i].tireCompound = g_GrandPrixCars[i].tireCompound;
        block->carSetup[0][i].transmission = g_GrandPrixCars[i].transmission;
        block->carSetup[0][i].paintColor1 = g_GrandPrixCars[i].paintColor1;
        block->carSetup[0][i].paintColor2 = g_GrandPrixCars[i].paintColor2;
        block->carSetup[0][i].enabled = g_GrandPrixCars[i].enabled;
        block->carSetup[1][i].modelVariant = g_ExtraGrandPrixCars[i].modelVariant;
        block->carSetup[1][i].tireCompound = g_ExtraGrandPrixCars[i].tireCompound;
        block->carSetup[1][i].transmission = g_ExtraGrandPrixCars[i].transmission;
        block->carSetup[1][i].paintColor1 = g_ExtraGrandPrixCars[i].paintColor1;
        block->carSetup[1][i].paintColor2 = g_ExtraGrandPrixCars[i].paintColor2;
        block->carSetup[1][i].enabled = g_ExtraGrandPrixCars[i].enabled;
        block->carSetup[2][i].modelVariant = g_TimeAttackCars[i].modelVariant;
        block->carSetup[2][i].tireCompound = g_TimeAttackCars[i].tireCompound;
        block->carSetup[2][i].transmission = g_TimeAttackCars[i].transmission;
        block->carSetup[2][i].paintColor1 = g_TimeAttackCars[i].paintColor1;
        block->carSetup[2][i].paintColor2 = g_TimeAttackCars[i].paintColor2;
        block->carSetup[2][i].enabled = g_TimeAttackCars[i].enabled;
    }

    for (i = 0; i < 11; i++) {
        block->classRecords[i].grade = g_ClassRecords[i].place;
        block->classRecords[i].clears = g_ClassRecords[i].clears;
    }

    for (i = 0; i < 0x10; i++) {
        block->teamLogoClut[i] = g_TeamLogoClut[i];
    }

    for (i = 0; i < 0x400; i++) {
        block->teamLogoCanvas[i] = g_TeamLogoCanvas.halfwords[i];
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 2; k++) {
                block->bestLapTimes[i][j][k] = g_BestLapTimes[i][j][k];
                block->bestTotalTimes[i][j][k] = g_BestTotalTimes[i][j][k];
            }
        }
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 5; k++) {
                block->rankingRecords[i][j][k] = g_RankingRecords[i][j][k];
                block->timeRecords[i][j][k] = g_TimeRecords[i][j][k];
            }
        }
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 3; k++) {
                block->bestSectorTimes[i][j][k] = g_BestSectorTimes[i][j][k];
            }
        }
    }

    i = 0;
    checksum = 0;
    block->bgmVolume = g_BgmVolumeSetting;
    block->sfxVolume = g_SfxVolumeSetting;
    block->monoOutput = g_MonoOutput;
    memcpy(block->grandPrixCourseProgress, &g_GrandPrixCourseProgress, 8);
    memcpy(block->extraGrandPrixCourseProgress, &g_ExtraGrandPrixCourseProgress, 8);

    halfwords = (u16 *)block;
    for (; (u32)i < 0x7FE; i++) {
        checksum += *halfwords++;
    }
    checksum = ~checksum;
    block->checksum = checksum;
}
