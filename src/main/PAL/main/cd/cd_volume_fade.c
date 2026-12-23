#include "common.h"
#include "game/cd.h"
#include "game/cd_internal.h"

void StartCdVolumeFade(s32 frames) {
    g_CdFadeFrames = frames;
    if (frames >= 0x1000) {
        g_CdFadeFrames = 0xFFF;
    }
    if (g_CdFadeFrames < -0xFFF) {
        g_CdFadeFrames = -0xFFF;
    }
}

/* Ramps the live mix (g_CdMix) to silence while g_CdFadeFrames is positive and
 * back up to g_CdMixFull while it is negative. Both are 12.12 fixed point:
 * shifted right 12 they give the 0..0x7F bytes CdMix wants. */
void StepCdVolumeFade(void) {
    u8 volume[4];

    if (g_CdFadeFrames > 0) {
        g_CdMix.leftToLeft = g_CdMix.leftToLeft * (g_CdFadeFrames - 1) / g_CdFadeFrames;
        g_CdMix.leftToRight = g_CdMix.leftToRight * (g_CdFadeFrames - 1) / g_CdFadeFrames;
        g_CdMix.rightToRight = g_CdMix.rightToRight * (g_CdFadeFrames - 1) / g_CdFadeFrames;
        g_CdMix.rightToLeft = g_CdMix.rightToLeft * (g_CdFadeFrames - 1) / g_CdFadeFrames;
        g_CdFadeFrames--;
    } else if (g_CdFadeFrames < 0) {
        s32 framesLeft = ~g_CdFadeFrames;

        g_CdMix.leftToLeft = g_CdMixFull.leftToLeft -
            (g_CdMixFull.leftToLeft - g_CdMix.leftToLeft) * framesLeft / (framesLeft + 1);
        g_CdMix.leftToRight = g_CdMixFull.leftToRight -
            (g_CdMixFull.leftToRight - g_CdMix.leftToRight) * framesLeft / (framesLeft + 1);
        g_CdMix.rightToRight = g_CdMixFull.rightToRight -
            (g_CdMixFull.rightToRight - g_CdMix.rightToRight) * framesLeft / (framesLeft + 1);
        g_CdMix.rightToLeft = g_CdMixFull.rightToLeft -
            (g_CdMixFull.rightToLeft - g_CdMix.rightToLeft) * framesLeft / (framesLeft + 1);
        g_CdFadeFrames++;
    }

    volume[0] = g_CdMix.leftToLeft / 4096;
    volume[1] = g_CdMix.leftToRight / 4096;
    volume[2] = g_CdMix.rightToRight / 4096;
    volume[3] = g_CdMix.rightToLeft / 4096;
    CdMix(volume);
}
