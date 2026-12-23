#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "psyq/cd.h"
#include "psyq/cd_internal.h"

/* Fills the 64-entry file cache from one ISO directory, converting each
 * record's extent to a CdlLOC. Owns its three "CD_cachefile: ..." messages. */
long CD_cachefile(long dir) {
    u_char *p;
    long i;
    u_long lba;

    if (dir == g_CdCachedDir) {
        return 1;
    }
    if (cd_read(1, g_CdPathEntryLbaByDirNum[dir].lba, g_CdSectorBuf) != 1) {
        if (g_CdDebugLevel > 0) {
            printf("CD_cachefile: dir not found\n");
        }
        return -1;
    }
    if (g_CdDebugLevel >= 2) {
        printf("CD_cachefile: searching...\n");
    }

    i = 0;
    p = g_CdSectorBuf;
    while (p < g_CdSectorBuf + 0x800) {
        if (*p == 0) {
            break;
        }
        __builtin_memcpy(&lba, p + 2, sizeof(lba));
        CdIntToPos(lba, &g_CdFileCache[i].pos);
        __builtin_memcpy(&g_CdFileCache[i].size, p + 10, sizeof(g_CdFileCache[i].size));
        switch (i) {
        case 0:
            __builtin_strcpy(g_CdFileCache[0].name, ".");
            break;
        case 1:
            __builtin_strcpy(g_CdFileCache[1].name, "..");
            break;
        default:
            memcpy(g_CdFileCache[i].name, p + 0x21, p[0x20]);
            g_CdFileCache[i].name[p[0x20]] = 0;
            break;
        }
        if (g_CdDebugLevel >= 2) {
            printf("\t(%02x:%02x:%02x) %8d %s\n", g_CdFileCache[i].pos.minute, g_CdFileCache[i].pos.second,
                   g_CdFileCache[i].pos.sector, g_CdFileCache[i].size, g_CdFileCache[i].name);
        }
        p += *p;
        if (++i >= 0x40) {
            break;
        }
    }

    g_CdCachedDir = dir;
    if (i < 0x40) {
        g_CdFileCache[i].name[0] = 0;
    }
    if (g_CdDebugLevel >= 2) {
        printf("CD_cachefile: %d files found\n", i);
    }
    return 1;
}
