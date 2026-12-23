#include "common.h"
#include "game/memcard.h"
#include "game/render_internal.h"

#if !defined(VERSION_JAPAN)
u8 g_SpriteFontU[] = {
      0,   0,  36,  72,  84,  72,  24,  72,  24,  72,  24,  72,  24,  72,  24,  72,
     48,  72,  60,  72,  24,  72,  24,  72,   0,  72,  24,  72,  12,  72,  24,  72,
    120,  48, 132,  48, 144,  48, 156,  48, 168,  48, 180,  48, 192,  48, 204,  48,
    216,  48, 228,  48,  24,  72,  24,  72,  24,  72,  24,  72,  24,  72,  24,  72,
     24,  72,   0,   0,  12,   0,  24,   0,  36,   0,  48,   0,  60,   0,  72,   0,
     84,   0,  96,   0, 108,   0, 120,   0, 132,   0, 144,   0, 156,   0, 168,   0,
    180,   0, 192,   0, 204,   0, 216,   0, 228,   0, 240,   0,   0,  24,  12,  24,
     24,  24,  36,  24,  48,  24,  48,  72,  24,  72,  60,  72,  24,  72,  24,  72,
     24,  72,  60,  24,  72,  24,  84,  24,  96,  24, 108,  24, 120,  24, 132,  24,
    144,  24, 156,  24, 168,  24, 180,  24, 192,  24, 204,  24, 216,  24, 228,  24,
    240,  24,   0,  48,  12,  48,  24,  48,  36,  48,  48,  48,  60,  48,  72,  48,
     84,  48,  96,  48, 108,  48,  48,  72,  24,  72,  60,  72,  24,  72,  24,  72,
};
#endif

#if !defined(VERSION_JAPAN)
u8 g_SpriteFontWidth[] = {
     4, 12,  6, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 10,  9, 10, 10, 10,  8, 10, 10,  3,  8, 10,  9, 11, 10, 10,
     8, 10,  9,  8,  9, 10, 10, 12, 10,  8, 10, 12, 12, 12, 12, 12,
    12,  8,  9,  8,  8,  8,  7,  8,  8,  4,  7,  8,  3, 11,  7,  8,
     9,  8,  6,  8,  7,  8,  8, 10,  9,  8,  8, 12, 12, 12, 12, 12,
};
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage0[] = { { "Select file to save.", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage0[] = { { 148, 48, 36, 1 }, { 0, 120, 172, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage1[] = { { "Select file to load.", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage1[] = { { 212, 96, 36, 1 }, { 0, 120, 172, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage2[] = {
    { "No Memory card.", 2, { 0, 0, 0 } },
    { "Please insert a Memory card.", 0, { 0, 0, 0 } },
#else
MemoryCardMessageRow g_McMessage2[] = {
    { 172, 120, 84, 1 },
    { 148, 144, 76, 2 },
    { 172, 120, 84, 1 },
    { 72, 120, 12, 1 },
    { 204, 168, 36, 1 },
    { 108, 0, 12, 1 },
    { 96, 48, 12, 1 },
    { 120, 120, 52, 0 },
#endif
};

#if defined(VERSION_PAL) || defined(VERSION_USA)
MemoryCardMessageRow g_McMessage3[] = { { "Memory card full.", 2, { 0, 0, 0 } }, { "Please delete a file.", 0, { 0, 0, 0 } } };
#elif defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage3[] = {
    { 172, 120, 84, 1 },
    { 36, 24, 12, 1 },
    { 0, 48, 48, 1 },
    { 0, 168, 24, 1 },
    { 96, 72, 28, 2 },
    { 0, 48, 36, 1 },
    { 24, 168, 96, 1 },
    { 96, 48, 12, 1 },
    { 120, 120, 52, 0 },
};
#else
MemoryCardMessageRow g_McMessage3[] = { { "Memory card full.", 2, { 0, 0, 0 } }, { "Please delete file.", 0, { 0, 0, 0 } } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage4[] = {
    { "No data in Memory card.", 2, { 0, 0, 0 } },
    { "Please insert another card.", 0, { 0, 0, 0 } },
#else
MemoryCardMessageRow g_McMessage4[] = {
    { 172, 120, 84, 1 },
    { 0, 0, 12, 1 },
    { 0, 48, 48, 1 },
    { 160, 144, 64, 2 },
    { 240, 168, 12, 1 },
    { 36, 24, 12, 1 },
    { 220, 120, 36, 1 },
    { 72, 120, 12, 1 },
    { 204, 168, 36, 1 },
    { 108, 0, 12, 1 },
    { 96, 48, 12, 1 },
    { 120, 120, 52, 0 },
#endif
};

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage5[] = { { "New Memory card.", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage5[] = { { 172, 120, 84, 1 }, { 84, 24, 12, 2 }, { 180, 0, 72, 1 }, { 124, 96, 88, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage6[] = {
    { "Format Memory card?", 2, { 0, 0, 0 } },
    { "                      Yes       No", 0, { 0, 0, 0 } },
#else
MemoryCardMessageRow g_McMessage6[] = {
    { 180, 0, 72, 1 },
    { 84, 96, 24, 1 },
    { 144, 0, 36, 3 },
    { 224, 144, 24, 4 },
    { 120, 168, 36, 0 },
#endif
};

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage8[] = {
    { "Overwrite old file?", 2, { 0, 0, 0 } },
    { "                      Yes       No", 0, { 0, 0, 0 } },
#else
MemoryCardMessageRow g_McMessage8[] = {
    { 156, 168, 12, 1 },
    { 192, 168, 12, 1 },
    { 36, 24, 12, 1 },
    { 0, 144, 148, 3 },
    { 224, 144, 24, 4 },
    { 120, 168, 36, 0 },
#endif
};

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage10[] = {
    { "Overwrite old file?", 2, { 0, 0, 0 } },
    { "                      Yes       No", 0, { 0, 0, 0 } },
#else
MemoryCardMessageRow g_McMessage10[] = {
    { 168, 168, 12, 1 },
    { 192, 168, 12, 1 },
    { 36, 24, 12, 1 },
    { 0, 144, 148, 3 },
    { 224, 144, 24, 4 },
    { 120, 168, 36, 0 },
#endif
};

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage12[] = {
    { "Overwrite old file?", 2, { 0, 0, 0 } },
    { "                      Yes       No", 0, { 0, 0, 0 } },
#else
MemoryCardMessageRow g_McMessage12[] = {
    { 180, 168, 12, 1 },
    { 192, 168, 12, 1 },
    { 36, 24, 12, 1 },
    { 0, 144, 148, 3 },
    { 224, 144, 24, 4 },
    { 120, 168, 36, 0 },
#endif
};

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage14[] = { { "Now accessing Memory card.", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage14[] = { { 172, 120, 84, 1 }, { 0, 0, 84, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage15[] = { { "Memory card error.", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage15[] = {
    { 172, 120, 84, 1 },
    { 36, 24, 12, 1 },
    { 232, 72, 24, 1 },
    { 204, 0, 12, 1 },
    { 96, 72, 28, 0 },
};
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage16[] = { { "LOAD DATA OK!", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage16[] = { { 0, 0, 108, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage17[] = { { "SAVE DATA OK!", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage17[] = { { 0, 24, 108, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage18[] = { { "FORMAT DATA OK!", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage18[] = { { 0, 48, 108, 0 } };
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow g_McMessage19[] = { { "No file found.", 2, { 0, 0, 0 } }, { "Choose another file.", 0, { 0, 0, 0 } } };
#else
MemoryCardMessageRow g_McMessage19[] = {
    { 0, 48, 48, 1 },
    { 160, 144, 64, 2 },
    { 240, 168, 12, 1 },
    { 36, 24, 12, 1 },
    { 24, 168, 60, 1 },
    { 84, 120, 88, 0 },
};
#endif

#if !defined(VERSION_JAPAN)
MemoryCardMessageRow *g_McMessageRows[] = {
#else
MemoryCardMessageRow *g_McMessageRows[] = {
#endif
     g_McMessage0,  g_McMessage1,  g_McMessage2,  g_McMessage3,
     g_McMessage4,  g_McMessage5,  g_McMessage6,  g_McMessage6,
     g_McMessage8,  g_McMessage8, g_McMessage10, g_McMessage10,
    g_McMessage12, g_McMessage12, g_McMessage14, g_McMessage15,
    g_McMessage16, g_McMessage17, g_McMessage18, g_McMessage19,
};

s16 g_McMessageColumnX[] = { 96, 120, 180, 0 };
