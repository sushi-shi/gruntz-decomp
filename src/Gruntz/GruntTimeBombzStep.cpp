#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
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
#include <MakeRect.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// @early-stop
// The cell backed off from stands in another register in both expansions.
RVA(0x000f60f0, 0xb30)
b32 CGrunt::UpdateTimeBombz() {
    m_neighborScanEnabled = false;
    if (IsAnimationAct("F")) {
        return true;
    }
    m_defenderPx = m_tilePx;

    if (m_aiState == AISTATE_BACK_OFF_THEN_COOLDOWN) {
        BACK_OFF_FROM_ARRIVAL_CELL();
        ResetDwell();
        m_aiState = AISTATE_COOLDOWN;
    }
    if (m_aiState == AISTATE_BACK_OFF_THEN_SEEK) {
        BACK_OFF_FROM_ARRIVAL_CELL();
        m_aiState = AISTATE_SEEK;
        return true;
    }

    switch (m_aiState) {
        case AISTATE_SEEK: {
            CGrunt* enemy = m_gruntMgr->GetClosestEnemyGrunt(this);
            if (enemy != NULL && enemy->IsEntranceCommitted() != false) {
                if (m_inCombat == false && m_stamina >= STAMINA_FULL
                    && IsGruntAtSavedScreenPos(enemy)
                    && IsPtInToolAA(
                        enemy->GetSpriteObject()->m_screenX,
                        enemy->GetSpriteObject()->m_screenY
                    )) {
                    ATTACK_GRUNT(enemy);
                    SetArrivalCell(ScreenTile(enemy));
                    m_aiState = AISTATE_ATTACK;
                } else if (static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
                    if (GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                        Coord targetTile = ScreenTile(enemy);
                        if (!MoveToTile(
                                targetTile.m_x,
                                targetTile.m_y,
                                0,
                                GetBlockedMask(),
                                1,
                                0
                            )) {
                            m_passableMask |=
                                IDX(CELL_FLAG_GAUNTLET_BRICK) | IDX(CELL_FLAG_BREAKABLE);
                            Coord retryTile = ScreenTile(enemy);
                            MoveToTile(retryTile.m_x, retryTile.m_y, 0, GetBlockedMask(), 1, 0);
                            m_passableMask &=
                                ~(IDX(CELL_FLAG_GAUNTLET_BRICK) | IDX(CELL_FLAG_BREAKABLE));
                        }
                        ResetDwell();
                        if (m_enemyDetectVoicePending != false) {
                            PlayVoiceInView(VOICE_ENEMYDETECT);
                            m_enemyDetectVoicePending = false;
                        }
                    } else {
                        m_enemyDetectVoicePending = false;
                    }
                }
            }
            break;
        }

        case AISTATE_ATTACK: {
            if (!IsAnimationAct("F")) {
                CRect box(
                    m_arrivalCell.m_x - 4,
                    m_arrivalCell.m_y - 4,
                    m_arrivalCell.m_x + 5,
                    m_arrivalCell.m_y + 5
                );
                g_gameReg->GetMapMgr()->SetClipRect(&box);

                CDWordArray ring;
                ring.Add(((m_arrivalCell.m_x - 2) << 16) | (m_arrivalCell.m_y - 2));
                ring.Add(((m_arrivalCell.m_x - 1) << 16) | (m_arrivalCell.m_y - 2));
                ring.Add((m_arrivalCell.m_x << 16) | (m_arrivalCell.m_y - 2));
                ring.Add(((m_arrivalCell.m_x + 1) << 16) | (m_arrivalCell.m_y - 2));
                ring.Add(((m_arrivalCell.m_x + 2) << 16) | (m_arrivalCell.m_y - 2));
                ring.Add(((m_arrivalCell.m_x - 2) << 16) | (m_arrivalCell.m_y + 2));
                ring.Add(((m_arrivalCell.m_x - 1) << 16) | (m_arrivalCell.m_y + 2));
                ring.Add((m_arrivalCell.m_x << 16) | (m_arrivalCell.m_y + 2));
                ring.Add(((m_arrivalCell.m_x + 1) << 16) | (m_arrivalCell.m_y + 2));
                ring.Add(((m_arrivalCell.m_x + 2) << 16) | (m_arrivalCell.m_y + 2));
                ring.Add(((m_arrivalCell.m_x - 2) << 16) | (m_arrivalCell.m_y - 1));
                ring.Add(((m_arrivalCell.m_x - 2) << 16) | m_arrivalCell.m_y);
                ring.Add(((m_arrivalCell.m_x - 2) << 16) | (m_arrivalCell.m_y + 1));
                ring.Add(((m_arrivalCell.m_x + 2) << 16) | (m_arrivalCell.m_y - 1));
                ring.Add(((m_arrivalCell.m_x + 2) << 16) | m_arrivalCell.m_y);
                ring.Add(((m_arrivalCell.m_x + 2) << 16) | (m_arrivalCell.m_y + 1));
                while (ring.GetSize() != 0) {
                    i32 choice = rand() % ring.GetSize();
                    DWORD tile = ring.GetAt(choice);
                    i32 col = HIWORD(tile);
                    i32 row = LOWORD(tile);
                    CMapMgr* grid = g_gameReg->GetMapMgr();
                    if (static_cast<u32>(col) < g_gameReg->GetMapMgr()->GetWidth()
                        && static_cast<u32>(row) < g_gameReg->GetMapMgr()->GetHeight()) {
                        i32 flags = grid->CellFlagsAt(col, row);
                        if ((flags & BRICKZ_BLOCKED_MASK) == 0) {
                            if (MoveToTile(col, row, 0, GetBlockedMask(), 1, 0)) {
                                m_aiState = AISTATE_COOLDOWN;
                                ResetDwell();
                                g_gameReg->GetMapMgr()->SetClipRect(NULL);
                                return true;
                            }
                        }
                    }
                    ring.RemoveAt(choice, 1);
                }
                g_gameReg->GetMapMgr()->SetClipRect(NULL);
                m_aiState = AISTATE_SEEK;
            }
            break;
        }

        case AISTATE_COOLDOWN:
            if (static_cast<u32>(GetDwell()) > DWELL_COOLDOWN_MS) {
                m_aiState = AISTATE_SEEK;
            }
            return true;
    }

    if (m_aiState != AISTATE_COOLDOWN && m_aiState != AISTATE_BACK_OFF_THEN_COOLDOWN
        && CoordCount() >= 2) {
        POSITION pos = CoordHead();
        Coord step = *GetNextCoord(pos);
        Coord next = *GetCoordAt(pos);
        if ((g_gameReg->GetMapMgr()->CellFlagsAt(next.m_x, next.m_y) & IDX(CELL_FLAG_BREAKABLE))
            != 0) {
            DeletePathList();
            g_gameReg->GetGruntMgr()->UseTool(
                m_playerIndex,
                m_unitIndex,
                TileCenterPixel(step.m_x),
                TileCenterPixel(step.m_y)
            );
            SetArrivalCell(step);
            m_aiState = AISTATE_BACK_OFF_THEN_COOLDOWN;
            return true;
        }
    }
    if (!CoordsEmpty()) {
        Coord step = *GetHeadCoord();
        if ((g_gameReg->GetMapMgr()->CellFlagsAt(step.m_x, step.m_y) & IDX(CELL_FLAG_BREAKABLE))
            != 0) {
            SetArrivalCell(step);
            DeletePathList();
            m_aiState = AISTATE_BACK_OFF_THEN_SEEK;
        }
    }
    return true;
}
