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
        (grunt)->SetGuarding(true);                                                                \
        (grunt)->SetDefenderPosition((grunt)->TilePx());                                           \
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
                    g_ButeMgr.GetInt("Grunt", "PlayerDefenderRadius", 3) + 1;                      \
                break;                                                                             \
        }                                                                                          \
        (grunt)->SetAiType(AI_DEFENDER);                                                           \
        (grunt)->SetAiState(AISTATE_SEEK);                                                         \
        (grunt)->SetArrivalCell(Coord(-1, -1));                                                    \
        (grunt)->ClearGruntActionTarget();                                                         \
        (grunt)->SetBlockedMask((grunt)->GetBlockedMask() | BLOCKED_MASK_GUARD);                   \
        SET_RECT_XY_EXTENTS((grunt)->GetSpriteObject()->m_moveRect, 0, 0, 0, 0);                   \
        (grunt)->StopGrunt(1, 1);                                                                  \
    }

#define END_GUARD(grunt)                                                                           \
    {                                                                                              \
        (grunt)->m_arrivalRerollTiming.Clear();                                                    \
        (grunt)->SetGuarding(false);                                                               \
        (grunt)->SetAiType(AI_NONE);                                                               \
        (grunt)->SetBlockedMask((grunt)->GetBlockedMask() & ~BLOCKED_MASK_GUARD);                  \
        (grunt)->StopGrunt(1, 1);                                                                  \
    }

#endif // GRUNTZ_GRUNTZ_BLOCKEDMASKPRESET_H
