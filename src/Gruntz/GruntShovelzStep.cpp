#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WorldMgr.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f36a0, 0x78e)
b32 CGrunt::UpdateShovelz() {
    if (IsAnimationAct("I")) {
        return true;
    }
    CMapMgr* grid = g_gameReg->GetMapMgr();
    grid->SetClipRect(NULL);

    i32 tileX = GetCurLocation().x;
    i32 tileY = GetCurLocation().y;

    FIND_NEAREST_ENEMY_AT_TARGET(enemy, atTarget)

    m_defenderPx = m_tilePx;

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive != false) {
                return true;
            }
            if (m_stamina >= STAMINA_FULL) {
                CGrunt* attacked = TryAttackRememberedTarget(1);
                if (attacked != NULL) {
                    return true;
                }
                if (atTarget && enemy == NULL) {
                    return true;
                }
                FinishCombat();
                return true;
            }
            if (atTarget) {
                return true;
            }
            FinishCombat();
            return true;
        }
        m_attackQueued = false;
        return true;
    }

    if (enemy == NULL || !GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
        // Retail bug: with no enemy near the cry should be made ready again. Nothing here sets it,
        // so a digger that has seen no enemy at once never cries out.
        m_enemyDetectVoicePending = false;
    } else if (m_inCombat == false) {
        if (m_stamina >= STAMINA_FULL && IsGruntAtSavedScreenPos(enemy)
            && IsPtInToolAA(
                enemy->GetSpriteObject()->m_screenX,
                enemy->GetSpriteObject()->m_screenY
            )) {
            ATTACK_GRUNT(enemy);
            ResetDwell();
            return true;
        }
        if (m_inCombat == false && static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
            CPoint targetTile = ScreenTile(enemy);
            if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), 1, 0)) {
                if (m_enemyDetectVoicePending != false) {
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                    m_enemyDetectVoicePending = false;
                }
                ResetDwell();
            }
        }
    }

    if (CoordsEmpty()) {
        if ((m_inCombat == false) & (static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS)) {
            i32 r = GetDefenderRadius();
            // Retail bug: the right and the lower edge are left out below, so the last column and
            // row of the radius are never searched. The area should end at r + 1.
            CRect area(tileX - r, tileY - r, tileX + r, tileY + r);
            CRect map(0, 0, grid->GetWidth(), grid->GetHeight());
            CRect search;
            if (!search.IntersectRect(&area, &map)) {
                search = area;
            }

            i32 best = INT_MAX;
            CPoint bestTile(-1, -1);
            grid->SetClipRect(&search);
            for (i32 row = search.top; row < search.bottom; row++) {
                BrickzCell* cell = &grid->CellAtUnchecked(search.left, row);
                for (i32 col = search.left; col < search.right; col++) {
                    if ((cell->m_flags & IDX(CELL_FLAG_COVERED_POWERUP)) != 0) {
                        i32 distance = abs(row - tileY) + abs(col - tileX);
                        if (distance < best) {
                            best = distance;
                            bestTile.x = col;
                            bestTile.y = row;
                        }
                    }
                    cell++;
                }
            }
            if (best != INT_MAX) {
                if (abs(bestTile.x - tileX) <= 1 && abs(bestTile.y - tileY) <= 1) {
                    m_gruntMgr->UseTool(
                        GetPlayerIndex(),
                        GetUnitIndex(),
                        TileCenterPixel(bestTile.x),
                        TileCenterPixel(bestTile.y)
                    );
                    StopGrunt(1, 1);
                } else {
                    MoveToTile(bestTile.x, bestTile.y, 0, GetBlockedMask(), 1, 0);
                }
            }
            grid->SetClipRect(NULL);
            ResetDwell();
        }
        return true;
    }

    CPoint* step = GetHeadCoord();
    i32 col = step->x;
    i32 row = step->y;
    BrickzCell& cell = grid->CellAtUnchecked(step->x, step->y);
    if ((cell.m_flags & IDX(CELL_FLAG_REVEALED_POWERUP)) != 0
        || (cell.m_flags & IDX(CELL_FLAG_COVERED_POWERUP)) != 0) {
        m_gruntMgr
            ->UseTool(GetPlayerIndex(), GetUnitIndex(), TileCenterPixel(col), TileCenterPixel(row));
        StopGrunt(1, 1);
        ResetDwell();
    }
    return true;
}
