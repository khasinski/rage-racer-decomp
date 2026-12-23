#include "common.h"
#include "game/audio.h"
#include "game/audio_internal.h"
#include "game/sound.h"
#include "psyq/snd.h"
#include "game/car.h"

s32 InterpolateAudioParameter(s32 parameter, s32 position, s32 bank) {
    s32 index;
    s32 x0;
    s32 y0;
    s32 value;

    for (index = 1; index < 9; index++) {
        if (position < g_EngineSoundCurves[bank][parameter].positions[index]) {
            break;
        }
    }

    x0 = g_EngineSoundCurves[bank][parameter].positions[index - 1];
    y0 = g_EngineSoundCurves[bank][parameter].values[index - 1];
    value = (g_EngineSoundCurves[bank][parameter].values[index] - y0) * (position - x0) /
                (g_EngineSoundCurves[bank][parameter].positions[index] - x0) +
            y0;
    return value < 0 ? 0 : value >= 0x80 ? 0x7F : value;
}

void UpdateLoadedAudioVoices(s32 position, s32 bank) {
    s32 i;
    s32 bend;
    s32 volume;

    position = position * 0x2800 / g_EngineSoundState.maxRpm;

    if (bank != g_EngineSoundState.bank) {
        for (i = 0; i < 6; i++) {
            if (g_EngineSoundState.slotActive[i] != 0 &&
                g_SoundSlotTone[i][0] != g_SoundSlotTone[i][1]) {
                PlaySoundSlotVoice(i, bank, 3);
            }
        }
        g_EngineSoundState.bank = bank;
    }

    for (i = 0; i < 6; i++) {
        if (g_EngineSoundState.slotActive[i] != 0) {
            bend = InterpolateAudioParameter(i * 2, position, bank);
            volume = InterpolateAudioParameter(i * 2 + 1, position, bank);
            SetSoundSlotTone(i, bend, volume * g_EngineSoundState.volumeScale / 128, bank, 3);
        }
    }

    g_EngineSoundState.position = position;
    ApplyPanVoiceVolume();
    UpdateBasicEffectVoices();
    UpdateIndexedEffectVoice();
    UpdateEffectVoiceStates();
}

void SetDefaultReverbDepth(void) {
    SetReverbDepth(0x28, 0x28);
}

void InitSequenceAudio(void) {
    _SsVmInit(0);
    SsSetVoiceCount(0x12);
    SetReverbDepth(0x28, 0x28);
    g_ReverbFadeStep = 0;
    RefreshSequenceVolumeScale();
}

void InitEffectVoiceRuntime(void) {
    AudioRuntimeState *runtime = &g_AudioRuntimeState;
    s32 i;

    _SsVmInit(0);
    SsSetVoiceCount(8);

    for (i = 0; i < 2; i++) {
        g_MusicChannels[i].mode = -1;
        g_MusicChannels[i].left.value = -1;
        g_MusicChannels[i].right.value = -1;
        runtime->musicChannels[i].volRight.value = 0;
        g_MusicChannels[i].volLeft.value = 0;
    }

    for (i = 0; i < 4; i++) {
        g_EffectVoices[i].state = -1;
        g_EffectVoices[i].note.value = -1;
        g_EffectVoices[i].tone = -1;
        g_EffectVoices[i].pitch.value = 0x1E00;
        g_EffectVoices[i].volume = 0;
    }

    g_PanVoiceVolumeR = -1;
    g_PanVoiceVolumeL = -1;
    g_IndexedEffectIndexPrev = -1;
    g_IndexedEffectIndex = -1;
    g_PanVoiceActive = 0;
    g_IndexedEffectPitch = 0x1E00;

    SetEffectVoicesEnabled(1);
    SetReverbPreset(2, 0, 0);
    SetLoadedTableVolumeScale(g_CarSoundVolumeScales[GetOwnedCarAssetIndex(g_PlayerCarIndex)]);
}

void RestoreReverbDepth(s32 enabled) {
    if (enabled != 0) {
        SetReverbDepth(g_ReverbDepthL, g_ReverbDepthR);
    } else {
        SetReverbDepth(0, 0);
    }
}

void ForcePanVoiceEnabled(s32 enabled) {
    s32 values[2];
    s32 *current = &g_PanVoiceVolumeL;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (current[i] < 2) {
            values[i] = 0;
        } else {
            values[i] = current[i];
        }
    }

    if (enabled != 0) {
        s32 tone = 0;

        SetScaledVoiceVolume(0x15, values[0], values[1]);
        SsUtKeyOnV(0x15, g_VabIds[0], 0xF, tone, 0x3C, 0, 0, 0);
    } else {
        SsUtKeyOffV(0x15);
    }
}
