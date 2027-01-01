#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WorldMgr.h>
#include <Gruntz/WwdGrid.h>
#include <RectMacros.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Object.h>
#include <Wwd/MoveFlags.h>
#include <Wwd/MoveMode.h>
#include <Wwd/ObjectActivationGrid.h>
#include <Wwd/WwdSpatialMgr.h>

RVA(0x00167130, 0x83)
i32 CWorldMgr::ApplyMove(CDynamic* target, i32 destX, i32 destY, i32 moveFlags) {
    i32 result = 0;
    i32 prevX = target->GetScreenX();
    i32 prevY = target->GetScreenY();
    MoveMode moveMode = target->GetMoveMode();

    switch (moveMode) {
        case MOVE_GROUNDED:
        case MOVE_GROUNDED_2:
            result = MoveAxisAligned(target, destX, destY, moveFlags);
            break;
        case MOVE_DIRECT:
            target->SetScreenX(destX);
            target->SetScreenY(destY);
            break;
    }

    if (result & IDX(MOVE_RESULT_AXIS_BLOCKED)) {
        result |= IDX(MOVE_RESULT_TILE_COLLISION);
    }
    u32 objectFlags = target->m_flags;
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_TOUCHED_DEATH_TILE)) {
        result |= IDX(MOVE_RESULT_DEATH_TILE);
    }
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER)) {
        result |= IDX(MOVE_RESULT_ON_CARRIER);
    }
    if (target->GetScreenX() == prevX && target->GetScreenY() == prevY) {
        result |= IDX(MOVE_RESULT_NO_POSITION_CHANGE);
    }
    return result;
}

RVA(0x001671c0, 0x97)
i32 CWorldMgr::MoveAxisAligned(CDynamic* t, i32 x, i32 y, i32 flags) {
    i32 result = 0;
    i32 curX = t->GetScreenX();
    if (x > curX) {
        result = MoveStepXHi(t, x, y, &x, flags);
    } else if (x < curX) {
        result = MoveStepXLo(t, x, y, &x, flags);
    }
    i32 curY = t->GetScreenY();
    if (y > curY) {
        result |= MoveStepYHi(t, x, y, &y, flags);
    } else if (y < curY) {
        result |= MoveStepYLo(t, x, y, &y, flags);
    }
    t->SetScreenX(x);
    t->SetScreenY(y);
    return result;
}

RVA(0x00167260, 0x1ef)
i32 CWorldMgr::MoveStepXHi(CDynamic* t, i32 x, i32 y, i32* px, i32 flags) {
    i32 xEnd = x + t->m_moveRect.right;
    i32 yHi = t->m_moveRect.bottom + y;
    i32 state = 0;
    i32 yLo = t->m_moveRect.top + y;
    while (yLo <= yHi) {
        TileCollisionKind result = GetTileAttribute(xEnd, yLo);
        if (result == TILEKIND_GROUND && t->HasFlags(WWD_GAME_OBJECT_FLAG_GROUND_IS_PASSABLE)) {
            result = TILEKIND_CLEAR;
        }
        if (result == TILEKIND_SOLID || result == TILEKIND_GROUND) {
            state |= IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_RIGHT);
            // Retail bug: the last row that is blocked decides and not the one with the nearest
            // wall, so the object can end up inside the wall of an earlier row.
            x = ResolveRightX(t, xEnd, yLo);
            if (x == t->GetScreenX()) {
                *px = t->GetScreenX();
                return state;
            }
        }
        if (yLo == yHi) {
            yLo++;
        } else {
            yLo += t->m_moveResY;
            yLo = min(yHi, yLo);
        }
    }
    if (BroadPhase(t, x, y)) {
        *px = t->GetScreenX();
        return state | IDX(MOVE_RESULT_OBJECT_COLLISION | MOVE_RESULT_OBJECT_RIGHT);
    }
    *px = x;
    return state;
}

RVA(0x00167450, 0x1ef)
i32 CWorldMgr::MoveStepXLo(CDynamic* t, i32 x, i32 y, i32* px, i32 flags) {
    i32 xEnd = x + t->m_moveRect.left;
    i32 yHi = t->m_moveRect.bottom + y;
    i32 state = 0;
    i32 yLo = t->m_moveRect.top + y;
    while (yLo <= yHi) {
        TileCollisionKind result = GetTileAttribute(xEnd, yLo);
        if (result == TILEKIND_GROUND && t->HasFlags(WWD_GAME_OBJECT_FLAG_GROUND_IS_PASSABLE)) {
            result = TILEKIND_CLEAR;
        }
        if (result == TILEKIND_SOLID || result == TILEKIND_GROUND) {
            state |= IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_LEFT);
            // Retail bug: as in MoveStepXHi, the last blocked row decides and not the one with the
            // nearest wall.
            x = ResolveLeftX(t, xEnd, yLo);
            if (x == t->GetScreenX()) {
                *px = t->GetScreenX();
                return state;
            }
        }
        if (yLo == yHi) {
            yLo++;
        } else {
            yLo += t->m_moveResY;
            yLo = min(yHi, yLo);
        }
    }
    if (BroadPhase(t, x, y)) {
        *px = t->GetScreenX();
        return state | IDX(MOVE_RESULT_OBJECT_COLLISION | MOVE_RESULT_OBJECT_LEFT);
    }
    *px = x;
    return state;
}

RVA(0x00167640, 0x1eb)
i32 CWorldMgr::MoveStepYHi(CDynamic* t, i32 x, i32 y, i32* py, i32 flags) {
    i32 colHi = t->m_moveRect.right + x;
    i32 fixedY = y + t->m_moveRect.bottom;
    i32 state = 0;
    i32 col = t->m_moveRect.left + x;
    while (col <= colHi) {
        TileCollisionKind result = GetTileAttribute(col, fixedY);
        if (result == TILEKIND_GROUND && t->HasFlags(WWD_GAME_OBJECT_FLAG_GROUND_IS_PASSABLE)) {
            result = TILEKIND_CLEAR;
        }
        if (result == TILEKIND_SOLID || result == TILEKIND_GROUND) {
            state |= IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_BOTTOM);
            // Retail bug: as in MoveStepXHi, the last blocked column decides and not the one with
            // the nearest wall.
            y = ResolveBottomY(t, col, fixedY);
            if (y == t->GetScreenY()) {
                *py = t->GetScreenY();
                return state;
            }
        }
        if (col == colHi) {
            col++;
        } else {
            col += t->m_moveResX;
            col = min(colHi, col);
        }
    }
    if (BroadPhase(t, x, y)) {
        *py = t->GetScreenY();
        return state | IDX(MOVE_RESULT_OBJECT_COLLISION | MOVE_RESULT_OBJECT_BOTTOM);
    }
    *py = y;
    return state;
}

RVA(0x00167830, 0x1eb)
i32 CWorldMgr::MoveStepYLo(CDynamic* t, i32 x, i32 y, i32* py, i32 flags) {
    i32 colHi = t->m_moveRect.right + x;
    i32 fixedY = y + t->m_moveRect.top;
    i32 state = 0;
    i32 col = t->m_moveRect.left + x;
    while (col <= colHi) {
        TileCollisionKind result = GetTileAttribute(col, fixedY);
        if (result == TILEKIND_GROUND && t->HasFlags(WWD_GAME_OBJECT_FLAG_GROUND_IS_PASSABLE)) {
            result = TILEKIND_CLEAR;
        }
        if (result == TILEKIND_SOLID || result == TILEKIND_GROUND) {
            state |= IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_TOP);
            // Retail bug: as in MoveStepXHi, the last blocked column decides and not the one with
            // the nearest wall.
            y = ResolveTopY(t, col, fixedY);
            if (y == t->GetScreenY()) {
                *py = t->GetScreenY();
                return state;
            }
        }
        if (col == colHi) {
            col++;
        } else {
            col += t->m_moveResX;
            col = min(colHi, col);
        }
    }
    if (BroadPhase(t, x, y)) {
        *py = t->GetScreenY();
        return state | IDX(MOVE_RESULT_OBJECT_COLLISION | MOVE_RESULT_OBJECT_TOP);
    }
    *py = y;
    return state;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00167a20, 0x11b)
i32 CWorldMgr::ResolveRightX(CDynamic* t, i32 x, i32 y) {
    i32 limit = t->GetScreenX() + t->m_moveRect.right;
    for (x--; x > limit; x--) {
        TileCollisionKind result = GetTileAttribute(x, y);
        if (result == TILEKIND_CLEAR) {
            return x - t->m_moveRect.right;
        }
    }
    return t->GetScreenX();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00167b40, 0x11b)
i32 CWorldMgr::ResolveLeftX(CDynamic* t, i32 x, i32 y) {
    i32 limit = t->GetScreenX() + t->m_moveRect.left;
    for (x++; x < limit; x++) {
        TileCollisionKind result = GetTileAttribute(x, y);
        if (result == TILEKIND_CLEAR) {
            return x - t->m_moveRect.left;
        }
    }
    return t->GetScreenX();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00167c60, 0x11b)
i32 CWorldMgr::ResolveBottomY(CDynamic* t, i32 x, i32 y) {
    i32 limit = t->GetScreenY() + t->m_moveRect.bottom;
    for (y--; y > limit; y--) {
        TileCollisionKind result = GetTileAttribute(x, y);
        if (result == TILEKIND_CLEAR) {
            return y - t->m_moveRect.bottom;
        }
    }
    return t->GetScreenY();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00167d80, 0x11b)
i32 CWorldMgr::ResolveTopY(CDynamic* t, i32 x, i32 y) {
    i32 limit = t->GetScreenY() + t->m_moveRect.top;
    for (y++; y < limit; y++) {
        TileCollisionKind result = GetTileAttribute(x, y);
        if (result == TILEKIND_CLEAR) {
            return y - t->m_moveRect.top;
        }
    }
    return t->GetScreenY();
}

// @early-stop
RVA(0x00167ea0, 0x1b9)
b32 CWorldMgr::BroadPhase(CDynamic* t, i32 candX, i32 candY) {
    if (!t->HasFlags(WWD_GAME_OBJECT_FLAG_COLLIDE_WITH_OBJECTS)) {
        return false;
    }
    CDynamicMgr* children = GetWorld()->GetDynamicMgr();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = children->GetNextObject(pos);
        if (obj != t && obj->HasFlags(WWD_GAME_OBJECT_FLAG_COLLIDE_WITH_OBJECTS) && t->BumpBits(obj)
            && t->HasMoveRect() && obj->HasMoveRect()) {
            RECT bounds;
            if (!t->MoveRectsOverlapAt(t->m_screenX, t->m_screenY, obj, bounds)) {
                if (t->MoveRectsOverlapAt(candX, candY, obj, bounds)) {
                    b32 stopped;
                    if (t->m_bumpLogic != NULL) {
                        stopped = t->NotifyBump(obj);
                    } else {
                        stopped = true;
                    }
                    if (stopped) {
                        // Retail bug: it is obj's turn, but its mask is not asked. The mask of t is
                        // tested once more, and that is set already.
                        if (t->BumpBits(obj) && obj->m_bumpLogic != NULL) {
                            obj->NotifyBump(t);
                        }
                        return true;
                    }
                }
            }
        }
    }
    return false;
}
