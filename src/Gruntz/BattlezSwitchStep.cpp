#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>

// @early-stop
RVA(0x00035f10, 0x155)
b32 CCompConAI::RerouteSwitchSeeker(CGrunt* grunt) {
    if (static_cast<u32>(grunt->GetDwell()) <= static_cast<u32>(m_inactiveTargetRerouteDelay)) {
        return true;
    }
    i32 targetPlayerIndex = grunt->GetBattlezTargetPlayerIndex();
    b32 targetUnavailable = false;
    if (targetPlayerIndex != IDX(PLAYER_SLOT_NONE)) {
        CPlayerSlot* targetPlayer = &m_game->GetPlayer(targetPlayerIndex);
        if (targetPlayer->IsEliminated()) {
            targetUnavailable = true;
        } else if (!targetPlayer->IsActive()) {
            targetUnavailable = true;
        }
    }
    if (!targetUnavailable) {
        return true;
    }

    CRect box(
        grunt->GetCurLocation().x - 1,
        grunt->GetCurLocation().y - 1,
        grunt->GetCurLocation().x + 2,
        grunt->GetCurLocation().y + 2
    );
    for (i32 row = box.top; row < box.bottom; row++) {
        for (i32 col = box.left; col < box.right; col++) {
            CPoint tile = grunt->GetCurLocation();
            if ((col != tile.x || row != tile.y) && m_mapMgr->IsValidTile(col, row)) {
                i32 flags = m_mapMgr->CellFlagsAt(col, row);
                if ((flags & BLOCKED_MASK_TERRAIN) == 0 && (flags & IDX(CELL_FLAG_DEATH)) == 0) {
                    grunt->MoveToTile(
                        col,
                        row,
                        0,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKEZ),
                        false,
                        0
                    );
                    grunt->ResetDwell();
                    return true;
                }
            }
        }
    }
    return true;
}
