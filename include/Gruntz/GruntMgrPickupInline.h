#ifndef GRUNTZ_GRUNTMGRPICKUPINLINE_H
#define GRUNTZ_GRUNTMGRPICKUPINLINE_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntMgr.h>

inline b32 CGruntMgr::GivePickup(
    i32 playerIndex,
    i32 unitIndex,
    PickupType type,
    b32 fresh,
    i32 param,
    b32 countStats
) {
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || !grunt->IsEntranceCommitted()) {
        return false;
    }
    return grunt->BeginPickupAnimation(type, fresh, 0, param, countStats);
}

#endif // GRUNTZ_GRUNTMGRPICKUPINLINE_H
