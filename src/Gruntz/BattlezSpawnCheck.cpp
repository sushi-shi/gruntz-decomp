#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/UnsetCoord.h>

static inline void CancelQueuedSpawn(CGrunt* unit) {
    unit->SetBattlezTask(BZTASK_ADVANCE);
    unit->DeletePathList();
    UNSET_COORD(unit->m_arrivalCell);
    unit->SetAiState(AISTATE_SEEK);
    unit->ResetDwell();
}

RVA(0x00034c70, 0x133)
b32 CCompConAI::UpdateGauntletzGrunt(CGrunt* unit) {
    if (!unit->CoordsEmpty()) {
        return true;
    }
    if (m_mapMgr->CellFlagsAtUnchecked(unit->ArrivalCell().x, unit->ArrivalCell().y)
        & IDX(CELL_FLAG_BREAKABLE)) {
        if (static_cast<u32>(unit->GetDwell()) <= static_cast<u32>(m_targetRerouteDelay)) {
            return true;
        }
        if (unit->MoveToTile(
                unit->m_arrivalCell.x,
                unit->m_arrivalCell.y,
                0,
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKEZ),
                false,
                0
            )
            == false) {
            CancelQueuedSpawn(unit);
        } else {
            unit->ResetDwell();
        }
    } else {
        CancelQueuedSpawn(unit);
    }
    return true;
}
