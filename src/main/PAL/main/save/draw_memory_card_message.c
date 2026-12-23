#include "common.h"
#include "game/memcard.h"
#include "game/menu.h"
#include "game/prim.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"

/* Messages 0x10 to 0x12 are pictures rather than text. */
#define IS_PICTURE_MESSAGE(index) ((index) == 0x10 || (index) == 0x11 || (index) == 0x12)

void DrawMemoryCardMessage(s32 index) {
    MemoryCardMessageRow *entry;
    s32 x;
    s32 y;
    u8 code;
    u8 *next;
    u8 *base;

#if defined(VERSION_JAPAN)
    x = 0x60;
    y = 0x40;
    next = SCRATCH_PRIM_CURSOR_AS(u8);
    base = g_DrawBuffer + 0xCC;
    entry = g_McMessageRows[index];
    for (code = 1; code != 0; entry++) {
        if (code != 1) {
            x = g_McMessageColumnX[code - 2];
            y = 0x60;
        }
        next = GameQueueSprite(base, next, x, y, entry->width, 0x18, entry->u, entry->v, 0x7F81);
        x += entry->width;
        code = entry->next;
    }

    if (index == 6 || index == 8 || index == 0xA || index == 0xC) {
        next = GameQueueSprite(base, next, 0xA8, 0x60, 0xC, 0x18, 0xF4, 0x30, 0x7F81);
    }
    if (index == 7 || index == 9 || index == 0xB || index == 0xD) {
        next = GameQueueSprite(base, next, 0x6C, 0x60, 0xC, 0x18, 0xF4, 0x30, 0x7F81);
    }
    if (index == 5 && (g_SceneTimer & 0x10) != 0) {
        next = GameQueueSprite(base, next, 0x108, 0x60, 0xC, 0x18, 0xF4, 0x18, 0x7F81);
    }
    if (IS_PICTURE_MESSAGE(index)) {
        next = QueueDrawModePrim(base, next, 0x3F);
    } else {
        next = QueueDrawModePrim(base, next, 0x3D);
    }
#else
    entry = g_McMessageRows[index];
    x = 0x60;
    y = 0x40;
    if (!IS_PICTURE_MESSAGE(index)) {
        for (code = 1; code != 0; entry++) {
            if (code != 1) {
                x = g_McMessageColumnX[code - 2];
                y = 0x60;
            }
            DrawSpriteString(x, y, entry->text, 0x7F81);
            code = entry->next;
        }
    }

    base = g_DrawBuffer + 0xCC;
    next = SCRATCH_PRIM_CURSOR_AS(u8);
    if (index == 6 || index == 8 || index == 0xA || index == 0xC) {
        next = GameQueueSprite(base, next, 0xDE, 0x60, 0xC, 0x18, 0x84, 0x48, 0x7F81);
    }
    if (index == 7 || index == 9 || index == 0xB || index == 0xD) {
        next = GameQueueSprite(base, next, 0xAC, 0x60, 0xC, 0x18, 0x84, 0x48, 0x7F81);
    }
    if (index == 5 && (g_SceneTimer & 0x10) != 0) {
        next = GameQueueSprite(base, next, 0x108, 0x60, 0xC, 0x18, 0x90, 0x48, 0x7F81);
    }
    if (IS_PICTURE_MESSAGE(index)) {
        next = GameQueueSprite(base, next, x, y, 0x6C, 0x18, 0, (index - 0x10) * 0x18, 0x7F81);
        next = QueueDrawModePrim(base, next, 0x3F);
    } else {
        next = QueueDrawModePrim(base, next, 0x3D);
    }
#endif
    SCRATCH_PRIM_CURSOR_AS(u8) = next;
}
