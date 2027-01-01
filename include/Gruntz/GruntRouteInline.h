#ifndef GRUNTZ_GRUNTROUTEINLINE_H
#define GRUNTZ_GRUNTROUTEINLINE_H

#include <Gruntz/Brickz.h>

#define CAN_ENTER_CELL(cellFlags, blockedMask, passableMask)                                       \
    (!((cellFlags) & (blockedMask) & BRICKZ_CELL_OCCUPIED)                                         \
     && (!((cellFlags) & (blockedMask)) || ((cellFlags) & (passableMask))))

#endif // GRUNTZ_GRUNTROUTEINLINE_H
