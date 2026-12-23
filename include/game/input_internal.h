#ifndef GAME_INPUT_INTERNAL_H
#define GAME_INPUT_INTERNAL_H

#include "common.h"

extern u16 g_PadButtonMapping[];
typedef s16 ControllerMappingIndex;
extern ControllerMappingIndex g_PadMappingIndex;
extern ControllerMappingIndex g_NegconMappingIndex;
typedef s16 NegconCalibrationValue;
extern NegconCalibrationValue g_NegconMaxTwist;
extern NegconCalibrationValue g_NegconSteerPlay;
extern NegconCalibrationValue g_NegconSteerNeutral;
/* Resting values of the analogue buttons: I, II and L. */
extern NegconCalibrationValue g_NegconNeutral[3];

#endif
