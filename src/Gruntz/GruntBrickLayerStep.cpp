#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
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
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ecc90, 0x86a)
b32 CGrunt::StepBrickLayerBehavior() {
    if (IsAnimationAct("I")) {
        return true;
    }
    m_defenderPx = m_lastTilePx;
    CMapMgr* grid = g_gameReg->GetTileGrid();
    grid->Clip(NULL);

    i32 tileX = ScanCell().m_x;
    i32 tileY = ScanCell().m_y;

    FIND_NEAREST_ENEMY_AT_TARGET(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    CGrunt* attacked = TryAttackRememberedTarget(1);
                    if (attacked == NULL && (!atTarget || enemy != NULL)) {
                        FinishGruntCombat(this);
                    }
                } else if (!atTarget) {
                    FinishGruntCombat(this);
                }
            }
        } else {
            m_attackQueued = false;
        }
        return true;
    }

    if (enemy != NULL) {
        if (IsAttackQueued() != false) {
            return true;
        }
        if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL) {
            if (atTarget) {
                ATTACK_GRUNT(enemy);
                RecycleCoords();
                return true;
            }
        } else if (atTarget) {
            RecycleCoords();
            return true;
        }
    } else {
        m_blockedVoicePending = false;
    }

    if (enemy == NULL || static_cast<u32>(GetDwell()) <= DWELL_REPATH_MS
        || !GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
        m_blockedVoicePending = false;
    } else if (IsInCombat() == false) {
        if (m_stamina >= STAMINA_FULL && IsGruntAtSavedScreenPos(enemy)
            && IsWithinReach(
                enemy->GetSpriteObject()->m_screenX,
                enemy->GetSpriteObject()->m_screenY
            )) {
            ATTACK_GRUNT(enemy);
            ResetDwell();
            return true;
        }
        if (IsInCombat() == false) {
            Coord targetTile = ScreenTile(enemy);
            if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, GetArrivalFlags(), 1, 0)) {
                if (m_blockedVoicePending != false) {
                    PLAY_VOICE_IN_VIEW(VOICE_ENEMYDETECT);
                    m_blockedVoicePending = false;
                }
                ResetDwell();
            }
        }
    }

    if (CoordsEmpty()) {
        if (static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS) {
            i32 r = GetDefenderRadius();
            CRect area(tileX - r, tileY - r, tileX + r, tileY + r);
            CRect map(0, 0, grid->GetWidth(), grid->GetHeight());
            CRect search;
            if (!search.IntersectRect(&area, &map)) {
                search = area;
            }

            i32 best = INT_MAX;
            Coord bestTile = {-1, -1};
            grid->Clip(&search);
            for (i32 row = search.top; row < search.bottom; row++) {
                BrickzCell* cell = &grid->m_rows[row][search.left];
                for (i32 col = search.left; col < search.right; col++) {
                    if ((cell->m_flags & IDX(CELL_FLAG_HIDDEN_POWERUP)) != 0
                        || cell->m_typeCode == TILEKIND_GAUNTLET_BRICK_A
                        || cell->m_typeCode == TILEKIND_GAUNTLET_BRICK_B) {
                        i32 distance = abs(row - tileY) + abs(col - tileX);
                        if (distance < best) {
                            best = distance;
                            bestTile.m_x = col;
                            bestTile.m_y = row;
                        }
                    }
                    cell++;
                }
            }
            if (best != INT_MAX) {
                if (abs(bestTile.m_x - tileX) <= 1 && abs(bestTile.m_y - tileY) <= 1) {
                    m_triggerMgr->UseEquippedToolAt(
                        GetPlayerIndex(),
                        GetUnitIndex(),
                        TileCenterPixel(bestTile.m_x),
                        TileCenterPixel(bestTile.m_y)
                    );
                    SetEntrancePos(1, 1);
                } else {
                    MoveToTile(bestTile.m_x, bestTile.m_y, 0, GetArrivalFlags(), 1, 0);
                }
            }
            grid->Clip(NULL);
            ResetDwell();
        }
        return true;
    }

    Coord* step = GetHeadCoord();
    i32 col = step->m_x;
    i32 row = step->m_y;
    BrickzCell& cell = grid->CellAtUnchecked(step->m_x, step->m_y);
    if ((cell.m_flags & IDX(CELL_FLAG_HIDDEN_POWERUP)) != 0
        || cell.m_typeCode == TILEKIND_GAUNTLET_BRICK_A
        || cell.m_typeCode == TILEKIND_GAUNTLET_BRICK_B) {
        m_triggerMgr->UseEquippedToolAt(
            GetPlayerIndex(),
            GetUnitIndex(),
            TileCenterPixel(col),
            TileCenterPixel(row)
        );
        SetEntrancePos(1, 1);
        ResetDwell();
    }
    return true;
}
