#include "common.h"
#include "game/cd.h"
#include "game/cd_internal.h"
#include "psyq/cd_location.h"

char *g_CdAudioFileNames[] = {
    "file[0] is DUMMY",
    "file[1] is DUMMY",
    "\\CDDA\\DA02PRO.DA;1",
    "\\CDDA\\DA03TECH.DA;1",
    "\\CDDA\\DA04HC.DA;1",
    "\\CDDA\\DA05JNGL.DA;1",
    "\\CDDA\\DA06JGL2.DA;1",
    "\\CDDA\\DA07DNCE.DA;1",
    "\\CDDA\\DA08GTR.DA;1",
    "\\CDDA\\DA09JGL1.DA;1",
    "\\CDDA\\DA10TRNC.DA;1",
    "\\CDDA\\DA11VOCD.DA;1",
    "\\CDDA\\DA12RPLY.DA;1",
    "\\CDDA\\DA13RPTM.DA;1",
    "\\CDDA\\DA14NAME.DA;1",
    "\\CDDA\\DA15OVER.DA;1",
    "\\CDDA\\DA16END1.DA;1",
    "\\CDDA\\DA17EXTR.DA;1",
};

u8 g_CdMixPresets[] = { 127, 0, 127, 0, 63, 63, 63, 63 };

CdlLOC g_CdTrackLoopPoint[] = {
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 5, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 5, 0, 0, 0 },
};

s32 g_CdRestartOnResume = 0;

s32 g_CdMixPreset = 0;

s32 g_CdTrackPending = -1;

CdCommandType g_CdCommandPending = 0xFFFFFFFF;

s32 g_CdTrackStep = 0;

s32 g_CdCommandStep = 0;
