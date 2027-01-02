#ifndef GRUNTZ_GRUNTMOVEMENTINLINE_H
#define GRUNTZ_GRUNTMOVEMENTINLINE_H

#include <Gruntz/CoordPool.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/AnimationEventCode.h>

#include <math.h>
#include <stdlib.h>

inline i32 IsGruntAtSavedScreenPos(CGrunt* grunt) {
    return grunt->GetSpriteObject()->m_screenX == grunt->m_tilePx.x
           && grunt->GetSpriteObject()->m_screenY == grunt->m_tilePx.y;
}

inline CGrunt* FindAssignedEnemy(CGruntMgr* mgr, CGrunt* unit) {
    return mgr->UnitAt(unit->ArrivalCell().x, unit->ArrivalCell().y);
}

#define RESUME_GRUNT_BATTLEZ_ADVANCE(grunt)                                                        \
    do {                                                                                           \
        (grunt)->SetArrivalCell(CPoint(COORD_NONE, COORD_NONE));                                   \
        (grunt)->SetAiState(AISTATE_SEEK);                                                         \
        (grunt)->SetBattlezTask(BZTASK_ADVANCE);                                                   \
        (grunt)->SetDefenderPosition(CPoint(COORD_NONE, COORD_NONE));                              \
        (grunt)->DeletePathList();                                                                 \
    } while (0)

#define BACK_OFF_FROM_ARRIVAL_CELL()                                                               \
    do {                                                                                           \
        CPoint tile;                                                                               \
        tile.x = GetCurLocation().x - m_arrivalCell.x + GetCurLocation().x;                        \
        tile.y = GetCurLocation().y - m_arrivalCell.y + GetCurLocation().y;                        \
        MoveToTile(tile, 0, m_blockedMask, 1, 0);                                                  \
    } while (0)

inline CPoint ScreenTile(CPoint pos) {
    ScreenTile(&pos);
    return pos;
}

inline CPoint ScreenTile(CDynamic* object) {
    CPoint out(object->m_screenX, object->m_screenY);
    ScreenTile(&out);
    return out;
}

inline CPoint ScreenTile(CGrunt* unit) {
    i32 x = unit->m_object->m_screenX;
    i32 y = unit->m_object->m_screenY;
    CPoint out(x, y);
    ScreenTile(&out);
    return out;
}

#endif // GRUNTZ_GRUNTMOVEMENTINLINE_H
