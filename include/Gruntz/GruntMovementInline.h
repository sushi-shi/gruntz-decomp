#ifndef GRUNTZ_GRUNTMOVEMENTINLINE_H
#define GRUNTZ_GRUNTMOVEMENTINLINE_H

#include <Gruntz/CoordPool.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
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

inline CGrunt* FindAssignedEnemy(CGruntMgr* mgr, CGrunt* unit) {
    return mgr->UnitAt(unit->ArrivalCell().m_x, unit->ArrivalCell().m_y);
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

#endif // GRUNTZ_GRUNTMOVEMENTINLINE_H
