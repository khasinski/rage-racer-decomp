#include "common.h"
#include "game/prim.h"
#include "game/render_types.h"
#include "game/scratchpad.h"
#include "psyq/gpu.h"

void SetDrawClipRect(ot, x, y, w, h)
    void *ot;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
{
    DrawPacket *prim = SCRATCH_PRIM_CURSOR_AS(DrawPacket);
    Rect rect;

    if (x + w <= 0) {
        return;
    }
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (x >= 320) {
        return;
    }
    if (x + w >= 320) {
        w = 320 - x;
    }
    if (y + h <= 0) {
        return;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (y >= 480) {
        return;
    }
    if (y + h >= 480) {
        h = 480 - y;
    }
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    SetDrawArea(prim, &rect);
    AddPrim(ot, prim++);
    SCRATCH_PRIM_CURSOR_AS(DrawPacket) = prim;
}

void DrawSprite(ot, x, y, w, h, u, v, r, g, b, clutIndex, shadeTex, semiTrans, flags)
    void *ot;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u16 u;
    u16 v;
    u8 r;
    u8 g;
    u8 b;
    u16 clutIndex;
    s32 shadeTex;
    s32 semiTrans;
    u16 flags;
{
    SPRT *prim = SCRATCH_PRIM_CURSOR_AS(SPRT);

    SetSprt(prim);
    SetShadeTex(prim, shadeTex);
    SetSemiTrans(prim, semiTrans);
    prim->x0 = x;
    prim->y0 = y;
    prim->w = w;
    prim->h = h;
    prim->u0 = u;
    prim->v0 = v;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    prim->clut = ((clutIndex / 20 + 0x1E0) << 6) + clutIndex % 20;
    AddPrim(ot, prim++);

    if (!(flags & 0x80)) {
        prim = (SPRT *)QueueDrawModePrim(ot, (u8 *)prim, flags);
    }
    SCRATCH_PRIM_CURSOR_AS(SPRT) = prim;
}

void DrawFlatTriangle(ot, x0, y0, x1, y1, x2, y2, r, g, b, semiTrans, flags)
    void *ot;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    u8 r;
    u8 g;
    u8 b;
    s32 semiTrans;
    u16 flags;
{
    POLY_F3 *prim = SCRATCH_PRIM_CURSOR_AS(POLY_F3);

    SetPolyF3(prim);
    SetSemiTrans(prim, semiTrans);
    prim->x0 = x0;
    prim->y0 = y0;
    prim->x1 = x1;
    prim->y1 = y1;
    prim->x2 = x2;
    prim->y2 = y2;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    AddPrim(ot, prim++);

    if (!(flags & 0x80)) {
        prim = (POLY_F3 *)QueueDrawModePrim(ot, (u8 *)prim, flags);
    }
    SCRATCH_PRIM_CURSOR_AS(POLY_F3) = prim;
}

void DrawFlatQuad(ot, x0, y0, x1, y1, x2, y2, x3, y3, r, g, b, semiTrans, flags)
    void *ot;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    s16 x3;
    s16 y3;
    u8 r;
    u8 g;
    u8 b;
    s32 semiTrans;
    u16 flags;
{
    POLY_F4 *prim = SCRATCH_PRIM_CURSOR_AS(POLY_F4);

    SetPolyF4(prim);
    SetSemiTrans(prim, semiTrans);
    prim->x0 = x0;
    prim->y0 = y0;
    prim->x1 = x1;
    prim->y1 = y1;
    prim->x2 = x2;
    prim->y2 = y2;
    prim->x3 = x3;
    prim->y3 = y3;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    AddPrim(ot, prim++);

    if (!(flags & 0x80)) {
        prim = (POLY_F4 *)QueueDrawModePrim(ot, (u8 *)prim, flags);
    }
    SCRATCH_PRIM_CURSOR_AS(POLY_F4) = prim;
}

/*
 * Packs a POLY_FT4 (textured quad) at the scratchpad cursor and links it into
 * the ordering table. clutIndex is a linear palette slot turned into VRAM clut
 * coordinates: 20 cluts per row starting at y = 0x1E0.
 */
void GameDrawTexturedQuad(ot, x0, y0, x1, y1, x2, y2, x3, y3, u0, v0, u1, v1, u2, v2, u3, v3, r, g, b, clutIndex, shadeTex, semiTrans, tpage)
    void *ot;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    s16 x3;
    s16 y3;
    u8 u0;
    u8 v0;
    u8 u1;
    u8 v1;
    u8 u2;
    u8 v2;
    u8 u3;
    u8 v3;
    u8 r;
    u8 g;
    u8 b;
    u16 clutIndex;
    s32 shadeTex;
    s32 semiTrans;
    u16 tpage;
{
    POLY_FT4 *prim = SCRATCH_PRIM_CURSOR_AS(POLY_FT4);

    SetPolyFT4(prim);
    SetShadeTex(prim, shadeTex);
    SetSemiTrans(prim, semiTrans);
    prim->x0 = x0;
    prim->y0 = y0;
    prim->x1 = x1;
    prim->y1 = y1;
    prim->x2 = x2;
    prim->y2 = y2;
    prim->x3 = x3;
    prim->y3 = y3;
    prim->u0 = u0;
    prim->v0 = v0;
    prim->u1 = u1;
    prim->v1 = v1;
    prim->u2 = u2;
    prim->v2 = v2;
    prim->u3 = u3;
    prim->v3 = v3;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    prim->tpage = tpage;
    prim->clut = ((clutIndex / 20 + 0x1E0) << 6) + clutIndex % 20;
    AddPrim(ot, prim++);
    SCRATCH_PRIM_CURSOR_AS(POLY_FT4) = prim;
}

void DrawSolidRect(ot, x, y, w, h, r, g, b, alpha)
    void *ot;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u8 r;
    u8 g;
    u8 b;
    u8 alpha;
{
    TILE *prim = SCRATCH_PRIM_CURSOR_AS(TILE);

    SetTile(prim);
    SetSemiTrans(prim, alpha != 0xFF);
    prim->x0 = x;
    prim->y0 = y;
    prim->w = w;
    prim->h = h;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    AddPrim(ot, prim++);

    if (alpha != 0xFF) {
        prim = (TILE *)QueueDrawModePrim(ot, (u8 *)prim, alpha);
    }
    SCRATCH_PRIM_CURSOR_AS(TILE) = prim;
}

void DrawLine(ot, x0, y0, x1, y1, r, g, b, alpha)
    void *ot;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    u8 r;
    u8 g;
    u8 b;
    u8 alpha;
{
    LINE_F2 *prim = SCRATCH_PRIM_CURSOR_AS(LINE_F2);

    SetLineF2(prim);
    SetSemiTrans(prim, alpha != 0xFF);
    prim->x0 = x0;
    prim->y0 = y0;
    prim->x1 = x1;
    prim->y1 = y1;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    AddPrim(ot, prim++);

    if (alpha != 0xFF) {
        prim = (LINE_F2 *)QueueDrawModePrim(ot, (u8 *)prim, alpha);
    }
    SCRATCH_PRIM_CURSOR_AS(LINE_F2) = prim;
}

void DrawPolyLine3(ot, x0, y0, x1, y1, x2, y2, r, g, b, alpha)
    void *ot;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    u8 r;
    u8 g;
    u8 b;
    u8 alpha;
{
    LINE_F3 *prim = SCRATCH_PRIM_CURSOR_AS(LINE_F3);

    SetLineF3(prim);
    SetSemiTrans(prim, alpha != 0xFF);
    prim->x0 = x0;
    prim->y0 = y0;
    prim->x1 = x1;
    prim->y1 = y1;
    prim->x2 = x2;
    prim->y2 = y2;
    prim->t.r0 = r;
    prim->t.g0 = g;
    prim->t.b0 = b;
    AddPrim(ot, prim++);

    if (alpha != 0xFF) {
        prim = (LINE_F3 *)QueueDrawModePrim(ot, (u8 *)prim, alpha);
    }
    SCRATCH_PRIM_CURSOR_AS(LINE_F3) = prim;
}

void DrawGradientLine(ot, x0, y0, x1, y1, r0, g0, b0, r1, g1, b1, alpha)
    void *ot;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 r1;
    u8 g1;
    u8 b1;
    u8 alpha;
{
    LINE_G2 *prim = SCRATCH_PRIM_CURSOR_AS(LINE_G2);

    SetLineG2(prim);
    SetSemiTrans(prim, alpha != 0xFF);
    prim->x0 = x0;
    prim->y0 = y0;
    prim->x1 = x1;
    prim->y1 = y1;
    prim->t.r0 = r0;
    prim->t.g0 = g0;
    prim->t.b0 = b0;
    prim->r1 = r1;
    prim->g1 = g1;
    prim->b1 = b1;
    AddPrim(ot, prim++);

    if (alpha != 0xFF) {
        prim = (LINE_G2 *)QueueDrawModePrim(ot, (u8 *)prim, alpha);
    }
    SCRATCH_PRIM_CURSOR_AS(LINE_G2) = prim;
}

void DrawRectOutline(ot, x, y, w, h, r, g, b, alpha)
    void *ot;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u8 r;
    u8 g;
    u8 b;
    u8 alpha;
{
    w--;
    h--;

    DrawLine(ot, x, y, (s16)(x + w), y, r, g, b, alpha);
    DrawLine(ot, x, (s16)(y + 1), (s16)(x + w), (s16)(y + 1), r, g, b, alpha);
    DrawLine(ot, x, (s16)(y + 2), x, (s16)(y + h - 2), r, g, b, alpha);
    DrawLine(ot, (s16)(x + w), (s16)(y + 2), (s16)(x + w), (s16)(y + h - 2), r, g, b, alpha);
    DrawLine(ot, x, (s16)(y + h), (s16)(x + w), (s16)(y + h), r, g, b, alpha);
    DrawLine(ot, x, (s16)(y + h - 1), (s16)(x + w), (s16)(y + h - 1), r, g, b, alpha);
}
