#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Ints.h>
#include <Wap32/TileGeometry.h>

RVA(0x00035f10, 0x155)
b32 CBattlezAiController::RerouteSwitchSeeker(CGrunt* grunt) {
    if (static_cast<u32>(grunt->GetDwell()) <= static_cast<u32>(m_inactiveTargetRerouteDelay)) {
        return true;
    }
    i32 targetPlayerIndex = grunt->GetBattlezTargetPlayerIndex();
    b32 targetUnavailable = false;
    if (targetPlayerIndex != -1) {
        GruntzPlayer* targetPlayer = &m_game->GetPlayer(targetPlayerIndex);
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
        ScreenTile(grunt).m_x - 1,
        ScreenTile(grunt).m_y - 1,
        ScreenTile(grunt).m_x + 2,
        ScreenTile(grunt).m_y + 2
    );
    for (i32 row = box.top; row < box.bottom; row++) {
        for (i32 col = box.left; col < box.right; col++) {
            Coord tile = ScreenTile(grunt);
            if ((col != tile.m_x || row != tile.m_y)
                && static_cast<u32>(col) < m_tileGrid->GetWidth()
                && static_cast<u32>(row) < m_tileGrid->GetHeight()) {
                i32 flags = m_tileGrid->CellFlagsAt(col, row);
                if ((flags & BRICKZ_BLOCKED_MASK) == 0 && (flags & IDX(CELL_FLAG_SPECIAL)) == 0) {
                    grunt->MoveToTile(
                        col,
                        row,
                        0,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES),
                        0,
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
