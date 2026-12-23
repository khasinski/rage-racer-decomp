#include "common.h"
#include "game/prim.h"
#include "game/race.h"
#include "game/save_internal.h"
#include "game/fmv_internal.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/screens.h"
#include "game/state.h"
#include "game/vector.h"
#include "psyq/gpu.h"

/* Where the marquee wraps, in quarter pixels. */
#if defined(VERSION_JAPAN)
#define MARQUEE_END (-0x90)
#define MARQUEE_START 0xC0
#else
#define MARQUEE_END (-0x9C)
#define MARQUEE_START 0xF0
#endif

void DrawRaceOptionMenu(s32 cursorRow) {
    u8 *ot;
    u8 *cursor;
    POLY_FT4 *first;
    /* MATCHING: unpinned, `first` and `banner` trade registers. */
    register POLY_FT4 *banner asm("$17");
    s32 frame;
    s32 y;
    s32 wave;

    ot = g_DrawBuffer + 0xCC;
    cursor = SCRATCH_PRIM_CURSOR_AS(u8);
    SetSprt(cursor);
    SetShadeTex(cursor, 0);
    ((SPRT *)cursor)->x0 = 0x8C;
    ((SPRT *)cursor)->y0 = 0x5A;
    ((SPRT *)cursor)->w = 0x28;
    ((SPRT *)cursor)->h = 8;
    ((SPRT *)cursor)->u0 = 0xD8;
    ((SPRT *)cursor)->v0 = 0x38;
    ((SPRT *)cursor)->clut = 0x7893;
    if (g_RaceOptionScroll0 & 0x10) {
        ((SPRT *)cursor)->t.r0 = 0x80;
        ((SPRT *)cursor)->t.g0 = 0x80;
        ((SPRT *)cursor)->t.b0 = 0x80;
    } else {
        ((SPRT *)cursor)->t.r0 = 0x40;
        ((SPRT *)cursor)->t.g0 = 0x40;
        ((SPRT *)cursor)->t.b0 = 0x40;
    }
    AddPrim(ot, ((SPRT *)cursor)++);

    g_RaceOptionScroll0 -= 4;
    g_RaceOptionScroll1 -= 4;
    if (g_RaceOptionScroll0 >> 2 < MARQUEE_END) {
        g_RaceOptionScroll0 = MARQUEE_START;
    }
    if (g_RaceOptionScroll1 >> 2 < MARQUEE_END) {
        g_RaceOptionScroll1 = MARQUEE_START;
    }

#if defined(VERSION_JAPAN)
    /* MATCHING: the other branch gives this same code but for g_SceneTimer being
     * read two instructions later; the pin and the two barriers move it back. */
    {
        register s16 scroll;
        register char *marquee asm("$16");
        u8 *next = QueueDrawAreaPrim(ot, (DrawPacket *)cursor, 0, 0, 0x140, 0xF0);
        {
            register s32 textY = 0x8A;
            register s32 clut = 0x7811;

            asm("" : "=r"(textY), "=r"(clut) : "0"(textY), "1"(clut));
            cursor = SCRATCHPAD_BYTES;
            scroll = g_RaceOptionScroll0;
            frame = g_SceneTimer;
            marquee = g_RaceOptionMarquee[0][0];
            SCRATCH_PRIM_CURSOR_AS(u8) = next;
            frame = (frame & 3) * sizeof(g_RaceOptionMarquee[0]);
            DrawText8x8((scroll >> 2) + 0xA0, textY, &marquee[frame], clut);
        }
        {
            register s32 textY = 0x8A;

            asm("" : "=r"(textY) : "0"(textY));
            marquee += sizeof(g_RaceOptionMarquee[0][0]);
            DrawText8x8((g_RaceOptionScroll1 >> 2) + 0xA0, textY, &marquee[frame], 0x7811);
        }
    }
#else
    SCRATCH_PRIM_CURSOR_AS(u8) = QueueDrawAreaPrim(ot, (DrawPacket *)cursor, 0, 0, 0x140, 0xF0);
    frame = g_SceneTimer & 3;
    DrawText8x8((g_RaceOptionScroll0 >> 2) + 0xA0, 0x8A, g_RaceOptionMarquee[frame][0], 0x7811);
    DrawText8x8((g_RaceOptionScroll1 >> 2) + 0xA0, 0x8A, g_RaceOptionMarquee[frame][1], 0x7811);
#endif
    cursor = SCRATCH_PRIM_CURSOR_AS(u8);
    cursor = QueueDrawAreaPrim(ot, (DrawPacket *)cursor, 0x72, 0x8A, 0x5C, 0xC);

    cursor = GameQueueSprite(ot, cursor, 0x88, 0x6A, 0x30, 8, 0xD0, 0x10, 0x7893);
    if (g_GrandPrixMode != 0) {
        cursor = GameQueueSprite(ot, cursor, 0x88, 0x74, 0x30, 8, 0xA0, 0x28, 0x7893);
        cursor = GameQueueSprite(ot, cursor, 0x84, 0x7E, 0x30, 8, 0xD0, 0x28, 0x7893);
        cursor = GameQueueSprite(
            ot, cursor, 0xB8, 0x7E, 8, 8, g_CourseProgress->retriesRemaining * 8, 0, 0x78CC);
        cursor = GameQueueSprite(ot, cursor, 0x78, 0x7E, 8, 8, 0xD8, 8, 0x78CC);
        cursor = GameQueueSprite(ot, cursor, 0xC0, 0x7E, 8, 8, 0xE8, 8, 0x78CC);
    } else {
        cursor = GameQueueSprite(ot, cursor, 0x85, 0x74, 0x38, 8, 0xA0, 0x40, 0x7893);
        cursor = GameQueueSprite(ot, cursor, 0x90, 0x7E, 0x28, 8, 0xD8, 0x40, 0x7893);
    }

    y = cursorRow * 10 + 0x68;
    cursor = AddTilePrim(ot, cursor, 0x80, y, 0x40, 1, 0xFF, 0xFF, 0);
    cursor = AddTilePrim(ot, cursor, 0x80, y + 0xB, 0x40, 1, 0xFF, 0xFF, 0);
    cursor = AddTilePrim(ot, cursor, 0x80, y, 1, 0xB, 0xFF, 0xFF, 0);
    cursor = AddTilePrim(ot, cursor, 0xBF, y, 1, 0xB, 0xFF, 0xFF, 0);

    cursor = GameQueueTileTrans(ot, cursor, 0x70, 0x50, 0x60, 0x48, 8, 8, 8);
    first = (POLY_FT4 *)GameQueueTileTrans(ot, cursor, 0x70, 0x50, 0x60, 0x48, 8, 8, 8);
    g_RaceOptionPulseAngle += 0x20;
    banner = first;
    SetPolyFT4(banner);
    banner->t.r0 = 0x60;
    banner->t.g0 = 0x60;
    banner->t.b0 = 0x60;
    g_RaceOptionPulseAngle &= 0xFFF;
    banner->x0 = banner->x2 = 0xA0 - rcos(g_RaceOptionPulseAngle) * 0x2C / 4096;
    banner->y0 = banner->y1 = 0x58;
    g_RaceOptionPulseAngle &= 0xFFF;
    wave = rcos(g_RaceOptionPulseAngle) * 0x2C / 4096;
    banner = first + 1;
    first->x1 = first->x3 = wave + 0xA0;
    first->y2 = first->y3 = 0x90;
    first->u0 = 0xA8;
    first->v0 = 0xA8;
    first->u1 = 0xFF;
    first->v1 = 0xA8;
    first->u2 = 0xA8;
    first->v2 = 0xE0;
    first->u3 = 0xFF;
    first->v3 = 0xE0;
    first->clut = 0x784B;
    first->tpage = 9;
    AddPrim(g_DrawBuffer + 0xCC, first);
    SCRATCH_PRIM_CURSOR_AS(u8) = QueueDrawModePrim(g_DrawBuffer + 0xCC, (u8 *)banner, 9);
}
