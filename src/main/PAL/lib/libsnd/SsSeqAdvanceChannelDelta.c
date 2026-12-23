#include "psyq/snd.h"

#include "psyq/snd_internal.h"

void SsSeqAdvanceChannelDelta(short seq, short sep) {
    SeqStruct *state = &g_SndSeqTable[seq][sep];
    long total;

    if (state->delta_value - state->tick_period > 0) {
        if (state->tick_countdown > 0) {
            state->tick_countdown--;
        } else if (state->tick_countdown == 0) {
            state->tick_countdown = state->tick_period;
            state->delta_value--;
        } else {
            state->delta_value -= state->tick_period;
        }
    } else if (state->delta_value <= state->tick_period) {
        total = state->delta_value;
        do {
            do {
                SsSeqDispatchMidiEvent(seq, sep);
            } while (state->delta_value == 0);
            total += state->delta_value;
        } while (total < state->tick_period);
        state->delta_value = total - state->tick_period;
    }
}
