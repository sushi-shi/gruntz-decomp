#ifndef GRUNTZ_GRUNTDIRECTIONINLINE_H
#define GRUNTZ_GRUNTDIRECTIONINLINE_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>

inline GruntDirectionCell MovementDirection(const Coord& from, const Coord& to) {
    if (to.m_x > from.m_x) {
        if (to.m_y > from.m_y) {
            return s_gruntDirSouthEast;
        }
        if (to.m_y == from.m_y) {
            return s_gruntDirEast;
        }
        return s_gruntDirNorthEast;
    }
    if (to.m_x < from.m_x) {
        if (to.m_y > from.m_y) {
            return s_gruntDirSouthWest;
        }
        if (to.m_y == from.m_y) {
            return s_gruntDirWest;
        }
        return s_gruntDirNorthWest;
    }
    if (to.m_y < from.m_y) {
        return s_gruntDirNorth;
    }
    return s_gruntDirSouth;
}

#endif // GRUNTZ_GRUNTDIRECTIONINLINE_H
