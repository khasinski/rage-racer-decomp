#include <sys/types.h>

#include "common.h"
#include "psyq/cd_internal.h"
#include "psyq/press_internal.h"

long g_CdCachedDir = 0;

long g_CdCachedShellOpenCount = -1;

volatile u8 *g_UnusedStCdRegs0_0[] = {
    (volatile u8 *)0x1F801800,
    (volatile u8 *)0x1F801801,
    (volatile u8 *)0x1F801802,
    (volatile u8 *)0x1F801803,
};

volatile u_char *g_StreamCdReg0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs1_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs1_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_StreamCdReg3 = (volatile u_char *)0x1F801803;

volatile u_char *g_UnusedStCdRegs2_0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs2_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs2_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_UnusedStCdRegs2_3 = (volatile u_char *)0x1F801803;

volatile u_char *g_UnusedStCdRegs3_0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs3_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs3_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_UnusedStCdRegs3_3 = (volatile u_char *)0x1F801803;

volatile u_char *g_UnusedStCdRegs4_0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs4_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs4_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_UnusedStCdRegs4_3 = (volatile u_char *)0x1F801803;

volatile u_char *g_UnusedStCdRegs5_0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs5_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs5_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_UnusedStCdRegs5_3 = (volatile u_char *)0x1F801803;

volatile u_char *g_UnusedStCdRegs6_0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs6_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs6_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_UnusedStCdRegs6_3 = (volatile u_char *)0x1F801803;

volatile u_char *g_UnusedStCdRegs7_0 = (volatile u_char *)0x1F801800;

volatile u_char *g_UnusedStCdRegs7_1 = (volatile u_char *)0x1F801801;

volatile u_char *g_UnusedStCdRegs7_2 = (volatile u_char *)0x1F801802;

volatile u_char *g_UnusedStCdRegs7_3 = (volatile u_char *)0x1F801803;

volatile u_char *g_StDmaCdReg0 = (volatile u_char *)0x1F801800;

volatile u_char *g_StDmaCdReg1 = (volatile u_char *)0x1F801801;

volatile u_char *g_StCdReg2 = (volatile u_char *)0x1F801802;

volatile u_char *g_StCdReg3 = (volatile u_char *)0x1F801803;
