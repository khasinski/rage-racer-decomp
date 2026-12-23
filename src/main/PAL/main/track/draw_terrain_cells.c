#include "common.h"
#include "game/race.h"
#include "game/render_types.h"
#include "game/render_internal.h"
#include "game/track_internal.h"
#include "game/terrain_internal.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "psyq/gpu.h"
#include "psyq/gte.h"

void DrawTerrainCells(void) {
    BuildVisibleCells(-12288, 0x14000);
    SetRotMatrix(SCRATCH_VIEW_MATRIX_GTE);
    SubmitTerrainCells(SCRATCHPAD, g_VisibleCellList, 0x40);
}

void DrawTerrainCellsWide(void) {
    BuildVisibleCells(0xFFFF6000, 0x14000);
    SetRotMatrix(SCRATCH_VIEW_MATRIX_GTE);
    SubmitTerrainCells(SCRATCHPAD, g_VisibleCellList, 0x40);
}

enum SkyOrderingTableIndex {
    SKY_OT_FAR = 702,
    SKY_OT_NEAR = 703
};

/* The horizon rises with the height of the camera. */
static inline s32 RaisePitch(s32 pitch, s32 cameraY) {
    return pitch + (cameraY - 6000) / 32;
}

static inline void SetSkyTileUV(POLY_FT4 *quad, SkyTileUV *uv) {
    *(u16 *)&quad->u0 = uv->corner[0].packed;
    *(u16 *)&quad->u1 = uv->corner[1].packed;
    *(u16 *)&quad->u2 = uv->corner[2].packed;
    *(u16 *)&quad->u3 = uv->corner[3].packed;
}

static inline void SetTileCorners(POLY_FT4 *quad, s32 x0, s32 y0, s32 x1, s32 y1,
                                  s32 x2, s32 y2, s32 x3, s32 y3) {
    quad->x0 = x0;
    quad->x1 = x1;
    quad->x2 = x2;
    quad->x3 = x3;
    quad->y0 = y0;
    quad->y1 = y1;
    quad->y2 = y2;
    quad->y3 = y3;
}

static inline void SetBandColors(POLY_G4 *band, s32 top, s32 bottom) {
    band->t.r0 = band->r1 = g_EnvironmentColors.fields.slots[top].cur.bytes.r;
    band->r2 = band->r3 = g_EnvironmentColors.fields.slots[bottom].cur.bytes.r;
    band->t.g0 = band->g1 = g_EnvironmentColors.fields.slots[top].cur.bytes.g;
    band->g2 = band->g3 = g_EnvironmentColors.fields.slots[bottom].cur.bytes.g;
    band->t.b0 = band->b1 = g_EnvironmentColors.fields.slots[top].cur.bytes.b;
    band->b2 = band->b3 = g_EnvironmentColors.fields.slots[bottom].cur.bytes.b;
}

static inline void SetBandCorners(POLY_G4 *band, s32 x0, s32 y0, s32 x1, s32 y1,
                                  s32 x2, s32 y2, s32 x3, s32 y3) {
    band->x0 = x0;
    band->x1 = x1;
    band->x2 = x2;
    band->x3 = x3;
    band->y0 = y0;
    band->y1 = y1;
    band->y2 = y2;
    band->y3 = y3;
}

void DrawSkyBackground(void) {
    SkyRenderScratchpad *scratch = SCRATCHPAD_AS(SkyRenderScratchpad);
    u8 *cursor = scratch->packetCursor;
    u8 *next;
    POLY_FT4 *quad;
    SkyTileUV *uv;
    POLY_G4 *g4;
    POLY_F4 *f4;
    s32 panelX;
    s32 panelY;
    s32 columnStepX;
    s32 columnStepY;
    s32 rowStepX;
    s32 rowStepY;
    s32 sinRoll;
    s32 cosRoll;
    s32 firstColumn;
    s32 topX;
    s32 topY;
    s32 horizonTop;
    s32 screenX0;
    s32 screenX1;
    s32 screenX2;
    s32 screenX3;
    s32 bandX0;
    s32 bandX1;
    s32 bandY0;
    s32 bandY1;
    s32 screenY0;
    s32 screenY1;
    s32 screenY2;
    s32 screenY3;
    s32 lowerX;
    s32 lowerY;
    s32 topPitch;
    s32 lowerPitch;
    s32 value; /* camera pitch, then the rotated corner */
    s32 offset;
    s32 yaw;
    s32 roll;
    s32 left;
    s32 top;
    s32 bottom;
    s32 row;
    s32 lineX;
    s32 nextX;
    s32 lineY;
    s32 upperX;
    s32 upperRightX;
    s32 upperY;
    s32 upperRightY;
    s32 rowY;
    s32 rowX;
    s32 column;
    s32 x;
    s32 y;
    s32 sine;
    s32 cosine;

    if (scratch->mirrorFlag != g_MirrorMode) {
        value = -scratch->pitch;
    } else {
        value = scratch->pitch;
    }
    lowerPitch = value & 0xFFF;
    topPitch = lowerPitch;
    if (topPitch >= 0x800) {
        topPitch -= 0x1000;
    }
    if (lowerPitch >= 0x800) {
        lowerPitch -= 0x1000;
    }
    topPitch = RaisePitch(topPitch + 2, scratch->cameraY);
    lowerPitch = RaisePitch(lowerPitch + 2, scratch->cameraY);
    yaw = scratch->yaw;
    if (scratch->mirrorFlag != 0) {
        yaw = -yaw;
    }
    yaw = (yaw + 0x200) & 0xFFF;
    topPitch /= 2;
    lowerPitch = lowerPitch / 2 + 0x50;
    firstColumn = yaw >> 7;
    left = (-0x100 - (yaw >> 1 & 0x3F)) << 8;
    top = (-0x80 - topPitch) << 8;
    bottom = (-0x80 - lowerPitch) << 8;
    roll = scratch->roll;
    if (g_MirrorMode == 0) {
        roll = -roll;
    }
    sine = rsin(roll);
    cosine = rcos(roll);
    value = (cosine * left + sine * top) / 4096;
    offset = 0xA000;
    panelX = value + offset;
    y = (-sine * left + cosine * top) / 4096;
    panelY = y + 0x7800;
    lowerX = (cosine * left + sine * bottom) / 4096 + offset;
    offset = (-sine * left + cosine * bottom) / 4096;
    lowerY = offset + 0x7800;
    if (g_MirrorMode != scratch->mirrorFlag) {
        panelY = y + 0x2400;
        lowerY = offset + 0x2400;
    }
    columnStepX = cosine * 4;
    columnStepY = -sine * 4;
    sinRoll = sine;
    cosRoll = cosine;
    topX = panelX;
    topY = panelY;
    rowStepX = sine * 8;
    rowStepY = cosine * 8;

    if (g_SkyRowBase != 0) {
        /* Whole sky from tiles: four rows of eight, two map rows in turn. */
        rowY = 0;
        rowX = 0;
        for (row = 0; row < 4; row++) {
            quad = (POLY_FT4 *)cursor;
            lineX = rowX;
            lineY = rowY;
            y = panelY;
            x = panelX;
            for (column = 0; column < 8; column++) {
                uv = &g_SkyTileUV[g_SkyTileMap[row % 2 + g_SkyRowBase][(firstColumn + column) & 0xF]];
                screenX0 = (x - lineX) / 256;
                nextX = x + columnStepX;
                screenX1 = (nextX - lineX) / 256;
                screenX2 = (x - lineX + rowStepX) / 256;
                screenX3 = (nextX - lineX + rowStepX) / 256;
                screenY0 = (y - lineY) / 256;
                screenY1 = (y + columnStepY - lineY) / 256;
                screenY2 = (y - lineY + rowStepY) / 256;
                screenY3 = (y + columnStepY - lineY + rowStepY) / 256;
                SetPolyFT4(cursor);
                SetShadeTex(cursor, 0);
                quad->tpage = 0x18;
                SetSkyTileUV(quad, uv);
                SetTileCorners(quad, screenX0, screenY0, screenX1, screenY1,
                               screenX2, screenY2, screenX3, screenY3);
                quad->t.r0 = 0x80;
                quad->t.g0 = 0x80;
                quad->t.b0 = 0x80;
                quad->clut = 0x798E;
                cursor += sizeof(POLY_FT4);
                AddPrim(&scratch->orderingTable[SKY_OT_NEAR], quad++);
                x = nextX;
                y += columnStepY;
            }
            rowY += rowStepY;
            rowX += rowStepX;
        }
        columnStepX *= 8;
        columnStepY *= 8;
    } else {
        SkyClipBounds clip;
        s32 edgeX; /* bottom of the horizon, then right edge of the bands */
        s32 edgeY; /* lowest tile corner, then the edge at edgeX */

        /* One row of horizon tiles, skipping those off screen. The bounds gathered
         * on the way (horizonTop, clip) are never used. */
        panelX = lowerX;
        panelY = lowerY;
        horizonTop = panelY / 256;
        edgeX = (panelY + rowStepY) / 256;
        edgeY = 0xF0;
        clip.xMinTop = clip.xMinBottom = 0x140;
        clip.xMaxTop = clip.xMaxBottom = 0;
        clip.yEdge0 = columnStepY > 0 ? 0xF0 : -0xF0;
        clip.yEdge1 = columnStepY > 0 ? -0xF0 : 0xF0;
        clip.yEdge2 = columnStepY > 0 ? 0xF0 : -0xF0;
        clip.yEdge3 = columnStepY > 0 ? -0xF0 : 0xF0;
        quad = (POLY_FT4 *)cursor;
        for (row = 0; row < 8; row++) {
            screenX0 = panelX / 256;
            screenX1 = (panelX + columnStepX) / 256;
            screenX2 = (panelX + rowStepX) / 256;
            screenX3 = (panelX + columnStepX + rowStepX) / 256;
            if ((screenX0 >= 0 || screenX1 >= 0 || screenX2 >= 0 || screenX3 >= 0) &&
                (screenX0 < 320 || screenX1 < 320 || screenX2 < 320 || screenX3 < 320)) {
                screenY0 = panelY / 256;
                screenY1 = (panelY + columnStepY) / 256;
                screenY2 = (panelY + rowStepY) / 256;
                screenY3 = (panelY + columnStepY + rowStepY) / 256;
                if (horizonTop < screenY0) {
                    horizonTop = screenY0;
                }
                if (horizonTop < screenY1) {
                    horizonTop = screenY1;
                }
                if (screenY2 < edgeX) {
                    edgeX = screenY2;
                }
                if (screenY3 < edgeX) {
                    edgeX = screenY3;
                }
                if (screenY2 < screenY3) {
                    if (screenY2 < edgeY) {
                        edgeY = screenY2;
                    }
                } else if (screenY3 < edgeY) {
                    edgeY = screenY3;
                }
                if (screenX0 < clip.xMinTop) {
                    clip.xMinTop = screenX0;
                }
                if (screenX2 < clip.xMinBottom) {
                    clip.xMinBottom = screenX2;
                }
                if (screenX1 > clip.xMaxTop) {
                    clip.xMaxTop = screenX1;
                }
                if (screenX3 > clip.xMaxBottom) {
                    clip.xMaxBottom = screenX3;
                }
                if (columnStepY > 0) {
                    if (screenY0 < clip.yEdge0) {
                        clip.yEdge0 = screenY0;
                    }
                    if (screenY1 > clip.yEdge1) {
                        clip.yEdge1 = screenY1;
                    }
                    if (screenY2 < clip.yEdge2) {
                        clip.yEdge2 = screenY2;
                    }
                    if (screenY3 > clip.yEdge3) {
                        clip.yEdge3 = screenY3;
                    }
                } else {
                    if (screenY0 > clip.yEdge0) {
                        clip.yEdge0 = screenY0;
                    }
                    if (screenY1 < clip.yEdge1) {
                        clip.yEdge1 = screenY1;
                    }
                    if (screenY2 > clip.yEdge2) {
                        clip.yEdge2 = screenY2;
                    }
                    if (screenY3 < clip.yEdge3) {
                        clip.yEdge3 = screenY3;
                    }
                }
                uv = &g_SkyTileUV[g_SkyTileMap[0][(firstColumn + row) & 0xF]];
                SetPolyFT4(cursor);
                SetShadeTex(cursor, 0);
                quad->tpage = 0x18;
                SetSkyTileUV(quad, uv);
                SetTileCorners(quad, screenX0, screenY0, screenX1, screenY1,
                               screenX2, screenY2, screenX3, screenY3);
                quad->t.r0 = 0x80;
                quad->t.g0 = 0x80;
                quad->t.b0 = 0x80;
                quad->clut = 0x798E;
                cursor += sizeof(POLY_FT4);
                AddPrim(&scratch->orderingTable[SKY_OT_NEAR], quad++);
            }
            panelX += columnStepX;
            panelY += columnStepY;
        }

        /* Three colour bands over the tiles, from the bottom up. */
        panelX = topX;
        panelY = topY;
        columnStepX *= 8;
        columnStepY *= 8;
        screenX0 = panelX / 256;
        edgeX = panelX + columnStepX;
        screenX1 = edgeX / 256;
        screenX2 = (panelX + rowStepX) / 256;
        screenX3 = (edgeX + rowStepX) / 256;
        screenY0 = panelY / 256;
        edgeY = panelY + columnStepY;
        screenY1 = edgeY / 256;
        screenY2 = (panelY + rowStepY) / 256;
        screenY3 = (edgeY + rowStepY) / 256;
        next = cursor + sizeof(POLY_G4);
        g4 = (POLY_G4 *)cursor;
        SetPolyG4(g4);
        SetBandCorners(g4, screenX0, screenY0, screenX1, screenY1,
                       screenX2, screenY2, screenX3, screenY3);
        SetBandColors(g4, 2, 3);
        AddPrim(&scratch->orderingTable[SKY_OT_NEAR], g4);
        cursor = next;

        /* MATCHING: these two only stop GCC from scheduling the divisions of the
         * upper band into each other. */
        asm("");
        upperX = panelX - rowStepX;
        screenX2 = upperX / 256;
        upperRightX = edgeX - rowStepX;
        screenX3 = upperRightX / 256;
        asm("");
        upperY = panelY - rowStepY;
        screenY2 = upperY / 256;
        upperRightY = edgeY - rowStepY;
        screenY3 = upperRightY / 256;
        next = cursor + sizeof(POLY_G4);
        g4 = (POLY_G4 *)cursor;
        SetPolyG4(g4);
        SetBandCorners(g4, screenX0, screenY0, screenX1, screenY1,
                       screenX2, screenY2, screenX3, screenY3);
        SetBandColors(g4, 2, 1);
        AddPrim(&scratch->orderingTable[SKY_OT_NEAR], g4);
        cursor = next;

        screenX0 = upperX / 256;
        screenX1 = upperRightX / 256;
        screenX2 = (panelX - rowStepX * 3) / 256;
        screenX3 = (edgeX - rowStepX * 3) / 256;
        screenY0 = upperY / 256;
        screenY1 = upperRightY / 256;
        screenY2 = (panelY - rowStepY * 3) / 256;
        screenY3 = (edgeY - rowStepY * 3) / 256;
        next = cursor + sizeof(POLY_G4);
        g4 = (POLY_G4 *)cursor;
        SetPolyG4(g4);
        SetBandCorners(g4, screenX0, screenY0, screenX1, screenY1,
                       screenX2, screenY2, screenX3, screenY3);
        g4->t.r0 = g4->r1 = g_EnvironmentColors.fields.slots[1].cur.bytes.r;
        g4->r2 = g4->r3 = 0;
        g4->t.g0 = g4->g1 = g_EnvironmentColors.fields.slots[1].cur.bytes.g;
        g4->g2 = g4->g3 = 0;
        g4->t.b0 = g4->b1 = g_EnvironmentColors.fields.slots[1].cur.bytes.b;
        g4->b2 = g4->b3 = 16;
        AddPrim(&scratch->orderingTable[SKY_OT_NEAR], g4);
        cursor = next;
    }

    /* Colour band at the horizon and the ground colour below it. */
    if (g_CourseIndex != 2) {
        screenX0 = ((panelX + rowStepX) * 8 - sinRoll) / 2048;
        screenX1 = ((panelX + columnStepX + rowStepX) * 8 - sinRoll) / 2048;
        screenX2 = ((panelX + rowStepX) * 8 + sinRoll) / 2048;
        bandX0 = screenX2;
        screenX3 = ((panelX + columnStepX + rowStepX) * 8 + sinRoll) / 2048;
        bandX1 = screenX3;
        screenY0 = ((panelY + rowStepY) * 8 - cosRoll) / 2048;
        screenY1 = ((panelY + columnStepY + rowStepY) * 8 - cosRoll) / 2048;
        screenY2 = ((panelY + rowStepY) * 8 + cosRoll) / 2048;
        bandY0 = screenY2;
        screenY3 = ((panelY + columnStepY + rowStepY) * 8 + cosRoll) / 2048;
        bandY1 = screenY3;
        g4 = (POLY_G4 *)cursor;
        SetPolyG4(g4);
        SetBandCorners(g4, screenX0, screenY0, screenX1, screenY1,
                       screenX2, screenY2, screenX3, screenY3);
        SetBandColors(g4, 7, 8);
        next = (u8 *)(g4 + 1);
        AddPrim(&scratch->orderingTable[SKY_OT_FAR], g4);
        cursor = next;
    }

    screenX2 = (panelX + rowStepX * 3) / 256;
    screenX3 = (panelX + columnStepX + rowStepX * 3) / 256;
    screenY2 = (panelY + rowStepY * 3) / 256;
    screenY3 = (panelY + columnStepY + rowStepY * 3) / 256;
    if (g_CourseIndex == 2) {
        screenX0 = (panelX + rowStepX) / 256;
        screenX1 = (panelX + columnStepX + rowStepX) / 256;
        screenY0 = (panelY + rowStepY) / 256;
        screenY1 = (panelY + columnStepY + rowStepY) / 256;
        next = cursor + sizeof(POLY_G4);
        g4 = (POLY_G4 *)cursor;
        SetPolyG4(g4);
        SetBandCorners(g4, screenX0, screenY0, screenX1, screenY1,
                       screenX2, screenY2, screenX3, screenY3);
        SetBandColors(g4, 5, 6);
        AddPrim(&scratch->orderingTable[SKY_OT_NEAR], g4);
        cursor = next;
    } else {
        screenX0 = bandX0;
        screenX1 = bandX1;
        screenY0 = bandY0;
        screenY1 = bandY1;
        f4 = (POLY_F4 *)cursor;
        SetPolyF4(f4);
        f4->x0 = screenX0;
        f4->x1 = screenX1;
        f4->x2 = screenX2;
        f4->x3 = screenX3;
        f4->y0 = screenY0;
        f4->y1 = screenY1;
        f4->y2 = screenY2;
        f4->y3 = screenY3;
        f4->t.r0 = g_EnvironmentColors.fields.slots[4].cur.bytes.r;
        f4->t.g0 = g_EnvironmentColors.fields.slots[4].cur.bytes.g;
        f4->t.b0 = g_EnvironmentColors.fields.slots[4].cur.bytes.b;
        AddPrim(&scratch->orderingTable[SKY_OT_NEAR], f4++);
        cursor = (u8 *)f4;
    }
    scratch->packetCursor = cursor;
}
