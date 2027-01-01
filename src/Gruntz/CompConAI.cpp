#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CompConAI.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/DynamicMgrScanInline.h>
#include <Globals.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/BattlezIntervalMs.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BrickzLogic.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntMgrRecords.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntSpriteMacros.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/WorldMgr.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Plane.h>
#include <Wwd/WwdFile.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

DATA(0x0022b738)
i32 g_battlezWandUseChanceDenominator;

RVA(0x00024dc0, 0x158)
CCompConAI::CCompConAI() {
    m_playerIndex = 0;
    m_unusedOne = 1;
    m_unusedLimit1 = 64;
    m_unusedLimit2 = 64;
    m_unusedLimit3 = 64;
    m_unusedChance1 = 50;
    m_defenderChance = 50;
    m_gruntCreationTime = 0;
    m_resourceCreationTime = 0;
    m_spawnLastFire = 0;
    m_lastResourceTime = 0;
    m_resourceTimer = 0;
    m_spawnTimer = 0;
    m_unusedChance2 = 50;
    m_defenderSearchRadiusX = 5;
    m_defenderSearchRadiusY = 5;
    m_idleRouteLimitX = 8;
    m_idleRouteLimitY = 8;
    m_unusedDelay = 2000;
    m_idleAttackWaypointDelay = 2000;
    m_defenderTargetMaxDistance = 6;
    m_unusedChance3 = 50;
    m_idleWanderRangeX = 8;
    m_idleWanderRangeY = 8;
    m_targetRerouteDelay = 1000;
    m_idleRerouteDelay = 2000;
    m_advanceRouteDelay = 1000;
    m_assignedTargetMaxDistance = 10;
    m_gooPuddleSearchDelay = 3000;
    m_inactiveTargetRerouteDelay = 30000;
    m_nearbyRouteSearchDelay = 3000;
    m_unusedValueIndex = 0;
    m_roundRobinTick = 0;
    m_gruntRatio = 25;
}

RVA(0x00024f80, 0x7d)
CCompConAI::~CCompConAI() {
    Term();
}

RVA(0x00025020, 0x984)
b32 CCompConAI::Init(CGruntzMgr* mgr, i32 playerIndex, i32 difficulty) {

    m_gruntCreationTime = 0;
    m_spawnTimer = 0;
    m_spawnLastFire = 0;
    m_resourceCreationTime = 0;
    m_lastResourceTime = 0;
    m_resourceTimer = 0;
    m_game = mgr;
    m_playerIndex = playerIndex;
    m_gruntMgr = mgr->GetGruntMgr();
    m_mapMgr = mgr->GetMapMgr();
    m_play = static_cast<CPlay*>(mgr->GetCurrentState());
    m_tileTriggers = m_play->GetTileTriggers();
    m_active = true;

    m_gruntCreationTime = g_ButeMgr.GetDword("Battlez", "GruntCreationTime", 10000);
    m_resourceCreationTime = g_ButeMgr.GetDword("Battlez", "ResourceCreationTime", 10000);
    m_gauntletzChance = g_ButeMgr.GetDword("Battlez", "GauntletzChance", 50);
    m_shovelzChance = g_ButeMgr.GetDword("Battlez", "ShovelzChance", 50);
    m_spyzChance = g_ButeMgr.GetDword("Battlez", "SpyzChance", 50);
    m_brickzChance = g_ButeMgr.GetDword("Battlez", "BrickzChance", 50);
    m_gooberzChance = g_ButeMgr.GetDword("Battlez", "GooberzChance", 50);
    m_gruntRatio = g_ButeMgr.GetDword("Battlez", "GruntRatio", 25);
    m_defenderChance = g_ButeMgr.GetDword("Battlez", "DefenderChance", 50);

    for (CDynamic* cur = mgr->World()->GetDynamicMgr()->GetFirstObject(); cur != NULL;
         cur = mgr->World()->GetDynamicMgr()->GetNextObject()) {
        if (cur->GetLogicRecord()->GetDispatch() == &GruntCreationPoint
            && cur->GetSmarts() == playerIndex) {
            CPoint* slot = g_coordPool.Pop();
            slot->x = cur->m_screenX / TILE_SIZE_PX;
            slot->y = cur->m_screenY / TILE_SIZE_PX;
            m_spawnTiles.Add(slot);
        }
    }

    for (CDynamic* cur2 = mgr->World()->GetDynamicMgr()->GetFirstObject(); cur2 != NULL;
         cur2 = mgr->World()->GetDynamicMgr()->GetNextObject()) {
        if (cur2->GetLogicRecord()->GetDispatch() == &ExitTrigger
            && cur2->GetSmarts() == playerIndex) {
            m_baseTile.x = cur2->m_screenX / TILE_SIZE_PX;
            m_baseTile.y = cur2->m_screenY / TILE_SIZE_PX;
            break;
        }
    }

    for (CDynamic* cur3 = mgr->World()->GetDynamicMgr()->GetFirstObject(); cur3 != NULL;
         cur3 = mgr->World()->GetDynamicMgr()->GetNextObject()) {
        if (cur3->GetLogicRecord()->GetDispatch() == &WayPoint
            && cur3->GetSmarts() == playerIndex) {
            CPoint* slot = g_coordPool.Pop();
            slot->x = cur3->m_screenX >> TILE_SHIFT_PX;
            slot->y = cur3->m_screenY >> TILE_SHIFT_PX;
            m_attackWaypoints.Add(slot);
            cur3->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }

    switch (difficulty) {
        case BZDIFF_EASY: {
            // Retail bug: the value is read and thrown away. It should scale the two creation times, as
            // the values of the other grades do.
            g_ButeMgr.GetInt("Battlez", "EasyDifficulty", 100);
            g_battlezWandUseChanceDenominator = 20;
            break;
        }
        case BZDIFF_NORMAL: {
            i32 r = g_ButeMgr.GetInt("Battlez", "NormalDifficulty", 50);
            g_battlezWandUseChanceDenominator = 10;
            m_gruntCreationTime = static_cast<u32>(r * (m_gruntCreationTime * 0.01f));
            m_resourceCreationTime = static_cast<u32>(r * (m_resourceCreationTime * 0.01f));
            break;
        }
        case BZDIFF_HARD: {
            i32 r = g_ButeMgr.GetInt("Battlez", "HardDifficulty", 25);
            g_battlezWandUseChanceDenominator = 5;
            m_gruntCreationTime = static_cast<u32>(r * (m_gruntCreationTime * 0.01f));
            m_resourceCreationTime = static_cast<u32>(r * (m_resourceCreationTime * 0.01f));
            break;
        }
        default:
            break;
    }

    m_spawnLastFire = 0;
    m_claimLastFire = 0;
    m_claimDelay = (rand() % 4 + 5) * 1000;
    m_claimTimer = 0;
    m_defenderSearchRadiusX = 6;
    m_defenderSearchRadiusY = 6;
    m_idleRouteLimitX = 6;
    m_idleRouteLimitY = 6;
    m_defenderTargetMaxDistance = 8;
    m_idleWanderRangeX = m_mapMgr->GetWidth() / 3;
    // Retail bug: the vertical range is a third of the map's width. It should be of its height.
    m_idleWanderRangeY = m_mapMgr->GetWidth() / 3;
    m_assignedTargetMaxDistance = m_mapMgr->GetWidth() >> 2;
    m_roundRobinTick = 0;

    i32 percent = g_ButeMgr.GetInt("Battlez", "ToolzPercent");
    m_toolzPct = percent;
    percent = g_ButeMgr.GetInt("Battlez", "ToyzPercent");
    m_toyzPct = m_toolzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "BrickzPercent");
    m_brickzPct = m_toyzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "RedBrick");
    m_redBrickPct = percent;
    percent = g_ButeMgr.GetInt("Battlez", "BlueBrick");
    m_blueBrickPct = m_redBrickPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "GoldBrick");
    m_goldBrickPct = m_blueBrickPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "BlackBrick");
    m_blackBrickPct = m_goldBrickPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "BabyWalkerz");
    m_babyWalkerzPct = percent;
    percent = g_ButeMgr.GetInt("Battlez", "BeachBallz");
    m_beachBallzPct = m_babyWalkerzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "BigWheelz");
    m_bigWheelzPct = m_beachBallzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "GoKartz");
    m_goKartzPct = m_bigWheelzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "JackInTheBoxz");
    m_jackInTheBoxzPct = m_goKartzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "JumpRopez");
    m_jumpRopezPct = m_jackInTheBoxzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "PogoStickz");
    m_pogoStickzPct = m_jumpRopezPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Scrollz");
    m_scrollzPct = m_pogoStickzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "SqueakToyz");
    m_squeakToyzPct = m_scrollzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Yoyoz");
    m_yoyozPct = m_squeakToyzPct + percent;

    percent = g_ButeMgr.GetInt("Battlez", "Bombz");
    m_bombzPct = percent;
    percent = g_ButeMgr.GetInt("Battlez", "Boomerangz");
    m_boomerangzPct = m_bombzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Brickz");
    m_toolBrickzPct = m_boomerangzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Clubz");
    m_clubzPct = m_toolBrickzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Gauntletz");
    m_gauntletzPct = m_clubzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Glovez");
    m_glovezPct = m_gauntletzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Gooberz");
    m_gooberzPct = m_glovezPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "GravityBootz");
    m_gravityBootzPct = m_gooberzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "GunHatz");
    m_gunHatzPct = m_gravityBootzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "NerfGunz");
    m_nerfGunzPct = m_gunHatzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Rockz");
    m_rockzPct = m_nerfGunzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Shieldz");
    m_shieldzPct = m_rockzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Shovelz");
    m_shovelzPct = m_shieldzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Springz");
    m_springzPct = m_shovelzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Spyz");
    m_spyzPct = m_springzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Swordz");
    m_swordzPct = m_spyzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "TimeBombz");
    m_timeBombzPct = m_swordzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Toobz");
    m_toobzPct = m_timeBombzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Wandz");
    m_wandzPct = m_toobzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Welderz");
    m_welderzPct = m_wandzPct + percent;
    percent = g_ButeMgr.GetInt("Battlez", "Wingz");
    m_wingzPct = m_welderzPct + percent;

    m_blockedVoiceTiming.Clear();
    return true;
}

RVA(0x00025c20, 0x55)
b32 CCompConAI::AddGruntz() {
    if (g_pGruntzMgr->GetPlayer(m_playerIndex).IsHumanControlled() == false
        && g_pGruntzMgr->GetPlayer(m_playerIndex).IsActive() != false) {
        for (i32 i = 0; i < m_spawnTiles.GetSize(); i++) {
            this->TrySpawnGrunt(false);
        }
    }
    return true;
}

RVA(0x00025ca0, 0xbf)
void CCompConAI::Term() {
    i32 i;
    for (i = 0; i < m_spawnTiles.GetSize(); i++) {
        CPoint* p = static_cast<CPoint*>(m_spawnTiles[i]);
        if (p != NULL) {
            g_coordPool.Push(p);
        }
    }
    m_spawnTiles.RemoveAll();

    for (i = 0; i < GetAttackWaypointCount(); i++) {
        g_coordPool.Push(GetAttackWaypoint(i));
    }
    m_attackWaypoints.RemoveAll();

    m_unusedValues1.RemoveAll();
    m_unusedValues2.RemoveAll();
    m_unusedValueIndex = 0;
}

RVA(0x00025d90, 0x580)
b32 CCompConAI::Update() {
    if (m_active == false) {
        return true;
    }
    if (m_game->GetGruntMgr() == NULL) {
        return false;
    }
    if (m_spawnTimer - m_spawnLastFire > m_gruntCreationTime) {
        TrySpawnGrunt(true);
        m_spawnLastFire = m_spawnTimer;
    }

    i32 mn = BATTLEZ_QUEUE_POSITION_UNSET;
    CGrunt** units = m_gruntMgr->PlayerUnits(m_playerIndex);
    for (i32 s = TM_UNITS_PER_PLAYER; s != 0; s--) {
        CGrunt* u = *units;
        if (u != NULL && u->GetAiState() == AISTATE_RETURN && u->GetDefenderQueuePosition() < mn) {
            mn = u->GetDefenderQueuePosition();
        }
        units++;
    }
    if (mn != 0 && mn != BATTLEZ_QUEUE_POSITION_UNSET) {
        for (i32 k = 0; k < TM_UNITS_PER_PLAYER; k++) {
            CGrunt* u = m_gruntMgr->UnitAt(m_playerIndex, k);
            if (u != NULL && u->GetAiState() == AISTATE_RETURN) {
                u->SetDefenderQueuePosition(u->GetDefenderQueuePosition() - mn);
            }
        }
    }

    b32 forced = false;
    CGrunt* forcedUnit = NULL;
    if (m_resourceTimer - m_lastResourceTime > m_resourceCreationTime) {
        i32 r = GetRandom(TM_UNITS_PER_PLAYER - 1);
        CGrunt* u = m_gruntMgr->UnitAt(m_playerIndex, r);
        forcedUnit = u;
        forced = false;
        if (u != NULL && u->GetAiState() == AISTATE_RETURN && u->GetDefenderQueuePosition() == 0) {
            forced = true;
        }
        if (!forced && GetRandom(9) != 0) {
            i32 r2 = GetRandom(TM_UNITS_PER_PLAYER - 1);
            CGrunt* u2 = m_gruntMgr->UnitAt(m_playerIndex, r2);
            if (u2 != NULL) {
                GiveRandomResource(u2);
            }
        } else {
            for (i32 b = 0; b < TM_UNITS_PER_PLAYER; b++) {
                CGrunt* unit = m_gruntMgr->UnitAt(m_playerIndex, b);
                if (forced) {
                    unit = forcedUnit;
                }
                if (unit == NULL) {
                    continue;
                }
                CDynamic* lvl = unit->GetSpriteObject();
                if (!(GRUNT_OBJECT_AT_SAVED_SCREEN_POS(lvl, unit))) {
                    continue;
                }
                if (unit->IsEntranceCommitted() == false) {
                    continue;
                }
                if (unit->IsDeathAnimationStarted() != false) {
                    continue;
                }
                if (unit->IsBusy() != false) {
                    continue;
                }
                if (unit->IsInCombat() != false) {
                    continue;
                }
                if (unit->IsAnimationAct("I")) {
                    continue;
                }
                if (unit->IsAnimationAct("G")) {
                    continue;
                }
                if (unit->IsAnimationAct("L")) {
                    continue;
                }
                if (unit->IsAnimationAct("P")) {
                    continue;
                }
                if (unit->IsAnimationAct("J")) {
                    continue;
                }
                if (unit->IsAnimationAct("C")) {
                    continue;
                }
                if (unit->IsAnimationAct("R")) {
                    continue;
                }
                if (unit->GetAiState() != AISTATE_RETURN) {
                    continue;
                }
                if (unit->GetDefenderQueuePosition() != 0) {
                    continue;
                }

                PickupType mode = unit->GetDefenderPickupType();
                if (PathCrossesSwitch(unit) != false) {
                    unit->SetAiState(AISTATE_RETREAT);
                } else {
                    unit->SetAiState(AISTATE_SEEK);
                }
                unit->SetAcquireItem(IDX(unit->GetDefenderPickupType()), 1, 0, 0, 1);

                switch (mode) {
                    case PICKUP_WINGZ: {
                        if (!unit->CoordsEmpty()) {
                            DELETE_GRUNT_PATH_LIST(unit)
                        }
                        break;
                    }
                    case PICKUP_TOOB: {
                        if (!unit->CoordsEmpty()) {
                            DELETE_GRUNT_PATH_LIST(unit)
                        }
                        break;
                    }
                }

                for (i32 c = 0; c < TM_UNITS_PER_PLAYER; c++) {
                    CGrunt* mate = m_gruntMgr->UnitAt(m_playerIndex, c);
                    if (mate != NULL && mate->GetAiState() == AISTATE_RETURN) {
                        // Retail bug: the grunt that has just got its tool is moved up again and
                        // again, where every mate that still waits should be. They move up only
                        // with the next update, which counts the places anew.
                        i32 q = unit->GetDefenderQueuePosition() - 1;
                        if (q < 0) {
                            q = 0;
                        }
                        unit->SetDefenderQueuePosition(q);
                    }
                }
                // Retail bug: this leaves without starting the time for the next resource. After a
                // tool from the queue the computer gets the next resource in the very next frame.
                return true;
            }
        }
        m_lastResourceTime = m_resourceTimer;
    }
    UpdateAllGruntz();
    m_spawnTimer += g_frameDelta;
    m_resourceTimer += g_frameDelta;
    m_claimTimer += g_frameDelta;
    return true;
}

// @early-stop
RVA(0x00026470, 0x29d)
b32 CCompConAI::TrySpawnGrunt(b32 allowReserved) {
    i32 occupied = 0;
    CGrunt** units = m_gruntMgr->PlayerUnits(m_playerIndex);
    for (i32 unitsRemaining = TM_UNITS_PER_PLAYER; unitsRemaining != 0; unitsRemaining--) {
        if (*units != NULL) {
            occupied++;
        }
        units++;
    }
    if (occupied >= m_game->GetPlayer(m_playerIndex).GetMaxGruntz()) {
        return true;
    }
    i32 i = 0;
    CPoint* cand = NULL;
    MapCell tileRec;
    for (; i < m_spawnTiles.GetSize(); i++) {
        cand = static_cast<CPoint*>(m_spawnTiles.GetAt(i));
        if (cand != NULL) {

            tileRec = m_mapMgr->CellAtUnchecked(cand->x, cand->y);
            b32 usable = true;
            if (tileRec.m_flags & BRICKZ_CELL_OCCUPIED) {

                if (GruntIdentity::UnpackPlayerIndex(tileRec.m_occupantId) == m_playerIndex) {
                    usable = false;
                }
                if (allowReserved == false) {
                    usable = false;
                }
            }
            if (usable) {
                goto candidateFound;
            }
        }
    }
    return true;

candidateFound:
    POINT screen = m_game->World()->GetLevel()->m_mainPlane->Align(
        cand->x << TILE_SHIFT_PX,
        cand->y << TILE_SHIFT_PX
    );
    i32 cell;
    if (allowReserved != false) {
        cell = m_game->GetGruntMgr()->AddGrunt(
            m_playerIndex,
            screen.x,
            screen.y,
            100000,
            GRUNT_ENTRANCE_DROP,
            g_defaultGruntColorIndex,
            0,
            0,
            0,
            0,
            0,
            0,
            NULL
        );
    } else {
        cell = m_game->GetGruntMgr()->AddGrunt(
            m_playerIndex,
            screen.x,
            screen.y,
            100000,
            GRUNT_ENTRANCE_NONE,
            g_defaultGruntColorIndex,
            0,
            0,
            0,
            0,
            0,
            0,
            NULL
        );
    }
    if (cell == -1) {
        return false;
    }

    CGrunt* unit = m_game->GetGruntMgr()->UnitAt(m_playerIndex, cell);
    if (unit == NULL) {
        return false;
    }

    i32 roll = GetRandom(0, 99);
    i32 freeCount = 0;
    CGrunt** r2 = m_gruntMgr->PlayerUnits(m_playerIndex);
    for (i32 k = TM_UNITS_PER_PLAYER; k != 0; k--) {
        CGrunt* g = *r2;
        if (g != NULL && g->GetBattlezTask() == BZTASK_DEFEND) {
            freeCount++;
        }
        r2++;
    }
    i32 budget =
        static_cast<i32>(m_game->GetPlayer(m_playerIndex).GetMaxGruntz() * (m_gruntRatio * 0.01f));
    if (roll >= m_defenderChance || freeCount >= budget) {
        unit->SetBattlezTask(BZTASK_ADVANCE);
    } else {
        unit->SetBattlezTask(BZTASK_DEFEND);
    }
    unit->SetAiType(AI_BATTLEZ_PATH);
    unit->SetAiState(AISTATE_SEEK);
    UNSET_COORD(unit->m_arrivalCell);
    UNSET_COORD(unit->m_unusedBattleCell);
    UNSET_COORD(unit->m_defenderPx);
    unit->SetBattlezTargetPlayerIndex(-1);
    unit->SetDefenderPickupType(PICKUP_NONE);
    unit->SetDefenderQueuePosition(0);
    unit->ResetDwell();
    unit->SetEnemyDetectVoicePending(true);
    return true;
}

static inline void ExcludeBattlezSpecialAct(CGrunt* unit, const char* name, b32& eligible) {
    if (unit->IsAnimationAct(name)) {
        eligible = false;
    }
}

static inline bool UpdateBattlezSpecialEligibility(CGrunt* unit, b32& eligible) {
    ExcludeBattlezSpecialAct(unit, "I", eligible);
    ExcludeBattlezSpecialAct(unit, "G", eligible);
    ExcludeBattlezSpecialAct(unit, "L", eligible);
    if (unit->IsAnimationAct("P")) {
        return false;
    }
    ExcludeBattlezSpecialAct(unit, "J", eligible);
    ExcludeBattlezSpecialAct(unit, "C", eligible);
    ExcludeBattlezSpecialAct(unit, "R", eligible);
    return true;
}

static inline void DelayOrdersAfterEscape(CGrunt* unit) {
    unit->m_arrivalRerollTiming.Clear();
    unit->m_arrivalRerollTiming.Start(8000);
}

// @early-stop
RVA(0x000267c0, 0x2850)
b32 CCompConAI::UpdateAllGruntz() {
    m_roundRobinTick++;
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CGrunt* unit = m_gruntMgr->UnitAt(m_playerIndex, i);
        if (unit != NULL && unit->IsHoldPending()) {
            return true;
        }
        if (unit != NULL && !unit->CoordsEmpty()) {
            CPoint tile = *unit->GetHeadCoord();
            i32 flags = 0;
            if (m_mapMgr->IsValidTile(tile)) {
                flags = m_mapMgr->CellFlagsAtUnchecked(tile.x, tile.y);
            }
        }
        if (unit != NULL && !unit->IsArrivalRerollPending()) {
            RouteToNearbyPickup(unit);
            if (unit->IsInCombat() != false && unit->IsAnimationAct("A")) {
                unit->m_attackQueued = false;
                unit->FinishCombat();
                return true;
            }
            if (!unit->CoordsEmpty()) {
                CPoint next = *unit->GetHeadCoord();
                CPoint current = unit->GetLocation();
                ScreenTile(&current);
                if (current == next) {
                    unit->DeletePathList();
                    return true;
                }
            }
            if (unit->GetEquippedToolType() == PICKUP_BRICK
                && unit->GetBattlezTask() == BZTASK_DEFEND) {
                unit->SetBattlezTask(BZTASK_CARRY_BRICK);
                unit->DeletePathList();
            }

            if (IsGruntIdle(unit)) {
                if (unit->GetEquippedToolType() == PICKUP_BRICK && unit->GetAiType() == AI_DEFENDER
                    && unit->GetAiState() == AISTATE_BATTLEZ_ROUTE_TARGET) {
                    unit->SetAcquireItem(IDX(PICKUP_NONE), 1, 0, 0, 1);
                }
            }
            if (unit->GetBattlezTask() == BZTASK_SEEK_SWITCH) {
                i32 flags =
                    m_mapMgr->CellFlagsAt(unit->GetCurLocation().x, unit->GetCurLocation().y);
                if (!(flags & IDX(CELL_FLAG_SWITCH))) {
                    unit->SetBattlezTask(BZTASK_ADVANCE);
                    unit->SetArrivalCell(CPoint(-1, -1));
                    unit->DeletePathList();
                    unit->SetRoutePassableMask(0);
                    unit->SetAiState(AISTATE_SEEK);
                }
            }
            if (unit->GetEquippedToolType() != PICKUP_SPY
                && unit->GetBattlezTask() == BZTASK_CARRY_SPY) {
                unit->SetBattlezTask(BZTASK_ADVANCE);
                unit->SetArrivalCell(CPoint(-1, -1));
                unit->DeletePathList();
                unit->SetRoutePassableMask(0);
                unit->SetAiState(AISTATE_SEEK);
            }

            if (unit->GetEquippedToolType() == PICKUP_GOOBER) {
                BattlezTask battleTask = unit->GetBattlezTask();
                if (battleTask != BZTASK_CARRY_GOOBER && battleTask != BZTASK_ASSIGNED_TARGET) {
                    unit->DeletePathList();
                    unit->SetArrivalCell(CPoint(-1, -1));
                    unit->SetBattlezTask(BZTASK_CARRY_GOOBER);
                }
            }

            if (unit->GetEquippedToolType() != PICKUP_GOOBER
                && unit->GetBattlezTask() == BZTASK_CARRY_GOOBER) {
                unit->SetBattlezTask(BZTASK_ADVANCE);
                unit->SetArrivalCell(CPoint(-1, -1));
                unit->DeletePathList();
                unit->SetRoutePassableMask(0);
                unit->SetAiState(AISTATE_SEEK);
            }

            if (unit->CoordsEmpty() && unit->GetAiState() == AISTATE_RETREAT) {
                unit->SetAiState(AISTATE_SEEK);
            }
            if (unit->GetAiState() == AISTATE_RETREAT && PathCrossesSwitch(unit) == false) {
                unit->SetAiState(AISTATE_SEEK);
            }
            // Retail bug: the action "C" is tested twice. One of the two should be "I", as in the other
            // lists of actions.
            if (unit->GetAnimationActName() != "C" && unit->GetAnimationActName() != "R"
                && unit->GetAnimationActName() != "C" && unit->GetAnimationActName() != "G"
                && unit->GetAnimationActName() != "L" && unit->GetAnimationActName() != "P"
                && unit->GetAnimationActName() != "J" && IsGruntAtSavedScreenPos(unit)
                && unit->IsEntranceCommitted() != false && unit->IsDeathAnimationStarted() == false
                && unit->IsBusy() == false) {
                CRect box(
                    unit->GetCurLocation().x - 4,
                    unit->GetCurLocation().y - 4,
                    unit->GetCurLocation().x + 4,
                    unit->GetCurLocation().y + 4
                );
                CRect scan(
                    unit->GetCurLocation().x - 1,
                    unit->GetCurLocation().y - 1,
                    unit->GetCurLocation().x + 2,
                    unit->GetCurLocation().y + 2
                );
                m_mapMgr->SetClipRect(&box);
                for (i32 row = scan.top; row < scan.bottom; row++) {
                    for (i32 col = scan.left; col < scan.right; col++) {
                        if (static_cast<u32>(col) >= m_mapMgr->GetWidth()
                            || static_cast<u32>(row) >= m_mapMgr->GetHeight()
                            || !(
                                m_mapMgr->CellFlagsAtUnchecked(col, row) & IDX(CELL_FLAG_TIME_BOMB)
                            )) {
                            continue;
                        }
                        for (i32 probeX = unit->GetCurLocation().x - 2;
                             probeX < unit->GetCurLocation().x + 3;
                             probeX++) {
                            CPoint top(probeX, unit->GetCurLocation().y - 2);
                            if (m_mapMgr->IsValidTile(top)
                                && unit->MoveToTile(
                                       top,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_mapMgr->SetClipRect(NULL);
                                return true;
                            }
                            CPoint bottom(probeX, unit->GetCurLocation().y + 2);
                            if (m_mapMgr->IsValidTile(bottom)
                                && unit->MoveToTile(
                                       bottom,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_mapMgr->SetClipRect(NULL);
                                return true;
                            }
                        }
                        for (i32 probeY = unit->GetCurLocation().y - 2;
                             probeY < unit->GetCurLocation().y + 3;
                             probeY++) {
                            CPoint left(unit->GetCurLocation().x - 2, probeY);
                            if (m_mapMgr->IsValidTile(left)
                                && unit->MoveToTile(
                                       left,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_mapMgr->SetClipRect(NULL);
                                return true;
                            }
                            CPoint right(unit->GetCurLocation().x + 2, probeY);
                            // Retail bug: the tile on the right is checked, but the grunt is sent to the one on
                            // the left again. It should flee to the right.
                            if (m_mapMgr->IsValidTile(right)
                                && unit->MoveToTile(
                                       left,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_mapMgr->SetClipRect(NULL);
                                return true;
                            }
                        }
                        m_mapMgr->SetClipRect(NULL);
                        return true;
                    }
                }
            }
            m_mapMgr->SetClipRect(NULL);

            b32 special = true;
            if (!IsGruntAtSavedScreenPos(unit)) {
                special = false;
            }
            if (unit->IsEntranceCommitted() == false) {
                special = false;
            }
            if (unit->IsDeathAnimationStarted() != false) {
                special = false;
            }
            if (unit->IsBusy() != false) {
                special = false;
            }
            if (!UpdateBattlezSpecialEligibility(unit, special)) {
                return false;
            }
            if (unit->GetPowerupType() == PICKUP_GHOST) {
                special = false;
            }
            if (special != false) {
                if (unit->IsInCombat() != false && unit->IsAttackQueued() == false
                    && unit->IsAttackWindupActive() == false
                    && unit->GetStamina() >= STAMINA_FULL) {
                    if (unit->TryAttackRememberedTarget(0) != NULL) {
                        return true;
                    }
                }
            }

            if (IsGruntIdle(unit)) {
                for (i32 player = 0; player < PLAYER_SLOT_COUNT; ++player) {
                    if (player != m_playerIndex) {
                        for (i32 j = 0; j < TM_UNITS_PER_PLAYER; ++j) {
                            CGrunt* other = m_gruntMgr->UnitAt(player, j);
                            if (other != NULL
                                && unit->IsPtInToolAA(
                                    other->GetSpriteObject()->m_screenX,
                                    other->GetSpriteObject()->m_screenY
                                )
                                && unit->GetPowerupType() != PICKUP_GHOST
                                && other->IsInCombat() == false && HandleUnitContact(unit, other)) {
                                return true;
                            }
                        }
                    }
                }
            }
        }

        b32 routed = false;
        if (unit != NULL && !unit->IsArrivalRerollPending()) {
            BattlezTask battleTask = unit->GetBattlezTask();
            if (battleTask != BZTASK_ASSIGNED_TARGET && battleTask != BZTASK_SEEK_SWITCH
                && unit->IsEntranceCommitted() != false && unit->IsDeathAnimationStarted() == false
                && unit->IsBusy() == false && unit->IsInCombat() == false
                && unit->GetAnimationActName() != "I" && unit->GetAnimationActName() != "G"
                && unit->GetAnimationActName() != "L" && unit->GetAnimationActName() != "P"
                && unit->GetAnimationActName() != "J" && unit->GetAnimationActName() != "C"
                && unit->GetAnimationActName() != "R" && unit->GetBattlezTask() != BZTASK_DEFEND
                && RouteToNearbyEnemy(unit) != false) {
                routed = true;
            }
        }
        if (!IsGruntIdle(unit)
            || static_cast<u32>(m_roundRobinTick) % TM_UNITS_PER_PLAYER != static_cast<u32>(i)) {
            continue;
        }
        if (unit->GetEquippedToolType() == PICKUP_WAND && unit->GetHealth() > 26
            && rand() % g_battlezWandUseChanceDenominator == 0) {
            i32 radius = g_ButeMgr.GetInt("Spellz", "SpellRadius", 8);
            CPoint lowerRight = unit->GetPos();
            CPoint upperLeft = lowerRight;
            ScreenTile(&lowerRight);
            ScreenTile(&upperLeft);
            CRect spell(
                upperLeft.x - radius,
                upperLeft.y - radius,
                lowerRight.x + radius,
                lowerRight.y + radius
            );
            for (i32 player = 0; player < PLAYER_SLOT_COUNT; ++player) {
                if (player != m_playerIndex) {
                    for (i32 j = 0; j < TM_UNITS_PER_PLAYER; ++j) {
                        CGrunt* enemy = m_gruntMgr->UnitAt(player, j);
                        if (enemy != NULL) {
                            CPoint tile = ScreenTile(enemy);
                            CPoint wpt(tile.x, tile.y);
                            if (spell.PtInRect(wpt)) {
                                m_gruntMgr->UseTool(
                                    unit->GetPlayerIndex(),
                                    unit->GetUnitIndex(),
                                    unit->TilePx().x,
                                    unit->TilePx().y
                                );
                                return true;
                            }
                        }
                    }
                }
            }
        }

        if (PathToNearbyUnit(unit) != false) {
            return true;
        }
        if (unit->CoordsEmpty() && unit->GetAiState() == AISTATE_COOLDOWN) {
            unit->SetAiState(AISTATE_SEEK);
            UNSET_COORD(unit->m_unusedBattleCell);
        }
        if (unit->GetAnimationActName() != "D") {
            ResolveArrival(unit);
        }

        if (!IsGruntIdle(unit)) {
            continue;
        }
        m_mapMgr->SetClipRect(NULL);
        b32 hasWingz = false;
        if (SAVED_OR_ACTIVE_TOOL(unit) == PICKUP_WINGZ) {
            hasWingz = true;
        }
        if (!routed) {
            switch (unit->GetBattlezTask()) {
                case BZTASK_DEFEND:
                    StepDefenderUnit(unit);
                    break;
                case BZTASK_PURSUE_ENEMY:
                    PursueNearbyEnemy(unit);
                    break;
                case BZTASK_ASSIGNED_TARGET:
                    TrackAssignedEnemy(unit);
                    break;
                case BZTASK_ADVANCE:
                    AdvanceToEnemyBase(unit);
                    break;
                case BZTASK_CARRY_GOOBER:
                    UpdateGooberGrunt(unit);
                    break;
                case BZTASK_CHECK_QUEUED_SPAWN:
                    UpdateGauntletzGrunt(unit);
                    break;
                case BZTASK_CARRY_SPY:
                    UpdateSpyzGrunt(unit);
                    break;
                case BZTASK_SEEK_SWITCH:
                    RerouteSwitchSeeker(unit);
                    break;
                case BZTASK_CARRY_BRICK:
                    UpdateBrickzGrunt(unit);
                    break;
                default:
                    break;
            }
        }
        if (!unit->CoordsEmpty() && unit->IsAnimationAct("A")) {
            CPoint next = *unit->GetHeadCoord();
            CPoint current = ScreenTile(unit);
            i32 dy = abs(next.y - current.y);
            i32 dx = abs(next.x - current.x);
            if (dx >= 2 || dy >= 2) {
                unit->DeletePathList();
                continue;
            }

            i32 cell = m_mapMgr->CellFlagsAtUnchecked(next.x, next.y);
            if (IsCellPassable(cell, unit->GetBlockedMask(), unit->GetPassableMask())
                && !(cell & BRICKZ_CELL_OCCUPIED) && !(cell & IDX(CELL_FLAG_REVEALED_POWERUP))) {
                b32 allowed = true;
                if (cell & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)) {
                    PickupType tool = unit->GetActivePickupType();
                    if (unit->ResolveEquippedToolType(tool) != PICKUP_TOOB
                        && unit->ResolveEquippedToolType(tool) != PICKUP_WINGZ) {
                        allowed = false;
                    }
                }
                if (cell & IDX(CELL_FLAG_TOGGLE_BRIDGE)) {
                    PickupType tool = unit->GetActivePickupType();
                    if (unit->ResolveEquippedToolType(tool) != PICKUP_TOOB
                        && unit->ResolveEquippedToolType(tool) != PICKUP_WINGZ) {
                        allowed = false;
                    }
                }
                if (!allowed) {
                    return true;
                }
                CPoint goal = *unit->GetTailCoord();
                unit->SetDestinationPx(
                    (goal.x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (goal.y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                unit->SetMoving();
                return true;
            } else {
                if (unit->GetEquippedToolType() != PICKUP_WINGZ) {
                    continue;
                }
                if (!(cell & IDX(CELL_FLAG_DEATH)) && !(cell & IDX(CELL_FLAG_WATER))) {
                    continue;
                }
                if (cell & BRICKZ_CELL_OCCUPIED) {
                    continue;
                }
                CPoint goal = *unit->GetTailCoord();
                unit->SetDestinationPx(
                    (goal.x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (goal.y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                unit->SetMoving();
                return true;
            }
        }
    }
    return true;
}

RVA(0x00029af0, 0x3b)
void CCompConAI::RerouteIdleUnit(
    CGrunt* unit,
    i32 col,
    i32 row,
    i32 rangeX,
    i32 rangeY,
    i32 unused
) {
    // Retail bug: the two numbers drawn here are thrown away. The grunt is sent to the tile itself
    // and not to one around it within the two ranges.
    if (rangeX) {
        rand();
    }
    if (rangeY) {
        rand();
    }
    unit->MoveToTile(
        col,
        row,
        0,
        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_REVEALED_POWERUP),
        0,
        0
    );
}

RVA(0x00029b40, 0x813)
b32 CCompConAI::ValidateUnitPath(CGrunt* unit) {
    CPtrList* coordList = &unit->m_coordList;
    if (coordList->IsEmpty()) {
        return false;
    }

    CPoint step = *unit->GetHeadCoord();
    i32 dx = abs(step.x - unit->GetCurLocation().x);
    i32 dy = abs(step.y - unit->GetCurLocation().y);
    if (dx >= 2 || dy >= 2) {
        unit->DeletePathList();
        return false;
    }

    i32 tile0 = m_mapMgr->CellFlagsAt(step.x, step.y);
    if (static_cast<u8>(tile0) == IDX(CELL_FLAG_SOLID)) {
        unit->DeletePathList();
        return false;
    }

    CPoint first = *static_cast<CPoint*>(coordList->GetHead());
    MapCell firstCell = m_mapMgr->CellAt(first.x, first.y);
    CPtrList* path = unit->GetCoordList();
    if (path->IsEmpty()) {
        return false;
    }
    CPoint pathHead = *static_cast<CPoint*>(path->GetHead());
    CPoint current = unit->GetCurLocation();
    MapCell pathHeadCell = m_mapMgr->CellAt(pathHead.x, pathHead.y);
    PickupType prim = ACTIVE_OR_SAVED_TOOL(unit);

    MapCell currentCell = m_mapMgr->CellAt(unit->GetCurLocation().x, unit->GetCurLocation().y);

    if ((currentCell.m_flags & IDX(CELL_FLAG_SWITCH))
        && unit->GetBattlezTask() != BZTASK_SEEK_SWITCH) {
        CTileTriggerSwitchLogic* rec = m_tileTriggers->GetTriggerSwitchFromID(
            (unit->GetCurLocation().x << 8) + unit->GetCurLocation().y,
            TRIGID_ANY
        );
        if (rec->GetType() == TRIGID_HOLD_SWITCH) {
            unit->SetAiState(AISTATE_SEEK);
            unit->DeletePathList();
            unit->SetBattlezTask(BZTASK_SEEK_SWITCH);
            unit->ResetDwell();
            return false;
        }
    }

    if (unit->GetEquippedToolType() == PICKUP_TIMEBOMB && unit->CoordCount() >= 2) {
        POSITION node = unit->CoordHead();
        CPoint first = *unit->GetNextCoord(node);
        CPoint second = *unit->GetCoordAt(node);
        i32 secondCellFlags = m_mapMgr->CellFlagsAt(second.x, second.y);
        if (secondCellFlags & IDX(CELL_FLAG_BREAKABLE)) {
            i32 firstCellFlags = m_mapMgr->CellFlagsAt(first.x, first.y);
            if (!(firstCellFlags & IDX(CELL_FLAG_DEATH))) {
                m_gruntMgr->UseTool(
                    unit->GetPlayerIndex(),
                    unit->GetUnitIndex(),
                    first.x * TILE_SIZE_PX + TILE_HALF_PX,
                    first.y * TILE_SIZE_PX + TILE_HALF_PX
                );
                return false;
            }
        }
    }

    if ((currentCell.m_flags & IDX(CELL_FLAG_HIDDEN_POWERUP))
        && unit->GetAiState() == AISTATE_RETURN) {
        unit->SetAiState(AISTATE_SEEK);
    }
    i32 pathHeadFlags = pathHeadCell.m_flags;
    if ((pathHeadFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) && prim == PICKUP_BRICK
        && unit->GetBattlezTask() == BZTASK_CARRY_BRICK) {
        m_gruntMgr->UseTool(
            unit->GetPlayerIndex(),
            unit->GetUnitIndex(),
            pathHead.x * TILE_SIZE_PX + TILE_HALF_PX,
            pathHead.y * TILE_SIZE_PX + TILE_HALF_PX
        );
        unit->SetAiState(AISTATE_SEEK);
        unit->DeletePathList();
        return false;
    }
    if ((pathHeadFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) && PathCrossesSwitch(unit) == false
        && unit->GetAiState() == AISTATE_BATTLEZ_FINAL_ROUTE) {
        POSITION n = coordList->GetHeadPosition();
        if (n != NULL) {
            coordList->GetNext(n);
            if (n != NULL) {
                while (n != NULL) {
                    POSITION cur = n;
                    CPoint* coord = static_cast<CPoint*>(coordList->GetNext(n));
                    if (coord != NULL) {
                        g_coordPool.Push(coord);
                        coordList->RemoveAt(cur);
                    }
                }
                return true;
            }
        }
    }

    if (pathHeadFlags & IDX(CELL_FLAG_TOGGLE_BRIDGE)) {
        if (unit->GetEquippedToolType() != PICKUP_WINGZ) {
            return false;
        }
    }
    if (pathHeadFlags & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)) {
        if (pathHeadFlags & IDX(CELL_FLAG_WATER)) {
            PickupType er = unit->GetActivePickupType();
            if (unit->ResolveEquippedToolType(er) == PICKUP_WINGZ
                || unit->ResolveEquippedToolType(er) == PICKUP_TOOB) {
                return true;
            }
        }
        if (pathHeadFlags & IDX(CELL_FLAG_DEATH)) {
            if (unit->GetEquippedToolType() == PICKUP_WINGZ) {
                return true;
            }
        }
        if (!RouteToLinkedSwitch(unit, pathHead)) {
            if ((currentCell.m_flags & IDX(CELL_FLAG_TOGGLE_BRIDGE))
                || (currentCell.m_flags & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE))) {
                return false;
            }
            if ((pathHeadFlags & IDX(CELL_FLAG_WATER)) && unit->GetAiState() != AISTATE_RETURN) {
                if (GetRandom(4)) {
                    QueueForTool(unit, PICKUP_TOOB);
                } else {
                    QueueForTool(unit, PICKUP_WINGZ);
                }
            }
            if (pathHeadFlags & IDX(CELL_FLAG_DEATH)) {
                if (unit->GetAiState() == AISTATE_RETURN) {
                    return false;
                }
                QueueForTool(unit, PICKUP_WINGZ);
                return false;
            }
            return false;
        }
        return true;
    }

    if ((pathHeadFlags & IDX(CELL_FLAG_BREAKABLE)) && prim != PICKUP_GAUNTLETZ
        && prim != PICKUP_TIMEBOMB && prim != PICKUP_BOMB) {
        if (unit->GetAiState() == AISTATE_RETURN) {
            return false;
        }
        QueueForTool(unit, PICKUP_GAUNTLETZ);
        return false;
    }
    if (pathHeadFlags & IDX(CELL_FLAG_REVEALED_POWERUP)) {
        if (unit->GetEquippedToolType() != PICKUP_WINGZ) {
            if (prim == PICKUP_SHOVEL) {
                return false;
            }
            if (unit->GetAiState() == AISTATE_RETURN) {
                return false;
            }
            QueueForTool(unit, PICKUP_SHOVEL);
            return false;
        }
    }
    if (pathHeadFlags & IDX(CELL_FLAG_DEATH)) {
        if (unit->GetEquippedToolType() != PICKUP_WINGZ) {
            return false;
        }
    }
    if (pathHeadFlags & BRICKZ_CELL_OCCUPIED) {
        return RepathAroundBlockedTiles(unit);
    }
    if (unit->GetEquippedToolType() == PICKUP_GOOBER) {
        POSITION opos = m_gruntMgr->GetPuddleHeadPosition();
        while (opos != NULL) {
            CGruntPuddle* cand = m_gruntMgr->GetNextPuddle(opos);
            if (cand->IsPending() == false) {
                i32 ox = cand->GetTileX();
                i32 oy = cand->GetTileY();
                if (unit->IsPtInToolAA(
                        ox * TILE_SIZE_PX + TILE_HALF_PX,
                        oy * TILE_SIZE_PX + TILE_HALF_PX
                    )
                    != 0) {
                    m_gruntMgr->UseTool(
                        unit->GetPlayerIndex(),
                        unit->GetUnitIndex(),
                        ox * TILE_SIZE_PX + TILE_HALF_PX,
                        oy * TILE_SIZE_PX + TILE_HALF_PX
                    );
                    unit->DeletePathList();
                    m_spawnTimer += m_gruntCreationTime >> 2;
                    return true;
                }
            }
        }
        return true;
    }
    return true;
}

RVA(0x0002a570, 0x4c6)
b32 CCompConAI::RepathAroundBlockedTiles(CGrunt* unit) {
    CPtrList* coordList = unit->GetCoordList();
    if (coordList->IsEmpty()) {
        return true;
    }
    POSITION node = coordList->GetHeadPosition();
    CPoint center = unit->GetCurLocation();
    {
        CRect box(center.x - 6, center.y - 6, center.x + 6, center.y + 6);
        m_mapMgr->SetClipRect(&box);
    }
    CPoint tail = *unit->GetTailCoord();
    u32 iter = 0;
    coordList->GetNext(node);
    while (node != NULL && iter < 3) {
        CPoint* coord = static_cast<CPoint*>(coordList->GetNext(node));
        if (coord == NULL) {
            continue;
        }
        if ((m_mapMgr->CellFlagsAtUnchecked(coord->x, coord->y) & IDX(CELL_FLAG_SOLID))
            && *coord != tail) {
            continue;
        }
        CPtrList list(10);
        i32 flags = 0;
        PickupType er = unit->GetActivePickupType();
        if (unit->ResolveEquippedToolType(er) == PICKUP_TOOB) {
            flags = BATTLEZ_ROUTE_TOOB_TRAVERSAL;
        }
        if (unit->ResolveEquippedToolType(er) == PICKUP_WINGZ) {
            flags = BATTLEZ_ROUTE_WINGZ_TRAVERSAL;
        }
        if (unit->ResolveEquippedToolType(er) == PICKUP_SPRING) {
            flags = BATTLEZ_ROUTE_SPRING_TRAVERSAL;
        }
        if (m_mapMgr->FindPathWithEndpointOverrides(
                center.x,
                center.y,
                coord->x,
                coord->y,
                &list,
                1,
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE)
                    | BRICKZ_CELL_OCCUPIED,
                flags
            ) == false
            || list.IsEmpty()) {
            iter++;
            continue;
        }
        RECYCLE_HEAD_COORD(list)
        if (list.IsEmpty()) {
            iter++;
            continue;
        }
        while (node != NULL) {
            list.AddTail(g_coordPool.PopCopy(*static_cast<CPoint*>(coordList->GetNext(node))));
        }

        unit->DeletePathList();

        POSITION qp = list.GetHeadPosition();
        while (qp != NULL) {
            CPoint* c3 = static_cast<CPoint*>(list.GetNext(qp));
            if (c3 != NULL && (*c3 != center)) {
                coordList->AddTail(c3);
            }
        }

        m_mapMgr->SetClipRect(NULL);
        CPoint destination = *unit->GetTailCoord();
        unit->SetDestinationPx(
            (destination.x << TILE_SHIFT_PX) + TILE_HALF_PX,
            (destination.y << TILE_SHIFT_PX) + TILE_HALF_PX
        );

        return true;
    }

    m_mapMgr->SetClipRect(NULL);
    return false;
}

RVA(0x0002ab80, 0x15e)
CGrunt* CCompConAI::FindClosestGrunt(CPoint center, i32 halfW, i32 halfH) {
    CRect rect(center.x - halfW, center.y - halfH, center.x + halfW, center.y + halfH);
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        if (player == m_playerIndex) {
            continue;
        }
        for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
            CGrunt* u = m_gruntMgr->UnitAt(player, i);
            if (u == NULL) {
                continue;
            }
            if (u->IsSpawnProtected() != false) {
                continue;
            }
            CPoint tile = ScreenTile(u);
            if (!rect.PtInRect(tile)) {
                continue;
            }
            b32 keep = true;
            if (u->GetPowerupType() == GRUNT_GHOST) {
                if (GetRandom(0, 99) > 5) {
                    keep = false;
                }
            }
            if (keep == false) {
                continue;
            }
            i32 dx = abs(ScreenTile(u).x - center.x);
            i32 dy = abs(ScreenTile(u).y - center.y);
            if (dx + dy < bestDist) {
                if (u->IsInCombat() != false) {
                    rand();
                }
                best = u;
                bestDist = dx + dy;
            }
        }
    }
    return best;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0002ad40, 0x71)
CGrunt* CCompConAI::PickRandomIdleUnit(i32) {
    i32 opponent = ChooseOpponent();
    // Retail bug: the random start is moved on below and never used. The scan always begins with
    // the first grunt, so that one is picked as long as it lives.
    i32 cell = GetRandom(TM_UNITS_PER_PLAYER - 1);
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CGrunt* u = m_gruntMgr->UnitAt(opponent, i);
        if (u != NULL && u->IsSpawnProtected() == false) {
            return u;
        }
        cell = (cell + 1) % TM_UNITS_PER_PLAYER;
    }
    return NULL;
}

RVA(0x0002ade0, 0x7)
void CCompConAI::Deactivate() {
    m_active = false;
}

RVA(0x0002ae00, 0x42e)
b32 CCompConAI::HandleUnitContact(CGrunt* actor, CGrunt* other) {
    if (other->IsEntranceCommitted() == false) {
        return false;
    }
    if (other->IsAnimationAct("J")) {
        return false;
    }
    if (other->IsAnimationAct("C")) {
        return false;
    }
    if (other->IsAnimationAct("R")) {
        return false;
    }
    if (other->IsAnimationAct("G")) {
        return false;
    }
    if (other->IsAnimationAct("L")) {
        return false;
    }
    if (other->GetPowerupType() == GRUNT_GHOST) {
        return false;
    }
    if (other->IsSpawnProtected() != false) {
        return false;
    }
    i32 roll = GetRandom(3);
    if (actor->GetCarriedToyType() != PICKUP_NONE && roll == 0) {
        CDynamic* ul = other->GetSpriteObject();
        if (actor->IsPtInToyAA(ul->m_screenX, ul->m_screenY) != 0) {
            if (actor->GetCarriedToyType() == PICKUP_SCROLL) {
                CDynamic* tl = actor->GetSpriteObject();
                m_gruntMgr->UseToy(
                    actor->GetPlayerIndex(),
                    actor->GetUnitIndex(),
                    tl->m_screenX,
                    tl->m_screenY
                );
            } else {
                CDynamic* ul2 = other->GetSpriteObject();
                m_gruntMgr->UseToy(
                    actor->GetPlayerIndex(),
                    actor->GetUnitIndex(),
                    ul2->m_screenX,
                    ul2->m_screenY
                );
            }
            return true;
        }
    }
    CDynamic* ul3 = other->GetSpriteObject();
    actor->AttackGrunt(
        other->GetPlayerIndex(),
        other->GetUnitIndex(),
        ul3->m_screenX,
        ul3->m_screenY
    );
    if (actor->GetEquippedToolType() != PICKUP_TIMEBOMB) {
        return true;
    }

    i32 goalY = ScreenTile(actor).y;
    i32 goalX = ScreenTile(actor).x;
    goalY += GetRandom(9) - 5;
    goalX += GetRandom(9) - 5;
    CRect box(
        actor->GetCurLocation().x - 5,
        actor->GetCurLocation().y - 5,
        actor->GetCurLocation().x + 5,
        actor->GetCurLocation().y + 5
    );
    m_mapMgr->SetClipRect(&box);
    RouteUnitTo(
        actor,
        goalX,
        goalY,
        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES) | BRICKZ_CELL_OCCUPIED,
        0,
        0
    );
    m_mapMgr->SetClipRect(NULL);
    return true;
}

RVA(0x0002b420, 0x419)
b32 CCompConAI::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_active, sizeof(m_active));
    ar->Write(&m_playerIndex, sizeof(m_playerIndex));
    ar->Write(&m_unusedOne, sizeof(m_unusedOne));
    ar->Write(&m_unusedLimit1, sizeof(m_unusedLimit1));
    ar->Write(&m_unusedLimit2, sizeof(m_unusedLimit2));
    ar->Write(&m_unusedLimit3, sizeof(m_unusedLimit3));
    ar->Write(&m_unusedChance1, sizeof(m_unusedChance1));
    ar->Write(&m_defenderChance, sizeof(m_defenderChance));
    ar->Write(&m_unusedSaved1, sizeof(m_unusedSaved1));
    ar->Write(&m_unusedSaved2, sizeof(m_unusedSaved2));
    ar->Write(&m_unusedSaved3, sizeof(m_unusedSaved3));
    ar->Write(&m_unusedSaved4, sizeof(m_unusedSaved4));
    ar->Write(&m_unusedSaved5, sizeof(m_unusedSaved5));
    ar->Write(&m_gruntCreationTime, sizeof(m_gruntCreationTime));
    ar->Write(&m_resourceCreationTime, sizeof(m_resourceCreationTime));
    ar->Write(&m_spawnLastFire, sizeof(m_spawnLastFire));
    ar->Write(&m_lastResourceTime, sizeof(m_lastResourceTime));
    ar->Write(&m_spawnTimer, sizeof(m_spawnTimer));
    ar->Write(&m_resourceTimer, sizeof(m_resourceTimer));
    ar->Write(&m_gauntletzChance, sizeof(m_gauntletzChance));
    ar->Write(&m_shovelzChance, sizeof(m_shovelzChance));
    ar->Write(&m_spyzChance, sizeof(m_spyzChance));
    ar->Write(&m_brickzChance, sizeof(m_brickzChance));
    ar->Write(&m_gooberzChance, sizeof(m_gooberzChance));
    ar->Write(&m_gruntRatio, sizeof(m_gruntRatio));
    ar->Write(&m_unusedChance2, sizeof(m_unusedChance2));
    ar->Write(&m_defenderSearchRadiusX, sizeof(m_defenderSearchRadiusX));
    ar->Write(&m_defenderSearchRadiusY, sizeof(m_defenderSearchRadiusY));
    ar->Write(&m_idleRouteLimitX, sizeof(m_idleRouteLimitX));
    ar->Write(&m_idleRouteLimitY, sizeof(m_idleRouteLimitY));
    ar->Write(&m_unusedDelay, sizeof(m_unusedDelay));
    ar->Write(&m_idleAttackWaypointDelay, sizeof(m_idleAttackWaypointDelay));
    ar->Write(&m_defenderTargetMaxDistance, sizeof(m_defenderTargetMaxDistance));
    ar->Write(&m_unusedChance3, sizeof(m_unusedChance3));
    ar->Write(&m_idleWanderRangeX, sizeof(m_idleWanderRangeX));
    ar->Write(&m_idleWanderRangeY, sizeof(m_idleWanderRangeY));
    ar->Write(&m_targetRerouteDelay, sizeof(m_targetRerouteDelay));
    ar->Write(&m_idleRerouteDelay, sizeof(m_idleRerouteDelay));
    ar->Write(&m_advanceRouteDelay, sizeof(m_advanceRouteDelay));
    ar->Write(&m_assignedTargetMaxDistance, sizeof(m_assignedTargetMaxDistance));
    ar->Write(&m_gooPuddleSearchDelay, sizeof(m_gooPuddleSearchDelay));
    ar->Write(&m_inactiveTargetRerouteDelay, sizeof(m_inactiveTargetRerouteDelay));
    ar->Write(&m_nearbyRouteSearchDelay, sizeof(m_nearbyRouteSearchDelay));
    ar->Write(&m_baseTile, sizeof(m_baseTile));
    ar->Write(&m_unusedSaved6, sizeof(m_unusedSaved6));
    ar->Write(&m_unusedValueIndex, sizeof(m_unusedValueIndex));
    ar->Write(&m_roundRobinTick, sizeof(m_roundRobinTick));
    ar->Write(&m_claimDelay, sizeof(m_claimDelay));
    ar->Write(&m_claimTimer, sizeof(m_claimTimer));
    ar->Write(&m_claimLastFire, sizeof(m_claimLastFire));

    u32 i;
    u32 n = m_unusedValues1.GetSize();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        DWORD v = m_unusedValues1[i];
        ar->Write(&v, sizeof(v));
    }

    n = m_unusedValues2.GetSize();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        DWORD v = m_unusedValues2[i];
        ar->Write(&v, sizeof(v));
    }

    for (i32 k = 0; k < 4; k++) {
        ar->Write(&m_unusedSavedValues[k], sizeof(m_unusedSavedValues[k]));
    }

    n = GetAttackWaypointCount();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        ar->Write(GetAttackWaypoint(i), sizeof(CPoint));
    }

    n = m_spawnTiles.GetSize();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        ar->Write(m_spawnTiles[i], sizeof(CPoint));
    }
    return true;
}

RVA(0x0002b950, 0x513)
b32 CCompConAI::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_active, sizeof(m_active));
    ar->Read(&m_playerIndex, sizeof(m_playerIndex));
    ar->Read(&m_unusedOne, sizeof(m_unusedOne));
    ar->Read(&m_unusedLimit1, sizeof(m_unusedLimit1));
    ar->Read(&m_unusedLimit2, sizeof(m_unusedLimit2));
    ar->Read(&m_unusedLimit3, sizeof(m_unusedLimit3));
    ar->Read(&m_unusedChance1, sizeof(m_unusedChance1));
    ar->Read(&m_defenderChance, sizeof(m_defenderChance));
    ar->Read(&m_unusedSaved1, sizeof(m_unusedSaved1));
    ar->Read(&m_unusedSaved2, sizeof(m_unusedSaved2));
    ar->Read(&m_unusedSaved3, sizeof(m_unusedSaved3));
    ar->Read(&m_unusedSaved4, sizeof(m_unusedSaved4));
    ar->Read(&m_unusedSaved5, sizeof(m_unusedSaved5));
    ar->Read(&m_gruntCreationTime, sizeof(m_gruntCreationTime));
    ar->Read(&m_resourceCreationTime, sizeof(m_resourceCreationTime));
    ar->Read(&m_spawnLastFire, sizeof(m_spawnLastFire));
    ar->Read(&m_lastResourceTime, sizeof(m_lastResourceTime));
    ar->Read(&m_spawnTimer, sizeof(m_spawnTimer));
    ar->Read(&m_resourceTimer, sizeof(m_resourceTimer));
    ar->Read(&m_gauntletzChance, sizeof(m_gauntletzChance));
    ar->Read(&m_shovelzChance, sizeof(m_shovelzChance));
    ar->Read(&m_spyzChance, sizeof(m_spyzChance));
    ar->Read(&m_brickzChance, sizeof(m_brickzChance));
    ar->Read(&m_gooberzChance, sizeof(m_gooberzChance));
    ar->Read(&m_gruntRatio, sizeof(m_gruntRatio));
    ar->Read(&m_unusedChance2, sizeof(m_unusedChance2));
    ar->Read(&m_defenderSearchRadiusX, sizeof(m_defenderSearchRadiusX));
    ar->Read(&m_defenderSearchRadiusY, sizeof(m_defenderSearchRadiusY));
    ar->Read(&m_idleRouteLimitX, sizeof(m_idleRouteLimitX));
    ar->Read(&m_idleRouteLimitY, sizeof(m_idleRouteLimitY));
    ar->Read(&m_unusedDelay, sizeof(m_unusedDelay));
    ar->Read(&m_idleAttackWaypointDelay, sizeof(m_idleAttackWaypointDelay));
    ar->Read(&m_defenderTargetMaxDistance, sizeof(m_defenderTargetMaxDistance));
    ar->Read(&m_unusedChance3, sizeof(m_unusedChance3));
    ar->Read(&m_idleWanderRangeX, sizeof(m_idleWanderRangeX));
    ar->Read(&m_idleWanderRangeY, sizeof(m_idleWanderRangeY));
    ar->Read(&m_targetRerouteDelay, sizeof(m_targetRerouteDelay));
    ar->Read(&m_idleRerouteDelay, sizeof(m_idleRerouteDelay));
    ar->Read(&m_advanceRouteDelay, sizeof(m_advanceRouteDelay));
    ar->Read(&m_assignedTargetMaxDistance, sizeof(m_assignedTargetMaxDistance));
    ar->Read(&m_gooPuddleSearchDelay, sizeof(m_gooPuddleSearchDelay));
    ar->Read(&m_inactiveTargetRerouteDelay, sizeof(m_inactiveTargetRerouteDelay));
    ar->Read(&m_nearbyRouteSearchDelay, sizeof(m_nearbyRouteSearchDelay));
    ar->Read(&m_baseTile, sizeof(m_baseTile));
    ar->Read(&m_unusedSaved6, sizeof(m_unusedSaved6));
    ar->Read(&m_unusedValueIndex, sizeof(m_unusedValueIndex));
    ar->Read(&m_roundRobinTick, sizeof(m_roundRobinTick));
    ar->Read(&m_claimDelay, sizeof(m_claimDelay));
    ar->Read(&m_claimTimer, sizeof(m_claimTimer));
    ar->Read(&m_claimLastFire, sizeof(m_claimLastFire));

    u32 i;
    i32 j;
    int count;
    DWORD tmp;

    ar->Read(&count, sizeof(count));
    m_unusedValues1.RemoveAll();
    m_unusedValues1.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        ar->Read(&tmp, sizeof(tmp));
        m_unusedValues1[i] = tmp;
    }

    ar->Read(&count, sizeof(count));
    m_unusedValues2.RemoveAll();
    m_unusedValues2.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        ar->Read(&tmp, sizeof(tmp));
        m_unusedValues2[i] = tmp;
    }

    for (i32 k = 0; k < 4; k++) {
        ar->Read(&m_unusedSavedValues[k], sizeof(m_unusedSavedValues[k]));
    }

    for (j = 0; j < GetAttackWaypointCount(); j++) {
        CPoint* q = GetAttackWaypoint(j);
        if (q != NULL) {
            g_coordPool.Push(q);
        }
    }
    m_attackWaypoints.RemoveAll();
    ar->Read(&count, sizeof(count));
    m_attackWaypoints.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        CPoint* payload = g_coordPool.Pop();
        ar->Read(payload, sizeof(CPoint));
        m_attackWaypoints[i] = payload;
    }

    for (j = 0; j < m_spawnTiles.GetSize(); j++) {
        CPoint* q = static_cast<CPoint*>(m_spawnTiles[j]);
        if (q != NULL) {
            g_coordPool.Push(q);
        }
    }
    m_spawnTiles.RemoveAll();
    ar->Read(&count, sizeof(count));
    m_spawnTiles.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        CPoint* payload = g_coordPool.Pop();
        ar->Read(payload, sizeof(CPoint));
        m_spawnTiles[i] = payload;
    }
    return true;
}

RVA(0x0002bfc0, 0x8a)
b32 CCompConAI::Archive(CArchiver* ar, i32 mode, u32, long) {
    switch (mode) {
        case SERIAL_SAVE:
            if (this->Save(ar) == false) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (this->Load(ar) == false) {
                return false;
            }
            break;
    }

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_blockedVoiceTiming);
    return true;
}

RVA(0x0002c080, 0x8)
b32 CCompConAI::AcceptAlways(CGrunt*) {
    return true;
}

RVA(0x0002c0a0, 0x78)
b32 CCompConAI::QueueForTool(CGrunt* unit, PickupType tool) {
    if (unit->GetAiState() == AISTATE_RETURN) {
        return true;
    }
    m_claimTimer = 0;
    unit->SetAiState(AISTATE_RETURN);
    unit->SetDefenderPickupType(tool);
    CGrunt** units = m_gruntMgr->PlayerUnits(m_playerIndex);
    i32 count = 0;
    for (i32 k = 0; k < TM_UNITS_PER_PLAYER; k++) {
        CGrunt* p = units[k];
        if (p != NULL && unit != p && p->GetAiState() == AISTATE_RETURN) {
            count++;
        }
    }
    unit->SetDefenderQueuePosition(count);
    return true;
}

RVA(0x0002c140, 0x420)
b32 CCompConAI::RouteToNearbyPickup(CGrunt* unit) {
    if (unit->GetPowerupType() != GRUNT_NORMAL) {
        return false;
    }
    if (unit->GetEquippedToolType() != PICKUP_NONE) {
        return false;
    }

    CRect box(
        unit->GetCurLocation().x - 3,
        unit->GetCurLocation().y - 3,
        unit->GetCurLocation().x + 4,
        unit->GetCurLocation().y + 4
    );
    m_mapMgr->SetClipRect(&box);

    CDynamicMgr* coll = m_game->World()->GetDynamicMgr();
    CSprite* g = coll->GetFirstSprite();
    while (g != NULL) {
        if (g->GetLogicRecord()->GetDispatch() == &InGameIcon && !g->IsHidden()) {
            b32 special = false;

            switch (static_cast<PickupType>(g->GetSmarts())) {
                case PICKUP_HEALTH1:
                    special = true;
                    break;
                case PICKUP_HEALTH2:
                    special = true;
                    break;
                case PICKUP_HEALTH3:
                    special = true;
                    break;
                case PICKUP_GHOST:
                    special = true;
                    break;
                case PICKUP_SUPERSPEED:
                    special = true;
                    break;
                case PICKUP_INVULNERABILITY:
                    special = true;
                    break;
                case PICKUP_CONVERSION:
                    special = true;
                    break;
                case PICKUP_DEATHTOUCH:
                    special = true;
                    break;
                case PICKUP_ROIDZ:
                    special = true;
                    break;
                case PICKUP_REACTIVEARMOR:
                    special = true;
                    break;
                case PICKUP_RANDOMCOLORZ:
                    special = true;
                    break;
                case PICKUP_SCREENSHAKE:
                    special = true;
                    break;
                case PICKUP_BLACKSCREEN:
                    special = true;
                    break;
                case PICKUP_MINICAM:
                    special = true;
                    break;
            }
            i32 gx = g->m_screenX >> TILE_SHIFT_PX;
            i32 gy = g->m_screenY >> TILE_SHIFT_PX;
            CPoint wpt(gx, gy);
            if (box.PtInRect(wpt)) {
                if (special != false && unit->GetPowerupType() == GRUNT_NORMAL) {
                    if (RouteUnitTo(
                            unit,
                            gx,
                            gy,
                            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                | BRICKZ_CELL_OCCUPIED,
                            0,
                            0
                        )
                        != false) {
                        m_mapMgr->SetClipRect(NULL);
                        return true;
                    }
                } else {
                    if (unit->GetEquippedToolType() == PICKUP_NONE) {
                        if (RouteUnitTo(
                                unit,
                                gx,
                                gy,
                                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                    | BRICKZ_CELL_OCCUPIED,
                                0,
                                0
                            )
                            != false) {
                            m_mapMgr->SetClipRect(NULL);
                            return true;
                        }
                    }
                }
            }
        }

        g = m_game->World()->GetDynamicMgr()->GetNextSprite();
    }
    m_mapMgr->SetClipRect(NULL);
    return false;
}

// @identity-TODO BattlezMapConfigAcceptAlwaysArg - the surviving external
// thunk and `ret 4` prove one callee-popped dword, but no use survives to prove
// the original symbol name or whether this was a member.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0002c670, 0x8)
i32 __stdcall BattlezMapConfigAcceptAlwaysArg(i32) {
    return 1;
}

inline void CCompConAI::UseToolAt(CGrunt* unit, const CPoint& tile) {
    m_gruntMgr->UseTool(
        unit->GetPlayerIndex(),
        unit->GetUnitIndex(),
        (tile.x << TILE_SHIFT_PX) + TILE_HALF_PX,
        (tile.y << TILE_SHIFT_PX) + TILE_HALF_PX
    );
}

RVA(0x0002c690, 0xdb4)
b32 CCompConAI::ResolveArrival(CGrunt* g) {
    CPtrList* coordList = g->GetCoordList();
    if (RepathAroundBlockedTiles(g)) {
        return true;
    }
    if (coordList->IsEmpty()) {
        return false;
    }

    CPoint first = *static_cast<CPoint*>(coordList->GetHead());

    MapCell dest = m_mapMgr->CellAt(g->GetCurLocation().x, g->GetCurLocation().y);
    i32 ownFlags = m_mapMgr->CellAt(first.x, first.y).m_flags;

    i32 maskFlags = ownFlags & BRICKZ_CELL_UNOCCUPIED_MASK;
    PickupType type = ACTIVE_OR_SAVED_TOOL(g);

    if ((dest.m_flags & IDX(CELL_FLAG_SPIKES)) && g->GetAiState() == AISTATE_RETURN
        && SAVED_OR_ACTIVE_TOOL(g) != PICKUP_GRAVITYBOOTZ) {
        if (ownFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
            CRect scan(
                g->GetCurLocation().x - 1,
                ScreenTile(g).y - 1,
                g->GetCurLocation().x + 2,
                g->GetCurLocation().y + 2
            );
            m_mapMgr->SetClipRect(&scan);

            // Byte-evidenced: one rectangle, copied member by member.
            static_cast<RECT&>(scan) = m_mapMgr->GetSearchBounds();

            // Retail bug: the grunt is sent to the distance between two tiles, taken as a tile. It
            // should be sent to a tile.
            if (g->MoveToTile(
                    (g->GetLocation().x >> TILE_SHIFT_PX) - first.x,
                    g->GetCurLocation().y - first.y,
                    0,
                    BATTLEZ_BLOCKED_TERRAIN | BRICKZ_CELL_OCCUPIED,
                    1,
                    0
                )
                == 0) {
                for (; scan.top < scan.bottom; scan.top++) {
                    MapCell* rowCell = &m_mapMgr->CellAtUnchecked(scan.left, scan.top);
                    for (i32 scanCol = scan.left; scanCol < scan.right; scanCol++) {
                        CPtrList path(10);
                        // Retail bug: the cell is not moved on with the column, so each column asks for the
                        // first cell of its row. It should ask for its own.
                        if (!(rowCell->m_flags & BRICKZ_CELL_OCCUPIED)) {
                            if (m_mapMgr->FindPathWithEndpointOverrides(
                                    g->GetScreenTileX(),
                                    g->GetScreenTileY(),
                                    scanCol,
                                    scan.top,
                                    &path,
                                    0,
                                    IDX(CELL_FLAG_SOLID | CELL_FLAG_DEATH | CELL_FLAG_WATER
                                        | CELL_FLAG_SPIKES | CELL_FLAG_SINK_HAZARD
                                        | CELL_FLAG_GAUNTLET_BRICK)
                                        | BRICKZ_CELL_OCCUPIED,
                                    0
                                ) != 0
                                && !path.IsEmpty()) {
                                RECYCLE_HEAD_COORD(path)
                                if (!path.IsEmpty()) {
                                    g->DeletePathList();
                                    POSITION step = path.GetHeadPosition();
                                    while (step != NULL) {
                                        g->AddTailCoord(static_cast<CPoint*>(path.GetNext(step)));
                                    }
                                    CPoint nt = *g->GetTailCoord();
                                    SET_TILE_CENTER_PIXEL_PAIR(
                                        g->m_destinationPx.x,
                                        g->m_destinationPx.y,
                                        nt.x,
                                        nt.y
                                    )
                                    m_mapMgr->SetClipRect(NULL);
                                    return true;
                                }
                            }
                        }
                    }
                }
            }
        }

        m_mapMgr->SetClipRect(NULL);
    }

    if ((dest.m_flags & IDX(CELL_FLAG_SWITCH)) && g->GetBattlezTask() != BZTASK_SEEK_SWITCH) {
        i32 keyHi = g->GetScreenTileX();
        CPoint tp = g->GetLocation();
        ScreenTile(&tp);
        i32 key = CellKey(keyHi, tp.y);
        CTileTriggerSwitchLogic* r = m_tileTriggers->GetTriggerSwitchFromID(key, TRIGID_ANY);
        if (r->GetType() == TRIGID_HOLD_SWITCH) {
            g->SetAiState(AISTATE_SEEK);
            g->DeletePathList();
            g->SetBattlezTask(BZTASK_SEEK_SWITCH);
            g->ResetDwell();
            return false;
        }
    }

    if ((maskFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) && type == PICKUP_BRICK
        && g->GetBattlezTask() == BZTASK_CARRY_BRICK) {
        UseToolAt(g, first);
        g->DeletePathList();
        return false;
    }

    if ((maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) && type == PICKUP_BRICK
        && g->GetBattlezTask() == BZTASK_CARRY_BRICK) {
        if (m_mapMgr->CellTypeAt(first.x, first.y) != TILEKIND_GAUNTLET_BRICK_C) {
            UseToolAt(g, first);
            g->DeletePathList();
            return false;
        }
        g->DeletePathList();
        return false;
    }

    if (maskFlags & IDX(CELL_FLAG_TOGGLE_BRIDGE)) {
        return true;
    }

    if (maskFlags & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)) {
        if (RouteToLinkedSwitch(g, first) != false) {
            return true;
        }
        QueueForTool(g, PICKUP_TOOB);
    }

    if (maskFlags & IDX(CELL_FLAG_BREAKABLE)) {
        PickupType er = g->GetActivePickupType();
        if (g->ResolveEquippedToolType(er) == PICKUP_BOMB
            || g->ResolveEquippedToolType(er) == PICKUP_TIMEBOMB) {
            if (g->ResolveEquippedToolType(er) == PICKUP_BOMB) {
                UseToolAt(g, first);
                return true;
            }
            if (g->ResolveEquippedToolType(er) == PICKUP_TIMEBOMB) {
                for (i32 row = first.y - 1; row < first.y + 2; row++) {
                    for (i32 col = first.x - 1; col < first.x + 2; col++) {
                        if (m_mapMgr->IsValidTile(CPoint(col, row))) {
                            i32 cf = m_mapMgr->CellFlagsAt(col, row);
                            if (cf & BRICKZ_BLOCKED_MASK) {
                                return true;
                            }
                            if (g->IsPtInToolAA(
                                    (col << TILE_SHIFT_PX) + TILE_HALF_PX,
                                    (row << TILE_SHIFT_PX) + TILE_HALF_PX
                                )
                                != 0) {
                                UseToolAt(g, CPoint(col, row));
                            }
                            // Retail bug: this leaves with the first tile of the map, so the other eight are
                            // never looked at. It should leave only when the bomb was used.
                            return true;
                        }
                    }
                }
            }
        }
    }

    if (maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
        PickupType t = g->GetEquippedToolType();
        if (t == PICKUP_SPY) {
            CBrickzLogic* r = m_tileTriggers->FindBrickStackAt(first.x, first.y);
            if (r != NULL) {
                if (r->IsRevealedToPlayer(m_playerIndex) != 0) {
                    g->DeletePathList();
                    ResolveTileClaim(g, first, true);
                    return true;
                }
                UseToolAt(g, first);
                return true;
            }
        }
    }

    if (maskFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) {
        PickupType t = g->GetEquippedToolType();
        if (t == PICKUP_SPY) {
            g->DeletePathList();
            ResolveTileClaim(g, first, true);
            return true;
        }
    }

    if (maskFlags & IDX(CELL_FLAG_BREAKABLE)) {
        PickupType t = g->GetEquippedToolType();
        if (t == PICKUP_GAUNTLETZ) {
            if (maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
                CBrickzLogic* r = m_tileTriggers->FindBrickStackAt(first.x, first.y);
                if (r != NULL) {
                    BrickTileId k = r->GetBrickTile();
                    if (r->IsRevealedToPlayer(m_playerIndex) != 0) {
                        if (k == BRICKTILE_GOLD_1 || k == BRICKTILE_GOLD_2_TOP
                            || k == BRICKTILE_GOLD_3_TOP) {
                            ResolveTileClaim(g, first, false);
                        }
                    } else {
                        if (k == BRICKTILE_GOLD_1 || k == BRICKTILE_GOLD_2_TOP
                            || k == BRICKTILE_GOLD_3_TOP) {
                            m_play->GetTileTriggers()
                                ->RevealTileContents(first.x, first.y, m_playerIndex);
                        }
                    }
                }
            }
            UseToolAt(g, first);
            return false;
        }
        if (t == PICKUP_TIMEBOMB || t == PICKUP_BOMB) {
            return true;
        }
        b32 flag = true;
        if (t == PICKUP_BRICK && (maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK))) {
            flag = false;
        }
        if (t == PICKUP_SPY && (maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK))) {
            flag = false;
        }
        if (flag == false) {
            return true;
        }
        QueueForTool(g, PICKUP_GAUNTLETZ);
        return false;
    }

    if (maskFlags & IDX(CELL_FLAG_REVEALED_POWERUP)) {
        PickupType er2 = g->GetActivePickupType();
        if (g->ResolveEquippedToolType(er2) != PICKUP_WINGZ) {
            if (g->ResolveEquippedToolType(er2) == PICKUP_SHOVEL) {
                UseToolAt(g, first);
                return false;
            }
            QueueForTool(g, PICKUP_SHOVEL);
            return false;
        }
    }

    SendTeammateToSwitch(g, false, CPoint(0, 0));
    if (PathCrossesSwitch(g) != false) {
        return true;
    }
    {
        PickupType t = g->GetEquippedToolType();
        if (t == PICKUP_WINGZ) {
            return true;
        }
    }
    {
        i32 row = ScreenTile(g).y;
        i32 col = ScreenTile(g).x;
        row = GetRandom(2) + row - 1;
        col = GetRandom(2) + col - 1;
        if (!m_mapMgr->IsValidTile(CPoint(col, row))) {
            return true;
        }
        i32 c0 = m_mapMgr->CellFlagsAt(col, row);
        i32 c1 =
            m_mapMgr->CellFlagsAt(col, row) & (BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH));
        if (c1 & BRICKZ_CELL_OCCUPIED) {
            return true;
        }
        if (c1) {
            return true;
        }
        if (c0 & BRICKZ_CELL_OCCUPIED) {
            return true;
        }
        g->MoveToTile(col, row, 0, BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH), 1, 0);
    }
    return true;
}

DATA(0x0022b6dc)
b32 g_battlezClaimSearchActive;

RVA_DYNINIT(0x0002d7c0, 0x5, g_battlezClaimTarget)
RVA_DYNINIT(0x0002d7e0, 0x1, g_battlezClaimTarget)
DATA(0x0022b730)
CPoint g_battlezClaimTarget;

inline void CCompConAI::SetClaimTarget(POINT cell) {
    g_battlezClaimSearchActive = false;
    g_battlezClaimTarget = cell;
}

static inline b32 CanClaimDiagonal(const CMapMgr* grid, i32 x, i32 y) {
    return grid->IsValidTile(x, y) && grid->IsClaimCandidate(x, y);
}

RVA(0x0002d800, 0x605)
void CCompConAI::ClaimTilesAround(CGrunt* unit, POINT cell, b32 requireUnoccupied) {
    if (g_battlezClaimSearchActive == false) {
        return;
    }
    const MapCellFlags blocked = CELL_FLAG_SOLID | CELL_FLAG_DEATH | CELL_FLAG_GAUNTLET_BRICK;
    i32 flags = m_mapMgr->m_rows[cell.y][cell.x].m_flags;
    if (flags & IDX(CELL_FLAG_HIDDEN_POWERUP)) {
        CPtrList powerupPath(10);
        CPoint start = ScreenTile(unit);
        if (m_mapMgr->FindPathWithEndpointOverrides(
                start.x,
                start.y,
                cell.x,
                cell.y,
                &powerupPath,
                1,
                IDX(blocked | CELL_FLAG_WATER | CELL_FLAG_SINK_HAZARD),
                0
            )
            != 0) {
            SetClaimTarget(cell);
            RecycleCoordList(powerupPath);
            return;
        }
    }
    if (flags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
        CBrickzLogic* stack = m_tileTriggers->FindBrickStackAt(cell.x, cell.y);
        if (requireUnoccupied != false) {
            if (stack != NULL && stack->IsRevealedToPlayer(m_playerIndex) == 0) {
                CPtrList hiddenPath(10);
                CPoint start = ScreenTile(unit);
                if (m_mapMgr->FindPathWithEndpointOverrides(
                        start.x,
                        start.y,
                        cell.x,
                        cell.y,
                        &hiddenPath,
                        1,
                        IDX(blocked),
                        0
                    )
                    != 0) {
                    SetClaimTarget(cell);
                    RecycleCoordList(hiddenPath);
                }
            }
        } else if (stack != NULL) {
            BrickTileId id = stack->GetBrickTile();
            b32 candidate = false;
            if (stack->IsRevealedToPlayer(m_playerIndex) == false) {
                candidate = true;
            }
            if (stack->IsRevealedToPlayer(m_playerIndex) != false) {
                if (id == BRICKTILE_RED_1 || id == BRICKTILE_RED_2_TOP || id == BRICKTILE_RED_3_TOP
                    || id == BRICKTILE_BLACK_1 || id == BRICKTILE_BLACK_2_TOP
                    || id == BRICKTILE_BLACK_3_TOP || id == BRICKTILE_BLUE_1
                    || id == BRICKTILE_BLUE_2_TOP || id == BRICKTILE_BLUE_3_TOP
                    || id == BRICKTILE_BROWN_1 || id == BRICKTILE_BROWN_2
                    || id == BRICKTILE_BROWN_3) {
                    candidate = true;
                }
            }
            if (candidate != false) {
                CPtrList brickPath(10);
                CPoint start = ScreenTile(unit);
                if (m_mapMgr->FindPathWithEndpointOverrides(
                        start.x,
                        start.y,
                        cell.x,
                        cell.y,
                        &brickPath,
                        1,
                        IDX(blocked),
                        0
                    )
                    != 0) {
                    if (!brickPath.IsEmpty()) {
                        SetClaimTarget(cell);
                        RecycleCoordList(brickPath);
                    }
                }
            }
        }
    }

    m_mapMgr->m_rows[cell.y][cell.x].m_flags |= IDX(CELL_FLAG_CLAIM_VISITED);

    i32 left = cell.x - 1;
    i32 right = cell.x + 1;
    i32 above = cell.y - 1;
    i32 below = cell.y + 1;
    if (static_cast<u32>(left) < m_mapMgr->m_width && m_mapMgr->IsClaimCandidate(left, cell.y)) {
        POINT next = {left, cell.y};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
    if (static_cast<u32>(right) < m_mapMgr->m_width && m_mapMgr->IsClaimCandidate(right, cell.y)) {
        POINT next = {right, cell.y};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
    // Retail bug: the rows, too, are held against the width of the map. On a map that is higher
    // than wide the lower part is never searched, and on one that is wider than high the search
    // can leave the map.
    if (static_cast<u32>(above) < m_mapMgr->m_width && m_mapMgr->IsClaimCandidate(cell.x, above)) {
        POINT next = {cell.x, above};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
    if (static_cast<u32>(below) < m_mapMgr->m_width && m_mapMgr->IsClaimCandidate(cell.x, below)) {
        POINT next = {cell.x, below};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
    if (CanClaimDiagonal(m_mapMgr, right, above)) {
        POINT next = {right, above};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
    if (CanClaimDiagonal(m_mapMgr, right, below)) {
        POINT next = {right, below};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
    if (CanClaimDiagonal(m_mapMgr, left, below)) {
        POINT next = {left, below};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }

    if (CanClaimDiagonal(m_mapMgr, left, above)) {
        POINT next = {left, above};
        ClaimTilesAround(unit, next, requireUnoccupied);
    }
}

RVA(0x0002dfa0, 0x325)
b32 CCompConAI::ResolveTileClaim(CGrunt* unit, CPoint cell, b32 requireUnoccupied) {
    g_battlezClaimSearchActive = true;

    i32 bottom = unit->GetScreenTileY();
    CRect box(
        unit->GetCurLocation().x - 8,
        unit->GetCurLocation().y - 8,
        unit->GetCurLocation().x + 8,
        bottom + 8
    );
    m_mapMgr->SetClipRect(&box);
    // Byte-evidenced: the tile goes over whole, without a copy of its halves.
    ClaimTilesAround(unit, reinterpret_cast<POINT&>(cell), requireUnoccupied);
    b32 searching = g_battlezClaimSearchActive;
    if (searching == false) {
        cell = unit->GetFinalDestination();
        CPoint entranceTile(cell.x >> TILE_SHIFT_PX, cell.y >> TILE_SHIFT_PX);
        b32 restoreEntrance =
            (m_mapMgr->CellFlagsAt(entranceTile.x, entranceTile.y) & IDX(CELL_FLAG_SWITCH)) != 0;
        if (!unit->CoordsEmpty()) {
            CPoint* tail = unit->GetTailCoord();
            if (m_mapMgr->CellFlagsAt(tail->x, tail->y) & IDX(CELL_FLAG_SWITCH)) {
                restoreEntrance = true;
                cell = *tail;
            }
        }
        POINT target = g_battlezClaimTarget;
        unit->MoveToTile(
            target.x,
            target.y,
            0,
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_REVEALED_POWERUP),
            1,
            0
        );
        if (restoreEntrance) {
            unit->SetDestinationPx(cell);
        }
    }

    RECT sweep = m_mapMgr->GetSearchBounds();
    for (i32 c = sweep.left; c < sweep.right; c++) {
        for (i32 r = sweep.top; r < sweep.bottom; r++) {
            m_mapMgr->CellFlagsAtUnchecked(c, r) &= ~IDX(CELL_FLAG_CLAIM_VISITED);
        }
    }

    m_mapMgr->SetClipRect(NULL);
    return true;
}

static inline void FinishRoute(CMapMgr* map, CGrunt* unit) {
    map->SetClipRect(NULL);
    unit->ResetDwell();
}

// @early-stop
RVA(0x0002e3a0, 0x7e1)
b32 CCompConAI::RouteToNearbyEnemy(CGrunt* unit) {
    CRect box(
        unit->GetCurLocation().x - 7,
        unit->GetCurLocation().y - 7,
        unit->GetCurLocation().x + 7,
        unit->GetCurLocation().y + 7
    );

    i32 bestDist = INT_MAX;
    CGrunt* best = NULL;
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        if (player == m_playerIndex) {
            continue;
        }
        for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
            CGrunt* u = m_gruntMgr->UnitAt(player, i);
            if (u == NULL) {
                continue;
            }
            if (u->IsEntranceCommitted() == false || u->IsDeathAnimationStarted() != false
                || u->IsBusy() != false || u->IsInCombat() != false || !u->IsNotAnimationAct("C")
                || !u->IsNotAnimationAct("R") || !u->IsNotAnimationAct("J")
                || !u->IsNotAnimationAct("G") || !u->IsNotAnimationAct("L")) {
                continue;
            }
            if (u->GetPowerupType() == GRUNT_GHOST) {
                continue;
            }
            CPoint c = u->GetCurLocation();
            CPoint wpt(c.x, c.y);
            if (!box.PtInRect(wpt)) {
                continue;
            }
            i32 dx = abs(unit->GetCurLocation().x - u->GetCurLocation().x);
            i32 dy = abs(unit->GetCurLocation().y - u->GetCurLocation().y);
            i32 dist = SquaredDistance(dx, dy);
            if (dist >= bestDist) {
                continue;
            }
            bestDist = dist;
            best = u;
        }
    }
    if (best != NULL) {
        if (static_cast<u32>(unit->GetDwell()) > 100) {
            m_mapMgr->SetClipRect(&box);

            i32 flags = 0;
            if (ACTIVE_OR_SAVED_TOOL(unit) == PICKUP_TOOB) {
                flags = BATTLEZ_ROUTE_TOOB_TRAVERSAL;
            }
            if (ACTIVE_OR_SAVED_TOOL(unit) == PICKUP_WINGZ) {
                flags = BATTLEZ_ROUTE_WINGZ_TRAVERSAL;
            }
            if (ACTIVE_OR_SAVED_TOOL(unit) == PICKUP_SPRING) {
                flags = BATTLEZ_ROUTE_SPRING_TRAVERSAL;
            }
            if (RouteUnitTo(
                    unit,
                    best->GetCurLocation(),
                    BATTLEZ_BLOCKED_TERRAIN
                        | IDX(
                            CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE | CELL_FLAG_SPIKES
                            | CELL_FLAG_TIME_BOMB
                        ),
                    flags,
                    1
                )) {
                if (unit->GetAiState() != AISTATE_RETURN) {
                    unit->SetAiState(AISTATE_SEEK);
                    unit->SetRoutePassableMask(0);
                }
                if (unit->IsEnemyDetectVoicePending() && m_blockedVoiceTiming.Expired()) {
                    unit->SetEnemyDetectVoicePending(false);
                    unit->PlayVoiceInView(VOICE_ENEMYDETECT);
                    m_blockedVoiceTiming.Clear();
                    m_blockedVoiceTiming.Start(ENEMY_DETECT_VOICE_INTERVAL_MS);
                }

                FinishRoute(m_mapMgr, unit);
            } else {
                FinishRoute(m_mapMgr, unit);
                return false;
            }
        }
        return true;
    }
    unit->SetEnemyDetectVoicePending(true);
    return false;
}

RVA(0x0002ed90, 0x5)
b32 CCompConAI::PathToNearbyUnit(CGrunt*) {
    return false;
}

RVA(0x0002edb0, 0x6b4)
b32 CCompConAI::SendTeammateToSwitch(CGrunt* unit, b32 useGivenTile, CPoint tile) {
    if (unit->CoordsEmpty()) {
        return false;
    }
    CPoint target;
    POSITION n = unit->CoordHead();
    b32 found = false;
    if (!useGivenTile) {

        while (n != NULL) {
            CPoint* c = unit->GetNextCoord(n);
            if (c != NULL) {
                MapCell* row = m_mapMgr->m_rows[c->y];
                if (row[c->x].m_flags & IDX(CELL_FLAG_SWITCH)) {
                    found = true;
                    target = *c;
                    break;
                }
            }
        }

        if (found) {
            if (unit->GetAiState() == AISTATE_RETURN) {
                return true;
            }
        }
        if (found) {
            if (IsCoordOccupied(unit, target.x, target.y)) {

                unit->DeletePathList();
                unit->SetAiState(AISTATE_SEEK);
                return true;
            }
        }
        if (found && PathCrossesSwitch(unit)) {

            if (!unit->CoordsEmpty()) {
                CPoint c = *unit->GetHeadCoord();
                i32 word = m_mapMgr->CellFlagsAt(c.x, c.y);
                if (!(word & BRICKZ_CELL_OCCUPIED)) {
                    return true;
                }
            }
        }
    } else {
        found = true;
        target = tile;
    }
    if (!found) {
        return false;
    }
    if (IsCoordOccupied(unit, target.x, target.y)) {
        return false;
    }

    i32 r = GetRandom(TM_UNITS_PER_PLAYER - 1);
    for (i32 scanned = 0; scanned < TM_UNITS_PER_PLAYER; scanned++) {
        CGrunt* cand = m_gruntMgr->UnitAt(m_playerIndex, r);
        if (IsGruntIdle(cand) && cand != unit && cand->GetAiState() != AISTATE_RETURN
            && cand->GetAiState() != AISTATE_RETREAT) {
            i32 dx = abs(ScreenTile(cand).x - ScreenTile(unit).x);
            i32 dy = abs(ScreenTile(cand).y - ScreenTile(unit).y);
            if (SquaredDistance(dx, dy) <= 400) {

                i32 flags = BATTLEZ_ROUTE_OTHER_TOOLS_TRIGGER;
                // Retail bug: the way is searched for cand, but the tool of the grunt that asks
                // for help decides what it may cross. It should be the tool of cand.
                PickupType entranceReason = unit->GetActivePickupType();
                if (unit->ResolveEquippedToolType(entranceReason) == PICKUP_WINGZ) {
                    flags = BATTLEZ_ROUTE_OTHER_TOOLS_TRIGGER_WINGZ;
                }
                if (unit->ResolveEquippedToolType(entranceReason) == PICKUP_TOOB) {
                    flags |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;
                }
                CPtrList list(10);
                CPoint oc = cand->GetCurLocation();
                if (m_mapMgr->FindPathWithEndpointOverrides(
                        oc.x,
                        oc.y,
                        target.x,
                        target.y,
                        &list,
                        1,
                        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE),
                        flags
                    )
                    != 0) {
                    if (!list.IsEmpty()) {
                        RECYCLE_HEAD_COORD(list)
                        if (!list.IsEmpty()) {
                            unit->DeletePathList();
                            cand->DeletePathList();
                            POSITION step = list.GetHeadPosition();
                            while (step != NULL) {
                                cand->AddTailCoord(static_cast<CPoint*>(list.GetNext(step)));
                            }
                            unit->SetAiState(AISTATE_SEEK);
                            cand->SetAiState(AISTATE_RETREAT);
                        }
                    }
                    return true;
                }
                return false;
            }
        }
        r = (r + 1) % TM_UNITS_PER_PLAYER;
    }
    return false;
}

RVA(0x0002f620, 0x871)
b32 CCompConAI::GiveRandomResource(CGrunt* unit) {
    if (unit->IsEntranceCommitted() == false) {
        return false;
    }
    if (unit->IsDeathAnimationStarted() != false) {
        return false;
    }
    if (unit->IsBusy() != false) {
        return false;
    }
    if (unit->IsInCombat() != false) {
        return false;
    }

    if (unit->GetAnimationActName() == "I") {
        return false;
    }
    if (unit->GetAnimationActName() == "G") {
        return false;
    }
    if (unit->GetAnimationActName() == "L") {
        return false;
    }
    if (unit->GetAnimationActName() == "P") {
        return false;
    }
    if (unit->GetAnimationActName() == "J") {
        return false;
    }
    if (unit->GetAnimationActName() == "C") {
        return false;
    }
    if (unit->GetAnimationActName() == "R") {
        return false;
    }

    i32 band = GetRandom(1, m_brickzPct);
    if (band <= m_toolzPct) {

        if (unit->GetEquippedToolType() != PICKUP_NONE) {
            return true;
        }
        i32 roll = GetRandom(1, m_wingzPct);
        PickupType mode;
        if (roll <= m_bombzPct) {
            mode = PICKUP_BOMB;
        } else if (roll <= m_boomerangzPct) {
            mode = PICKUP_BOOMERANG;
        } else if (roll <= m_toolBrickzPct) {
            mode = PICKUP_BRICK;
        } else if (roll <= m_clubzPct) {
            mode = PICKUP_CLUB;
        } else if (roll <= m_gauntletzPct) {
            mode = PICKUP_GAUNTLETZ;
        } else if (roll <= m_glovezPct) {
            mode = PICKUP_GLOVEZ;
        } else if (roll <= m_gooberzPct) {
            mode = PICKUP_GOOBER;
        } else if (roll <= m_gravityBootzPct) {
            mode = PICKUP_GRAVITYBOOTZ;
        } else if (roll <= m_gunHatzPct) {
            mode = PICKUP_GUNHAT;
        } else if (roll <= m_nerfGunzPct) {
            mode = PICKUP_NERFGUN;
        } else if (roll <= m_rockzPct) {
            mode = PICKUP_ROCK;
        } else if (roll <= m_shieldzPct) {
            mode = PICKUP_SHIELD;
        } else if (roll <= m_shovelzPct) {
            mode = PICKUP_SHOVEL;
        } else if (roll <= m_springzPct) {
            mode = PICKUP_SPRING;
        } else if (roll <= m_spyzPct) {
            mode = PICKUP_SPY;
        } else if (roll <= m_swordzPct) {
            mode = PICKUP_SWORD;
        } else if (roll <= m_timeBombzPct) {
            mode = PICKUP_TIMEBOMB;
        } else if (roll <= m_toobzPct) {
            mode = PICKUP_TOOB;
        } else if (roll <= m_wandzPct) {
            mode = PICKUP_WAND;
        } else if (roll <= m_welderzPct) {
            mode = PICKUP_WELDER;
        } else {
            mode = PICKUP_WINGZ;
        }
        PickupType pick = mode;
        if (pick == PICKUP_WARPSTONE) {
            mode = PICKUP_GAUNTLETZ;
        }
        if (mode == PICKUP_BRICK) {

            CGrunt** units = m_gruntMgr->PlayerUnits(m_playerIndex);
            i32 brickCarriers = 0;
            for (i32 s = TM_UNITS_PER_PLAYER; s != 0; s--) {
                CGrunt* u = *units;
                if (u != NULL && u->GetBattlezTask() == BZTASK_CARRY_BRICK) {
                    brickCarriers++;
                }
                units++;
            }
            if (brickCarriers >= 2) {
                return true;
            }
            for (i32 b = 0; b < TM_UNITS_PER_PLAYER; b++) {
                CGrunt* u = m_gruntMgr->UnitAt(m_playerIndex, b);
                if (u == NULL) {
                    continue;
                }
                if (u->GetBattlezTask() != BZTASK_DEFEND) {
                    continue;
                }
                if (u->IsInCombat() != false) {
                    continue;
                }
                // Retail bug: there is no break behind this, so every defender gets a brick at
                // once, although no more than two gruntz are to carry one.
                u->SetAcquireItem(IDX(PICKUP_BRICK), 1, 0, 0, 1);
                u->SetBattlezTask(BZTASK_CARRY_BRICK);
                u->DeletePathList();
            }
            return true;
        }

        if (unit->GetEquippedToolType() == PICKUP_NONE) {
            unit->SetAcquireItem(IDX(mode), 1, 0, 0, 1);
            return true;
        }
        if (mode != PICKUP_TOOB) {
            if (mode == PICKUP_WINGZ) {
                unit->DeletePathList();
            }
        } else {
            unit->DeletePathList();
        }
    }

    if (band <= m_toyzPct) {

        i32 roll = GetRandom(1, m_yoyozPct);
        PickupType mode;
        if (roll <= m_babyWalkerzPct) {
            mode = PICKUP_BABYWALKER;
        } else if (roll <= m_beachBallzPct) {
            mode = PICKUP_BEACHBALL;
        } else if (roll <= m_bigWheelzPct) {
            mode = PICKUP_BIGWHEEL;
        } else if (roll <= m_goKartzPct) {
            mode = PICKUP_GOKART;
        } else if (roll <= m_jackInTheBoxzPct) {
            mode = PICKUP_JACKINTHEBOX;
        } else if (roll <= m_jumpRopezPct) {
            mode = PICKUP_JUMPROPE;
        } else if (roll <= m_pogoStickzPct) {
            mode = PICKUP_POGOSTICK;
        } else if (roll <= m_scrollzPct) {
            mode = PICKUP_SCROLL;
        } else {
            mode = roll > m_squeakToyzPct ? PICKUP_YOYO : PICKUP_SQUEAKTOY;
        }
        unit->SetAcquireItem(IDX(mode), 1, 0, 0, 1);
        return true;
    } else {

        i32 roll = GetRandom(1, m_blackBrickPct);
        PickupType mode;
        if (roll <= m_redBrickPct) {
            mode = PICKUP_REDBRICK;
        } else if (roll <= m_blueBrickPct) {
            mode = PICKUP_BLUEBRICK;
        } else if (roll <= m_goldBrickPct) {
            mode = PICKUP_GOLDBRICK;
        } else {
            mode = PICKUP_BLACKBRICK;
        }
        PickupType pick = mode;
        if (pick >= PICKUP_BRICKZ_FIRST) {
            unit->SetBrickPickupType(mode);
            unit->SetPendingPickupType(PICKUP_INVALID);
        }
        return true;
    }
}

static inline void AdoptBattlezRoute(CGrunt* unit, CPtrList& path) {
    unit->DeletePathList();
    POSITION pos = path.GetHeadPosition();
    while (pos != NULL) {
        CPoint* step = static_cast<CPoint*>(path.GetNext(pos));
        if (step != NULL) {
            unit->m_coordList.AddTail(step);
        }
    }
    path.RemoveAll();
}

RVA(0x000300c0, 0x190)
b32 CCompConAI::RouteUnitTo(
    CGrunt* unit,
    i32 goalCol,
    i32 goalRow,
    i32 blockedMask,
    i32 passableMask,
    i32 clearEndpointFlags
) {
    CPtrList list(10);
    if (unit->GetCurLocation().x == goalCol && unit->GetCurLocation().y == goalRow) {
        return false;
    }
    CPoint start = unit->GetCurLocation();
    if (m_mapMgr->FindPathWithEndpointOverrides(
            start.x,
            start.y,
            goalCol,
            goalRow,
            &list,
            clearEndpointFlags,
            blockedMask,
            passableMask
        ) == 0
        || list.IsEmpty()) {
        return false;
    }
    RECYCLE_HEAD_COORD(list)
    if (list.IsEmpty()) {
        return false;
    }
    AdoptBattlezRoute(unit, list);
    CPoint destination = *unit->GetTailCoord();
    SET_TILE_CENTER_PIXEL_PAIR(
        unit->m_destinationPx.x,
        unit->m_destinationPx.y,
        destination.x,
        destination.y
    )
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000302c0, 0x1ec)
b32 CCompConAI::RouteUnitToGoal(CGrunt* unit, CPoint goal, i32 blockedMask, i32 passableMask) {
    CPtrList list(10);
    if (unit->GetCurLocation().x != goal.x || unit->GetCurLocation().y != goal.y) {
        POSITION next = unit->CoordHead();
        while (next != NULL) {
            CPoint* coord = unit->GetNextCoord(next);
            if (coord != NULL && *coord == goal) {
                break;
            }
        }

        CPoint start = ScreenTile(unit);
        if (m_mapMgr->FindPathWithEndpointOverrides(
                start.x,
                start.y,
                goal.x,
                goal.y,
                &list,
                0,
                blockedMask,
                passableMask
            ) != 0
            && !list.IsEmpty()) {
            RECYCLE_HEAD_COORD(list)
            if (!list.IsEmpty()) {
                if (next != NULL) {
                    POSITION head = unit->CoordHead();
                    if (head != NULL) {
                        // Retail bug: the list itself is given to the pool, again and again, and
                        // head never moves, so this does not end. It should give back the tiles in
                        // front of next.
                        do {
                            CPtrList* listPayload = unit->GetCoordList();
                            if (listPayload != NULL) {
                                g_coordPool.Push(listPayload);
                            }
                        } while (head != next);
                    }
                }

                AdoptBattlezRoute(unit, list);
                return true;
            }
        }
    }
    return false;
}

RVA(0x00030530, 0x56)
b32 CCompConAI::PathCrossesSwitch(CGrunt* unit) {
    if (unit->CoordsEmpty()) {
        return false;
    }
    POSITION node = unit->CoordHead();
    if (node == NULL) {
        return false;
    }
    MapCell** rows = m_mapMgr->m_rows;
    while (node != NULL) {
        CPoint* c = unit->GetNextCoord(node);
        i32 y = c->y;
        i32 x = c->x;
        if (rows[y][x].m_flags & IDX(CELL_FLAG_SWITCH)) {
            return true;
        }
    }
    return false;
}

RVA(0x000305b0, 0x121)
b32 CCompConAI::IsCoordOccupied(CGrunt* selfUnit, i32 qx, i32 qy) {
    CGrunt** units = m_gruntMgr->PlayerUnits(m_playerIndex);
    i32 i = 0;
    for (;;) {
        CGrunt* unit = *units;
        if (unit != NULL && unit != selfUnit && unit->GetBattlezTask() != BZTASK_SEEK_SWITCH) {
            if (!unit->CoordsEmpty()) {
                POSITION node = unit->CoordHead();
                if (node != NULL) {
                    CMapMgr* board = m_mapMgr;
                    for (;;) {
                        CPoint cell = *unit->GetNextCoord(node);
                        i32 tile = board->CellFlagsAt(cell.x, cell.y);
                        if ((tile & IDX(CELL_FLAG_SWITCH)) && cell.x == qx && cell.y == qy) {
                            return true;
                        }
                        if (node == NULL) {
                            break;
                        }
                    }
                }
            }
            CPoint entrance = ScreenTile(unit->GetFinalDestination());
            if (entrance.x == qx && entrance.y == qy) {
                return true;
            }
            CPoint current = ScreenTile(unit);
            if (current.x == qx && current.y == qy) {
                return true;
            }
        }
        i++;
        units++;
        if (i >= TM_UNITS_PER_PLAYER) {
            break;
        }
    }
    return false;
}

RVA(0x00030730, 0x1da)
b32 CCompConAI::AlertToIntruder(i32 intruderPlayer, i32 intruderUnit, i32, i32) {
    if (m_active == false) {
        return false;
    }
    if (intruderPlayer == m_playerIndex) {
        return true;
    }
    CGrunt* intruder = m_gruntMgr->UnitAt(intruderPlayer, intruderUnit);
    if (intruder == NULL) {
        return false;
    }
    if (intruder->GetPowerupType() == GRUNT_GHOST) {
        return false;
    }
    if (intruder->GetBattlezTask() == BZTASK_ADVANCE) {
        // Retail bug: a grunt that advances keeps the player it goes for in its target player
        // index, and its arrival cell is (-1, -1). So it never alarms anyone. The index should be
        // compared.
        if (intruder->ArrivalCell().x != m_playerIndex) {
            return false;
        }
    }
    CPoint target(intruderPlayer, intruderUnit);
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CGrunt* unit = m_gruntMgr->UnitAt(m_playerIndex, i);
        if (unit == NULL) {
            continue;
        }
        b32 assign = true;
        if (unit->GetBattlezTask() == BZTASK_ASSIGNED_TARGET) {
            CPoint arrival = unit->ArrivalCell();
            if (arrival == target) {
                assign = false;
            }
        }
        if (unit->GetBattlezTask() == BZTASK_ASSIGNED_TARGET) {
            CPoint arrival = unit->ArrivalCell();
            if (arrival != target && GetRandom(2) != 0) {
                assign = false;
            }
        }
        if (assign) {
            CPoint current = ScreenTile(unit);
            if (unit->GetBattlezTask() == BZTASK_ADVANCE
                && unit->GetBattlezTargetPlayerIndex() != -1) {
                CPoint marker = m_game->GetPlayer(unit->GetBattlezTargetPlayerIndex())
                                    .GetCompConAI()
                                    ->GetBaseTile();
                i32 dx = marker.x - current.x;
                i32 dy = marker.y - current.y;
                dx = abs(dx);
                dy = abs(dy);

                if (SquaredDistance(dx, dy) <= 25) {
                    assign = false;
                }
            }
        }
        if (assign) {
            unit->SetBattlezTask(BZTASK_ASSIGNED_TARGET);
            unit->SetArrivalCell(target);
            unit->SetAiState(AISTATE_ATTACK);
            unit->SetRouteBlockedMask(
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES)
            );
            unit->SetRoutePassableMask(0);
        }
    }
    return true;
}

RVA(0x00030990, 0x11b)
b32 CCompConAI::ResurrectGrunt(i32 tileX, i32 tileY) {
    i32 occupied = 0;
    CGrunt** units = m_gruntMgr->PlayerUnits(m_playerIndex);
    for (i32 unitsRemaining = TM_UNITS_PER_PLAYER; unitsRemaining != 0; unitsRemaining--) {
        if (*units != NULL) {
            occupied++;
        }
        units++;
    }
    if (occupied >= m_game->GetPlayer(m_playerIndex).GetMaxGruntz()) {
        return false;
    }
    i32 unitIndex = m_gruntMgr->AddGrunt(
        m_playerIndex,
        (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
        (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
        100000,
        GRUNT_ENTRANCE_RESURRECT,
        IDX(m_game->GetPlayer(m_playerIndex).GetColor()),
        0,
        0,
        IDX(AI_BATTLEZ_PATH),
        0,
        0,
        0,
        NULL
    );
    if (unitIndex == -1) {
        return false;
    }
    CGrunt* unit = m_game->GetGruntMgr()->UnitAt(m_playerIndex, unitIndex);
    if (unit == NULL) {
        return false;
    }
    unit->SetAiType(AI_BATTLEZ_PATH);
    UNSET_COORD(unit->m_arrivalCell);
    unit->SetBattlezTargetPlayerIndex(-1);
    UNSET_COORD(unit->m_unusedBattleCell);
    unit->SetAiState(AISTATE_SEEK);
    UNSET_COORD(unit->m_defenderPx);
    unit->SetDefenderPickupType(PICKUP_NONE);
    unit->SetDefenderQueuePosition(0);
    unit->ResetDwell();
    unit->SetEnemyDetectVoicePending(true);
    unit->SetBattlezTask(BZTASK_ADVANCE);
    return true;
}

// @identity-TODO BattlezMapConfigAcceptAlwaysSixArgs - the surviving external
// thunk and `ret 24` prove six callee-popped dwords, but no use survives to
// distinguish a static callback from a six-argument member.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00030b00, 0x8)
i32 __stdcall BattlezMapConfigAcceptAlwaysSixArgs(i32, i32, i32, i32, i32, i32) {
    return 1;
}

RVA(0x00030b20, 0x328)
b32 CCompConAI::RouteToLinkedSwitch(CGrunt* unit, CPoint tile) {
    CPoint best = tile;
    i32 bestDist = INT_MAX;
    CPoint goal = ScreenTile(unit);

    CTileTriggerLogic* cell;

    if (m_mapMgr->CellTypeAt(tile.x, tile.y) == TILEKIND_PYRAMID_LATCH_A) {
        cell = m_tileTriggers->m_pyramidLatchTrigger;
    } else {
        cell = m_tileTriggers->GetTriggerFromID(CellKey(tile.x, tile.y), TRIGID_ANY);
    }
    if (cell != NULL) {

        const i32* p;
        for (p = cell->GetLinkKeys(); p - cell->GetLinkKeys() < 24; p++) {
            i32 node = *p;
            if (node == 0) {
                break;
            }
            CTileTriggerSwitchLogic* rec = m_tileTriggers->GetTriggerSwitchFromID(node, TRIGID_ANY);
            if (rec != NULL) {
                CPoint switchTile = rec->GetTile();
                if (IsCoordOccupied(unit, switchTile.x, switchTile.y) != false) {
                    return true;
                }
            }
        }

        for (p = cell->GetLinkKeys(); p - cell->GetLinkKeys() < 24; p++) {
            i32 node = *p;
            if (node == 0) {
                break;
            }
            CTileTriggerSwitchLogic* rec = m_tileTriggers->GetTriggerSwitchFromID(node, TRIGID_ANY);
            if (rec != NULL) {
                CPoint switchTile = rec->GetTile();
                i32 dx = abs(switchTile.x - goal.x);
                i32 dy = abs(switchTile.y - goal.y);
                i32 dist = SquaredDistance(dx, dy);
                if (dist < bestDist) {
                    best.x = switchTile.x;
                    best.y = switchTile.y;
                    bestDist = dist;
                }
            }
        }
    }
    if (bestDist == INT_MAX) {
        return false;
    }
    if (IsCoordOccupied(unit, best.x, best.y) != false) {
        return false;
    }
    CPtrList list(10);

    i32 flags = BATTLEZ_ROUTE_ALL_TOOLS;
    PickupType er = unit->GetActivePickupType();
    if (unit->ResolveEquippedToolType(er) == PICKUP_WINGZ) {
        flags = BATTLEZ_ROUTE_ALL_TOOLS_WINGZ;
    }
    if (unit->ResolveEquippedToolType(er) == PICKUP_TOOB) {
        flags |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;
    }
    CPoint start = ScreenTile(unit);
    if (m_mapMgr->FindPathWithEndpointOverrides(
            start.x,
            start.y,
            best.x,
            best.y,
            &list,
            1,
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE),
            flags
        )
        != 0) {
        if (!list.IsEmpty()) {
            RECYCLE_HEAD_COORD(list)
            if (!list.IsEmpty()) {

                unit->DeletePathList();

                unit->AppendCoords(list);
                CPoint destination = *unit->GetTailCoord();
                unit->SetDestinationPx(
                    (destination.x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (destination.y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                unit->SetAiState(AISTATE_RETREAT);
                return true;
            }
        }
    } else {
        SendTeammateToSwitch(unit, true, best);
    }
    return false;
}

RVA(0x00030f20, 0x16d)
CPoint CCompConAI::GetRandomWaypoint(CGrunt* unit, i32 targetPlayerIndex) {
    CPoint result;
    if (targetPlayerIndex < 0 || targetPlayerIndex >= PLAYER_SLOT_COUNT) {
        return ScreenTile(unit);
    }
    CPoint current = ScreenTile(unit);
    i32 tileX = current.x;
    i32 tileY = current.y;
    CPtrArray* attackWaypoints =
        m_game->GetPlayer(targetPlayerIndex).GetCompConAI()->GetAttackWaypoints();
    i32 waypointCount = attackWaypoints->GetSize();
    if (waypointCount != 0) {
        i32 waypointIndex = rand() % waypointCount;
        for (i32 attempt = 0; attempt < waypointCount; attempt++) {
            CPoint waypoint = *static_cast<CPoint*>(attackWaypoints->GetAt(waypointIndex));
            b32 available = true;
            for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
                CGrunt* other = m_gruntMgr->UnitAt(m_playerIndex, unitIndex);
                if (other != NULL && !other->CoordsEmpty()) {
                    CPoint otherGoal = *other->GetTailCoord();
                    if (otherGoal == waypoint) {
                        available = false;
                    }
                }
            }
            if (available != false) {
                return waypoint;
            }
            waypointIndex = (waypointIndex + 1) % waypointCount;
        }
        waypointIndex = rand() % waypointCount;
        CPoint* waypoint = static_cast<CPoint*>(attackWaypoints->GetAt(waypointIndex));
        tileX = waypoint->x;
        tileY = waypoint->y;
    }
    result = CPoint(tileX, tileY);
    return result;
}

template CString& zDArray<CString>::operator[](i32 i);
RVA_COMPGEN(0x000310f0, 0x8d, ??A?$zDArray@VCString@@@@QAEAAVCString@@H@Z)

template void FreeNodePool<CPoint>::Push(void* p);
RVA_COMPGEN(0x000311b0, 0x14, ?Push@?$FreeNodePool@VCPoint@@@@QAEXPAX@Z)

RVA(0x000311e0, 0x4c)
POINT CPlane::Align(i32 x, i32 y) {
    POINT result;
    i32 sx = m_shiftX;
    i32 sy = m_shiftY;
    result.x = x >> sx;
    result.y = y >> sy;
    result.x <<= sx;
    result.y <<= sy;
    result.x += m_tileWidthPx / 2;
    result.y += m_tileHeightPx / 2;
    return result;
}

RVA_COMPGEN(0x000312a0, 0x74, ?get@_zdvec@@IAEPAXH@Z)
