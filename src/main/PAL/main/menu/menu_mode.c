#include "common.h"
#include "game/car.h"
#include "game/menu.h"
#include "game/menu_internal.h"
#include "game/menu_scripts_internal.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/vector.h"
#include "psyq/gpu.h"
#include "psyq/gte.h"


s32 DrawMenuAltPanel(s32 stepA, s32 stepB) {
    void *ot = SCRATCH_OT_BASE;
    s32 value;
    s32 progress;
    s32 halfHeight;
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;

    if (stepA == 0 && stepB == 0) {
        g_MenuAltPanelProgressA = 0;
        g_MenuAltPanelProgressB = 0;
        return;
    }

    if (stepA < 0) {
        value = g_MenuAltPanelProgressA + stepA;
        g_MenuAltPanelProgressA = value;
        if (value < 0) {
            g_MenuAltPanelProgressA = 0;
        }
    }
    if (stepB < 0) {
        value = g_MenuAltPanelProgressB + stepB;
        g_MenuAltPanelProgressB = value;
        if (value < 0) {
            g_MenuAltPanelProgressB = 0;
        }
    }

    value = g_MenuAltPanelProgressA;
    if (value != 0) {
        halfHeight = (value - 1) * 2;
        left = (g_MenuAltLayout != 0) ? 0x69 : 0xA8;
        right = left + 0x1C;
        top = 0x9E;
        top -= halfHeight;
        bottom = halfHeight + 0x9F;
        GameDrawTexturedQuad(ot,
            left, top, right, top, left, bottom, right, bottom,
            0xB0, 0x38, 0xCC, 0x38, 0xB0, 0x6C, 0xCC, 0x6C,
            0x7F, 0x7F, 0x7F, 0x232, 0, 0, 0x1C);
    }

    progress = g_MenuAltPanelProgressB;
    if (progress != 0) {
        halfHeight = progress - 1;
        left = (g_MenuAltLayout != 0) ? 0x92 : 0xC0;
        right = left + 0x4E;
        top = 0x128;
        top -= halfHeight;
        bottom = progress + 0x128;
        GameDrawTexturedQuad(ot,
            left, top, right, top, left, bottom, right, bottom,
            0x61, 0x38, 0xAF, 0x38, 0x61, 0x58, 0xAF, 0x58,
            0x7F, 0x7F, 0x7F, 0x259, 0, 0, 0x1C);
    }

    if (stepA > 0) {
        value = g_MenuAltPanelProgressA + stepA;
        g_MenuAltPanelProgressA = value;
        if (value >= 0xF) {
            g_MenuAltPanelProgressA = 0xE;
        }
    }
    if (stepB > 0) {
        value = g_MenuAltPanelProgressB + stepB;
        g_MenuAltPanelProgressB = value;
        if (value >= 0x11) {
            g_MenuAltPanelProgressB = 0x10;
        }
    }
}

void FlipCourseCard(s32 *target, s32 *spin, s32 *pendingGrade) {
    SVec verts[4];
    MenuProjectedVertex projected[4];
    Matrix mtx;
    u32 *ot;
    s32 angle;
    s32 grade;
    s32 clut;

    verts[0] = g_CourseCardVerts[0];
    verts[1] = g_CourseCardVerts[1];
    verts[2] = g_CourseCardVerts[2];
    verts[3] = g_CourseCardVerts[3];

    ot = SCRATCH_OT_BASE_AS(u32) + 1;

    angle = *target - *spin;
    if (angle != 0) {
        if (angle > 0) {
            angle = (angle + 12) / 12;
        } else {
            angle = (angle - 12) / 12;
        }
    }
    *spin += angle;
    angle = *spin / 1000;
    if (angle < 11) {
        angle = 11;
    }
    if (angle < 1024) {
        grade = *pendingGrade;
        if (grade >= 0) {
            g_CourseCardFace = grade;
            *pendingGrade = -1;
        }
    }

    switch (g_CourseCardFace) {
    case 1:
        clut = 0x1F8;
        break;
    case 2:
        clut = 0x20B;
        break;
    case 3:
        clut = 0x1F9;
        break;
    default:
        return;
    }

    BuildRotMatrixY(&mtx, angle);
    ApplyMatrixSV(&mtx, &verts[0], projected[0].components);
    ApplyMatrixSV(&mtx, &verts[1], projected[1].components);
    ApplyMatrixSV(&mtx, &verts[2], projected[2].components);
    ApplyMatrixSV(&mtx, &verts[3], projected[3].components);

    {
        s16 x0;
        s16 y0;
        s16 x1;
        s16 y1;
        s16 x2;
        s16 y2;
        s16 x3;
        s16 y3;

        x0 = projected[0].position.x;
        x1 = projected[1].position.x;
        x2 = projected[2].position.x;
        x3 = projected[3].position.x;
        y0 = projected[0].position.y;
        y1 = projected[1].position.y;
        y2 = projected[2].position.y;
        y3 = projected[3].position.y;

        x0 += 0xE4;
        y0 += 0x58;
        y1 += 0x58;
        x2 += 0xE4;
        y2 += 0x58;
        x3 += 0xE4;
        y3 += 0x58;
        x1 += 0xE4;

        GameDrawTexturedQuad(ot,
            x0, y0, x1, y1, x2, y2, x3, y3,
            0xA0, 0x70, 0xDF, 0x70, 0xA0, 0xBF, 0xDF, 0xBF,
            0x7F, 0x7F, 0x7F,
            clut,
            0, 0,
            0x1C);
    }
}

s32 DrawTimeAttackPlate(s32 step) {
    void *ot = SCRATCH_OT_BASE;
    s32 progress;
    s32 value;
    s16 top;
    s16 bottom;

    if (step == 0) {
        g_TimeAttackPlateProgress = 0;
        return;
    }

    if (step < 0) {
        value = g_TimeAttackPlateProgress + step;
        g_TimeAttackPlateProgress = value;
        if (value < 0) {
            g_TimeAttackPlateProgress = 0;
        }
    }

    progress = g_TimeAttackPlateProgress;
    if (progress != 0) {
        top = 0xD7 - progress;
        bottom = progress + 0xD8;
        GameDrawTexturedQuad(ot,
            0x4C, top, 0x7C, top, 0x4C, bottom, 0x7C, bottom,
            0xCC, 0x38, 0xFC, 0x38, 0xCC, 0x50, 0xFC, 0x50,
            0, 0, 0, 0x20F, 1, 0, 0x1C);
    }

    if (step > 0) {
        value = g_TimeAttackPlateProgress + step;
        g_TimeAttackPlateProgress = value;
        if (value >= 0xD) {
            g_TimeAttackPlateProgress = 0xC;
        }
    }
}

/* The menu-mode twin of InitTrackLighting. */
void InitMenuLighting(void) {
    g_SceneColorMatrix = g_MenuColorMatrix;
    g_SceneLightMatrix = g_MenuLightMatrix;
    SetColorMatrix(&g_SceneColorMatrix);
    SetLightMatrix(&g_SceneLightMatrix);
    SetBackColor(0x20, 0x20, 0x20);
    SetFarColor(0, 0, 0);
    SetFogNear(0x4E20, 0x140);
}

void InitMenuMode(void) {
    s32 *scratch;

    SetDispMask(0);
    g_MirrorMode = 0;
    g_CourseIndex = g_RaceProgress->course;
    g_PlayerCarIndex = g_RaceProgress->carIndex;
    g_GrandPrixClass = g_RaceProgress->classIndex;
    g_PlayerMoney = g_RaceProgress->money.value;
    g_FrameSyncThreshold = 0x80;
    InitRenderState(1);

    SetupDisplay480(0, 0, 0);
    g_SceneId = 8;
    g_SceneTimer = 0;
    if (g_GrandPrixMode != 0) {
        g_GrandPrixSeries = g_SeriesSelection;
    } else {
        g_GrandPrixSeries = g_RaceProgress->money.half[0];
    }
    g_CourseIndex |= g_GrandPrixSeries << 2;
    InitMenuLighting();

    scratch = &SCRATCH_PRIM_CURSOR_WORD;
    scratch[3] = -64;
    scratch[4] = -256;
    scratch[2] = 0;
    scratch[6] = 0x100;
    scratch[7] = 0;
    scratch[8] = 0;
    SetCameraRotMatrix();
    ScaleMatrix(SCRATCH_VIEW_MATRIX_GTE, &g_MenuViewScale);

    g_CourseSelectModalScript = g_UiEmptyScript;
    g_CarSelectPopupScript = g_UiEmptyScript;
    g_CustomizePopupScript = g_UiEmptyScript;
    g_TeamLogoSubPanelScript = g_UiEmptyScript;
    g_LogoSampleSubPanelScript = g_UiEmptyScript;
    g_CarShopModalScript = g_UiEmptyScript;
    g_EngineerShopModalScript = g_UiEmptyScript;
    g_MenuViewAngle = 500000;
    g_MenuViewAngleTarget = 500000;
    g_UiScriptProgress = 0;
    g_UiScriptProgress2 = 0;
    g_MenuHintBarProgress = 0;
    g_MenuConfirmTimer = 0;
    g_UnusedMenuInitWord0 = 0;
    GameMenuBusy = 0;
    g_MenuHintBarStep = 0;
    g_ClassChangeApplied = 0;
    g_CourseSwapDelay = 0;
    g_MenuViewOffset = 0;
    g_MenuViewOffsetTarget = 0;
    g_CourseCardSpin = 0;
    g_CourseCardSpinTarget = 0;
    g_CourseCardPendingGrade = 0;
    g_MenuPendingCourseIndex = -1;
    g_CarSwapFromIndex = 0;
    g_CarSwapToIndex = -1;
    g_MenuOverlayPattern = 0;
    g_CarNamePlateStep = 0;
    g_MenuPlateCarIndex = 0;
    g_CarSpecGraphStep = 0;
    g_UnusedMenuInitWord1 = 0;
    g_MenuCourseModelIndex = g_CourseIndex;
    g_MenuAltPanelStep = 0;
    g_MenuAltPanelStep2 = 0;
    g_TimeAttackPlateStep = 0;
    g_MenuHintButtonsVisible = 1;
    g_MenuHandlerIndex = -1;
    g_MenuHandlerIndex2 = -1;
    g_MenuAltLayoutSetting = 0;
    g_CarShopUnlockAll = 0;
    g_MenuScreen = 0;
    g_CourseSelectOption = 0;
    g_CarSelectCursor = 0;
    g_RankingOption = 0;
    g_DesignModeOption = 0;
    g_UnusedMenuInitWord2 = 0;

    DrawCourseSelectScreen(0);
    DrawRankingScreen(0);
    DrawCarSelectScreen(0);
    DrawCustomizeScreen(0);
    DrawDesignModeScreen(0);
    DrawTeamLogoScreen(0);
    DrawLogoSampleScreen(0);
    DrawTeamNameScreen(0);
    DrawPaintColorScreen(0);
    DrawCarShopScreen(0);
    DrawEngineerShopScreen(0);
    DrawCarSpecGraph(0);
    DrawMenuLightBurst(0);
    DrawTimeAttackPlate(0);
}

/* Counts the enabled entries of g_CarTable. */
s32 CountOwnedCars(void) {
    s32 count = 0;
    s32 car;

    for (car = 0; car < 13; car++) {
        if (g_CarTable[car].enabled != 0) {
            count++;
        }
    }

    return count;
}
