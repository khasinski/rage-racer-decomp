#ifndef GAME_CD_INTERNAL_H
#define GAME_CD_INTERNAL_H

#include <sys/types.h>

#include "common.h"
#include "psyq/cd_types.h"

extern CdlLOC g_CdTrackLocs[];
extern CdlLOC g_CdBgmTrackLocs[];
extern CdlLOC g_CdTrackLoopPoint[];
extern u32 g_CdMixLL;
extern u32 g_CdMixLR;
extern u32 g_CdMixRR;
extern u32 g_CdMixRL;
extern u32 g_CdMixFullLL;
extern u32 g_CdMixFullLR;
extern u32 g_CdMixFullRR;
extern u32 g_CdMixFullRL;

/* One CdlATV mix, L->L, L->R, R->R, R->L, in 12.12 fixed point. The four symbols
 * of each group above are its members. */
typedef struct CdMixLevels {
    u32 leftToLeft;
    u32 leftToRight;
    u32 rightToRight;
    u32 rightToLeft;
} CdMixLevels;

#define g_CdMix (*(CdMixLevels *)&g_CdMixLL)
#define g_CdMixFull (*(CdMixLevels *)&g_CdMixFullLL)

#endif
