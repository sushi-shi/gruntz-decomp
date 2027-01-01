#ifndef SRC_GRUNTZ_COMPCONAI_H
#define SRC_GRUNTZ_COMPCONAI_H

#include <rva.h>

#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerSlotId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Timer.h>

#include <stdlib.h>

class CGruntMgr;
class CTileTriggerSwitchLogic;
struct Coord;
class CTriggerMgr;
class CGruntzMgr;
class CPlay;

class CCompConAI {
public:
    const Coord& GetBaseTile() const {
        return m_baseTile;
    }

    b32 Init(CGruntzMgr* mgr, i32 playerIndex, i32 difficulty);

    CCompConAI();
    ~CCompConAI();
    void Term();
    b32 AddGruntz();
    void Deactivate();
    b32 QueueForTool(CGrunt* unit, PickupType tool);
    b32 PathCrossesSwitch(CGrunt* unit);
    b32 IsCoordOccupied(CGrunt* selfUnit, i32 tileX, i32 tileY);
    b32 Archive(CArchiver* ar, i32 mode, u32, long);
    b32 PathToNearbyUnit(CGrunt* unit);
    b32 Save(CArchiver* ar);
    b32 Load(CArchiver* ar);
    b32 AlertToIntruder(i32 intruderPlayer, i32 intruderUnit, i32 tileX, i32 tileY);
    b32 ResurrectGrunt(i32 tileX, i32 tileY);
    b32 UpdateGooberGrunt(CGrunt* unit);
    b32 HasAvailableGooPuddleAt(i32 tileX, i32 tileY);
    b32 UpdateShovelzGrunt(CGrunt* unit);
    Coord GetRandomWaypoint(CGrunt* unit, i32 targetPlayerIndex);

    b32 RouteUnitTo(
        CGrunt* unit,
        i32 goalCol,
        i32 goalRow,
        i32 blockedMask,
        i32 passableMask,
        i32 clearEndpointFlags
    );

    b32 RouteUnitTo(
        CGrunt* unit,
        Coord goal,
        i32 blockedMask,
        i32 passableMask,
        i32 clearEndpointFlags
    ) {
        return RouteUnitTo(unit, goal.m_x, goal.m_y, blockedMask, passableMask, clearEndpointFlags);
    }

    b32 RouteUnitToGoal(CGrunt* unit, Coord goal, i32 blockedMask, i32 passableMask);
    b32 TrySpawnGrunt(b32 allowReserved);
    RVA(0x00034460, 0x3fc)
    b32 IsGruntIdle(CGrunt* unit) {
        if (unit == NULL) {
            return false;
        }
        if (!unit->IsAtSavedScreenPos()) {
            return false;
        }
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

        if (unit->IsAnimationAct("I")) {
            return false;
        }
        if (unit->IsAnimationAct("G")) {
            return false;
        }
        if (unit->IsAnimationAct("L")) {
            return false;
        }
        if (unit->IsAnimationAct("P")) {
            return false;
        }
        if (unit->IsAnimationAct("J")) {
            return false;
        }
        if (unit->IsAnimationAct("C")) {
            return false;
        }
        if (unit->IsAnimationAct("R")) {
            return false;
        }
        return true;
    }
    b32 Update();
    b32 GiveRandomResource(CGrunt* unit);

    void RerouteIdleUnit(CGrunt* unit, i32 col, i32 row, i32 rangeX, i32 rangeY, i32 unused);

    b32 ValidateUnitPath(CGrunt* unit);

    void ClaimTilesAround(CGrunt* unit, POINT cell, b32 requireUnoccupied);
    static void SetClaimTarget(POINT cell);
    b32 SendTeammateToSwitch(CGrunt* unit, b32 useGivenTile, Coord tile);
    b32 RouteToLinkedSwitch(CGrunt* unit, Coord tile);
    CGrunt* PickRandomIdleUnit(i32 unused);
    b32 AcceptAlways(CGrunt* unit);
    b32 UpdateGauntletzGrunt(CGrunt* unit);
    b32 UpdateSpyzGrunt(CGrunt* unit);
    b32 UpdateAllGruntz();
    b32 RepathAroundBlockedTiles(CGrunt* unit);
    CGrunt* FindNearestEnemyInBox(Coord center, i32 halfW, i32 halfH);
    CGrunt* FindNearbyEnemy(CGrunt* unit) {
        i32 width = m_mapMgr->GetWidth();
        i32 height = m_mapMgr->GetHeight();
        Coord searchTile;
        unit->GetPos(&searchTile);
        ScreenTile(&searchTile);
        return FindNearestEnemyInBox(
            searchTile,
            static_cast<i32>(static_cast<u32>(width) / 3),
            static_cast<i32>(static_cast<u32>(height) / 3)
        );
    }
    i32 ChooseOpponent() const {
        i32 player = rand() % PLAYER_SLOT_COUNT;
        if (player == m_playerIndex) {
            ++player;
        }
        return player % PLAYER_SLOT_COUNT;
    }
    b32 HandleUnitContact(CGrunt* actor, CGrunt* other);
    b32 RouteToNearbyPickup(CGrunt* unit);

    b32 ResolveTileClaim(CGrunt* unit, Coord cell, b32 requireUnoccupied);
    b32 RouteToNearbyEnemy(CGrunt* unit);
    b32 TrackAssignedEnemy(CGrunt* unit);
    b32 AdvanceToEnemyBase(CGrunt* unit);

    b32 ResolveArrival(CGrunt* g);
    inline void UseToolAt(CGrunt* unit, const Coord& tile);
    b32 PursueNearbyEnemy(CGrunt* unit);
    b32 StepDefenderUnit(CGrunt* grunt);

    b32 UpdateBrickzGrunt(CGrunt* g);

    b32 RerouteSwitchSeeker(CGrunt* grunt);

    b32 m_active;
    CGruntzMgr* m_game;
    CGruntMgr* m_gruntMgr;
    CMapMgr* m_mapMgr;
    CPlay* m_play;
    CTriggerMgr* m_tileTriggers;

    i32 m_playerIndex;
    // @identity-TODO: reserved members below are initialized, cleared, or streamed
    // by Serialize/Deserialize; no AI decision reads them to establish their roles.
    i32 m_reserved01c;
    i32 m_reserved020;
    i32 m_reserved024;
    i32 m_reserved028;
    i32 m_reserved02c;
    i32 m_defenderChance;
    i32 m_reserved034;
    i32 m_reserved038;
    i32 m_reserved03c;
    i32 m_reserved040;
    i32 m_reserved044;
    u32 m_gruntCreationTime;
    u32 m_spawnTimer;
    u32 m_spawnLastFire;
    u32 m_resourceCreationTime;
    u32 m_resourceLastFire;
    u32 m_resourceTimer;
    i32 m_gauntletzChance;
    i32 m_shovelzChance;
    i32 m_spyzChance;
    i32 m_brickzChance;
    i32 m_gooberzChance;
    u32 m_gruntRatio;

    CTimer m_blockedVoiceTiming;
    i32 m_reserved088;
    i32 m_defenderSearchRadiusX;
    i32 m_defenderSearchRadiusY;
    i32 m_idleRouteLimitX;
    i32 m_idleRouteLimitY;
    i32 m_reserved09c;
    i32 m_idleAttackWaypointDelay;
    i32 m_defenderTargetMaxDistance;
    i32 m_reserved0a8;
    i32 m_idleWanderRangeX;
    i32 m_idleWanderRangeY;
    i32 m_targetRerouteDelay;
    i32 m_idleRerouteDelay;
    i32 m_advanceRouteDelay;
    i32 m_assignedTargetMaxDistance;
    i32 m_gooPuddleSearchDelay;
    i32 m_inactiveTargetRerouteDelay;
    i32 m_nearbyRouteSearchDelay;
    Coord m_baseTile;
    i32 m_reserved0d8;

    CPtrArray m_spawnTiles;
    CPtrArray m_attackWaypoints;

    CPtrArray* GetAttackWaypoints() {
        return &m_attackWaypoints;
    }

    i32 GetAttackWaypointCount() const {
        return m_attackWaypoints.GetSize();
    }

    Coord* GetAttackWaypoint(i32 index) {
        return static_cast<Coord*>(m_attackWaypoints.GetAt(index));
    }
    CDWordArray m_reserved104;
    CDWordArray m_reserved118;

    i32 m_reserved12c[4];
    i32 m_reserved13c;
    i32 m_roundRobinTick;
    i32 m_reserved144;
    i32 m_claimTimer;
    i32 m_reserved14c;
    i32 m_toolzPct;
    i32 m_toyzPct;
    i32 m_brickzPct;
    i32 m_redBrickPct;
    i32 m_blueBrickPct;
    i32 m_goldBrickPct;
    i32 m_blackBrickPct;
    i32 m_babyWalkerzPct;
    i32 m_beachBallzPct;
    i32 m_bigWheelzPct;
    i32 m_goKartzPct;
    i32 m_jackInTheBoxzPct;
    i32 m_jumpRopezPct;
    i32 m_pogoStickzPct;
    i32 m_scrollzPct;
    i32 m_squeakToyzPct;
    i32 m_yoyozPct;
    i32 m_bombzPct;
    i32 m_boomerangzPct;
    i32 m_toolBrickzPct;
    i32 m_clubzPct;
    i32 m_gauntletzPct;
    i32 m_glovezPct;
    i32 m_gooberzPct;
    i32 m_gravityBootzPct;
    i32 m_gunHatzPct;
    i32 m_nerfGunzPct;
    i32 m_rockzPct;
    i32 m_shieldzPct;
    i32 m_shovelzPct;
    i32 m_springzPct;
    i32 m_spyzPct;
    i32 m_swordzPct;
    i32 m_timeBombzPct;
    i32 m_toobzPct;
    i32 m_wandzPct;
    i32 m_welderzPct;
    i32 m_wingzPct;
};

#endif // SRC_GRUNTZ_COMPCONAI_H
