#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/BattlezMapConfig.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawChildGroupScanInline.h>
#include <DDrawMgr/DDrawWorkerHost.h>
#include <Globals.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/BattlezGruntInline.h>
#include <Gruntz/BattlezIntervalMs.h>
#include <Gruntz/BattlezRouteInline.h>
#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/BattlezTask.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPoweredStateMacros.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntRouteInline.h>
#include <Gruntz/GruntToolInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/ScanGridMacros.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StaminaPct.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileCollisionKind.h>
#include <Gruntz/TileCoordMacros.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <limits.h>
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

DATA(0x0022b6dc)
b32 g_battlezClaimSearchActive;
DATA(0x0022b730)
i32 g_battlezClaimTargetCol;
DATA(0x0022b734)
i32 g_battlezClaimTargetRow;
DATA(0x0022b738)
i32 g_battlezWandUseChanceDenominator;

// @early-stop
RVA(0x00024dc0, 0x158)
CBattlezAiController::CBattlezAiController() {
    m_playerIndex = 0;
    m_reserved01c = 1;
    m_reserved020 = 64;
    m_reserved024 = 64;
    m_reserved028 = 64;
    m_defenderSearchRadiusX = 5;
    m_defenderSearchRadiusY = 5;
    m_reserved02c = 50;
    m_idleRouteLimitX = 8;
    m_idleRouteLimitY = 8;
    m_idleBurnRandX = 8;
    m_idleBurnRandY = 8;
    m_defenderChance = 50;
    m_reserveBudget = 1000;
    m_moveBudget = 1000;
    m_reserved088 = 50;
    m_reserved0a8 = 50;
    m_gruntCreationTime = 0;
    m_resourceCreationTime = 0;
    m_spawnLastFire = 0;
    m_repickLastFire = 0;
    m_repickTimer = 0;
    m_spawnTimer = 0;
    m_gooPuddleSearchDelay = 3000;
    m_nearbyRouteSearchDelay = 3000;
    m_reserved13c = 0;
    m_roundRobinTick = 0;
    m_reserved09c = 2000;
    m_idleAttackWaypointDelay = 2000;
    m_defenderTargetMaxDistance = 6;
    m_idleRerouteDelay = 2000;
    m_assignedTargetMaxDistance = 10;
    m_inactiveTargetRerouteDelay = 30000;
    m_gruntRatio = 25;
}

RVA(0x00024f80, 0x7d)
CBattlezAiController::~CBattlezAiController() {
    FreeArrays();
}

// @early-stop
RVA(0x00025020, 0x984)
b32 CBattlezAiController::LoadConfig(
    CGruntzMgr* mgr,
    i32 playerIndex,
    BattlezDifficulty difficulty
) {

    m_gruntCreationTime = 0;
    m_spawnTimer = 0;
    m_spawnLastFire = 0;
    m_resourceCreationTime = 0;
    m_repickLastFire = 0;
    m_repickTimer = 0;
    m_game = mgr;
    m_playerIndex = playerIndex;
    m_triggerMgr = mgr->GetTriggerMgr();
    m_tileGrid = mgr->GetTileGrid();
    m_play = static_cast<CPlay*>(mgr->GetCurrentState());
    m_tileTriggers = m_play->GetTileTriggers();
    m_active = true;

    m_gruntCreationTime = g_buteMgr.GetDword("Battlez", "GruntCreationTime", 10000);
    m_resourceCreationTime = g_buteMgr.GetDword("Battlez", "ResourceCreationTime", 10000);
    m_gauntletzChance = g_buteMgr.GetDword("Battlez", "GauntletzChance", 50);
    m_shovelzChance = g_buteMgr.GetDword("Battlez", "ShovelzChance", 50);
    m_spyzChance = g_buteMgr.GetDword("Battlez", "SpyzChance", 50);
    m_brickzChance = g_buteMgr.GetDword("Battlez", "BrickzChance", 50);
    m_gooberzChance = g_buteMgr.GetDword("Battlez", "GooberzChance", 50);
    m_gruntRatio = g_buteMgr.GetDword("Battlez", "GruntRatio", 25);
    m_defenderChance = g_buteMgr.GetDword("Battlez", "DefenderChance", 50);

    for (CGameObject* cur = mgr->World()->ChildGroup()->FirstChild(); cur != NULL;
         cur = mgr->World()->ChildGroup()->NextChild()) {
        if (cur->GetLogicRecord()->GetDispatch() == &DispatchGruntCreationPointLogic
            && cur->GetSmarts() == playerIndex) {
            Coord* slot = g_coordPool.Pop();
            slot->m_x = cur->m_screenX / TILE_SIZE_PX;
            slot->m_y = cur->m_screenY / TILE_SIZE_PX;
            m_spawnTiles.Add(slot);
        }
    }

    for (CGameObject* cur2 = mgr->World()->ChildGroup()->FirstChild(); cur2 != NULL;
         cur2 = mgr->World()->ChildGroup()->NextChild()) {
        if (cur2->GetLogicRecord()->GetDispatch() == &DispatchExitTriggerLogic
            && cur2->GetSmarts() == playerIndex) {
            m_baseTile.m_x = cur2->m_screenX / TILE_SIZE_PX;
            m_baseTile.m_y = cur2->m_screenY / TILE_SIZE_PX;
            break;
        }
    }

    for (CGameObject* cur3 = mgr->World()->ChildGroup()->FirstChild(); cur3 != NULL;
         cur3 = mgr->World()->ChildGroup()->NextChild()) {
        if (cur3->GetLogicRecord()->GetDispatch() == &DispatchWayPointLogic
            && cur3->GetSmarts() == playerIndex) {
            Coord* slot = g_coordPool.Pop();
            slot->m_x = cur3->m_screenX >> TILE_SHIFT_PX;
            slot->m_y = cur3->m_screenY >> TILE_SHIFT_PX;
            m_attackWaypoints.Add(slot);
            cur3->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }

    switch (difficulty) {
        case BZDIFF_EASY: {
            g_buteMgr.GetInt("Battlez", "EasyDifficulty", 100);
            g_battlezWandUseChanceDenominator = 20;
            break;
        }
        case BZDIFF_NORMAL: {
            i32 r = g_buteMgr.GetInt("Battlez", "NormalDifficulty", 50);
            g_battlezWandUseChanceDenominator = 10;
            m_gruntCreationTime = static_cast<u32>(r * (m_gruntCreationTime * 0.01f));
            m_resourceCreationTime = static_cast<u32>(r * (m_resourceCreationTime * 0.01f));
            break;
        }
        case BZDIFF_HARD: {
            i32 r = g_buteMgr.GetInt("Battlez", "HardDifficulty", 25);
            g_battlezWandUseChanceDenominator = 5;
            m_gruntCreationTime = static_cast<u32>(r * (m_gruntCreationTime * 0.01f));
            m_resourceCreationTime = static_cast<u32>(r * (m_resourceCreationTime * 0.01f));
            break;
        }
        default:
            break;
    }

    m_spawnLastFire = 0;
    m_reserved14c = 0;
    {
        i32 rv = rand();
        m_reserved144 = ((rv % 4) + 5) * 125 * 8;
    }
    m_claimTimer = 0;
    m_defenderSearchRadiusX = 6;
    m_defenderSearchRadiusY = 6;
    m_idleRouteLimitX = 6;
    m_idleRouteLimitY = 6;
    m_defenderTargetMaxDistance = 8;
    m_idleBurnRandX = m_tileGrid->GetWidth() / 3;
    m_idleBurnRandY = m_tileGrid->GetWidth() / 3;
    m_assignedTargetMaxDistance = m_tileGrid->GetWidth() >> 2;
    m_roundRobinTick = 0;

    m_toolzPct = g_buteMgr.GetInt("Battlez", "ToolzPercent");
    m_toyzPct = m_toolzPct + g_buteMgr.GetInt("Battlez", "ToyzPercent");
    m_brickzPct = m_toyzPct + g_buteMgr.GetInt("Battlez", "BrickzPercent");
    m_redBrickPct = g_buteMgr.GetInt("Battlez", "RedBrick");
    m_blueBrickPct = m_redBrickPct + g_buteMgr.GetInt("Battlez", "BlueBrick");
    m_goldBrickPct = m_blueBrickPct + g_buteMgr.GetInt("Battlez", "GoldBrick");
    m_blackBrickPct = m_goldBrickPct + g_buteMgr.GetInt("Battlez", "BlackBrick");
    m_babyWalkerzPct = g_buteMgr.GetInt("Battlez", "BabyWalkerz");
    m_beachBallzPct = m_babyWalkerzPct + g_buteMgr.GetInt("Battlez", "BeachBallz");
    m_bigWheelzPct = m_beachBallzPct + g_buteMgr.GetInt("Battlez", "BigWheelz");
    m_goKartzPct = m_bigWheelzPct + g_buteMgr.GetInt("Battlez", "GoKartz");
    m_jackInTheBoxzPct = m_goKartzPct + g_buteMgr.GetInt("Battlez", "JackInTheBoxz");
    m_jumpRopezPct = m_jackInTheBoxzPct + g_buteMgr.GetInt("Battlez", "JumpRopez");
    m_pogoStickzPct = m_jumpRopezPct + g_buteMgr.GetInt("Battlez", "PogoStickz");
    m_scrollzPct = m_pogoStickzPct + g_buteMgr.GetInt("Battlez", "Scrollz");
    m_squeakToyzPct = m_scrollzPct + g_buteMgr.GetInt("Battlez", "SqueakToyz");
    m_yoyozPct = m_squeakToyzPct + g_buteMgr.GetInt("Battlez", "Yoyoz");

    m_bombzPct = g_buteMgr.GetInt("Battlez", "Bombz");
    m_boomerangzPct = m_bombzPct + g_buteMgr.GetInt("Battlez", "Boomerangz");
    m_toolBrickzPct = m_boomerangzPct + g_buteMgr.GetInt("Battlez", "Brickz");
    m_clubzPct = m_toolBrickzPct + g_buteMgr.GetInt("Battlez", "Clubz");
    m_gauntletzPct = m_clubzPct + g_buteMgr.GetInt("Battlez", "Gauntletz");
    m_glovezPct = m_gauntletzPct + g_buteMgr.GetInt("Battlez", "Glovez");
    m_gooberzPct = m_glovezPct + g_buteMgr.GetInt("Battlez", "Gooberz");
    m_gravityBootzPct = m_gooberzPct + g_buteMgr.GetInt("Battlez", "GravityBootz");
    m_gunHatzPct = m_gravityBootzPct + g_buteMgr.GetInt("Battlez", "GunHatz");
    m_nerfGunzPct = m_gunHatzPct + g_buteMgr.GetInt("Battlez", "NerfGunz");
    m_rockzPct = m_nerfGunzPct + g_buteMgr.GetInt("Battlez", "Rockz");
    m_shieldzPct = m_rockzPct + g_buteMgr.GetInt("Battlez", "Shieldz");
    m_shovelzPct = m_shieldzPct + g_buteMgr.GetInt("Battlez", "Shovelz");
    m_springzPct = m_shovelzPct + g_buteMgr.GetInt("Battlez", "Springz");
    m_spyzPct = m_springzPct + g_buteMgr.GetInt("Battlez", "Spyz");
    m_swordzPct = m_spyzPct + g_buteMgr.GetInt("Battlez", "Swordz");
    m_timeBombzPct = m_swordzPct + g_buteMgr.GetInt("Battlez", "TimeBombz");
    m_toobzPct = m_timeBombzPct + g_buteMgr.GetInt("Battlez", "Toobz");
    m_wandzPct = m_toobzPct + g_buteMgr.GetInt("Battlez", "Wandz");
    m_welderzPct = m_wandzPct + g_buteMgr.GetInt("Battlez", "Welderz");
    m_wingzPct = m_welderzPct + g_buteMgr.GetInt("Battlez", "Wingz");

    m_routeTiming.m_start = 0;
    m_routeTiming.m_interval = 0;
    return true;
}

RVA(0x00025c20, 0x55)
b32 CBattlezAiController::SpawnInitialGrunts() {
    if (g_gameReg->GetPlayer(m_playerIndex).IsHumanControlled() == false
        && g_gameReg->GetPlayer(m_playerIndex).IsActive() != false) {
        for (i32 i = 0; i < m_spawnTiles.GetSize(); i++) {
            this->TrySpawnGrunt(false);
        }
    }
    return true;
}

RVA(0x00025ca0, 0xbf)
void CBattlezAiController::FreeArrays() {
    i32 i;
    for (i = 0; i < m_spawnTiles.GetSize(); i++) {
        Coord* p = static_cast<Coord*>(m_spawnTiles[i]);
        if (p != NULL) {
            g_coordPool.Push(p);
        }
    }
    m_spawnTiles.RemoveAll();

    for (i = 0; i < GetAttackWaypointCount(); i++) {
        g_coordPool.Push(GetAttackWaypoint(i));
    }
    m_attackWaypoints.RemoveAll();

    m_reserved104.RemoveAll();
    m_reserved118.RemoveAll();
    m_reserved13c = 0;
}

// @early-stop
RVA(0x00025d90, 0x580)
b32 CBattlezAiController::Update() {
    if (m_active == false) {
        return true;
    }
    if (m_game->GetTriggerMgr() == NULL) {
        return false;
    }
    if (m_spawnTimer - m_spawnLastFire > m_gruntCreationTime) {
        TrySpawnGrunt(true);
        m_spawnLastFire = m_spawnTimer;
    }

    i32 mn = BATTLEZ_QUEUE_POSITION_UNSET;
    CGrunt** units = m_triggerMgr->PlayerUnits(m_playerIndex);
    for (i32 s = TM_UNITS_PER_PLAYER; s != 0; s--) {
        CGrunt* u = *units;
        if (u != NULL && u->GetAiState() == AISTATE_RETURN && u->GetDefenderQueuePosition() < mn) {
            mn = u->GetDefenderQueuePosition();
        }
        units++;
    }
    if (mn != 0 && mn != BATTLEZ_QUEUE_POSITION_UNSET) {
        for (i32 k = 0; k < TM_UNITS_PER_PLAYER; k++) {
            CGrunt* u = m_triggerMgr->UnitAt(m_playerIndex, k);
            if (u != NULL && u->GetAiState() == AISTATE_RETURN) {
                u->SetDefenderQueuePosition(u->GetDefenderQueuePosition() - mn);
            }
        }
    }

    b32 forced = false;
    CGrunt* forcedUnit = NULL;
    if (m_repickTimer - m_repickLastFire > m_resourceCreationTime) {
        i32 r = GetRandom(TM_UNITS_PER_PLAYER - 1);
        CGrunt* u = m_triggerMgr->UnitAt(m_playerIndex, r);
        forcedUnit = u;
        forced = false;
        if (u != NULL && u->GetAiState() == AISTATE_RETURN && u->GetDefenderQueuePosition() == 0) {
            forced = true;
        }
        if (!forced && GetRandom(9) != 0) {
            i32 r2 = GetRandom(TM_UNITS_PER_PLAYER - 1);
            CGrunt* u2 = m_triggerMgr->UnitAt(m_playerIndex, r2);
            if (u2 != NULL) {
                ChooseIdleBehavior(u2);
            }
        } else {
            for (i32 b = 0; b < TM_UNITS_PER_PLAYER; b++) {
                CGrunt* unit = m_triggerMgr->UnitAt(m_playerIndex, b);
                if (forced) {
                    unit = forcedUnit;
                }
                if (unit == NULL) {
                    continue;
                }
                CGameObject* lvl = unit->GetSpriteObject();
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
                bool eq;
                eq = unit->IsAnimationAct("I");
                if (eq) {
                    continue;
                }
                eq = unit->IsAnimationAct("G");
                if (eq) {
                    continue;
                }
                eq = unit->IsAnimationAct("L");
                if (eq) {
                    continue;
                }
                eq = unit->IsAnimationAct("P");
                if (eq) {
                    continue;
                }
                eq = unit->IsAnimationAct("J");
                if (eq) {
                    continue;
                }
                eq = unit->IsAnimationAct("C");
                if (eq) {
                    continue;
                }
                eq = unit->IsAnimationAct("R");
                if (eq) {
                    continue;
                }
                if (unit->GetAiState() != AISTATE_RETURN) {
                    continue;
                }
                if (unit->GetDefenderQueuePosition() != 0) {
                    continue;
                }

                PickupType mode = unit->GetDefenderPickupType();
                if (PathCrossesMarkedTile(unit) != false) {
                    unit->SetAiState(AISTATE_RETREAT);
                } else {
                    unit->SetAiState(AISTATE_SEEK);
                }
                unit->BeginPickupAnimation(unit->GetDefenderPickupType(), 1, 0, 0, 1);

                switch (mode) {
                    case PICKUP_WINGZ: {
                        if (!unit->CoordsEmpty()) {
                            RECYCLE_GRUNT_COORDS(unit)
                        }
                        break;
                    }
                    case PICKUP_TOOB: {
                        if (!unit->CoordsEmpty()) {
                            RECYCLE_GRUNT_COORDS(unit)
                        }
                        break;
                    }
                }

                for (i32 c = 0; c < TM_UNITS_PER_PLAYER; c++) {
                    CGrunt* mate = m_triggerMgr->UnitAt(m_playerIndex, c);
                    if (mate != NULL && mate->GetAiState() == AISTATE_RETURN) {
                        i32 q = unit->GetDefenderQueuePosition() - 1;
                        if (q < 0) {
                            q = 0;
                        }
                        unit->SetDefenderQueuePosition(q);
                    }
                }
                return true;
            }
        }
        m_repickLastFire = m_repickTimer;
    }
    UpdateUnits();
    m_spawnTimer += g_frameDelta;
    m_repickTimer += g_frameDelta;
    m_claimTimer += g_frameDelta;
    return true;
}

RVA(0x00026470, 0x29d)
b32 CBattlezAiController::TrySpawnGrunt(b32 allowReserved) {
    i32 occupied = 0;
    CGrunt** units = m_triggerMgr->PlayerUnits(m_playerIndex);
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
    Coord* cand = NULL;
    BrickzCell tileRec;
    for (; i < m_spawnTiles.GetSize(); i++) {
        cand = static_cast<Coord*>(m_spawnTiles.GetAt(i));
        if (cand != NULL) {

            tileRec = m_tileGrid->CellAtUnchecked(cand->m_x, cand->m_y);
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
    Coord screen;
    m_game->World()->GetLevel()->m_mainPlane->SnapToTileCenter(
        &screen,
        cand->m_x << TILE_SHIFT_PX,
        cand->m_y << TILE_SHIFT_PX
    );
    i32 cell;
    if (allowReserved != false) {
        cell = m_game->GetTriggerMgr()->SpawnGrunt(
            m_playerIndex,
            screen.m_x,
            screen.m_y,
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
        cell = m_game->GetTriggerMgr()->SpawnGrunt(
            m_playerIndex,
            screen.m_x,
            screen.m_y,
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

    CGrunt* unit = m_game->GetTriggerMgr()->UnitAt(m_playerIndex, cell);
    if (unit == NULL) {
        return false;
    }

    i32 roll = GetRandom(0, 99);
    i32 freeCount = 0;
    CGrunt** r2 = m_triggerMgr->PlayerUnits(m_playerIndex);
    for (i32 k = TM_UNITS_PER_PLAYER; k != 0; k--) {
        CGrunt* g = *r2;
        if (g != NULL && g->GetBattlezTask() == BZTASK_UNASSIGNED) {
            freeCount++;
        }
        r2++;
    }
    i32 budget =
        static_cast<i32>(m_game->GetPlayer(m_playerIndex).GetMaxGruntz() * (m_gruntRatio * 0.01f));
    if (roll >= m_defenderChance || freeCount >= budget) {
        unit->SetBattlezTask(BZTASK_ADVANCE);
    } else {
        unit->SetBattlezTask(BZTASK_UNASSIGNED);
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
    unit->SetBlockedVoicePending(true);
    return true;
}

static inline void DelayOrdersAfterEscape(CGrunt* unit) {
    unit->m_arrivalRerollTiming.Clear();
    unit->m_arrivalRerollTiming.Start(8000);
}

inline bool CBattlezAiController::CheckUnitContact(CGrunt* unit) {
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; ++player) {
        if (player != m_playerIndex) {
            for (i32 i = 0; i < TM_UNITS_PER_PLAYER; ++i) {
                CGrunt* other = m_triggerMgr->UnitAt(player, i);
                if (other != NULL
                    && unit->IsWithinReach(
                        other->GetSpriteObject()->m_screenX,
                        other->GetSpriteObject()->m_screenY
                    )
                    && unit->GetPowerupType() != PICKUP_GHOST && other->IsInCombat() == false
                    && HandleUnitContact(unit, other)) {
                    return true;
                }
            }
        }
    }
    return false;
}

inline bool CBattlezAiController::IsEnemyInRect(const CRect& rect) {
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; ++player) {
        if (player != m_playerIndex) {
            for (i32 i = 0; i < TM_UNITS_PER_PLAYER; ++i) {
                CGrunt* enemy = m_triggerMgr->UnitAt(player, i);
                if (enemy != NULL) {
                    CPoint tile(enemy->GetScreenTileX(), enemy->GetScreenTileY());
                    if (rect.PtInRect(tile)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

RVA(0x000267c0, 0x2850)
b32 CBattlezAiController::UpdateUnits() {
    m_roundRobinTick++;
    Coord tile;
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CGrunt* unit = m_triggerMgr->UnitAt(m_playerIndex, i);
        if (unit != NULL && unit->IsHoldPending()) {
            return true;
        }
        if (unit != NULL && !unit->CoordsEmpty()) {
            tile = *unit->GetHeadCoord();
            tile.m_x = m_tileGrid->GetWidth();
        }
        if (unit != NULL && !unit->IsArrivalRerollPending()) {
            RouteToNearbyPickup(unit);
            if (unit->IsInCombat() != false && unit->IsAnimationAct("A")) {
                b32 inCombat = unit->IsInCombat();
                unit->m_attackQueued = false;
                if (inCombat == false) {
                    return true;
                }
                RESET_GRUNT_COMBAT_STATE(unit)
                return true;
            }
            if (!unit->CoordsEmpty()) {
                Coord next = *unit->GetHeadCoord();
                Coord current;
                unit->GetScreenTile(&current);
                if (current == next) {
                    unit->RecycleCoords();
                    return true;
                }
            }
            if (unit->GetEquippedToolType() == PICKUP_BRICK
                && unit->GetBattlezTask() == BZTASK_UNASSIGNED) {
                unit->SetBattlezTask(BZTASK_CARRY_BRICK);
                unit->RecycleCoords();
            }

            if (unit->IsAtSavedScreenPos() != 0 && unit->IsEntranceCommitted() != false
                && unit->IsDeathAnimationStarted() == false && unit->IsBusy() == false
                && unit->IsInCombat() == false) {
                if (BattlezActDiffersFromIGLPJCR(unit)) {
                    if (unit->GetEquippedToolType() == PICKUP_BRICK
                        && unit->GetAiType() == AI_DEFENDER
                        && unit->GetAiState() == AISTATE_BATTLEZ_ROUTE_TARGET) {
                        unit->BeginPickupAnimation(PICKUP_NONE, 1, 0, 0, 1);
                    }
                }
            }
            if (unit->GetBattlezTask() == BZTASK_SEEK_SWITCH) {
                i32 flags = m_tileGrid->CellFlagsAt(unit->ScanCell().m_x, unit->ScanCell().m_y);
                if (!(flags & IDX(CELL_FLAG_SWITCH))) {
                    unit->SetBattlezTask(BZTASK_ADVANCE);
                    Coord none;
                    unit->SetArrivalCell(*none.Set(-1, -1));
                    unit->RecycleCoords();
                    unit->SetRoutePassableMask(0);
                    unit->SetAiState(AISTATE_SEEK);
                }
            }
            if (unit->GetEquippedToolType() != PICKUP_SPY
                && unit->GetBattlezTask() == BZTASK_CARRY_SPY) {
                unit->SetBattlezTask(BZTASK_ADVANCE);
                Coord none;
                unit->SetArrivalCell(*none.Set(-1, -1));
                unit->RecycleCoords();
                unit->SetRoutePassableMask(0);
                unit->SetAiState(AISTATE_SEEK);
            }

            if (unit->GetEquippedToolType() == PICKUP_GOOBER) {
                BattlezTask battleTask = unit->GetBattlezTask();
                if (battleTask != BZTASK_CARRY_GOOBER && battleTask != BZTASK_ASSIGNED_TARGET) {
                    unit->RecycleCoords();
                    Coord none;
                    unit->SetArrivalCell(*none.Set(-1, -1));
                    unit->SetBattlezTask(BZTASK_CARRY_GOOBER);
                }
            }

            if (unit->GetEquippedToolType() != PICKUP_GOOBER
                && unit->GetBattlezTask() == BZTASK_CARRY_GOOBER) {
                unit->SetBattlezTask(BZTASK_ADVANCE);
                Coord none;
                unit->SetArrivalCell(*none.Set(-1, -1));
                unit->RecycleCoords();
                unit->SetRoutePassableMask(0);
                unit->SetAiState(AISTATE_SEEK);
            }

            if (unit->CoordsEmpty() && unit->GetAiState() == AISTATE_RETREAT) {
                unit->SetAiState(AISTATE_SEEK);
            }
            if (unit->GetAiState() == AISTATE_RETREAT && PathCrossesMarkedTile(unit) == false) {
                unit->SetAiState(AISTATE_SEEK);
            }
            if (unit->GetAnimationActName() != "C" && unit->GetAnimationActName() != "R"
                && unit->GetAnimationActName() != "C" && unit->GetAnimationActName() != "G"
                && unit->GetAnimationActName() != "L" && unit->GetAnimationActName() != "P"
                && unit->GetAnimationActName() != "J" && IsGruntAtSavedScreenPos(unit)
                && unit->IsEntranceCommitted() != false && unit->IsDeathAnimationStarted() == false
                && unit->IsBusy() == false) {
                CRect box(
                    unit->ScanCell().m_x - 4,
                    unit->ScanCell().m_y - 4,
                    unit->ScanCell().m_x + 4,
                    unit->ScanCell().m_y + 4
                );
                CRect scan(
                    unit->ScanCell().m_x - 1,
                    unit->ScanCell().m_y - 1,
                    unit->ScanCell().m_x + 2,
                    unit->ScanCell().m_y + 2
                );
                m_tileGrid->Clip(&box);
                for (i32 row = scan.top; row < scan.bottom; row++) {
                    CMapMgr* grid = m_tileGrid;
                    for (i32 col = scan.left; col < scan.right; col++) {
                        if (static_cast<u32>(col) >= grid->GetWidth()
                            || static_cast<u32>(row) >= grid->GetHeight()
                            || !(grid->CellFlagsAtUnchecked(col, row) & IDX(CELL_FLAG_TIME_BOMB))) {
                            continue;
                        }
                        i32 probeX = unit->ScanCell().m_x - 2;
                        unit->GetScreenTile(&tile);
                        while (probeX < tile.m_x + 3) {
                            Coord top = unit->ScanCell();
                            top.m_y -= 2;
                            if (static_cast<u32>(probeX) < m_tileGrid->GetWidth()
                                && static_cast<u32>(top.m_y) < m_tileGrid->GetHeight()
                                && unit->MoveToTile(
                                       probeX,
                                       top.m_y,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_tileGrid->Clip(NULL);
                                return true;
                            }
                            Coord bottom = unit->ScanCell();
                            bottom.m_y += 2;
                            if (static_cast<u32>(probeX) < m_tileGrid->GetWidth()
                                && static_cast<u32>(bottom.m_y) < m_tileGrid->GetHeight()
                                && unit->MoveToTile(
                                       probeX,
                                       bottom.m_y,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_tileGrid->Clip(NULL);
                                return true;
                            }
                            probeX++;
                            unit->GetScreenTile(&tile);
                        }
                        i32 probeY = unit->ScanCell().m_y - 2;
                        unit->GetScreenTile(&tile);
                        while (probeY < tile.m_y + 3) {
                            i32 left = unit->ScanCell().m_x - 2;
                            if (static_cast<u32>(left) < m_tileGrid->GetWidth()
                                && static_cast<u32>(probeY) < m_tileGrid->GetHeight()
                                && unit->MoveToTile(
                                       left,
                                       probeY,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_tileGrid->Clip(NULL);
                                return true;
                            }
                            // The right-side bounds check still passes the left column to MoveToTile.
                            if (static_cast<u32>(unit->ScanCell().m_x + 2) < m_tileGrid->GetWidth()
                                && static_cast<u32>(probeY) < m_tileGrid->GetHeight()
                                && unit->MoveToTile(
                                       left,
                                       probeY,
                                       0,
                                       BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)
                                           | BRICKZ_CELL_OCCUPIED,
                                       1,
                                       0
                                   ) != 0) {
                                DelayOrdersAfterEscape(unit);
                                m_tileGrid->Clip(NULL);
                                return true;
                            }
                            probeY++;
                            unit->GetScreenTile(&tile);
                        }
                        m_tileGrid->Clip(NULL);
                        return true;
                    }
                }
            }
            m_tileGrid->Clip(NULL);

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

            if (unit->IsAtSavedScreenPos() != 0 && unit->IsEntranceCommitted() != false
                && unit->IsDeathAnimationStarted() == false && unit->IsBusy() == false
                && unit->IsInCombat() == false) {
                if (BattlezActDiffersFromIGLPJCR(unit)) {
                    if (CheckUnitContact(unit)) {
                        return true;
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
                && unit->GetAnimationActName() != "R" && unit->GetBattlezTask() != BZTASK_UNASSIGNED
                && RouteToNearbyEnemy(unit) != false) {
                routed = true;
            }
        }
        if (unit == NULL || !IsGruntAtSavedScreenPos(unit) || unit->IsEntranceCommitted() == false
            || unit->IsDeathAnimationStarted() != false || unit->IsBusy() != false
            || unit->IsInCombat() != false || !BattlezActDiffersFromIGLPJCR(unit)
            || static_cast<u32>(m_roundRobinTick) % TM_UNITS_PER_PLAYER != static_cast<u32>(i)) {
            continue;
        }
        if (unit->GetEquippedToolType() == PICKUP_WAND && unit->GetHealth() > 26
            && rand() % g_battlezWandUseChanceDenominator == 0) {
            i32 radius = g_buteMgr.GetInt("Spellz", "SpellRadius", 8);
            CGameObject* sprite = unit->GetSpriteObject();
            Coord upperLeft = ScreenTile(sprite);
            Coord lowerRight = ScreenTile(sprite);
            CRect spell(
                upperLeft.m_x - radius,
                upperLeft.m_y - radius,
                lowerRight.m_x + radius,
                lowerRight.m_y + radius
            );
            if (IsEnemyInRect(spell)) {
                m_triggerMgr->UseEquippedToolAt(
                    unit->GetPlayerIndex(),
                    unit->GetUnitIndex(),
                    unit->LastTilePx().m_x,
                    unit->LastTilePx().m_y
                );
                return true;
            }
        }

        if (PathToNearbyUnit(unit) != false) {
            return true;
        }
        if (unit->CoordsEmpty() && unit->GetAiState() == AISTATE_COOLDOWN) {
            UNSET_COORD(unit->m_unusedBattleCell);
            unit->SetAiState(AISTATE_SEEK);
        }
        if (unit->GetAnimationActName() != "D") {
            ResolveArrival(unit);
        }

        if (!IsGruntAtSavedScreenPos(unit) || unit->IsEntranceCommitted() == false
            || unit->IsDeathAnimationStarted() != false || unit->IsBusy() != false
            || unit->IsInCombat() != false || !BattlezActDiffersFromIGLPJCR(unit)) {
            continue;
        }
        m_tileGrid->Clip(NULL);
        if (!routed) {
            switch (unit->GetBattlezTask()) {
                case BZTASK_UNASSIGNED:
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
                    RouteToNearestGooPuddle(unit);
                    break;
                case BZTASK_CHECK_QUEUED_SPAWN:
                    CheckQueuedSpawnTile(unit);
                    break;
                case BZTASK_CARRY_SPY:
                    RetargetIdleUnit(unit);
                    break;
                case BZTASK_SEEK_SWITCH:
                    RerouteSwitchSeeker(unit);
                    break;
                case BZTASK_CARRY_BRICK:
                    ScanRegion(unit);
                    break;
                default:
                    break;
            }
        }
        if (!unit->CoordsEmpty() && unit->IsAnimationAct("A")) {
            Coord next = *unit->GetHeadCoord();
            i32 dx = abs(next.m_x - unit->GetScreenTileX());
            i32 dy = abs(next.m_y - unit->GetScreenTileY());
            if (dx >= 2 || dy >= 2) {
                unit->RecycleCoords();
                continue;
            }

            Coord* destination;
            i32 cell = m_tileGrid->CellFlagsAtUnchecked(next.m_x, next.m_y);
            if (CanEnterCell(cell, unit->GetArrivalFlags(), unit->GetPassableMask())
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
                destination = unit->GetTailCoord();
            } else {
                if (unit->GetEquippedToolType() != PICKUP_WINGZ) {
                    continue;
                }
                if (!(cell & IDX(CELL_FLAG_SPECIAL)) && !(cell & IDX(CELL_FLAG_WATER))) {
                    continue;
                }
                if (cell & BRICKZ_CELL_OCCUPIED) {
                    continue;
                }
                destination = unit->GetTailCoord();
            }
            unit->SetEntrancePx(
                TileCenterPixel(destination->m_x),
                TileCenterPixel(destination->m_y)
            );
            unit->StartWalkAnimation();
            return true;
        }
    }
    return true;
}

RVA(0x00029a50, 0x15)
void CUserLogic::GetScreenPos(Coord* out) {
    CWwdSpriteObject* o = m_object;
    i32 y = o->m_screenY;
    i32 x = o->m_screenX;
    out->Set(x, y);
}

RVA(0x00029a80, 0x29)
i32 CGrunt::IsAtSavedScreenPos() {
    return IsGruntAtSavedScreenPos(this);
}

RVA(0x00029af0, 0x3b)
void CBattlezAiController::RerouteIdleUnit(
    CGrunt* unit,
    i32 col,
    i32 row,
    i32 burnFirstRandom,
    i32 burnSecondRandom,
    i32 unused
) {
    if (burnFirstRandom) {
        rand();
    }
    if (burnSecondRandom) {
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
b32 CBattlezAiController::ValidateUnitPath(CGrunt* unit) {
    CPtrList* coordList = unit->GetCoordList();
    if (unit->CoordsEmpty()) {
        goto returnZero;
    }

    {
        Coord* c0 = unit->GetHeadCoord();
        i32 ux = c0->m_x;
        i32 uy = c0->m_y;
        Coord pt;
        unit->GetScreenPos(&pt);
        i32 gx = pt.m_x >> TILE_SHIFT_PX;
        unit->GetScreenPos(&pt);
        i32 gy = pt.m_y >> TILE_SHIFT_PX;
        i32 dx = abs(ux - gx);
        i32 dy = abs(uy - gy);
        if (dx >= 2 || dy >= 2) {
            goto recycleBail;
        }

        i32 tile0 = m_tileGrid->CellFlagsAt(ux, uy);
        if (static_cast<u8>(tile0) == 1) {
            unit->RecycleCoords();
            return false;
        }

        POSITION head = coordList->GetHeadPosition();
        Coord* firstCoord = unit->GetCoordAt(head);
        BrickzCell pathHeadCell = m_tileGrid->CellAt(firstCoord->m_x, firstCoord->m_y);
        if (unit->CoordsEmpty()) {
            goto returnZero;
        }
        Coord* pathHead = unit->GetHeadCoord();
        i32 cx = pathHead->m_x;
        i32 cy = pathHead->m_y;
        unit->GetScreenPos(&pt);
        pathHeadCell = m_tileGrid->CellAt(cx, cy);
        PickupType prim = EQUIPPED_TOOL_TERNARY_LE(unit);

        Coord pt2;
        unit->GetScreenTile(&pt2);
        i32 sgy = pt2.m_y;
        unit->GetScreenTile(&pt);
        i32 sgx = pt.m_x;
        BrickzCell currentCell = m_tileGrid->CellAt(sgx, sgy);

        if ((currentCell.m_flags & IDX(CELL_FLAG_SWITCH))
            && unit->GetBattlezTask() != BZTASK_SEEK_SWITCH) {
            unit->GetScreenTile(&pt);
            i32 rx = pt.m_x;
            unit->GetScreenTile(&pt2);
            i32 ry = pt2.m_y;
            CTileTriggerSwitchLogic* rec =
                m_tileTriggers->FindSwitchLogic(CellKey(rx, ry), TRIGID_ANY);
            if (rec->GetType() == TRIGID_SWITCH_2) {
                unit->SetAiState(AISTATE_SEEK);
                unit->RecycleCoords();
                unit->SetBattlezTask(BZTASK_SEEK_SWITCH);
                unit->ResetDwell();
                return false;
            }
        }

        PickupType entranceMode = unit->GetEquippedToolType();
        if (entranceMode == PICKUP_TIMEBOMB && unit->CoordCount() >= 2) {
            POSITION node = unit->CoordHead();
            Coord* ca = unit->GetCoordAt(node);
            POSITION nn = node;
            unit->GetNextCoord(nn);
            i32 ax = ca->m_x;
            Coord* cb = unit->GetCoordAt(nn);
            i32 ay = ca->m_y;
            i32 bx = cb->m_x;
            i32 by = cb->m_y;
            i32 secondCellFlags = m_tileGrid->CellFlagsAt(bx, by);
            if (secondCellFlags & IDX(CELL_FLAG_BREAKABLE)) {
                i32 firstCellFlags = m_tileGrid->CellFlagsAt(ax, ay);
                if (!(firstCellFlags & IDX(CELL_FLAG_SPECIAL))) {
                    m_triggerMgr->UseEquippedToolAt(
                        unit->GetPlayerIndex(),
                        unit->GetUnitIndex(),
                        ax * TILE_SIZE_PX + TILE_HALF_PX,
                        ay * TILE_SIZE_PX + TILE_HALF_PX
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
            m_triggerMgr->UseEquippedToolAt(
                unit->GetPlayerIndex(),
                unit->GetUnitIndex(),
                cx * TILE_SIZE_PX + TILE_HALF_PX,
                cy * TILE_SIZE_PX + TILE_HALF_PX
            );
            unit->SetAiState(AISTATE_SEEK);
            unit->RecycleCoords();
            return false;
        }
        if ((pathHeadFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) && PathCrossesMarkedTile(unit) == false
            && unit->GetAiState() == AISTATE_BATTLEZ_FINAL_ROUTE) {
            POSITION head = unit->CoordHead();
            if (head != NULL) {
                POSITION n = head;
                unit->GetNextCoord(n);
                if (n != NULL) {
                    while (n != NULL) {
                        POSITION cur = n;
                        unit->GetNextCoord(n);
                        if (unit->GetCoordAt(cur) != NULL) {
                            g_coordPool.Push(unit->GetCoordAt(cur));
                            unit->RemoveCoordAt(cur);
                        }
                    }
                    return true;
                }
            }
        }

        if (pathHeadFlags & IDX(CELL_FLAG_TOGGLE_BRIDGE)) {
            PickupType p = unit->GetEquippedToolType();
            if (p != PICKUP_WINGZ) {
                goto returnZero;
            }
        }
        if (pathHeadFlags & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)) {
            i32 wingzOrToobGate = pathHeadFlags & IDX(CELL_FLAG_WATER);
            if (wingzOrToobGate) {
                PickupType er = unit->GetActivePickupType();
                PickupType p = unit->ResolveEquippedToolType(er);
                if (p == PICKUP_WINGZ) {
                    goto returnOne;
                }
                PickupType entranceMode2 = unit->ResolveEquippedToolType(er);
                if (entranceMode2 == PICKUP_TOOB) {
                    return true;
                }
            }
            i32 wingzGate = pathHeadFlags & IDX(CELL_FLAG_SPECIAL);
            if (wingzGate) {
                PickupType p = unit->GetEquippedToolType();
                if (p == PICKUP_WINGZ) {
                    return true;
                }
            }
            if (PathToNearestGoal(unit, cx, cy) != false) {
                goto returnOne;
            }
            i32 currentCellFlags = currentCell.m_flags;
            if ((currentCellFlags & IDX(CELL_FLAG_TOGGLE_BRIDGE))
                || (currentCellFlags & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE))) {
                goto returnZero;
            }
            if (wingzOrToobGate && unit->GetAiState() != AISTATE_RETURN) {
                if (GetRandom(4)) {
                    EnterDefenderMode(unit, PICKUP_TOOB);
                } else {
                    EnterDefenderMode(unit, PICKUP_WINGZ);
                }
            }
            if (wingzGate) {
                if (unit->GetAiState() == AISTATE_RETURN) {
                    goto returnZero;
                }
                EnterDefenderMode(unit, PICKUP_WINGZ);
                return false;
            }
            goto returnZero;
        }

        if ((pathHeadFlags & IDX(CELL_FLAG_BREAKABLE)) && prim != PICKUP_GAUNTLETZ
            && prim != PICKUP_TIMEBOMB && prim != PICKUP_BOMB) {
            if (unit->GetAiState() == AISTATE_RETURN) {
                goto returnZero;
            }
            EnterDefenderMode(unit, PICKUP_GAUNTLETZ);
            return false;
        }
        if (pathHeadFlags & IDX(CELL_FLAG_REVEALED_POWERUP)) {
            PickupType p = unit->GetEquippedToolType();
            if (p != PICKUP_WINGZ) {
                if (prim == PICKUP_SHOVEL) {
                    goto returnZero;
                }
                if (unit->GetAiState() == AISTATE_RETURN) {
                    goto returnZero;
                }
                EnterDefenderMode(unit, PICKUP_SHOVEL);
                return false;
            }
        }
        if (pathHeadFlags & IDX(CELL_FLAG_SPECIAL)) {
            PickupType p = unit->GetEquippedToolType();
            if (p != PICKUP_WINGZ) {
                goto returnZero;
            }
        }
        if (pathHeadFlags & BRICKZ_CELL_OCCUPIED) {
            return RepathAroundBlockedTiles(unit);
        }
        PickupType pk = unit->GetEquippedToolType();
        if (pk == PICKUP_GOOBER) {
            POSITION opos = m_triggerMgr->GetPuddleHeadPosition();
            while (opos != NULL) {
                CGruntPuddle* cand = m_triggerMgr->GetNextPuddle(opos);
                if (cand->IsPending() == false) {
                    i32 ox = cand->GetTileX();
                    i32 oy = cand->GetTileY();
                    if (unit->IsWithinReach(
                            ox * TILE_SIZE_PX + TILE_HALF_PX,
                            oy * TILE_SIZE_PX + TILE_HALF_PX
                        )
                        != 0) {
                        m_triggerMgr->UseEquippedToolAt(
                            unit->GetPlayerIndex(),
                            unit->GetUnitIndex(),
                            ox * TILE_SIZE_PX + TILE_HALF_PX,
                            oy * TILE_SIZE_PX + TILE_HALF_PX
                        );
                        unit->RecycleCoords();
                        m_spawnTimer += m_gruntCreationTime >> 2;
                        return true;
                    }
                }
            }
            return true;
        }
        goto returnOne;
    }
returnOne:
    return true;
recycleBail:
    unit->RecycleCoords();
returnZero:
    return false;
}

RVA(0x0002a570, 0x4c6)
b32 CBattlezAiController::RepathAroundBlockedTiles(CGrunt* unit) {
    CPtrList* coordList = unit->GetCoordList();
    if (coordList->IsEmpty()) {
        return true;
    }
    POSITION node = coordList->GetHeadPosition();
    Coord center = unit->ScanCell();
    {
        CRect box(center.m_x - 6, center.m_y - 6, center.m_x + 6, center.m_y + 6);
        m_tileGrid->Clip(&box);
    }
    Coord tail = *unit->GetTailCoord();
    u32 iter = 0;
    coordList->GetNext(node);
    while (node != NULL && iter < 3) {
        Coord* coord = static_cast<Coord*>(coordList->GetNext(node));
        if (coord == NULL) {
            continue;
        }
        i32 x = coord->m_x;
        i32 y = coord->m_y;
        if ((m_tileGrid->CellFlagsAtUnchecked(x, y) & IDX(CELL_FLAG_SOLID)) != 0
            && (x != tail.m_x || y != tail.m_y)) {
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
        if (m_tileGrid->FindPathWithEndpointOverrides(
                center.m_x,
                center.m_y,
                coord->m_x,
                coord->m_y,
                &list,
                1,
                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE)
                    | BRICKZ_CELL_OCCUPIED,
                flags
            ) != 0
            && !list.IsEmpty()) {
            RECYCLE_HEAD_COORD(list)
            if (!list.IsEmpty()) {
                while (node != NULL) {
                    Coord* remaining = static_cast<Coord*>(coordList->GetNext(node));
                    list.AddTail(g_coordPool.PopCopy(*remaining));
                }

                unit->RecycleCoords();

                POSITION qp = list.GetHeadPosition();
                while (qp != NULL) {
                    Coord* c3 = static_cast<Coord*>(list.GetNext(qp));
                    if (c3 != NULL && (*c3 != center)) {
                        coordList->AddTail(c3);
                    }
                }

                m_tileGrid->Clip(NULL);
                Coord destination = *unit->GetTailCoord();
                unit->SetEntrancePx(
                    (destination.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (destination.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                return true;
            }
        }
        iter++;
    }

    {
        m_tileGrid->Clip(NULL);
    }
    return false;
}

RVA(0x0002ab80, 0x15e)
CGrunt* CBattlezAiController::FindNearestEnemyInBox(i32 cx, i32 cy, i32 halfW, i32 halfH) {
    RECT rect;
    SET_RECT_COMPONENTS(rect, cx - halfW, cy - halfH, cx + halfW, cy + halfH);
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        if (player == m_playerIndex) {
            continue;
        }
        for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
            CGrunt* u = m_triggerMgr->UnitAt(player, i);
            if (u == NULL) {
                continue;
            }
            if (u->IsSpawnProtected() != false) {
                continue;
            }
            Coord tile = ScreenTile(u);
            POINT wpt;
            wpt.y = tile.m_y;
            wpt.x = tile.m_x;
            if (!PtInRect(&rect, wpt)) {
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
            i32 dx = abs(u->GetScreenTileX() - cx);
            i32 dy = abs(u->GetScreenTileY() - cy);
            i32 dist = dx + dy;
            if (dist >= bestDist) {
                continue;
            }
            if (u->IsInCombat() != false) {
                rand();
            }
            best = u;
            bestDist = dist;
        }
    }
    return best;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0002ad40, 0x71)
CGrunt* CBattlezAiController::PickRandomIdleUnit(i32) {
    i32 opponent = ChooseOpponent();
    // The random cursor advances separately from the sequential unit scan.
    i32 cell = GetRandom(TM_UNITS_PER_PLAYER - 1);
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CGrunt* u = m_triggerMgr->UnitAt(opponent, i);
        if (u != NULL && u->IsSpawnProtected() == false) {
            return u;
        }
        cell = (cell + 1) % TM_UNITS_PER_PLAYER;
    }
    return NULL;
}

RVA(0x0002ade0, 0x7)
void CBattlezAiController::Deactivate() {
    m_active = false;
}

RVA(0x0002ae00, 0x42e)
b32 CBattlezAiController::HandleUnitContact(CGrunt* actor, CGrunt* other) {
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
        CGameObject* ul = other->GetSpriteObject();
        if (actor->IsInToyUseRange(ul->m_screenX, ul->m_screenY) != 0) {
            if (actor->GetCarriedToyType() == PICKUP_SCROLL) {
                CGameObject* tl = actor->GetSpriteObject();
                m_triggerMgr->UseToyAt(
                    actor->GetPlayerIndex(),
                    actor->GetUnitIndex(),
                    tl->m_screenX,
                    tl->m_screenY
                );
            } else {
                CGameObject* ul2 = other->GetSpriteObject();
                m_triggerMgr->UseToyAt(
                    actor->GetPlayerIndex(),
                    actor->GetUnitIndex(),
                    ul2->m_screenX,
                    ul2->m_screenY
                );
            }
            return true;
        }
    }
    CGameObject* ul3 = other->GetSpriteObject();
    actor->AttackGrunt(
        other->GetPlayerIndex(),
        other->GetUnitIndex(),
        ul3->m_screenX,
        ul3->m_screenY
    );
    PickupType prim = actor->GetEquippedToolType();
    if (prim != PICKUP_TIMEBOMB) {
        return true;
    }

    i32 ycoord = actor->GetScreenTileY();
    i32 xcoord = actor->GetScreenTileX();
    ycoord += GetRandom(9) - 5;
    i32 r2 = GetRandom(9);
    RECT box;
    box.left = actor->GetScreenTileX() - 5;
    xcoord += r2 - 5;
    box.right = actor->GetScreenTileX() + 5;
    CMapMgr* board = m_tileGrid;
    box.bottom = actor->GetScreenTileY() + 5;
    box.top = actor->GetScreenTileY() - 5;

    board->Clip(&box);
    RouteUnitTo(
        actor,
        xcoord,
        ycoord,
        BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES) | BRICKZ_CELL_OCCUPIED,
        0,
        0
    );
    m_tileGrid->Clip(NULL);
    return true;
}

RVA(0x0002b420, 0x419)
b32 CBattlezAiController::Serialize(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_active, sizeof(m_active));
    ar->Write(&m_playerIndex, sizeof(m_playerIndex));
    ar->Write(&m_reserved01c, sizeof(m_reserved01c));
    ar->Write(&m_reserved020, sizeof(m_reserved020));
    ar->Write(&m_reserved024, sizeof(m_reserved024));
    ar->Write(&m_reserved028, sizeof(m_reserved028));
    ar->Write(&m_reserved02c, sizeof(m_reserved02c));
    ar->Write(&m_defenderChance, sizeof(m_defenderChance));
    ar->Write(&m_reserved034, sizeof(m_reserved034));
    ar->Write(&m_reserved038, sizeof(m_reserved038));
    ar->Write(&m_reserved03c, sizeof(m_reserved03c));
    ar->Write(&m_reserved040, sizeof(m_reserved040));
    ar->Write(&m_reserved044, sizeof(m_reserved044));
    ar->Write(&m_gruntCreationTime, sizeof(m_gruntCreationTime));
    ar->Write(&m_resourceCreationTime, sizeof(m_resourceCreationTime));
    ar->Write(&m_spawnLastFire, sizeof(m_spawnLastFire));
    ar->Write(&m_repickLastFire, sizeof(m_repickLastFire));
    ar->Write(&m_spawnTimer, sizeof(m_spawnTimer));
    ar->Write(&m_repickTimer, sizeof(m_repickTimer));
    ar->Write(&m_gauntletzChance, sizeof(m_gauntletzChance));
    ar->Write(&m_shovelzChance, sizeof(m_shovelzChance));
    ar->Write(&m_spyzChance, sizeof(m_spyzChance));
    ar->Write(&m_brickzChance, sizeof(m_brickzChance));
    ar->Write(&m_gooberzChance, sizeof(m_gooberzChance));
    ar->Write(&m_gruntRatio, sizeof(m_gruntRatio));
    ar->Write(&m_reserved088, sizeof(m_reserved088));
    ar->Write(&m_defenderSearchRadiusX, sizeof(m_defenderSearchRadiusX));
    ar->Write(&m_defenderSearchRadiusY, sizeof(m_defenderSearchRadiusY));
    ar->Write(&m_idleRouteLimitX, sizeof(m_idleRouteLimitX));
    ar->Write(&m_idleRouteLimitY, sizeof(m_idleRouteLimitY));
    ar->Write(&m_reserved09c, sizeof(m_reserved09c));
    ar->Write(&m_idleAttackWaypointDelay, sizeof(m_idleAttackWaypointDelay));
    ar->Write(&m_defenderTargetMaxDistance, sizeof(m_defenderTargetMaxDistance));
    ar->Write(&m_reserved0a8, sizeof(m_reserved0a8));
    ar->Write(&m_idleBurnRandX, sizeof(m_idleBurnRandX));
    ar->Write(&m_idleBurnRandY, sizeof(m_idleBurnRandY));
    ar->Write(&m_reserveBudget, sizeof(m_reserveBudget));
    ar->Write(&m_idleRerouteDelay, sizeof(m_idleRerouteDelay));
    ar->Write(&m_moveBudget, sizeof(m_moveBudget));
    ar->Write(&m_assignedTargetMaxDistance, sizeof(m_assignedTargetMaxDistance));
    ar->Write(&m_gooPuddleSearchDelay, sizeof(m_gooPuddleSearchDelay));
    ar->Write(&m_inactiveTargetRerouteDelay, sizeof(m_inactiveTargetRerouteDelay));
    ar->Write(&m_nearbyRouteSearchDelay, sizeof(m_nearbyRouteSearchDelay));
    ar->Write(&m_baseTile, sizeof(m_baseTile));
    ar->Write(&m_reserved0d8, sizeof(m_reserved0d8));
    ar->Write(&m_reserved13c, sizeof(m_reserved13c));
    ar->Write(&m_roundRobinTick, sizeof(m_roundRobinTick));
    ar->Write(&m_reserved144, sizeof(m_reserved144));
    ar->Write(&m_claimTimer, sizeof(m_claimTimer));
    ar->Write(&m_reserved14c, sizeof(m_reserved14c));

    u32 i;
    u32 n = m_reserved104.GetSize();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        DWORD v = m_reserved104[i];
        ar->Write(&v, sizeof(v));
    }

    n = m_reserved118.GetSize();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        DWORD v = m_reserved118[i];
        ar->Write(&v, sizeof(v));
    }

    for (i32 k = 0; k < 4; k++) {
        ar->Write(&m_reserved12c[k], sizeof(m_reserved12c[k]));
    }

    n = GetAttackWaypointCount();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        ar->Write(GetAttackWaypoint(i), sizeof(Coord));
    }

    n = m_spawnTiles.GetSize();
    ar->Write(&n, sizeof(n));
    for (i = 0; i < n; i++) {
        ar->Write(m_spawnTiles[i], sizeof(Coord));
    }
    return true;
}

RVA(0x0002b950, 0x513)
b32 CBattlezAiController::Deserialize(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_active, sizeof(m_active));
    ar->Read(&m_playerIndex, sizeof(m_playerIndex));
    ar->Read(&m_reserved01c, sizeof(m_reserved01c));
    ar->Read(&m_reserved020, sizeof(m_reserved020));
    ar->Read(&m_reserved024, sizeof(m_reserved024));
    ar->Read(&m_reserved028, sizeof(m_reserved028));
    ar->Read(&m_reserved02c, sizeof(m_reserved02c));
    ar->Read(&m_defenderChance, sizeof(m_defenderChance));
    ar->Read(&m_reserved034, sizeof(m_reserved034));
    ar->Read(&m_reserved038, sizeof(m_reserved038));
    ar->Read(&m_reserved03c, sizeof(m_reserved03c));
    ar->Read(&m_reserved040, sizeof(m_reserved040));
    ar->Read(&m_reserved044, sizeof(m_reserved044));
    ar->Read(&m_gruntCreationTime, sizeof(m_gruntCreationTime));
    ar->Read(&m_resourceCreationTime, sizeof(m_resourceCreationTime));
    ar->Read(&m_spawnLastFire, sizeof(m_spawnLastFire));
    ar->Read(&m_repickLastFire, sizeof(m_repickLastFire));
    ar->Read(&m_spawnTimer, sizeof(m_spawnTimer));
    ar->Read(&m_repickTimer, sizeof(m_repickTimer));
    ar->Read(&m_gauntletzChance, sizeof(m_gauntletzChance));
    ar->Read(&m_shovelzChance, sizeof(m_shovelzChance));
    ar->Read(&m_spyzChance, sizeof(m_spyzChance));
    ar->Read(&m_brickzChance, sizeof(m_brickzChance));
    ar->Read(&m_gooberzChance, sizeof(m_gooberzChance));
    ar->Read(&m_gruntRatio, sizeof(m_gruntRatio));
    ar->Read(&m_reserved088, sizeof(m_reserved088));
    ar->Read(&m_defenderSearchRadiusX, sizeof(m_defenderSearchRadiusX));
    ar->Read(&m_defenderSearchRadiusY, sizeof(m_defenderSearchRadiusY));
    ar->Read(&m_idleRouteLimitX, sizeof(m_idleRouteLimitX));
    ar->Read(&m_idleRouteLimitY, sizeof(m_idleRouteLimitY));
    ar->Read(&m_reserved09c, sizeof(m_reserved09c));
    ar->Read(&m_idleAttackWaypointDelay, sizeof(m_idleAttackWaypointDelay));
    ar->Read(&m_defenderTargetMaxDistance, sizeof(m_defenderTargetMaxDistance));
    ar->Read(&m_reserved0a8, sizeof(m_reserved0a8));
    ar->Read(&m_idleBurnRandX, sizeof(m_idleBurnRandX));
    ar->Read(&m_idleBurnRandY, sizeof(m_idleBurnRandY));
    ar->Read(&m_reserveBudget, sizeof(m_reserveBudget));
    ar->Read(&m_idleRerouteDelay, sizeof(m_idleRerouteDelay));
    ar->Read(&m_moveBudget, sizeof(m_moveBudget));
    ar->Read(&m_assignedTargetMaxDistance, sizeof(m_assignedTargetMaxDistance));
    ar->Read(&m_gooPuddleSearchDelay, sizeof(m_gooPuddleSearchDelay));
    ar->Read(&m_inactiveTargetRerouteDelay, sizeof(m_inactiveTargetRerouteDelay));
    ar->Read(&m_nearbyRouteSearchDelay, sizeof(m_nearbyRouteSearchDelay));
    ar->Read(&m_baseTile, sizeof(m_baseTile));
    ar->Read(&m_reserved0d8, sizeof(m_reserved0d8));
    ar->Read(&m_reserved13c, sizeof(m_reserved13c));
    ar->Read(&m_roundRobinTick, sizeof(m_roundRobinTick));
    ar->Read(&m_reserved144, sizeof(m_reserved144));
    ar->Read(&m_claimTimer, sizeof(m_claimTimer));
    ar->Read(&m_reserved14c, sizeof(m_reserved14c));

    u32 i;
    i32 j;
    int count;
    DWORD tmp;

    ar->Read(&count, sizeof(count));
    m_reserved104.RemoveAll();
    m_reserved104.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        ar->Read(&tmp, sizeof(tmp));
        m_reserved104[i] = tmp;
    }

    ar->Read(&count, sizeof(count));
    m_reserved118.RemoveAll();
    m_reserved118.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        ar->Read(&tmp, sizeof(tmp));
        m_reserved118[i] = tmp;
    }

    for (i32 k = 0; k < 4; k++) {
        ar->Read(&m_reserved12c[k], sizeof(m_reserved12c[k]));
    }

    for (j = 0; j < GetAttackWaypointCount(); j++) {
        Coord* q = GetAttackWaypoint(j);
        if (q != NULL) {
            g_coordPool.Push(q);
        }
    }
    m_attackWaypoints.RemoveAll();
    ar->Read(&count, sizeof(count));
    m_attackWaypoints.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        Coord* payload = g_coordPool.Pop();
        ar->Read(payload, sizeof(Coord));
        m_attackWaypoints[i] = payload;
    }

    for (j = 0; j < m_spawnTiles.GetSize(); j++) {
        Coord* q = static_cast<Coord*>(m_spawnTiles[j]);
        if (q != NULL) {
            g_coordPool.Push(q);
        }
    }
    m_spawnTiles.RemoveAll();
    ar->Read(&count, sizeof(count));
    m_spawnTiles.SetSize(count);
    for (i = 0; i < static_cast<u32>(count); i++) {
        Coord* payload = g_coordPool.Pop();
        ar->Read(payload, sizeof(Coord));
        m_spawnTiles[i] = payload;
    }
    return true;
}

RVA(0x0002bfc0, 0x8a)
b32 CBattlezAiController::SerializeState(
    CFileMemBase* arArg,
    SerialMode modeArg,
    LogicTypeId,
    i32
) {
    CFileMemBase* ar = arArg;
    SerialMode mode = modeArg;
    switch (mode) {
        case SERIAL_SAVE:
            if (this->Serialize(ar) == false) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (this->Deserialize(ar) == false) {
                return false;
            }
            break;
    }

    SerializeClockPair(ar, mode, &m_routeTiming);
    return true;
}

RVA(0x0002c080, 0x8)
b32 CBattlezAiController::AcceptAlways(CGrunt*) {
    return true;
}

RVA(0x0002c0a0, 0x78)
b32 CBattlezAiController::EnterDefenderMode(CGrunt* unit, PickupType tool) {
    if (unit->GetAiState() == AISTATE_RETURN) {
        return true;
    }
    m_claimTimer = 0;
    unit->SetAiState(AISTATE_RETURN);
    unit->SetDefenderPickupType(tool);
    CGrunt** units = m_triggerMgr->PlayerUnits(m_playerIndex);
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
b32 CBattlezAiController::RouteToNearbyPickup(CGrunt* unit) {
    if (unit->GetPowerupType() != GRUNT_NORMAL) {
        return false;
    }
    if (unit->GetEquippedToolType() != PICKUP_NONE) {
        return false;
    }

    CRect box(
        unit->ScanCell().m_x - 3,
        unit->ScanCell().m_y - 3,
        unit->ScanCell().m_x + 4,
        unit->ScanCell().m_y + 4
    );
    {
        CMapMgr* board = m_tileGrid;
        board->Clip(&box);
    }

    CDDrawChildGroup* coll = m_game->World()->ChildGroup();
    CGameObject* g = coll->FirstSpriteChild();
    while (g != NULL) {
        if (g->GetLogicRecord()->GetDispatch() == &DispatchInGameIconLogic && !g->IsHidden()) {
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
                        CMapMgr* bd = m_tileGrid;
                        bd->Clip(NULL);
                        return true;
                    }
                } else {
                    PickupType entranceMode = unit->GetEquippedToolType();
                    if (entranceMode == PICKUP_NONE) {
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
                            CMapMgr* bd = m_tileGrid;
                            bd->Clip(NULL);
                            return true;
                        }
                    }
                }
            }
        }

        g = m_game->World()->ChildGroup()->NextSpriteChild();
    }
    m_tileGrid->Clip(NULL);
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

RVA(0x0002c690, 0xdb4)
b32 CBattlezAiController::ResolveArrival(CGrunt* g) {
    CPtrList* coordList = g->GetCoordList();
    if (RepathAroundBlockedTiles(g)) {
        return true;
    }
    if (coordList->IsEmpty()) {
        return false;
    }

    Coord first = *static_cast<Coord*>(coordList->GetHead());

    Coord a;
    Coord b;
    BrickzCell dest = m_tileGrid->CellAt(g->ScanCell().m_x, g->ScanCell().m_y);
    i32 ownFlags = m_tileGrid->CellAt(first.m_x, first.m_y).m_flags;

    i32 maskFlags = ownFlags & BRICKZ_CELL_UNOCCUPIED_MASK;
    PickupType type = EQUIPPED_TOOL_TERNARY_LE(g);

    if ((dest.m_flags & IDX(CELL_FLAG_SPIKES)) && g->GetAiState() == AISTATE_RETURN
        && g->GetEquippedToolType() != PICKUP_GRAVITYBOOTZ) {
        if (ownFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
            {
                RECT box;
                g->GetScreenTile(&a);
                box.bottom = a.m_y + 2;
                g->GetScreenTile(&b);
                box.right = b.m_x + 2;
                box.top = g->GetScreenTileY() - 1;
                {
                    Coord c;
                    g->GetScreenPos(&c);
                    box.left = (c.m_x >> TILE_SHIFT_PX) - 1;
                }

                {
                    CMapMgr* board = m_tileGrid;
                    board->Clip(&box);
                }
            }

            RECT scan = m_tileGrid->GetSearchBounds();

            g->GetScreenTile(&a);
            i32 stepDy = a.m_y - first.m_y;
            i32 stepDx;
            {
                Coord c;
                g->GetScreenPos(&c);
                stepDx = (c.m_x >> TILE_SHIFT_PX) - first.m_x;
            }
            if (g->MoveToTile(
                    stepDx,
                    stepDy,
                    0,
                    BATTLEZ_BLOCKED_TERRAIN | BRICKZ_CELL_OCCUPIED,
                    1,
                    0
                )
                == 0) {
                for (i32 scanRow = scan.top; scanRow < scan.bottom; scanRow++) {
                    BrickzCell* rowCell = &m_tileGrid->CellAtUnchecked(scan.left, scanRow);
                    for (i32 scanCol = scan.left; scanCol < scan.right; scanCol++) {
                        CPtrList path(10);
                        if (!(rowCell->m_flags & BRICKZ_CELL_OCCUPIED)) {
                            if (m_tileGrid->FindPathWithEndpointOverrides(
                                    g->GetScreenTileX(),
                                    g->GetScreenTileY(),
                                    scanCol,
                                    scanRow,
                                    &path,
                                    0,
                                    IDX(CELL_FLAG_SOLID | CELL_FLAG_SPECIAL | CELL_FLAG_WATER
                                        | CELL_FLAG_SPIKES | CELL_FLAG_SINK_HAZARD
                                        | CELL_FLAG_GAUNTLET_BRICK)
                                        | BRICKZ_CELL_OCCUPIED,
                                    0
                                ) != 0
                                && !path.IsEmpty()) {
                                RECYCLE_HEAD_COORD(path)
                                if (!path.IsEmpty()) {
                                    g->RecycleCoords();
                                    g->AppendCoords(path);
                                    Coord* nt = g->GetTailCoord();
                                    SET_TILE_CENTER_PIXEL_PAIR(
                                        g->m_entrancePx.m_x,
                                        g->m_entrancePx.m_y,
                                        nt->m_x,
                                        nt->m_y
                                    )
                                    CMapMgr* bd = m_tileGrid;
                                    bd->Clip(NULL);
                                    return true;
                                }
                            }
                        }
                    }
                }
            }
        }

        {
            CMapMgr* bd = m_tileGrid;
            bd->Clip(NULL);
        }
    }

    if ((dest.m_flags & IDX(CELL_FLAG_SWITCH)) && g->GetBattlezTask() != BZTASK_SEEK_SWITCH) {
        Coord tp;
        i32 keyHi = g->GetScreenTileX();
        g->GetScreenTile(&tp);
        i32 key = CellKey(keyHi, tp.m_y);
        CTileTriggerSwitchLogic* r = m_tileTriggers->FindSwitchLogic(key, TRIGID_ANY);
        if (r->GetType() == TRIGID_SWITCH_2) {
            g->SetAiState(AISTATE_SEEK);
            g->RecycleCoords();
            g->SetBattlezTask(BZTASK_SEEK_SWITCH);
            g->ResetDwell();
            return false;
        }
    }

    if ((maskFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) && type == PICKUP_BRICK
        && g->GetBattlezTask() == BZTASK_CARRY_BRICK) {
        m_triggerMgr->UseEquippedToolAt(
            g->GetPlayerIndex(),
            g->GetUnitIndex(),
            (first.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
            (first.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
        );
        g->RecycleCoords();
        return false;
    }

    if ((maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) && type == PICKUP_BRICK
        && g->GetBattlezTask() == BZTASK_CARRY_BRICK) {
        if (m_tileGrid->CellTypeAt(first.m_x, first.m_y) != TILEKIND_GAUNTLET_BRICK_C) {
            m_triggerMgr->UseEquippedToolAt(
                g->GetPlayerIndex(),
                g->GetUnitIndex(),
                (first.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                (first.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
            );
            g->RecycleCoords();
            return false;
        }
        g->RecycleCoords();
        return false;
    }

    if (maskFlags & IDX(CELL_FLAG_TOGGLE_BRIDGE)) {
        return true;
    }

    if (maskFlags & IDX(CELL_FLAG_PYRAMID_OR_BRIDGE)) {
        if (PathToNearestGoal(g, first.m_x, first.m_y) != false) {
            return true;
        }
        EnterDefenderMode(g, PICKUP_TOOB);
    }

    if (maskFlags & IDX(CELL_FLAG_BREAKABLE)) {
        PickupType er = g->GetActivePickupType();
        if (g->ResolveEquippedToolType(er) == PICKUP_BOMB
            || g->ResolveEquippedToolType(er) == PICKUP_TIMEBOMB) {
            if (g->ResolveEquippedToolType(er) == PICKUP_BOMB) {
                m_triggerMgr->UseEquippedToolAt(
                    g->GetPlayerIndex(),
                    g->GetUnitIndex(),
                    (first.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (first.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                return true;
            }
            if (g->ResolveEquippedToolType(er) == PICKUP_TIMEBOMB) {
                for (i32 row = first.m_y - 1; row < first.m_y + 2; row++) {
                    for (i32 col = first.m_x - 1; col < first.m_x + 2; col++) {
                        if (static_cast<u32>(col) < static_cast<u32>(m_tileGrid->GetWidth())
                            && static_cast<u32>(row) < static_cast<u32>(m_tileGrid->GetHeight())) {
                            i32 cf = m_tileGrid->CellFlagsAt(col, row);
                            if (cf & BRICKZ_BLOCKED_MASK) {
                                return true;
                            }
                            DECLARE_TILE_CENTER_PIXEL_PAIR(hitX, hitY, col, row)
                            if (g->IsWithinReach(hitX, hitY) != 0) {
                                m_triggerMgr->UseEquippedToolAt(
                                    g->GetPlayerIndex(),
                                    g->GetUnitIndex(),
                                    hitX,
                                    hitY
                                );
                            }
                            return true;
                        }
                    }
                }
            }
        }
    }

    if (maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
        PickupType t = EQUIPPED_TOOL_TERNARY_GT(g);
        if (t == PICKUP_SPY) {
            CBrickStack* r = m_tileTriggers->FindBrickStackAt(first.m_x, first.m_y);
            if (r != NULL) {
                if (r->IsRevealedToPlayer(m_playerIndex) != 0) {
                    g->RecycleCoords();
                    ResolveTileClaim(g, first, true);
                    return true;
                }
                m_triggerMgr->UseEquippedToolAt(
                    g->GetPlayerIndex(),
                    g->GetUnitIndex(),
                    (first.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (first.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                return true;
            }
        }
    }

    if (maskFlags & IDX(CELL_FLAG_HIDDEN_POWERUP)) {
        PickupType t = EQUIPPED_TOOL_TERNARY_GT(g);
        if (t == PICKUP_SPY) {
            g->RecycleCoords();
            ResolveTileClaim(g, first, true);
            return true;
        }
    }

    if (maskFlags & IDX(CELL_FLAG_BREAKABLE)) {
        PickupType t = EQUIPPED_TOOL_TERNARY_GT(g);
        if (t == PICKUP_GAUNTLETZ) {
            if (maskFlags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
                CBrickStack* r = m_tileTriggers->FindBrickStackAt(first.m_x, first.m_y);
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
                                ->RevealTileContents(first.m_x, first.m_y, m_playerIndex);
                        }
                    }
                }
            }
            m_triggerMgr->UseEquippedToolAt(
                g->GetPlayerIndex(),
                g->GetUnitIndex(),
                (first.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                (first.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
            );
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
        EnterDefenderMode(g, PICKUP_GAUNTLETZ);
        return false;
    }

    if (maskFlags & IDX(CELL_FLAG_REVEALED_POWERUP)) {
        PickupType er2 = g->GetActivePickupType();
        if (g->ResolveEquippedToolType(er2) != PICKUP_WINGZ) {
            if (g->ResolveEquippedToolType(er2) == PICKUP_SHOVEL) {
                m_triggerMgr->UseEquippedToolAt(
                    g->GetPlayerIndex(),
                    g->GetUnitIndex(),
                    (first.m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (first.m_y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                return false;
            }
            EnterDefenderMode(g, PICKUP_SHOVEL);
            return false;
        }
    }

    PathToNearestCandidate(g, false, 0, 0);
    if (PathCrossesMarkedTile(g) != false) {
        return true;
    }
    {
        PickupType t = EQUIPPED_TOOL_TERNARY_GT(g);
        if (t == PICKUP_WINGZ) {
            return true;
        }
    }
    {
        i32 oy = g->GetScreenTileY();
        i32 ox = g->GetScreenTileX();
        i32 row = GetRandom(2) + oy - 1;
        i32 col = GetRandom(2) + ox - 1;
        if (static_cast<u32>(col) >= static_cast<u32>(m_tileGrid->GetWidth())
            || static_cast<u32>(row) >= static_cast<u32>(m_tileGrid->GetHeight())) {
            return true;
        }
        i32 c0 = m_tileGrid->CellFlagsAt(col, row);
        i32 c1 =
            m_tileGrid->CellFlagsAt(col, row) & (BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH));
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

inline void CBattlezAiController::SetClaimTarget(i32 col, i32 row) {
    g_battlezClaimSearchActive = false;
    g_battlezClaimTargetCol = col;
    g_battlezClaimTargetRow = row;
}

// @identity-TODO: retail has 0x24 bytes of .bss that nothing reads or writes and
// an initializer pair that only returns; the type, extent and name are not established.
RVA_DYNINIT(0x0002d7c0, 0x5, s_gruntDirSpare)
RVA_DYNINIT(0x0002d7e0, 0x1, s_gruntDirSpare)
DATA(0x0022b73c)
static GruntDirectionCell s_gruntDirSpare[3];

static inline b32 CanClaimDiagonal(const CMapMgr* grid, i32 x, i32 y) {
    return static_cast<u32>(x) < grid->GetWidth() && static_cast<u32>(y) < grid->GetHeight()
           && grid->IsClaimCandidate(x, y);
}

// @early-stop
RVA(0x0002d800, 0x605)
void CBattlezAiController::ClaimTilesAround(CGrunt* unit, i32 col, i32 row, b32 requireUnoccupied) {
    if (g_battlezClaimSearchActive == false) {
        return;
    }
    const MapCellFlags blocked = CELL_FLAG_SOLID | CELL_FLAG_SPECIAL | CELL_FLAG_GAUNTLET_BRICK;
    i32 flags = m_tileGrid->m_rows[row][col].m_flags;
    if (flags & IDX(CELL_FLAG_HIDDEN_POWERUP)) {
        CPtrList powerupPath(10);
        Coord start = ScreenTile(unit);
        if (m_tileGrid->FindPathWithEndpointOverrides(
                start.m_x,
                start.m_y,
                col,
                row,
                &powerupPath,
                1,
                IDX(blocked | CELL_FLAG_WATER | CELL_FLAG_SINK_HAZARD),
                0
            )
            != 0) {
            SetClaimTarget(col, row);
            RecycleCoordList(powerupPath);
            return;
        }
    }
    if (flags & IDX(CELL_FLAG_GAUNTLET_BRICK)) {
        CBrickStack* stack = m_tileTriggers->FindBrickStackAt(col, row);
        if (requireUnoccupied != false) {
            if (stack != NULL && stack->IsRevealedToPlayer(m_playerIndex) == 0) {
                CPtrList hiddenPath(10);
                Coord start = ScreenTile(unit);
                if (m_tileGrid->FindPathWithEndpointOverrides(
                        start.m_x,
                        start.m_y,
                        col,
                        row,
                        &hiddenPath,
                        1,
                        IDX(blocked),
                        0
                    )
                    != 0) {
                    SetClaimTarget(col, row);
                    RecycleCoordList(hiddenPath);
                }
            }
        } else if (stack != NULL) {
            if (stack->IsClaimCandidate(m_playerIndex) != 0) {
                CPtrList brickPath(10);
                Coord start = ScreenTile(unit);
                if (m_tileGrid->FindPathWithEndpointOverrides(
                        start.m_x,
                        start.m_y,
                        col,
                        row,
                        &brickPath,
                        1,
                        IDX(blocked),
                        0
                    )
                    != 0) {
                    if (!brickPath.IsEmpty()) {
                        SetClaimTarget(col, row);
                        RecycleCoordList(brickPath);
                    }
                }
            }
        }
    }

    m_tileGrid->m_rows[row][col].m_flags |= IDX(CELL_FLAG_CLAIM_VISITED);

    i32 left = col - 1;
    i32 right = col + 1;
    i32 above = row - 1;
    i32 below = row + 1;
    if (static_cast<u32>(left) < m_tileGrid->m_width && m_tileGrid->IsClaimCandidate(left, row)) {
        ClaimTilesAround(unit, left, row, requireUnoccupied);
    }
    if (static_cast<u32>(right) < m_tileGrid->m_width && m_tileGrid->IsClaimCandidate(right, row)) {
        ClaimTilesAround(unit, right, row, requireUnoccupied);
    }
    // The two vertical neighbors also use the grid width.
    if (static_cast<u32>(above) < m_tileGrid->m_width && m_tileGrid->IsClaimCandidate(col, above)) {
        ClaimTilesAround(unit, col, above, requireUnoccupied);
    }
    if (static_cast<u32>(below) < m_tileGrid->m_width && m_tileGrid->IsClaimCandidate(col, below)) {
        ClaimTilesAround(unit, col, below, requireUnoccupied);
    }
    if (CanClaimDiagonal(m_tileGrid, right, above)) {
        ClaimTilesAround(unit, right, above, requireUnoccupied);
    }
    if (CanClaimDiagonal(m_tileGrid, right, below)) {
        ClaimTilesAround(unit, right, below, requireUnoccupied);
    }
    if (CanClaimDiagonal(m_tileGrid, left, below)) {
        ClaimTilesAround(unit, left, below, requireUnoccupied);
    }

    if (CanClaimDiagonal(m_tileGrid, left, above)) {
        ClaimTilesAround(unit, left, above, requireUnoccupied);
    }
}

RVA(0x0002dfa0, 0x325)
b32 CBattlezAiController::ResolveTileClaim(CGrunt* unit, Coord cell, b32 requireUnoccupied) {
    g_battlezClaimSearchActive = true;

    i32 bottom = unit->GetScreenTileY();
    CRect box(
        unit->ScanCell().m_x - 8,
        unit->ScanCell().m_y - 8,
        unit->ScanCell().m_x + 8,
        bottom + 8
    );
    m_tileGrid->Clip(&box);
    ClaimTilesAround(unit, cell.m_x, cell.m_y, requireUnoccupied);
    if (g_battlezClaimSearchActive == false) {
        cell = unit->EntrancePx();
        Coord entranceTile = ScreenTile(cell);
        b32 restoreEntrance =
            (m_tileGrid->CellFlagsAt(entranceTile.m_x, entranceTile.m_y) & IDX(CELL_FLAG_SWITCH))
            != 0;
        if (!unit->CoordsEmpty()) {
            Coord* tail = unit->GetTailCoord();
            if (m_tileGrid->CellFlagsAt(tail->m_x, tail->m_y) & IDX(CELL_FLAG_SWITCH)) {
                cell = *tail;
                restoreEntrance = true;
            }
        }
        unit->MoveToTile(
            g_battlezClaimTargetCol,
            g_battlezClaimTargetRow,
            0,
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_REVEALED_POWERUP),
            1,
            0
        );
        if (restoreEntrance) {
            unit->SetEntrancePx(cell);
        }
    }

    RECT sweep = m_tileGrid->GetSearchBounds();
    for (i32 c = sweep.left; c < sweep.right; c++) {
        for (i32 r = sweep.top; r < sweep.bottom; r++) {
            m_tileGrid->CellFlagsAtUnchecked(c, r) &= ~IDX(CELL_FLAG_CLAIM_VISITED);
        }
    }

    m_tileGrid->Clip(NULL);
    return true;
}

RVA(0x0002e3a0, 0x7e1)
b32 CBattlezAiController::RouteToNearbyEnemy(CGrunt* unit) {
    CRect box(
        unit->ScanCell().m_x - 7,
        unit->ScanCell().m_y - 7,
        unit->ScanCell().m_x + 7,
        unit->ScanCell().m_y + 7
    );

    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        if (player == m_playerIndex) {
            continue;
        }
        for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
            CGrunt* u = m_triggerMgr->UnitAt(player, i);
            if (u == NULL) {
                continue;
            }
            if (u->m_entranceCommitted == false) {
                continue;
            }
            if (u->m_deathAnimStarted != false) {
                continue;
            }
            if (u->IsBusy() != false) {
                continue;
            }
            if (u->m_inCombat != false) {
                continue;
            }
            if (!u->IsNotAnimationAct("C")) {
                continue;
            }
            if (!u->IsNotAnimationAct("R")) {
                continue;
            }
            if (!u->IsNotAnimationAct("J")) {
                continue;
            }
            if (!u->IsNotAnimationAct("G")) {
                continue;
            }
            if (!u->IsNotAnimationAct("L")) {
                continue;
            }
            if (u->m_powerupType == GRUNT_GHOST) {
                continue;
            }
            Coord c;
            u->GetScreenTile(&c);
            CPoint wpt(c.m_x, c.m_y);
            if (!box.PtInRect(wpt)) {
                continue;
            }
            Coord unitPos1;
            unit->GetScreenTile(&unitPos1);
            Coord candidatePos1;
            u->GetScreenTile(&candidatePos1);
            i32 dx = abs(unitPos1.m_x - candidatePos1.m_x);
            Coord unitPos2;
            unit->GetScreenTile(&unitPos2);
            Coord candidatePos2;
            u->GetScreenTile(&candidatePos2);
            i32 dy = abs(unitPos2.m_y - candidatePos2.m_y);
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
            m_tileGrid->Clip(&box);

            i32 flags = 0;
            PickupType prim = unit->GetActivePickupType();
            PickupType t = unit->ResolveEquippedToolType(prim);
            if (t == PICKUP_TOOB) {
                flags = BATTLEZ_ROUTE_TOOB_TRAVERSAL;
            }
            t = unit->ResolveEquippedToolType(prim);
            if (t == PICKUP_WINGZ) {
                flags = BATTLEZ_ROUTE_WINGZ_TRAVERSAL;
            }
            prim = unit->ResolveEquippedToolType(prim);
            if (prim == PICKUP_SPRING) {
                flags = BATTLEZ_ROUTE_SPRING_TRAVERSAL;
            }
            Coord bc;
            best->GetScreenTile(&bc);
            if (RouteUnitTo(
                    unit,
                    bc.m_x,
                    bc.m_y,
                    BATTLEZ_BLOCKED_TERRAIN
                        | IDX(
                            CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE | CELL_FLAG_SPIKES
                            | CELL_FLAG_TIME_BOMB
                        ),
                    flags,
                    1
                )
                != false) {
                if (unit->GetAiState() != AISTATE_RETURN) {
                    unit->SetAiState(AISTATE_SEEK);
                    unit->SetRoutePassableMask(0);
                }
                if (unit->IsBlockedVoicePending() != false) {
                    __int64 elapsed =
                        static_cast<__int64>(g_frameTime) - m_routeTiming.GetStartTime();
                    if (elapsed >= m_routeTiming.GetInterval()) {
                        unit->SetBlockedVoicePending(false);
                        CGameObject* lvl = unit->GetSpriteObject();

                        RECT* hit = g_gameReg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect();
                        if (::PtInRect(hit, lvl->m_screenX, lvl->m_screenY)) {
                            g_gameReg->VoiceMgr()->PlayVoice(unit, 0x366, -1, 0, -1, -1);
                        }
                        m_routeTiming.Clear();
                        m_routeTiming.m_intervalLo = BLOCKED_VOICE_INTERVAL_MS;
                        m_routeTiming.m_intervalHi = 0;
                        m_routeTiming.m_start = g_frameTime;
                    }
                }

                m_tileGrid->Clip(NULL);
                unit->ResetDwell();
            } else {
                m_tileGrid->Clip(NULL);
                unit->ResetDwell();
                return false;
            }
        }
        return true;
    }
    unit->SetBlockedVoicePending(true);
    return false;
}

RVA(0x0002ed90, 0x5)
b32 CBattlezAiController::PathToNearbyUnit(CGrunt*) {
    return false;
}

RVA(0x0002edb0, 0x6b4)
b32 CBattlezAiController::PathToNearestCandidate(CGrunt* unit, b32 useArg, i32 ax, i32 ay) {
    if (unit->CoordsEmpty()) {
        return false;
    }
    Coord target;
    POSITION n = unit->CoordHead();
    b32 found = false;
    if (useArg == false) {

        while (n != NULL) {
            Coord* c = unit->GetNextCoord(n);
            if (c != NULL) {
                BrickzCell* row = m_tileGrid->m_rows[c->m_y];
                if (row[c->m_x].m_flags & IDX(CELL_FLAG_SWITCH)) {
                    found = true;
                    target = *c;
                    break;
                }
            }
        }

        if (found != false) {
            if (unit->GetAiState() == AISTATE_RETURN) {
                return true;
            }
        }
        if (found != false) {
            if (IsCoordOccupied(unit, target.m_x, target.m_y) != false) {

                unit->RecycleCoords();
                unit->SetAiState(AISTATE_SEEK);
                return true;
            }
        }
        if (found != false && PathCrossesMarkedTile(unit) != false) {

            if (!unit->CoordsEmpty()) {
                POSITION p = unit->CoordHead();
                Coord* c = unit->GetCoordAt(p);
                CMapMgr* b = m_tileGrid;
                i32 word = b->CellFlagsAt(c->m_x, c->m_y);
                if (!(word & BRICKZ_CELL_OCCUPIED)) {
                    return true;
                }
            }
        }
    } else {
        target.Set(ax, ay);
        found = true;
    }
    if (found == false) {
        return false;
    }
    if (IsCoordOccupied(unit, target.m_x, target.m_y) != false) {
        return false;
    }

    i32 r = GetRandom(TM_UNITS_PER_PLAYER - 1);
    for (i32 scanned = 0; scanned < TM_UNITS_PER_PLAYER; scanned++) {
        CGrunt* cand = m_triggerMgr->UnitAt(m_playerIndex, r);
        if (cand != NULL) {
            if (IsGruntAtSavedScreenPos(cand) && cand->IsEntranceCommitted() != false
                && cand->IsDeathAnimationStarted() == false && cand->IsBusy() == false
                && cand->IsInCombat() == false) {
                if (!cand->IsAnimationAct("I") && !cand->IsAnimationAct("G")
                    && !cand->IsAnimationAct("L") && !cand->IsAnimationAct("P")
                    && !cand->IsAnimationAct("J") && !cand->IsAnimationAct("C")
                    && !cand->IsAnimationAct("R") && cand != unit
                    && cand->GetAiState() != AISTATE_RETURN
                    && cand->GetAiState() != AISTATE_RETREAT) {
                    i32 dx = abs(cand->GetScreenTileX() - unit->GetScreenTileX());
                    i32 dy = abs(cand->GetScreenTileY() - unit->GetScreenTileY());
                    if (SquaredDistance(dx, dy) <= 400) {

                        i32 flags = BATTLEZ_ROUTE_OTHER_TOOLS_TRIGGER;
                        PickupType entranceReason = unit->GetActivePickupType();
                        if (unit->ResolveEquippedToolType(entranceReason) == PICKUP_WINGZ) {
                            flags = BATTLEZ_ROUTE_OTHER_TOOLS_TRIGGER_WINGZ;
                        }
                        if (unit->ResolveEquippedToolType(entranceReason) == PICKUP_TOOB) {
                            flags |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;
                        }
                        CPtrList list(10);
                        Coord oc;
                        GET_SCREEN_TILE_Y_FIRST(static_cast<CUserLogic*>(cand), oc)
                        if (m_tileGrid->FindPathWithEndpointOverrides(
                                oc.m_x,
                                oc.m_y,
                                target.m_x,
                                target.m_y,
                                &list,
                                1,
                                BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_PYRAMID_OR_BRIDGE),
                                flags
                            )
                            != 0) {
                            if (list.GetHeadPosition() != NULL) {
                                RECYCLE_HEAD_COORD(list)
                            }
                            if (list.GetHeadPosition() != NULL) {
                                unit->RecycleCoords();
                                cand->RecycleCoords();
                                cand->AppendCoords(list);
                                unit->SetAiState(AISTATE_SEEK);
                                cand->SetAiState(AISTATE_RETREAT);
                            }
                            return true;
                        }
                        return false;
                    }
                }
            }
        }
        r = (r + 1) % TM_UNITS_PER_PLAYER;
    }
    return false;
}

RVA(0x0002f620, 0x871)
b32 CBattlezAiController::ChooseIdleBehavior(CGrunt* unit) {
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

        PickupType cur = unit->GetEquippedToolType();
        if (cur != PICKUP_NONE) {
            return true;
        }
        i32 roll = GetRandom(1, m_wingzPct);
        PickupType mode = PICKUP_WINGZ;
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
        }
        if (mode == PICKUP_WARPSTONE) {
            mode = PICKUP_GAUNTLETZ;
        }
        if (mode == PICKUP_BRICK) {

            CGrunt** units = m_triggerMgr->PlayerUnits(m_playerIndex);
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
                CGrunt* u = m_triggerMgr->UnitAt(m_playerIndex, b);
                if (u == NULL) {
                    continue;
                }
                if (u->GetBattlezTask() != BZTASK_UNASSIGNED) {
                    continue;
                }
                if (u->IsInCombat() != false) {
                    continue;
                }
                u->BeginPickupAnimation(PICKUP_BRICK, 1, 0, 0, 1);
                u->SetBattlezTask(BZTASK_CARRY_BRICK);
                u->RecycleCoords();
            }
            return true;
        }

        PickupType cur2 = unit->GetEquippedToolType();
        if (cur2 == PICKUP_NONE) {
            unit->BeginPickupAnimation(mode, 1, 0, 0, 1);
            return true;
        }
        if (mode != PICKUP_TOOB) {
            if (mode == PICKUP_WINGZ) {
                unit->RecycleCoords();
            }
        } else {
            unit->RecycleCoords();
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
        unit->BeginPickupAnimation(mode, 1, 0, 0, 1);
        return true;
    } else {

        i32 roll = GetRandom(1, m_blackBrickPct);
        PickupType mode = PICKUP_BLACKBRICK;
        if (roll <= m_redBrickPct) {
            mode = PICKUP_REDBRICK;
        } else if (roll <= m_blueBrickPct) {
            mode = PICKUP_BLUEBRICK;
        } else if (roll <= m_goldBrickPct) {
            mode = PICKUP_GOLDBRICK;
        }
        if (mode >= PICKUP_BRICKZ_FIRST) {
            unit->SetBrickPickupType(mode);
            unit->SetPendingPickupType(PICKUP_INVALID);
        }
        return true;
    }
}

static inline void AdoptBattlezRoute(CGrunt* unit, CPtrList& path) {
    unit->RecycleCoords();
    POSITION pos = path.GetHeadPosition();
    while (pos != NULL) {
        Coord* step = static_cast<Coord*>(path.GetNext(pos));
        if (step != NULL) {
            unit->AddTailCoord(step);
        }
    }
    path.RemoveAll();
}

RVA(0x000300c0, 0x190)
b32 CBattlezAiController::RouteUnitTo(
    CGrunt* unit,
    i32 goalCol,
    i32 goalRow,
    i32 blockedMask,
    i32 passableMask,
    i32 clearEndpointFlags
) {
    CPtrList list(10);
    CGameObject* sprite = unit->GetSpriteObject();
    i32 screenX = sprite->m_screenX;
    if (unit->GetScreenTileX() == goalCol && unit->GetScreenTileY() == goalRow) {
        return false;
    }
    if (m_tileGrid->FindPathWithEndpointOverrides(
            screenX >> TILE_SHIFT_PX,
            sprite->m_screenY >> TILE_SHIFT_PX,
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
    Coord destination = *unit->GetTailCoord();
    SET_TILE_CENTER_PIXEL_PAIR(
        unit->m_entrancePx.m_x,
        unit->m_entrancePx.m_y,
        destination.m_x,
        destination.m_y
    )
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000302c0, 0x1ec)
b32 CBattlezAiController::RouteUnitToGoal(
    CGrunt* unit,
    Coord goal,
    i32 blockedMask,
    i32 passableMask
) {
    CPtrList list(10);
    if (unit->ScanCell().m_x != goal.m_x || unit->ScanCell().m_y != goal.m_y) {
        POSITION next = unit->CoordHead();
        while (next != NULL) {
            Coord* coord = unit->GetNextCoord(next);
            if (coord != NULL && *coord == goal) {
                break;
            }
        }

        Coord start = ScreenTile(unit);
        if (m_tileGrid->FindPathWithEndpointOverrides(
                start.m_x,
                start.m_y,
                goal.m_x,
                goal.m_y,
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
                        // Retail pushes the list itself and never advances the head.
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
b32 CBattlezAiController::PathCrossesMarkedTile(CGrunt* unit) {
    if (unit->CoordsEmpty()) {
        return false;
    }
    POSITION node = unit->CoordHead();
    if (node == NULL) {
        return false;
    }
    BrickzCell** rows = m_tileGrid->m_rows;
    while (node != NULL) {
        Coord* c = unit->GetNextCoord(node);
        i32 y = c->m_y;
        i32 x = c->m_x;
        if (rows[y][x].m_flags & IDX(CELL_FLAG_SWITCH)) {
            return true;
        }
    }
    return false;
}

RVA(0x000305b0, 0x121)
b32 CBattlezAiController::IsCoordOccupied(CGrunt* selfUnit, i32 qx, i32 qy) {
    CGrunt** units = m_triggerMgr->PlayerUnits(m_playerIndex);
    i32 i = 0;
    for (;;) {
        CGrunt* unit = *units;
        if (unit != NULL && unit != selfUnit && unit->GetBattlezTask() != BZTASK_SEEK_SWITCH) {
            if (!unit->CoordsEmpty()) {
                POSITION node = unit->CoordHead();
                if (node != NULL) {
                    CMapMgr* board = m_tileGrid;
                    for (;;) {
                        Coord cell = *unit->GetNextCoord(node);
                        i32 tile = board->CellFlagsAt(cell.m_x, cell.m_y);
                        if ((tile & IDX(CELL_FLAG_SWITCH)) && cell.m_x == qx && cell.m_y == qy) {
                            return true;
                        }
                        if (node == NULL) {
                            break;
                        }
                    }
                }
            }
            Coord entrance = ScreenTile(unit->EntrancePx());
            if (entrance.m_x == qx && entrance.m_y == qy) {
                return true;
            }
            Coord current = ScreenTile(unit);
            if (current.m_x == qx && current.m_y == qy) {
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

// @early-stop
RVA(0x00030730, 0x1da)
b32 CBattlezAiController::ClaimCellFromRow(i32 targetPlayer, i32 targetUnit, i32, i32) {
    if (m_active == false) {
        return false;
    }
    if (targetPlayer == m_playerIndex) {
        return true;
    }
    CGrunt* intruder = m_triggerMgr->UnitAt(targetPlayer, targetUnit);
    if (intruder == NULL) {
        return false;
    }
    if (intruder->GetPowerupType() == GRUNT_GHOST) {
        return false;
    }
    if (intruder->GetBattlezTask() == BZTASK_ADVANCE) {
        if (intruder->ArrivalCell().m_x != m_playerIndex) {
            return false;
        }
    }
    Coord target = {targetPlayer, targetUnit};
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CGrunt* unit = m_triggerMgr->UnitAt(m_playerIndex, i);
        if (unit == NULL) {
            continue;
        }
        b32 assign = true;
        if (unit->GetBattlezTask() == BZTASK_ASSIGNED_TARGET) {
            Coord arrival = unit->ArrivalCell();
            if (arrival == target) {
                assign = false;
            }
        }
        if (unit->GetBattlezTask() == BZTASK_ASSIGNED_TARGET) {
            Coord arrival = unit->ArrivalCell();
            if (arrival != target && GetRandom(2) != 0) {
                assign = false;
            }
        }
        if (assign == false) {
            continue;
        }
        Coord current = ScreenTile(unit);
        if (unit->GetBattlezTask() == BZTASK_ADVANCE && unit->GetBattlezTargetPlayerIndex() != -1) {
            Coord marker = m_game->GetPlayer(unit->GetBattlezTargetPlayerIndex())
                               .GetBattlezAiController()
                               ->GetBaseTile();
            i32 dx = marker.m_x - current.m_x;
            i32 dy = marker.m_y - current.m_y;
            dx = abs(dx);
            dy = abs(dy);

            if (SquaredDistance(dx, dy) <= 25) {
                assign = false;
            }
        }
        if (assign == false) {
            continue;
        }
        unit->m_arrivalCell.m_x = target.m_x;
        unit->SetBattlezTask(BZTASK_ASSIGNED_TARGET);
        unit->m_arrivalCell.m_y = target.m_y;
        unit->SetAiState(AISTATE_ATTACK);
        unit->SetRouteBlockedMask(
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_SPIKES)
        );
        unit->SetRoutePassableMask(0);
    }
    return true;
}

RVA(0x00030990, 0x11b)
b32 CBattlezAiController::TryResurrectGruntAt(i32 tileX, i32 tileY) {
    i32 occupied = 0;
    CGrunt** units = m_triggerMgr->PlayerUnits(m_playerIndex);
    for (i32 unitsRemaining = TM_UNITS_PER_PLAYER; unitsRemaining != 0; unitsRemaining--) {
        if (*units != NULL) {
            occupied++;
        }
        units++;
    }
    if (occupied >= m_game->GetPlayer(m_playerIndex).GetMaxGruntz()) {
        return false;
    }
    i32 unitIndex = m_triggerMgr->SpawnGrunt(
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
    CGrunt* unit = m_game->GetTriggerMgr()->UnitAt(m_playerIndex, unitIndex);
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
    unit->SetBlockedVoicePending(true);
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
b32 CBattlezAiController::PathToNearestGoal(CGrunt* unit, i32 col, i32 row) {
    i32 bestDist = INT_MAX;
    i32 bestX = col;
    i32 bestY = row;
    Coord goal = ScreenTile(unit);

    CTileTriggerLogic* cell;

    if (m_tileGrid->CellTypeAt(col, row) == TILEKIND_PYRAMID_LATCH_A) {
        cell = m_tileTriggers->m_latchedLeaf;
    } else {
        cell = m_tileTriggers->FindLogic(CellKey(col, row), TRIGID_ANY);
    }
    if (cell != NULL) {

        const i32* p;
        for (p = cell->GetLinkKeys(); p - cell->GetLinkKeys() < 24; p++) {
            i32 node = *p;
            if (node == 0) {
                break;
            }
            CTileTriggerSwitchLogic* rec = m_tileTriggers->FindSwitchLogic(node, TRIGID_ANY);
            if (rec != NULL) {
                i32 cx = rec->GetTileX();
                i32 cy = rec->GetTileY();
                if (IsCoordOccupied(unit, cx, cy) != false) {
                    return true;
                }
            }
        }

        for (p = cell->GetLinkKeys(); p - cell->GetLinkKeys() < 24; p++) {
            i32 node = *p;
            if (node == 0) {
                break;
            }
            CTileTriggerSwitchLogic* rec = m_tileTriggers->FindSwitchLogic(node, TRIGID_ANY);
            if (rec != NULL) {
                i32 cx = rec->GetTileX();
                i32 cy = rec->GetTileY();
                i32 dx = cx - goal.m_x;
                i32 dy = cy - goal.m_y;
                dx = abs(dx);
                dy = abs(dy);
                i32 dist = SquaredDistance(dx, dy);
                if (dist < bestDist) {
                    bestX = cx;
                    bestY = cy;
                    bestDist = dist;
                }
            }
        }
    }
    if (bestDist == INT_MAX) {
        return false;
    }
    if (IsCoordOccupied(unit, bestX, bestY) != false) {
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
    Coord start = ScreenTile(unit);
    if (m_tileGrid->FindPathWithEndpointOverrides(
            start.m_x,
            start.m_y,
            bestX,
            bestY,
            &list,
            1,
            BATTLEZ_BLOCKED_TERRAIN | IDX(CELL_FLAG_SWITCH | CELL_FLAG_PYRAMID_OR_BRIDGE),
            flags
        )
        != 0) {
        if (!list.IsEmpty()) {
            RECYCLE_HEAD_COORD(list)
            if (!list.IsEmpty()) {

                unit->RecycleCoords();

                unit->AppendCoords(list);
                Coord* tail = unit->GetTailCoord();
                unit->SetEntrancePx(
                    (tail->m_x << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (tail->m_y << TILE_SHIFT_PX) + TILE_HALF_PX
                );
                unit->SetAiState(AISTATE_RETREAT);
                return true;
            }
        }
    } else {
        PathToNearestCandidate(unit, true, bestX, bestY);
    }
    return false;
}

// @early-stop
RVA(0x00030f20, 0x16d)
Coord CBattlezAiController::PickAttackWaypoint(CGrunt* unit, i32 targetPlayerIndex) {
    Coord result;
    if (targetPlayerIndex < 0 || targetPlayerIndex >= PLAYER_SLOT_COUNT) {
        CGameObject* object = unit->GetSpriteObject();
        i32 currentTileX = object->m_screenX >> TILE_SHIFT_PX;
        i32 currentTileY = object->m_screenY >> TILE_SHIFT_PX;
        result.Set(currentTileX, currentTileY);
        return result;
    }
    Coord current = ScreenTile(unit);
    i32 tileX = current.m_x;
    i32 tileY = current.m_y;
    CPtrArray* attackWaypoints =
        m_game->GetPlayer(targetPlayerIndex).GetBattlezAiController()->GetAttackWaypoints();
    i32 waypointCount = attackWaypoints->GetSize();
    if (waypointCount != 0) {
        i32 waypointIndex = rand() % waypointCount;
        for (i32 attempt = 0; attempt < waypointCount; attempt++) {
            CTriggerMgr* triggerMgr = m_triggerMgr;
            i32 playerIndex = m_playerIndex;
            Coord waypoint = *static_cast<Coord*>(attackWaypoints->GetAt(waypointIndex));
            b32 available = true;
            for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
                CGrunt* other = triggerMgr->UnitAt(playerIndex, unitIndex);
                if (other != NULL && !other->CoordsEmpty()) {
                    Coord otherGoal = *other->GetTailCoord();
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
        Coord* waypoint = static_cast<Coord*>(attackWaypoints->GetAt(waypointIndex));
        tileX = waypoint->m_x;
        tileY = waypoint->m_y;
    }
    result.Set(tileX, tileY);
    return result;
}

template CString& zDArray<CString>::operator[](i32 i);
RVA_COMPGEN(0x000310f0, 0x8d, ??A?$zDArray@VCString@@@@QAEAAVCString@@H@Z)

template void FreeNodePool<Coord>::Push(void* p);
RVA_COMPGEN(0x000311b0, 0x14, ?Push@?$FreeNodePool@UCoord@@@@QAEXPAX@Z)

RVA(0x000311e0, 0x4c)
void CLevelPlane::SnapToTileCenter(Coord* out, i32 x, i32 y) {
    Coord result;
    i32 sx = m_shiftX;
    i32 sy = m_shiftY;
    result.Set(x >> sx, y >> sy);
    result.m_x <<= sx;
    result.m_y <<= sy;
    result.m_x += m_tileWidthPx / 2;
    result.m_y += m_tileHeightPx / 2;
    *out = result;
}

RVA_COMPGEN(0x000312a0, 0x74, ?get@_zdvec@@IAEPAXH@Z)
