#include "common.h"
#include "game/menu.h"
#include "game/asset_internal.h"
#include "game/save_internal.h"

/* Builds g_TeamLogoCanvas and its CLUT from one sample character and one sample background. */
void ComposeSampleTeamLogo(s32 character, s32 background) {
    s32 index;
    s32 row;
    s32 column;
    s32 characterRow;
    s32 characterClut;
    s32 backgroundRow;
    s32 backgroundClut;
    u16 *foreground;
    u16 *backdrop;
    u16 *dst;
    u16 value;

    backgroundRow = background / 2 + 10;
    backgroundClut = background & 1;
    characterRow = character / 2;
    characterClut = character & 1;
    for (index = 1; index < 12; index++) {
        g_TeamLogoClut[index] = g_TeamLogoSampleData[characterRow].clut[characterClut][index];
    }
    for (; index < 16; index++) {
        g_TeamLogoClut[index] = g_TeamLogoSampleData[backgroundRow].clut[backgroundClut][index];
    }
    dst = g_TeamLogoCanvas.halfwords;
    foreground = &g_TeamLogoSampleData[characterRow].canvas[0][0];
    backdrop = &g_TeamLogoSampleData[backgroundRow].canvas[0][0];
    for (row = 0; row < 64; row++) {
        for (column = 0; column < 16; column++) {
            value = *foreground;
            if ((value & 0x000F) == 0) {
                value |= *backdrop & 0x000F;
            }
            if ((value & 0x00F0) == 0) {
                value |= *backdrop & 0x00F0;
            }
            if ((value & 0x0F00) == 0) {
                value |= *backdrop & 0x0F00;
            }
            if ((value & 0xF000) == 0) {
                value |= *backdrop & 0xF000;
            }
            foreground++;
            *dst++ = value;
            backdrop++;
        }
    }
}
