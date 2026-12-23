#include "common.h"
#include "game/memcard.h"

s32 g_McLastCardStatus = 0;

s32 g_McMenuPage = 0;

s32 g_McMenuRowCursor = 0;

s32 g_McSlotCursor = 0;

char g_McMenuRowLabels[][10] = { "SAVE", "LOAD", "EXIT" };

char g_McSlotLabels[][10] = { "NEW FILE", "NO FILE", "", "FILE ERROR" };

s32 g_McActionState = 0;

s32 g_McActionResult = 0;

s32 g_McConfirmChoice = 0;

s32 g_McStateChangeCount = 0;

s32 g_McActionTimer = 0;

s32 g_McActionBusy = 0;

s32 g_McErrorCountdown = 3;

s32 g_McErrorPending = 0;

s32 g_McLastSlot = 0;

s32 g_McDrawEnabled = 1;
