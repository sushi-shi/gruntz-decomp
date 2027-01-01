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

RVA(0x000f0db0, 0x48)
b32 IsPuddleAt(i32 tileX, i32 tileY) {
    CGruntMgr* manager = g_gameReg->GetGruntMgr();
    Coord tile(tileX, tileY);
    POSITION pos = manager->GetPuddleHeadPosition();
    while (pos != NULL) {
        CGruntPuddle* puddle = manager->GetNextPuddle(pos);
        if (puddle->IsPending() == false) {
            Coord puddleTile(puddle->GetTileX(), puddle->GetTileY());
            if (puddleTile == tile) {
                return true;
            }
        }
    }
    return false;
}

// @early-stop
// The step of the route and two scratch registers of the puddle loop differ.
RVA(0x000f0e20, 0x928)
b32 CGrunt::UpdateGooberz() {
    if (IsAnimationAct("I")) {
        return true;
    }
    m_defenderPx = m_tilePx;
    CMapMgr* grid = g_gameReg->GetMapMgr();
    grid->SetClipRect(NULL);

    i32 tileX = GetCurLocation().m_x;
    i32 tileY = GetCurLocation().m_y;

    FIND_NEAREST_ENEMY_AT_TARGET(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    CGrunt* attacked = TryAttackRememberedTarget(1);
                    if (attacked == NULL && (!atTarget || enemy != NULL)) {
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
        if (IsAttackQueued() != false) {
            return true;
        }
        if (m_attackWindupActive == false && m_stamina >= STAMINA_FULL) {
            if (atTarget) {
                ATTACK_GRUNT(enemy);
                DeletePathList();
                return true;
            }
        } else if (atTarget) {
            DeletePathList();
            return true;
        }
    } else {
        m_enemyDetectVoicePending = false;
    }

    if (enemy == NULL || !GruntInRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
        m_enemyDetectVoicePending = false;
    } else if (m_inCombat == false) {
        if (m_stamina >= STAMINA_FULL && IsGruntAtSavedScreenPos(enemy)
            && IsPtInToolAA(
                enemy->GetSpriteObject()->m_screenX,
                enemy->GetSpriteObject()->m_screenY
            )) {
            ATTACK_GRUNT(enemy);
        }
        if (m_inCombat == false && static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
            Coord targetTile;
            enemy->GetCurLocation(&targetTile);
            if (MoveToTile(targetTile.m_x, targetTile.m_y, 0, GetBlockedMask(), 1, 0)) {
                if (m_enemyDetectVoicePending != false) {
                    PlayVoiceInView(VOICE_ENEMYDETECT);
                    m_enemyDetectVoicePending = false;
                }
                ResetDwell();
            }
        }
    }

    if (CoordsEmpty()) {
        if (static_cast<u32>(GetDwell()) <= DWELL_SEEK_PATH_MS) {
            return true;
        }

        i32 r = GetDefenderRadius();
        CRect area(tileX - r, tileY - r, tileX + r, tileY + r);
        CRect map(0, 0, grid->GetWidth(), grid->GetHeight());
        CRect search;
        if (!search.IntersectRect(&area, &map)) {
            search = area;
        }
        grid->SetClipRect(&search);

        i32 best = INT_MAX;
        Coord bestTile(0, 0);

        POSITION pos = m_gruntMgr->GetPuddleHeadPosition();
        while (pos != NULL) {
            CGruntPuddle* puddle = m_gruntMgr->GetNextPuddle(pos);
            if (puddle->IsPending() == false) {
                i32 puddleX = puddle->GetTileX();
                i32 puddleY = puddle->GetTileY();
                if (IsPtInToolAA(TileCenterPixel(puddleX), TileCenterPixel(puddleY))) {
                    m_gruntMgr->UseTool(
                        GetPlayerIndex(),
                        GetUnitIndex(),
                        TileCenterPixel(puddleX),
                        TileCenterPixel(puddleY)
                    );
                    grid->SetClipRect(NULL);
                    return true;
                }
                Coord tile(m_object->m_screenX, m_object->m_screenY);
                ScreenTile(&tile);
                i32 distance = abs(puddleX - tile.m_x) + abs(puddleY - tile.m_y);
                if (distance < best && search.PtInRect(CPoint(puddleX, puddleY))) {
                    best = distance;
                    bestTile.m_x = puddleX;
                    bestTile.m_y = puddleY;
                }
            }
        }
        if (best != INT_MAX) {
            if (abs(bestTile.m_x - tileX) <= 1 && abs(bestTile.m_y - tileY) <= 1) {
                m_gruntMgr->UseTool(
                    GetPlayerIndex(),
                    GetUnitIndex(),
                    TileCenterPixel(bestTile.m_x),
                    TileCenterPixel(bestTile.m_y)
                );
                StopGrunt(1, 1);
            } else {
                MoveToTile(bestTile.m_x, bestTile.m_y, 0, GetBlockedMask(), 1, 0);
            }
        }
        grid->SetClipRect(NULL);
    } else {
        Coord* step = GetHeadCoord();
        if (!IsPuddleAt(step->m_x, step->m_y)) {
            return true;
        }
        m_gruntMgr->UseTool(
            GetPlayerIndex(),
            GetUnitIndex(),
            TileCenterPixel(step->m_x),
            TileCenterPixel(step->m_y)
        );
        StopGrunt(1, 1);
    }
    ResetDwell();
    return true;
}
