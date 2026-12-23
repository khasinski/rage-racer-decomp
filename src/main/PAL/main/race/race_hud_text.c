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

/* Which of the two frame buffers is being drawn, 0 or 1; the main loop sets
 * it beside g_DrawBuffer. Here it turns into the 240-line y bias of the
 * drawing-area rect. */
u8 *QueueDrawAreaPrim(void *ot, DrawPacket *packet, s16 x, s16 y, s32 w, s32 h) {
    Rect rect;

    rect.x = x;
    rect.y = y + g_FrameParity * 240;
    rect.w = w;
    rect.h = h;
    SetDrawArea(packet, &rect);
    AddPrim(ot, packet++);
    return (u8 *)packet;
}

void BuildTileStrips(void) {
    RenderBufferAddress *buffers;
    RenderBufferAddress *strip;
    s32 buffer;
    s32 row;
    s32 column;
    s32 index;
    s32 color;

    buffers = g_TileStripBuffers;
    buffers[0].bytes = g_TileStripStorage;
    g_TileStripBuffers[1].bytes = g_TileStripStorage + 12000;
    DrawSync(0);

    color = 0x20;
    for (buffer = 0, strip = buffers; buffer < 2; buffer++, strip++) {
        for (row = 0; row < 16; row++) {
            for (column = 0; column < 32; column++) {
                index = row * 32 + column;
                SetTile(&strip->tile[index]);
                strip->tile[index].w = 2;
                strip->tile[index].h = 1;
                strip->tile[index].x0 = 0xCD - column * 3;
                strip->tile[index].y0 = 0x5A + row * 2;
                strip->tile[index].t.r0 = color;
                strip->tile[index].t.g0 = color;
                strip->tile[index].t.b0 = color;
                if (index > 0) {
                    AddPrim(&strip->tile[index - 1], &strip->tile[index]);
                }
            }
        }
    }
}

void DrawStartCountdown(s32 sceneTimer) {
    s32 phase;
    s32 step;
    s32 row;
    s32 column;
    u32 pattern;
    TILE *tiles;
    CVec *colors;
    u32 *blank;
    u32 *digits;
    u32 *digit;
    s32 leaving;
    s16 boardY;
    u8 *next;
    u8 *cursor;
    SPRT *sprite;
    SPRT *done;
    u8 *orderingTable;

    orderingTable = g_DrawBuffer + 0xD0;
    if (sceneTimer < 105 || sceneTimer - 90 >= 210) {
        return;
    }

    /* 0 = all lamps lit, 1..4 = the patterns in turn, -1 = the board leaves */
    phase = (sceneTimer - 90) / 30;
    if (phase < 0) {
        phase = 0;
    } else if (phase >= 5) {
        phase = -1;
    }

    step = sceneTimer % 30 / 2;
    if (phase == 4 || phase < 0) {
        step = (sceneTimer & 2) * 4;
    } else if (phase == 0) {
        step = 0;
    } else if (step >= 8) {
        step = 8;
    } else if (step <= 0) {
        step = 0;
    }

    /* 16 rows of 32 lamps, one bit each; a new pattern spreads out from the
     * middle rows as an inverted band. */
    tiles = g_TileStripBuffers[g_FrameParity].tile;
    row = 0;
    leaving = phase < row;
    blank = g_CountdownDigitPatterns;
    digits = blank - 64;
    for (; row < 16; row++) {
        digit = digits + phase * 16;
        if (phase == 0) {
            pattern = -1;
        } else if (leaving) {
            pattern = blank[row];
        } else {
            pattern = digit[row];
        }
        if (row > 7 - step && row < step + 8) {
            pattern = ~pattern;
        }
        for (column = 0; column < 32; column++) {
            *(CVec *)&tiles[row * 32 + column].t.r0 =
                (colors = &g_CountdownCellColors[(phase == 4 || leaving) * 2])[pattern & 1];
            pattern >>= 1;
        }
    }

    if (phase < 0) {
        g_CountdownBoardOffset -= 16;
        if (g_CountdownBoardOffset < -240) {
            g_CountdownBoardOffset = -240;
        }
    } else {
        g_CountdownBoardOffset = 0;
    }

    next = QueueDrawModePrim(g_DrawBuffer + 0xD0, SCRATCH_PRIM_CURSOR_AS(u8), 9);
    pattern = g_CountdownBoardOffset;
    SCRATCH_PRIM_CURSOR_AS(u8) = next;
    cursor = GameQueueTexturePacketWide(
        orderingTable,
        GameQueueTexturePacketWide(
            orderingTable, next, 0x70, pattern + 66,
            0x60, 0x18, 0xA0, 0xE8, 0x60, 0x18, 0x784E, 9, GAME_TEXTURE_PACKET_SPRT),
        0x70, g_CountdownBoardOffset + 122,
        0x60, 0x18, 0xA0, 0xE8, 0x60, 0x18, 0x784E, 9, GAME_TEXTURE_PACKET_SPRT);

    sprite = (SPRT *)cursor;
    for (row = 0; row < 6; row++) {
        SetSprt(cursor);
        sprite->w = 0x20;
        sprite->h = 0x18;
        sprite->u0 = 0xE0;
        sprite->v0 = 0xD0;
        sprite->x0 = row % 3 * 32 + 112;
        sprite->y0 = row / 3 * 56 + ((u16)g_CountdownBoardOffset + 66);

        if ((u32)phase < 4) {
            if (phase - 1 == row % 3) {
                step = sceneTimer % 30;
                pattern = step < 16 ? step * 8 : 0x80;
            } else {
                pattern = 0x80;
            }
            sprite->clut = phase - 1 >= row % 3 ? 0x7851 : 0x784F;
        } else {
            if (phase == 4) {
                step = sceneTimer % 30;
                pattern = step < 10 ? step * 12 : 0x80;
            } else {
                pattern = 0x80;
            }
            sprite->clut = 0x7850;
        }

        sprite->t.r0 = pattern;
        sprite->t.g0 = pattern;
        sprite->t.b0 = pattern;
        done = sprite;
        sprite++;
        cursor += sizeof(SPRT);
        AddPrim(orderingTable, done);
    }

    SCRATCH_PRIM_CURSOR_AS(u8) = cursor;
    SCRATCH_PRIM_CURSOR_AS(u8) = QueueDrawModePrim(g_DrawBuffer + 0xD0, cursor, 0xC);

    if (phase > 0 && g_RacePaused == 0) {
        AddPrims(orderingTable, tiles, tiles + 511);
    }

    tiles = SCRATCH_PRIM_CURSOR_AS(TILE);
    SetTile(tiles);
    boardY = g_CountdownBoardOffset + 88;
    tiles->w = 0x64;
    tiles->h = 0x24;
    tiles->x0 = 0x6E;
    tiles->t.r0 = 5;
    tiles->t.g0 = 5;
    tiles->t.b0 = 5;
    tiles->y0 = boardY;
    AddPrim(orderingTable, tiles++);
    SCRATCH_PRIM_CURSOR_AS(TILE) = tiles;
}
