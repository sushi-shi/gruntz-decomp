#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>

static inline void CancelQueuedSpawn(CGrunt* unit) {
    unit->SetBattlezTask(BZTASK_ADVANCE);
    unit->RecycleCoords();
    UNSET_COORD(unit->m_arrivalCell);
    unit->SetAiState(AISTATE_SEEK);
    unit->ResetDwell();
}

RVA(0x00034c70, 0x133)
b32 CBattlezAiController::CheckQueuedSpawnTile(CGrunt* unit) {
    if (!unit->CoordsEmpty()) {
        return true;
    }
    if (m_tileGrid->CellFlagsAtUnchecked(unit->ArrivalCell().m_x, unit->ArrivalCell().m_y)
        & IDX(CELL_FLAG_BREAKABLE)) {
        if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_targetRerouteDelay)) {
            return true;
        }
        if (unit->MoveToTile(
                unit->m_arrivalCell.m_x,
                unit->m_arrivalCell.m_y,
                0,
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                0,
                0
            )
            == 0) {
            CancelQueuedSpawn(unit);
        } else {
            unit->ResetDwell();
        }
    } else {
        CancelQueuedSpawn(unit);
    }
    return true;
}
