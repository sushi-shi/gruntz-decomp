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
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x000f0db0, 0x48)
b32 IsPuddleAt(i32 tileX, i32 tileY) {
    CGruntMgr* manager = g_pGruntzMgr->GetGruntMgr();
    CPoint tile(tileX, tileY);
    POSITION pos = manager->GetPuddleHeadPosition();
    while (pos != NULL) {
        CGruntPuddle* puddle = manager->GetNextPuddle(pos);
        if (puddle->IsPending() == false) {
            CPoint puddleTile = puddle->GetTile();
            if (puddleTile == tile) {
                return true;
            }
        }
    }
    return false;
}

RVA(0x000f0e20, 0x928)
b32 CGrunt::UpdateGooberz() {
    if (IsAnimationAct("I")) {
        return true;
    }
    m_defenderPx = m_tilePx;
    CMapMgr* grid = g_pGruntzMgr->GetMapMgr();
    grid->SetClipRect(NULL);

    i32 tileX = GetCurLocation().x;
    i32 tileY = GetCurLocation().y;

    FIND_CLOSEST_ENEMY(enemy, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (m_attackWindupActive == false) {
                if (m_stamina >= STAMINA_FULL) {
                    CGrunt* attacked = TryAttackRememberedTarget(true);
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
        // Retail bug: with no enemy near the cry should be made ready again. Nothing here sets it,
        // so a goober that has seen no enemy at once never cries out.
        m_enemyDetectVoicePending = false;
    }

    if (enemy == NULL || !IsEnemyInDefendRadius(enemy->GetPlayerIndex(), enemy->GetUnitIndex())) {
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
            CPoint targetTile = enemy->GetLocation();
            ScreenTile(&targetTile);
            if (MoveToTile(targetTile.x, targetTile.y, 0, GetBlockedMask(), true, 0)) {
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
        // Retail bug: the right and the lower edge are left out below, so the last column and
        // row of the radius are never searched. The area should end at r + 1.
        CRect area(tileX - r, tileY - r, tileX + r, tileY + r);
        CRect map(0, 0, grid->GetWidth(), grid->GetHeight());
        CRect search;
        if (!search.IntersectRect(&area, &map)) {
            search = area;
        }
        grid->SetClipRect(&search);

        i32 best = INT_MAX;
        CPoint bestTile(0, 0);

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
                CPoint tile = ScreenTile(this);
                i32 distance = abs(puddleX - tile.x) + abs(puddleY - tile.y);
                if (distance < best && search.PtInRect(CPoint(puddleX, puddleY))) {
                    best = distance;
                    bestTile.x = puddleX;
                    bestTile.y = puddleY;
                }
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
                StopGrunt(true, true);
            } else {
                MoveToTile(bestTile.x, bestTile.y, 0, GetBlockedMask(), true, 0);
            }
        }
        grid->SetClipRect(NULL);
        ResetDwell();
    } else {
        CPoint* step = GetHeadCoord();
        if (!IsPuddleAt(step->x, step->y)) {
            return true;
        }
        m_gruntMgr->UseTool(
            GetPlayerIndex(),
            GetUnitIndex(),
            TileCenterPixel(step->x),
            TileCenterPixel(step->y)
        );
        StopGrunt(true, true);
        ResetDwell();
    }
    return true;
}
