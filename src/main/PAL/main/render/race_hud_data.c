#include "common.h"
#include "game/race.h"
#include "game/render.h"
#include "game/vector.h"

GameSpriteDesc g_TachoNeedleSprite = { 224, 154, 96, 94, 0, 0, 112, 0, 0x33A8, { 0, 0 }, 0 };

GameSpriteDesc g_RaceHudSpriteDescsGp[] = {
    { 240, 46, 8, 8, 80, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 56, 8, 8, 88, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 66, 8, 8, 96, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 76, 8, 8, 104, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 86, 8, 8, 112, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 96, 8, 8, 120, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 8, 12, 56, 16, 152, 0, 24, 0, 0x7809, { 0, 0 }, 0 },
    { 244, 12, 72, 16, 0, 0, 24, 0, 0x784D, { 0, 0 }, 0 },
    { 8, 198, 56, 8, 160, 0, 56, 0, 0x7893, { 0, 0 }, 0 },
    { 6, 30, 24, 32, 24, 0, 72, 0, 0x780E, { 0, 0 }, 0 },
    { 30, 30, 24, 32, 24, 0, 72, 0, 0x780E, { 0, 0 }, 0 },
    { 54, 46, 24, 16, 232, 0, 24, 0, 0x780A, { 0, 0 }, 0 },
};

GameSpriteDesc g_RaceHudSpriteDescsTimeTrial[] = {
    { 240, 46, 8, 8, 80, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 56, 8, 8, 88, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 66, 8, 8, 96, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 76, 8, 8, 104, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 86, 8, 8, 112, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 240, 96, 8, 8, 120, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 244, 12, 72, 16, 0, 0, 24, 0, 0x7809, { 0, 0 }, 0 },
    { 8, 12, 80, 16, 72, 0, 24, 0, 0x7803, { 0, 0 }, 0 },
    { 244, 112, 72, 8, 160, 0, 48, 0, 0x7893, { 0, 0 }, 0 },
    { 8, 32, 8, 8, 80, 0, 64, 0, 0x78CC, { 0, 0 }, 0 },
    { 120, 80, 8, 8, 120, 0, 8, 0, 0x78CC, { 0, 0 }, 0 },
    { 2048, 8, 3072, 0x41FC, 64, 6, 28, 110, 0x4FE0, { 8, 33 }, 0x21083900 },
    { 3872, 0x21E8, 0xFFF0, 0x3FF8, 192, 111, 72, 33, 0x10C0, { 8, 33 }, 0x21381E80 },
    { 0x1AB0, 0x2FF8, 3864, 0x2108, 192, 72, 8, 33, 0xCC68, { 8, 97 }, 0x6138C7F8 },
    { 496, 24, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 49152 },
    { 0xE000, 55, 0x7000, 28, 0, 0, 0, 0, 0x8000, { 0, 0 }, 1032192 },
    { 0x6000, 4, 0, 0, 0, 252, 7, 1, 3840, { 252, 1 }, 14681984 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0 },
    { 0x8000, 1, 0xC000, 111, 0, 224, 56, 0, 0, { 0, 0 }, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0xF800, { 15, 2 }, 0x3F01E00 },
    { 3840, 448, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0x2007000 },
    { 0xFC00, 975, 0x3E00, 496, 0, 0, 192, 0, 0, { 0, 0 }, 0 },
};

u32 g_CountdownGlyphTable[][2] = {
    { 0, 0 },
    { 0, 0 },
    { 0x10000000, 0x180E0080 },
    { 0x183F20C0, 0x3BE62080 },
    { 0x300028F8, 0x34062FFC },
    { 0x66FF6640, 0xCC1FC040 },
    { 0x98084040, 0x30084040 },
    { 0x780840C0, 0x480C68C0 },
    { 0x880C7080, 0xC1C3080 },
    { 0xC7C2300, 0x8080000 },
    { 0, 0xFC1FF83F },
    { 0xFC3FFC3F, 0xFC3FFC00 },
    { 0xFC383C3F, 0x3C3F },
    { 0xFC07FC00, 0xFC07F83F },
    { 0xFC07F83F, 0xFC003C00 },
    { 0x3C37, 0xFC383C31 },
    { 0xFC3FFC37, 0xFC3FFC31 },
    { 0xFC1FF837, 0 },
    { 0, 0xFC1FF83F },
    { 0xFC3FFC3F, 0xFC3FFC3F },
    { 0xFC383C00, 0xFC00FC3F },
    { 0xFC01F83F, 0x7F03F },
    { 0xFC0FC03F, 0xFC1F8000 },
    { 0xFC3E0037, 0xFC3C0031 },
    { 0xFC3FFC37, 0xFC3FFC34 },
    { 0xFC3FFC37, 0 },
    { 0, 0xFC03E03F },
    { 0xFC07E03F, 0xFC1FE03F },
    { 0xFC1FE03F, 0xFC03E03F },
    { 0xFC03E03F, 0xFC03E03F },
    { 0xFC03E03F, 0xFC03E000 },
    { 0xFC03E032, 0xFC03E036 },
    { 0xFC1FFC32, 0xFC1FFC32 },
    { 0xFC1FFC32, 0 },
};

u32 g_CountdownDigitPatterns[16] = {
             0,          0, 0x3FFF3FFF, 0x3FFF3FFF,
    0x3FFF3FFF, 0x3C1F3C1F, 0x7C007C1E, 0x7CFE7C1E,
    0x78FE783E, 0x783E783E, 0xF83CF83C, 0xFFFCFFFC,
    0xFFFCFFFC, 0xFFFCFFFC,          0,          0,
};

CVec g_TachoFaceColor = { 128, 128, 128, 100 };

u8 g_TimeTextBuffer[] = { 48, 39, 48, 48, 34, 48, 48, 48, 0, 0, 0, 0 };

u8 g_ClockTextBuffer[] = { 48, 48, 39, 48, 48, 34, 0, 0 };

s32 g_CountdownBoardOffset = 0;

CVec g_CountdownCellColors[] = { { 255, 32, 0, 96 }, { 64, 16, 0, 96 }, { 0, 64, 255, 96 }, { 0, 16, 64, 96 } };

s32 g_RaceOptionPulseAngle = 0;

#if !defined(VERSION_JAPAN)
s16 g_RaceOptionScroll0 = -240;
#else
s16 g_RaceOptionScroll0 = -192;
#endif

#if !defined(VERSION_JAPAN)
s16 g_RaceOptionScroll1 = 240;
#else
s16 g_RaceOptionScroll1 = 192;
#endif

#if !defined(VERSION_JAPAN)
char g_RaceOptionMarquee[4][2][20] = {
    { "  RAGE RACER GE", "TS YOU GOING!  " },
    { "  RAGE RACER GE", "TS YOU GOING!  " },
    { "   KICK BACK AN", "D CHILL OUT!   " },
    { "     SLASH THOS", "E RECORDS!     " },
#else
char g_RaceOptionMarquee[4][2][16] = {
    { "RAGE RACER  ", "RAGE RACER  " },
    { "RAGE RACER  ", "RAGE RACER  " },
    { "IMPROVE ON T", "HE RECORD!  " },
    { "TAKE A COFFE", "E BREAK!    " },
#endif
};
