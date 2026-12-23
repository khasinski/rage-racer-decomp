#include "common.h"
#include "psyq/spu.h"
#include "psyq/snd.h"
#include "game/audio.h"

#include "psyq/snd_internal.h"
/* The four pending key registers, flushed below into the SPU as
 * spu[0xC4]/[0xC5] = KON 0x1F801D88 and spu[0xC6]/[0xC7] = KOFF 0x1F801D8C,
 * which is what settles which pair is which. */

void SsUtFlush(void) {
    long i;
    u_long silent;

    g_SndVoiceSilenceIndex = (g_SndVoiceSilenceIndex + 1) & 0xF;
    g_SndVoiceSilenceHistory[g_SndVoiceSilenceIndex] = 0;
    for (i = 0; i < g_SndVoiceCount; i++) {
        g_SndVoiceState[i].env = ((u_short *)g_SndSpuRegs)[i * 8 + 6];
        if (g_SndVoiceState[i].env == 0) {
            g_SndVoiceSilenceHistory[g_SndVoiceSilenceIndex] |= 1 << i;
        }
    }

    if (g_SndReservedVoiceCount == 0) {
        silent = 0xFFFFFFFF;
        for (i = 0; i < 15; i++) {
            silent &= g_SndVoiceSilenceHistory[i];
        }
        for (i = 0; i < g_SndVoiceCount; i++) {
            if (silent & (1 << i)) {
                if (g_SndVoiceState[i].active == 2) {
                    SpuSetNoiseVoice(0, 0xFFFFFF);
                }
                g_SndVoiceState[i].active = 0;
            }
        }
    }

    g_SndKeyOnLow &= ~g_SndKeyOffLow;
    g_SndKeyOnHigh &= ~g_SndKeyOffHigh;
    for (i = 0; i < 24; i++) {
        if (g_SndVoiceState[i].auto_volume) {
            SpuVmAutoVolTick((short)i);
        }
        if (g_SndVoiceState[i].auto_pan) {
            SpuVmAutoPanTick((short)i);
        }
    }

    for (i = 0; i < 24; i++) {
        if (g_SndVoiceFlags[i] & 1) {
            ((u_short *)g_SndSpuRegs)[i * 8] = ((u_short *)g_SndVoiceRegs)[i * 8];
            ((u_short *)g_SndSpuRegs)[i * 8 + 1] = ((u_short *)g_SndVoiceRegs)[i * 8 + 1];
        }
        if (g_SndVoiceFlags[i] & 4) {
            ((u_short *)g_SndSpuRegs)[i * 8 + 2] = ((u_short *)g_SndVoiceRegs)[i * 8 + 2];
        }
        if (g_SndVoiceFlags[i] & 8) {
            ((u_short *)g_SndSpuRegs)[i * 8 + 3] = ((u_short *)g_SndVoiceRegs)[i * 8 + 3];
        }
        if (g_SndVoiceFlags[i] & 0x10) {
            ((u_short *)g_SndSpuRegs)[i * 8 + 4] = ((u_short *)g_SndVoiceRegs)[i * 8 + 4];
            ((u_short *)g_SndSpuRegs)[i * 8 + 5] = ((u_short *)g_SndVoiceRegs)[i * 8 + 5];
        }
        g_SndVoiceFlags[i] = 0;
    }

    ((volatile u_short *)g_SndSpuRegs)[198] = g_SndKeyOffLow;
    ((volatile u_short *)g_SndSpuRegs)[199] = g_SndKeyOffHigh;
    ((volatile u_short *)g_SndSpuRegs)[196] = g_SndKeyOnLow;
    ((volatile u_short *)g_SndSpuRegs)[197] = g_SndKeyOnHigh;
    ((volatile u_short *)g_SndSpuRegs)[204] = g_SndReverbOnLow;
    ((volatile u_short *)g_SndSpuRegs)[205] = g_SndReverbOnHigh;
    g_SndKeyOffLow = 0;
    g_SndKeyOffHigh = 0;
    g_SndKeyOnLow = 0;
    g_SndKeyOnHigh = 0;
    asm(".globl func_80076060\nfunc_80076060 = SsUtFlush + 0xbc");
}
