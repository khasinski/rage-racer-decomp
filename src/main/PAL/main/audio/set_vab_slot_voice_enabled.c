#include "common.h"
#include "game/audio.h"
#include "game/sound.h"
#include "psyq/snd.h"

void SetVabSlotVoiceEnabled(s32 voice, s32 enabled, s32 vabSlot) {
    if (enabled != 0) {
        if (g_EngineSoundState.slotActive[voice] == 0) {
            StartVabSlotVoice(voice, 0, (s16)vabSlot);
            g_EngineSoundState.slotActive[voice] = 1;
        }
    } else {
        if (g_EngineSoundState.slotActive[voice] != 0) {
            StopDirectVoice(voice);
            g_EngineSoundState.slotActive[voice] = 0;
        }
    }
}

void SetSequenceVolume(s32 volume) {
    g_SeqVolume = volume;
    SsSeqSetVol(g_SeqHandle.value, (s16)volume, (s16)volume);
}
