#include "common.h"
#include "psyq/kernel.h"
#include "psyq/snd.h"

#include "psyq/snd_internal.h"

/*
 * The tick settings as one record; g_SndTickMode is its first member.
 * MATCHING: this function only matches with the settings in a struct, and
 * SsSetTickMode only with separate variables, so this file alone sees them
 * this way.
 */
typedef struct SndTickState {
    long mode;
    long noTick;
    Callback callback;
    Callback prevVSyncCallback;
    u_char usesVSync;
    u_char halfRate;
    u_char irq;
} SndTickState;

extern SndTickState g_SndTick __asm__("g_SndTickMode");

void SsStartSoundTick(long mode) {
    u_short rate;
    long counter;
    long i;

    for (i = 1000; --i >= 0;) {
    }

    counter = 0xF2000002;
    g_SndTick.usesVSync = 0;
    g_SndTick.irq = 6;
    g_SndTick.halfRate = 0;
    g_SndTick.prevVSyncCallback = 0;

    switch (g_SndTick.mode) {
    case 0:
        g_SndTick.irq = 0xFF;
        return;

    case 5:
        g_SndTick.irq = 0;
        if (mode == 0) {
            g_SndTick.usesVSync = 1;
        } else {
            counter = 0xF2000003;
            rate = 1;
        }
        break;

    case 3:
        rate = 0x89D0;
        break;

    case 2:
        rate = 0x44E8;
        break;

    default:
        if (g_SndTick.noTick != 0) {
            return;
        }
        if (g_SndTick.mode < 70) {
            rate = 0x204CC0 / g_SndTick.mode;
            g_SndTick.halfRate++;
        } else {
            rate = 0x409980 / g_SndTick.mode;
        }
        break;
    }

    if (g_SndTick.usesVSync != 0) {
        EnterCriticalSection();
        VSyncCallback(g_SndTick.callback);
    } else {
        EnterCriticalSection();
        ResetRCnt(counter);
        SetRCnt(counter, rate, 0x1000);
        if (g_SndTick.irq == 0) {
            g_SndTick.prevVSyncCallback = (Callback)KernelCallbackSlot2(0, 0);
            KernelCallbackSlot2(g_SndTick.irq, SsSoundTickCallback);
        } else if (g_SndTick.halfRate == 0) {
            KernelCallbackSlot2(g_SndTick.irq, g_SndTick.callback);
        } else {
            KernelCallbackSlot2(g_SndTick.irq, SsSoundTickVSyncCallback);
        }
    }
    ExitCriticalSection();
}
