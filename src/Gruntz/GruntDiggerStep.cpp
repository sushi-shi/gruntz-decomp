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
#include <Gruntz/VoiceManager.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f36a0, 0x78e)
i32 CGrunt::StepDiggerBehavior() {
    bool isI = IsAnimationAct("I");
    if (isI) {
        return 1;
    }
    CMapMgr* grid = g_gameReg->GetTileGrid();
    grid->Clip(NULL);

    i32 tileX = ScanCell().m_x;
    i32 tileY = ScanCell().m_y;

    FIND_NEAREST_ENEMY_AT_TARGET(g, atTarget)

    SetDefenderPosition(LastTilePx());

    b32 inCombat = IsInCombat();
    if (inCombat != false) {
        b32 attackQueued = IsAttackQueued();
        if (attackQueued == false) {
            if (IsAttackWindupActive() != false) {
                return 1;
            }
            if (GetStamina() >= STAMINA_FULL) {
                if (TryAttackRememberedTarget(1) != NULL) {
                    return 1;
                }
                if (atTarget && g == NULL) {
                    return 1;
                }
                FinishGruntCombat(this);
                return 1;
            }
            if (atTarget) {
                return 1;
            }
            FinishGruntCombat(this);
            return 1;
        }
        m_attackQueued = false;
        return 1;
    }

    if (g == NULL || GruntInRadius(g->GetPlayerIndex(), g->GetUnitIndex()) == 0) {
        SetBlockedVoicePending(false);
    } else if (IsInCombat() == false) {
        if (GetStamina() >= STAMINA_FULL && IsGruntAtSavedScreenPos(g)
            && IsWithinReach(g->GetSpriteObject()->m_screenX, g->GetSpriteObject()->m_screenY)
                   != 0) {
            ATTACK_GRUNT(g);
            ResetDwell();
            return 1;
        }
        if (IsInCombat() == false && static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
            Coord targetTile = ScreenTile(g);
            if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, GetArrivalFlags(), 1, 0) != 0) {
                if (IsBlockedVoicePending() != false) {
                    PLAY_VOICE_IN_VIEW(0x366);
                    SetBlockedVoicePending(false);
                }
                ResetDwell();
            }
        }
    }

    if (CoordsEmpty()) {
        if ((IsInCombat() == false) & (static_cast<u32>(GetDwell()) > DWELL_SEEK_PATH_MS)) {
            i32 r = GetDefenderRadius();
            CRect box(tileX - r, tileY - r, tileX + r, tileY + r);
            CRect gb(0, 0, grid->GetWidth(), grid->GetHeight());
            CRect isect;
            if (!isect.IntersectRect(&box, &gb)) {
                isect = box;
            }
            i32 best = INT_MAX;
            Coord bestTile = {-1, -1};
            grid->Clip(&isect);
            for (i32 row = isect.top; row < isect.bottom; row++) {
                BrickzCell* cell = &grid->CellAtUnchecked(isect.left, row);
                for (i32 col = isect.left; col < isect.right; col++) {
                    if ((cell->m_flags & IDX(CELL_FLAG_COVERED_POWERUP)) != 0) {
                        i32 dr = row - tileY;
                        dr = abs(dr);
                        i32 dc = col - tileX;
                        dc = abs(dc);
                        i32 dist = dr + dc;
                        if (dist < best) {
                            best = dist;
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
        return 1;
    }
    {
        Coord* coord = GetHeadCoord();
        i32 col = coord->m_x;
        i32 row = coord->m_y;
        BrickzCell* cell = &grid->CellAtUnchecked(col, row);
        if ((cell->m_flags & IDX(CELL_FLAG_REVEALED_POWERUP)) != 0
            || (cell->m_flags & IDX(CELL_FLAG_COVERED_POWERUP)) != 0) {
            m_triggerMgr->UseEquippedToolAt(
                GetPlayerIndex(),
                GetUnitIndex(),
                TileCenterPixel(col),
                TileCenterPixel(row)
            );
            SetEntrancePos(1, 1);
            ResetDwell();
        }
    }
    return 1;
}
