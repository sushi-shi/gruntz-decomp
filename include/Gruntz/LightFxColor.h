#ifndef GRUNTZ_GRUNTZ_LIGHTFXCOLOR_H
#define GRUNTZ_GRUNTZ_LIGHTFXCOLOR_H

#include <Enums.h>

// LMCT_LIGHT to LMCT_LTBLUE are named in the game attributes file; it does not
// list the last three.
GZ_ENUM_CONST_BEGIN(LightFxColor)
    LMCT_LIGHT = 0,
    LMCT_RED = 1,
    LMCT_GREEN = 2,
    LMCT_BLUE = 3,
    LMCT_YELLOW = 4,
    LMCT_BLACK = 5,
    LMCT_LTBLUE = 6,
    LMCT_PURPLE = 7,
    LMCT_ORANGE = 8,
    LMCT_GREY = 9,
    LMCT_COUNT = 10
GZ_ENUM_CONST_END(LightFxColor)

#endif // GRUNTZ_GRUNTZ_LIGHTFXCOLOR_H
