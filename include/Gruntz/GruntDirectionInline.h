#ifndef GRUNTZ_GRUNTDIRECTIONINLINE_H
#define GRUNTZ_GRUNTDIRECTIONINLINE_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>

inline GruntDirectionCell MovementDirection(const Coord& from, const Coord& to) {
    if (to.m_x > from.m_x) {
        if (to.m_y > from.m_y) {
            return SE;
        }
        if (to.m_y == from.m_y) {
            return E;
        }
        return NE;
    }
    if (to.m_x < from.m_x) {
        if (to.m_y > from.m_y) {
            return SW;
        }
        if (to.m_y == from.m_y) {
            return W;
        }
        return NW;
    }
    if (to.m_y < from.m_y) {
        return N;
    }
    return S;
}

#endif // GRUNTZ_GRUNTDIRECTIONINLINE_H
