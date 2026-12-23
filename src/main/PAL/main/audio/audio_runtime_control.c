#include "common.h"
#include "game/audio.h"
#include "game/audio_internal.h"
#include "game/render.h"
#include "game/car.h"
#include "game/menu.h"
#include "game/scratchpad.h"
#include "game/sound.h"
#include "game/state.h"
#include "game/work_buffer.h"
#include "psyq/gpu.h"
#include "psyq/snd.h"

void TickSequenceAudio(void) {
    if (g_SceneId == 0xC) {
        SpuVmDamperStep();
    } else {
        SsSeqCalledTbyT();
        if (g_SeqVolumeFadeStep != 0) {
            UpdateSequenceFadeOut();
        }
    }
}


s32 IsSpuTransferDone(void) {
    SpuTransferSampleBuffer *buffer = &g_ReplayFrameBuffer.spuTransfer;
    s32 half = SpuTransferStatus(buffer, 0);
    s32 left = buffer->channelA[half][0];
    s32 right = buffer->channelB[half][0];

    left = left < 0 ? -left : left;
    right = right < 0 ? -right : right;
    return (left << 16) | (s16)right;
}

/* Reads one tone out of the 6x2 g_SoundSlotTone grid, and writes it too when
 * `tone` is not negative. Returns what was there before. */
s32 SetSoundToneTableEntry(s32 slot, s32 vabSlot, s32 tone) {
    s32 old = g_SoundSlotTone[slot][vabSlot];

    if (tone >= 0) {
        g_SoundSlotTone[slot][vabSlot] = tone;
    }
    return old;
}

void LoadAudioParameterTable(u16 *table) {
    s32 i;
    s32 j;
    s32 k;
    s32 value;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 12; j++) {
            for (k = 0; k < 9; k++) {
                g_EngineSoundCurves[i][j].positions[k] = *table++;
                g_EngineSoundCurves[i][j].values[k] = *table++;
            }
        }
    }

    value = *table++;
    SetLoadedTableVolumeScale(value);

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 6; j++) {
            value = *table++;
            SetSoundToneTableEntry(j, i, value);
        }
    }

    g_EngineSoundState.maxRpm = *table;
    if (g_EngineSoundState.maxRpm < 1 || g_EngineSoundState.maxRpm >= 0x2800) {
        g_EngineSoundState.maxRpm = 0x2800;
    }
}

void SetReverbDepth(s32 left, s32 right) {
    if (left >= 0) {
        if (left >= 0x80) {
            left = 0x7F;
        }
    } else {
        left = 0;
    }

    if (right >= 0) {
        if (right >= 0x80) {
            right = 0x7F;
        }
    } else {
        right = 0;
    }

    g_ReverbDepthL = left;
    g_ReverbDepthR = right;
    SsUtSetReverbDepth((s16)left, (s16)right);
}

void SetReverbPreset(s32 type, s32 left, s32 right) {
    left = left < 0 ? 0 : left > 0x7F ? 0x7F : left;
    right = right < 0 ? 0 : right > 0x7F ? 0x7F : right;

    SsUtReverbOff();

    if (type > 0 && type < 10) {
        g_ReverbType = type;
        g_ReverbDepthL = left;
        g_ReverbDepthR = right;
        SsUtSetReverbType((s16)type);
        SsUtReverbOn();
        SetReverbDepth(left, right);
    } else {
        g_ReverbType = 0;
        g_ReverbDepthR = 0;
        g_ReverbDepthL = 0;
    }
}

void PlaySoundSlotVoice(s32 slot, s32 tone, s32 vabSlot) {
    s32 program = g_SoundSlotTone[slot][tone];

    SsUtKeyOnV((s16)(slot + 0xE), g_SoundScale.vabIds[(s16)vabSlot], program, 0, 0x3C, 0, 0, 0);
}
