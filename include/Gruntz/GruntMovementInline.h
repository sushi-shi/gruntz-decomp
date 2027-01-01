#ifndef GRUNTZ_GRUNTMOVEMENTINLINE_H
#define GRUNTZ_GRUNTMOVEMENTINLINE_H

#include <Gruntz/CoordPool.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordInline.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/VoiceGroupId.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/AnimationEventCode.h>

#include <math.h>
#include <stdlib.h>

inline i32 IsGruntAtSavedScreenPos(CGrunt* grunt) {
    return grunt->GetSpriteObject()->m_screenX == grunt->m_lastTilePx.m_x
           && grunt->GetSpriteObject()->m_screenY == grunt->m_lastTilePx.m_y;
}

inline void CGrunt::CancelToolAnimationEffects() {
    m_triggerMgr->GruntUsingItem(
        GetPlayerIndex(),
        GetUnitIndex(),
        m_toolTargetTile.m_x,
        m_toolTargetTile.m_y,
        m_activePickupType,
        ANIM_EVENT_NO_ANIMATION
    );
}

inline void CGrunt::UnregisterFromBoard(i32 exitedLevel) {
    if (IsUnregisteredFromBoard() == false) {
        m_triggerMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), exitedLevel);
    }
}

inline void CGrunt::SetAttackTargetIdentity(i32 playerIndex, i32 unitIndex) {
    m_attackTarget = Coord(playerIndex, unitIndex);
}

inline CGrunt* FindAssignedEnemy(CGruntMgr* mgr, CGrunt* unit) {
    return mgr->UnitAt(unit->ArrivalCell().m_x, unit->ArrivalCell().m_y);
}

inline void CGrunt::SetAiAttackTarget(CGrunt* target) {
    SetArrivalCell(Coord(target->GetPlayerIndex(), target->GetUnitIndex()));
    SetAiState(AISTATE_ATTACK);
    ResetDwell();
}

inline void CGrunt::ResetToSeek() {
    SetAiState(AISTATE_SEEK);
    UNSET_COORD(m_arrivalCell);
}

inline void CGrunt::RepathToward(CGrunt* target) {
    if (static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
        MoveTo(target->m_lastTilePx.m_x, target->m_lastTilePx.m_y, 0, m_arrivalFlags, 1, 0);
        ResetDwell();
    }
}

#define RESUME_GRUNT_BATTLEZ_ADVANCE(grunt)                                                        \
    do {                                                                                           \
        (grunt)->SetArrivalCell(Coord(-1, -1));                                                    \
        (grunt)->SetAiState(AISTATE_SEEK);                                                         \
        (grunt)->SetBattlezTask(BZTASK_ADVANCE);                                                   \
        (grunt)->SetDefenderPosition(Coord(-1, -1));                                               \
        (grunt)->RecycleCoords();                                                                  \
    } while (0)

#define MIRROR_GRUNT_ACROSS_ARRIVAL()                                                              \
    do {                                                                                           \
        i32 gx = GetScreenTile().m_x - m_arrivalCell.m_x + GetScreenTile().m_x;                    \
        i32 gy = GetScreenTile().m_y - m_arrivalCell.m_y + GetScreenTile().m_y;                    \
        MoveToTile(gx, gy, 0, m_arrivalFlags, 1, 0);                                               \
    } while (0)

inline void ScreenTile(Coord* pos) {
    pos->m_x >>= TILE_SHIFT_PX;
    pos->m_y >>= TILE_SHIFT_PX;
}

inline Coord ScreenTile(Coord pos) {
    ScreenTile(&pos);
    return pos;
}

inline Coord ScreenTile(CDynamic* object) {
    Coord out(object->m_screenX, object->m_screenY);
    ScreenTile(&out);
    return out;
}

inline Coord ScreenTile(CGrunt* unit) {
    CDynamic* object = unit->GetSpriteObject();
    Coord out(object->m_screenX, object->m_screenY);
    ScreenTile(&out);
    return out;
}

inline i32 CGrunt::GetScreenTileX() const {
    return m_object->m_screenX >> TILE_SHIFT_PX;
}

inline i32 CGrunt::GetScreenTileY() const {
    return m_object->m_screenY >> TILE_SHIFT_PX;
}

inline b32 CGrunt::MoveToGrunt(CGrunt* enemy, b32 clearEndpointFlags, i32 extraPassableMask) {
    Coord targetTile = enemy->GetScreenPos();
    targetTile.m_x >>= TILE_SHIFT_PX;
    targetTile.m_y >>= TILE_SHIFT_PX;
    if (MoveToTile(
            targetTile.m_x,
            targetTile.m_y,
            0,
            GetArrivalFlags(),
            clearEndpointFlags,
            extraPassableMask
        )) {
        return true;
    }
    return false;
}

inline b32 CGrunt::MoveToGrunt(
    CGrunt* target,
    i32 arrivalAction,
    i32 blockedMask,
    b32 clearEndpointFlags,
    i32 extraPassableMask
) {
    Coord tile = target->GetScreenPos();
    tile.m_x >>= TILE_SHIFT_PX;
    tile.m_y >>= TILE_SHIFT_PX;
    if (MoveToTile(
            tile.m_x,
            tile.m_y,
            arrivalAction,
            blockedMask,
            clearEndpointFlags,
            extraPassableMask
        )) {
        return true;
    }
    return false;
}

inline i32 CGrunt::GetTileDistance(CGrunt* other) {
    Coord from = GetScreenTile();
    Coord to = other->GetScreenTile();
    i32 dx = abs(to.m_x - from.m_x);
    i32 dy = abs(to.m_y - from.m_y);
    return static_cast<i32>(sqrt(static_cast<double>(SquaredDistance(dx, dy))));
}

inline void CGrunt::SetBusyAndDeselect() {
    m_busy = true;
    m_triggerMgr->DeselectGrunt(GetPlayerIndex(), GetUnitIndex(), 1);
}

#endif // GRUNTZ_GRUNTMOVEMENTINLINE_H
