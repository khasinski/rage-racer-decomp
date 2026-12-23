#include "common.h"
#include "game/prim.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/render_internal.h"


void DrawSmallText(x, y, str, r, g, b, clut, flags)
    s16 x;
    s16 y;
    const char *str;
    u8 r;
    u8 g;
    u8 b;
    u16 clut;
    u8 flags;
{
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    u8 fixed;
    s32 idx;
    s16 u;
    s16 v;
    s16 w;
    u8 c;

    while (*str) {
        fixed = flags & 0x80;
        c = *str++;
        switch (c) {
        case ' ':
            x += 6;
            continue;
        case '/':
            idx = 0x24;
            break;
        case '.':
            idx = 0x25;
            break;
        case ',':
            idx = 0x26;
            break;
        case '"':
            idx = 0x27;
            break;
        case '\'':
            idx = 0x28;
            break;
        case '-':
            idx = 0x29;
            break;
        case 0x81:
            switch (*str++) {
            case 0x9b:
                idx = 0x2a;
                break;
            case 0xa0:
                idx = 0x2b;
                break;
            case 0x7e:
                idx = 0x2c;
                break;
            case 0xa2:
                idx = 0x2d;
                break;
            default:
                continue;
            }
            break;
        default:
            if (c < '0') {
                continue;
            }
            if (c < ':') {
                idx = c - '0';
            } else if (c < 'A') {
                continue;
            } else if (c < '[') {
                idx = c - '7';
            } else {
                continue;
            }
        }

        w = fixed ? 6 : g_SmallFontGlyphs[idx].width;
        u = fixed ? (idx % 42) * 6 : g_SmallFontGlyphs[idx].u;
        v = fixed ? (idx / 42) * 12 : g_SmallFontGlyphs[idx].v;

        DrawSprite(ot + 1, x, y, w, 12, u, v, r, g, b, clut, 0, 1, 0x80);
        x += w;
    }

    SCRATCH_PRIM_CURSOR_AS(void) =
        QueueDrawModePrim(ot + 1, SCRATCH_PRIM_CURSOR_AS(void), (flags & 0x7F) + 27);
}


void DrawLargeText(x, y, str, r, g, b, clut, flags)
    s16 x;
    s16 y;
    u8 *str;
    u8 r;
    u8 g;
    u8 b;
    u16 clut;
    u8 flags;
{
    u8 fixed;
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    s32 idx;
    s16 u;
    s16 v;
    s16 w;
    u8 c;

    while (*str) {
        fixed = flags & 0x80;
        c = *str++;
        switch (c) {
        case ' ':
            x += 8;
            continue;
        case '.':
            idx = 0x24;
            break;
        case '-':
            idx = 0x25;
            break;
        case '!':
            idx = 0x26;
            break;
        case '?':
            idx = 0x27;
            break;
        case '@':
            idx = 0x28;
            break;
        case '/':
            idx = 0x2b;
            break;
        case ',':
            idx = 0x2c;
            break;
        case '"':
            idx = 0x2d;
            break;
        case '\'':
            idx = 0x2e;
            break;
        case ':':
            idx = 0x30;
            break;
        default:
            if (c < '0') {
                continue;
            }
            if (c < ':') {
                idx = c - '0';
            } else if (c < 'A') {
                continue;
            } else if (c < '[') {
                idx = c - '7';
            } else {
                continue;
            }
        }

        w = fixed ? 8 : g_LargeFontGlyphs[idx].width;
        u = fixed ? (idx % 32) * 8 : g_LargeFontGlyphs[idx].u;
        v = fixed ? (idx / 32) * 16 + 24 : g_LargeFontGlyphs[idx].v;

        DrawSprite(ot + 1, x, y, w, 16, u, v, r, g, b, clut, 0, 1, 0x80);
        x += w;
    }

    SCRATCH_PRIM_CURSOR_AS(void) =
        QueueDrawModePrim(ot + 1, SCRATCH_PRIM_CURSOR_AS(void), (flags & 0x7f) + 27);
}


s32 GameDrawNumber(x, y, flags, value, r, g, b, clut, tpage)
    s16 x;
    s16 y;
    s32 flags;
    u32 value;
    u8 r;
    u8 g;
    u8 b;
    u16 clut;
    u8 tpage;
{
    u8 digits[11];
    u32 *ot;
    s16 width;
    s16 height;
    s16 v;
    s32 i;
    s32 digit;
    s32 drawn;

    i = 9;
    if (flags & 8) {
        ot = SCRATCH_OT_BASE_AS(u32) + 1;
    } else {
        ot = SCRATCH_OT_BASE_AS(u32);
    }

    height = 16;
    if (flags & 4) {
        width = 8;
        v = 0xDC;
    } else {
        width = flags & 1 ? 8 : 6;
        height = flags & 1 ? 16 : 12;
        v = flags & 1 ? 24 : 0;
    }

    for (digit = 0; digit <= i; digit++) {
        digits[i - digit] = value % 10;
        value /= 10;
    }

    digits[10] = 0xFF;
    i = 0;
    while (digits[i] == 0 && digits[i + 1] != 0xFF) {
        digits[i] = ' ';
        i++;
    }

    drawn = 0;
    if (flags & 2) {
        i = 0;
    }

    while (digits[i] != 0xFF) {
        if (digits[i] == ' ') {
            x += width;
            i++;
        } else {
            DrawSprite(ot, x, y, width, height, digits[i] * width, v, r, g, b, clut, 0, 1, 0x80);
            i++;
            x += width;
            drawn++;
        }
    }

    SCRATCH_PRIM_CURSOR_AS(void) =
        QueueDrawModePrim(ot, SCRATCH_PRIM_CURSOR_AS(void), tpage + 27);
    return drawn;
}


void DrawBitPatternOverlay(s32 pattern) {
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    u8 *row = g_MenuOverlayPatternTable;
    s32 i;
    s32 bit;
    s16 x;
    s16 y;

    if (pattern == 0) {
        return;
    }

    if (pattern < 0) {
        if (g_AnimTimer % 6U == 0) {
            g_MenuOverlayPatternAnimOffset += 8;
        }
        if (row[g_MenuOverlayPatternAnimOffset + 7] != 0) {
            g_MenuOverlayPatternAnimOffset = 0x10;
        }
        row += g_MenuOverlayPatternAnimOffset;
    } else {
        row += (pattern - 1) * 8;
    }

    y = 0x150;
    for (i = 0; i < 6; i++) {
        x = 0x22;
        for (bit = 0; bit < 8; bit++) {
            if ((*row << bit) & 0x80) {
                DrawSprite(ot + 1, x, y, 4, 8, 0xFC, 0, 0, 0, 0, 0x244, 1, 1, 0x80);
            }
            x += 4;
        }
        y += 8;
        row++;
    }

    for (i = 0; i < 16; i++) {
        DrawSprite(ot + 1, (s16)(0x4C + i * 5), 0x33, 4, 8, 0xFC, 0, 0, 0, 0, 0x244, 1, 1, 0x80);
    }

    SCRATCH_PRIM_CURSOR_AS(void) = QueueDrawModePrim(ot + 1, SCRATCH_PRIM_CURSOR_AS(void), 0x39);
}
