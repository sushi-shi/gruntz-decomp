#ifndef GRUNTZ_GRUNTZ_ARRIVALFLAGSPRESET_H
#define GRUNTZ_GRUNTZ_ARRIVALFLAGSPRESET_H

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <RectMacros.h>

GZ_ENUM_CONST_BEGIN(ArrivalFlagsPreset)
    ARRIVAL_FLAGS_PLAYER =
        IDX(CELL_FLAG_SOLID | CELL_FLAG_WATER | CELL_FLAG_SINK_HAZARD | CELL_FLAG_PYRAMID_DOWN),
    ARRIVAL_FLAGS_PLAYER_SINGLE = ARRIVAL_FLAGS_PLAYER | IDX(CELL_FLAG_EXIT_AREA),
    ARRIVAL_FLAGS_BATTLEZ = ARRIVAL_FLAGS_PLAYER | IDX(CELL_FLAG_SPECIAL | CELL_FLAG_ARROW),
    ARRIVAL_FLAGS_ENEMY = ARRIVAL_FLAGS_BATTLEZ | IDX(CELL_FLAG_SPIKES) | 0x18000000,
    ARRIVAL_FLAGS_GUARD = IDX(CELL_FLAG_SPECIAL | CELL_FLAG_SPIKES | CELL_FLAG_OBJECT) | 0x18000000
GZ_ENUM_CONST_END(ArrivalFlagsPreset)

// Cells a grunt can be pushed or carried into although it would not walk there.
GZ_ENUM_CONST_BEGIN(PassableFlagsPreset)
    PASSABLE_FLAGS_INVOLUNTARY =
        IDX(CELL_FLAG_SPECIAL | CELL_FLAG_ARROW | CELL_FLAG_SPIKES) | 0x18000000
GZ_ENUM_CONST_END(PassableFlagsPreset)

inline void CGrunt::ResetBlockedMask() {
    if (m_aiType == AI_NONE) {
        m_arrivalFlags = ARRIVAL_FLAGS_PLAYER;
    } else if (m_aiType == AI_BATTLEZ_PATH) {
        m_arrivalFlags = ARRIVAL_FLAGS_BATTLEZ;
    } else {
        m_arrivalFlags = ARRIVAL_FLAGS_ENEMY;
    }
}

inline void BlockQuestzExitArea(CGrunt* grunt) {
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        grunt->m_arrivalFlags |= IDX(CELL_FLAG_EXIT_AREA);
    }
}

inline void CGrunt::ResetToyMovement() {
    ResetBlockedMask();
    BlockQuestzExitArea(this);
    m_passableMask = 0;
}

#define BEGIN_GUARD(grunt)                                                                         \
    {                                                                                              \
        (grunt)->m_arrivalRerollTiming.Clear();                                                    \
        (grunt)->m_guarding = true;                                                                \
        (grunt)->m_defenderPx = (grunt)->m_lastTilePx;                                             \
        PickupType kind = (grunt)->GetActivePickupType();                                          \
                                                                                                   \
        switch (kind) {                                                                            \
            case PICKUP_BOOMERANG:                                                                 \
            case PICKUP_GUNHAT:                                                                    \
            case PICKUP_NERFGUN:                                                                   \
            case PICKUP_ROCK:                                                                      \
            case PICKUP_WELDER:                                                                    \
            case PICKUP_WINGZ:                                                                     \
                (grunt)->m_defenderRadius = 1;                                                     \
                break;                                                                             \
            default:                                                                               \
                (grunt)->m_defenderRadius =                                                        \
                    g_buteMgr.GetInt("Grunt", "PlayerDefenderRadius", 3) + 1;                      \
                break;                                                                             \
        }                                                                                          \
        (grunt)->m_aiType = AI_DEFENDER;                                                           \
        (grunt)->m_aiState = AISTATE_SEEK;                                                         \
        UNSET_COORD((grunt)->m_arrivalCell);                                                       \
        (grunt)->ClearGruntActionTarget();                                                         \
        (grunt)->m_arrivalFlags |= ARRIVAL_FLAGS_GUARD;                                            \
        SET_RECT_XY_EXTENTS((grunt)->GetSpriteObject()->m_extent, 0, 0, 0, 0);                     \
        (grunt)->StopGrunt(1, 1);                                                                  \
    }

#define END_GUARD(grunt)                                                                           \
    {                                                                                              \
        (grunt)->m_arrivalRerollTiming.Clear();                                                    \
        (grunt)->m_guarding = false;                                                               \
        (grunt)->m_aiType = AI_NONE;                                                               \
        (grunt)->m_arrivalFlags &= ~ARRIVAL_FLAGS_GUARD;                                           \
        (grunt)->StopGrunt(1, 1);                                                                  \
    }

#endif // GRUNTZ_GRUNTZ_ARRIVALFLAGSPRESET_H
