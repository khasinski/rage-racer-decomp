#include <sys/types.h>

#include "common.h"
#include "psyq/snd_types.h"
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

/* Starts a linear volume ramp on one voice, `duration` ticks long. */
void SpuVmAutoVol(voice, start, target, duration)
    short voice;
    short start;
    short target;
    short duration;
{
    short step;

    if (start == target) {
        return;
    }
    g_SndVoiceState[voice].auto_volume = 1;
    g_SndVoiceState[voice].start_volume = start;
    g_SndVoiceState[voice].end_volume = target;
    if ((start - target >= 0 ? start - target : target - start) < duration) {
        step = duration / (start - target);
        g_SndVoiceState[voice].volume_step = 1;
        g_SndVoiceState[voice].volume_counter = step;
        g_SndVoiceState[voice].volume_counter_reload = step;
    } else {
        step = (start - target) / duration;
        g_SndVoiceState[voice].volume_counter = 0;
        g_SndVoiceState[voice].volume_step = step;
    }
}


void SpuVmAutoVolTick(short voice) {
    short currentVolume;
    u_long leftVolumeTemp;
    u_long rightVolumeTemp;
    u_short leftVolume;
    u_short rightVolume;
    short registerOffset;
    long scaledMasterVolume;

    registerOffset = voice * 8;
    if (g_SndVoiceState[voice].volume_counter != 0) {
        if (g_SndVoiceState[voice].volume_counter_reload-- > 0) {
            return;
        }
        g_SndVoiceState[voice].volume_counter_reload =
            g_SndVoiceState[voice].volume_counter;
    }

    g_SndVoiceState[voice].start_volume += g_SndVoiceState[voice].volume_step;
    if (g_SndVoiceState[voice].volume_step > 0) {
        if (g_SndVoiceState[voice].start_volume >=
            g_SndVoiceState[voice].end_volume) {
            g_SndVoiceState[voice].start_volume =
                g_SndVoiceState[voice].end_volume;
            g_SndVoiceState[voice].auto_volume = 0;
        }
    } else if (g_SndVoiceState[voice].volume_step < 0) {
        if (g_SndVoiceState[voice].start_volume <=
            g_SndVoiceState[voice].end_volume) {
            g_SndVoiceState[voice].start_volume =
                g_SndVoiceState[voice].end_volume;
            g_SndVoiceState[voice].auto_volume = 0;
        }
    }

    currentVolume = g_SndVoiceState[voice].start_volume;
    g_SndCurrentAttr.volume = currentVolume;
    scaledMasterVolume = g_SndCurrentVabHeader->mvol * 0x3FFF;

    leftVolumeTemp =
        ((currentVolume * scaledMasterVolume) / 0x7F) / 0x7F;
    rightVolumeTemp =
        ((currentVolume * scaledMasterVolume) / 0x7F) / 0x7F;

    leftVolumeTemp =
        ((leftVolumeTemp * g_SndCurrentAttr.master_volume *
          g_SndCurrentAttr.tone_volume) /
         0x7F) /
        0x7F;
    rightVolumeTemp =
        ((rightVolumeTemp * g_SndCurrentAttr.master_volume *
          g_SndCurrentAttr.tone_volume) /
         0x7F) /
        0x7F;

    if (g_SndCurrentAttr.tone_pan < 0x40) {
        leftVolume = leftVolumeTemp;
        rightVolume =
            (rightVolumeTemp * g_SndCurrentAttr.tone_pan) / 0x40;
    } else {
        leftVolume =
            (leftVolumeTemp * (0x7F - g_SndCurrentAttr.tone_pan)) / 0x40;
        rightVolume = rightVolumeTemp;
    }

    if (g_SndCurrentAttr.master_pan < 0x40) {
        rightVolume = (rightVolume * g_SndCurrentAttr.master_pan) / 0x40;
    } else {
        leftVolume =
            (leftVolume * (0x7F - g_SndCurrentAttr.master_pan)) / 0x40;
    }

    if (g_SndCurrentAttr.pan < 0x40) {
        rightVolume = (rightVolume * g_SndCurrentAttr.pan) / 0x40;
    } else {
        leftVolume = (leftVolume * (0x7F - g_SndCurrentAttr.pan)) / 0x40;
    }

    if (g_SndMonoMode == 1) {
        if (rightVolume > leftVolume) {
            leftVolume = rightVolume;
        } else {
            rightVolume = leftVolume;
        }
    }

    ((u_short *)g_SndVoiceRegs)[registerOffset] = leftVolume;
    ((u_short *)g_SndVoiceRegs)[registerOffset + 1] = rightVolume;
    g_SndVoiceFlags[voice] |= 3;
}

/* The same for the pan position. */
void SpuVmAutoPan(voice, start, target, duration)
    short voice;
    short start;
    short target;
    short duration;
{
    short step;

    if (start == target) {
        return;
    }
    g_SndVoiceState[voice].auto_pan = 1;
    g_SndVoiceState[voice].start_pan = start;
    g_SndVoiceState[voice].end_pan = target;
    if ((start - target >= 0 ? start - target : target - start) < duration) {
        step = duration / (start - target);
        g_SndVoiceState[voice].pan_step = 1;
        g_SndVoiceState[voice].pan_counter = step;
        g_SndVoiceState[voice].pan_counter_reload = step;
    } else {
        step = (start - target) / duration;
        g_SndVoiceState[voice].pan_counter = 0;
        g_SndVoiceState[voice].pan_step = step;
    }
}


void SpuVmAutoPanTick(long voiceArg) {
    short voice;
    u_char currentPan;
    u_char pan;
    u_long leftVolumeTemp;
    u_long rightVolumeTemp;
    u_short leftVolume;
    u_short rightVolume;
    short registerOffset;
    long scaledMasterVolume;

    asm(".globl func_80075420\nfunc_80075420 = SpuVmAutoPanTick + 0x54");
    voice = voiceArg;
    registerOffset = voice * 8;
    if (g_SndVoiceState[voice].pan_counter != 0) {
        if (g_SndVoiceState[voice].pan_counter_reload-- > 0) {
            return;
        }
        g_SndVoiceState[voice].pan_counter_reload =
            g_SndVoiceState[voice].pan_counter;
    }

    g_SndVoiceState[voice].start_pan += g_SndVoiceState[voice].pan_step;
    if (g_SndVoiceState[voice].pan_step > 0) {
        if (g_SndVoiceState[voice].start_pan >=
            g_SndVoiceState[voice].end_pan) {
            g_SndVoiceState[voice].start_pan =
                g_SndVoiceState[voice].end_pan;
            g_SndVoiceState[voice].auto_pan = 0;
        }
    } else if (g_SndVoiceState[voice].pan_step < 0) {
        if (g_SndVoiceState[voice].start_pan <=
            g_SndVoiceState[voice].end_pan) {
            g_SndVoiceState[voice].start_pan =
                g_SndVoiceState[voice].end_pan;
            g_SndVoiceState[voice].auto_pan = 0;
        }
    }

    currentPan = g_SndVoiceState[voice].start_pan;
    g_SndCurrentAttr.pan = currentPan;
    scaledMasterVolume = g_SndCurrentVabHeader->mvol * 0x3FFF;

    leftVolumeTemp =
        ((g_SndCurrentAttr.volume * scaledMasterVolume) / 0x7F) / 0x7F;
    rightVolumeTemp =
        ((g_SndCurrentAttr.volume * scaledMasterVolume) / 0x7F) / 0x7F;

    leftVolumeTemp =
        ((leftVolumeTemp * g_SndCurrentAttr.master_volume *
          g_SndCurrentAttr.tone_volume) /
         0x7F) /
        0x7F;
    rightVolumeTemp =
        ((rightVolumeTemp * g_SndCurrentAttr.master_volume *
          g_SndCurrentAttr.tone_volume) /
         0x7F) /
        0x7F;

    pan = g_SndCurrentAttr.tone_pan;
    if (pan < 0x40) {
        leftVolume = leftVolumeTemp;
        rightVolume =
            (rightVolumeTemp * pan) / 0x40;
    } else {
        leftVolume =
            (leftVolumeTemp * (0x7F - pan)) / 0x40;
        rightVolume = rightVolumeTemp;
    }

    pan = g_SndCurrentAttr.master_pan;
    if (pan < 0x40) {
        rightVolume = (rightVolume * pan) / 0x40;
    } else {
        leftVolume =
            (leftVolume * (0x7F - pan)) / 0x40;
    }

    pan = currentPan;
    if (pan < 0x40) {
        rightVolume = (rightVolume * pan) / 0x40;
    } else {
        leftVolume = (leftVolume * (0x7F - pan)) / 0x40;
    }

    if (g_SndMonoMode == 1) {
        if (rightVolume > leftVolume) {
            leftVolume = rightVolume;
        } else {
            rightVolume = leftVolume;
        }
    }

    ((u_short *)g_SndVoiceRegs)[registerOffset] = leftVolume;
    ((u_short *)g_SndVoiceRegs)[registerOffset + 1] = rightVolume;
    g_SndVoiceFlags[voice] |= 3;
}
