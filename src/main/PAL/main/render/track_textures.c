#include "common.h"
#include "game/car.h"
#include "psyq/gpu.h"
#include "game/state.h"
#include "game/random.h"
#include "game/asset.h"
#include "game/render.h"
#include "psyq/kernel.h"

/*
 * Old-style definition on purpose: SetTrackTexturePageNow and RequestTrackTexturePage call this
 * with no argument at all (the original relied on whatever was left in $4), so
 * the unit must not expose a prototype for it.
 */
s32 SelectTrackTexturePage(section)
    s32 section;
{
    s32 targetRow;

    if (section < g_TrackTextureSectionLo) {
        targetRow = 0;
        g_TrackTexturePageWanted = 0;
    } else if (section < g_TrackTextureSectionHi) {
        targetRow = 0x100;
        g_TrackTexturePageWanted = 1;
    } else {
        targetRow = 0;
        g_TrackTexturePageWanted = 0;
    }
    return targetRow;
}

void SwapTrackTexturePageNow(void) {
    s32 buffer[0xE0];
    TrackTextureShadowRow **rows;
    s32 newPage;
    s32 *src;
    s32 *dst;
    s32 i;
    s32 row;

    for (row = 0; row < 0x100; row++) {
        g_TrackTextureRowRect.y = row + 0x100;
        newPage = 1 - g_TrackTextureShadowPage[row];
        if (g_TrackTextureShadowPage[row] == g_TrackTexturePageWanted) {
            StoreImage(&g_TrackTextureRowRect, buffer);
            DrawSync(0);
            rows = &g_TrackTextureShadow;
            LoadImage(&g_TrackTextureRowRect, (*rows)[row]);
            DrawSync(0);

            src = buffer;
            dst = (*rows)[row];
            for (i = 0; i < 0xE0; i++) {
                *dst++ = *src++;
            }
            g_TrackTextureShadowPage[row] = newPage;
        }
    }
}

void SetTrackTexturePageNow(s32 trackSection) {
    g_TrackTextureCursorRow = g_TrackTextureTargetRow = SelectTrackTexturePage();
    SwapTrackTexturePageNow();
}

void ResetTrackTextureSwap(void) {
    s32 i;

    for (i = 0; i < 0x100; i++) {
        g_TrackTextureShadowPage[i] = 1;
    }
    g_TrackTexturePageWanted = 0;
    g_TrackTextureTargetRow = 0;
    g_TrackTextureCursorRow = 0;
}

void RequestTrackTexturePage(void) {
    g_TrackTextureTargetRow = SelectTrackTexturePage();
}

/* Exchanges one texture row between VRAM and its shadow copy in main RAM. */
void SwapTrackTextureRow(void) {
    s32 buffer[0xE0];
    TrackTextureShadowRow **rows;
    s32 newPage;
    s32 *src;
    s32 *dst;
    s32 i;

    g_TrackTextureRowRect.y = g_TrackTextureCursorRow + 0x100;
    newPage = 1 - g_TrackTextureShadowPage[g_TrackTextureCursorRow];
    if (g_TrackTextureShadowPage[g_TrackTextureCursorRow] == g_TrackTexturePageWanted) {
        StoreImage(&g_TrackTextureRowRect, buffer);
        DrawSync(0);
        rows = &g_TrackTextureShadow;
        LoadImage(&g_TrackTextureRowRect, (*rows)[g_TrackTextureCursorRow]);
        DrawSync(0);

        src = buffer;
        dst = (*rows)[g_TrackTextureCursorRow];
        for (i = 0; i < 0xE0; i++) {
            *dst++ = *src++;
        }
        g_TrackTextureShadowPage[g_TrackTextureCursorRow] = newPage;
    }
}

void StepTrackTextureSwap(void) {
    while (g_TrackTextureCursorRow != g_TrackTextureTargetRow) {
        if (VSync(1) >= 471) {
            break;
        }

        if (g_TrackTextureCursorRow < g_TrackTextureTargetRow) {
            SwapTrackTextureRow();
            g_TrackTextureCursorRow++;
        } else {
            g_TrackTextureCursorRow--;
            SwapTrackTextureRow();
        }
    }
}

s32 CycleBgmSelectCameraCar(s32 mask, s32 current) {
    s32 candidate;

    if (mask & g_SceneTimer) {
        return current;
    }
    if (g_TrackTextureCursorRow == 0 || g_TrackTextureCursorRow == 0x100) {
        candidate = (Random15() & 0x7FFF) % 11;
        if (SelectTrackTexturePage(g_Cars[current].trackSection)
            == SelectTrackTexturePage(g_Cars[candidate].trackSection)) {
            return candidate;
        }
    }
    return current;
}

s32 CycleAttractCameraCar(s32 mask, s32 current) {
    s32 candidate;

    if (mask & g_SceneTimer) {
        return current;
    }
    if (g_TrackTextureCursorRow == 0 || g_TrackTextureCursorRow == 0x100) {
        candidate = (Random15() & 0x7FFF) % 4;
        if (SelectTrackTexturePage(g_Cars[current].trackSection)
            == SelectTrackTexturePage(g_Cars[candidate].trackSection)) {
            return candidate;
        }
    }
    return current;
}
