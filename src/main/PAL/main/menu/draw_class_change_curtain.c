#include "common.h"
#include "game/menu.h"
#include "game/render.h"
#include "game/scratchpad.h"

s32 DrawClassChangeCurtain(s32 step) {
    void *ot = SCRATCH_OT_BASE;
    s32 slide;
    s16 y;

    if (step == 0) {
        g_ClassChangeCurtainSlide = 0;
    } else {
        if (step < 0) {
            g_ClassChangeCurtainSlide += step;
            if (g_ClassChangeCurtainSlide < 0) {
                g_ClassChangeCurtainSlide = 0;
            }
        }

        slide = g_ClassChangeCurtainSlide;
        if (slide >= 0 && g_MenuAltLayout == 0) {
            if (slide >= 0x10) {
                slide = 0xF;
            }
            y = (u32)(slide << 9) / 32 - 0xF0;
            DrawSolidRect(ot, 0, y, 0x140, 0xF0, 0x95, 0x25, 0x1E, 0xFF);
            y = 0xF0 - y;
            DrawSolidRect(ot, 0, y, 0x140, 0xF0, 0x95, 0x25, 0x1E, 0xFF);
        }

        if (step > 0) {
            g_ClassChangeCurtainSlide += step;
            if (g_ClassChangeCurtainSlide >= 0x1A) {
                g_ClassChangeCurtainSlide = 0x19;
            }
        }
        return g_ClassChangeCurtainSlide;
    }
}
