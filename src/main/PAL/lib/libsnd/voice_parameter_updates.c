#include <sys/types.h>

#include "common.h"
#include "game/audio.h"

#include "psyq/snd_internal.h"
/* One 16-byte block per voice, so voice n's left volume is
 * ((u_short *)g_SndVoiceRegs)[n * 8] and its right volume is ((u_short *)g_SndVoiceRegs)[n * 8 + 1]. */

long SsUtPitchBend(voice, vab_id, program, note, pbend)
    short voice;
    short vab_id;
    short program;
    short note;
    u_short pbend;
{
    SpuVmVSetUp(vab_id, program);
    g_SndCurrentSeqSep = 0x21;
    if ((short)SpuVmApplyPitchBendToVoice(voice, 0x21, vab_id, program, pbend) == 0) {
        return -1;
    }
    return 0;
}

long SsUtChangePitch(voice, vab_id, program, old_note, old_fine, new_note, new_fine)
    short voice;
    short vab_id;
    short program;
    short old_note;
    short old_fine;
    u_short new_note;
    u_short new_fine;
{
    if ((u_short)voice >= 24) {
        return -1;
    }
    if (g_SndVoiceState[voice].vab_id != vab_id) {
        return -1;
    }
    if (g_SndVoiceState[voice].program != program) {
        return -1;
    }
    if (g_SndVoiceState[voice].note != old_note) {
        return -1;
    }

    SpuVmVSetUp(vab_id, program);
    g_SndCurrentSeqSep = 0x21;
    g_SndCurrentVoice = voice;
    g_SndCurrentTone = g_SndVoiceState[voice].tone;
    ((u_short *)g_SndVoiceRegs)[voice * 8 + 2] = SpuVmCalculateTonePitch(new_note, new_fine);
    g_SndVoiceFlags[voice] |= 4;
    return 0;
}

long SsUtChangeADSR(voice, vab_id, program, tone, adsr1, adsr2)
    short voice;
    short vab_id;
    short program;
    short tone;
    u_short adsr1;
    u_short adsr2;
{
    if ((u_short)voice >= 24) {
        return -1;
    }
    if (g_SndVoiceState[voice].vab_id != vab_id) {
        return -1;
    }
    if (g_SndVoiceState[voice].program != program) {
        return -1;
    }
    if (g_SndVoiceState[voice].note != tone) {
        return -1;
    }
    ((u_short *)g_SndVoiceRegs)[voice * 8 + 4] = adsr1;
    ((u_short *)g_SndVoiceRegs)[voice * 8 + 5] = adsr2;
    g_SndVoiceFlags[voice] |= 0x30;
    return 0;
}

short SsUtGetDetVVol(short voice, short *left, short *right) {
    if (voice >= 0 && voice < 24) {
        *left = ((u_short *)g_SndSpuRegs)[voice * 8];
        *right = ((u_short *)g_SndSpuRegs)[voice * 8 + 1];
        return 0;
    }

    return -1;
}

short SsUtSetDetVVol(short voice, short left, short right) {
    if (voice >= 0 && voice < 24) {
        ((u_short *)g_SndVoiceRegs)[voice * 8 + 1] = right;
        ((u_short *)g_SndVoiceRegs)[voice * 8] = left;
        g_SndVoiceFlags[voice] |= 3;
        return 0;
    }
    return -1;
}

short SsUtGetVVol(short voice, short *volLeft, short *volRight) {
    short *ptr;
    short left;
    short right;

    if ((u_short)voice < 24U) {
        ptr = &((u_short *)g_SndSpuRegs)[voice * 8];
        left = ptr[0];
        right = ptr[1];
        *volLeft = left / 129;
        *volRight = right / 129;
        return 0;
    }

    return -1;
}

short SsUtSetVVol(short voice, short left, short right) {
    u_short scaledLeft;
    u_short scaledRight;

    if (voice >= 0 && voice < 24) {
        scaledLeft = left * 0x81;
        scaledRight = right * 0x81;
        ((u_short *)g_SndVoiceRegs)[voice * 8 + 1] = scaledRight;
        ((u_short *)g_SndVoiceRegs)[voice * 8] = scaledLeft;
        g_SndVoiceFlags[voice] |= 3;
        return 0;
    }
    return -1;
}

long SsUtAutoVol(long voice, long start_vol, long end_vol, long delta_time) {
    if ((u_short)voice < 0x18U) {
        SpuVmAutoVol((short)voice, (short)start_vol, (short)end_vol, (short)delta_time);
        return 0;
    }

    return -1;
}

long SsUtAutoPan(long voice, long start_pan, long end_pan, long delta_time) {
    if ((u_short)voice < 0x18U) {
        SpuVmAutoPan((short)voice, (short)start_pan, (short)end_pan, (short)delta_time);
        return 0;
    }

    return -1;
}
