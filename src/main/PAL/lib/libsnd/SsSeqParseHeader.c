#include "common.h"
#include <stdio.h>
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

long SsSeqParseHeader(short slot, long vabId, u_char *seqBytes) {
    SeqStruct *s = g_SndSeqTable[slot];

    long i;
    long hi;
    long lo;
    long b0;
    long b1;
    long b2;
    long usPerQuarter;
    long delta;

    s->vab_id = vabId;
    s->tempo_multiplier = 0;
    s->rpn_param = 0;
    s->play_mode = 0;
    s->rpn_pending = 0;
    s->nrpn_lsb = 0;
    s->nrpn_msb = 0;
    s->nrpn_pending = 0;
    s->channel = 0;
    s->base_delta_value = 0;
    s->elapsed_ticks = 0;
    s->base_tempo = 0;
    s->tick_period_initial = 0;
    s->plays_started = 0;
    s->playing = 0;
    s->delta_value = 0;
    s->loop_marked = 0;
    s->loop_count = 0;
    s->loop_count_set = 0;
    s->running_status = 0;
    s->padA8 = 0x7f;
    s->padAA = 0;
    for (i = 0; i < 16; i++) {
        s->programs[i] = i;
        s->panpot[i] = 0x40;
        s->vol[i] = 0x7f;
    }
    s->tick_countdown = 1;
    s->read_pos = seqBytes;

    if (seqBytes[0] == 'S' || seqBytes[0] == 'p') {
        s->read_pos = seqBytes + 8;
        if (seqBytes[7] != 1) {
            printf("This is not SEQ Data.\n");
            return -1;
        }
    } else {
        printf("This is an old SEQ Data Format.\n");
        return 0;
    }
    hi = *s->read_pos++;
    lo = *s->read_pos++;
    s->tempo_multiplier = lo | (hi << 8);

    b0 = *s->read_pos++;
    b1 = *s->read_pos++;
    b2 = *s->read_pos++;
    usPerQuarter = (b0 << 16) | (b1 << 8) | b2;
    s->base_tempo = usPerQuarter;
    if (usPerQuarter / 2 < 60000000 % usPerQuarter) {
        s->base_tempo = 60000000 / usPerQuarter + 1;
    } else {
        s->base_tempo = 60000000 / usPerQuarter;
    }

    s->tempo = s->base_tempo;
    s->read_pos += 2;
    delta = SsSeqReadDeltaTime(slot, 0);
    s->next_sep_pos = s->read_pos;
    s->base_delta_value = delta;
    s->delta_value = delta;
    s->loop_pos = s->read_pos;

    if ((u_long)(s->tempo_multiplier * s->base_tempo * 10) < (u_long)(g_SndTickResolution * 60)) {
        short q = (u_long)(g_SndTickResolution * 600) / (u_long)(s->tempo_multiplier * s->base_tempo);
        s->tick_countdown = q;
        s->tick_period = q;
    } else {
        s->tick_countdown = -1;
        s->tick_period = (u_long)(s->tempo_multiplier * s->base_tempo * 10) / (u_long)(g_SndTickResolution * 60);
        if ((u_long)(g_SndTickResolution * 30) <
            (u_long)(s->tempo_multiplier * s->base_tempo * 10) % (u_long)(g_SndTickResolution * 60)) {
            s->tick_period++;
        }
    }
    s->tick_period_initial = s->tick_period;
    return 0;
}
