#include "common.h"
#include "psyq/cd.h"
#include "psyq/press_internal.h"

u_long StFreeRing(u_long *base) {
    long slot;
    long i;
    short nSectors;
    StStrHeader *frame;
    StStrHeader *sector;

    slot = (base - (u_long *)&g_StRingBase[g_StRingSize]) / 504;
    frame = &g_StRingBase[slot];
    nSectors = g_StRingBase[slot].nSectors;
    if ((short)frame->state != 4) {
        return 1;
    }

    for (i = 0; i < nSectors;) {
        sector = &g_StRingBase[i + slot];
        i++;
        *(short *)sector = 0;
    }

    g_StRingSlot = i + slot;
    return 0;
}

/* Returns a value the callers ignore; declaring it void changes codegen.
 * RAW() on the store replaces the barrier that used to hold it in place. */
s32 StClearRingRange(long first, u_long count) {
    u_long i;

    for (i = 0; i < count; i++) {
        RAW(((StRingClearRecord *)g_StRingBase)[i + first].value) = 0;
    }
}

long StGetNext(StRingEventRecord **addr, StRingEventRecord **header) {
    StRingEventRecord *entry = (StRingEventRecord *)&g_StRingBase[g_StRingSlot];

    if (entry->state == 1) {
        g_StRingSlot = 0;
        if (g_StEndFrame != 0) {
            entry->state = 0;
        }
        
        entry = (StRingEventRecord *)&g_StRingBase[g_StRingSlot];
    }
    if (entry->state == 2) {
        RAW(entry->state) = 4;
        *addr = (StRingEventRecord *)((u_long *)&g_StRingBase[g_StRingSize] + g_StRingSlot * 504);
        *header = entry;
        return 0;
    }
    return 1;
}

void StSetRingParams(long streamFlag, long startFrame, long endFrame) {
    g_StStreamFlag = streamFlag;
    g_StStartFrame = startFrame;
    g_StEndFrame = endFrame;
}
