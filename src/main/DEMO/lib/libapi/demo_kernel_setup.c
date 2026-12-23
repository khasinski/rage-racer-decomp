#include "common.h"

/* libetc's pad driver, on top of the kernel's own. */

#define PAD_TYPE_STANDARD 0x20000001

extern s32 g_PadMode;
extern s32 g_PadBuffer;

s32 PAD_init(s32 a0, s32 *a1);
void ChangeClearRCntStub(s32 a0);
void PAD_dr(void);

void PadInit(s32 param) {
    g_PadMode = param;
    g_PadBuffer = -1;
    KernelCallbackSlot3();
    PAD_init(PAD_TYPE_STANDARD, &g_PadBuffer);
    ChangeClearRCntStub(0);
}

s32 PadRead(void) {
    PAD_dr();
    return ~g_PadBuffer;
}

void StopPAD(void);

void PadStop(void) {
    StopPAD();
}
