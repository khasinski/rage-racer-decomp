#include "common.h"
#include "game/fmv.h"
#include "game/fmv_internal.h"

/* Carves the five FMV working buffers out of one block: two 0x28000 VLC
 * buffers, two 0x2D00 strip buffers and whatever is left as the sector ring. */
void SetupFmvBuffers(FmvWorkBuffers *buffers) {
    g_FmvVlcBuffer0 = (volatile u32 *)buffers;
    g_FmvVlcBuffer1 = g_FmvVlcBuffer0 + 0xA000;
    g_FmvStripBuffer0 = g_FmvVlcBuffer1 + 0xA000;
    g_FmvStripBuffer1 = g_FmvStripBuffer0 + 0xB40;
    g_FmvRingBuffer = g_FmvStripBuffer1 + 0xB40;
}
