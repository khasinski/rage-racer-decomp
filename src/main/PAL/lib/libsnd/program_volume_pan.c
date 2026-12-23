#include <sys/types.h>

#include "common.h"
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

long SsUtSetProgVol(short vab_id, short program, u_char volume) {
    if (SpuVmVSetUp(vab_id, program) == 0) {
        g_SndCurrentProgTable[program].mvol = volume;
        return g_SndCurrentProgTable[program].mvol;
    }
    return -1;
}

long SsUtGetProgVol(short vab_id, short program) {
    if (SpuVmVSetUp(vab_id, program) == 0) {
        return g_SndCurrentProgTable[program].mvol;
    }
    return -1;
}

long SsUtSetProgPan(short vab_id, short program, u_char pan) {
    if (SpuVmVSetUp(vab_id, program) == 0) {
        g_SndCurrentProgTable[program].mpan = pan;
        return g_SndCurrentProgTable[program].mpan;
    }
    return -1;
}

long SsUtGetProgPan(short vab_id, short program) {
    if (SpuVmVSetUp(vab_id, program) == 0) {
        return g_SndCurrentProgTable[program].mpan;
    }
    return -1;
}
