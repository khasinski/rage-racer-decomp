#include "psyq/snd.h"

#define SND_CURRENT_VOICE_QUALIFIER volatile
#include "psyq/snd_internal.h"

void _SsVmInit(int voices) {
    short i;
    short offset;
    u_short voice;
    u_short lowMask;
    u_short highMask;
    volatile u_short *spu;

    for (i = 0; i < g_SndVoiceCount; i++) {
        g_SndVoiceState[i].age = 0x18;
        g_SndVoiceState[i].vag = 0xFF;
        g_SndVoiceState[i].active = 0;
        g_SndVoiceState[i].pitch = 0;
        g_SndVoiceState[i].env = 0;
        g_SndVoiceState[i].seq_sep = 0xFF;
        g_SndVoiceState[i].program_index = 0;
        g_SndVoiceState[i].program = 0;
        g_SndVoiceState[i].tone = 0xFF;
        offset = i * 8;
        spu = (volatile u_short *)g_SndSpuRegs + offset;
        spu[3] = 0x200;
        spu[2] = 0x1000;
        spu[4] = 0x80FF;
        spu[0] = 0;
        spu[1] = 0;
        spu[5] = 0x4000;

        g_SndCurrentVoice = i;
        voice = g_SndCurrentVoice;
        if (voice < 16) {
            lowMask = 1 << voice;
            highMask = 0;
        } else {
            lowMask = 0;
            highMask = 1 << (voice - 16);
        }
        g_SndVoiceState[voice].active = 0;
        g_SndVoiceState[voice].pitch = 0;
        g_SndVoiceState[voice].vag = 0;
        g_SndKeyOffLow |= lowMask;
        g_SndKeyOffHigh |= highMask;
        g_SndKeyOnLow &= ~g_SndKeyOffLow;
        g_SndKeyOnHigh &= ~g_SndKeyOffHigh;
    }
}
