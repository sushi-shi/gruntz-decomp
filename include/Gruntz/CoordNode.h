#ifndef GRUNTZ_GRUNTZ_COORDNODE_H
#define GRUNTZ_GRUNTZ_COORDNODE_H

#include <rva.h>

struct Coord {
    i32 m_x;
    i32 m_y;

    Coord() {}
    RVA(0x00075a10, 0x12)
    Coord(i32 x, i32 y) {
        m_x = x;
        m_y = y;
    }

    i32 operator==(const Coord& other) const {
        return m_x == other.m_x && m_y == other.m_y;
    }

    i32 operator!=(const Coord& other) const {
        return !(*this == other);
    }

    Coord* Set(i32 x, i32 y) {
        m_x = x;
        m_y = y;
        return &*this;
    }
};

#define UNSET_COORD(dst) (dst) = Coord(-1, -1)

#endif // GRUNTZ_GRUNTZ_COORDNODE_H
