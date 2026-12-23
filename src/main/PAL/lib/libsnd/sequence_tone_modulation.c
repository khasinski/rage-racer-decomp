#include "psyq/snd.h"

#include "psyq/snd_internal.h"

void func_8006F90C(seq, sep, value)
    short seq;
    short sep;
    u_char value;
{
    SeqStruct *state = &g_SndSeqTable[seq][sep];
    u_char channel = state->channel;
    ProgAtr progAtr;
    VagAtr vagAtr;
    long tone;

    SsUtGetProgAtr(state->vab_id, state->programs[channel], &progAtr);
    for (tone = 0; tone < progAtr.tones; tone++) {
        SsUtGetVagAtr(state->vab_id, state->programs[channel], (short)tone, &vagAtr);
        vagAtr.vibW = value;
        SsUtSetVagAtr(state->vab_id, state->programs[channel], (short)tone, &vagAtr);
    }
    state->delta_value = SsSeqReadDeltaTime(seq, sep);
}

void func_8006FA44(seq, sep, value)
    short seq;
    short sep;
    u_char value;
{
    SeqStruct *state = &g_SndSeqTable[seq][sep];
    u_char channel = state->channel;
    ProgAtr progAtr;
    VagAtr vagAtr;
    long tone;

    SsUtGetProgAtr(state->vab_id, state->programs[channel], &progAtr);
    for (tone = 0; tone < progAtr.tones; tone++) {
        SsUtGetVagAtr(state->vab_id, state->programs[channel], (short)tone, &vagAtr);
        vagAtr.porT = value;
        SsUtSetVagAtr(state->vab_id, state->programs[channel], (short)tone, &vagAtr);
    }
    state->delta_value = SsSeqReadDeltaTime(seq, sep);
}
