#ifndef GRUNTZ_BRICKZ_H
#define GRUNTZ_BRICKZ_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BrickzNeighborMacros.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/WorldMgr.h>
#include <Ints.h>
#include <Wap/Wap.h>

#include <string.h>

class CStatsMgr;
struct tagRECT;
struct PATHNODE;

struct BrickzCellNode {
    PATHNODE* m_searchNode;
    BrickzCellNode* m_cellPrev;
    BrickzCellNode* m_cellNext;
};

struct PATHNODE {
    i32 m_col;
    i32 m_row;
    i32 m_gCost;
    i32 m_hCost;
    i32 m_fCost;
    PATHNODE* m_openNext;
    PATHNODE* m_openPrev;

    PATHNODE* m_parent;
    BrickzCellNode* m_cellLink;
};

inline PATHNODE* CPathList::Pop() {
    PATHNODE* node = m_freeList;
    PATHNODE* next = node->m_openNext;
    if (next == NULL) {
        return NULL;
    }
    m_freeList = next;
    next->m_openPrev = NULL;
    return node;
}

inline void CPathList::Push(PATHNODE* node) {
    node->m_openNext = m_freeList;
    node->m_openPrev = NULL;
    m_freeList->m_openPrev = node;
    m_freeList = node;
}

inline BrickzCellNode* CClosedList::Pop() {
    BrickzCellNode* node = m_freeList;
    BrickzCellNode* next = node->m_cellNext;
    if (next == NULL) {
        return NULL;
    }
    m_freeList = next;
    next->m_cellPrev = NULL;
    return node;
}

inline void CClosedList::Push(BrickzCellNode* node) {
    node->m_cellNext = m_freeList;
    node->m_cellPrev = NULL;
    m_freeList->m_cellPrev = node;
    m_freeList = node;
}

GZ_ENUM_CONST_BEGIN(BrickzCellMask)
    BRICKZ_BLOCKED_MASK = 0x939,
    BRICKZ_CELL_ROUTE_MASKB = 0x2000,
    BRICKZ_CELL_OCCUPIED = 0x20000000,
    BRICKZ_CELL_UNOCCUPIED_MASK = ~0x20000000
GZ_ENUM_CONST_END(BrickzCellMask)

GZ_ENUM_CONST_BEGIN(BrickStackRandomization)
    BRICK_COLOR_ROLL_PERCENT_MAX = 100,
    BRICK_TWO_STACK_TOP_PERCENT = 50,
    BRICK_THREE_STACK_LAYER_ROLL_MAX = 600,
    BRICK_THREE_STACK_LOW_ROLL_MAX = 200,
    BRICK_THREE_STACK_MIDDLE_ROLL_MAX = 400
GZ_ENUM_CONST_END(BrickStackRandomization)

struct BrickzCell {
    i32 m_flags;
    i32 m_occupantId;
    i32 m_objectId;
    i32 m_tileId;
    TileCollisionKind m_typeCode;
    i32 m_count;
    BrickzCellNode* m_head;
};

inline TileCollisionKind CMapMgr::CellTypeAt(i32 x, i32 y) const {
    return m_rows[y][x].m_typeCode;
}

inline i32 CMapMgr::TileIdAt(u32 x, u32 y) const {
    if (x < m_width && y < m_height) {
        return m_rows[y][x].m_tileId;
    }
    return 0;
}

inline b32 CMapMgr::IsClaimCandidate(i32 x, i32 y) const {
    const BrickzCell& cell = m_rows[y][x];
    return !(cell.m_flags & IDX(CELL_FLAG_CLAIM_VISITED))
           && ((cell.m_flags & IDX(CELL_FLAG_GAUNTLET_BRICK | CELL_FLAG_HIDDEN_POWERUP))
               || cell.m_typeCode == TILEKIND_AI_PATH_BLOCKER);
}

inline BrickzCell& CMapMgr::CellAtUnchecked(i32 x, i32 y) {
    return m_rows[y][x];
}

inline BrickzCell CMapMgr::CellAt(i32 x, i32 y) {
    if (static_cast<u32>(x) < m_width && static_cast<u32>(y) < m_height) {
        return m_rows[y][x];
    }
    BrickzCell cell;
    // Retail bug: this sets every byte to one, not the flags to CELL_FLAG_SOLID, so a tile outside
    // the map counts as solid, water, covered powerup and time bomb at once. CellFlagsAt gives
    // only CELL_FLAG_SOLID there.
    memset(&cell, 1, sizeof(cell));
    return cell;
}

RVA(0x00077790, 0x4f0)
inline void CMapMgr::ComputeCellFlags(i32 x, i32 y, i32 tileId) {

    BrickzCell* cell = &m_rows[y][x];
    TileCollisionKind typeCode = m_world->GetLevel()->LookupTile(x, y);

    i32 oldFlags = cell->m_flags;
    i32 edgeBit = oldFlags & BRICKZ_CELL_OCCUPIED;
    i32 keep = oldFlags & 0x1bf40000;

    // Separate case bodies preserve the full tile dispatch table in VC5.
    switch (typeCode) {
        case TILEKIND_SOLID:
            cell->m_flags = IDX(CELL_FLAG_SOLID);
            break;
        case TILEKIND_WATER:
            cell->m_flags = IDX(CELL_FLAG_WATER);
            break;
        case TILEKIND_TOGGLEWATERBRIDGE_UP:
            cell->m_flags = IDX(CELL_FLAG_WATER | CELL_FLAG_TOGGLE_BRIDGE);
            break;
        case TILEKIND_SINK_HAZARD:
            cell->m_flags = IDX(CELL_FLAG_SINK_HAZARD);
            break;
        case TILEKIND_CHECKPOINTPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_WHITEPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_ORANGEPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_BLACKPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_GREENPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_REDPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_PURPLEPYRAMID_DOWN:
            cell->m_flags =
                BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_PYRAMID_DOWN | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_GAUNTLET_ROCK_A:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE);
            break;
        case TILEKIND_GAUNTLET_ROCK_B:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE);
            break;
        case TILEKIND_GIANT_ROCK:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE);
            break;
        case TILEKIND_GAUNTLET_BRICK_A:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB
                            | IDX(CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE | CELL_FLAG_GAUNTLET_BRICK);
            break;
        case TILEKIND_GAUNTLET_BRICK_B:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB
                            | IDX(CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE | CELL_FLAG_GAUNTLET_BRICK);
            break;
        case TILEKIND_GAUNTLET_BRICK_C:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB
                            | IDX(CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE | CELL_FLAG_GAUNTLET_BRICK);
            break;
        case TILEKIND_HIDDEN_POWERUP:
            cell->m_flags = IDX(CELL_FLAG_HIDDEN_POWERUP);
            break;
        case TILEKIND_AI_PATH_BLOCKER:
            cell->m_flags = BRICKZ_CELL_ROUTE_MASKB | IDX(CELL_FLAG_SOLID);
            break;
        case TILEKIND_WATERBRIDGE_UP:
            cell->m_flags = IDX(CELL_FLAG_WATER | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_DEATHBRIDGE_UP:
            cell->m_flags = IDX(CELL_FLAG_DEATH | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_DEATH:
            cell->m_flags = IDX(CELL_FLAG_DEATH);
            break;
        case TILEKIND_REVEALED_POWERUP:
            cell->m_flags = IDX(CELL_FLAG_REVEALED_POWERUP | CELL_FLAG_DEATH);
            break;
        case TILEKIND_COVERED_POWERUP:
            cell->m_flags = IDX(CELL_FLAG_COVERED_POWERUP);
            break;
        case TILEKIND_TOGGLEDEATHBRIDGE_UP:
            cell->m_flags = IDX(CELL_FLAG_DEATH | CELL_FLAG_TOGGLE_BRIDGE);
            break;
        case TILEKIND_SWITCH_A:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SWITCH_A_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SWITCH_B:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SWITCH_B_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_MULTI_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_MULTI_SWITCH_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SWITCH_C:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SWITCH_C_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_EXCLUSIVE_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_EXCLUSIVE_SWITCH_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SECRET_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SECRET_SWITCH_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_TIME_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_TIME_SWITCH_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_CHECKPOINT:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_CHECKPOINT_UP:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_ARROW_UP_A:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_DOWN_A:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_LEFT_A:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_RIGHT_A:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_UP_B:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_DOWN_B:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_LEFT_B:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_RIGHT_B:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_CURRENT:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_SPIKES:
            cell->m_flags = IDX(CELL_FLAG_SPIKES);
            break;
        default:
            cell->m_flags = (tileId == -1) ? IDX(CELL_FLAG_DEATH) : 0;
            break;
    }
    if (edgeBit != 0) {
        cell->m_flags |= BRICKZ_CELL_OCCUPIED;
    }
    cell->m_flags |= keep;
    cell->m_tileId = tileId;
    cell->m_typeCode = typeCode;

    for (i32 c = x - 1; c <= x + 1; c++) {
        for (i32 r = y - 1; r <= y + 1; r++) {
            if (r < 0 || static_cast<u32>(r) >= m_height) {
                continue;
            }
            // Retail bug: this leaves out the first column of the map, while the rows are tested
            // with "r < 0" right above. Water there keeps its old CELL_FLAG_WATER_CROSSING when a
            // tile beside it changes, so a grunt with a spring is let over it, or stopped at it,
            // wrongly.
            if (c <= 0 || static_cast<u32>(c) >= m_width) {
                continue;
            }
            BrickzCell* nc = &m_rows[r][c];
            nc->m_flags &= ~IDX(CELL_FLAG_WATER_CROSSING);
            if ((nc->m_flags & IDX(CELL_FLAG_WATER)) == 0) {
                continue;
            }
            DECLARE_BRICKZ_NEIGHBORS(nc, c, r)
            if (BRICKZ_NEIGHBORS_OPEN(up, down)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            } else if (BRICKZ_NEIGHBORS_OPEN(right, left)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            } else if (BRICKZ_NEIGHBORS_OPEN(ur, dl)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            } else if (BRICKZ_NEIGHBORS_OPEN(ul, dr)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            }
        }
    }
}

// The hazard update requires direct access to keep both animation lookups inline.
#define MAP_CELL_FLAGS_AT_UNCHECKED(map, x, y) ((map)->m_rows[(y)][(x)].m_flags)

inline i32& CMapMgr::CellFlagsAtUnchecked(i32 x, i32 y) {
    return m_rows[y][x].m_flags;
}

RVA(0x00075a40, 0x34)
inline i32 CMapMgr::CellFlagsAt(i32 x, i32 y) {
    if (static_cast<u32>(x) < m_width && static_cast<u32>(y) < m_height) {
        return m_rows[y][x].m_flags;
    }
    return IDX(CELL_FLAG_SOLID);
}

inline i32 CMapMgr::ObjectIdAt(u32 x, u32 y) const {
    if (x < m_width && y < m_height) {
        return m_rows[y][x].m_objectId;
    }
    return 0;
}

inline void CMapMgr::SetCellFlags(u32 x, u32 y, i32 flags) {
    if (x < m_width && y < m_height) {
        m_rows[y][x].m_flags |= flags;
    }
}

inline void CMapMgr::ClearCellFlags(u32 x, u32 y, i32 flags) {
    if (x < m_width && y < m_height) {
        m_rows[y][x].m_flags &= ~flags;
    }
}

inline void CMapMgr::SetObjectIdAt(u32 x, u32 y, i32 objectId) {
    if (x < m_width && y < m_height) {
        m_rows[y][x].m_objectId = objectId;
        if (objectId != 0) {
            CellFlagsAtUnchecked(x, y) |= IDX(CELL_FLAG_OBJECT);
        } else {
            CellFlagsAtUnchecked(x, y) &= ~IDX(CELL_FLAG_OBJECT);
        }
    }
}

RVA(0x000853f0, 0x46)
inline i32 CMapMgr::IsCellClear(i32 x, i32 y) {
    return CellFlagsAt(x, y) == 0;
}

RVA(0x00075a90, 0x27)
inline b32 IsCellPassable(i32 flags, i32 blockedMask, i32 passableMask) {
    i32 blocked = blockedMask & flags;
    if (blocked & BRICKZ_CELL_OCCUPIED) {
        return false;
    }
    if (blocked && !(passableMask & flags)) {
        return false;
    }
    return true;
}

#define CAN_ENTER_CELL(cellFlags, blockedMask, passableMask)                                       \
    (!((cellFlags) & (blockedMask) & BRICKZ_CELL_OCCUPIED)                                         \
     && (!((cellFlags) & (blockedMask)) || ((cellFlags) & (passableMask))))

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

RVA(0x0002b340, 0xaa)
inline void CMapMgr::SetClipRect(const RECT* src) {
    CRect bounds(0, 0, m_width, m_height);
    RECT clip;
    if (src != NULL) {
        clip = *src;
        clip.right++;
        clip.bottom++;
    } else {
        clip = CRect(0, 0, m_width, m_height);
    }
    RECT* dst = &m_bounds;
    if (!IntersectRect(dst, &clip, &bounds)) {
        *dst = clip;
    }
    m_gridW = dst->right - dst->left;
    m_gridH = dst->bottom - dst->top;
}

inline i32 CMapMgr::InSearchBounds(i32 x, i32 y) const {
    if (static_cast<u32>(x - m_bounds.left) >= static_cast<u32>(m_gridW)) {
        return 0;
    }
    if (static_cast<u32>(y - m_bounds.top) >= static_cast<u32>(m_gridH)) {
        return 0;
    }
    return 1;
}

#endif // GRUNTZ_BRICKZ_H
