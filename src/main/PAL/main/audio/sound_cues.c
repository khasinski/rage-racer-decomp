#include "common.h"
#include "game/audio.h"
#include "game/audio_internal.h"
#include "psyq/snd.h"
#include "game/sound.h"

void SetPitchedSoundCue(s32 bank, s32 pitch, s32 volume) {
    s32 i;
    s32 matches;

    if (bank >= 0) {
        if (bank > 2) {
            bank = 2;
        }
    } else {
        bank = 0;
    }
    if (volume >= 0) {
        if (volume > 0x7F) {
            volume = 0x7F;
        }
    } else {
        volume = 0;
    }

    switch (bank) {
    case 0:
        if (volume <= 0) {
            if (g_EffectVoices[0].note.value >= 0 || g_EffectVoices[1].note.value >= 0) {
                for (i = 0; i < g_EffectCueTable[0].voiceCount; i++) {
                    g_EffectVoices[i].state = 1;
                    g_EffectVoices[i].note.value = -1;
                    g_EffectVoices[i].tone = -1;
                    g_EffectVoices[i].pitch.value = 0x1E00;
                    g_EffectVoices[i].volume = 0;
                }
            }
        } else {
            if (g_EffectVoices[0].note.value == g_EffectCueTable[0].programs[0].note &&
                g_EffectVoices[1].note.value == g_EffectCueTable[0].programs[1].note) {
                g_EffectVoices[0].state = 2;
            } else {
                g_EffectVoices[0].state = 0;
            }
            for (i = 0; i < g_EffectCueTable[bank].voiceCount; i++) {
                if (i != 0) {
                    g_EffectVoices[i].state = g_EffectVoices[0].state;
                }
                g_EffectVoices[i].note.value = (g_EffectCueTable + bank)->programs[i].note;
                g_EffectVoices[i].tone = (g_EffectCueTable + bank)->programs[i].tone;
                g_EffectVoices[i].pitch.value = pitch;
                g_EffectVoices[i].volume = volume * g_EffectCueTable[bank].volumeScale / 128;
            }
        }
        break;

    case 1:
    case 2:
        if (volume <= 0) {
            matches = 0;
            if (g_EffectVoices[2].note.value >= 0 || g_EffectVoices[3].note.value >= 0) {
                if (bank == 1) {
                    if (g_EffectVoices[2].note.value == g_EffectCueTable[1].programs[0].note) {
                        matches = g_EffectVoices[3].note.value == g_EffectCueTable[1].programs[1].note;
                    }
                } else if (bank == 2) {
                    if (g_EffectVoices[2].note.value == g_EffectCueTable[2].programs[0].note &&
                        g_EffectVoices[3].note.value == g_EffectCueTable[2].programs[1].note) {
                        matches = 1;
                    }
                }
                if (matches != 0) {
                    for (i = 0; i < g_EffectCueTable[bank].voiceCount; i++) {
                        g_EffectVoices[i + 2].state = 1;
                        g_EffectVoices[i + 2].note.value = -1;
                        g_EffectVoices[i + 2].tone = -1;
                        g_EffectVoices[i + 2].pitch.value = 0x1E00;
                        g_EffectVoices[i + 2].volume = 0;
                    }
                }
            }
        } else {
            if (g_EffectVoices[2].note.value == g_EffectCueTable[bank].programs[0].note &&
                g_EffectVoices[3].note.value == g_EffectCueTable[bank].programs[1].note) {
                g_EffectVoices[2].state = 2;
            } else {
                g_EffectVoices[2].state = 0;
            }
            for (i = 0; i < g_EffectCueTable[bank].voiceCount; i++) {
                if (i != 0) {
                    g_EffectVoices[i + 2].state = g_EffectVoices[2].state;
                }
                g_EffectVoices[i + 2].note.value = (g_EffectCueTable + bank)->programs[i].note;
                g_EffectVoices[i + 2].tone = (g_EffectCueTable + bank)->programs[i].tone;
                g_EffectVoices[i + 2].pitch.value = pitch;
                g_EffectVoices[i + 2].volume = volume * g_EffectCueTable[bank].volumeScale / 128;
            }
        }
        break;
    }
}

void UpdateEffectVoiceStates(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (g_EffectVoices[i].state) {
        case 0:
            SsUtKeyOnV((s16)(i + 10), g_VabIds[0], g_EffectVoices[i].note.half.value,
                       g_EffectVoices[i].tone, 0x3C, 0, 0, 0);
            SetScaledVoiceVolume(i + 10, g_EffectVoices[i].volume, g_EffectVoices[i].volume);
            SsUtChangePitch((s16)(i + 10), 0, g_EffectVoices[i].note.half.value, 0x3C, 0,
                            (s16)(g_EffectVoices[i].pitch.value >> 7),
                            g_EffectVoices[i].pitch.half.fraction & 0x7F);
            g_EffectVoices[i].state = -1;
            break;
        case 2:
            SetScaledVoiceVolume(i + 10, g_EffectVoices[i].volume, g_EffectVoices[i].volume);
            SsUtChangePitch((s16)(i + 10), 0, g_EffectVoices[i].note.half.value, 0x3C, 0,
                            (s16)(g_EffectVoices[i].pitch.value >> 7),
                            g_EffectVoices[i].pitch.half.fraction & 0x7F);
            g_EffectVoices[i].state = -1;
            break;
        case 1:
            SsUtKeyOffV((s16)(i + 10));
            g_EffectVoices[i].state = -1;
            break;
        }
    }
}

/* `note` is what every caller passes as the MIDI note, always 0x3C. */
s32 StartSoundCueVoice(s32 cue, s32 note, s32 volL, s32 volR) {
    const s32 *voiceBits = g_SpecialVoiceBits;
    s32 busy[6];
    s32 vab;
    s32 program;
    s32 toneA;
    s32 toneB;
    s32 volume;
    s32 result;
    s32 i;

    toneA = 0;
    toneB = 1;
    if (g_SoundCueBank == 1) {
        toneB = g_SoundCueParams[cue].toneB;
        vab = g_SoundCueParams[cue].vab;
        program = g_SoundCueParams[cue].program;
        toneA = g_SoundCueParams[cue].toneA;
        volume = g_SoundCueParams[cue].volume;
    } else if (g_SoundCueBank == 2) {
        toneB = g_SoundCueParams2[cue].toneB;
        vab = g_SoundCueParams2[cue].vab;
        program = g_SoundCueParams2[cue].program;
        toneA = g_SoundCueParams2[cue].toneA;
        volume = g_SoundCueParams2[cue].volume;
    } else {
        vab = 0;
        program = cue;
        volume = 0x80;
    }

    volL = volL * volume / 128 * g_SoundScale.scale / 128;
    volR = volR * volume / 128 * g_SoundScale.scale / 128;

    if (g_SoundCueBank == 1) {
        for (i = 0; i < 6; i++) {
            busy[i] = SpuGetKeyStatus(voiceBits[i]);
        }
        for (i = 0; i < 6; i++) {
            if (busy[i] == 0) {
                result = (s16)SsUtKeyOnV((s16)(i + 0x12), g_SoundScale.vabIds[vab],
                                         (s16)program, (s16)toneA, 0x3C, 0,
                                         (s16)volL, (s16)volR);
                g_SpecialCueVoices.first = result;
                busy[i] = 1;
                break;
            }
        }
        for (i = 0; i < 6; i++) {
            if (busy[i] == 0) {
                result = (s16)SsUtKeyOnV((s16)(i + 0x12), g_SoundScale.vabIds[vab],
                                         (s16)program, (s16)toneB, 0x3C, 0,
                                         (s16)volL, (s16)volR);
                g_SpecialCueVoices.second = result;
                busy[i] = 1;
                break;
            }
        }
    } else {
        result = (s16)SsUtKeyOn(g_SoundScale.vabIds[vab], program, toneA, 0x3C, 0,
                                volL, volR);
        g_SpecialCueVoices.first = result;
        result = (s16)SsUtKeyOn(g_SoundScale.vabIds[vab], program, toneB, 0x3C, 0,
                                volL, volR);
        g_SpecialCueVoices.second = result;
    }

    if (result < 0) {
        printf(g_MsgTooManyVoices);
        return -1;
    }
    return result;
}

s32 StartSingleSpecialCue(s32 cue, s32 volume) {
    s32 *voiceA = &g_SpecialCueVoiceA;
    s32 result = -1;

    g_SpecialCueVoiceB = -1;
    *voiceA = -1;
    if (g_ActiveSpecialCue != cue) {
        s32 vab = g_SoundCueParams[cue].vab;
        s32 program = g_SoundCueParams[cue].program;
        s32 tone = g_SoundCueParams[cue].toneA;

        volume = volume * g_SoundCueParams[cue].volume / 128 * g_SoundScale.scale / 128;
        result = (s16)SsUtKeyOnV(0x13, g_SoundScale.vabIds[vab], (s16)program, (s16)tone,
                                 0x3C, 0, (s16)volume, (s16)volume);
        *voiceA = result;
    }

    g_ActiveSpecialCue = cue;
    return result;
}

s32 StartSpecialCueVoice(s32 cue, s32 volumeLeft, s32 volumeRight) {
    s32 volume = g_SoundCueParams2[cue].volume;
    s32 vab = g_SoundCueParams2[cue].vab;
    s32 program = g_SoundCueParams2[cue].program;
    s32 tone = g_SoundCueParams2[cue].toneA;
    s32 result;

    volumeLeft = volume * volumeLeft / 128 * g_SoundScale.scale / 128;
    volumeRight = volume * volumeRight / 128 * g_SoundScale.scale / 128;

    /* Cues 0x3D and 0x2B may cut off the one that is still playing. */
    if (SpuGetKeyStatus(g_SpecialVoiceBits4) == 0 || cue == 0x3D || cue == 0x2B) {
        result = (s16)SsUtKeyOnV(0x16, g_VabIds[vab], (s16)program, (s16)tone,
                                 0x3C, 0, (s16)volumeLeft, (s16)volumeRight);
        g_SpecialCueVoices.first = result;
        result = (s16)SsUtKeyOnV(0x17, g_VabIds[vab], (s16)program, (s16)(tone + 1),
                                 0x3C, 0, (s16)volumeLeft, (s16)volumeRight);
        g_SpecialCueVoices.second = result;
    }

    return result;
}

void PlaySoundCue(s32 cue) {
    u32 specialCueRange;

    if (g_SoundCueBank == 1) {
        if (cue >= 0) {
            if (cue >= 0x1E) {
                cue = 0x1D;
            }
        } else {
            cue = 0;
        }

        specialCueRange = cue - 0xF;
        if (specialCueRange < 3U) {
            if (cue != g_LastSpecialCueRequest) {
                g_LastSpecialCueRequest = cue;
                StartSingleSpecialCue(cue, 0x80);
            }
            return;
        }
        StartSoundCueVoice(cue, 0x3C, 0x80, 0x80);
        return;
    }

    if (g_SoundCueBank == 2) {
        if (cue >= 0) {
            if (cue >= 0x46) {
                cue = 0x45;
            }
        } else {
            cue = 0;
        }

        specialCueRange = cue - 0xF;
        if (specialCueRange < 3U) {
            if (cue != g_LastSpecialCueRequest) {
                g_LastSpecialCueRequest = cue;
                StartSingleSpecialCue(cue, 0x80);
            }
            return;
        }
        if (cue < 0x19) {
            StartSoundCueVoice(cue, 0x3C, 0x80, 0x80);
            return;
        }
        StartSpecialCueVoice(cue, 0x80, 0x80);
    }
}

/* Sets one engine-sound slot: scales `volume` by the global effect scale,
 * pushes it to the slot's voice, then re-pitches that voice to the tone at
 * g_SoundSlotTone[slot][toneIndex]. */
void SetSoundSlotTone(s32 slot, s32 bend, s32 volume, s32 toneIndex, u16 vabSlot) {
    SetScaledVoiceVolume(slot + 0xE, volume, volume);
    SsUtPitchBend((s16)(slot + 0xE), g_SoundScale.vabIds[(s16)vabSlot],
                  g_SoundSlotTone[slot][toneIndex], 0x3C, (s16)bend);
}
