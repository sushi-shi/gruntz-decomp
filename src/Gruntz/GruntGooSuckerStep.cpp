#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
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

// @early-stop
RVA(0x000f0db0, 0x48)

i32 CellTargetable(i32 tileX, i32 tileY) {
    CTriggerMgr* manager = g_gameReg->GetTriggerMgr();
    POSITION pos = manager->GetPuddleHeadPosition();

    if (pos != NULL) {
        do {
            CGruntPuddle* p = manager->GetNextPuddle(pos);
            if (p->IsPending() == false) {
                i32 puddleX = p->GetTileX();
                i32 puddleY = p->GetTileY();
                if (puddleX == tileX && puddleY == tileY) {
                    return 1;
                }
            }
        } while (pos != NULL);
    }
    return 0;
}

RVA(0x000f0e20, 0x928)
i32 CGrunt::StepGooSuckerBehavior() {
    bool eqI = IsAnimationAct("I");
    if (eqI) {
        return 1;
    }
    SetDefenderPosition(LastTilePx());
    CMapMgr* grid = g_gameReg->GetTileGrid();
    grid->Clip(NULL);

    i32 tileX = ScanCell().m_x;
    i32 tileY = ScanCell().m_y;

    FIND_NEAREST_ENEMY_AT_TARGET(g, atTarget)

    if (IsInCombat() != false) {
        if (IsAttackQueued() == false) {
            if (IsAttackWindupActive() == false) {
                if (GetStamina() >= STAMINA_FULL) {
                    if (TryAttackRememberedTarget(1) == NULL && (!atTarget || g != NULL)) {
                        FinishGruntCombat(this);
                    }
                } else if (!atTarget) {
                    FinishGruntCombat(this);
                }
            }
        } else {
            m_attackQueued = false;
        }
        return 1;
    }

    if (g != NULL) {
        if (IsAttackQueued() != false) {
            return 1;
        }
        if (IsAttackWindupActive() == false && GetStamina() >= STAMINA_FULL) {
            if (atTarget) {
                ATTACK_GRUNT(g);
                RecycleCoords();
                return 1;
            }
        } else {
            if (atTarget) {
                RecycleCoords();
                return 1;
            }
        }
    } else {
        SetBlockedVoicePending(false);
    }

    if (g == NULL || GruntInRadius(g->GetPlayerIndex(), g->GetUnitIndex()) == 0) {
        SetBlockedVoicePending(false);
    } else if (IsInCombat() == false) {
        if (GetStamina() >= STAMINA_FULL && IsGruntAtSavedScreenPos(g)
            && IsWithinReach(g->GetSpriteObject()->m_screenX, g->GetSpriteObject()->m_screenY)
                   != 0) {
            ATTACK_GRUNT(g);
        }
        if (IsInCombat() == false && static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
            Coord targetPos;
            g->GetScreenPos(&targetPos);
            if (MoveToTile(
                    targetPos.m_x >> TILE_SHIFT_PX,
                    targetPos.m_y >> TILE_SHIFT_PX,
                    0,
                    GetArrivalFlags(),
                    1,
                    0
                )
                != 0) {
                if (IsBlockedVoicePending() != false) {
                    PLAY_VOICE_IF_VISIBLE(0x366);
                    SetBlockedVoicePending(false);
                }
                ResetDwell();
            }
        }
    }

    if (CoordsEmpty()) {
        if (static_cast<u32>(GetDwell()) <= DWELL_SEEK_PATH_MS) {
            return 1;
        }

        i32 r = GetDefenderRadius();
        CRect box(tileX - r, tileY - r, tileX + r, tileY + r);
        CRect gb(0, 0, grid->GetWidth(), grid->GetHeight());
        CRect isect;
        if (!isect.IntersectRect(&box, &gb)) {
            isect = box;
        }
        grid->Clip(&isect);

        i32 best = INT_MAX;
        Coord bestTile = {0, 0};

        POSITION pos = m_triggerMgr->GetPuddleHeadPosition();
        while (pos != NULL) {
            CGruntPuddle* gg = m_triggerMgr->GetNextPuddle(pos);
            if (gg->IsPending() == false) {
                i32 gx = gg->GetTileX();
                i32 gy = gg->GetTileY();
                if (IsWithinReach(TileCenterPixel(gx), TileCenterPixel(gy)) != 0) {
                    m_triggerMgr->UseEquippedToolAt(
                        GetPlayerIndex(),
                        GetUnitIndex(),
                        TileCenterPixel(gx),
                        TileCenterPixel(gy)
                    );
                    grid->Clip(NULL);
                    return 1;
                }
                i32 dx = gx - GetScreenTileX();
                i32 dy = gy - GetScreenTileY();
                i32 dist = abs(dx) + abs(dy);
                if (dist < best) {
                    POINT pt;
                    pt.x = gx;
                    pt.y = gy;
                    if (isect.PtInRect(pt)) {
                        best = dist;
                        bestTile.m_x = gx;
                        bestTile.m_y = gy;
                    }
                }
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
    } else {
        Coord* coord = GetHeadCoord();
        i32 col = coord->m_x;
        i32 row = coord->m_y;
        if (CellTargetable(col, row) == 0) {
            return 1;
        }
        m_triggerMgr->UseEquippedToolAt(
            GetPlayerIndex(),
            GetUnitIndex(),
            TileCenterPixel(col),
            TileCenterPixel(row)
        );
        SetEntrancePos(1, 1);
    }
    ResetDwell();
    return 1;
}
