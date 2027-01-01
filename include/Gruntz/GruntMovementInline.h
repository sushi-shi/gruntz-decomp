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
    return grunt->GetSpriteObject()->m_screenX == grunt->m_tilePx.m_x
           && grunt->GetSpriteObject()->m_screenY == grunt->m_tilePx.m_y;
}

RVA(0x00029a80, 0x29)
inline b32 CGrunt::IsAtSavedScreenPos() {
    return m_object->m_screenX == m_tilePx.m_x && m_object->m_screenY == m_tilePx.m_y;
}

inline void CGrunt::CancelToolAnimationEffects() {
    m_gruntMgr->GruntUsingItem(
        GetPlayerIndex(),
        GetUnitIndex(),
        m_toolTargetTile.x,
        m_toolTargetTile.y,
        m_activePickupType,
        ANIM_EVENT_NO_ANIMATION
    );
}

inline void CGrunt::UnregisterFromBoard(i32 exitedLevel) {
    if (IsUnregisteredFromBoard() == false) {
        m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), exitedLevel);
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
        SetFinalDestination(target->m_tilePx, 0, m_blockedMask, 1, 0);
        ResetDwell();
    }
}

#define RESUME_GRUNT_BATTLEZ_ADVANCE(grunt)                                                        \
    do {                                                                                           \
        (grunt)->SetArrivalCell(Coord(-1, -1));                                                    \
        (grunt)->SetAiState(AISTATE_SEEK);                                                         \
        (grunt)->SetBattlezTask(BZTASK_ADVANCE);                                                   \
        (grunt)->SetDefenderPosition(Coord(-1, -1));                                               \
        (grunt)->DeletePathList();                                                                 \
    } while (0)

#define BACK_OFF_FROM_ARRIVAL_CELL()                                                               \
    do {                                                                                           \
        i32 gx = GetCurLocation().m_x - m_arrivalCell.m_x + GetCurLocation().m_x;                  \
        i32 gy = GetCurLocation().m_y - m_arrivalCell.m_y + GetCurLocation().m_y;                  \
        MoveToTile(gx, gy, 0, m_blockedMask, 1, 0);                                                \
    } while (0)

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
    return m_object->GetScreenX() >> TILE_SHIFT_PX;
}

inline i32 CGrunt::GetScreenTileY() const {
    return m_object->GetScreenY() >> TILE_SHIFT_PX;
}

inline i32 CGrunt::GetSquaredTileDistance(CGrunt* other) {
    Coord from = GetCurLocation();
    Coord to = other->GetCurLocation();
    i32 dx = abs(to.m_x - from.m_x);
    i32 dy = abs(to.m_y - from.m_y);
    return dx * dx + dy * dy;
}

inline void CGrunt::SetBusyAndDeselect() {
    m_busy = true;
    m_gruntMgr->DeselectGrunt(GetPlayerIndex(), GetUnitIndex(), 1);
}

#endif // GRUNTZ_GRUNTMOVEMENTINLINE_H
