#include <sys/types.h>

#include "common.h"
#include "game/audio.h"
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

void SpuVmKeyOnCore(u_char voice, u_short volumeLeft, u_short volumeRight, u_short left, u_short right) {
    u_short i;
    u_short lowMask;
    u_short highMask;

    ((u_short *)g_SndVoiceRegs)[voice * 8] = volumeLeft;
    ((u_short *)g_SndVoiceRegs)[voice * 8 + 1] = volumeRight;
    g_SndVoiceFlags[voice] |= 3;
    if (voice < 16) {
        lowMask = 1 << voice;
        highMask = 0;
    } else {
        lowMask = 0;
        highMask = 1 << (voice - 16);
    }

    g_SndVoiceState[voice].pitch = 10;
    for (i = 0; i < g_SndVoiceCount; i++) {
        g_SndVoiceState[i].active &= 1;
    }
    g_SndVoiceState[voice].active = 2;
    g_SndVoiceState[voice].age = 0;
    g_SndKeyOnLow |= lowMask;
    g_SndKeyOnHigh |= highMask;
    g_SndKeyOffLow &= ~g_SndKeyOnLow;
    g_SndKeyOffHigh &= ~g_SndKeyOnHigh;
    ((u_short *)g_SndSpuRegs)[0x194 / 2] = lowMask;
    ((u_short *)g_SndSpuRegs)[0x196 / 2] = highMask;
}
