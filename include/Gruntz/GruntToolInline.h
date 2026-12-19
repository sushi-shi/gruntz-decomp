#ifndef GRUNTZ_GRUNTTOOLINLINE_H
#define GRUNTZ_GRUNTTOOLINLINE_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Wap32/TileGeometry.h>

static inline void FinishGruntCombat(CGrunt* unit) {
    if (unit->IsInCombat() != false && unit->IsAttackQueued() == false) {
        RESET_GRUNT_COMBAT_STATE(unit)
    }
}

static inline i32 TileCenterPixel(i32 tile) {
    return (tile << TILE_SHIFT_PX) + TILE_HALF_PX;
}

#endif // GRUNTZ_GRUNTTOOLINLINE_H
