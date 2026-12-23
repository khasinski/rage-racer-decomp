#include "common.h"
#include "game/audio.h"
#include "game/sound.h"
#include "psyq/snd.h"


s32 StartAudioSlotLoad(s32 slot, u8 *header, u8 *body, u16 *table) {
    s16 vabId;

    if (slot == 3) {
        return (s16)StartVabTransferWithTable(header, body, table);
    }
    if (slot == 1 || slot == 6) {
        return (s16)OpenVabSequenceSlot(slot, header, body, table);
    }

    g_AudioLoadSlot = slot;
    g_SoundScale.vabIds[slot] = SsVabOpenHeadSticky(header, -1, g_VabSpuAddress[slot]);
    vabId = g_SoundScale.vabIds[slot];
    if (vabId == -1) {
        printf(g_MsgVabOpenHeadError);
        BiosExit(1);
    }

    g_SoundScale.vabIds[slot] = SsVabTransBody(body, vabId);
    if (g_SoundScale.vabIds[slot] == -1) {
        printf(g_MsgVabTransBodyError);
        BiosExit(1);
    }

    g_VabTransferDone = SsVabTransCompleted(0);
    return g_VabTransferDone;
}

s32 PollAudioSlotLoad(void) {
    s32 *flags;
    s32 bit;

    g_VabTransferDone = SsVabTransCompleted(0);
    if (g_VabTransferDone != 0) {
        bit = 1 << g_AudioLoadSlot;
        flags = &g_AudioLoadedSlotMask;
        *flags |= (s16)bit;
        if (g_AudioLoadSlot == 0) {
            g_SoundCueBank = 1;
        } else if (g_AudioLoadSlot == 1) {
            g_SoundCueBank = 1;
        } else if (g_AudioLoadSlot == 2) {
            g_SoundCueBank = 2;
        } else if (g_AudioLoadSlot == 3) {
            g_SoundCueBank = 2;
        }
    }

    return (s16)g_VabTransferDone;
}

s32 CloseVabOnlyAudioSlot(s32 slot) {
    s32 bit = 1;
    s32 closed;

    bit <<= slot;
    if (!(g_AudioRuntimeState.loadedSlotMask & bit)) {
        closed = 0;
    } else {
        g_AudioRuntimeState.loadedSlotMask ^= bit;
        SsUtSetReverbDepth(0, 0);
        _SsVmInit(0);
        SsVabClose(g_AudioRuntimeState.soundScale.vabIds[slot]);
        closed = 1;
    }
    return closed;
}

s32 CloseLoadedAudioSlots(void) {
    SpuVmDamperStep();
    if (CloseAudioSlot(1) == 0) {
        return 0;
    }
    if (CloseVabOnlyAudioSlot(2) == 0) {
        return 0;
    }
    if (CloseVabOnlyAudioSlot(3) == 0) {
        return 0;
    }
}

s32 StartVabTransferWithTable(u8 *header, u8 *body, u16 *table) {
    g_AudioLoadSlot = 3;
    g_SoundScale.vabIds[3] = SsVabOpenHeadSticky(header, -1, g_VabSpuAddress[3]);
    if (g_SoundScale.vabIds[3] == -1) {
        printf(g_MsgVabOpenHeadError);
        BiosExit(1);
    }

    g_SoundScale.vabIds[3] = SsVabTransBody(body, g_SoundScale.vabIds[3]);
    if (g_SoundScale.vabIds[3] == -1) {
        printf(g_MsgVabTransBodyError);
        BiosExit(1);
    }

    if (table != 0) {
        LoadAudioParameterTable(table);
    }

    g_EngineSoundState.extraVabLoaded = 1;
    g_VabTransferDone = SsVabTransCompleted(0);
    return g_VabTransferDone;
}

s32 LoadExtraVabSlotWithTable(u8 *header, u8 *body, u16 *table) {
    g_SoundScale.vabIds[3] = SsVabOpenHeadSticky(header, -1, 0x6A000);
    if (g_SoundScale.vabIds[3] == -1) {
        printf(g_MsgVabOpenHeadError);
        BiosExit(1);
    }

    g_SoundScale.vabIds[3] = SsVabTransBody(body, g_SoundScale.vabIds[3]);
    if (g_SoundScale.vabIds[3] == -1) {
        printf(g_MsgVabTransBodyError);
        BiosExit(1);
    }

    SsVabTransCompleted(1);
    if (table != 0) {
        LoadAudioParameterTable(table);
    }

    g_EngineSoundState.extraVabLoaded = 1;
    g_AudioLoadedSlotMask |= 0x20;
    return 0;
}

void CloseExtraVabSlot(void) {
    s32 *loadedMask = &g_AudioLoadedSlotMask;
    s32 voice;

    if (*loadedMask & 0x20) {
        *loadedMask ^= 0x20;
        SsUtReverbOff();
        SsUtSetReverbDepth(0x28, 0x28);
        SsUtKeyOffV((s16)voice);
        SsVabClose(g_SoundScale.vabIds[5]);
    }
}

void ShutdownSoundSystem(void) {
    s32 *loadedMask = &g_AudioLoadedSlotMask;
    s32 i;

    if (*loadedMask != 0) {
        *loadedMask = 0;
        SsUtReverbOff();
        SsUtSetReverbType(0);
        SsUtSetReverbDepth(0, 0);
        for (i = 0; i < 24; i++) {
            SsUtKeyOffV((s16)i);
        }
        VSync(2);
        SsVabClose(g_SoundScale.vabIds[4]);
        SsVabClose(g_SoundScale.vabIds[5]);
        SsStopSoundTick();
        SsQuit();
    }
}
