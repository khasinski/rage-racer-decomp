#include "common.h"
#include <stdio.h>
#include "game/screens.h"
#include "game/race.h"
#include "game/render.h"
#include "game/save_internal.h"
#include "game/records_internal.h"

void InitRecordTables(void) {
    s32 series;
    s32 course;
    s32 i;
    s32 slot;
    s32 repeat;

    for (series = 0; series < 2; series++) {
        for (course = 0; course < 4; course++) {
            for (slot = 0; slot < 2; slot++) {
                for (repeat = 0; repeat < 4; repeat++) {
                    g_BestLapTimes[series][course][slot] = g_DefaultLapTimes[series][course];
                    g_BestTotalTimes[series][course][slot] = g_DefaultTotalTimes[series][course];
                }
            }
        }
    }

    for (series = 0; series < 2; series++) {
        for (course = 0; course < 4; course++) {
            for (i = 0; i < 5; i++) {
                ((s32 *)g_RankingRecords[series][course][i].driverName)[0] = ((s32 *)g_DefaultRecordRows[i].driverName)[0];
                ((s32 *)g_RankingRecords[series][course][i].driverName)[1] = ((s32 *)g_DefaultRecordRows[i].driverName)[1];
                ((s32 *)g_TimeRecords[series][course][i].driverName)[0] = ((s32 *)g_DefaultRecordRows[i].driverName)[0];
                ((s32 *)g_TimeRecords[series][course][i].driverName)[1] = ((s32 *)g_DefaultRecordRows[i].driverName)[1];
                g_RankingRecords[series][course][i].raceTime = g_DefaultLapTimes[series][course] + i * 2000;
                g_TimeRecords[series][course][i].raceTime = g_DefaultTotalTimes[series][course] + i * 10000;
                g_RankingRecords[series][course][i].carIndex = g_DefaultRecordRows[i].carIndex;
                g_TimeRecords[series][course][i].carIndex = g_DefaultRecordRows[i].carIndex;
            }
        }
    }

    for (series = 0; series < 2; series++) {
        for (course = 0; course < 4; course++) {
            for (i = 0; i < 3; i++) {
                g_BestSectorTimes[series][course][i] = g_DefaultLapTimes[series][course];
            }
        }
    }
}

void *FormatLapTime(void *dst, s32 value) {
    s32 minutes = value / 60000;
    s32 ticks = value / 1000;
    s32 seconds = ticks - (minutes * 60);
    s32 fraction = value - (ticks * 1000);

    sprintf(dst, g_FmtLapTime, minutes, seconds, fraction);
    return dst;
}

void DrawCourseIntro(void) {
    DrawProportionalText(0x10, 0x1C, g_TextTimeAttack, 0x7812);
    DrawText8x8Trans(0x10, 0x39, g_TextCourseIn, 0x78CC);
    DrawResultScreen();
}
