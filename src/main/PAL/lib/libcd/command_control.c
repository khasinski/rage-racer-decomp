#include <sys/types.h>

#include "common.h"
#include "psyq/cd_internal.h"

long g_CdCommandNeedsSetloc[] = {
    0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0,
};

/*
 * Issues one command, trying up to four times. A latched shell-open status is
 * cleared with a Nop first, and a command that needs a position gets a Setloc
 * with the same parameter. The sync callback is held off while the helper
 * commands run. Returns 0 once the drive takes the command, -1 if it never
 * does.
 */
static __inline__ long SendCommand(u_char com, u_char *param, u_char *result, long async) {
    CdCallback savedCallback = g_CdSyncCallback;
    long retries;

    for (retries = 3; retries != -1; retries--) {
        g_CdSyncCallback = 0;
        if (com != 1 && ((u_char)g_CdStatus & 0x10)) {
            CD_cw(1, 0, 0, 0);
        }
        if (param == 0 || g_CdCommandNeedsSetloc[com] == 0 || CD_cw(2, param, result, 0) == 0) {
            g_CdSyncCallback = savedCallback;
            if (CD_cw(com, param, result, async) == 0) {
                return 0;
            }
        }
    }
    g_CdSyncCallback = savedCallback;
    return -1;
}

long CdControl(u_char com, void *param, u_char *result) {
    return SendCommand(com, param, result, 0) + 1;
}

long CdControlF(u_char com, void *param) {
    return SendCommand(com, param, 0, 1) + 1;
}

long CdControlB(u_char com, void *param, void *result) {
    return SendCommand(com, param, result, 0) == 0 ? CD_sync(0, result) == 2 : 0;
}
