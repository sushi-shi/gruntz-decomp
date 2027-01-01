#ifndef GRUNTZ_GRUNTDIRECTIONINLINE_H
#define GRUNTZ_GRUNTDIRECTIONINLINE_H

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>

inline CDirection MovementDirection(const CPoint& from, const CPoint& to) {
    if (to.x > from.x) {
        if (to.y > from.y) {
            return SE;
        }
        if (to.y == from.y) {
            return E;
        }
        return NE;
    }
    if (to.x < from.x) {
        if (to.y > from.y) {
            return SW;
        }
        if (to.y == from.y) {
            return W;
        }
        return NW;
    }
    if (to.y < from.y) {
        return N;
    }
    return S;
}

#endif // GRUNTZ_GRUNTDIRECTIONINLINE_H
