#include "common.h"
#include "game/menu_internal.h"
#include "game/audio.h"
#include "game/menu_types.h"
#include "game/race.h"
#include "game/render_types.h"
#include "game/scratchpad.h"
#include "game/screens.h"
#include "game/state.h"
#include "psyq/gpu.h"

/* Identical to the declaration in game/menu.h; this unit cannot include that
 * header yet because four of its own definitions still disagree with it
 * (ScrollTeamLogoUp, GameDrawMenuButton, g_RankingRecords, g_TimeRecords). */

/* The logo canvas is 64 rows of eight words, and each word packs eight
 * four-bit pixels. Flipping a row therefore swaps word j with word 7 - j and
 * reverses the nibble order inside both. */
void FlipTeamLogoHorizontal(void) {
    s32 row;
    s32 column;
    s32 pixel;
    u32 flippedLeft;
    u32 flippedRight;
    u32 *canvas;

    PlaySoundCue(8);

    canvas = g_TeamLogoCanvas.words[0];
    for (row = 0; row < 64; row++) {
        for (column = 0; column < 4; column++) {
            pixel = 0;
            flippedLeft = 0;
            flippedRight = 0;
            for (; pixel < 8; pixel++) {
                flippedLeft <<= 4;
                flippedLeft |= ((canvas + column)[row * 8] >> (pixel * 4)) & 0xF;
                flippedRight <<= 4;
                flippedRight |= ((canvas + (7 - column))[row * 8] >> (pixel * 4)) & 0xF;
            }
            (canvas + (7 - column))[row * 8] = flippedLeft;
            (canvas + column)[row * 8] = flippedRight;
        }
    }
}

void RotateTeamLogoCcw(void) {
    s32 strip;
    s32 block;
    s32 row;
    s32 shift;
    s32 column;
    u32 *canvas;
    u32 rotated[512];

    PlaySoundCue(8);

    canvas = g_TeamLogoCanvas.words[0];
    for (strip = 0; strip < 8; strip++) {
        column = 7 - strip;
        for (block = 0; block < 8; block++) {
            for (row = 0; row < 8; row++) {
                shift = (7 - row) * 4;
                rotated[(strip * 8 + row) * 8 + block] = 0;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 7 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 6 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 5 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 4 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 3 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 2 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64 + 1 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + block] <<= 4;
                rotated[(strip * 8 + row) * 8 + block] |= (((canvas + column)[block * 64] >> shift) & 0xF);
            }
        }
    }

    for (strip = 0; strip < 512; strip++) {
        canvas[strip] = rotated[strip];
    }
}

void RotateTeamLogoCw(void) {
    s32 strip;
    s32 block;
    s32 row;
    s32 shift;
    u32 *canvas;
    u32 rotated[512];

    PlaySoundCue(8);

    canvas = g_TeamLogoCanvas.words[0];
    for (strip = 0; strip < 8; strip++) {
        for (block = 0; block < 8; block++) {
            for (row = 0; row < 8; row++) {
                shift = row * 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] = 0;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 1 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 2 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 3 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 4 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 5 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 6 * 8] >> shift) & 0xF);
                rotated[(strip * 8 + row) * 8 + (7 - block)] <<= 4;
                rotated[(strip * 8 + row) * 8 + (7 - block)] |= (((canvas + strip)[block * 64 + 7 * 8] >> shift) & 0xF);
            }
        }
    }

    for (strip = 0; strip < 512; strip++) {
        canvas[strip] = rotated[strip];
    }
}


void UpdateTeamLogoCanvas(void) {
    {
        volatile u16 *held = &g_PadHeld;
        s32 limit = (*held & (PAD_L2 | PAD_L1)) ? 0 : 3;

        if (*held & g_TeamLogoDpadRepeatMask) {
            g_TeamLogoDpadRepeatTimer = (g_TeamLogoDpadRepeatTimer < limit + 0x14) ? g_TeamLogoDpadRepeatTimer + 1 : 0x14;
        } else {
            g_TeamLogoDpadRepeatTimer = 0;
        }
    }
    {
        u16 held = g_PadHeld;

        g_TeamLogoDpadRepeatMask = held & PAD_DPAD;
        if (!(held & PAD_CIRCLE)) {
            g_TeamLogoPaintArmed = 1;
        }
    }
    if (g_TeamLogoExpertMode != 0) {
        if (g_PadPressed & PAD_SELECT) {
            g_TeamLogoGuideModePrev = g_TeamLogoGuideMode;
            g_TeamLogoGuideMode = (g_TeamLogoGuideMode < 2) ? g_TeamLogoGuideMode + 1 : 0;
        }
    } else {
        g_TeamLogoGuideMode = 1;
    }
    if (g_TeamLogoPaletteMode == 1) {
        u16 *pressed = &g_PadPressed;

        if (*pressed & (PAD_CROSS | PAD_CIRCLE)) {
            PlaySoundCue(2);
            g_TeamLogoPaletteMode = 0;
            g_TeamLogoPaintArmed = 0;
        }
        {
            s32 shoulders = PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1;

            if ((*pressed & PAD_SELECT) &&
                ((g_PadHeld & shoulders) == shoulders)) {
                g_TeamLogoExpertMode = g_TeamLogoExpertMode == 0;
                g_TeamLogoGuideMode = g_TeamLogoGuideModePrev;
            }
        }
        if ((g_TeamLogoDpadRepeatTimer == 0x14) || (g_TeamLogoDpadRepeatTimer == 1)) {
            if (g_PadHeld & PAD_LEFT) {
                PlaySoundCue(1);
                g_TeamLogoPenColor = (g_TeamLogoPenColor > 1) ? g_TeamLogoPenColor - 1 : 15;
            }
            if (g_PadHeld & PAD_RIGHT) {
                PlaySoundCue(1);
                g_TeamLogoPenColor = (g_TeamLogoPenColor < 15) ? g_TeamLogoPenColor + 1 : 1;
            }
        }
        if (g_TeamLogoExpertMode != 0) {
            if (g_PadHeld & (PAD_R1 | PAD_R2)) {
                u16 color;
                u16 opaqueColor;

                if (g_PadPressedRepeat & PAD_UP) {
                    s32 level;
                    s32 channel;

                    PlaySoundCue(4);
                    opaqueColor = g_TeamLogoClut[g_TeamLogoPenColor] | 0x8000;
                    g_TeamLogoClut[g_TeamLogoPenColor] = opaqueColor;
                    color = opaqueColor;
                    switch (g_TeamLogoColorChannel) {
                    case 0:
                        level = opaqueColor & 0x1F;
                        if (level == 0) {
                            channel = 0x1F;
                        } else {
                            channel = level - 1;
                        }
                        g_TeamLogoClut[g_TeamLogoPenColor] = channel | (g_TeamLogoClut[g_TeamLogoPenColor] & 0xFFE0);
                        break;
                    case 1:
                        level = (color >> 5) & 0x1F;
                        if (level != 0) {
                            channel = (level << 5) - 0x20;
                        } else {
                            channel = 0x3E0;
                        }
                        g_TeamLogoClut[g_TeamLogoPenColor] = channel | (g_TeamLogoClut[g_TeamLogoPenColor] & 0xFC1F);
                        break;
                    case 2:
                        level = (color >> 10) & 0x1F;
                        if (level != 0) {
                            channel = (level << 10) - 0x400;
                        } else {
                            channel = 0x7C00;
                        }
                        g_TeamLogoClut[g_TeamLogoPenColor] = channel | (g_TeamLogoClut[g_TeamLogoPenColor] & 0x83FF);
                        break;
                    default:
                        break;
                    }
                }
                if (g_PadPressedRepeat & PAD_DOWN) {
                    u32 level;
                    s32 channel;

                    PlaySoundCue(4);
                    opaqueColor = g_TeamLogoClut[g_TeamLogoPenColor] | 0x8000;
                    g_TeamLogoClut[g_TeamLogoPenColor] = opaqueColor;
                    color = opaqueColor;
                    switch (g_TeamLogoColorChannel) {
                    case 0:
                        level = opaqueColor & 0x1F;
                        if (level >= 0x1F) {
                            channel = 0;
                        } else {
                            channel = level + 1;
                        }
                        g_TeamLogoClut[g_TeamLogoPenColor] = channel | (g_TeamLogoClut[g_TeamLogoPenColor] & 0xFFE0);
                        return;
                    case 1:
                        level = (color >> 5) & 0x1F;
                        if (level < 0x1F) {
                            channel = (level + 1) << 5;
                        } else {
                            channel = 0;
                        }
                        g_TeamLogoClut[g_TeamLogoPenColor] = channel | (g_TeamLogoClut[g_TeamLogoPenColor] & 0xFC1F);
                        return;
                    case 2:
                        level = (color >> 10) & 0x1F;
                        if (level < 0x1F) {
                            channel = (level + 1) << 10;
                        } else {
                            channel = 0;
                        }
                        g_TeamLogoClut[g_TeamLogoPenColor] = channel | (g_TeamLogoClut[g_TeamLogoPenColor] & 0x83FF);
                        return;
                    default:
                        return;
                    }
                }
            } else {
                if (g_PadPressed & PAD_UP) {
                    PlaySoundCue(1);
                    g_TeamLogoColorChannel = (g_TeamLogoColorChannel > 0) ? g_TeamLogoColorChannel - 1 : 2;
                }
                if (g_PadPressed & PAD_DOWN) {
                    PlaySoundCue(1);
                    g_TeamLogoColorChannel = (g_TeamLogoColorChannel < 2) ? g_TeamLogoColorChannel + 1 : 0;
                }
            }
        }
    } else {
        if ((g_PadHeld & PAD_CIRCLE) && (g_TeamLogoPaintArmed != 0)) {
            s32 row;
            s32 column;

            if (g_PadPressed & PAD_CIRCLE) {
                PlaySoundCue(4);
            }
            for (row = 0; row < g_TeamLogoBrushSize; row++) {
                for (column = 0; column < g_TeamLogoBrushSize; column++) {
                    s32 x = g_TeamLogoViewX + g_TeamLogoCursorX + column;
                    s32 y = g_TeamLogoViewY + g_TeamLogoCursorY + row;
                    u16 *word = g_TeamLogoCanvas.halfwords;

                    word += y * 16 + x / 4;
                    switch (x % 4) {
                    case 0:
                        *word = (*word & 0xFFF0) | (u16)g_TeamLogoPenColor;
                        break;
                    case 1:
                        *word = (*word & 0xFF0F) | ((u16)g_TeamLogoPenColor << 4);
                        break;
                    case 2:
                        *word = (*word & 0xF0FF) | ((u16)g_TeamLogoPenColor << 8);
                        break;
                    case 3:
                        *word = (*word & 0x0FFF) | ((u16)g_TeamLogoPenColor << 12);
                        break;
                    }
                }
            }
        }
        if (g_PadHeld & PAD_SQUARE) {
            s32 row;
            s32 column;

            if (g_PadPressed & PAD_SQUARE) {
                PlaySoundCue(4);
            }
            for (row = 0; row < g_TeamLogoBrushSize; row++) {
                for (column = 0; column < g_TeamLogoBrushSize; column++) {
                    u16 *word;
                    s32 x;
                    s32 adj;
                    s32 rowOffset;
                    s32 wordColumn;
                    s32 pixel;

                    x = g_TeamLogoViewX + g_TeamLogoCursorX + column;
                    word = g_TeamLogoCanvas.halfwords;
                    adj = x;
                    rowOffset = g_TeamLogoViewY + g_TeamLogoCursorY + row;
                    rowOffset *= 0x10;
                    if (x < 0) {
                        adj = x + 3;
                    }
                    wordColumn = adj >> 2;
                    adj = rowOffset;
                    word += adj + wordColumn;
                    pixel = x - (wordColumn * 4);
                    switch (pixel) {
                    case 0:
                        *word &= 0xFFF0;
                        break;
                    case 1:
                        *word &= 0xFF0F;
                        break;
                    case 2:
                        *word &= 0xF0FF;
                        break;
                    case 3:
                        *word &= 0x0FFF;
                        break;
                    }
                }
            }
        }
        {
            u16 *pressed = &g_PadPressed;

            if (*pressed & PAD_CROSS) {
                PlaySoundCue(2);
                g_TeamLogoPaletteMode = 1;
            }
            if (*pressed & PAD_TRIANGLE) {
                PlaySoundCue(2);
                switch (g_TeamLogoBrushSize) {
                case 1:
                    g_TeamLogoBrushSize = 2;
                    break;
                case 2:
                    g_TeamLogoBrushSize = 4;
                    break;
                case 4:
                    g_TeamLogoBrushSize = 1;
                    break;
                }
                if ((g_TeamLogoCursorX + g_TeamLogoBrushSize) >= 0x20) {
                    g_TeamLogoCursorX = 0x20 - g_TeamLogoBrushSize;
                }
                if ((g_TeamLogoCursorY + g_TeamLogoBrushSize) >= 0x20) {
                    g_TeamLogoCursorY = 0x20 - g_TeamLogoBrushSize;
                }
            }
        }
        {
            volatile u16 *held = &g_PadHeld;
            u16 heldValue = *held;

            if ((heldValue & PAD_R1) && (g_TeamLogoExpertMode != 0)) {
                if (heldValue & PAD_L1) {
                    if (g_PadPressed & PAD_UP) {
                        RotateTeamLogoCw();
                    }
                    if (g_PadPressed & PAD_DOWN) {
                        FlipTeamLogoVertical();
                    }
                    if (g_PadPressed & PAD_LEFT) {
                        RotateTeamLogoCcw();
                    }
                    if (g_PadPressed & PAD_RIGHT) {
                        FlipTeamLogoHorizontal();
                    }
                } else if ((g_TeamLogoDpadRepeatTimer == 0x14) || (g_TeamLogoDpadRepeatTimer == 1)) {
                    if (heldValue & PAD_UP) {
                        ScrollTeamLogoUp(g_TeamLogoDpadRepeatTimer);
                    }
                    if (*held & PAD_DOWN) {
                        ScrollTeamLogoDown();
                    }
                    if (*held & PAD_LEFT) {
                        ScrollTeamLogoLeft();
                    }
                    if (*held & PAD_RIGHT) {
                        ScrollTeamLogoRight();
                    }
                }
            } else {
                s32 movedX;
                s32 movedY;

                movedX = 0;
                if ((g_TeamLogoDpadRepeatTimer == 0x14) || (g_TeamLogoDpadRepeatTimer == 1) || (g_PadHeld & (PAD_L2 | PAD_L1))) {
                    movedY = 0;
                    if (g_PadHeld & PAD_UP) {
                        if (g_TeamLogoCursorY > 0) {
                            g_TeamLogoCursorY -= 1;
                            movedY = 1;
                        } else if (g_TeamLogoViewY > 0) {
                            g_TeamLogoViewY -= 1;
                            movedY = 1;
                        }
                    }
                    if (g_PadHeld & PAD_DOWN) {
                        if ((g_TeamLogoCursorY + g_TeamLogoBrushSize) < 0x20) {
                            g_TeamLogoCursorY += 1;
                            movedY = 1;
                        } else if (g_TeamLogoViewY < 0x20) {
                            g_TeamLogoViewY += 1;
                            movedY = 1;
                        }
                    }
                    if (g_PadHeld & PAD_LEFT) {
                        if (g_TeamLogoCursorX > 0) {
                            g_TeamLogoCursorX -= 1;
                            movedX = 1;
                        } else if (g_TeamLogoViewX > 0) {
                            g_TeamLogoViewX -= 1;
                            movedX = 1;
                        }
                    }
                    if (g_PadHeld & PAD_RIGHT) {
                        if ((g_TeamLogoCursorX + g_TeamLogoBrushSize) < 0x20) {
                            g_TeamLogoCursorX += 1;
                            movedX = 1;
                        } else if (g_TeamLogoViewX < 0x20) {
                            g_TeamLogoViewX += 1;
                            movedX = 1;
                        }
                    }
                    if ((g_PadHeld & (PAD_SQUARE | PAD_CIRCLE)) && ((movedX != 0) || (movedY != 0))) {
                        PlaySoundCue(4);
                    }
                }
            }
        }
        if ((g_PadPressed & PAD_R2) && (g_TeamLogoExpertMode != 0)) {
            s32 x;
            s32 y;
            u16 *word;
            u32 color;

            PlaySoundCue(4);
            x = g_TeamLogoViewX + g_TeamLogoCursorX;
            y = g_TeamLogoViewY + g_TeamLogoCursorY;
            word = g_TeamLogoCanvas.halfwords;
            word += y * 16 + x / 4;
            switch (x % 4) {
            case 0:
                color = *word & 0xF;
                break;
            case 1:
                color = (*word >> 4) & 0xF;
                break;
            case 2:
                color = (*word >> 8) & 0xF;
                break;
            case 3:
                color = *word >> 12;
                break;
            default:
                return;
            }
            if (color == 0) {
                color = g_TeamLogoPenColor;
            }
            g_TeamLogoPenColor = color;
        }
    }
}


void RestoreTeamLogoClut(void) { LoadImage(&g_TeamLogoClutRect, g_TeamLogoBlankClut); }

void UploadTeamLogoClut(void) { LoadImage(&g_TeamLogoClutRect, g_TeamLogoClut); }


void DrawMenuLightBurst(s32 step) {
    void *ot = SCRATCH_OT_BASE_AS(u32) + 0x2BF;
    u16 bandX[33] = {
        48, 48, 48, 48, 48, 47, 47, 46,
        46, 45, 44, 43, 42, 41, 39, 38,
        37, 35, 33, 32, 30, 28, 26, 24,
        22, 19, 17, 14, 12,  9,  6,  4,
         0,
    };
    u16 bandY[33] = {
        170, 170, 171, 172, 174, 177, 180, 184,
        189, 194, 200, 206, 213, 221, 229, 238,
        247, 257, 268, 279, 291, 303, 316, 330,
        344, 359, 374, 390, 407, 424, 442, 460,
        479,
    };

    if (step == 0) {
        g_MenuLightBurstLevel = 0;
        return;
    }
    if (step < 0) {
        g_MenuLightBurstLevel += step;
        if (g_MenuLightBurstLevel < 0) {
            g_MenuLightBurstLevel = 0;
        }
    }
    if (g_MenuLightBurstLevel > 0) {
        s32 i;
        POLY_G4 *quad;
        u8 shade;
        u8 far;

        SetDrawClipRect(ot, 0, 0, 0x140, 0x1E0);

        for (i = 0; i < 33; i++) {
            shade = g_MenuLightBurstLevel * 11 / 256U;
            far = g_MenuLightBurstLevel * 75 / 256U;
            DrawGradientLine(ot, (s16)(i * 7 + 0x30), 0xAA, (s16)(i * 10), 0x1E0, shade, shade, shade, far, far, far, 0x60);
        }

        for (i = 0; i < 33; i++) {
            shade = (((bandY[i] - 0xAA) << 7) / 309 + 22) * g_MenuLightBurstLevel / 512U;
            DrawSolidRect(ot, (s16)bandX[i], (s16)bandY[i], (s16)((0xA0 - bandX[i]) * 2), 2, shade, shade, shade, 0x60);
        }

        quad = SCRATCH_PRIM_CURSOR_AS(POLY_G4);
        SetPolyG4(quad);
        SetSemiTrans(quad, 0);
        shade = g_MenuLightBurstLevel / 5;
        quad->x1 = quad->x3 = 0x13F;
        quad->y0 = quad->y1 = 0x28;
        quad->x0 = quad->x2 = 0;
        quad->y2 = quad->y3 = 0x1DF;
        quad->t.r0 = quad->r1 = 0;
        quad->t.g0 = quad->g1 = 0;
        quad->t.b0 = quad->b1 = 0;
        quad->r2 = quad->r3 = shade;
        quad->g2 = quad->g3 = shade;
        quad->b2 = quad->b3 = shade;
        AddPrim(ot, quad++);
        SCRATCH_PRIM_CURSOR_AS(POLY_G4) = quad;
        SetDrawClipRect(ot, 0x48, 0, 0x140, 0x1E0);
    }
    if (step > 0) {
        g_MenuLightBurstLevel += step;
        if (g_MenuLightBurstLevel > 0x200) {
            g_MenuLightBurstLevel = 0x200;
        }
    }
}

/* Drawn by DrawRankingTable. */
const char g_MsgOrdinalSt[] = "ST";
const char g_MsgOrdinalNd[] = "ND";
const char g_MsgOrdinalRd[] = "RD";
const char g_MsgOrdinalTh[] = "TH";
