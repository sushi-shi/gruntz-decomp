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
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntSpriteMacros.h>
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
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000ee800, 0x971)
b32 CGrunt::StepDefenderBehavior() {
    Coord postTile = m_defenderPx;
    ScreenTile(&postTile);

    i32 reach = m_defenderRadius + m_reachRect.right - 1;
    i32 routeRadius = m_defenderRadius - 1;
    CRect reachArea(
        postTile.m_x - reach,
        postTile.m_y - reach,
        postTile.m_x + reach + 1,
        postTile.m_y + reach + 1
    );

    {
        Coord position;
        GetScreenPos(&position);
        i32 dx = abs((position.m_x >> TILE_SHIFT_PX) - (m_defenderPx.m_x >> TILE_SHIFT_PX));
        GetScreenPos(&position);
        i32 dy = abs((position.m_y >> TILE_SHIFT_PX) - (m_defenderPx.m_y >> TILE_SHIFT_PX));
        if (Max(dx, dy) > m_defenderRadius) {
            m_defenderPx = m_lastTilePx;
            return true;
        }
    }

    FIND_NEAREST_ENEMY_AT_TARGET(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    if (TryAttackRememberedTarget(1) == NULL && (!atTarget || enemy != NULL)) {
                        if (m_inCombat != false && m_attackQueued == false) {
                            RESET_GRUNT_COMBAT_STATE(this)
                        }
                    }
                } else if (!atTarget) {
                    if (m_inCombat != false && m_attackQueued == false) {
                        RESET_GRUNT_COMBAT_STATE(this)
                    }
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
                RecycleCoords();
                return true;
            }
        } else {
            if (atTarget) {
                RecycleCoords();
                return true;
            }
        }
    } else {
        m_blockedVoicePending = false;
    }

    if (enemy != NULL && static_cast<u32>(m_dwell) > DWELL_REPATH_MS) {
        Coord enemyTile = ScreenTile(enemy);
        i32 dx = abs(enemyTile.m_x - postTile.m_x);
        i32 dy = abs(enemyTile.m_y - postTile.m_y);
        if (Max(dx, dy) < m_defenderRadius + m_reachRect.right) {
            if (m_blockedVoicePending != false) {
                PLAY_VOICE_IF_VISIBLE(VOICE_ENEMYDETECT);
                m_blockedVoicePending = false;
            }

            if (reachArea.PtInRect(CPoint(enemyTile.m_x, enemyTile.m_y)) && m_defenderRadius > 1) {
                RECT searchBounds = g_gameReg->GetTileGrid()->GetSearchBounds();
                CDWordArray savedFlags;
                for (i32 saveY = searchBounds.top; saveY < searchBounds.bottom + 1; saveY++) {
                    for (i32 saveX = searchBounds.left; saveX < searchBounds.right + 1; saveX++) {
                        if (static_cast<u32>(saveX) < g_gameReg->GetTileGrid()->GetWidth()
                            && static_cast<u32>(saveY) < g_gameReg->GetTileGrid()->GetHeight()) {
                            savedFlags.Add(g_gameReg->GetTileGrid()->CellFlagsAt(saveX, saveY));
                        }
                    }
                }

                i32 postX = m_defenderPx.m_x >> TILE_SHIFT_PX;
                i32 postY = m_defenderPx.m_y >> TILE_SHIFT_PX;
                for (i32 x = postX - m_defenderRadius; x < postX + m_defenderRadius + 1; x++) {
                    i32 top = postY - m_defenderRadius;
                    i32 bottom = postY + m_defenderRadius;
                    if (static_cast<u32>(x) < g_gameReg->GetTileGrid()->GetWidth()
                        && static_cast<u32>(top) < g_gameReg->GetTileGrid()->GetHeight()
                        && (x != enemyTile.m_x || top != enemyTile.m_y)) {
                        g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(x, top) =
                            IDX(CELL_FLAG_SOLID);
                    }
                    if (static_cast<u32>(x) < g_gameReg->GetTileGrid()->GetWidth()
                        && static_cast<u32>(bottom) < g_gameReg->GetTileGrid()->GetHeight()
                        && (x != enemyTile.m_x || bottom != enemyTile.m_y)) {
                        g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(x, bottom) =
                            IDX(CELL_FLAG_SOLID);
                    }
                }
                for (i32 y = postY - m_defenderRadius; y < postY + m_defenderRadius + 1; y++) {
                    i32 left = postX - m_defenderRadius;
                    i32 right = postX + m_defenderRadius;
                    if (static_cast<u32>(left) < g_gameReg->GetTileGrid()->GetWidth()
                        && static_cast<u32>(y) < g_gameReg->GetTileGrid()->GetHeight()
                        && (left != enemyTile.m_x || y != enemyTile.m_y)) {
                        g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(left, y) =
                            IDX(CELL_FLAG_SOLID);
                    }
                    if (static_cast<u32>(right) < g_gameReg->GetTileGrid()->GetWidth()
                        && static_cast<u32>(y) < g_gameReg->GetTileGrid()->GetHeight()
                        && (right != enemyTile.m_x || y != enemyTile.m_y)) {
                        g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(right, y) =
                            IDX(CELL_FLAG_SOLID);
                    }
                }

                MoveToTile(enemyTile.m_x, enemyTile.m_y, 0, m_arrivalFlags, 1, 0);

                i32 saved = 0;
                for (i32 restoreY = searchBounds.top; restoreY < searchBounds.bottom + 1;
                     restoreY++) {
                    for (i32 restoreX = searchBounds.left; restoreX < searchBounds.right + 1;
                         restoreX++) {
                        if (static_cast<u32>(restoreX) < g_gameReg->GetTileGrid()->GetWidth()
                            && static_cast<u32>(restoreY) < g_gameReg->GetTileGrid()->GetHeight()) {
                            g_gameReg->GetTileGrid()->CellFlagsAtUnchecked(restoreX, restoreY) =
                                savedFlags.GetAt(saved++);
                        }
                    }
                }
                savedFlags.RemoveAll();

                if (!CoordsEmpty()) {
                    Coord* previous = NULL;
                    POSITION position = CoordHead();
                    while (position != NULL) {
                        POSITION current = position;
                        Coord* step = GetNextCoord(position);
                        i32 stepDx = abs(step->m_x - postTile.m_x);
                        i32 stepDy = abs(step->m_y - postTile.m_y);
                        if (Max(stepDx, stepDy) > routeRadius) {
                            if (previous != NULL) {
                                i32 enemyDx = abs(previous->m_x - enemyTile.m_x);
                                i32 enemyDy = abs(previous->m_y - enemyTile.m_y);
                                if (Max(enemyDx, enemyDy) <= m_reachRect.right) {
                                    g_coordPool.Push(step);
                                    RemoveCoordAt(current);
                                    while (position != NULL) {
                                        POSITION next = position;
                                        Coord* coord = GetNextCoord(position);
                                        if (coord != NULL) {
                                            g_coordPool.Push(coord);
                                        }
                                        RemoveCoordAt(next);
                                    }
                                } else {
                                    SetEntrancePos(1, 1);
                                    RecycleCoords();
                                }
                            } else {
                                SetEntrancePos(1, 1);
                                RecycleCoords();
                            }
                            return true;
                        }
                        previous = step;
                    }
                } else {
                    Coord tile = ScreenTile(this);
                    if (tile != postTile) {
                        MoveToTile(postTile.m_x, postTile.m_y, 0, m_arrivalFlags, 1, 0);
                    }
                    m_dwell = 0;
                }
            }
        } else {
            Coord tile = ScreenTile(this);
            if (tile != postTile) {
                MoveToTile(postTile.m_x, postTile.m_y, 0, m_arrivalFlags, 1, 0);
            }
        }
        m_dwell = 0;
    } else if (enemy == NULL && static_cast<u32>(m_dwell) > DWELL_REPATH_MS) {
        Coord tile = ScreenTile(this);
        if (tile != postTile) {
            MoveToTile(postTile.m_x, postTile.m_y, 0, m_arrivalFlags, 1, 0);
        }
    }

    g_gameReg->GetTileGrid()->Clip(NULL);
    return true;
}
