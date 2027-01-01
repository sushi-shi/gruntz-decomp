#ifndef GRUNTZ_GRUNTZ_GRUNTDIRECTION_H
#define GRUNTZ_GRUNTZ_GRUNTDIRECTION_H

#include <rva.h>

#include <Enums.h>

GZ_ENUM_BEGIN(GruntDirection)
    DIR_CENTER = 0,
    DIR_NORTH = 1,
    DIR_NORTHEAST = 2,
    DIR_EAST = 3,
    DIR_SOUTHEAST = 4,
    DIR_SOUTH = 5,
    DIR_SOUTHWEST = 6,
    DIR_WEST = 7,
    DIR_NORTHWEST = 8,
    DIR_RING_COUNT = 8,
    DIR_COUNT = 9
GZ_ENUM_END(GruntDirection)

class CArchiver;
class CDynamic;
GZ_ENUM_FORWARD(SerialMode);
GZ_ENUM_FORWARD(LogicTypeId);

struct DirectionCell {
    i32 m_row;
    i32 m_column;
    GruntDirection m_direction;
};

class CDirection : public DirectionCell {
public:
    CDirection() {}
    CDirection(i32 row_, i32 column_, GruntDirection direction_) {
        m_row = row_;
        m_column = column_;
        m_direction = direction_;
    }

    void RotateClockwise(i32 steps);
    void RotateCounterclockwise(i32 steps);
    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object);
};

bool operator==(const CDirection& a, const CDirection& b);
bool operator!=(const CDirection& a, const CDirection& b);

#endif // GRUNTZ_GRUNTZ_GRUNTDIRECTION_H
