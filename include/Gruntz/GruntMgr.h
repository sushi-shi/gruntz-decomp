#ifndef SRC_GRUNTZ_GRUNTMGR_H
#define SRC_GRUNTZ_GRUNTMGR_H

#include <rva.h>

#include <Enums.h>
// CGrunt's inline members stand in front of CMapMgr's, and those in front of
// CGruntMgr's (include-order-pinned.tsv).
#include <Gruntz/Grunt.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FinishLevelReason.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntEntranceMode.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TargetSelectionKind.h>
#include <Gruntz/Timer.h>
#include <Gruntz/ToolCursorId.h>
#include <Gruntz/TriggerGridDimensions.h>
#include <Gruntz/WarpStonePiece.h>
#include <Ints.h>
#include <Wwd/AnimationEventCode.h>

class CWarlord;
class CDynamic;

class CWap;
class CDirectSoundBuffer;
class CSprite;
class CActionOptions;
class CDirection;
GZ_ENUM_FORWARD(GruntDirection);

class CGruntPuddle;

GZ_ENUM_CONST_BEGIN(UnitActionResult)
    UNIT_ACTION_OUT_OF_RANGE = -1,
    UNIT_ACTION_REFUSED = 0,
    UNIT_ACTION_DONE = 1
GZ_ENUM_CONST_END(UnitActionResult)

GZ_ENUM_CONST_BEGIN(SelectionGroupConstants)
    SELECTION_GROUP_NONE = -1,
    SELECTION_GROUP_COUNT = 10,
    SELECTION_GROUP_MARKER_MULTIPLE = 10
GZ_ENUM_CONST_END(SelectionGroupConstants)

// What the puddle of a dead grunt puts into the goo well.
GZ_ENUM_CONST_BEGIN(GruntPuddleGoo)
    GRUNTPUDDLE_GAUGE_POINTS = 25
GZ_ENUM_CONST_END(GruntPuddleGoo)

extern i32 g_curPlayer;

class CGruntMgr {
public:
    FinishLevelReason GetFinishReason() const {
        return m_finishReason;
    }

    CWarlord* GetLocalWarlord() const {
        return m_localWarlord;
    }
    void SetLocalWarlord(CWarlord* warlord) {
        m_localWarlord = warlord;
    }

    void SetTeleportWanted(b32 teleportWanted) {
        m_teleportWanted = teleportWanted;
    }
    b32 IsCameraTrackingActive() const {
        return m_cameraTrackingActive;
    }
    void SetLevelWarpStoneCollected(b32 levelWarpStoneCollected) {
        m_levelWarpStoneCollected = levelWarpStoneCollected;
    }
    void SetTargetingCursorId(i32 targetingCursorId) {
        m_targetingCursorId = targetingCursorId;
    }
    CActionOptions* GetActionOptionsMenu() const {
        return m_actionOptionsMenu;
    }
    CSprite* GetCameraSprite() const {
        return m_cameraSprite;
    }

    void StartLevel() {
        m_finishCheckActive = true;
        m_finishState = FINISH_STATE_ACTIVE;
        m_targetingCursorId = IDX(CURSOR_POINTER);
        m_gooTimer.Clear();
        m_resourceTimer.Clear();
        m_finishReason = FINISH_REASON_NONE;
        m_rollingballWanted = false;
        m_teleportWanted = false;
        m_playerControlEnabled = true;
    }
    FinishLevelState GetFinishState() const {
        return m_finishState;
    }

    b32 Load(CArchiver* ar);

    b32 Init(CWap* world);

    b32 UpdateCameraTracking();

    void ActionOptionsOff();

    b32 DrawActionOptions();

    b32 HasWarpStone(i32 fragment);
    void AddWarpStoneFragment(WarpStonePiece fragment) {
        m_collectedWarpStoneFragments.Add(static_cast<u8>(IDX(fragment)));
    }

    void DeselectAllGruntz();

    b32 IsGruntSelected(i32 playerIndex, i32 unitIndex);

    b32 ExitGruntz(i32 playerIndex);

    i32 GetGroup(i32 playerIndex, i32 unitIndex);

    b32 IsPlayerControlEnabled() const {
        return m_playerControlEnabled;
    }

    b32 IsTargeting() const {
        return m_targetingCursorId != IDX(CURSOR_POINTER);
    }
    void ResetActionCursor();

    void RemoveAllGroups();

    void DeleteSelected();

    b32 RemoveGrunt(CGrunt* unit, i32 playerSelector, i32 deathType, i32 killerPlayerIndex);

    b32 RemoveGrunt(i32 playerIndex, i32 unitIndex, i32 deathType, i32 killerPlayerIndex);

    void UnregisterUnit(i32 playerIndex, i32 unitIndex, b32 exitedLevel);

    CGrunt* PickGruntAtWorldPoint(
        i32 worldX,
        i32 worldY,
        i32* outPlayerIndex,
        i32* outUnitIndex,
        i32 playerSelector
    );

    CGrunt* PickGruntAtScreenPoint(
        i32 screenX,
        i32 screenY,
        i32* outPlayerIndex,
        i32* outUnitIndex,
        i32 playerSelector
    );

    void Term();

    i32 NearestOtherPlayerUnitDistSq(i32 skipPlayerIndex, i32 px, i32 py);

    void RestartLoopingSounds();

    b32 RemoveAllGruntz(i32 playerSelector);

    b32 StartPlayerDefeatSequence(i32 playerSelector);

    CGrunt* GetClosestFriendlyGrunt(CGrunt* g);

    b32 DeselectGrunt(i32 playerIndex, i32 unitIndex, b32 removeFromGroups);

    b32 AddGruntPuddle(
        i32 x,
        i32 y,
        i32 playerIndex,
        i32 colorIndex,
        b32 animatePlacement,
        i32 gaugePoints
    );

    b32 AddGruntPuddle(CDynamic* sprite, b32 animatePlacement);

    POSITION GetPuddleHeadPosition() const {
        return m_puddles.GetHeadPosition();
    }
    CGruntPuddle* GetNextPuddle(POSITION& position) {
        return static_cast<CGruntPuddle*>(m_puddles.GetNext(position));
    }
    CGruntPuddle* GetPuddleAt(POSITION position) {
        return static_cast<CGruntPuddle*>(m_puddles.GetAt(position));
    }
    void RemovePuddleAt(POSITION position) {
        m_puddles.RemoveAt(position);
    }

    i32 AddGrunt(
        i32 playerIndex,
        i32 x,
        i32 y,
        i32 z,
        i32 mode,
        i32 defaultColorIndex,
        i32 toolType,
        i32 carriedToyType,
        i32 aiType,
        i32 defenderRadiusMinusOne,
        i32 defenderQueuePosition,
        i32 defenderPickupType,
        RECT* span
    );

    b32 SelectGrunt(i32 playerIndex, i32 unitIndex, b32 extendSelection, b32 keepSelected);

    b32 AddCameraSprite();
    void SetCameraTarget(i32 playerIndex, i32 unitIndex) {
        CPoint target(playerIndex, unitIndex);
        m_cameraTargetIdentity = target;
        m_cameraTrackingActive = true;
        AddCameraSprite();
    }
    void ClearCameraSprite() {
        if (m_cameraSprite != NULL) {
            m_cameraSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_cameraSprite = NULL;
        }
    }
    void StopCameraTracking() {
        ClearCameraSprite();
        m_cameraTrackingActive = false;
    }

    b32 StepOffTile(CGrunt* g, CPoint px);

    i32 UseTool(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY);
    i32 UseToy(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY);

    b32 MoveUnitTo(i32 playerIndex, i32 unitIndex, i32 worldX, i32 worldY, i32 arrivalAction);
    b32 MoveUnitTo(i32 playerIndex, i32 unitIndex, CPoint world, i32 arrivalAction) {
        return MoveUnitTo(playerIndex, unitIndex, world.x, world.y, arrivalAction);
    }

    void CheckExitLevel(i32 x, i32 y, const RECT* tileExtents);

    CDirection FindDetourStep(
        CGrunt* grunt,
        i32 goalX,
        i32 goalY,
        i32 unusedX,
        i32 unusedY,
        GruntDirection dir,
        CPoint* pCell,
        i32* pFlags
    );

    CGrunt* FindGruntAtPoint(
        i32 worldX,
        i32 worldY,
        i32* outPlayerIndex,
        i32* outUnitIndex,
        b32 requireExactPosition
    );

    CGrunt* FindGruntInArea(
        i32 worldX,
        i32 worldY,
        const RECT* tileExtents,
        i32* outPlayerIndex,
        i32* outUnitIndex,
        const RECT* collisionBounds
    );

    void MoveSelectedGruntzToLocation(b32 isLocalCommand, i32 targetX, i32 targetY);
    void EnqueueSelectedToolUse(b32 isLocalCommand, i32 targetX, i32 targetY, b32 targetIsGrunt);

    b32 OnMouseMove(i32 x, i32 y);

    void SetPlayerDefender(i32 playerIndex, i32 unitIndex);
    void ClearPlayerDefender(i32 playerIndex, i32 unitIndex);

    b32 OnAction(
        i32 targetX,
        i32 targetY,
        i32 pointerX,
        i32 pointerY,
        b32 unusedFromPointer,
        i32 selector,
        b32 showCursor
    );

    b32 OpenActionOptionsMenu(i32 selectedWorldX, i32 selectedWorldY, i32 pointerX, i32 pointerY);

    void FoundWarpStone(i32 worldX, i32 worldY);

    b32 Archive(CArchiver* ar, i32 mode, u32 unusedTypeId, long unusedPayload);

    b32 Save(CArchiver* ar);

    b32 CheckActionOptions(i32 x, i32 y);

    b32 ConvertGrunt(i32 srcPlayerIndex, i32 srcUnitIndex, i32 dstPlayerIndex, i32 colorIndex);

    void LostWarpStone();

    b32 DoRandomColors(i32 skipPlayerIndex, b32 enable);

    b32 GroupSelectedGruntz(i32 idx);

    b32 SelectGroup(i32 slot);

    b32 ToggleToolTargeting();
    b32 ToggleToyTargeting();

    b32 StopSelectedGruntz();

    void SelectGruntzInRect(CRect selectionRect, b32 preserveSelection);

    b32 Update(unsigned long deltaMs);

    void BeginLevelFinish(FinishLevelReason reason);
    void StartFinishDelay(u32 durationMs) {
        m_finishDelayTiming.Start(durationMs);
    }

    b32 RessurectGruntzInRadius(i32 centerX, i32 centerY, i32 radiusTiles);

    CGrunt* GetClosestEnemyGrunt(CGrunt* g);

    b32 CenterOnGruntz(b32 trackUnit);

    b32 GruntUsingItem(i32 playerIndex, i32 unitIndex, i32 tileX, i32 tileY, i32 toolType, i32 cue);

    b32 AffectGruntzInRadius(
        i32 x,
        i32 y,
        i32 radiusTiles,
        GZ_ENUM_PARAM(GruntAreaEffectKind, i32) effect,
        i32 killerPlayerIndex
    );

    b32 ExplodeBomb(i32 centerX, i32 centerY, i32 radiusTiles, i32 killerPlayerIndex);

    CGrunt* GetClosestGrunt(i32 x, i32 y);

    b32 StepOnTile(CGrunt* g, CPoint px);

    CGruntMgr() {
        g_curPlayer = IDX(PLAYER_SLOT_0);
        memset(m_units, 0, sizeof(m_units));
        memset(m_unitCountByPlayer, 0, sizeof(m_unitCountByPlayer));
        memset(m_unitExited, 0, sizeof(m_unitExited));
        memset(m_gruntzExitedByPlayer, 0, sizeof(m_gruntzExitedByPlayer));
        memset(m_gruntzLostByPlayer, 0, sizeof(m_gruntzLostByPlayer));
        m_lastRecalledGroup = SELECTION_GROUP_NONE;
        m_cameraSprite = NULL;
        m_actionOptionsMenu = NULL;
        m_world = NULL;
        m_finishCheckActive = true;
        m_playerControlEnabled = true;
        m_rollingballLoop = NULL;
        m_teleportLoop = NULL;
        m_rollingballWanted = false;
        m_teleportWanted = false;
    }
    RVA(0x00085c50, 0x83)
    ~CGruntMgr() {
        Term();
    }

    b32 AddInGameIcon(
        i32 pickupType,
        i32 x,
        i32 y,
        unsigned long faceDirection,
        i32 warpstoneVariant,
        i32 damage
    );

    b32 PlaceWarpStone(i32 x, i32 y, i32 anchorIndex);

    b32 MakeExplosion(i32 x, i32 y, i32 killerPlayerIndex, i32 animationVariant);

    b32 SpawnToyBox(i32 x, i32 y, i32 playerIndex, PickupType toyType, i32 scrollSpell);

    CPtrList m_puddles;
    CGrunt* m_units[PLAYER_SLOT_COUNT * TM_UNITS_PER_PLAYER];
    i32 m_unitCountByPlayer[PLAYER_SLOT_COUNT];
    b32 m_unitExited[PLAYER_SLOT_COUNT * TM_UNITS_PER_PLAYER];

    i32 m_gruntzExitedByPlayer[PLAYER_SLOT_COUNT];
    i32 m_gruntzLostByPlayer[PLAYER_SLOT_COUNT];

    CWap* m_world;

    b32 m_cameraTrackingActive;
    CPoint m_cameraTargetIdentity;
    CSprite* m_cameraSprite;

    CPtrList m_selectedUnitIds;

    CGrunt** PlayerUnits(i32 playerIndex) {
        return &m_units[playerIndex * TM_UNITS_PER_PLAYER];
    }
    CGrunt* UnitAt(i32 playerIndex, i32 unitIndex) {
        return m_units[unitIndex + playerIndex * TM_UNITS_PER_PLAYER];
    }
    CPoint* FirstSelectedUnitId() {
        return static_cast<CPoint*>(m_selectedUnitIds.GetHead());
    }
    b32 GivePickup(
        i32 playerIndex,
        i32 unitIndex,
        PickupType type,
        b32 fresh,
        i32 param,
        b32 countStats
    ) {
        CGrunt* grunt = UnitAt(playerIndex, unitIndex);
        if (grunt == NULL || !grunt->IsEntranceCommitted()) {
            return false;
        }
        return grunt->SetAcquireItem(IDX(type), fresh, 0, param, countStats);
    }
    CDynamicMgr* GetDynamicMgr() {
        if (m_world->GetDynamicMgr() == NULL) {
            return NULL;
        }
        return m_world->GetDynamicMgr();
    }

    CGrunt* SoleSelectedGrunt() {
        if (m_selectedUnitIds.GetCount() != 1) {
            return NULL;
        }
        CPoint* identity = FirstSelectedUnitId();
        i32 player = identity->x;
        i32 unit = identity->y;
        return UnitAt(player, unit);
    }
    CActionOptions* m_actionOptionsMenu;
    CByteArray m_collectedWarpStoneFragments;
    char m_unusedSaved[0x10];
    b32 m_levelWarpStoneCollected;

    FinishLevelState m_finishState;

    CTimer m_finishDelayTiming;

    CWarlord* m_localWarlord;
    b32 m_finishCheckActive;
    i32 m_targetingCursorId;

    CTimer m_gooTimer;
    CTimer m_resourceTimer;
    CPtrList m_selectionGroups[SELECTION_GROUP_COUNT];
    i32 m_lastRecalledGroup;
    FinishLevelReason m_finishReason;

    CDirectSoundBuffer* m_rollingballLoop;
    CDirectSoundBuffer* m_teleportLoop;
    b32 m_rollingballWanted;
    b32 m_teleportWanted;
    b32 m_playerControlEnabled;
};

inline void CGrunt::CancelToolAnimationEffects() {
    m_gruntMgr->GruntUsingItem(
        GetPlayerIndex(),
        GetUnitIndex(),
        m_toolTargetTile.x,
        m_toolTargetTile.y,
        m_activePickupType,
        ANIM_EVENT_NO_ANIMATION
    );
}

inline void CGrunt::UnregisterFromBoard(i32 exitedLevel) {
    if (IsUnregisteredFromBoard() == false) {
        m_gruntMgr->UnregisterUnit(GetPlayerIndex(), GetUnitIndex(), exitedLevel);
    }
}

inline void CGrunt::SetBusyAndDeselect() {
    m_busy = true;
    m_gruntMgr->DeselectGrunt(GetPlayerIndex(), GetUnitIndex(), true);
}

inline void CGrunt::SettleKnockback() {
    SnapForward(true);
    m_gruntMgr->StepOnTile(this, m_tilePx);
}

extern i32 g_defaultGruntColorIndex;

#endif
