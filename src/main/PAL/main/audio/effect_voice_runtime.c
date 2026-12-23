#include "common.h"
#include "game/audio.h"
#include "game/audio_internal.h"
#include "psyq/snd.h"
#include "game/sound.h"

void SetPanVoiceTargetVolume(s32 left, s32 right) {
    if (left >= 0) {
        if (left > 0x80) {
            left = 0x80;
        }
    } else {
        left = 0;
    }

    if (right >= 0) {
        if (right > 0x80) {
            right = 0x80;
        }
    } else {
        right = 0;
    }

    if (g_StereoOutput != 0) {
        g_PanVoiceVolumeL = left;
        g_PanVoiceVolumeR = right;
    } else {
        s32 temp = (left + right) / 2;

        g_PanVoiceVolumeL = temp;
        g_PanVoiceVolumeR = temp;
    }
}

void ApplyPanVoiceVolume(void) {
    s32 values[2];
    s32 *current = &g_PanVoiceVolumeL;
    s32 changed;
    s32 i;

    changed = 0;
    for (i = 0; i < 2; i++) {
        if (current[i] < 2) {
            values[i] = 0;
        } else {
            values[i] = current[i];
            changed = 1;
        }
    }

    if (changed != 0) {
        SetScaledVoiceVolume(0x15, values[0], values[1]);
        if (g_PanVoiceActive == 0) {
            SsUtKeyOnV(0x15, g_VabIds[0], 0xF, 0, 0x3C, 0, 0, 0);
        }
    } else if (g_PanVoiceActive != 0) {
        SsUtKeyOffV(0x15);
    }

    g_PanVoiceActive = changed;
}

void StartIndexedEffectVoice(s32 baseTone) {
    SsUtKeyOnV(0x14, g_VabIds[0], (s16)baseTone, 0, 0x3C, 0, 0, 0);
}

void StopIndexedEffectVoice(void) {
    SsUtKeyOffV(0x14);
}

void SetIndexedEffectVoice(s32 index, s32 phase, s32 volume) {
    if (index >= -1) {
        if (index >= 3) {
            index = 2;
        }
    } else {
        index = -1;
    }

    if (volume >= 0) {
        if (volume >= 0x80) {
            volume = 0x7F;
        }
    } else {
        volume = 0;
    }

    g_IndexedEffectIndex = index;
    if (index >= 0) {
        g_IndexedEffectVolume = volume;
        g_IndexedEffectPitch = phase;
    }
}

void UpdateIndexedEffectVoice(void) {
    if (g_IndexedEffectIndexPrev < 0) {
        if (g_IndexedEffectIndex >= 0) {
            StartIndexedEffectVoice(g_IndexedEffects[g_IndexedEffectIndex].tone);
        }
    } else if (g_IndexedEffectIndex < 0) {
        StopIndexedEffectVoice();
    } else if (g_IndexedEffectIndex != g_IndexedEffectIndexPrev) {
        StartIndexedEffectVoice(g_IndexedEffects[g_IndexedEffectIndex].tone);
    }

    if (g_IndexedEffectIndex >= 0) {
        s32 tone = g_IndexedEffects[g_IndexedEffectIndex].tone;
        s32 note = g_IndexedEffectPitch >> 7;
        s32 fine = g_IndexedEffectPitch & 0x7F;
        s32 volume =
            g_IndexedEffectVolume * g_IndexedEffects[g_IndexedEffectIndex].volume / 128;

        SetScaledVoiceVolume(0x14, volume, volume);
        SsUtChangePitch(0x14, 0, (s16)tone, 0x3C, 0, (s16)note, fine);
    }

    g_IndexedEffectIndexPrev = g_IndexedEffectIndex;
}

void SetStereoSoundCue(s32 cue, s32 left, s32 right) {
    s32 i;
    s32 average;
    s32 matches;
    AudioRuntimeState *runtime = &g_AudioRuntimeState;

    if (cue >= 0) {
        if (cue > 3) {
            cue = 3;
        }
    } else {
        cue = 0;
    }
    if (left >= 0) {
        if (left > 0x7F) {
            left = 0x7F;
        }
    } else {
        left = 0;
    }
    if (right >= 0) {
        if (right > 0x7F) {
            right = 0x7F;
        }
    } else {
        right = 0;
    }

    if (left <= 0 && right <= 0) {
        matches = 0;
        if (g_MusicChannels[0].left.value >= 0 || g_MusicChannels[1].left.value >= 0) {
            if (cue == 0 || cue == 1) {
                if ((g_MusicChannels[0].left.value == g_SoundModes[0].slots[0].left &&
                     g_MusicChannels[1].left.value == g_SoundModes[0].slots[1].left) ||
                    (g_MusicChannels[0].left.value == g_SoundModes[1].slots[0].left &&
                     g_MusicChannels[1].left.value == g_SoundModes[1].slots[1].left)) {
                    matches = 1;
                }
            } else if ((g_MusicChannels[0].left.value == g_SoundModes[2].slots[0].left &&
                        g_MusicChannels[1].left.value == g_SoundModes[2].slots[1].left) ||
                       (g_MusicChannels[0].left.value == g_SoundModes[3].slots[0].left &&
                        g_MusicChannels[1].left.value == g_SoundModes[3].slots[1].left)) {
                matches = 1;
            }
            if (matches != 0) {
                for (i = 0; i < g_SoundModes[cue].count; i++) {
                    g_MusicChannels[i].left.value = -1;
                    g_MusicChannels[i].right.value = -1;
                    g_MusicChannels[i].mode = 1;
                    runtime->musicChannels[i].volRight.value = 0;
                    g_MusicChannels[i].volLeft.value = 0;
                }
            }
        }
    } else {
        if (g_MusicChannels[0].left.value == g_SoundModes[cue].slots[0].left &&
            g_MusicChannels[1].left.value == g_SoundModes[cue].slots[1].left) {
            g_MusicChannels[0].mode = 2;
        } else {
            g_MusicChannels[0].mode = 0;
        }

        for (i = 0; i < g_SoundModes[cue].count; i++) {
            if (i != 0) {
                g_MusicChannels[i].mode = g_MusicChannels[0].mode;
            }
            g_MusicChannels[i].left.value = (g_SoundModes + cue)->slots[i].left;
            g_MusicChannels[i].right.value = (g_SoundModes + cue)->slots[i].right;
            if (g_StereoOutput != 0) {
                g_MusicChannels[i].volLeft.value = left * g_SoundModes[cue].factor / 128;
                g_MusicChannels[i].volRight.value = right * g_SoundModes[cue].factor / 128;
            } else {
                average = (left + right) / 2;
                g_MusicChannels[i].volLeft.value = average * g_SoundModes[cue].factor / 128;
                g_MusicChannels[i].volRight.value = average * g_SoundModes[cue].factor / 128;
            }
        }
    }
}

void UpdateBasicEffectVoices(void) {
    s32 i;

    for (i = 0; i < 2; i++) {
        switch (g_MusicChannels[i].mode) {
        case 0:
            SsUtKeyOnV((s16)(i + 8), g_VabIds[0], g_MusicChannels[i].left.half[0],
                       g_MusicChannels[i].right.half[0], 0x3C, 0, 0, 0);
            SetScaledVoiceVolume(i + 8, g_MusicChannels[i].volLeft.value,
                                 g_MusicChannels[i].volRight.value);
            g_MusicChannels[i].mode = -1;
            break;
        case 2:
            SetScaledVoiceVolume(i + 8, g_MusicChannels[i].volLeft.value,
                                 g_MusicChannels[i].volRight.value);
            g_MusicChannels[i].mode = -1;
            break;
        case 1:
            SsUtKeyOffV((s16)(i + 8));
            g_MusicChannels[i].mode = -1;
            break;
        }
    }
}
