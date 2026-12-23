#include "psyq/snd.h"
#include "common.h"

#include "psyq/snd_internal.h"

void SsSeqSetPortamento(short seq, short sep, u_char value) {
    SeqStruct *state;
    u_char channel;
    ProgAtr progAtr;
    VagAtr vagAtr;
    long tone;

    state = &g_SndSeqTable[seq][sep];
    channel = state->channel;
    SsUtGetProgAtr(state->vab_id, state->programs[channel], &progAtr);
    for (tone = 0; tone < progAtr.tones; tone++) {
        SsUtGetVagAtr(state->vab_id, state->programs[channel], (short)tone, &vagAtr);
        if (value < 0x40) {
            vagAtr.mode = 2;
        } else if (value >= 0x40 && value < 0x80) {
            vagAtr.mode = 0;
        }
        SsUtSetVagAtr(state->vab_id, state->programs[channel], (short)tone, &vagAtr);
    }

    state->delta_value = SsSeqReadDeltaTime(seq, sep);
}

void SsSeqResetChannelNote(long seq, long sep) {
    SeqStruct *state = &g_SndSeqTable[(short)seq][(short)sep];

    SsUtReverbOff();
    SpuVmDamperOff();

    state->programs[state->channel] = state->channel;
    state->rpn_param = 0;
    state->play_mode = 0;
    state->vol[state->channel] = 0x7F;
    state->panpot[state->channel] = 0x40;
    state->delta_value = SsSeqReadDeltaTime((short)seq, (short)sep);
}

void SsSeqApplyControlChange(short seq, short sep, u_char value) {
    SeqStruct *state = &g_SndSeqTable[seq][sep];

    if (state->loop_marked == 1 && state->loop_count_set == 0) {
        state->loop_count = value;
        state->loop_count_set = 1;
    } else if (state->nrpn_msb != 0x1E && state->nrpn_msb != 0x14) {
        state->nrpn_lsb = value;
        state->nrpn_pending++;
    }
    if (state->nrpn_msb == 0x28 && g_SndMarkCallbacks[seq][sep] != 0) {
        g_SndMarkCallbacks[seq][sep](seq, sep, value);
    }
    state->delta_value = SsSeqReadDeltaTime(seq, sep);
}

void SsSeqSetChannelMode(short seq, short sep, u_char mode) {
    SeqStruct *state = &g_SndSeqTable[seq][sep];

    switch (mode) {
    case 0x14:
        state->nrpn_msb = mode;
        state->loop_marked = 1;
        state->delta_value = SsSeqReadDeltaTime(seq, sep);
        state->loop_pos = state->read_pos;
        break;

    case 0x1E:
        state->nrpn_msb = mode;
        if (state->loop_count == 0) {
            state->loop_count_set = 0;
            state->delta_value = SsSeqReadDeltaTime(seq, sep);
        } else if (state->loop_count < 0x7F) {
            state->loop_count--;
            state->delta_value = SsSeqReadDeltaTime(seq, sep);
            if (state->loop_count != 0) {
                state->read_pos = state->loop_pos;
            } else {
                state->loop_count_set = 0;
            }
        } else {
            SsSeqReadDeltaTime(seq, sep);
            state->delta_value = 0;
            state->read_pos = state->loop_pos;
        }
        break;

    default:
        state->nrpn_msb = mode;
        state->nrpn_pending++;
        state->delta_value = SsSeqReadDeltaTime(seq, sep);
        break;
    }
}

void SsSeqSetChannelParam13(long seq, long sep, u_char value) {
    SeqStruct *state = &g_SndSeqTable[(short)seq][(short)sep];

    state->rpn_param = value;
    state->rpn_pending++;
    state->delta_value = SsSeqReadDeltaTime((short)seq, (short)sep);
}

void SsSeqSetChannelParam14(long seq, long sep, u_char value) {
    SeqStruct *state = &g_SndSeqTable[(short)seq][(short)sep];

    state->play_mode = value;
    state->rpn_pending++;
    state->delta_value = SsSeqReadDeltaTime((short)seq, (short)sep);
}
