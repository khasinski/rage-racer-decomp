#ifndef GAME_AUDIO_INTERNAL_H
#define GAME_AUDIO_INTERNAL_H

#include "common.h"
#include "game/sound.h"
#include "psyq/snd.h"

extern s32 g_BgmShuffleIndex;
extern u8 g_BgmShuffleOrder[];

/* Sets a hardware voice's volume, scaled by the effect volume setting and
 * clamped to the SPU's 0..0x80. */
static __inline__ void SetScaledVoiceVolume(s32 voice, s32 volumeLeft, s32 volumeRight) {
    s32 left;
    s32 right;

    left = volumeLeft * g_SoundScale.scale / 128;
    right = volumeRight * g_SoundScale.scale / 128;
    left = left < 0 ? 0 : left > 0x80 ? 0x80 : left;
    right = right < 0 ? 0 : right > 0x80 ? 0x80 : right;
    SsUtSetVVol(voice, left, right);
}

#endif
