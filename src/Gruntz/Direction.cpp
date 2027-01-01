#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Io/FileMem.h>

DATA(0x0020d008)
CDirection g_directionClockwiseTable[DIR_COUNT] = {
    {0, 1, DIR_NORTH},
    {0, 2, DIR_NORTHEAST},
    {1, 2, DIR_EAST},
    {0, 0, DIR_NORTHWEST},
    {1, 1, DIR_CENTER},
    {2, 2, DIR_SOUTHEAST},
    {1, 0, DIR_WEST},
    {2, 0, DIR_SOUTHWEST},
    {2, 1, DIR_SOUTH},
};
DATA(0x0020d078)
CDirection g_directionCounterclockwiseTable[DIR_COUNT] = {
    {1, 0, DIR_WEST},
    {0, 0, DIR_NORTHWEST},
    {0, 1, DIR_NORTH},
    {2, 0, DIR_SOUTHWEST},
    {1, 1, DIR_CENTER},
    {0, 2, DIR_NORTHEAST},
    {2, 1, DIR_SOUTH},
    {2, 2, DIR_SOUTHEAST},
    {1, 2, DIR_EAST},
};

RVA(0x0003c7f0, 0x18)
bool SameGruntDirection(const GruntDirectionCell* a, const GruntDirectionCell* b) {
    return a->m_direction == b->m_direction;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c820, 0x18)
bool DifferentGruntDirection(const GruntDirectionCell* a, const GruntDirectionCell* b) {
    return a->m_direction != b->m_direction;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c850, 0x38)
void GruntDirectionCell::RotateClockwise(i32 steps) {
    if (steps > 0) {
        do {
            CDirection next =
                g_directionClockwiseTable[m_row * GRUNT_DIRECTION_GRID_WIDTH + m_column];
            m_row = next.m_row;
            m_column = next.m_column;
            m_direction = next.m_direction;
        } while (--steps);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c8a0, 0x38)
void GruntDirectionCell::RotateCounterclockwise(i32 steps) {
    if (steps > 0) {
        do {
            CDirection next =
                g_directionCounterclockwiseTable[m_row * GRUNT_DIRECTION_GRID_WIDTH + m_column];
            m_row = next.m_row;
            m_column = next.m_column;
            m_direction = next.m_direction;
        } while (--steps);
    }
}

RVA(0x0003c8f0, 0x76)
b32 CDirection::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_row, sizeof(m_row));
            ar->Write(&m_column, sizeof(m_column));
            ar->Write(&m_direction, sizeof(m_direction));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_row, sizeof(m_row));
            ar->Read(&m_column, sizeof(m_column));
            ar->Read(&m_direction, sizeof(m_direction));
            break;
    }
    return true;
}
