#include <sys/types.h>
#include <stdio.h>

#include "common.h"
#include "psyq/cd.h"
#include "psyq/kernel.h"
#include "psyq/cd_internal.h"


long CdGetToc2(long maxTracks, u_char *out) {
    u_char *fmt;
    u_char command[8];
    u_char response[8];
    u_char *toc = out;
    long oldHandler;
    long firstTrack;
    /* MATCHING: unpinned, `ptr` and its neighbours rotate registers. */
    register u_char *ptr asm("$17");
    long count;
    long lastTrack;
    u_long value;

    command[0] = 1;
    oldHandler = CdSyncCallback(0);

    if (CdControlB(0x13, 0, response) == 0) {
        goto error;
    }

    {
        u_char firstBcd = response[1];
        u_char lastBcd = response[2];

        firstTrack = (firstBcd >> 4) * 10 + (firstBcd & 0xF);
        lastTrack = (lastBcd >> 4) * 10 + (lastBcd & 0xF);
    }

    if (g_CdDebugLevel >= 2) {
        printf("track=%d,%d\n", firstTrack, lastTrack);
    }

    command[0] = 0;
    if (CdControlB(0x14, command, response) == 0) {
        goto error;
    }

    value = response[1];
    toc[0] = value;
    value = response[2];
    toc[2] = 0;
    toc[1] = value;
    count = 1;

    if (firstTrack <= lastTrack) {
        ptr = toc + 4;
        do {
            command[0] = ((firstTrack / 10) << 4) + (firstTrack % 10);
            if (CdControlB(0x14, command, response) == 0) {
                goto error;
            }
            count++;
            value = response[1];
            ptr[0] = value;
            value = response[2];
            firstTrack++;
            ptr[2] = 0;
            ptr[1] = value;
            ptr += 4;
        } while (firstTrack <= lastTrack);
    }

    ptr = (u_char *)(count - 1);
    if (g_CdDebugLevel >= 2) {
        if ((long)ptr >= 0) {
            u_char *entry;
            u_long first;
            u_long second;

            count = 0;
            entry = toc;
            do {
                fmt = "CdGetToc2: %02x:%02x:00\n";
                first = entry[0];
                second = entry[1];
                printf(fmt, first, second);
                entry += 4;
                count++;
            } while (count <= (long)ptr);
        }
    }

    CdSyncCallback(oldHandler);
    return (long)ptr;


error:
    if (g_CdDebugLevel != 0) {
        printf("CdGetToc2: error\n");
    }
    CdSyncCallback(oldHandler);
    return 0;
}

long CdInit(void) {
    long retries;

    retries = 4;
    while (CD_init(1) != 1) {
        retries--;
        if (retries == -1) {
            printf("CdInit: Init failed\n");
            return 0;
        }
    }

    CdSyncCallback((long)CdDefaultSyncCallback);
    CdReadyCallback((long)CdDefaultReadyCallback);
    CdReadCallback(CdDefaultReadCallback);
    return 1;
}

void CdDefaultSyncCallback(void) {
    DeliverEvent(0xF0000003, 0x20);
}

void CdDefaultReadyCallback(void) {
    DeliverEvent(0xF0000003, 0x40);
}

void CdDefaultReadCallback(void) {
    DeliverEvent(0xF0000003, 0x40);
}
