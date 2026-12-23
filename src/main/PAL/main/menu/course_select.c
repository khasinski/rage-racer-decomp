#include "common.h"
#include "game/asset.h"
#include "game/audio.h"
#include "game/car.h"
#include "game/course_select_internal.h"
#include "game/menu.h"
#include "game/menu_scripts_internal.h"
#include "game/player_car_internal.h"
#include "game/save_internal.h"
#include "game/race.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "psyq/gpu.h"

const u8 g_NowLoadingText[] = "NOW LOADING";
/* Blinks the "NOW LOADING" string at g_NowLoadingText. */
void DrawNowLoadingText(void) {
    if (g_SceneTimer & 8) {
        DrawText8x8(0x74, 0xEC, g_NowLoadingText, 0x78CC);
    }
}


/* g_MenuScreenUpdate[0]: waits for the car-select assets, then opens screen 1. */
void EnterCourseSelectScreen(void) {
    DrawNowLoadingText();
    if (RequestCarSelectAssets() != 0) {
        return;
    }

    PlaySequence();
    g_MenuHandlerIndex = MENU_SCREEN_COURSE_SELECT;
    g_MenuScreen = MENU_SCREEN_COURSE_SELECT;
    DrawBrowseArrows(0, 0, 0, 0);

    g_UiScriptProgress = 0;
    g_MenuViewSpin = 8;
    g_PlayerCar.x = 0;
    g_PlayerCar.y = 0;
    g_PlayerCar.z = 0;
    g_PlayerCar.bodyPitch = 0;
    g_PlayerCar.bodyYaw = 0;
    g_PlayerCar.bodyRoll = 0;
    g_PlayerCar.trackProgress = 0;
    g_PlayerSteerAngle = 0;
    g_PlayerCarWheelAngle = 0;
    g_MenuViewAngleTarget = 500000;
    g_MenuViewAngle = 500000;
    g_MenuViewOffset = 250000;
    g_MenuViewOffsetTarget = 0;
    g_CourseCardSpin = 0x1F4000;
    g_CourseCardSpinTarget = 0;
    g_CourseCardPendingGrade = g_CourseProgress->bestPlace[g_CourseIndex & 3];

    if (g_CourseIndex >= 4) {
        g_TimeAttackPlateStep = 1;
    } else {
        g_TimeAttackPlateStep = -1;
    }

    LoadImage(&g_TeamLogoRect.rect, &g_TeamLogoCanvas);
    LoadImage(&g_TeamLogoClutRect, g_TeamLogoClut);
    UploadTeamNameTexture(g_TeamNameChars, g_TeamNameLength);
}

s32 DrawCourseSelectScreen(s32 step) {
    u8 unusedText[16]; /* never touched */
    u32 *ot = SCRATCH_OT_BASE_AS(u32) + 1;
    u8 fade;
    u16 slide;

    if (step == 0) {
        g_CourseSelectScrollValue = 0;
        return;
    }

    if (step > 0) {
        g_CourseSelectScrollValue += step;
        if (g_CourseSelectScrollValue >= 0x1FD) {
            g_CourseSelectScrollValue = 0x1FC;
        }
        slide = 0;
    } else {
        u32 deltaY;

        g_CourseSelectScrollValue += step;
        if (g_CourseSelectScrollValue < 0) {
            g_CourseSelectScrollValue = 0;
        }
        deltaY = 0x1FC - g_CourseSelectScrollValue;
        slide = (u16)(deltaY * deltaY / 2048);
    }

    if (g_MenuAltLayout != 0) {
        return g_CourseSelectScrollValue;
    }

    slide -= 0x28;
    fade = (u32)g_CourseSelectScrollValue / 4;

    if (g_GrandPrixMode != 0) {
        s16 headerWidth;
        s32 lineColor;

        if (g_SeriesSelection == 0) {
            switch (g_GrandPrixClass) {
            case 0:
                headerWidth = 0x24;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x24, 0x10, 0, 0x38,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 1:
                headerWidth = 0x20;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x20, 0x10, 0x24, 0x38,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 2:
                headerWidth = 0x28;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x28, 0x10, 0x44, 0x38,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 3:
                headerWidth = 0x30;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x30, 0x10, 0x6C, 0x38,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 4:
                headerWidth = 0x30;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x30, 0x10, 0x9C, 0x38,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            }
        } else {
            switch (g_GrandPrixClass) {
            case 0:
                headerWidth = 0x30;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x30, 0x10, 0xCC, 0x38,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 1:
                headerWidth = 0x40;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x40, 0x10, 0, 0x48,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 2:
                headerWidth = 0x3C;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x3C, 0x10, 0x40, 0x48,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 3:
                headerWidth = 0x28;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x28, 0x10, 0x7C, 0x48,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 4:
                headerWidth = 0x20;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x20, 0x10, 0xA4, 0x48,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            case 5:
                headerWidth = 0x28;
                DrawSprite(
                    ot, 0x50, 0xB0 - (s16)slide, 0x28, 0x10, 0xC4, 0x48,
                    fade, fade, fade, 0x244, 0, 1, 0x5B);
                break;
            }
        }

        DrawSprite(
            ot, headerWidth + 0x50, 0xB0 - (s16)slide, 0x10, 0x10, 0xEC, 0x48,
            fade, fade, fade, 0x244, 0, 1, 0x5B);

        {
            s32 y = 0x97 - (s16)slide;

            DrawSprite(
                ot, 0x50, y, 0x1A, 0x10, 0x60, 0xCC,
                fade, fade, fade, 0x244, 0, 1, 0x5B);
            DrawSprite(
                ot, 0x6C, y, 8, 0x10, g_GrandPrixClass * 8 + 8, 0x18,
                fade, fade, fade, 0x244, 0, 1, 0x5B);
        }

        lineColor = fade * 2;
        DrawLine(
            ot, 0x48, 0xAA - (s16)slide, 0xAF, 0xAA - (s16)slide,
            lineColor, lineColor, lineColor, 0x40);
        DrawLine(
            ot, 0x48, 0xAB - (s16)slide, 0xAF, 0xAB - (s16)slide,
            lineColor, lineColor, lineColor, 0x40);
        DrawSolidRect(
            ot, 0x48, 0x94 - (s16)slide, 0x68, 0x30,
            lineColor, lineColor, lineColor,
            fade < 0x7F ? 0x20 : 0xFF);
        DrawSprite(
            ot, 0xB0, 0x94 - (s16)slide, 0x20, 0x30, 0x60, 0x88,
            fade, fade, fade, 0x25B, 0, 1, 0x39);
    }

    {
        s32 y = 0xD0 - (s16)slide;

        DrawSprite(
            ot, 0x4C, y, 0x18, 0xC, 0x18, 0xDC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        DrawSprite(
            ot, 0x68, y, 0x12, 0xC, 0x32, 0xDC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
    }

    {
        s32 y = 0xF8 - (s16)slide;

        DrawSprite(
            ot, 0x4C, y, 0x18, 0xC, 0x18, 0xDC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        DrawSprite(
            ot, 0x68, y, 0x1A, 0xC, 0x46, 0xDC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
    }

    switch (g_CourseIndex & 3) {
    case 0: {
        s32 y = 0xE0 - (s16)slide;

        DrawSprite(
            ot, 0x4C, y, 8, 0x10, 8, 0x18,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x54, y, 0x54, 0x10, 0, 0x9C,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x4C, 0x108 - (s16)slide, 0x20, 0x10, 0x44, 0xB4,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        break;
    }
    case 1: {
        s32 y = 0xE0 - (s16)slide;

        DrawSprite(
            ot, 0x4C, y, 8, 0x10, 0x10, 0x18,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x54, y, 0x4C, 0x10, 0x54, 0x9C,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x4C, 0x108 - (s16)slide, 0x20, 0x10, 0x64, 0xB4,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        break;
    }
    case 2: {
        s32 y = 0xE0 - (s16)slide;

        DrawSprite(
            ot, 0x4C, y, 8, 0x10, 0x18, 0x18,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x54, y, 0x48, 0x10, 0, 0xAC,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x4C, 0x108 - (s16)slide, 0x20, 0x10, 0x84, 0xB4,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        break;
    }
    case 3: {
        s32 y = 0xE0 - (s16)slide;

        DrawSprite(
            ot, 0x4C, y, 8, 0x10, 0x20, 0x18,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x54, y, 0x5C, 0x10, 0xA4, 0x9C,
            fade, fade, fade, 0x244, 0, 1, 0x3B);
        DrawSprite(
            ot, 0x4C, 0x108 - (s16)slide, 0x1E, 0x10, 0xA4, 0xB4,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        break;
    }
    }

    if (g_GrandPrixMode != 0) {
        s32 row;

        DrawSprite(
            ot, 0x4C, 0x140 - (s16)slide, 0x18, 0x10, 0xB4, 0xCC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        DrawSprite(
            ot, 0x4C, 0x150 - (s16)slide, 0x18, 0x10, 0xCC, 0xCC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);
        DrawSprite(
            ot, 0x4C, 0x160 - (s16)slide, 0x18, 0x10, 0xE4, 0xCC,
            fade, fade, fade, 0x244, 0, 1, 0x3A);

        for (row = 0; row < 3; row++) {
            s32 y = row * 0x10 + 0x140 - (s16)slide;
            s32 digitCount;

            digitCount = GameDrawNumber(
                0x65, y, 9,
                g_PrizeMoney.values[g_CourseIndex & 3][g_GrandPrixClass][row],
                fade, fade, fade, 0x244, 0x20);
            DrawSprite(
                ot, digitCount * 8 + 0x65, y, 0xC, 0x10, 0xF4, 0x28,
                fade, fade, fade, 0x244, 0, 1, 0x3B);
        }
    }

    return g_CourseSelectScrollValue;
}

/* The mirror of CanSelectNextCourse. */
s32 CanSelectPrevCourse(void) {
    s32 v1 = 0;
    if (g_GrandPrixMode != 0) {
        v1 = (g_SeriesSelection != 0) << 2;
    }
    return v1 < g_CourseIndex;
}

s32 CanSelectNextCourse(void) {
    s32 limit;

    if (g_GrandPrixMode != 0) {
        if (g_SeriesSelection != 0) {
            limit = (g_GrandPrixClass < 2) ? 6 : 7;
        } else {
            limit = (g_GrandPrixClass < 2) ? 2 : 3;
        }
    } else if (g_AdvancedSeriesUnlocked != 0) {
        limit = (g_MaxClassReached[1] < 2) ? 6 : 7;
    } else {
        limit = (g_MaxClassReached[0] < 2) ? 2 : 3;
    }

    return g_CourseIndex < limit;
}

void UpdateCourseSelectScreen(void) {
    void *ot;
    u8 *script;
    s32 i;
    ot = SCRATCH_OT_BASE_AS(void);
    g_MenuAltLayout = g_MenuAltLayoutSetting;
    if (g_GrandPrixMode != 0) {
        FlipCourseCard(&g_CourseCardSpinTarget, &g_CourseCardSpin, &g_CourseCardPendingGrade);
    } else {
        DrawTimeAttackPlate(g_TimeAttackPlateStep);
    }
    DrawCarNamePlate(g_CarNamePlateStep, g_MenuPlateCarIndex, 0);
    DrawMenuCourseView();
    script = &g_CourseSelectTimeAttackScript;
    if (g_GrandPrixMode != 0) {
        script = &g_CourseSelectGpScript;
    }
    if (GameMenuBusy == 0) {
        g_MenuHintBarStep = 1;
        RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, -1);
#if !defined(VERSION_DEMO)
        DrawBrowseArrows(1, 1, CanSelectPrevCourse(), CanSelectNextCourse());
#else
        DrawBrowseArrows(1, 1, 0, 0);
#endif
        DrawFadingMenuSprites(g_UiScriptProgress, 2, g_CourseSelectOption);
        RunTimedDrawScript(script, &g_UiScriptProgress, 0);
        DrawMenuLightBurst(7);
        if ((RunTimedDrawScript(&g_UiChromeScript, &g_UiScriptProgress, 1) != 0) && (g_UiScriptProgress2 <= 0)) {
            g_MenuOverlayPattern = -1;
#if !defined(VERSION_DEMO)
            if (g_PadPressed & PAD_UP) {
                PlaySoundCue(1);
                g_CourseSelectOption = (g_CourseSelectOption > 0) ? g_CourseSelectOption - 1 : 2;
            }
            if (g_PadPressed & PAD_DOWN) {
                PlaySoundCue(1);
                g_CourseSelectOption = (g_CourseSelectOption < 2) ? g_CourseSelectOption + 1 : 0;
            }
            if ((g_PadHeld & PAD_LEFT) && CanSelectPrevCourse()) {
                if (g_MenuViewAngleTarget < g_MenuViewAngle
                        ? (g_MenuViewAngle - g_MenuViewAngleTarget < 250000)
                        : (g_MenuViewAngleTarget - g_MenuViewAngle < 250000)) {
                    if (g_MenuPendingCourseIndex < 0) {
                        PlaySoundCue(8);
                        g_MenuCourseModelIndex = g_CourseIndex;
                        g_CourseIndex--;
                        g_MenuPendingCourseIndex = g_CourseIndex;
                        g_MenuViewAngle = g_MenuViewAngle - g_MenuViewAngleTarget + 500000;
                        g_MenuViewAngleTarget = 0;
                        g_CourseCardSpin = g_CourseCardSpin - g_CourseCardSpinTarget + 0x1F4000;
                        g_CourseSwapDelay = 0;
                        g_CourseCardPendingGrade = g_CourseProgress->bestPlace[g_CourseIndex & 3];
                        if (g_CourseIndex < 4) {
                            g_TimeAttackPlateStep = -1;
                        } else {
                            g_TimeAttackPlateStep = 1;
                        }
                    }
                }
            }
            if ((g_PadHeld & PAD_RIGHT) && CanSelectNextCourse()) {
                if (g_MenuViewAngleTarget < g_MenuViewAngle
                        ? (g_MenuViewAngle - g_MenuViewAngleTarget < 250000)
                        : (g_MenuViewAngleTarget - g_MenuViewAngle < 250000)) {
                    if (g_MenuPendingCourseIndex < 0) {
                        PlaySoundCue(8);
                        g_MenuCourseModelIndex = g_CourseIndex;
                        g_CourseIndex++;
                        g_MenuPendingCourseIndex = g_CourseIndex;
                        g_MenuViewAngle = 500000 - (g_MenuViewAngleTarget - g_MenuViewAngle);
                        g_MenuViewAngleTarget = 1000000;
                        g_CourseCardSpin = g_CourseCardSpin - g_CourseCardSpinTarget + 0x1F4000;
                        g_CourseSwapDelay = 0;
                        g_CourseCardPendingGrade = g_CourseProgress->bestPlace[g_CourseIndex & 3];
                        if (g_CourseIndex < 4) {
                            g_TimeAttackPlateStep = -1;
                        } else {
                            g_TimeAttackPlateStep = 1;
                        }
                    }
                }
            }
#endif
            if (g_PadPressed & PAD_CONFIRM) {
                s32 option = g_CourseSelectOption;

                if (option == 0) {
                    PlaySoundCue(2);
                    GameMenuBusy = 1;
                    g_MenuOverlayPattern = 1;
                    g_TimeAttackPlateStep = -1;
                    g_MenuViewOffsetTarget = 250000;
                    g_CourseCardPendingGrade = 0;
                    g_CourseCardSpin = (g_CourseCardSpin - g_CourseCardSpinTarget) + 0x1F4000;
                } else if (option == 2) {
                    if (g_GrandPrixMode != 0) {
                        PlaySoundCue(2);
                        g_GrandPrixSeries = (g_GrandPrixClass < 5) ? g_GrandPrixSeries : 0;
                        g_CourseSelectModalScript = &g_CourseSelectSavePromptScript;
                        GameMenuBusy = -1;
                        g_UiScriptProgress2 = 0;
                        g_MenuSubCursor = 1;
                    } else {
                        PlaySoundCue(3);
                        StartSequenceFadeOut();
#if defined(VERSION_DEMO)
                        g_MenuViewOffsetTarget = 250000;
                        GameMenuBusy = option;
#endif
                        g_MenuHintBarStep = -1;
                        g_TimeAttackPlateStep = -1;
#if !defined(VERSION_DEMO)
                        g_MenuViewOffsetTarget = 250000;
                        GameMenuBusy = option;
#endif
                        g_CourseCardPendingGrade = 0;
                        g_GrandPrixSeries = g_CourseIndex >> 2;
                        g_CourseCardSpin = (g_CourseCardSpin - g_CourseCardSpinTarget) + 0x1F4000;
                    }
                } else {
                    PlaySoundCue(2);
                    if (g_GrandPrixMode != 0) {
                        g_CourseSelectModalScript = &g_MenuDialogPanelLowerScript;
                        GameMenuBusy = -2;
                        g_UiScriptProgress2 = 0;
                        g_MenuSubCursor = g_GrandPrixClass;
                    } else {
                        GameMenuBusy = 3;
                        g_MenuOverlayPattern = 1;
                        g_TimeAttackPlateStep = -1;
                    }
                }
            }
        }
    } else if (GameMenuBusy < 0) {
        if (GameMenuBusy == -1) {
            u16 *pad;
            RunTimedDrawScript(&g_CourseSelectSavePromptBanner, &g_UiScriptProgress2, 0);
            RunTimedDrawScript(&g_UiChromeScript2, &g_UiScriptProgress2, 0);
            if (RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 1) != 0) {
                if (g_PadPressed & PAD_CONFIRM) {
                    PlaySoundCue((g_MenuSubCursor != 0) ? 2 : 3);
                    GameMenuBusy = -3;
                    g_MenuConfirmTimer = 0x23;
                }
                pad = &g_PadPressed;
                if (*pad & PAD_CANCEL) {
                    PlaySoundCue(3);
                    GameMenuBusy = -4;
                }
                if (*pad & PAD_LEFT) {
                    PlaySoundCue(1);
                    g_MenuSubCursor = 1;
                }
                if (*pad & PAD_RIGHT) {
                    PlaySoundCue(1);
                    g_MenuSubCursor = 0;
                }
                DrawMenuCursorBox((g_MenuSubCursor != 0) ? 0xB8 : 0xDA, 0x8C, 0x20, 0x20, 0);
                DrawSprite(ot, 0xC0, 0x94, 0x10, 0x10, 0x9D, 0x7C, 0, 0, 0, 0x244, 1, 1, 0x3B);
                DrawSprite(ot, 0xE3, 0x94, 0x10, 0x10, 0xAD, 0x7C, 0, 0, 0, 0x244, 1, 1, 0x3B);
                GameDrawMenuButton(0xB8, 0x8C, 0x20, 0x20, 0x95, 0x25, 0x1E, 0, 0, 0, &g_MenuBlankCaption);
                GameDrawMenuButton(0xDA, 0x8C, 0x20, 0x20, 0x1E, 0x4E, 0x95, 0, 0, 0, &g_MenuBlankCaption);
            }
        } else if (GameMenuBusy == -2) {
            u16 *pad;
            if (RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 1) != 0) {
                if (g_PadPressed & PAD_CONFIRM) {
                    PlaySoundCue(2);
                    if (g_MenuSubCursor == g_GrandPrixClass) {
                        GameMenuBusy = 0;
                    } else {
                        GameMenuBusy = -5;
                        g_ClassChangeApplied = 0;
                        g_MenuConfirmTimer = 0x23;
                        DrawClassChangeCurtain(0);
                    }
                }
                pad = &g_PadPressed;
                if (*pad & PAD_CANCEL) {
                    PlaySoundCue(3);
                    GameMenuBusy = 0;
                }
                if (*pad & PAD_UP) {
                    PlaySoundCue(1);
                    g_MenuSubCursor = (g_MenuSubCursor != 0) ? g_MenuSubCursor - 1 : g_RaceProgress->maxClassReached;
                }
                if (g_PadPressed & PAD_DOWN) {
                    PlaySoundCue(1);
                    g_MenuSubCursor = (g_MenuSubCursor < g_RaceProgress->maxClassReached) ? g_MenuSubCursor + 1 : 0;
                }
                DrawMenuCursorBox(0xB8, g_MenuSubCursor * 0x1E + 0x6C, 0x38, 0x20, 0);
                for (i = 0; i < g_RaceProgress->maxClassReached + 1; i++) {
                    DrawSprite(ot, 0xC0, i * 0x1E + 0x74, 0x1A, 0x10, 0x60, 0xCC, 0, 0, 0, 0x244, 1, 1, 0x3B);
                    DrawSprite(ot, 0xE0, i * 0x1E + 0x74, 8, 0x10, i * 8 + 8, 0x18, 0, 0, 0, 0x244, 1, 1, 0x3B);
                    GameDrawMenuButton(0xB8, i * 0x1E + 0x6C, 0x38, 0x20, 0x95, 0x25, 0x1E, 0, 0, 0, &g_MenuBlankCaption);
                }
            }
        } else if (GameMenuBusy == -3) {
            if (g_MenuConfirmTimer <= 0) {
                RunTimedDrawScript(&g_CourseSelectSavePromptBanner, &g_UiScriptProgress2, -1);
                RunTimedDrawScript(&g_UiChromeScript2, &g_UiScriptProgress2, 0);
                RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 0);
                if (g_UiScriptProgress2 <= 0) {
                    StartSequenceFadeOut();
                    GameMenuBusy = (g_MenuSubCursor != 0) ? 4 : 2;
                    g_MenuHintBarStep = -1;
                    g_MenuViewOffsetTarget = 250000;
                    g_CourseCardPendingGrade = 0;
                    g_CourseCardSpin = (g_CourseCardSpin - g_CourseCardSpinTarget) + 0x1F4000;
                }
            } else {
                g_MenuConfirmTimer--;
                RunTimedDrawScript(&g_CourseSelectSavePromptBanner, &g_UiScriptProgress2, 0);
                RunTimedDrawScript(&g_UiChromeScript2, &g_UiScriptProgress2, 0);
                RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 1);
                DrawMenuCursorBox((g_MenuSubCursor != 0) ? 0xB8 : 0xDA, 0x8C, 0x20, 0x20, 1);
                DrawSprite(ot, 0xC0, 0x94, 0x10, 0x10, 0x9D, 0x7C, 0, 0, 0, 0x244, 1, 1, 0x3B);
                DrawSprite(ot, 0xE3, 0x94, 0x10, 0x10, 0xAD, 0x7C, 0, 0, 0, 0x244, 1, 1, 0x3B);
                GameDrawMenuButton(0xB8, 0x8C, 0x20, 0x20, 0x95, 0x25, 0x1E, 0, 0, 0, &g_MenuBlankCaption);
                GameDrawMenuButton(0xDA, 0x8C, 0x20, 0x20, 0x1E, 0x4E, 0x95, 0, 0, 0, &g_MenuBlankCaption);
            }
        } else if (GameMenuBusy == -4) {
            RunTimedDrawScript(&g_CourseSelectSavePromptBanner, &g_UiScriptProgress2, -1);
            RunTimedDrawScript(&g_UiChromeScript2, &g_UiScriptProgress2, 0);
            RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 0);
            if (g_UiScriptProgress2 <= 0) {
                GameMenuBusy = 0;
            }
        } else if (GameMenuBusy == -5) {
            if (g_MenuConfirmTimer <= 0) {
                if (g_ClassChangeApplied != 0) {
                    if (DrawClassChangeCurtain(-1) == 0) {
                        GameMenuBusy = 0;
                        g_UiScriptProgress2 = 0;
                    }
                } else {
                    if (DrawClassChangeCurtain(1) >= 0x19) {
                        g_ClassChangeApplied = 1;
                        g_GrandPrixClass = g_MenuSubCursor;
                        ResetCourseProgress(g_MenuSubCursor);
                        g_MenuViewAngle = 500000;
                        g_MenuViewAngleTarget = 500000;
                        g_CourseSelectOption = 0;
                        g_MenuPendingCourseIndex = -1;
                        g_CourseCardSpin = 0;
                        g_CourseIndex = g_CourseIndex & ~3;
                        g_MenuCourseModelIndex = g_CourseIndex;
                        g_CourseCardPendingGrade = g_CourseProgress->bestPlace[0];
                    }
                    RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 1);
                    DrawMenuCursorBox(0xB8, g_MenuSubCursor * 0x1E + 0x6C, 0x38, 0x20, 1);
                    for (i = 0; i < g_RaceProgress->maxClassReached + 1; i++) {
                        DrawSprite(ot, 0xC0, i * 0x1E + 0x74, 0x1A, 0x10, 0x60, 0xCC, 0, 0, 0, 0x244, 1, 1, 0x3B);
                        DrawSprite(ot, 0xE0, i * 0x1E + 0x74, 8, 0x10, i * 8 + 8, 0x18, 0, 0, 0, 0x244, 1, 1, 0x3B);
                        GameDrawMenuButton(0xB8, i * 0x1E + 0x6C, 0x38, 0x20, 0x95, 0x25, 0x1E, 0, 0, 0, &g_MenuBlankCaption);
                    }
                }
            } else {
                g_MenuConfirmTimer--;
                RunTimedDrawScript(g_CourseSelectModalScript, &g_UiScriptProgress2, 1);
                DrawMenuCursorBox(0xB8, g_MenuSubCursor * 0x1E + 0x6C, 0x38, 0x20, 1);
                for (i = 0; i < g_RaceProgress->maxClassReached + 1; i++) {
                    DrawSprite(ot, 0xC0, i * 0x1E + 0x74, 0x1A, 0x10, 0x60, 0xCC, 0, 0, 0, 0x244, 1, 1, 0x3B);
                    DrawSprite(ot, 0xE0, i * 0x1E + 0x74, 8, 0x10, i * 8 + 8, 0x18, 0, 0, 0, 0x244, 1, 1, 0x3B);
                    GameDrawMenuButton(0xB8, i * 0x1E + 0x6C, 0x38, 0x20, 0x95, 0x25, 0x1E, 0, 0, 0, &g_MenuBlankCaption);
                }
            }
        }
#if !defined(VERSION_DEMO)
        DrawBrowseArrows(1, 1, CanSelectPrevCourse(), CanSelectNextCourse());
#else
        DrawBrowseArrows(1, 1, 0, 0);
#endif
        DrawFadingMenuSprites(g_UiScriptProgress, 2, g_CourseSelectOption);
        RunTimedDrawScript(script, &g_UiScriptProgress, 0);
        RunTimedDrawScript(&g_UiChromeScript, &g_UiScriptProgress, 1);
        DrawMenuLightBurst(7);
    } else {
        g_MenuHandlerIndex = -1;
        g_MenuHandlerIndex2 = MENU_SCREEN_COURSE_SELECT;
#if !defined(VERSION_DEMO)
        DrawBrowseArrows(-1, 1, CanSelectPrevCourse(), CanSelectNextCourse());
#else
        DrawBrowseArrows(1, 1, 0, 0);
#endif
        RunTimedDrawScript(script, &g_UiScriptProgress, -1);
        RunTimedDrawScript(&g_UiChromeScript, &g_UiScriptProgress, 0);
        DrawFadingMenuSprites(g_UiScriptProgress, 2, g_CourseSelectOption);
        DrawMenuLightBurst(-9);
        if (g_UiScriptProgress <= 0) {
            switch (GameMenuBusy) {
            case 1:
                if (g_MenuViewOffset >= 250000) {
                    g_MenuScreen = MENU_SCREEN_ENTER_CAR_SELECT;
                    g_MenuHandlerIndex = MENU_SCREEN_CAR_SELECT;
                    DrawOwnedCarCounter(0, 0);
                    DrawBrowseArrows(0, 0, 0, 0);
                    g_CarSwapToIndex = -1;
                    g_MenuViewAngle = 0;
                    g_MenuViewAngleTarget = 0;
                    g_MenuViewOffset = 250000;
                    g_MenuViewOffsetTarget = 0;
                    g_CarSwapFromIndex = g_PlayerCarIndex;
                    goto leaveScreen;
                }
                break;
            case 2:
                if ((g_MenuOutgoingScreenProgress <= 0) && (g_MenuViewOffset >= 250000)) {
                    g_SceneId = 2;
                    g_CourseIndex &= 3;
                    g_RaceProgress->course = g_CourseIndex;
                    g_RaceProgress->carIndex = g_PlayerCarIndex;
                    g_RaceProgress->classIndex = g_GrandPrixClass;
                    if (g_GrandPrixMode != 0) {
                        g_RaceProgress->money.value = g_PlayerMoney;
                    } else {
                        g_RaceProgress->money.value = g_GrandPrixSeries;
                    }
                    g_UiScriptProgress = 0;
                    GameMenuBusy = 0;
                }
                break;
            case 3:
                g_MenuScreen = MENU_SCREEN_RANKING;
                g_MenuHandlerIndex = MENU_SCREEN_RANKING;
                g_UiScriptProgress = 0;
                GameMenuBusy = 0;
                break;
            case 4:
                if ((g_MenuOutgoingScreenProgress <= 0) && (g_MenuViewOffset >= 250000)) {
                    g_SceneId = 0x18;
                    g_CourseIndex &= 3;
                    g_RaceProgress->course = g_CourseIndex;
                    g_RaceProgress->carIndex = g_PlayerCarIndex;
                    g_RaceProgress->classIndex = g_GrandPrixClass;
                    if (g_GrandPrixMode != 0) {
                        g_RaceProgress->money.value = g_PlayerMoney;
                    } else {
                        g_RaceProgress->money.value = g_GrandPrixSeries;
                    }
                leaveScreen:
                    g_UiScriptProgress = 0;
                    GameMenuBusy = 0;
                }
                break;
            default:
                g_UiScriptProgress = 0;
                GameMenuBusy = 0;
                break;
            }
        }
    }
}

s32 DrawRankingScreen(s32 step) {
    s32 value;

    if (step == 0) {
        g_RankingScrollState = 0;
        return;
    }

    if (step > 0) {
        value = step + g_RankingScrollState;
        g_RankingScrollState = value;
        if (value >= 0x1FD) {
            g_RankingScrollState = 0x1FC;
        }
    } else {
        value = step + g_RankingScrollState;
        g_RankingScrollState = value;
        if (value < 0) {
            g_RankingScrollState = 0;
        }
    }

    return g_RankingScrollState;
}
