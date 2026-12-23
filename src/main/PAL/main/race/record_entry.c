#include "common.h"
#include <stdio.h>
#include "game/prim.h"
#include "game/audio.h"
#include "game/car.h"
#include "game/player_car_internal.h"
#include "game/cd.h"
#include "game/menu.h"
#include "game/race.h"
#include "game/records_internal.h"
#include "game/race_internal.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/screens.h"
#include "game/state.h"
#include "psyq/gpu.h"

s32 g_DefaultLapTimes[2][4] = { { 100765, 146765, 145765, 35765 }, { 97765, 135765, 128765, 35765 } };

s32 g_DefaultTotalTimes[2][4] = { { 310765, 448765, 445765, 220765 }, { 301765, 415765, 394765, 220765 } };

DefaultRecord g_DefaultRecordRows[5] = {
    { { 82, 65, 71, 69, 32, 32, 0, 0 }, 0, 0 },
    { { 82, 65, 67, 69, 82, 32, 0, 0 }, 3, 0 },
    { { 78, 65, 77, 67, 79, 32, 0, 0 }, 4, 0 },
    { { 82, 73, 68, 71, 69, 32, 0, 0 }, 7, 0 },
    { { 82, 65, 67, 69, 82, 32, 0, 0 }, 3, 0 },
};

u8 *g_PlaceSuffixNames[] = { "1ST", "2ND", "3RD", "4TH", "5TH" };

char *g_CarNames[] = {
#if !defined(VERSION_JAPAN)
       "ERRISO",   "ABEILLE",    "PEGASE", "ESPERANZA",
      "ACCERON",   "BAYONET",    "HIJACK",  "FATALITA",
      "ISTANTE",  "GHEPARDO",  "VAINQURE",  "BULSHADE",
     "SQUALDON",
#else
     "ALOUETTE",   "ABEILLE",    "PEGASE", "ESPERANZA",
     "INSTINCT",   "BAYONET",    "HIJACK",  "FATALITA",
      "ISTANTE",  "GHEPARDO",  "VICTOIRE",   "TEMPEST",
      "DRAGONE",
#endif
};

char *g_CarClassNames[] = {
         "AGE",      "AGE",      "AGE",    "GNADE",
      "LIZARD",   "LIZARD",   "LIZARD", "ASSOLUTE",
    "ASSOLUTE", "ASSOLUTE",      "AGE",   "LIZARD",
    "ASSOLUTE",
};

void DrawRankingPanel(s32 slideX) {
    char text[48];
    s32 n;
    s32 i;
    s32 x;
    s32 value;
    s32 color;
    s32 carY;
    s32 nameY;
    s32 left;
    s32 rowX;

    DrawProportionalText(slideX + 0x10, 0x4C, "hfgi", 0x7852);
    text[1] = '/';
    n = 6;
    if (g_CourseIndex != 3) {
        n = 3;
    }
    for (i = 0; i < n; i++) {
        rowX = i / 2 * 0x60;
        left = slideX + 0x14;
        x = rowX + left;
        value = i % 2 * 8 + 0x58;
        text[0] = i + '1';
        FormatLapTime(&text[2], g_PlayerCar.lapTimes.table.milliseconds[i]);
        color = 0x78CC;
        if (g_BestLapIndex == i) {
            color = 0x780F;
        }
        DrawText8x8(x, value, text, color);
    }

    DrawProportionalText(slideX + 0x10, 0x6C, "hai", 0x7812);
    n = 0;
    carY = 0x82;
    nameY = 0x78;
    for (; n < 5; n++) {
        text[0] = g_PlaceSuffixNames[n][0];
        text[1] = g_PlaceSuffixNames[n][1];
        text[2] = g_PlaceSuffixNames[n][2];
        text[3] = '/';
        FormatLapTime(&text[4], g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][n].raceTime);
        value = g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][n].carIndex;
        sprintf(&text[12], "/%s/%s", &g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][n],
                g_CarClassNames[value]);
        color = 0x78CC;
        if (g_RankingInsertRow == n) {
            color = 0x780F;
        }
        DrawText8x8(slideX + 0x14, nameY, text, color);
        sprintf(text, "/%s", g_CarNames[value]);
        DrawText8x8(slideX + 0x2C, carY, text, color);
        nameY += 0x14;
        carY += 0x14;
    }
}

void DrawTimeRecordPanel(s32 slideX) {
    char text[48];
    s32 carY;
    s32 nameY;
    s32 row;
    s32 color;
    s32 carIndex;

    DrawProportionalText(slideX + 0x10, 0x4C, "hegi", 0x7852);

    text[0] = 0x54;
    text[1] = 0x2F;
    FormatLapTime(&text[2], g_RaceTotalTime);
    DrawText8x8(slideX + 0x14, 0x58, text, 0x78CC);

    DrawProportionalText(slideX + 0x10, 0x6C, "hai", 0x7812);

    row = 0;
    carY = 0x82;
    nameY = 0x78;
    for (; row < 5; row++) {
        text[0] = g_PlaceSuffixNames[row][0];
        text[1] = g_PlaceSuffixNames[row][1];
        text[2] = g_PlaceSuffixNames[row][2];
        text[3] = 0x2F;
        FormatLapTime(&text[4], g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][row].raceTime);

        carIndex = g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][row].carIndex;
        sprintf(&text[0xC], "/%s/%s",
                      &g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][row], g_CarClassNames[carIndex]);

        color = 0x78CC;
        if (g_TimeRecordInsertRow == row) {
            color = 0x780F;
        }
        DrawText8x8(slideX + 0x14, nameY, text, color);

        sprintf(text, "/%s", g_CarNames[carIndex]);

        DrawText8x8(slideX + 0x2C, carY, text, color);
        nameY += 0x14;
        carY += 0x14;
    }
}

void DrawNameEntryCursor(s32 charIndex, s32 row) {
    u8 **scratch;

    if (g_AnimTimer & 8) {
        scratch = &SCRATCH_PRIM_CURSOR_AS(u8);
        *scratch = AddTilePrim(
            g_DrawBuffer + 0xCC,
            *scratch,
            (charIndex * 8) + 0x7C,
            ((row * 5) << 2) + 0x7E,
            9,
            2,
            0xC0,
            0x48,
            0x48);
    }

}

void InsertRaceRecords(void) {
    s32 count;
    s32 i;
    s32 j;
    s32 best;

    count = 3;
    if (g_CourseIndex == 3) {
        count = 6;
    }

    best = 600000;
    for (i = 0; i < count; i++) {
        if (g_PlayerCar.lapTimes.table.milliseconds[i] < best) {
            best = g_PlayerCar.lapTimes.table.milliseconds[i];
            g_BestLapIndex = i;
        }
    }

    for (i = 0; i < 5; i++) {
        if (best < g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][i].raceTime) {
            for (j = 4; i < j; j--) {
                g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][j] = g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][j - 1];
            }
            g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][i].raceTime = best;
            for (j = 0; j < 6; j++) {
                g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][i].driverName[j] = 'A';
                g_RankingNameCodes[j] = 0xB;
            }
            g_RankingRecords[g_GrandPrixSeries][g_CourseIndex][i].carIndex = g_PlayerCarIndex;
            break;
        }
    }
    g_RankingInsertRow = i;

    for (i = 0; i < 5; i++) {
        if (g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][i].raceTime > g_RaceTotalTime) {
            for (j = 4; i < j; j--) {
                g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][j] = g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][j - 1];
            }
            g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][i].raceTime = g_RaceTotalTime;
            for (j = 0; j < 6; j++) {
                g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][i].driverName[j] = 'A';
                g_TimeRecordNameCodes[j] = 0xB;
            }
            g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][i].carIndex = g_PlayerCarIndex;
            break;
        }
    }
    g_TimeRecordInsertRow = i;
}

void EnterRecordEntry(void) {
    g_SceneTimer = 0x100;
    g_FrameSyncThreshold = 0x80;
    g_RecordEntryState = RECORD_ENTRY_STATE_FADE_IN;
    g_SceneId = 0x15;
    InsertRaceRecords();
}

void UpdateRecordEntry(void) {
    u8 *name;
    s32 i;

    g_AnimTimer++;

    switch (g_RecordEntryState) {
    case RECORD_ENTRY_STATE_FADE_IN:
        g_SceneTimer -= 8;
        DrawFullscreenFadeTile(g_SceneTimer, 0x49);
        if (g_SceneTimer == 0) {
            if (g_RankingInsertRow < 5 || g_TimeRecordInsertRow < 5) {
                RequestCdTrack(0xE);
                StartCdAudio();
            }
            if (g_RankingInsertRow < 5) {
                g_NameEntryChar = 0xB;
                g_NameEntryCursor = 0;
                g_RecordEntryState = RECORD_ENTRY_STATE_EDIT_LAP_NAME;
            } else {
                g_RecordEntryState = RECORD_ENTRY_STATE_WAIT_AFTER_LAP_NAME;
            }
        }
        DrawRankingPanel(0);
        break;

    case RECORD_ENTRY_STATE_EDIT_LAP_NAME: {
        s32 previous;
        u16 buttons;

        previous = g_NameEntryChar;
        if (g_PadPressedRepeat & PAD_LEFT) {
            g_NameEntryChar = previous - 1;
        } else if (g_PadPressedRepeat & PAD_RIGHT) {
            g_NameEntryChar = previous + 1;
        }
        g_NameEntryChar = (g_NameEntryChar + 42) % 42;
        if (previous != g_NameEntryChar) {
            PlaySoundCue(1);
        }

        g_RankingNameCodes[g_NameEntryCursor] = g_NameEntryChar;
        buttons = g_PadPressed;
        name = g_RankingNameCodes;
        if (buttons & 0x860) {
            PlaySoundCue(2);
            g_NameEntryCursor++;
            if (g_NameEntryCursor == 6) {
                g_RecordEntryState = RECORD_ENTRY_STATE_WAIT_AFTER_LAP_NAME;
                i = 0;
                if (g_TimeRecordInsertRow < 5) {
                    for (i = 0; i < 6; i++) {
                        g_TimeRecordNameCodes[i] = g_RankingNameCodes[i];
                        g_TimeRecords[g_GrandPrixSeries][g_CourseIndex][g_TimeRecordInsertRow].driverName[i] = NAME_CHARSET[g_TimeRecordNameCodes[i]];
                    }
                }
            }
            g_NameEntryChar = g_RankingNameCodes[g_NameEntryCursor];
        } else if ((buttons & 0x90) && g_NameEntryCursor > 0) {
            PlaySoundCue(3);
            g_NameEntryCursor--;
            g_NameEntryChar = name[g_NameEntryCursor];
        }

        if (g_RecordEntryState == RECORD_ENTRY_STATE_EDIT_LAP_NAME) {
            DrawNameEntryCursor(g_NameEntryCursor, g_RankingInsertRow);
        }
        i = 0;
        do {
            g_RankingRecords[g_GrandPrixSeries][g_CourseIndex]
                            [g_RankingInsertRow].driverName[i] =
                NAME_CHARSET[g_RankingNameCodes[i]];
            i++;
        } while (i < 6);
        DrawRankingPanel(0);
        break;
    }

    case RECORD_ENTRY_STATE_WAIT_AFTER_LAP_NAME:
        if (g_PadPressed & PAD_CONFIRM) {
            g_RecordEntryState = RECORD_ENTRY_STATE_SWITCH_TO_RACE_RECORD;
            g_RecordPanelSlide = 0;
        }
        DrawRankingPanel(0);
        break;

    case RECORD_ENTRY_STATE_SWITCH_TO_RACE_RECORD:
        g_RecordPanelSlide -= 8;
        DrawRankingPanel(g_RecordPanelSlide);
        DrawTimeRecordPanel(g_RecordPanelSlide + 0x140);
        if (g_RecordPanelSlide < -0x13F) {
            if (g_TimeRecordInsertRow < 5) {
                g_NameEntryCursor = 0;
                g_RecordEntryState = RECORD_ENTRY_STATE_EDIT_RACE_NAME;
                g_NameEntryChar = g_TimeRecordNameCodes[0];
            } else {
                g_RecordEntryState = RECORD_ENTRY_STATE_WAIT_TO_FINISH;
            }
        }
        break;

    case RECORD_ENTRY_STATE_EDIT_RACE_NAME: {
        s32 previous;
        u16 buttons;

        previous = g_NameEntryChar;
        if (g_PadPressedRepeat & PAD_LEFT) {
            g_NameEntryChar = previous - 1;
        } else if (g_PadPressedRepeat & PAD_RIGHT) {
            g_NameEntryChar = previous + 1;
        }
        g_NameEntryChar = (g_NameEntryChar + 42) % 42;
        if (previous != g_NameEntryChar) {
            PlaySoundCue(1);
        }

        g_TimeRecordNameCodes[g_NameEntryCursor] = g_NameEntryChar;
        buttons = g_PadPressed;
        name = g_TimeRecordNameCodes;
        if (buttons & 0x860) {
            PlaySoundCue(2);
            g_NameEntryCursor++;
            if (g_NameEntryCursor == 6) {
                g_RecordEntryState = RECORD_ENTRY_STATE_WAIT_TO_FINISH;
            }
            g_NameEntryChar = name[g_NameEntryCursor];
        } else if ((buttons & 0x90) && g_NameEntryCursor > 0) {
            PlaySoundCue(3);
            g_NameEntryCursor--;
            g_NameEntryChar = name[g_NameEntryCursor];
        }

        if (g_RecordEntryState == RECORD_ENTRY_STATE_EDIT_RACE_NAME) {
            DrawNameEntryCursor(g_NameEntryCursor, g_TimeRecordInsertRow);
        }
        i = 0;
        do {
            g_TimeRecords[g_GrandPrixSeries][g_CourseIndex]
                         [g_TimeRecordInsertRow].driverName[i] =
                NAME_CHARSET[g_TimeRecordNameCodes[i]];
            i++;
        } while (i < 6);
        DrawTimeRecordPanel(0);
        break;
    }

    case RECORD_ENTRY_STATE_WAIT_TO_FINISH:
        if (g_PadPressed & PAD_CONFIRM) {
            if (g_RankingInsertRow < 5 || g_TimeRecordInsertRow < 5) {
                StartCdVolumeFade(0x78);
                StartCdAudio();
            }
            g_RecordEntryState = RECORD_ENTRY_STATE_FADE_OUT;
            g_RecordPanelSlide = 0;
        }
        DrawTimeRecordPanel(0);
        break;

    case RECORD_ENTRY_STATE_FADE_OUT:
        g_SceneTimer += 2;
        DrawFullscreenFadeTile(g_SceneTimer, 0x49);
        {
            u32 sceneFrame = g_SceneTimer;
            if (sceneFrame >= 0x100) {
                RequestSelectBgmAssets();
                g_SceneId = 6;
            }
        }
        DrawTimeRecordPanel(0);
        break;
    }

    DrawCourseIntro();
}

void ReturnFromClassFmv(void) {
    CdSync(0, 0);
    CdControl(9, 0, 0);
    g_SceneId = 6;
    RequestSelectBgmAssets();
}

void ReturnFromEndingFmv(void) {
    CdSync(0, 0);
    CdControl(9, 0, 0);
    SetDispMask(0);
    SetupDisplay240(0, 0, 0);
    g_FrameSyncThreshold = 0x80;
    g_FadeStep = 4;
    g_FadeLevel = 0;
    g_SceneId = 0x22;
    g_SceneTimer = 0;
}
