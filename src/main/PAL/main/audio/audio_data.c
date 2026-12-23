#include "common.h"
#include "game/audio.h"
#include "game/sound.h"

s16 g_SoundSlotTone[][2] = { { 1, 1 }, { 2, 2 }, { 3, 3 }, { 5, 4 }, { 7, 6 }, { 8, 8 } };

s32 g_StereoOutput = 1;

s32 g_ActiveSpecialCue = 0;

s32 g_LastSpecialCueRequest = 17;
