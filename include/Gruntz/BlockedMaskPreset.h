#ifndef GRUNTZ_GRUNTZ_BLOCKEDMASKPRESET_H
#define GRUNTZ_GRUNTZ_BLOCKEDMASKPRESET_H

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
    BLOCKED_MASK_PLAYER =
        IDX(CELL_FLAG_SOLID | CELL_FLAG_WATER | CELL_FLAG_SINK_HAZARD | CELL_FLAG_PYRAMID_DOWN),
    BLOCKED_MASK_PLAYER_QUESTZ = BLOCKED_MASK_PLAYER | IDX(CELL_FLAG_EXIT_AREA),
    BLOCKED_MASK_BATTLEZ = BLOCKED_MASK_PLAYER | IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW),
    BLOCKED_MASK_ENEMY = BLOCKED_MASK_BATTLEZ | IDX(CELL_FLAG_SPIKES) | 0x18000000,
    BLOCKED_MASK_GUARD = IDX(CELL_FLAG_DEATH | CELL_FLAG_SPIKES | CELL_FLAG_OBJECT) | 0x18000000
GZ_ENUM_CONST_END(ArrivalFlagsPreset)

// Cells a grunt can be pushed or carried into although it would not walk there.
GZ_ENUM_CONST_BEGIN(PassableFlagsPreset)
    PASSABLE_FLAGS_INVOLUNTARY =
        IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW | CELL_FLAG_SPIKES) | 0x18000000
GZ_ENUM_CONST_END(PassableFlagsPreset)

inline void CGrunt::ResetBlockedMask() {
    if (m_aiType == AI_NONE) {
        m_blockedMask = BLOCKED_MASK_PLAYER;
    } else if (m_aiType == AI_BATTLEZ_PATH) {
        m_blockedMask = BLOCKED_MASK_BATTLEZ;
    } else {
        m_blockedMask = BLOCKED_MASK_ENEMY;
    }
}

inline void BlockQuestzExitArea(CGrunt* grunt) {
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        grunt->m_blockedMask |= IDX(CELL_FLAG_EXIT_AREA);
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
        (grunt)->m_defenderPx = (grunt)->m_tilePx;                                                 \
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
        (grunt)->m_blockedMask |= BLOCKED_MASK_GUARD;                                              \
        SET_RECT_XY_EXTENTS((grunt)->GetSpriteObject()->m_moveRect, 0, 0, 0, 0);                   \
        (grunt)->StopGrunt(1, 1);                                                                  \
    }

#define END_GUARD(grunt)                                                                           \
    {                                                                                              \
        (grunt)->m_arrivalRerollTiming.Clear();                                                    \
        (grunt)->m_guarding = false;                                                               \
        (grunt)->m_aiType = AI_NONE;                                                               \
        (grunt)->m_blockedMask &= ~BLOCKED_MASK_GUARD;                                             \
        (grunt)->StopGrunt(1, 1);                                                                  \
    }

#endif // GRUNTZ_GRUNTZ_BLOCKEDMASKPRESET_H
