#ifndef WAP32_COORDUNSET_H
#define WAP32_COORDUNSET_H

#include <Enums.h>

GZ_ENUM_CONST_BEGIN(CoordSentinel)
    COORD_UNSET = 0x80000000,
    MENU_COORD_UNSET = 0xeeeeeeee
GZ_ENUM_CONST_END(CoordSentinel)

#endif // WAP32_COORDUNSET_H
