#include "common.h"
#include "game/render_types.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "psyq/gpu.h"

void DrawText8x8(s32 x, s32 y, const u8 *str, s32 clutIndex) {
    SPRT_8 *prim = SCRATCH_PRIM_CURSOR_AS(SPRT_8);
    s32 cell;
    u8 u, v;

    while (*str != 0) {
        cell = *str++ - ' ';
        if (cell != 0) {
            u = g_Font8x8Cells[cell * 2] * 8;
            v = g_Font8x8Cells[cell * 2 + 1] * 8;
            SetSprt8(prim);
            SetShadeTex(prim, 1);
            prim->x0 = x;
            prim->y0 = y;
            prim->u0 = u;
            prim->v0 = v;
            prim->clut = clutIndex;
            AddPrim(g_DrawBuffer + 0xCC, prim++);
        }
        x += 8;
    }
    SetDrawMode((DrawPacket *)prim, 0, 1, 9, g_DrawModeEnv);
    AddPrim(g_DrawBuffer + 0xCC, prim);
    SCRATCH_PRIM_CURSOR_AS(u8) = (u8 *)prim + sizeof(DrawPacket);
}

void GameDrawText8x8Shaded(s32 x, s32 y, const u8 *str, s32 clutIndex, u8 intensity) {
    SPRT_8 *prim = SCRATCH_PRIM_CURSOR_AS(SPRT_8);
    s32 cell;
    u8 u, v;

    while (*str != 0) {
        cell = *str++ - ' ';
        if (cell != 0) {
            u = g_Font8x8Cells[cell * 2] * 8;
            v = g_Font8x8Cells[cell * 2 + 1] * 8;
            SetSprt8(prim);
            SetSemiTrans(prim, 1);
            prim->x0 = x;
            prim->y0 = y;
            prim->u0 = u;
            prim->v0 = v;
            prim->t.r0 = intensity;
            prim->t.g0 = intensity;
            prim->t.b0 = intensity;
            prim->clut = clutIndex;
            AddPrim(g_DrawBuffer + 0xCC, prim++);
        }
        x += 8;
    }
    SetDrawMode((DrawPacket *)prim, 0, 1, 0x29, g_DrawModeEnv);
    AddPrim(g_DrawBuffer + 0xCC, prim);
    SCRATCH_PRIM_CURSOR_AS(u8) = (u8 *)prim + sizeof(DrawPacket);
}

void DrawText8x8Trans(s32 x, s32 y, u8 *str, s32 clutIndex) {
    SPRT_8 *prim = SCRATCH_PRIM_CURSOR_AS(SPRT_8);
    s32 cell;
    u8 u, v;

    while (*str != 0) {
        cell = *str++ - ' ';
        if (cell != 0) {
            u = g_Font8x8Cells[cell * 2] * 8;
            v = g_Font8x8Cells[cell * 2 + 1] * 8;
            SetSprt8(prim);
            SetShadeTex(prim, 1);
            SetSemiTrans(prim, 1);
            prim->x0 = x;
            prim->y0 = y;
            prim->u0 = u;
            prim->v0 = v;
            prim->clut = clutIndex;
            AddPrim(g_DrawBuffer + 0xCC, prim++);
        }
        x += 8;
    }
    SetDrawMode((DrawPacket *)prim, 0, 1, 0x49, g_DrawModeEnv);
    AddPrim(g_DrawBuffer + 0xCC, prim);
    SCRATCH_PRIM_CURSOR_AS(u8) = (u8 *)prim + sizeof(DrawPacket);
}

void GameDrawProportionalTextShaded(s32 x, s32 y, u8 *str, s32 clutIndex, s32 intensity) {
    SPRT *prim = SCRATCH_PRIM_CURSOR_AS(SPRT);
    u8 c;
    s32 i; /* byte offset of the glyph row for letters, cell number otherwise */
    u8 u, v;

    while (*str != 0) {
        c = *str;
        if (c >= 'v') {
            i = (c - 'v') * 4;
            str++;
            u = g_HighFontU[i];
            v = g_HighFontV[i];
            SetSprt(prim);
            if (intensity == 0x100) {
                SetShadeTex(prim, 1);
            } else {
                SetSemiTrans(prim, 1);
                prim->t.r0 = intensity;
                prim->t.g0 = intensity;
                prim->t.b0 = intensity;
            }
            prim->x0 = x;
            prim->y0 = g_HighFontYOffset[i] + y;
            prim->w = g_HighFontWidth[i];
            prim->h = 12;
            prim->u0 = u;
            prim->v0 = v;
            prim->clut = clutIndex;
            AddPrim(g_DrawBuffer + 0xCC, prim++);
            x += g_WordFontWidth[i];
        } else if (c >= 'a') {
            i = (c - 'a') * 4;
            str++;
            u = g_WordFontU[i];
            v = g_WordFontV[i];
            SetSprt(prim);
            if (intensity == 0x100) {
                SetShadeTex(prim, 1);
            } else {
                SetSemiTrans(prim, 1);
                prim->t.r0 = intensity;
                prim->t.g0 = intensity;
                prim->t.b0 = intensity;
            }
            prim->x0 = x;
            prim->y0 = y;
            prim->w = g_WordFontWidth[i];
            prim->h = 12;
            prim->u0 = u;
            prim->v0 = v;
            prim->clut = clutIndex;
            AddPrim(g_DrawBuffer + 0xCC, prim++);
            x += g_WordFontAdvance[i];
        } else {
            i = c - ' ';
            str++;
            if (i != 0) {
                u = g_PropFontU[i * 2];
                v = g_PropFontU[i * 2 + 1];
                SetSprt(prim);
                if (intensity == 0x100) {
                    SetShadeTex(prim, 1);
                } else {
                    SetSemiTrans(prim, 1);
                    prim->t.r0 = intensity;
                    prim->t.g0 = intensity;
                    prim->t.b0 = intensity;
                }
                prim->x0 = x;
                prim->y0 = y;
                prim->w = 12;
                prim->h = 12;
                prim->u0 = u;
                prim->v0 = v;
                prim->clut = clutIndex;
                AddPrim(g_DrawBuffer + 0xCC, prim++);
            }
            x += 12;
        }
    }
    SetDrawMode((DrawPacket *)prim, 0, 1, 0x29, g_DrawModeEnv);
    AddPrim(g_DrawBuffer + 0xCC, prim);
    SCRATCH_PRIM_CURSOR_AS(u8) = (u8 *)prim + sizeof(DrawPacket);
}

/* Opaque wrapper over GameDrawProportionalTextShaded: intensity 0x100 selects
 * the raw-texture (SetShadeTex) path instead of a modulated, semi-transparent
 * one. */
void DrawProportionalText(s32 x, s32 y, u8 *str, s32 clutIndex) {
    GameDrawProportionalTextShaded(x, y, str, clutIndex, 0x100);
}

/* SPRT, 20 bytes: a raw (SetShadeTex) textured sprite linked into `ot`.
 * Returns the advanced packet cursor. */
u8 *GameQueueSprite(
    void *ot,
    u8 *prim,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    s32 u,
    s32 v,
    s32 clutIndex) {
    SPRT *sprt = (SPRT *)prim;

    SetSprt(sprt);
    SetShadeTex(sprt, 1);
    sprt->x0 = x;
    sprt->y0 = y;
    sprt->w = w;
    sprt->h = h;
    sprt->u0 = u;
    sprt->v0 = v;
    sprt->clut = clutIndex;
    prim += sizeof(SPRT);
    AddPrim(ot, sprt);
    return prim;
}

/* SPRT, 20 bytes: a textured sprite modulated by `intensity` on all three
 * channels (no SetShadeTex, so the texel is shaded). */
u8 *GameQueueShadedSprite(
    void *ot,
    u8 *prim,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    s32 u,
    s32 v,
    s32 clutIndex,
    s32 intensity) {
    SPRT *sprt = (SPRT *)prim;

    SetSprt(sprt);
    sprt->x0 = x;
    sprt->y0 = y;
    sprt->w = w;
    sprt->h = h;
    sprt->u0 = u;
    sprt->v0 = v;
    sprt->t.r0 = intensity;
    sprt->t.g0 = intensity;
    sprt->t.b0 = intensity;
    sprt->clut = clutIndex;
    prim += sizeof(SPRT);
    AddPrim(ot, sprt);
    return prim;
}

/* SPRT, 20 bytes: GameQueueShadedSprite plus SetSemiTrans. */
u8 *GameQueueShadedSpriteTrans(
    void *ot,
    u8 *prim,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    s32 u,
    s32 v,
    s32 clutIndex,
    s32 intensity) {
    SPRT *sprt = (SPRT *)prim;

    SetSprt(sprt);
    SetSemiTrans(sprt, 1);
    sprt->x0 = x;
    sprt->y0 = y;
    sprt->w = w;
    sprt->h = h;
    sprt->u0 = u;
    sprt->v0 = v;
    sprt->t.r0 = intensity;
    sprt->t.g0 = intensity;
    sprt->t.b0 = intensity;
    sprt->clut = clutIndex;
    prim += sizeof(SPRT);
    AddPrim(ot, sprt);
    return prim;
}

/* SPRT, 20 bytes: GameQueueSprite plus SetSemiTrans. */
u8 *GameQueueSpriteTrans(
    void *ot,
    u8 *prim,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    s32 u,
    s32 v,
    s32 clutIndex) {
    SPRT *sprt = (SPRT *)prim;

    SetSprt(sprt);
    SetSemiTrans(sprt, 1);
    SetShadeTex(sprt, 1);
    sprt->x0 = x;
    sprt->y0 = y;
    sprt->w = w;
    sprt->h = h;
    sprt->u0 = u;
    sprt->v0 = v;
    sprt->clut = clutIndex;
    prim += sizeof(SPRT);
    AddPrim(ot, sprt);
    return prim;
}

/* TILE, 16 bytes: a semi-transparent solid rectangle linked into `ot`.
 * Returns the advanced packet cursor. */
u8 *GameQueueTileTrans(
    void *ot,
    u8 *prim,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    s32 r,
    s32 g,
    s32 b) {
    TILE *tile = (TILE *)prim;

    SetTile(tile);
    SetSemiTrans(tile, 1);
    tile->x0 = x;
    tile->y0 = y;
    tile->w = w;
    tile->h = h;
    tile->t.r0 = r;
    tile->t.g0 = g;
    tile->t.b0 = b;
    prim += sizeof(TILE);
    AddPrim(ot, tile);
    return prim;
}

/* LINE_F2, 16 bytes: one flat-shaded line, linked into `ot`. Returns the
 * advanced packet cursor. */
u8 *GameQueueLine(
    void *ot,
    u8 *prim,
    s32 x0,
    s32 y0,
    s32 x1,
    s32 y1,
    s32 r,
    s32 g,
    s32 b) {
    LINE_F2 *line = (LINE_F2 *)prim;

    SetLineF2(line);
    line->x0 = x0;
    line->y0 = y0;
    line->x1 = x1;
    line->y1 = y1;
    line->t.r0 = r;
    line->t.g0 = g;
    line->t.b0 = b;
    prim += sizeof(LINE_F2);
    AddPrim(ot, line);
    return prim;
}
