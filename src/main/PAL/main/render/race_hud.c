#include "common.h"
#include "game/prim.h"
#include "game/race.h"
#include "game/player_car_internal.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "psyq/gpu.h"

/* HUD sprites of the frame being drawn. */
#define HUD_PACKETS (((GameFrameLayout *)g_DrawBuffer)->raceHud)

void DrawRaceHudLabels(s32 mode) {
    s32 i;
    s32 count = mode ? 12 : 9;

    for (i = 6; i < count; i++) {
        AddPrim(g_DrawBuffer + 0xCC, &HUD_PACKETS.labels[i - 6]);
    }
    SCRATCH_PRIM_CURSOR_AS(void) = QueueDrawModePrim(g_DrawBuffer + 0xCC, SCRATCH_PRIM_CURSOR_AS(void), 9);
}

u8 *AddTilePrim(void *ot, u8 *prim, s32 x, s32 y, s32 w, s32 h, s32 r, s32 g, s32 b) {
    TILE *tile = (TILE *)prim;

    SetTile(tile);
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

/* Expands a GameSpriteDesc into a scratchpad SPRT. */
void BuildSpriteFromDesc(SPRT *prim, GameSpriteDesc *src) {
    SetSprt(prim);

    prim->x0 = src->x;
    prim->y0 = src->y;
    prim->w = src->w;
    prim->h = src->h;
    prim->u0 = src->u0;
    prim->v0 = src->v0;
    prim->clut = src->clut;
    SetSemiTrans(prim, src->semiTrans);
    SetShadeTex(prim, 1);
}

/* The lap-time column: one row per lap from the player timing table at x=0xFA,
 * y stepping 0xA, the current lap highlighted and unset laps drawn as -1. */
void DrawLapTimes(void) {
    s32 i;
    s32 lapCount;
    s32 activeLap;
    s32 clut;
    s32 time;

    lapCount = g_PlayerCar.lap;
    if (lapCount > g_LapCount) {
        lapCount = g_LapCount;
    }
    activeLap = g_HudLapHighlightRow;

    for (i = 0; i < g_LapCount; i++) {
        if (i == activeLap) {
            clut = 0x780F;
        } else if (g_PlayerCar.lapTimes.table.milliseconds[i] > 0x927BE) {
            clut = 0x7890;
        } else {
            clut = 0x78CC;
        }

        time = i < lapCount ? g_PlayerCar.lapTimes.table.milliseconds[i] : -1;
        DrawTimeValue(0xFA, 0x2E + i * 10, time, clut, 1000);
        (HUD_PACKETS.lapTimes + i)->clut = clut;
        AddPrim(g_DrawBuffer + 0xCC, HUD_PACKETS.lapTimes + i);
    }

    DrawTimeValue(0xFA, 0x20, g_BestLapThisRace, 0x78CC, 1000);
}

void DrawTimeRemaining(s32 time) {
    s32 clutIndex = 0x78CC;

    /* Low-time warning: thirty seconds at 50 or 60 fps. */
#if !defined(VERSION_NTSC)
    if (time < 0x5DC) {
#else
    if (time < 0x708) {
#endif
        clutIndex = 0x7811;
    }

    DrawMinuteSecondTime(0xE, 0xD2, time, clutIndex);
}

/* The two race-position digits, from g_RacePosition; the tens digit is
 * blanked below 10 and the colour changes from 4th place down. */
void DrawRacePosition(void) {
    SPRT *tens = &HUD_PACKETS.labels[3];
    SPRT *ones = &HUD_PACKETS.labels[4];
    s32 position = g_RacePosition;

    tens->u0 = position >= 10 ? 24 : 0;
    ones->u0 = position % 10 * 24;

    if (position < 4) {
        tens->clut = 0x780B;
        ones->clut = 0x780B;
    } else {
        tens->clut = 0x780E;
        ones->clut = 0x780E;
    }
}

void SetHudBlinkColor(s32 phase) {
    HUD_PACKETS.labels[2].clut = phase ? 0x7811 : 0x7800;
}

/* The split readout: the sector digit and a sprite for the sign of the gap. */
void DrawSplitDelta(s32 sector, s32 sign) {
    SPRT *digit = &HUD_PACKETS.labels[3];
    SPRT *signSprite = &HUD_PACKETS.labels[4];

    digit->u0 = sector * 8 + 80;
    AddPrim(g_DrawBuffer + 0xCC, digit);

    if (sign > 0) {
        signSprite->u0 = 0x88;
        signSprite->clut = 0x7810;
        AddPrim(g_DrawBuffer + 0xCC, signSprite);
    } else if (sign < 0) {
        signSprite->u0 = 0x78;
        signSprite->clut = 0x780F;
        AddPrim(g_DrawBuffer + 0xCC, signSprite);
    }
}
