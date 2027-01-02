#ifndef GRUNTZ_BRICKZ_H
#define GRUNTZ_BRICKZ_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BrickzNeighborMacros.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/TileCollisionKind.h>
#include <Ints.h>
#include <Wap/Wap.h>
#include <Wwd/WorldMgr.h>

#include <string.h>

class CStatsMgr;
struct tagRECT;
struct PATHNODE;

struct ClosedNode {
    PATHNODE* m_pathNode;
    ClosedNode* m_prev;
    ClosedNode* m_next;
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
    ClosedNode* m_closedNode;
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

inline ClosedNode* CClosedList::Pop() {
    ClosedNode* node = m_freeList;
    ClosedNode* next = node->m_next;
    if (next == NULL) {
        return NULL;
    }
    m_freeList = next;
    next->m_prev = NULL;
    return node;
}

inline void CClosedList::Push(ClosedNode* node) {
    node->m_next = m_freeList;
    node->m_prev = NULL;
    m_freeList->m_prev = node;
    m_freeList = node;
}

GZ_ENUM_CONST_BEGIN(MapCellMask)
    BLOCKED_MASK_TERRAIN =
        IDX(CELL_FLAG_SOLID | CELL_FLAG_PYRAMID_OR_BRIDGE | CELL_FLAG_EXIT_AREA
            | CELL_FLAG_BREAKABLE | CELL_FLAG_WATER | CELL_FLAG_WATER_EDGE)
GZ_ENUM_CONST_END(MapCellMask)

GZ_ENUM_CONST_BEGIN(BrickStackRandomization)
    BRICK_COLOR_ROLL_PERCENT_MAX = 100,
    BRICK_TWO_STACK_TOP_PERCENT = 50,
    BRICK_THREE_STACK_LAYER_ROLL_MAX = 600,
    BRICK_THREE_STACK_LOW_ROLL_MAX = 200,
    BRICK_THREE_STACK_MIDDLE_ROLL_MAX = 400
GZ_ENUM_CONST_END(BrickStackRandomization)

struct MapCell {
    i32 m_flags;
    i32 m_occupantId;
    i32 m_objectId;
    i32 m_tileId;
    TileCollisionKind m_tileKind;
    i32 m_openCount;
    ClosedNode* m_closedHead;
};

inline TileCollisionKind CMapMgr::CellTypeAt(i32 x, i32 y) const {
    return m_rows[y][x].m_tileKind;
}

inline i32 CMapMgr::TileIdAt(u32 x, u32 y) const {
    if (x < m_width && y < m_height) {
        return m_rows[y][x].m_tileId;
    }
    return 0;
}

inline b32 CMapMgr::IsClaimCandidate(i32 x, i32 y) const {
    const MapCell& cell = m_rows[y][x];
    return !(cell.m_flags & IDX(CELL_FLAG_CLAIM_VISITED))
           && ((cell.m_flags & IDX(CELL_FLAG_BRICKZ | CELL_FLAG_BRICK_PAD))
               || cell.m_tileKind == TILEKIND_BRICKZ_POST);
}

inline MapCell& CMapMgr::CellAtUnchecked(i32 x, i32 y) {
    return m_rows[y][x];
}

inline MapCell CMapMgr::CellAt(i32 x, i32 y) {
    if (static_cast<u32>(x) < m_width && static_cast<u32>(y) < m_height) {
        return m_rows[y][x];
    }
    MapCell cell;
    // Retail bug: this sets every byte to one, not the flags to CELL_FLAG_SOLID, so a tile outside
    // the map counts as solid, water, mound and time bomb at once. CellFlagsAt gives
    // only CELL_FLAG_SOLID there.
    memset(&cell, 1, sizeof(cell));
    return cell;
}

RVA(0x00077790, 0x4f0)
inline void CMapMgr::ComputeCellFlags(i32 x, i32 y, i32 tileId) {

    MapCell* cell = &m_rows[y][x];
    TileCollisionKind typeCode = m_world->m_level->LookupTile(x, y);

    i32 oldFlags = cell->m_flags;
    i32 edgeBit = oldFlags & IDX(CELL_FLAG_OCCUPIED);
    i32 keep =
        oldFlags
        & IDX(
            CELL_FLAG_OBJECT | CELL_FLAG_GUARDPOINT_PLAYER0 | CELL_FLAG_GUARDPOINT_PLAYER1
            | CELL_FLAG_GUARDPOINT_PLAYER2 | CELL_FLAG_GUARDPOINT_PLAYER3 | CELL_FLAG_TIME_BOMB
            | CELL_FLAG_TOOBSPIKEZ | CELL_FLAG_STATIC_HAZARD | CELL_FLAG_ROLLINGBALL
        );

    // Separate case bodies preserve the full tile dispatch table in VC5.
    switch (typeCode) {
        case TILEKIND_SOLID:
            cell->m_flags = IDX(CELL_FLAG_SOLID);
            break;
        case TILEKIND_WATER:
            cell->m_flags = IDX(CELL_FLAG_WATER);
            break;
        case TILEKIND_TOGGLEWATERBRIDGE_DOWN:
            cell->m_flags = IDX(CELL_FLAG_WATER | CELL_FLAG_TOGGLE_BRIDGE);
            break;
        case TILEKIND_WATER_EDGE:
            cell->m_flags = IDX(CELL_FLAG_WATER_EDGE);
            break;
        case TILEKIND_CHECKPOINTPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_WHITEPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_ORANGEPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_BLACKPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_GREENPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_REDPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_PURPLEPYRAMID_UP:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_PYRAMID_UP | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_ROCK_A:
            cell->m_flags = IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE);
            break;
        case TILEKIND_ROCK_B:
            cell->m_flags = IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE);
            break;
        case TILEKIND_GIANT_ROCK:
            cell->m_flags = IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE);
            break;
        case TILEKIND_BRICKZ_1_HIGH:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE
                    | CELL_FLAG_BRICKZ);
            break;
        case TILEKIND_BRICKZ_2_HIGH:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE
                    | CELL_FLAG_BRICKZ);
            break;
        case TILEKIND_BRICKZ_3_HIGH:
            cell->m_flags =
                IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID | CELL_FLAG_BREAKABLE
                    | CELL_FLAG_BRICKZ);
            break;
        case TILEKIND_BRICK_PAD:
            cell->m_flags = IDX(CELL_FLAG_BRICK_PAD);
            break;
        case TILEKIND_BRICKZ_POST:
            cell->m_flags = IDX(CELL_FLAG_NO_DIAGONAL | CELL_FLAG_SOLID);
            break;
        case TILEKIND_WATERBRIDGE_DOWN:
            cell->m_flags = IDX(CELL_FLAG_WATER | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_DEATHBRIDGE_DOWN:
            cell->m_flags = IDX(CELL_FLAG_DEATH | CELL_FLAG_PYRAMID_OR_BRIDGE);
            break;
        case TILEKIND_DEATH:
            cell->m_flags = IDX(CELL_FLAG_DEATH);
            break;
        case TILEKIND_HOLE:
            cell->m_flags = IDX(CELL_FLAG_HOLE | CELL_FLAG_DEATH);
            break;
        case TILEKIND_MOUND:
            cell->m_flags = IDX(CELL_FLAG_MOUND);
            break;
        case TILEKIND_TOGGLEDEATHBRIDGE_DOWN:
            cell->m_flags = IDX(CELL_FLAG_DEATH | CELL_FLAG_TOGGLE_BRIDGE);
            break;
        case TILEKIND_TOGGLE_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_TOGGLE_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_HOLD_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_HOLD_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_MULTI_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_MULTI_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_ONCE_ONLY_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_ONCE_ONLY_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_EXCLUSIVE_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_EXCLUSIVE_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SECRET_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_SECRET_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_TIME_SWITCH:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_TIME_SWITCH_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_CHECKPOINT:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_CHECKPOINT_DOWN:
            cell->m_flags = IDX(CELL_FLAG_SWITCH);
            break;
        case TILEKIND_ARROW_UP:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_DOWN:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_LEFT:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_RIGHT:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_TWO_DIRECTIONAL_ARROW_UP:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_TWO_DIRECTIONAL_ARROW_DOWN:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_TWO_DIRECTIONAL_ARROW_LEFT:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_TWO_DIRECTIONAL_ARROW_RIGHT:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_ARROW_ANY_DIRECTION:
            cell->m_flags = IDX(CELL_FLAG_ARROW);
            break;
        case TILEKIND_SPIKEZ:
            cell->m_flags = IDX(CELL_FLAG_SPIKEZ);
            break;
        default:
            cell->m_flags = (tileId == s_tileInvisible) ? IDX(CELL_FLAG_DEATH) : 0;
            break;
    }
    if (edgeBit != 0) {
        cell->m_flags |= IDX(CELL_FLAG_OCCUPIED);
    }
    cell->m_flags |= keep;
    cell->m_tileId = tileId;
    cell->m_tileKind = typeCode;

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
            MapCell* nc = &m_rows[r][c];
            nc->m_flags &= ~IDX(CELL_FLAG_WATER_CROSSING);
            if ((nc->m_flags & IDX(CELL_FLAG_WATER)) == 0) {
                continue;
            }
            DECLARE_CELL_NEIGHBORS(nc, c, r)
            if (CELL_NEIGHBORS_OPEN(up, down)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            } else if (CELL_NEIGHBORS_OPEN(right, left)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            } else if (CELL_NEIGHBORS_OPEN(ur, dl)) {
                nc->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
            } else if (CELL_NEIGHBORS_OPEN(ul, dr)) {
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
    if (blocked & IDX(CELL_FLAG_OCCUPIED)) {
        return false;
    }
    if (blocked && !(passableMask & flags)) {
        return false;
    }
    return true;
}

#define CAN_ENTER_CELL(cellFlags, blockedMask, passableMask)                                       \
    (!((cellFlags) & (blockedMask) & IDX(CELL_FLAG_OCCUPIED))                                      \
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
    MapCell** rows = m_rows;
    MapCell* target = &rows[targetY][targetX];
    if (!CAN_ENTER_CELL(target->m_flags, blockedMask, passableMask)) {
        return false;
    }
    MapCell* source = &rows[sourceY][sourceX];
    i32 dx = targetX - sourceX;
    i32 dy = targetY - sourceY;
    if (dx != 0 && dy != 0) {
        if (dx > 0 && dy > 0) {
            MapCell* sourceRow = source + m_width;
            MapCell* targetRow = target - m_width;
            if (((source + 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (sourceRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || ((target - 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (targetRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))) {
                return false;
            }
        } else if (dx < 0 && dy > 0) {
            MapCell* sourceRow = source + m_width;
            MapCell* targetRow = target - m_width;
            if (((source - 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (sourceRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || ((target + 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (targetRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))) {
                return false;
            }
        } else if (dx > 0 && dy < 0) {
            MapCell* sourceRow = source - m_width;
            MapCell* targetRow = target + m_width;
            if (((source + 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (sourceRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || ((target - 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (targetRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))) {
                return false;
            }
        } else if (dx < 0 && dy < 0) {
            MapCell* sourceRow = source - m_width;
            MapCell* targetRow = target + m_width;
            if (((source - 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (sourceRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || ((target + 1)->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))
                || (targetRow->m_flags & IDX(CELL_FLAG_NO_DIAGONAL))) {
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

inline b32 CMapMgr::InSearchBounds(i32 x, i32 y) const {
    if (static_cast<u32>(x - m_bounds.left) >= static_cast<u32>(m_gridW)) {
        return false;
    }
    if (static_cast<u32>(y - m_bounds.top) >= static_cast<u32>(m_gridH)) {
        return false;
    }
    return true;
}

#endif // GRUNTZ_BRICKZ_H
