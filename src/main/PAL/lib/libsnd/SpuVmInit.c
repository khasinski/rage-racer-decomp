#include <sys/types.h>

#include "common.h"
#include "psyq/snd.h"
#include "game/audio.h"

#define SND_CURRENT_VOICE_QUALIFIER volatile
#include "psyq/snd_internal.h"
#include "psyq/spu_internal.h"

void SpuVmInit(u_char voices) {
    u_short i;
    u_short offset;
    u_long count;
    u_short voice;
    u_short lowMask;
    u_short highMask;
    volatile u_short *spu;

    _spu_setTransferCompletionFlag(0);
    g_UnusedVmInitWord = 0;
    g_SndDamper = 0;
    SpuInitMalloc(0x20, g_SpuMallocArea);

    for (i = 0; i < 192; i++) {
        ((u_short *)g_SndVoiceRegs)[i] = 0;
    }
    for (i = 0; i < 24; i++) {
        g_SndVoiceFlags[i] = 0;
    }
    g_SndVabOpenCount = 0;
    for (i = 0; i < 16; i++) {
        g_SndVabStatus[i] = 0;
    }
    count = voices;
    if (count >= 24) {
        g_SndVoiceCount = 24;
    } else {
        g_SndVoiceCount = count;
    }

    for (i = 0; i < g_SndVoiceCount; i++) {
        g_SndVoiceState[i].age = 0x18;
        g_SndVoiceState[i].seq_sep = -1;
        g_SndVoiceState[i].vag = 0xFF;
        g_SndVoiceState[i].active = 0;
        g_SndVoiceState[i].pitch = 0;
        g_SndVoiceState[i].env = 0;
        g_SndVoiceState[i].program_index = 0;
        g_SndVoiceState[i].program = 0;
        g_SndVoiceState[i].tone = 0xFF;
        g_SndVoiceState[i].base_volume = 0;
        g_SndVoiceState[i].pan = 0x40;
        g_SndVoiceState[i].auto_volume = 0;
        g_SndVoiceState[i].volume_step = 0;
        g_SndVoiceState[i].volume_counter = 0;
        g_SndVoiceState[i].volume_counter_reload = 0;
        g_SndVoiceState[i].auto_pan = 0;
        g_SndVoiceState[i].pan_step = 0;
        g_SndVoiceState[i].pan_counter = 0;
        g_SndVoiceState[i].pan_counter_reload = 0;
        g_SndVoiceState[i].start_pan = 0;
        g_SndVoiceState[i].start_volume = 0;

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

    g_SndReverbAttr.depth.left = 0x3FFF;
    g_SndReverbAttr.depth.right = 0x3FFF;
    g_SndKeyOnLow = 0;
    g_SndKeyOnHigh = 0;
    g_SndKeyOffLow = 0;
    g_SndReverbOnLow = 0;
    g_SndReverbOnHigh = 0;
    g_SndReverbAttr.mask = 0;
    g_SndReverbAttr.mode = 0;
    g_SndReservedVoiceCount = 0;
    g_SndMonoMode = 0;
    g_SndVabProgMax = 0x80;
    SsUtFlush();
}
