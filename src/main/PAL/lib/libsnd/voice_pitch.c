#include <sys/types.h>

#include "common.h"
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

u_short SpuVmCalculateCurrentPitch(void) {
    short key;
    short octave;
    short semitone;
    u_short fine;
    u_short pitch;

    key = g_SndCurrentNote + 60 - g_SndCurrentToneCenter;
    octave = key / 12;
    semitone = key % 12;
    fine = g_SndCurrentToneShift / 8;
    if (fine >= 16) {
        fine = 15;
    }
    pitch = g_SndPitchTable[fine + semitone * 16];
    octave -= 5;
    if (octave > 0) {
        pitch <<= octave;
    } else if (octave < 0) {
        pitch >>= -octave;
    }
    return pitch;
}

u_short SpuVmCalculateTonePitch(u_short note, u_short tuning) {
    VagAtr *tone = &g_SndCurrentToneTable[g_SndCurrentTone + g_SndCurrentProgActual * 16];
    short key;
    short octave;
    short semitone;
    short fine;
    short carry;
    u_short pitch;

    fine = (tuning + tone->shift) / 8;
    carry = 0;
    if (fine >= 16) {
        carry = 1;
        fine -= 16;
    }
    key = note + 60 - tone->center + carry;
    octave = key / 12 - 5;
    semitone = key % 12;
    pitch = g_SndPitchTable[(semitone << 4) + fine];

    if (octave > 0) {
        pitch <<= octave;
    } else if (octave < 0) {
        pitch >>= -octave;
    }
    return pitch;
}
