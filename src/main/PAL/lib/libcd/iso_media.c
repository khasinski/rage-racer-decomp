#include "common.h"
#include <stdio.h>
#include <string.h>
#include "psyq/cd.h"
#include "psyq/cd_internal.h"


/*
 * Reads and parses the disc's directory into the Entry table g_CdPathTable[128].
 * Loads sector 16 (the volume descriptor) via cd_read, validates the "CD"
 * signature, follows it to the path/directory sector, then walks the packed
 * variable-length records (record length in *p, name at p+8) copying each into
 * an Entry (index, header word, flags, name). Returns 1 on success, 0 on error.
 * g_CdDebugLevel is the debug-verbosity level gating the printf logging.
 */
/* Rebuilds the ISO path-table cache after a disc change: reads the primary
 * volume descriptor at sector 16, checks "CD001", then parses up to 128
 * path-table records. Owns all four of its own "CD_newmedia: ..." messages. */
long CD_newmedia(void) {
    u_char *p;
    long i;
    long r;
    CdRawWord hdr;

    r = cd_read(1, 16, g_CdSectorBuf);
    if (r != 1) {
        if (g_CdDebugLevel > 0) {
            printf("CD_newmedia: Read error in cd_read(PVD)\n");
        }
        return 0;
    }
    if (strncmp((u8 *)&g_CdSectorBuf[1], (u8 *)"CD001", 5) != 0) {
        if (g_CdDebugLevel > 0) {
            printf("CD_newmedia: Disc format error in cd_read(PVD)\n");
        }
        return 0;
    }
    hdr = g_CdRootDirLba;
    if (cd_read(1, *(long *)&hdr, g_CdSectorBuf) != r) {
        if (g_CdDebugLevel > 0) {
            printf("CD_newmedia: Read error (PT:%08x)\n", *(long *)&hdr);
        }
        return 0;
    }
    p = g_CdSectorBuf;
    if (g_CdDebugLevel >= 2) {
        printf("CD_newmedia: sarching dir..\n");
    }
    i = 0;
    while (p < &g_CdSectorBuf[0x800]) {
        long n;
        long d;
        if (*p == 0) {
            break;
        }
        *(CdRawWord *)&g_CdPathTable[i].lba = *(CdRawWord *)(p + 2);
        g_CdPathTable[i].parent_number = *(u_char *)(p + 6);
        g_CdPathTable[i].number = i + 1;
        memcpy(g_CdPathTable[i].name, p + 8, *p);
        g_CdPathTable[i].name[*p] = 0;
        n = *p;
        d = (n & 1) + 8;
        p += n + d;
        if (g_CdDebugLevel >= 2) {
            printf("\t%08x,%04x,%04x,%s\n", g_CdPathTable[i].lba.sector,
                          g_CdPathTable[i].number, g_CdPathTable[i].parent_number,
                          g_CdPathTable[i].name);
        }
        i++;
        if (i >= 128) {
            break;
        }
    }
    if (i < 128) {
        g_CdPathTable[i].parent_number = 0;
    }
    g_CdCachedDir = 0;
    if (g_CdDebugLevel >= 2) {
        printf("CD_newmedia: %d dir entries found\n", i);
    }
    return 1;
}


long DS_searchdir(long type, u_char *name) {
    long i = 0;
    u_char *entryName = (u_char *)g_CdDirEntryName;
    long offset = 0;
    long entryType;

    while (i < 0x80) {
        entryType = *(long *)((u_char *)g_CdPathEntryParentDir + offset);
        if (entryType != 0) {
            if (entryType == type && strcmp((u8 *)name, (u8 *)entryName) == 0) {
                return i + 1;
            }

            entryName += sizeof(CdSearchDirEntry);
            i++;
            offset += sizeof(CdSearchDirEntry);
        } else {
            return -1;
        }
    }

    return -1;
}
