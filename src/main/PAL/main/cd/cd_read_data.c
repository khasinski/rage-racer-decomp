#include "common.h"
#include "psyq/cd.h"
#include "psyq/cd_internal.h"

void (*g_CdReadCallback)(long, long) = 0;

volatile long g_CdReadSectorCount = 0;

volatile long g_CdReadBuffer = 0;

volatile long g_CdReadPtr = 0;

volatile long g_CdReadMode = 0;

volatile long g_CdReadSectorWords = 0;

volatile long g_CdReadRemaining = 0;

volatile long g_CdReadLastVSync = 0;

volatile long g_CdReadStartVSync = 0;

volatile long g_CdReadExpectedSector = 0;

volatile long g_CdReadSavedSyncCallback = 0;

volatile long g_CdReadSavedReadyCallback = 0;
