#include "common.h"
#include "game/audio.h"
#include "game/menu.h"
#include "game/menu_internal.h"
#include "game/render_types.h"
#include "game/scratchpad.h"
#include "psyq/gpu.h"

void DrawTeamLogoCanvasFade(s32 delta) {
    u32 *orderingTable = SCRATCH_OT_BASE_AS(u32);
    s32 shade;

    if (delta > 0) {
        g_MenuCurtainFade += delta;
        if (g_MenuCurtainFade > 0xFFFF) {
            g_MenuCurtainFade = 0xFFFF;
        }
    } else {
        g_MenuCurtainFade += delta;
        if (g_MenuCurtainFade < 0) {
            g_MenuCurtainFade = 0;
        }
    }

    g_MenuCurtainShade = g_MenuCurtainFade >> 8;
    shade = g_MenuCurtainShade;
    DrawSolidRect(orderingTable + 6, 0x48, 0, 0xF8, 0x1E0, shade, shade, shade, 0x40);
}

void DrawTeamLogoCanvas(s32 panelDelta, s32 editorDelta) {
    u16 y;
    void *ot;
    s32 i;
    s32 slide;
    u8 u0;
    u8 v0;
    u8 u1;
    u8 v1;
    s32 clut;
    u8 shade;
    s16 lineX;
    s16 lineY;
    u16 tpage;
    u16 x;
    s32 scroll;
    u16 cursorX;
    u16 cursorY;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;

    ot = SCRATCH_OT_BASE;
    if (panelDelta == 0) {
        g_TeamLogoPanelStep = 0;
        g_TeamLogoEditorStep = 0;
        return;
    }

    g_TeamLogoClut[0] = 0x8000;
    g_TeamLogoClut[0] |= (rsin(g_TeamLogoColorCycleAngle % 0x1000) / 128 + 0x20) >> 3;
    g_TeamLogoClut[0] |= ((rsin((g_TeamLogoColorCycleAngle + 0x55) % 0x1000) / 128 + 0x20) >> 3) << 5;
    g_TeamLogoClut[0] |= ((rsin((g_TeamLogoColorCycleAngle + 0xAA) % 0x1000) / 128 + 0x20) >> 3) << 10;
    g_TeamLogoFadedClut[0] = g_TeamLogoClut[0];
    g_TeamLogoColorCycleAngle += 0x20;
    for (i = 0; i < 16; i++) {
        g_TeamLogoFadedClut[i] = 0x8000;
        g_TeamLogoFadedClut[i] |= (g_TeamLogoClut[i] & 0x1F) * g_TeamLogoFadeLevel / 256;
        g_TeamLogoFadedClut[i] |= (((g_TeamLogoClut[i] >> 5) & 0x1F) * g_TeamLogoFadeLevel / 256) << 5;
        g_TeamLogoFadedClut[i] |= (((g_TeamLogoClut[i] >> 10) & 0x1F) * g_TeamLogoFadeLevel / 256) << 10;
    }
    LoadImage(&g_TeamLogoRect, &g_TeamLogoCanvas);
    LoadImage(&g_TeamLogoClutRect, g_TeamLogoClut);
    LoadImage(&g_TeamLogoFadedClutRect, g_TeamLogoFadedClut);

    if (panelDelta < 0) {
        g_TeamLogoPanelStep += panelDelta;
        if (g_TeamLogoPanelStep < 0) {
            g_TeamLogoPanelStep = 0;
        }
    }
    if (editorDelta < 0) {
        g_TeamLogoEditorStep += editorDelta;
        if (g_TeamLogoEditorStep < 0) {
            g_TeamLogoEditorStep = 0;
        }
    }
    slide = g_TeamLogoPanelStep - 0xA;
    if (slide >= 0) {
        if (slide >= 0xC) {
            slide = 0xB;
        }
        x = 0x87;
        y = ((u32)slide * 0x460 >> 5) - 0x137;
        DrawRectOutline(ot, (s16)x, (s16)y, 0x82, 0x104, 0xB4, 0xB4, 0xB4, 0xFF);
        if (g_TeamLogoZoomLevel >= 0x100 && g_TeamLogoPaletteMode == 0) {
            cursorX = x + 1 + g_TeamLogoCursorX * 4;
            cursorY = y + 2 + g_TeamLogoCursorY * 8;
            shade = rsin((g_TeamLogoColorCycleAngle * 2) % 0x1000) / 64 - 0x41;
            DrawRectOutline(ot, (s16)cursorX, (s16)cursorY, (s16)(g_TeamLogoBrushSize * 4), (s16)(g_TeamLogoBrushSize * 8), 0, shade, 0, 0xFF);
        }
        left = (s16)x - (g_TeamLogoZoomSpan < 0x220);
        top = (s16)y;
        if (g_TeamLogoZoomSpan < 0x220) {
            top -= 2;
        }
        right = left + 0x88;
        bottom = top + 0x110;
        scroll = (0x220 - g_TeamLogoZoomSpan) * g_TeamLogoViewX / 272;
        u0 = g_TeamLogoRect.x * 4 - 1 + scroll;
        scroll = (0x220 - g_TeamLogoZoomSpan) * g_TeamLogoViewY / 272;
        v0 = (g_TeamLogoRect.y & 0xFF) - 1 + scroll;
        u1 = u0 + g_TeamLogoZoomSpan / 8;
        v1 = v0 + g_TeamLogoZoomSpan / 8;
        tpage = (g_TeamLogoRect.y >> 4) & 0x10;
        tpage |= (g_TeamLogoRect.x & 0x3FF) >> 6;
        SetDrawClipRect(ot, 0, 0, 0x140, 0x1E0);
        GameDrawTexturedQuad(ot, (s16)left, (s16)top, (s16)right, (s16)top,
            (s16)left, (s16)bottom, (s16)right, (s16)bottom,
            u0, v0, u1, v0,
            u0, v1, u1, v1,
            0x7F, 0x7F, 0x7F, 0x27F, 1, 0, tpage);
        SetDrawClipRect(ot, (s16)(x + 1), (s16)(y + 2), 0x80, 0x100);
    }
    slide = g_TeamLogoPanelStep - 0xE;
    if (slide >= 0) {
        if (slide >= 8) {
            slide = 7;
        }
        x = 0x2F;
        y = ((u32)slide * -0x460 >> 5) + 0x1FB;
        DrawRectOutline(ot, (s16)x, (s16)y, 0x42, 0x84, 0xB4, 0xB4, 0xB4, 0xFF);
        if (g_TeamLogoZoomLevel >= 0x100 && g_TeamLogoGuideMode != 0) {
            cursorX = x + 1 + g_TeamLogoViewX;
            cursorY = y + 2 + g_TeamLogoViewY * 2;
            shade = rsin((g_TeamLogoColorCycleAngle * 2) % 0x1000) / 64 - 0x41;
            if (g_TeamLogoGuideMode == 2) {
                lineX = cursorX + g_TeamLogoCursorX;
                DrawLine(ot, lineX, (s16)(y + 2), lineX, (s16)(y + 0x82), shade, shade, shade, 0xFF);
                lineX = cursorX + g_TeamLogoCursorX + g_TeamLogoBrushSize - 1;
                DrawLine(ot, lineX, (s16)(y + 2), lineX, (s16)(y + 0x82), shade, shade, shade, 0xFF);
                lineY = cursorY + g_TeamLogoCursorY * 2;
                DrawLine(ot, (s16)(x + 1), lineY, (s16)(x + 0x41), lineY, shade, shade, shade, 0xFF);
                lineY = cursorY + (g_TeamLogoCursorY * 2 + 1U);
                DrawLine(ot, (s16)(x + 1), lineY, (s16)(x + 0x41), lineY, shade, shade, shade, 0xFF);
                lineY = cursorY + (g_TeamLogoCursorY + g_TeamLogoBrushSize - 1) * 2;
                DrawLine(ot, (s16)(x + 1), lineY, (s16)(x + 0x41), lineY, shade, shade, shade, 0xFF);
                lineY = cursorY + ((g_TeamLogoCursorY + g_TeamLogoBrushSize - 1) * 2 + 1U);
                DrawLine(ot, (s16)(x + 1), lineY, (s16)(x + 0x41), lineY, shade, shade, shade, 0xFF);
            } else if (g_TeamLogoBrushSize == 1) {
                lineX = cursorX + g_TeamLogoCursorX;
                lineY = cursorY + g_TeamLogoCursorY * 2;
                DrawLine(ot, lineX, lineY, lineX, (s16)(lineY + 1), shade, shade, shade, 0xFF);
            } else {
                DrawRectOutline(ot, (s16)(cursorX + g_TeamLogoCursorX), (s16)(cursorY + g_TeamLogoCursorY * 2), (s16)g_TeamLogoBrushSize, (s16)(g_TeamLogoBrushSize * 2), shade, shade, shade, 0xFF);
            }
            DrawRectOutline(ot, (s16)cursorX, (s16)cursorY, 0x20, 0x40, 0, shade, 0, 0xFF);
        }
        u0 = g_TeamLogoRect.x * 4 - 1;
        v0 = (g_TeamLogoRect.y & 0xFF) - 1;
        u1 = u0 + 0x41;
        v1 = v0 + 0x41;
        clut = GetClut(g_TeamLogoClutRect.x, g_TeamLogoClutRect.y);
        tpage = (g_TeamLogoRect.y >> 4) & 0x10;
        tpage |= (g_TeamLogoRect.x & 0x3FF) >> 6;
        SetDrawClipRect(ot, 0, 0, 0x140, 0x1E0);
        GameDrawTexturedQuad(ot, (s16)x, (s16)y, (s16)(x + 0x41), (s16)y,
            (s16)x, (s16)(y + 0x83), (s16)(x + 0x41), (s16)(y + 0x83),
            u0, v0, u1, v0,
            u0, v1, u1, v1,
            0x7F, 0x7F, 0x7F,
            (u16)clut, 1, 0, tpage);
        SetDrawClipRect(ot, (s16)(x + 1), (s16)(y + 2), 0x40, 0x80);
    }
    /* The palette, the pen colour and the button help. */
    slide = g_TeamLogoEditorStep - 8;
    if (slide >= 0) {
        if (slide > 5) {
            slide = 5;
        }
        x = 0x8A;
        y = ((u32)slide * -0x3C0 >> 5) + 0x1EA;
        cursorX = g_TeamLogoPenColor * 8 + 0x80;
        cursorY = (s16)y - 3;
        if (g_TeamLogoPaletteMode == 1) {
            shade = rsin((g_TeamLogoColorCycleAngle * 2) % 0x1000) / 64 - 0x41;
            DrawRectOutline(ot, (s16)cursorX, (s16)cursorY, 0xD, 0x1A, 0, shade, 0, 0xFF);
        } else {
            DrawRectOutline(ot, (s16)cursorX, (s16)cursorY, 0xD, 0x1A, 0xB4, 0xB4, 0xB4, 0xFF);
        }
        DrawSolidRect(ot, (s16)(cursorX + 1), (s16)(cursorY + 2), 0xB, 0x16, (u8)(g_TeamLogoClut[g_TeamLogoPenColor] << 3), (u8)((g_TeamLogoClut[g_TeamLogoPenColor] >> 2) & 0xF8), (u8)((g_TeamLogoClut[g_TeamLogoPenColor] >> 7) & 0xF8), 0xFF);
        for (i = 0; i < 15; i++) {
            cursorX = x + (i * 8 + 1);
            DrawSolidRect(ot, (s16)cursorX, (s16)(y + 2), 8, 0x10, (u8)((g_TeamLogoSwatches[i] & 0xFF) * 8), (u8)((g_TeamLogoSwatches[i] >> 2) & 0xF8), (u8)((g_TeamLogoSwatches[i] >> 7) & 0xF8), 0xFF);
        }
        DrawRectOutline(ot, (s16)x, (s16)y, 0x7A, 0x14, 0xB4, 0xB4, 0xB4, 0xFF);

        cursorY = y + 0x1C;
        for (i = 0; i < 4; i++) {
            cursorX = x + (i * 0x28 - 0xF);
            if (g_PadType == 0x23) {
                u0 = i * 0xC - 0x30;
                v0 = 0;
                clut = 0x233;
                tpage = 0x1E;
            } else {
                u0 = i * 0xC + 0x60;
                v0 = 0x58;
                clut = 0x1F6;
                tpage = 0x1C;
            }
            u1 = i * 0x24;
            DrawSprite(ot, (s16)(cursorX + 0x13), (s16)(y + 0x22), 0xC, 0x18, (s16)u0, (s16)v0, 0, 0, 0, (u16)clut, 1, 0, tpage);
            DrawSprite(ot, (s16)cursorX, (s16)cursorY, 0x22, 0x32, (s16)u1, 0xC0, 0, 0, 0, 0x1F5, 1, 0, 0x1D);
        }
    }
    slide = g_TeamLogoEditorStep - 7;
    if (slide >= 0) {
        if (slide > 6) {
            slide = 6;
        }
        DrawSprite(ot, (s16)(((u32)slide * 0x250 >> 5) - 0x5F), 0xC0, 0x61, 0x32, 0x90, 0xC0, 0, 0, 0, 0x1F5, 1, 0, 0x1D);
    }
    /* The red, green and blue levels of the pen colour. */
    slide = g_TeamLogoEditorStep - 8;
    if (slide >= 0 && g_TeamLogoExpertMode != 0) {
        s16 numberX;

        if (slide > 5) {
            slide = 5;
        }
        x = ((u32)slide * -0x140 >> 5) + 0x140;
        y = 0xC8;
        cursorY = y + g_TeamLogoColorChannel * 0x30 + 0x11;
        if (g_TeamLogoPaletteMode == 1) {
            shade = rsin((g_TeamLogoColorCycleAngle * 2) % 0x1000) / 64 - 0x41;
            DrawRectOutline(ot, (s16)x, (s16)cursorY, 0x12, 0x15, 0, shade, 0, 0xFF);
        }
        numberX = x;
        numberX -= 0x3F;
        GameDrawNumber(numberX, (s16)(y + 0x14), 3, g_TeamLogoClut[g_TeamLogoPenColor] & 0x1F, 0x7F, 0x7F, 0x7F, 0x244, 0x20);
        GameDrawNumber(numberX, (s16)(y + 0x44), 3, (g_TeamLogoClut[g_TeamLogoPenColor] >> 5) & 0x1F, 0x7F, 0x7F, 0x7F, 0x244, 0x20);
        GameDrawNumber(numberX, (s16)(y + 0x74), 3, (g_TeamLogoClut[g_TeamLogoPenColor] >> 10) & 0x1F, 0x7F, 0x7F, 0x7F, 0x244, 0x20);
        DrawRectOutline(ot, (s16)x, (s16)y, 0x12, 0x26, 0xB4, 0xB4, 0xB4, 0xFF);
        DrawRectOutline(ot, (s16)x, (s16)(y + 0x30), 0x12, 0x26, 0xB4, 0xB4, 0xB4, 0xFF);
        DrawRectOutline(ot, (s16)x, (s16)(y + 0x60), 0x12, 0x26, 0xB4, 0xB4, 0xB4, 0xFF);
        DrawLine(ot, (s16)(x + 1), (s16)(y + 0x11), (s16)(x + 0x11), (s16)(y + 0x11), 0xB4, 0xB4, 0xB4, 0xFF);
        DrawLine(ot, (s16)(x + 1), (s16)(y + 0x12), (s16)(x + 0x11), (s16)(y + 0x12), 0xB4, 0xB4, 0xB4, 0xFF);
        DrawLine(ot, (s16)(x + 1), (s16)(y + 0x41), (s16)(x + 0x11), (s16)(y + 0x41), 0xB4, 0xB4, 0xB4, 0xFF);
        DrawLine(ot, (s16)(x + 1), (s16)(y + 0x42), (s16)(x + 0x11), (s16)(y + 0x42), 0xB4, 0xB4, 0xB4, 0xFF);
        DrawLine(ot, (s16)(x + 1), (s16)(y + 0x71), (s16)(x + 0x11), (s16)(y + 0x71), 0xB4, 0xB4, 0xB4, 0xFF);
        DrawLine(ot, (s16)(x + 1), (s16)(y + 0x72), (s16)(x + 0x11), (s16)(y + 0x72), 0xB4, 0xB4, 0xB4, 0xFF);
        DrawSprite(ot, (s16)(x + 5), (s16)(y + 2), 8, 0x10, 0xD8, 0x18, 0, 0, 0, 0x244, 1, 1, 0x5B);
        DrawSprite(ot, (s16)(x + 5), (s16)(y + 0x32), 8, 0x10, 0x80, 0x18, 0, 0, 0, 0x244, 1, 1, 0x5B);
        DrawSprite(ot, (s16)(x + 5), (s16)(y + 0x62), 8, 0x10, 0x58, 0x18, 0, 0, 0, 0x244, 1, 1, 0x5B);
        DrawSolidRect(ot, (s16)(x + 1), (s16)(y + 2), 0x10, 0x10, 0xC0, 0, 0, 0xFF);
        DrawSolidRect(ot, (s16)(x + 1), (s16)(y + 0x14), 0x10, 0x10, 0, 0, 0, 0xFF);
        DrawSolidRect(ot, (s16)(x + 1), (s16)(y + 0x32), 0x10, 0x10, 0, 0xC0, 0, 0xFF);
        DrawSolidRect(ot, (s16)(x + 1), (s16)(y + 0x44), 0x10, 0x10, 0, 0, 0, 0xFF);
        DrawSolidRect(ot, (s16)(x + 1), (s16)(y + 0x62), 0x10, 0x10, 0, 0, 0xC0, 0xFF);
        DrawSolidRect(ot, (s16)(x + 1), (s16)(y + 0x74), 0x10, 0x10, 0, 0, 0, 0xFF);
    }
    if (panelDelta > 0) {
        g_TeamLogoPanelStep += panelDelta;
        if (g_TeamLogoPanelStep > 25) {
            g_TeamLogoPanelStep = 25;
        }
    }
    if (editorDelta > 0) {
        g_TeamLogoEditorStep += editorDelta;
        if (g_TeamLogoEditorStep > 16) {
            g_TeamLogoEditorStep = 16;
        }
    }
}

void RampTeamLogoCanvas(s32 fadeDelta, s32 zoomDelta) {
    if (fadeDelta > 0) {
        g_TeamLogoFadeLevel += fadeDelta;
        if (g_TeamLogoFadeLevel > 0x100) {
            g_TeamLogoFadeLevel = 0x100;
        }
    } else {
        g_TeamLogoFadeLevel += fadeDelta;
        if (g_TeamLogoFadeLevel < 0x40) {
            g_TeamLogoFadeLevel = 0x40;
        }
    }

    if (zoomDelta > 0) {
        g_TeamLogoZoomLevel += zoomDelta;
        if (g_TeamLogoZoomLevel > 0x100) {
            g_TeamLogoZoomLevel = 0x100;
        }
    } else {
        g_TeamLogoZoomLevel += zoomDelta;
        if (g_TeamLogoZoomLevel < 0) {
            g_TeamLogoZoomLevel = 0;
        }
    }

    g_TeamLogoZoomSpan = 0x220 - g_TeamLogoZoomLevel * 0x110 / 256;
}

void ScrollTeamLogoUp(void) {
    s32 i;
    u32 *base;
    u32 saved[8];

    PlaySoundCue(1);

    base = g_TeamLogoCanvas.words[0];
    for (i = 0; i < 8; i++) {
        saved[i] = base[i];
    }
    for (i = 0; i < 0x1F8; i++) {
        base[i] = base[i + 8];
    }
    for (i = 0; i < 8; i++) {
        base[i + 0x1F8] = saved[i];
    }
}

void ScrollTeamLogoDown(void) {
    s32 i;
    u32 *canvas;
    u32 saved[8];

    PlaySoundCue(1);

    canvas = g_TeamLogoCanvas.words[0];
    for (i = 0; i < 8; i++) {
        saved[i] = canvas[i + 0x1F8];
    }
    for (i = 0x1F7; i >= 0; i--) {
        canvas[i + 8] = canvas[i];
    }
    for (i = 0; i < 8; i++) {
        canvas[i] = saved[i];
    }
}

void ScrollTeamLogoLeft(void) {
    s32 row;
    s32 column;
    u32 *canvas;
    u32 saved[64];

    PlaySoundCue(1);

    canvas = g_TeamLogoCanvas.words[0];
    for (row = 0; row < 64; row++) {
        saved[row] = canvas[row * 8] << 28;
    }
    for (row = 0; row < 64; row++) {
        for (column = 0; column < 7; column++) {
            (canvas + column)[row * 8] = ((canvas + column)[row * 8] >> 4) | ((canvas + column)[row * 8 + 1] << 28);
        }
        canvas[row * 8 + 7] = (canvas[row * 8 + 7] >> 4) | saved[row];
    }
}

void ScrollTeamLogoRight(void) {
    s32 row;
    s32 column;
    u32 *canvas;
    u32 saved[64];

    PlaySoundCue(1);

    canvas = g_TeamLogoCanvas.words[0];
    for (row = 0; row < 64; row++) {
        saved[row] = canvas[row * 8 + 7] >> 28;
    }
    for (row = 0; row < 64; row++) {
        for (column = 7; column > 0; column--) {
            (canvas + column)[row * 8] = ((canvas + column)[row * 8] << 4) | ((canvas + column)[row * 8 - 1] >> 28);
        }
        canvas[row * 8] = (canvas[row * 8] << 4) | saved[row];
    }
}

void FlipTeamLogoVertical(void) {
    s32 row;
    s32 column;
    u32 *canvas;
    u32 word;

    PlaySoundCue(8);

    canvas = g_TeamLogoCanvas.words[0];
    for (row = 0; row < 32; row++) {
        for (column = 0; column < 8; column++) {
            word = (canvas + column)[row * 8];
            (canvas + column)[row * 8] = (canvas + column)[(63 - row) * 8];
            (canvas + column)[(63 - row) * 8] = word;
        }
    }
}
