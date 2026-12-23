#include "common.h"
#include "game/prim.h"
#include "game/car.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "psyq/gpu.h"
#include "psyq/gte.h"

void ResetMirrorState(void) {
    g_MirrorViewEnabled = 1;
    g_MirrorPanelY = -0x2C;
    g_MirrorUnlocked = 0;
}

/*
 * Sets up the scratchpad render state (0x1F800000) for the rear-view mirror
 * pass: only when all five conditions hold (mirror flag, enabled, etc.) does it
 * save the current matrix into g_CameraMatrixSaved, install the mirror matrix g_MirrorViewMatrix,
 * set mode 9 + a narrow clip rect + prim base, flip the ordering flag, and push
 * the pass behind the main scene (depth += 0x800). Returns 1 if the mirror pass
 * is active, else 0.
 */
s32 BeginMirrorPass(void) {
    GameScratchpadRenderState *scratch = SCRATCHPAD;
    s32 active = 0;
    s32 bottom;
    s32 height;

    if (g_MirrorUnlocked != 0 && g_MirrorViewEnabled != 0 && g_CameraViewMode == CAMERA_VIEW_CAR
        && g_GrandPrixMode != 0 && g_RacePhase == 2) {
        active = 1;
    }

    if (active) {
        g_CameraMatrixSaved = scratch->matrix;
        scratch->matrix = g_MirrorViewMatrix;

        SetGeomOffset(0xA0, 0x24);
        SetGeomScreen(0xC0);
        scratch->mode = 9;
        scratch->primData = g_DrawBuffer + 0xBCC;
        scratch->orderingFlag ^= 1;
        scratch->x0 = 0x56;
        scratch->y0 = g_MirrorPanelY;
        scratch->x1 = 0xEA;
        scratch->y1 = g_MirrorPanelY + 0x24;

        if (g_MirrorPanelY > 0) {
            g_MirrorDrawEnv0ClipY = g_MirrorPanelY;
            g_MirrorDrawEnv1ClipY = g_MirrorPanelY + 0xF0;
        } else {
            g_MirrorDrawEnv0ClipY = 0;
            g_MirrorDrawEnv1ClipY = 0xF0;
        }

        bottom = g_MirrorPanelY + 0x24;
        if (bottom > 0) {
            height = bottom - g_MirrorDrawEnv0ClipY;
            g_MirrorDrawEnv0ClipH = height;
            g_MirrorDrawEnv1ClipH = height;
        } else {
            g_MirrorDrawEnv0ClipH = 0;
            g_MirrorDrawEnv1ClipH = 0;
        }

        g_VisibleCellMask = g_MirrorVisibleCellMask;
        g_VisibleCellList = g_MirrorVisibleCellList;
        scratch->depth += 0x800;
    }
    return active;
}

/*
 * Sibling of BeginMirrorPass: closes the mirror pass and restores the full-screen
 * main viewport render state (mode 0xA, full 0x140x0xF0 clip rect, prim base),
 * flips the ordering flag back, pulls the depth back (-= 0x800) and restores the
 * saved main-view matrix from g_CameraMatrixSaved.
 */
void EndMirrorPass(void) {
    GameScratchpadRenderState *scratch = SCRATCHPAD;

    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x140);
    scratch->mode = 10;
    scratch->x0 = 0;
    scratch->y0 = 0;
    scratch->x1 = 0x140;
    scratch->y1 = 0xF0;
    scratch->primData = g_DrawBuffer + 0xCC;
    scratch->orderingFlag ^= 1;
    g_VisibleCellMask = g_MainVisibleCellMask;
    g_VisibleCellList = g_MainVisibleCellList;
    scratch->depth -= 0x800;
    scratch->matrix = g_CameraMatrixSaved;
}

DrawPacket *DrawMirrorFrame(u8 *packet) {
    TILE *tile = (TILE *)packet;
    void *ot = g_DrawBuffer + 0xD0;
    s32 style;

    SetTile(tile);
    tile->t.r0 = 0;
    tile->t.g0 = 0;
    tile->t.b0 = 0;
    tile->x0 = 0x54;
    tile->y0 = g_MirrorPanelY - 2;
    tile->w = 0x98;
    tile->h = 0x28;
    packet += sizeof(TILE);
    AddPrim(ot, tile);

    ot = g_DrawBuffer + 0xBD0;
    style = g_CarMirrorBadgeStyles[g_PlayerCarIndex] * 3;
    packet = GameQueueSprite(ot, packet, 0x56, g_MirrorPanelY, g_MirrorBadgeWidths[style], 8,
                             g_MirrorBadgeTexU[style], g_MirrorBadgeTexV[style], 0x7800);
    return (DrawPacket *)QueueDrawModePrim(ot, packet, 9);
}

void DrawRearViewMirror(s32 mode) {
    DrawPacket *packet;

    if (mode >= 0x169) {
        g_MirrorUnlocked = 1;
    }
    if (g_MirrorUnlocked == 0) {
        return;
    }

    if (g_MirrorViewEnabled != 0) {
        if (g_MirrorPanelY < 0x12) {
            g_MirrorPanelY++;
        }
    } else if (g_MirrorPanelY >= -0x2B) {
        g_MirrorPanelY--;
    }

    if (BeginMirrorPass()) {
        DrawSkyBackground();
        packet = DrawMirrorFrame(SCRATCH_PRIM_CURSOR_AS(u8));
        SetDrawArea(packet, &GetGameFrameContext(g_DrawBuffer)->environment.mirrorDraw.clip);
        AddPrim(g_DrawBuffer + 0x16C8, packet++);
        SCRATCH_PRIM_CURSOR_AS(DrawPacket) = packet;
        BuildVisibleCells(-0x3000, 0x6000);
        SetRotMatrix(SCRATCH_VIEW_MATRIX_GTE);
        SCRATCH_ENV_MODE4 = g_IsEnvironmentMode4;
        SubmitTerrainCells(SCRATCHPAD, g_VisibleCellList, 0x40);

        packet = SCRATCH_PRIM_CURSOR_AS(DrawPacket);
        SetDrawArea(packet, &GetGameFrameContext(g_DrawBuffer)->environment.draw.clip);
        AddPrim(g_DrawBuffer + 0xBD0, packet++);
        SCRATCH_PRIM_CURSOR_AS(DrawPacket) = packet;
        DrawCourseObjects();
        DrawCars();
        EndMirrorPass();
    }
}
