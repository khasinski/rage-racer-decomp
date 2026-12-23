#include "common.h"
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

long SsUtGetProgAtr(long vab_id, long program, ProgAtr *out) {
    long chan = (short)vab_id;
    long index;
    long offset;

    if (g_SndVabStatus[chan] == 1) {
        index = (short)program;
        SpuVmVSetUp(chan, index);
        offset = index * 0x10;

        out->tones = *(u_char *)(offset + (long)g_SndCurrentProgTable);
        out->mvol = ((u_char *)g_SndCurrentProgTable)[offset + 1];
        out->prior = ((u_char *)g_SndCurrentProgTable)[offset + 2];
        out->mode = ((u_char *)g_SndCurrentProgTable)[offset + 3];
        out->mpan = ((u_char *)g_SndCurrentProgTable)[offset + 4];
        offset = (long)((u_char *)g_SndCurrentProgTable + offset);
        out->attr = *(u_short *)(offset + 6);
    } else {
        return -1;
    }

    return 0;
}

long SpuVmVSetUp(short vab_id, short program) {
    if ((u_short)vab_id >= 16 || g_SndVabStatus[vab_id] != 1 || program >= g_SndVabProgMax) {
        return -1;
    }
    g_SndCurrentVabId = vab_id;
    g_SndCurrentProg = program;
    g_SndCurrentVabHeader = g_SndVabHeader[vab_id];
    g_SndCurrentProgTable = g_SndVabProgTable[vab_id];
    g_SndCurrentToneTable = g_SndVabToneTable[vab_id];
    g_SndCurrentProgActual = g_SndCurrentProgTable[program].reserved1;
    return 0;
}

long SsUtGetVagAtr(long vab_id, long program, long tone, VagAtr *out) {
    long chan;
    long offset;

    chan = (short)vab_id;
    if (g_SndVabStatus[chan] == 1) {
        SpuVmVSetUp(chan, (short)program);

        offset = (long)(short)(tone + (g_SndCurrentProgActual << 4)) << 5;

        out->prior = *(u_char *)(offset + (long)g_SndCurrentToneTable);
        out->mode = ((u_char *)g_SndCurrentToneTable)[offset + 1];
        out->vol = ((u_char *)g_SndCurrentToneTable)[offset + 2];
        out->pan = ((u_char *)g_SndCurrentToneTable)[offset + 3];
        out->center = ((u_char *)g_SndCurrentToneTable)[offset + 4];
        out->shift = ((u_char *)g_SndCurrentToneTable)[offset + 5];
        out->max = ((u_char *)g_SndCurrentToneTable)[offset + 7];
        out->min = ((u_char *)g_SndCurrentToneTable)[offset + 6];
        out->vibW = ((u_char *)g_SndCurrentToneTable)[offset + 8];
        out->vibT = ((u_char *)g_SndCurrentToneTable)[offset + 9];
        out->porW = ((u_char *)g_SndCurrentToneTable)[offset + 10];
        out->porT = ((u_char *)g_SndCurrentToneTable)[offset + 11];
        out->pbmin = ((u_char *)g_SndCurrentToneTable)[offset + 12];
        out->pbmax = ((u_char *)g_SndCurrentToneTable)[offset + 13];

        offset = offset + (long)g_SndCurrentToneTable;
        out->adsr1 = *(u_short *)(offset + 0x10);
        out->adsr2 = *(u_short *)(offset + 0x12);
        out->prog = *(u_short *)(offset + 0x14);
        out->vag = *(u_short *)(offset + 0x16);

        return 0;
    } else {
        return -1;
    }
}
