#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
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
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ee800, 0x971)
b32 CGrunt::UpdateDefender() {
    CPoint postTile = DefenderPosition();
    ScreenTile(&postTile);

    i32 reach = m_defenderRadius + m_toolAA.right - 1;
    i32 routeRadius = m_defenderRadius - 1;
    CRect reachArea(
        postTile.x - reach,
        postTile.y - reach,
        postTile.x + reach + 1,
        postTile.y + reach + 1
    );

    {
        i32 dx = abs(GetCurLocation().x - (m_defenderPx.x >> TILE_SHIFT_PX));
        i32 dy = abs(GetCurLocation().y - (m_defenderPx.y >> TILE_SHIFT_PX));
        if (Max(dx, dy) > m_defenderRadius) {
            m_defenderPx = m_tilePx;
            return true;
        }
    }

    FIND_CLOSEST_ENEMY(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    if (TryAttackRememberedTarget(true) == NULL && (!atTarget || enemy != NULL)) {
                        FinishCombat();
                    }
                } else if (!atTarget) {
                    FinishCombat();
                }
            }
        } else {
            m_attackQueued = false;
        }
        return true;
    }

    if (enemy != NULL) {
        if (m_attackQueued != false) {
            return true;
        }
        if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL) {
            if (atTarget) {
                ATTACK_GRUNT(enemy);
                DeletePathList();
                return true;
            }
        } else {
            if (atTarget) {
                DeletePathList();
                return true;
            }
        }
    } else {
        // Retail bug: with no enemy near the cry should be made ready again. Nothing here sets it,
        // so a defender that has seen no enemy at once never cries out.
        m_enemyDetectVoicePending = false;
    }

    if (enemy != NULL && static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
        CPoint enemyTile = enemy->GetScreenTile();
        i32 dx = abs(enemyTile.x - postTile.x);
        i32 dy = abs(enemyTile.y - postTile.y);
        if (Max(dx, dy) < m_defenderRadius + m_toolAA.right) {
            if (m_enemyDetectVoicePending != false) {
                PlayVoiceInView(VOICE_ENEMYDETECT);
                m_enemyDetectVoicePending = false;
            }

            if (reachArea.PtInRect(CPoint(enemyTile.x, enemyTile.y)) && m_defenderRadius > 1) {
                RECT searchBounds = g_pGruntzMgr->GetMapMgr()->GetSearchBounds();
                CDWordArray savedFlags;
                for (i32 saveY = searchBounds.top; saveY < searchBounds.bottom + 1; saveY++) {
                    for (i32 saveX = searchBounds.left; saveX < searchBounds.right + 1; saveX++) {
                        if (g_pGruntzMgr->GetMapMgr()->IsValidTile(saveX, saveY)) {
                            savedFlags.Add(g_pGruntzMgr->GetMapMgr()->CellFlagsAt(saveX, saveY));
                        }
                    }
                }

                i32 postX = m_defenderPx.x >> TILE_SHIFT_PX;
                i32 postY = m_defenderPx.y >> TILE_SHIFT_PX;
                for (i32 x = postX - m_defenderRadius; x < postX + m_defenderRadius + 1; x++) {
                    i32 top = postY - m_defenderRadius;
                    i32 bottom = postY + m_defenderRadius;
                    if (g_pGruntzMgr->GetMapMgr()->IsValidTile(x, top)
                        && (x != enemyTile.x || top != enemyTile.y)) {
                        g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(x, top) =
                            IDX(CELL_FLAG_SOLID);
                    }
                    if (g_pGruntzMgr->GetMapMgr()->IsValidTile(x, bottom)
                        && (x != enemyTile.x || bottom != enemyTile.y)) {
                        g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(x, bottom) =
                            IDX(CELL_FLAG_SOLID);
                    }
                }
                for (i32 y = postY - m_defenderRadius; y < postY + m_defenderRadius + 1; y++) {
                    i32 left = postX - m_defenderRadius;
                    i32 right = postX + m_defenderRadius;
                    if (g_pGruntzMgr->GetMapMgr()->IsValidTile(left, y)
                        && (left != enemyTile.x || y != enemyTile.y)) {
                        g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(left, y) =
                            IDX(CELL_FLAG_SOLID);
                    }
                    if (g_pGruntzMgr->GetMapMgr()->IsValidTile(right, y)
                        && (right != enemyTile.x || y != enemyTile.y)) {
                        g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(right, y) =
                            IDX(CELL_FLAG_SOLID);
                    }
                }

                MoveToTile(enemyTile.x, enemyTile.y, 0, GetBlockedMask(), true, 0);

                i32 saved = 0;
                for (i32 restoreY = searchBounds.top; restoreY < searchBounds.bottom + 1;
                     restoreY++) {
                    for (i32 restoreX = searchBounds.left; restoreX < searchBounds.right + 1;
                         restoreX++) {
                        if (g_pGruntzMgr->GetMapMgr()->IsValidTile(restoreX, restoreY)) {
                            g_pGruntzMgr->GetMapMgr()->CellFlagsAtUnchecked(restoreX, restoreY) =
                                savedFlags.GetAt(saved++);
                        }
                    }
                }
                savedFlags.RemoveAll();

                if (!CoordsEmpty()) {
                    CPoint* previous = NULL;
                    POSITION position = CoordHead();
                    while (position != NULL) {
                        POSITION current = position;
                        CPoint* step = GetNextCoord(position);
                        i32 stepDx = abs(step->x - postTile.x);
                        i32 stepDy = abs(step->y - postTile.y);
                        if (Max(stepDx, stepDy) > routeRadius) {
                            if (previous != NULL) {
                                i32 enemyDx = abs(previous->x - enemyTile.x);
                                i32 enemyDy = abs(previous->y - enemyTile.y);
                                if (Max(enemyDx, enemyDy) <= m_toolAA.right) {
                                    g_coordPool.Push(step);
                                    RemoveCoordAt(current);
                                    while (position != NULL) {
                                        POSITION next = position;
                                        CPoint* coord = GetNextCoord(position);
                                        if (coord != NULL) {
                                            g_coordPool.Push(coord);
                                        }
                                        RemoveCoordAt(next);
                                    }
                                } else {
                                    StopGrunt(true, true);
                                    DeletePathList();
                                }
                            } else {
                                StopGrunt(true, true);
                                DeletePathList();
                            }
                            return true;
                        }
                        previous = step;
                    }
                } else {
                    CPoint tile = GetScreenTile();
                    if (tile != postTile) {
                        MoveToTile(postTile.x, postTile.y, 0, GetBlockedMask(), true, 0);
                    }
                    ResetDwell();
                }
            }
        } else {
            CPoint tile = GetScreenTile();
            if (tile != postTile) {
                MoveToTile(postTile.x, postTile.y, 0, GetBlockedMask(), true, 0);
            }
        }
        ResetDwell();
    } else if (enemy == NULL && static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
        CPoint tile = GetScreenTile();
        if (tile != postTile) {
            MoveToTile(postTile.x, postTile.y, 0, GetBlockedMask(), true, 0);
        }
    }

    g_pGruntzMgr->GetMapMgr()->SetClipRect(NULL);
    return true;
}
