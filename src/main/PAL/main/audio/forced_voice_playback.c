#include "common.h"
#include "game/audio.h"
#include "game/audio_internal.h"
#include "game/sound.h"
#include "psyq/snd.h"

void ForceBasicEffectVoicesEnabled(s32 enabled) {
    s32 tone = 0;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (enabled != 0) {
            SsUtKeyOnV((s16)(i + 8), g_VabIds[0], g_MusicChannels[i].left.half[0], tone,
                       0x3C, 0, 0, 0);
            SetScaledVoiceVolume(i + 8, g_MusicChannels[i].volLeft.value,
                                 g_MusicChannels[i].volRight.value);
        } else {
            SsUtKeyOffV((s16)(i + 8));
        }
    }
}

void ForceIndexedEffectVoiceEnabled(s32 enabled) {
    if (enabled != 0) {
        if (g_IndexedEffectIndexPrev < 0) {
            return;
        }
        StartIndexedEffectVoice(g_IndexedEffects[g_IndexedEffectIndexPrev].tone);
    } else {
        StopIndexedEffectVoice();
    }

    if (g_IndexedEffectIndexPrev >= 0) {
        s32 tone = g_IndexedEffects[g_IndexedEffectIndexPrev].tone;
        s32 note = g_IndexedEffectPitch >> 7;
        s32 fine = g_IndexedEffectPitch & 0x7F;
        s32 volume =
            g_IndexedEffectVolume * g_IndexedEffects[g_IndexedEffectIndexPrev].volume / 128;

        SetScaledVoiceVolume(0x14, volume, volume);
        SsUtChangePitch(0x14, 0, (s16)tone, 0x3C, 0, (s16)note, fine);
    }
}

void ForcePitchEffectVoicesEnabled(s32 enabled) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (enabled != 0) {
            SsUtKeyOnV((s16)(i + 10), g_VabIds[0], g_EffectVoices[i].note.half.value,
                       g_EffectVoices[i].tone, 0x3C, 0, 0, 0);
            SetScaledVoiceVolume(i + 10, g_EffectVoices[i].volume, g_EffectVoices[i].volume);
            SsUtChangePitch((s16)(i + 10), 0, g_EffectVoices[i].note.half.value, 0x3C, 0,
                            (s16)(g_EffectVoices[i].pitch.value >> 7),
                            g_EffectVoices[i].pitch.half.fraction & 0x7F);
        } else {
            SsUtKeyOffV((s16)(i + 10));
        }
    }
}

void ForceSoundSlotVoicePlayback(s32 enabled) {
    s32 i;
    s32 bend;
    s32 volume;

    SetSoundSlotVoicesEnabled(enabled);

    if (enabled != 0) {
        for (i = 0; i < 6; i++) {
            if (g_EngineSoundState.slotActive[i] != 0 &&
                g_SoundSlotTone[i][0] != g_SoundSlotTone[i][1]) {
                PlaySoundSlotVoice(i, g_EngineSoundState.bank, 3);
            }
        }

        for (i = 0; i < 6; i++) {
            if (g_EngineSoundState.slotActive[i] != 0) {
                bend = InterpolateAudioParameter(i * 2, g_EngineSoundState.position,
                                                 g_EngineSoundState.bank);
                volume = InterpolateAudioParameter(i * 2 + 1, g_EngineSoundState.position,
                                                 g_EngineSoundState.bank);
                SetSoundSlotTone(i, bend, volume * g_EngineSoundState.volumeScale / 128,
                                 g_EngineSoundState.bank, 3);
            }
        }
    }
}

void ForceAllEffectVoicesEnabled(s32 enabled) {
    ForcePanVoiceEnabled(enabled);
    ForceBasicEffectVoicesEnabled(enabled);
    ForceIndexedEffectVoiceEnabled(enabled);
    ForcePitchEffectVoicesEnabled(enabled);
    ForceSoundSlotVoicePlayback(enabled);
}
