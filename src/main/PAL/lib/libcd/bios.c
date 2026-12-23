#include <sys/types.h>
#include <stdio.h>

#include "common.h"
#include "psyq/cd.h"
#include "psyq/kernel.h"
#include "psyq/cd_internal.h"

/*
 * libcd's CD-ROM driver, bios.c: the $Id$ string the original left in
 * g_CdDebugInfo names the file and its revision (1.77, 1996/05/13).
 */

CdCallback g_CdSyncCallback = 0;
CdCallback g_CdReadyCallback = 0;
long g_CdUnusedWord = 0;
long g_CdDebugLevel = 0;
long g_CdStatus = 0;
long g_CdError = 0;
u_long g_CdShellOpenCount = 0;

CdlLOC g_CdLastPos = { 2, 0, 0, 0 };
u_char g_CdModeByte = 0;
u_char g_CdLastCommand = 0;

char *g_CdCommandNames[] = {
    "CdlSync",
    "CdlNop",
    "CdlSetloc",
    "CdlPlay",
    "CdlForward",
    "CdlBackword",
    "CdlReadN",
    "CdlStandby",
    "CdlStop",
    "CdlPause",
    "CdlReset",
    "CdlMute",
    "CdlDemute",
    "CdlSetfilter",
    "CdlSetmode",
    "?",
    "CdlGetlocL",
    "CdlGetlocP",
    "?",
    "CdlGetTN",
    "CdlGetTD",
    "CdlSeekL",
    "CdlSeekP",
    "?",
    "?",
    "?",
    "?",
    "CdlReadS",
    "?",
    "?",
    "?",
    "?",
};

char *g_CdIntrNames[] = { "NoIntr", "DataReady", "Complete", "Acknowledge", "DataEnd", "DiskError", "?", "?" };

/* Per-command properties, indexed by one of the constants below and the command. */
enum {
    CD_COMMAND_HAS_COMPLETE,
    CD_COMMAND_CLEARS_READY,
    CD_COMMAND_ACK_HAS_STATUS,
    CD_COMMAND_PARAM_COUNT,
};

long g_CdCommandTable[4][32] = {
    {
        0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0,
    },
    {
        0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0,
    },
    {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    },
    {
        0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0,
        0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};

static __inline__ void CopyResult(u_char *dst, u_char *src) {
    long n;

    if (dst != 0) {
        for (n = 7; n != -1; n--) {
            *dst++ = *src++;
        }
    }
}

static __inline__ void SetAlarm(char *name) {
    g_CdTimeoutDeadline = VSync(-1) + 0x3C0;
    g_CdTimeoutCounter = 0;
    g_CdTimeoutName = name;
}

/* Nonzero once the command named by SetAlarm has taken too long. */
static __inline__ long GetAlarm(void) {
    if (g_CdTimeoutDeadline < VSync(-1) || g_CdTimeoutCounter++ > 0x3C0000) {
        puts("CD timeout: ");
        printf("%s:(%s) Sync=%s, Ready=%s\n", ((CdAlarm *)&g_CdTimeoutDeadline)->name, g_CdCommandNames[g_CdLastCommand],
               g_CdIntrNames[g_CdSyncStatus.sync], g_CdIntrNames[g_CdSyncStatus.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

/*
 * Reads the response FIFO of one interrupt and decodes it into g_CdSyncStatus
 * and the result buffers. Returns which callbacks are due: bit 2 for the ready
 * one, bit 1 for the sync one. Sony's name for it is not known.
 */
long CdReadInterruptStatus(void) {
    volatile u_char intr;
    volatile u_char buf[8];
    long i;
    long j;
    long error;

    *g_CdReg0 = 1;
    intr = *g_CdReg3 % 8;
    if (intr == 0) {
        return 0;
    }
    error = 0;
    while (intr != *g_CdReg3 % 8) {
        intr = *g_CdReg3 % 8;
    }

    for (i = 0; i < 8; i++) {
        if (!(*g_CdReg0 & 0x20)) {
            break;
        }
        buf[i] = *g_CdReg1;
    }
    for (j = i; j < 8; j++) {
        buf[j] = 0;
    }

    *g_CdReg0 = 1;
    *g_CdReg3 = 7;
    *g_CdReg2 = 7;

    if (!(intr == 3 && g_CdCommandTable[CD_COMMAND_ACK_HAS_STATUS][g_CdLastCommand] == 0)) {
        if (!(g_CdStatus & 0x10) && (buf[0] & 0x10)) {
            g_CdShellOpenCount++;
        }
        g_CdStatus = buf[0];
        g_CdError = buf[1];
        error = g_CdStatus & 0x1D;
    }

    if (intr == 5) {
        puts("DiskError: ");
        if (g_CdDebugLevel > 0) {
            printf("com=%s,code=(%02x:%02x)\n", g_CdCommandNames[g_CdLastCommand], g_CdStatus, g_CdError);
        }
    }

    switch (intr) {
    case 3:
        if (error) {
            g_CdSyncStatus.sync = 5;
            CopyResult(g_CdSyncResult, (u_char *)buf);
            return 2;
        }
        if (g_CdCommandTable[CD_COMMAND_HAS_COMPLETE][g_CdLastCommand] != 0) {
            g_CdSyncStatus.sync = 3;
            CopyResult(g_CdSyncResult, (u_char *)buf);
            return 1;
        }
        g_CdSyncStatus.sync = 2;
        CopyResult(g_CdSyncResult, (u_char *)buf);
        return 2;
    case 2:
        g_CdSyncStatus.sync = error ? 5 : 2;
        CopyResult(g_CdSyncResult, (u_char *)buf);
        return 2;
    case 1:
        if (error && i == 1) {
            error = 0;
        }
        g_CdSyncStatus.ready = error ? 5 : 1;
        CopyResult(g_CdReadyResult, (u_char *)buf);
        *g_CdReg0 = 0;
        *g_CdReg3 = 0;
        return 4;
    case 4:
        g_CdSyncStatus.ready = g_CdSyncStatus.command = 4;
        CopyResult(g_CdDataEndResult, (u_char *)buf);
        CopyResult(g_CdReadyResult, (u_char *)buf);
        return 4;
    case 5:
        g_CdSyncStatus.sync = g_CdSyncStatus.ready = 5;
        CopyResult(g_CdSyncResult, (u_char *)buf);
        CopyResult(g_CdReadyResult, (u_char *)buf);
        return 6;
    default:
        puts("CDROM: unknown intr");
        printf("(%d)\n", intr);
        break;
    }
    return 0;
}

static __inline__ void PollInterrupts(void) {
    u_char index;
    long interrupt;

    index = *g_CdReg0 % 4;
    while ((interrupt = CdReadInterruptStatus()) != 0) {
        if ((interrupt & 4) != 0 && g_CdReadyCallback != 0) {
            g_CdReadyCallback(g_CdSyncStatus.ready, g_CdReadyResult);
        }
        if ((interrupt & 2) != 0 && g_CdSyncCallback != 0) {
            g_CdSyncCallback(g_CdSyncStatus.sync, g_CdSyncResult);
        }
    }
    *g_CdReg0 = index;
}

long CD_sync(long mode, u_char *result) {
    long status;

    SetAlarm("CD_sync");
    for (;;) {
        if (GetAlarm() != 0) {
            return -1;
        }
        if (GetKernelStatus()) {
            PollInterrupts();
        }

        status = g_CdSyncStatus.sync;
        if (status == 2 || status == 5) {
            g_CdSyncStatus.sync = 2;
            CopyResult(result, g_CdSyncResult);
            return status;
        }
        if (mode != 0) {
            return 0;
        }
    }
}

long CD_ready(long mode, u_char *result) {
    long status;

    SetAlarm("CD_ready");
    for (;;) {
        if (GetAlarm() != 0) {
            return -1;
        }
        if (GetKernelStatus()) {
            PollInterrupts();
        }

        status = g_CdSyncStatus.command;
        if (status != 0) {
            g_CdSyncStatus.command = 0;
            CopyResult(result, g_CdDataEndResult);
            return status;
        }
        status = g_CdSyncStatus.ready;
        if (status != 0) {
            g_CdSyncStatus.ready = 0;
            CopyResult(result, g_CdReadyResult);
            return status;
        }
        if (mode != 0) {
            return 0;
        }
    }
}

long CD_cw(u_char command, u_char *params, u_char *result, long async) {
    long i;

    if (g_CdDebugLevel >= 2) {
        printf("%s...\n", g_CdCommandNames[command]);
    }
    if (g_CdCommandTable[CD_COMMAND_PARAM_COUNT][command] != 0 && params == 0) {
        if (g_CdDebugLevel > 0) {
            printf("%s: no param\n", g_CdCommandNames[command]);
        }
        return -2;
    }

    CD_sync(0, 0);

    if (command == 2) {
        for (i = 0; i < 4; i++) {
            ((u_char *)&g_CdLastPos)[i] = params[i];
        }
    }

    g_CdSyncStatus.sync = 0;
    if (g_CdCommandTable[CD_COMMAND_CLEARS_READY][command] != 0) {
        g_CdSyncStatus.ready = 0;
    }
    *g_CdReg0 = 0;
    for (i = 0; i < g_CdCommandTable[CD_COMMAND_PARAM_COUNT][command]; i++) {
        *g_CdReg2 = params[i];
    }
    g_CdLastCommand = command;
    *g_CdReg1 = command;
    if (async != 0) {
        return 0;
    }

    SetAlarm("CD_cw");
    while (g_CdSyncStatus.sync == 0) {
        if (GetAlarm() != 0) {
            return -1;
        }
        if (GetKernelStatus()) {
            PollInterrupts();
        }
    }

    if (g_CdSyncStatus.sync == 2 && command == 0xE) {
        g_CdModeByte = *params;
    }
    CopyResult(result, g_CdSyncResult);
    return -(g_CdSyncStatus.sync == 5);
}

volatile u_char *g_CdReg0 = (volatile u_char *)0x1F801800;
volatile u_char *g_CdReg1 = (volatile u_char *)0x1F801801;
volatile u_char *g_CdReg2 = (volatile u_char *)0x1F801802;
volatile u_char *g_CdReg3 = (volatile u_char *)0x1F801803;
volatile u_long *g_ComDelayReg = (volatile u_long *)0x1F801020;
CdRegisterMap *g_CdSpuRegs = (CdRegisterMap *)0x1F801C00;

volatile CdIntr g_CdSyncStatus = { 0, 0, 0 };

void *g_CdDebugInfo[] = {
    &g_CdSyncStatus,
    g_CdSyncResult,
    &g_CdLastCommand,
    &g_CdStatus,
    &g_CdLastPos,
    "$Id: bios.c,v 1.77 1996/05/13 06:58:16 suzu Exp $",
};
volatile u_long *g_CdromDelayReg = (volatile u_long *)0x1F801018;
volatile u_long *g_CdDpcr = (volatile u_long *)0x1F8010F0;
volatile u_long *g_CdDmaMadr = (volatile u_long *)0x1F8010B0;
volatile u_long *g_CdDmaBcr = (volatile u_long *)0x1F8010B4;
volatile u_long *g_CdDmaChcr = (volatile u_long *)0x1F8010B8;

static __inline__ long SetVolume(CdlATV *vol) {
    *g_CdReg0 = 2;
    *g_CdReg2 = vol->val0;
    *g_CdReg3 = vol->val1;
    *g_CdReg0 = 3;
    *g_CdReg1 = vol->val2;
    *g_CdReg2 = vol->val3;
    *g_CdReg3 = 0x20;
    return 0;
}

long CD_vol(CdlATV *vol) {
    return SetVolume(vol);
}

static __inline__ void FlushInterrupts(void) {
    *g_CdReg0 = 1;
    while (*g_CdReg3 % 8 != 0) {
        *g_CdReg0 = 1;
        *g_CdReg3 = 7;
        *g_CdReg2 = 7;
    }
    g_CdSyncStatus.ready = g_CdSyncStatus.command = 0;
    g_CdSyncStatus.sync = 2;
    *g_CdReg0 = 0;
    *g_CdReg3 = 0;
    *g_ComDelayReg = 0x1325;
}

void CD_flush(void) {
    FlushInterrupts();
}

long CD_initvol(void) {
    CdlATV vol;

    if (g_CdSpuRegs->status_mode_a == 0 && g_CdSpuRegs->status_mode_b == 0) {
        g_CdSpuRegs->cd_left_volume = 0x3FFF;
        g_CdSpuRegs->cd_right_volume = 0x3FFF;
    }
    g_CdSpuRegs->output_left_volume = 0x3FFF;
    g_CdSpuRegs->output_right_volume = 0x3FFF;
    g_CdSpuRegs->audio_control = 0xC001;

    vol.val0 = vol.val2 = 0x80;
    vol.val1 = vol.val3 = 0;
    SetVolume(&vol);
    return 0;
}

static __inline__ void InitInterrupts(void) {
    g_CdReadyCallback = 0;
    g_CdSyncCallback = 0;
    g_CdError = 0;
    g_CdStatus = 0;
    KernelCallbackSlot3();
    KernelCallbackSlot2(2, CdDispatchInterrupts);
}

void CD_initintr(void) {
    InitInterrupts();
}

long CdResetState(void) {
    puts("CD_init:");
    printf("addr=%08x\n", g_CdDebugInfo);

    g_CdLastCommand = 0;
    g_CdModeByte = 0;
    InitInterrupts();
    FlushInterrupts();

    CD_cw(1, 0, 0, 0);
    if ((g_CdStatus & 0x10) != 0) {
        CD_cw(1, 0, 0, 0);
    }
    if (CD_cw(0xA, 0, 0, 0) != 0) {
        return -1;
    }
    if (CD_cw(0xC, 0, 0, 0) != 0) {
        return -1;
    }
    if (CD_sync(0, 0) != 2) {
        return -1;
    }
    return 0;
}

/* Waits for a data transfer to finish; a nonzero mode only polls it. */
long CD_datasync(long mode) {
    SetAlarm("CD_datasync");
    while (1) {
        if (GetAlarm() != 0) {
            return -1;
        }
        if (*g_CdDmaChcr & 0x1000000) {
            if (mode != 0) {
                return 1;
            }
        } else {
            return 0;
        }
    }
}

long CD_getsector2(long madr, u_long size) {
    *g_CdReg0 = 0;
    *g_CdReg3 = 0x80;
    *g_CdromDelayReg = 0x20943;
    *g_ComDelayReg = 0x1323;
    *g_CdDpcr |= 0x8000;
    *g_CdDmaMadr = madr;
    *g_CdDmaBcr = size | 0x10000;
    while ((*g_CdReg0 & 0x40) == 0)
        ;
    *g_CdDmaChcr = 0x11000000;
    while ((*g_CdDmaChcr & 0x1000000) != 0)
        ;
    *g_ComDelayReg = 0x1325;
    return 0;
}

void CdSetTestParmNum(long count) {
    g_CdCommandTable[CD_COMMAND_PARAM_COUNT][0x19] = count;
}

void CdDispatchInterrupts(void) {
    PollInterrupts();
}
