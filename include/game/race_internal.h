#ifndef GAME_RACE_INTERNAL_H
#define GAME_RACE_INTERNAL_H

#include "common.h"

typedef struct PrologueCameraCut {
    s16 timer;
    s16 carIndex;
} PrologueCameraCut;

typedef struct ResultPlaceBarPosition {
    u8 left;
    u8 right;
} ResultPlaceBarPosition;

typedef struct ResultPlaceSpriteLayout {
    u8 x;
    u8 y;
    u8 width;
} ResultPlaceSpriteLayout;

typedef union SectorReferenceTimes {
    s32 values[3];
    struct {
        s32 first;
        s32 second;
        s32 third;
    } fields;
} SectorReferenceTimes;

extern s32 g_RaceTotalTime;
extern SectorReferenceTimes g_RefSectorTimes;
extern s32 g_PrologueStep;
extern PrologueCameraCut g_PrologueCameraCuts[];
/* Art of the result table: the digit sprites, then the palettes of the digits
 * and of the panel behind them. */
typedef struct ResultPanelArt {
    ResultPlaceSpriteLayout placeSprites[3];
    u16 placeCluts[4];
    u16 panelCluts[5];
} ResultPanelArt;

extern ResultPanelArt g_ResultPanelArt;
/* The same three tables by name, as the drawing code addresses them. */
extern ResultPlaceSpriteLayout g_ResultPlaceSprites[];
extern ResultPlaceBarPosition g_ClassPlaceBarSizes[];

#endif
