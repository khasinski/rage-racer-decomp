#include "common.h"
#include "game/audio.h"
#include "game/sound.h"

void PlaySequence(void) { SsSeqPlay(g_SeqHandle.value, 1, 0); }

void StopSequence(void) { SsSeqStop(g_SeqHandle.value); }

void StartSequenceFadeOut(void) {
    g_SeqVolumeFadeStep = -4;
    g_ReverbFadeStep = -3;
}


void UpdateSequenceFadeOut(void) {
    if (g_AudioRuntimeState.reverbFadeStep != 0) {
        g_AudioRuntimeState.reverbDepthLeft += g_AudioRuntimeState.reverbFadeStep;
        if (g_AudioRuntimeState.reverbDepthLeft < 0) {
            g_AudioRuntimeState.reverbDepthLeft = 0;
        }
        g_AudioRuntimeState.reverbDepthRight += g_AudioRuntimeState.reverbFadeStep;
        if (g_AudioRuntimeState.reverbDepthRight < 0) {
            g_AudioRuntimeState.reverbDepthRight = 0;
        }
        if (g_AudioRuntimeState.reverbDepthLeft == 0 && g_AudioRuntimeState.reverbDepthRight == 0) {
            g_AudioRuntimeState.reverbFadeStep = 0;
        }
    }

    SetReverbDepth(g_ReverbDepthL, g_ReverbDepthR);

    g_SeqVolume += g_SeqVolumeFadeStep;
    if (g_SeqVolume <= 0) {
        g_SeqVolume = 0;
        g_SeqVolumeFadeStep = 0;
        StopSequence();
        CloseAudioSlot(6);
        SetReverbDepth(0x28, 0x28);
    }

    SetSequenceVolume(g_SeqVolume);
}

void ApplyDuckedSequenceAudio(void) {
    SsSeqSetVol(g_SeqHandle.value, (s16)(g_SeqVolume * 3 / 4), (s16)(g_SeqVolume * 3 / 4));
    SetReverbDepth(0x3C, 0x3C);
}
