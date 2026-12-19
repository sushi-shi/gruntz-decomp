#ifndef GRUNTZ_GRUNTROUTEINLINE_H
#define GRUNTZ_GRUNTROUTEINLINE_H

#include <Gruntz/Brickz.h>

static inline b32 CanEnterCell(i32 cellFlags, i32 blockedMask, i32 passableMask) {
    i32 blocked = cellFlags & blockedMask;
    if (blocked & BRICKZ_CELL_OCCUPIED) {
        return false;
    }
    return blocked == 0 || (cellFlags & passableMask) != 0;
}

#endif // GRUNTZ_GRUNTROUTEINLINE_H
