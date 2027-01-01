#ifndef GRUNTZ_MAPTRAVERSALINLINE_H
#define GRUNTZ_MAPTRAVERSALINLINE_H

#include <Gruntz/Brickz.h>
#include <Gruntz/GruntRouteInline.h>

inline b32 CMapMgr::CanStepBetween(
    i32 sourceX,
    i32 sourceY,
    i32 targetX,
    i32 targetY,
    i32 blockedMask,
    i32 passableMask
) const {
    if (sourceX == targetX && sourceY == targetY) {
        return true;
    }
    if (static_cast<u32>(targetX) >= m_width || static_cast<u32>(targetY) >= m_height) {
        return false;
    }
    BrickzCell** rows = m_rows;
    BrickzCell* target = &rows[targetY][targetX];
    if (!CAN_ENTER_CELL(target->m_flags, blockedMask, passableMask)) {
        return false;
    }
    BrickzCell* source = &rows[sourceY][sourceX];
    i32 dx = targetX - sourceX;
    i32 dy = targetY - sourceY;
    if (dx != 0 && dy != 0) {
        if (dx > 0 && dy > 0) {
            BrickzCell* sourceRow = source + m_width;
            BrickzCell* targetRow = target - m_width;
            if (((source + 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (sourceRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || ((target - 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (targetRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)) {
                return false;
            }
        } else if (dx < 0 && dy > 0) {
            BrickzCell* sourceRow = source + m_width;
            BrickzCell* targetRow = target - m_width;
            if (((source - 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (sourceRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || ((target + 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (targetRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)) {
                return false;
            }
        } else if (dx > 0 && dy < 0) {
            BrickzCell* sourceRow = source - m_width;
            BrickzCell* targetRow = target + m_width;
            if (((source + 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (sourceRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || ((target - 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (targetRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)) {
                return false;
            }
        } else if (dx < 0 && dy < 0) {
            BrickzCell* sourceRow = source - m_width;
            BrickzCell* targetRow = target + m_width;
            if (((source - 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (sourceRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || ((target + 1)->m_flags & BRICKZ_CELL_ROUTE_MASKB)
                || (targetRow->m_flags & BRICKZ_CELL_ROUTE_MASKB)) {
                return false;
            }
        }
    }
    return true;
}

#endif // GRUNTZ_MAPTRAVERSALINLINE_H
