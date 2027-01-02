#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <MakeRect.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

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
                    if (IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
                        CPoint targetTile = ScreenTile(enemy);
                        if (!MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), 1, 0)) {
                            m_passableMask |=
                                IDX(CELL_FLAG_GAUNTLET_BRICK) | IDX(CELL_FLAG_BREAKABLE);
                            CPoint retryTile = ScreenTile(enemy);
                            MoveToTile(retryTile.x, retryTile.y, 0, GetBlockedMask(), 1, 0);
                            m_passableMask &=
                                ~(IDX(CELL_FLAG_GAUNTLET_BRICK) | IDX(CELL_FLAG_BREAKABLE));
                        }
                        ResetDwell();
                        if (m_enemyDetectVoicePending != false) {
                            PlayVoiceInView(VOICE_ENEMYDETECT);
                            m_enemyDetectVoicePending = false;
                        }
                    } else {
                        // Retail bug: with no enemy near the cry should be made ready again. Nothing
                        // here sets it, so a bomber that has seen no enemy at once never cries out.
                        m_enemyDetectVoicePending = false;
                    }
                }
            }
            break;
        }

        case AISTATE_ATTACK: {
            if (!IsAnimationAct("F")) {
                CRect box(
                    m_arrivalCell.x - 4,
                    m_arrivalCell.y - 4,
                    m_arrivalCell.x + 5,
                    m_arrivalCell.y + 5
                );
                g_pGruntzMgr->GetMapMgr()->SetClipRect(&box);

                CDWordArray ring;
                ring.Add(((m_arrivalCell.x - 2) << 16) | (m_arrivalCell.y - 2));
                ring.Add(((m_arrivalCell.x - 1) << 16) | (m_arrivalCell.y - 2));
                ring.Add((m_arrivalCell.x << 16) | (m_arrivalCell.y - 2));
                ring.Add(((m_arrivalCell.x + 1) << 16) | (m_arrivalCell.y - 2));
                ring.Add(((m_arrivalCell.x + 2) << 16) | (m_arrivalCell.y - 2));
                ring.Add(((m_arrivalCell.x - 2) << 16) | (m_arrivalCell.y + 2));
                ring.Add(((m_arrivalCell.x - 1) << 16) | (m_arrivalCell.y + 2));
                ring.Add((m_arrivalCell.x << 16) | (m_arrivalCell.y + 2));
                ring.Add(((m_arrivalCell.x + 1) << 16) | (m_arrivalCell.y + 2));
                ring.Add(((m_arrivalCell.x + 2) << 16) | (m_arrivalCell.y + 2));
                ring.Add(((m_arrivalCell.x - 2) << 16) | (m_arrivalCell.y - 1));
                ring.Add(((m_arrivalCell.x - 2) << 16) | m_arrivalCell.y);
                ring.Add(((m_arrivalCell.x - 2) << 16) | (m_arrivalCell.y + 1));
                ring.Add(((m_arrivalCell.x + 2) << 16) | (m_arrivalCell.y - 1));
                ring.Add(((m_arrivalCell.x + 2) << 16) | m_arrivalCell.y);
                ring.Add(((m_arrivalCell.x + 2) << 16) | (m_arrivalCell.y + 1));
                while (ring.GetSize() != 0) {
                    i32 choice = rand() % ring.GetSize();
                    DWORD tile = ring.GetAt(choice);
                    i32 col = HIWORD(tile);
                    i32 row = LOWORD(tile);
                    CMapMgr* grid = g_pGruntzMgr->GetMapMgr();
                    if (g_pGruntzMgr->GetMapMgr()->IsValidTile(col, row)) {
                        i32 flags = grid->CellFlagsAt(col, row);
                        if ((flags & BRICKZ_BLOCKED_MASK) == 0) {
                            if (MoveToTile(col, row, 0, GetBlockedMask(), 1, 0)) {
                                m_aiState = AISTATE_COOLDOWN;
                                ResetDwell();
                                g_pGruntzMgr->GetMapMgr()->SetClipRect(NULL);
                                return true;
                            }
                        }
                    }
                    ring.RemoveAt(choice, 1);
                }
                g_pGruntzMgr->GetMapMgr()->SetClipRect(NULL);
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
        CPoint step = *GetNextCoord(pos);
        CPoint next = *GetCoordAt(pos);
        if ((g_pGruntzMgr->GetMapMgr()->CellFlagsAt(next.x, next.y) & IDX(CELL_FLAG_BREAKABLE))
            != 0) {
            DeletePathList();
            g_pGruntzMgr->GetGruntMgr()->UseTool(
                m_playerIndex,
                m_unitIndex,
                TileCenterPixel(step.x),
                TileCenterPixel(step.y)
            );
            SetArrivalCell(step);
            m_aiState = AISTATE_BACK_OFF_THEN_COOLDOWN;
            return true;
        }
    }
    if (!CoordsEmpty()) {
        CPoint step = *GetHeadCoord();
        if ((g_pGruntzMgr->GetMapMgr()->CellFlagsAt(step.x, step.y) & IDX(CELL_FLAG_BREAKABLE))
            != 0) {
            SetArrivalCell(step);
            DeletePathList();
            m_aiState = AISTATE_BACK_OFF_THEN_SEEK;
        }
    }
    return true;
}
