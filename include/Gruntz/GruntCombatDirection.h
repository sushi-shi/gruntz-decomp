#ifndef GRUNTZ_GRUNTZ_GRUNTCOMBATDIRECTION_H
#define GRUNTZ_GRUNTZ_GRUNTCOMBATDIRECTION_H

#include <Gruntz/Grunt.h>
#include <Ints.h>

inline i32 OppositeGridIndex(i32 index) {
    switch (index) {
        case GRUNT_DIRECTION_GRID_LOW:
            index = GRUNT_DIRECTION_GRID_HIGH;
            break;
        case GRUNT_DIRECTION_GRID_HIGH:
            index = GRUNT_DIRECTION_GRID_LOW;
            break;
        default:
            break;
    }
    return index;
}

inline CGruntDirectionData* GruntDirectionDataAt(CGrunt* grunt, i32 row, i32 column) {
    return &grunt->m_directionData[GRUNT_DIRECTION_GRID_WIDTH * row + column];
}

#endif // GRUNTZ_GRUNTZ_GRUNTCOMBATDIRECTION_H
