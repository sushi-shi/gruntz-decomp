#ifndef SRC_GRUNTZ_BATTLEZMAPCONFIG_H
#define SRC_GRUNTZ_BATTLEZMAPCONFIG_H

#include <rva.h>

#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>

class CTriggerMgr;
class CTileTriggerSwitchLogic;
struct Coord;
class CTileTriggerContainer;
class CGrunt;
class CGruntzMgr;
class CPlay;

class CBattlezAiController {
public:
    const Coord& GetBaseTile() const {
        return m_baseTile;
    }

    b32 LoadConfig(CGruntzMgr* mgr, i32 playerIndex, BattlezDifficulty difficulty);

    CBattlezAiController();
    ~CBattlezAiController();
    void FreeArrays();
    b32 SpawnInitialGrunts();
    void Deactivate();
    b32 EnterDefenderMode(CGrunt* unit, PickupType tool);
    b32 PathCrossesSwitch(CGrunt* unit);
    b32 IsCoordOccupied(CGrunt* selfUnit, i32 tileX, i32 tileY);
    b32 SerializeState(CFileMemBase* ar, SerialMode mode, LogicTypeId, i32);
    b32 PathToNearbyUnit(CGrunt* unit);
    b32 Serialize(CFileMemBase* ar);
    b32 Deserialize(CFileMemBase* ar);
    b32 ClaimCellFromRow(i32 intruderPlayer, i32 intruderUnit, i32 tileX, i32 tileY);
    b32 TryResurrectGruntAt(i32 tileX, i32 tileY);
    b32 RouteToNearestGooPuddle(CGrunt* unit);
    b32 HasAvailableGooPuddleAt(i32 tileX, i32 tileY);
    b32 ForcePlaceFromReserve(CGrunt* unit);
    Coord PickAttackWaypoint(CGrunt* unit, i32 targetPlayerIndex);

    b32 RouteUnitTo(
        CGrunt* unit,
        i32 goalCol,
        i32 goalRow,
        i32 blockedMask,
        i32 passableMask,
        i32 clearEndpointFlags
    );

    b32 RouteUnitToGoal(CGrunt* unit, Coord goal, i32 blockedMask, i32 passableMask);
    b32 TrySpawnGrunt(b32 allowReserved);
    b32 CanIssueAiOrders(CGrunt* unit);
    b32 Update();
    b32 ChooseIdleBehavior(CGrunt* unit);

    void RerouteIdleUnit(CGrunt* unit, i32 col, i32 row, i32 rangeX, i32 rangeY, i32 unused);

    b32 ValidateUnitPath(CGrunt* unit);

    void ClaimTilesAround(CGrunt* unit, i32 col, i32 row, b32 requireUnoccupied);
    static void SetClaimTarget(i32 col, i32 row);
    b32 SendTeammateToSwitch(CGrunt* unit, b32 useGivenTile, i32 tileX, i32 tileY);
    b32 RouteToLinkedSwitch(CGrunt* unit, i32 col, i32 row);
    CGrunt* PickRandomIdleUnit(i32 unused);
    b32 AcceptAlways(CGrunt* unit);
    b32 CheckQueuedSpawnTile(CGrunt* unit);
    b32 SendSpyToEnemyBase(CGrunt* unit);
    b32 UpdateUnits();
    b32 RepathAroundBlockedTiles(CGrunt* unit);
    CGrunt* FindNearestEnemyInBox(i32 cx, i32 cy, i32 halfW, i32 halfH);
    CGrunt* FindNearbyEnemy(CGrunt* unit);
    i32 ChooseOpponent() const;
    bool CheckUnitContact(CGrunt* unit);
    bool IsEnemyInRect(const CRect& rect);
    b32 HandleUnitContact(CGrunt* actor, CGrunt* other);
    b32 RouteToNearbyPickup(CGrunt* unit);

    b32 ResolveTileClaim(CGrunt* unit, Coord cell, b32 requireUnoccupied);
    b32 RouteToNearbyEnemy(CGrunt* unit);
    b32 TrackAssignedEnemy(CGrunt* unit);
    b32 AdvanceToEnemyBase(CGrunt* unit);

    b32 ResolveArrival(CGrunt* g);
    b32 PursueNearbyEnemy(CGrunt* unit);
    b32 StepDefenderUnit(CGrunt* grunt);

    b32 ScanRegion(CGrunt* g);

    b32 RerouteSwitchSeeker(CGrunt* grunt);

    b32 m_active;
    CGruntzMgr* m_game;
    CTriggerMgr* m_triggerMgr;
    CMapMgr* m_tileGrid;
    CPlay* m_play;
    CTileTriggerContainer* m_tileTriggers;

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

    ClockInterval m_blockedVoiceTiming;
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

#endif // SRC_GRUNTZ_BATTLEZMAPCONFIG_H
