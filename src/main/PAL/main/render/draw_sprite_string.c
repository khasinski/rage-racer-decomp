#include <sys/types.h>

#include "common.h"
#include "game/prim.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/render_types.h"
#include "game/scratchpad.h"
#include "psyq/gpu.h"

void DrawSpriteString(long x, long y, u_char *str, long clutIndex) {
    SPRT *prim = SCRATCH_PRIM_CURSOR_AS(SPRT);
    long cell;
    u_char u, v;

    while (*str != 0) {
        cell = *str++ - ' ';
        if (cell != 0) {
            u = g_SpriteFontU[cell * 2];
            v = g_SpriteFontU[cell * 2 + 1];
            SetSprt(prim);
            SetShadeTex(prim, 1);
            prim->x0 = x;
            prim->y0 = y;
            prim->u0 = u;
            prim->v0 = v;
            prim->w = g_SpriteFontWidth[cell];
            prim->h = 24;
            prim->clut = clutIndex;
            AddPrim(g_DrawBuffer + 0xCC, prim++);
        }
        x += g_SpriteFontWidth[cell];
    }
    SetDrawMode((DrawPacket *)prim, 0, 1, 0x1D, g_DrawModeEnv);
    AddPrim(g_DrawBuffer + 0xCC, prim);
    SCRATCH_PRIM_CURSOR_AS(u_char) = (u_char *)prim + sizeof(DrawPacket);
}
